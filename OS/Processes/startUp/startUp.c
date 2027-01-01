/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    startUp process; execute some important initialisations
 *          before jumping to the selected function.
 */

#include "startUp/startUp.h"

#include <stdint.h>
#include <stdlib.h>

#include "serial/serial.h"
#include "kern/kern.h"
#include "macros.h"
#include "macros_core_stackFrame.h"
// memo/memo.h is required for PROCESS_STACKMALLOC
#include "memo/memo.h"       // IWYU pragma: keep
#include "modules.h"
#include "os_errors.h"
#include "record/record.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "startUp      StartUp process of the system.            (c) EFr-2027";
#define aStrHelp    aStartUp_StrHelp

// This process has to run on the following cores:

#define KEXECUTION_CORE     ((1U<<BCORE_1) | (1U<<BCORE_0))

static  int32_t     prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    StartUp,
    // Family (defined in the module.h)
    KID_FAM_PROCESSES,
    // Module identifier (defined in the module.h)
    KNUM_STARTUP,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    prgm,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    (1U<<BSHOW),
    // Execution cores
    KEXECUTION_CORE
);

// Process specific
// ================

// ---------------------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrIden[]) = "Process_startUp";
STRG_LOC_CONST(aStrText[]) = "Process startUp: start of the system.     (c) EFr-2027";

// Prototypes

static  void    local_process(const void *argument);

// Stack size of the start-up process.
//
// The default suits a stub that prints no floating-point value. A variant whose
// stub_startUp.c does - Discovery_U5G9 prints the die temperature with %5.2f -
// has to raise it to KKERN_SZ_STACK_XLIB, because the C library's float
// formatter needs markedly more stack under LLVM libc than under picolibc or
// newlib, and overruns KKERN_SZ_STACK_LL. The symptom is a UsageFault with
// CFSR = 0x00100000 (STKOF) in Process_startUp, at the first float printed.

#ifndef KSTARTUP_SZ_STACK
#define KSTARTUP_SZ_STACK           KKERN_SZ_STACK_LL
#endif

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]) {
    proc_t  *process;

    PROCESS_STACKMALLOC(
        0,                                  // Index
        specification,                      // Specifications (just use specification_x)
        aStrText,                           // Info string (nullptr if anonymous)
        KSTARTUP_SZ_STACK,                  // KKERN_SZ_STACK_xx Stack size (number of words (machine size). _XL Extra large, _LL Large, _MM Medium, _SS Small)
        local_process,                      // Code of the process
        aStrIden,                           // Identifier (nullptr if anonymous)
        KSYST,                              // Default Serial Communication Manager (KDEF0, KURTx, KSYST, ...)
        KKERN_PRIORITY_LOW_14               // KKERN_PRIORITY_HIGH < Priority < KKERN_PRIORITY_LOW_14. KKERN_PRIORITY_LOW_15 is reserved for the idle process
    );

    if (kern_createProcess(&specification, nullptr, &process) != KERR_KERN_NOERR) { LOG(KFATAL_SYSTEM, "startup: create proc"); exit(EXIT_OS_PANIC); }

    LOG(KINFO_SYSTEM, "startup: process start-up launched");
    return EXIT_OS_SUCCESS_CLI;
}

// Local routines
// ==============

/*
 * \brief local_process
 *
 * - Start-up of the system
 *
 */
[[noreturn]]
static void local_process([[maybe_unused]] const void *argument) {

    stub_startUp_launch();
    exit(EXIT_OS_SUCCESS);
}
