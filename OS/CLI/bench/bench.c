/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    System benches.
 *
 *          Launch 1 processes:
 *
 *          - P0: bench performance
 */

#include "bench.h"

#include <stdio.h>
#include <stdint.h>

#include "kern/kern.h"
#include "macros.h"
#include "macros_core.h"
#include "modules.h"
#include "serial/serial.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "bench        CPU core performance benches.             (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "The CPU cores benches\n"
                                    "=====================\n\n"

                                    "This tool performs some benches to figure-out the real\n"
                                    "CPU performances\n\n"

                                    "Input format:  bench\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

static  int32_t     prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Bench,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_BENCH,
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

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]) {
    int32_t     status = EXIT_OS_SUCCESS_CLI;
    priority_t  priority;
    proc_t      *process;

    PRIVILEGE_ELEVATE;

    (void)dprintf(KSYST, "System bench.\n");

// Save the priority & make the process realtime

    kern_getProcessRun(&process);
    kern_getPriority(process, &priority);
    kern_setPriority(process, KKERN_PRIORITY_HIGH_01);

    if (!bench_00() ||
        !bench_01() ||
        !bench_02() ||
        !bench_03() ||
        !bench_04() ||
        !bench_05()) {
            status = EXIT_OS_FAILURE;
    }

    if (status != EXIT_OS_SUCCESS_CLI) { (void)dprintf(KSYST, "Not enough memory.\n"); }

// Give the console back with its original priority and privilege, whatever happened:
// a failed bench used to return with both still raised, and even a successful run
// left the console privileged, skipping every user-mode MPU check afterwards

    kern_setPriority(process, priority);
    PRIVILEGE_RESTORE;
    return status;
}
