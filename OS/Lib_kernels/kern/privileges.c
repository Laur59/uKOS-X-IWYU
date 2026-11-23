/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Kern - Privilege management.
 *
 *          This module implements the software primitives.
 *
 *          Privilege system calls
 *          ---------------------------
 *
 *          void    privileges_init(void) *
 *          int32_t kern_setPrivilegeMode(uint8_t mode) *
 *          void    kern_privilegeElevate(void) * !!! Not for user applications
 */

#include "privileges.h"

#include <stdint.h>
#ifdef PRIVILEGED_USER_S
#include <stdlib.h>
#endif

#include "Registers/core_addendum.h" // IWYU pragma: keep
#include "core.h"                    // IWYU pragma: keep
#include "debug.h"
#include "macros_soc.h"
#include "os_errors.h"
#include "syscallDispatcher.h"       // IWYU pragma: keep
#ifdef PRIVILEGED_USER_S
#include "kern/kern.h"
#include "kern/private/private_processes.h"
#include "macros_core.h"
#include "record/record.h"
#include "types.h"
#else
#endif

volatile    bool    vPriv_insideSVC[KNB_CORES] = MCSET(false);
volatile    bool    vPriv_insideException[KNB_CORES] = MCSET(false);

// Prototypes

#ifdef PRIVILEGED_USER_S
static          void    local_elevate(uintptr_t callAddress);
static  inline  bool    local_inHandlerMode(void);
#endif

/*
 * \brief Initialise the manager
 *
 * - This function initialises the "privileges" manager
 *   Before using the manager functions, it is necessary to
 *   call this function
 *
 *
 * \note This function does not return a value (None).
 *
 */
void    privileges_init(void) {

    DEBUG_KERN_TRACE("entry: ");

    DEBUG_KERN_TRACE("exit: OK");
}

/*
 * \brief Set the privilege mode
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t    status;
 *
 *    status = kern_setPrivilegeMode(KPROC_PRIVILEGED);
 *    ...
 *    code executed in privileged mode
 *    ...
 *    status = kern_setPrivilegeMode(KPROC_USER);
 * \endcode
 *
 * - This function allows to change the execution mode (Privileged / user)
 *
 * \param[in]   mode            KPROC_USER, Reduction the process rights in the user mode
 *                              KPROC_PRIVILEGED, Elevate the process rights in the privileged mode
 * \return      KERR_KERN_NOERR OK
 *
 */
int32_t kern_setPrivilegeMode([[maybe_unused]] uint8_t mode) {

    #ifdef PRIVILEGED_USER_S
    uint32_t    core;

    core = GET_RUNNING_CORE;

    const   bool    in_svc = vPriv_insideSVC[core];
    const   bool    in_exc = vPriv_insideException[core];

// Determine if the elevation request originates from an SVC or an exception.
// If so, enabling privileged mode is unnecessary.
//
// Handler mode is privileged by definition, and the nesting counter, the
// BPROC_PRIV_ELEVATED bit and CONTROL.nPRIV all belong to the interrupted
// thread. The two flags above do not cover every handler: the interrupt
// wrapper sets neither, yet calls kern_readTickCount() twice per interrupt.
// A pair run from there against a thread whose counter reads 0 ended with
// SET_USER_MODE and demoted that thread, which then faulted on its next
// kernel write; kern_killProcess() resets the dying process's descriptor
// before it leaves, and TIM7 can still interrupt it there (multiKill).

    if (in_svc || in_exc || local_inHandlerMode()) {
        return KERR_KERN_NOERR;
    }

    RIGHTS_ELEVATION;

// From this point, we are in hard-ioff state.
//
// If the process is already running in privileged mode, no need to re-enable it.

    if (vKern_runProc[core]->oSpecification.oMode == KPROC_PRIVILEGED) {
        INTERRUPTION_ON_HARD;
        return KERR_KERN_NOERR;
    }

    switch (mode) {
        case KPROC_PRIVILEGED: {
            vKern_runProc[core]->oInternal.oNestedPrivilege++;
            vKern_runProc[core]->oInternal.oState |= (1U<<BPROC_PRIV_ELEVATED);
            break;
        }
        case KPROC_USER: {
            vKern_runProc[core]->oInternal.oNestedPrivilege -= (vKern_runProc[core]->oInternal.oNestedPrivilege > 0U) ? 1U : 0U;
            if (vKern_runProc[core]->oInternal.oNestedPrivilege == 0U) {
                vKern_runProc[core]->oInternal.oState &= (uint16_t)~(1U<<BPROC_PRIV_ELEVATED);

                INTERRUPTION_ON_HARD;
                SET_USER_MODE;
                return KERR_KERN_NOERR;
            }

            break;
        }
        default: {

// Make MISRA happy :-)

            break;
        }
    }
    INTERRUPTION_ON_HARD;
    #endif

    return KERR_KERN_NOERR;
}

/*
 * \brief Elevate the privilege
 *
 * Call example in C:
 *
 * \code{.c} *
 *    kern_privilegeElevate();
 *    ...
 * \endcode
 *
 * - This is not a user call.
 * - Coming from the TRAP dispatcher.
 * - Set the privileged mode
 *
 *
 * \note This function does not return a value (None).
 *
 */
[[gnu::naked]]
void    kern_privilegeElevate(void) {

    #ifdef PRIVILEGED_USER_S

// Load the caller address into r0.
// GET_ADDRESS_ELEVATION_CALLER sets r0, which is then passed as the
// argument to CALL_FNCT_ELEVATION according to the Cortex ABI.

    GET_ADDRESS_ELEVATION_CALLER;
    CALL_FNCT_ELEVATION(local_elevate);

    KERN_RETURN_ELEVATION;
    #endif
}

// Local routines
// ==============

#ifdef PRIVILEGED_USER_S
[[gnu::noinline, gnu::used]]
static  void    local_elevate(uintptr_t callAddress) {
    extern  uintptr_t   priv_returnElevation;

    if (callAddress != (uintptr_t)&priv_returnElevation) {
        LOG(KFATAL_KERNEL, "priv: elevation forbidden");
        exit(EXIT_OS_PANIC_ELEVATION);
    }

    SET_PRIVILEGED_MODE;
    INTERRUPTION_OFF_HARD;
}

/*
 * \brief local_inHandlerMode
 *
 * - true when executing an exception or an interrupt handler
 * - IPSR is readable by MRS at any privilege level, unlike SCB->ICSR
 *   (IS_EXCEPTION), which faults when read from an unprivileged thread
 *
 */
[[gnu::always_inline]]
static  inline  bool    local_inHandlerMode(void) {

    #ifdef __ARM_ARCH
    const   uint32_t    ipsr = core_getIPSR();

    return ((ipsr & 0x1FFU) != 0U);

    #else
    return false;
    #endif
}
#endif
