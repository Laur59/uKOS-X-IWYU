/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Demo of a C application.
 * This application shows how to operate with the uKOS-X uKernel.
 */

/*!
 * \file
 * \ingroup app_sema
 * \brief This application shows how to operate with the uKOS uKernel.
 *
 *          Launch 1 processes:
 *
 *          - P0: Get the semaphore "urt0 - RX char", handle
 *                Waiting for the semaphore "urt0 - RX char", timeout 500-ms
 *                  - if triggered
 *                      - pulse on the LED 1
 *                  - else (timeout)
 *                      - Waiting for the remaining time
 *                      - pulse on the LED 1
 *                      - pulse on the LED 2
 *
 */

#include <inttypes.h>
#include <stdio.h>

#include "crt0.h"
#include "serial/serial.h"
#include "kern/kern.h"
#include "macros.h"
#include "macros_core.h"
#include "macros_core_stackFrame.h"
#include "memo/memo.h"
#include "led/led.h"
#include "modules.h"
#include "os_errors.h"
#include "record/record.h"
#include "types.h"

// The Firefly_H757 CM7 and the Pico2 (both cores) have no urt0: their console is the cdc0. TinyUSB signals
// per packet and nothing else reads the characters, so the process flushes
// them or the FIFO fills up and the events stop. The event is printed because
// the board has no LED 2, and its LED 1 is shared with the alive of the CM4.

#if defined(Firefly_H757_S) || defined(Pico2_rp2350_m33_S) || defined(Pico2_rp2350_rv32_S)
#include "cdc0/cdc0.h"

#define FLUSH                   cdc0_flush
#define KSERIAL_RX              KCDC0
#define SEMAPHORE               KCDC0_SEMAPHORE_RX

#else
#include "urt0/urt0.h"

#define FLUSH                   urt0_flush
#define KSERIAL_RX              KURT0
#define SEMAPHORE               KURT0_SEMAPHORE_RX
#endif

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "basic        Example of how to use semaphores.         (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "This is a romable C application\n"
                                    "===============================\n\n"

                                    "This user function module is a C written application.\n\n"

                                    "Input format:  basic\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

#ifdef ROMABLE_S

static  int32_t     prgm(uint32_t argc, const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Basic,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_ROMABLE_0,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    prgm,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    ((1U<<BSHOW) | (1U<<BEXE_CONSOLE)),
    // Execution cores
    0
);

#else
MODULE(
    // Module name (the first letter has to be upper case)
    UserAppl,
    // Family (defined in the module.h)
    KID_FAM_APPLICATIONS,
    // Module identifier (defined in the module.h)
    KNUM_APPLICATION,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    aStart,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    ((1U<<BSHOW) | (1U<<BEXE_CONSOLE)),
    // Execution cores
    0
);
#endif

/*
 * \brief aProcess 0
 *
 * - P0: Get the semaphore "urt0 - RX char", handle
 *       Waiting for the semaphore "urt0 - RX char", timeout 500-ms
 *          - if triggered
 *              - pulse on the LED 1
 *          - else (timeout)
 *              - Waiting for the remaining time
 *              - pulse on the LED 1
 *              - pulse on the LED 2
 *
 */
[[noreturn]]
static void aProcess_0([[maybe_unused]] const void *argument) {
    int32_t     status;
    sema_t      *semaphore;

    while (kern_getSemaphoreById(SEMAPHORE, &semaphore) != KERR_KERN_NOERR) { kern_suspendProcess(1U); }
    FLUSH();

    while (true) {
        status = kern_waitSemaphore(semaphore, 500U);

// Maintains the sampling rate always @ 500-ms
// Thanks to the kern_suspendProcess(KWAIT_REMAINING_TIMEOUT);

        if (status == KERR_KERN_NOERR) {

// An event occurred after xx ms.
// To maintain a sampling interval of 500 ms, we must wait another (500 - xx) ms.
// This is achieved by calling kern_suspendProcess(KWAIT_REMAINING_TIMEOUT).
// IMPORTANT: No code that could suspend the process may be executed
// between kern_waitSemaphore() and kern_suspendProcess(KWAIT_REMAINING_TIMEOUT)!

            kern_suspendProcess(KWAIT_REMAINING_TIMEOUT);
            FLUSH();

            #if (defined(Firefly_H757_S))
            (void)dprintf(KSERIAL_RX, "RX event\n");
            #endif

            led_on(KLED_1);
            led_on(KLED_2);
            kern_suspendProcess(50U);
            led_off(KLED_1);
            led_off(KLED_2);
            (void)dprintf(KSYST, "Synchro ...\n");
        }
        else {

// Timeout of 500-ms (stable)

            led_on(KLED_1);
            kern_suspendProcess(50U);
            led_off(KLED_1);
        }
    }
}

/*
 * \brief main
 *
 * - Initialise the used libraries
 * - Launch all the processes
 * - Kill the "main". At this moment only the launched processes are executed
 *
 */
MAIN_ENTRY(argc, argv[]) {
                    proc_t      *process_0;

    #if (defined(Firefly_H757_S))
    static  const   cdcxCnf_t   configureRX = {
                                    .oKernSync = ((uint32_t)1U<<(uint32_t)BSERIAL_SEMAPHORE_RX)
                                };

    #else
    static  const   urtxCnf_t   configureRX = {
                                    .oNBBits   = KSERIAL_NB_BITS_8,
                                    .oStopBits = KSERIAL_STOPBITS_1,
                                    .oParity   = KSERIAL_PARITY_NONE,
                                    .oBaudRate = KSERIAL_BAUDRATE_DEFAULT,
                                    .oKernSync = ((uint32_t)1U<<(uint32_t)BSERIAL_SEMAPHORE_RX)
                                };
    #endif

    kern_suspendProcess(100U);
    serial_configure(KSERIAL_RX, &configureRX);
    serial_flush(KSERIAL_RX);

// ---------------------------------I-----------------------------------------I--------------I

    STRG_LOC_CONST(aStrIden_0[]) = "Process_User_0";
    STRG_LOC_CONST(aStrText_0[]) = "Process user 0.                           (c) EFr-2026";

// Specifications for the processes

    PROCESS_STACKMALLOC(
        0,                                  // Index
        specification_0,                    // Specifications (just use specification_x)
        aStrText_0,                         // Info string (nullptr if anonymous)
        KKERN_SZ_STACK_MM,                  // KKERN_SZ_STACK_xx Stack size (number of words (machine size). _XL Extra large, _LL Large, _MM Medium, _SS Small)
        aProcess_0,                         // Code of the process
        aStrIden_0,                         // Identifier (nullptr if anonymous)
        KSYST,                              // Default Serial Communication Manager (KDEF0, KURTx, KSYST, ...)
        KKERN_PRIORITY_LOW_01               // KKERN_PRIORITY_HIGH < Priority < KKERN_PRIORITY_LOW_14. KKERN_PRIORITY_LOW_15 is reserved for the idle process
    );

    if (kern_createProcess(&specification_0, nullptr, &process_0) != KERR_KERN_NOERR) { LOG(KFATAL_USER, "Create proc"); return EXIT_OS_FAILURE; }

// Do not return with "EXIT_OS_SUCCESS_CLI" because the "console" uses the same manager

    LOG(KINFO_USER, "Application launched, kill the console");
    return EXIT_OS_SUCCESS;
}
