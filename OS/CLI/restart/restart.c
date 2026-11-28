/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Make a restart.
 */

#include <stdint.h>
#include <stdio.h>

#include "kern/kern.h"
#include "machine/machine.h"
#include "macros.h"
#include "modules.h"
#include "serial/serial.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "restart      Make a restart.                           (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "Make a restart\n"
                                    "==============\n\n"

                                    "This tool makes a restart.\n\n"

                                    "Input format:  restart\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

static  int32_t     prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Restart,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_RESTART,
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

#define KWAIT_05S   500U

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]) {

    (void)dprintf(KSYST, "System restart.\n");

    kern_suspendProcess(KWAIT_05S);
    machine_restart();
    return EXIT_OS_SUCCESS_CLI;
}
