/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    header for FatFs library.
 *          uKOS-X interface for FatFs (www.elm-chan.org).
 */

#include    "macros.h"
#include    "types.h"
#include    "modules.h"
#include    "ip.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "FatFs        Third party FatFs library.                (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "FatFs library\n"
                                    "=============\n\n"

                                    "This library ...\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

MODULE(
    // Module name (the first letter has to be upper case)
    HeaderFatFs,
    // Family (defined in the module.h)
    KID_FAM_THIRD_PARTIES,
    // Module identifier (defined in the module.h)
    KNUM_FATFS,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    nullptr,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    (1U<<BSHOW),
    // Execution cores
    0
);
