/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Freeze the µKernel for gdb.
 *          - Freeze the uKernel in order to support gdb sessions
 *          - The gdb loaded application has to start with SET_INTERRUPTION
 */

#include <stdint.h>
#include <stdio.h>

#include "kern/kern.h"
#include "macros.h"
#include "macros_core_stackFrame.h"
#include "memo/memo.h"       // IWYU pragma: keep (for PROCESS_STACKMALLOC)
#include "modules.h"
#include "serial/serial.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "gdb          Support a gdb session.                    (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "gdb\n"
                                    "===\n\n"

                                    "This tool freezes the uKernel in order to support gdb sessions\n\n"

                                    "Input format:  gdb\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

static  int32_t     prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Gdb,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_GDB,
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

// CLI tool specific
// =================

// ---------------------------I-----------------------------------------I--------------I

STRG_LOC_STATI(vStrText[]) = "GDB process.                              (c) EFr-2026";
STRG_LOC_STATI(vStrIden[]) = "GDB_process";

// Prototypes

static  void    local_process(const void *argument);

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]) {
    proc_t  *process;

    (void)dprintf(KSYST, "Freeze the uKernel.\n");

    PROCESS_STACKMALLOC(
        // Index
        0,
        // Specifications (just use specification_x)
        specification,
        // Info string (nullptr if anonymous)
        vStrText,
        /* KKERN_SZ_STACK_xx Stack size (number of words (machine size).
           _XL Extra large, _LL Large, _MM Medium, _SS Small) */
        KKERN_SZ_STACK_LL,
        // Code of the process
        local_process,
        // Identifier (nullptr if anonymous)
        vStrIden,
        // Default Serial Communication Manager (KDEF0, KURTx, KSYST, ...)
        KSYST,
        /* KKERN_PRIORITY_HIGH < Priority < KKERN_PRIORITY_LOW_14.
           KKERN_PRIORITY_LOW_15 is reserved for the idle process */
        KKERN_PRIORITY_NORMAL_01
    );

    kern_suspendProcess(1000U);
    kern_createProcess(&specification, nullptr, &process);
    return EXIT_OS_SUCCESS_CLI;
}

// Local routines
// ==============

/*
 * \brief local_process
 *
 * - Freeze the µKernel for gdb
 *
 */
[[noreturn]]
static void local_process([[maybe_unused]] const void *argument) {

    (void)dprintf(KSYST, "\n\nOn the host open 2 terminal tabs:\n"
                   "(example for cortex based cpus)\n\n"
                   "- On T1: openocd-cortex -f gdb.cfg\n"
                   "- On T2: arm-none-eabi-gdb myPRGM.elf\n"
                   "- On T2: target extended-remote localhost:3333\n"
                   "- On T2: load\n\n");

    kern_suspendProcess(1000U);

    kern_criticalSection(KENTER_CRITICAL);
    while (true) { ; }
}
