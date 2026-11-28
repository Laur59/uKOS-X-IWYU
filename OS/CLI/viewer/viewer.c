/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Image viewer.
 *          This tool allows to send an image via the xfer manager.
 */

#include <stdint.h>
#include <stdio.h>

#include "modules.h"
#include "serial/serial.h"
#include "types.h"
#include "viewer/viewer_uvc0.h"

static  int32_t     prgm(uint32_t argc, const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Viewer,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_VIEWER,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    prgm,
    // Address of the clean code (clean the module)
    viewer_uvc0_clean,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    ((1U<<BSHOW) | (1U<<BEXE_CONSOLE)),
    // Execution cores
    0
);

/*
 * \brief main
 *
 * - Initialise the used libraries
 * - Launch all the processes
 * - Kill the "main". At this moment only the launched processes are executed
 *
 */
static  int32_t prgm(uint32_t argc, const char_t *argv[]) {
    int32_t     status;

    (void)dprintf(KSYST, "Viewer process launched.\n");

    status = viewer_uvc0(argc, argv);
    return status;
}
