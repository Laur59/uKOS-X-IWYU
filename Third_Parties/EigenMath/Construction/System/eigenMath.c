/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    microPython library.
 *          uKOS-X interface for EigenMath.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "defs.h"
#include "eigenMath.h"
#include "eigenMath_version.h"
#include "ip.h"
#include "kern/kern.h"
#include "macros.h"
#include "modules.h"
#include "os_errors.h"
#include "prototypes.h"
#include "serial/serial.h"
#include "text/text.h"
#include "types.h"

// Library specific
// ================

#define KSZ_INPUT       256u        // Size of the EigenMath input buffer

STRG_LOC_CONST(aStrTerminated[]) = "quit";

static  char_t  *vCasOutput = nullptr;
static  size_t  vCasSize    = 0;

// Prototypes

extern  void    run(char_t *buf);

/*
 * \brief Configure the eigenMath manager
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t           status;
 * eigenMathCnf_t    configure;
 *
 *    configure.oSize = 90000;
 *    configure.oMemory = (uint8_t *)memo_malloc(KMEMO_ALIGN_8, configure.oSize, "eigenMath");
 *    if (configure.oMemory == 0) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 *
 *    status = eigenMath_configure(&configure);
 * \endcode
 *
 * \param[in]   *configure              Ptr on the configuration buffer
 * \return      KERR_EIGENMATH_NOERR    OK
 *
 */
int32_t eigenMath_configure(eigenMathCnf_t *configure) {

    kern_setPrivilegeMode(KPROC_PRIVILEGED);

    (void)dprintf(KSYST, "\nuKOS interface for EigenMath (https://georgeweigt.github.io)\n");
    (void)dprintf(KSYST, "%s\n", UKOS_PACK_NAME);
    (void)dprintf(KSYST, "Built with %s and %s\n\n", KEIGENMATH_VERSION, KEIGENMATH_HASH);

    vCasOutput = (char_t *)configure->oMemory;
    vCasSize   = configure->oSize;

    kern_setPrivilegeMode(KPROC_USER);
    return (KERR_EIGENMATH_NOERR);
}

/*
 * \brief Exchange data with the eigenMath manager
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     myRoutine [] = "d(x^3)\n";
 *
 *    status = eigenMath_exchangeData(myRoutine);
 * \endcode
 *
 * \param[in]   *eigenProgram           Ptr on the ascii script / program
 * \return      KERR_EIGENMATH_NOERR    OK
 *
 */
int32_t eigenMath_exchangeData(const char *eigenProgram) {
    char_t              ascii[KSZ_INPUT + 1];
    size_t              size;
    serialManager_t     serialManager;
    bool                terminate = false;
    proc_t              *process;

    kern_setPrivilegeMode(KPROC_PRIVILEGED);

    kern_getProcessRun(&process);
    kern_getSerialForProcess(process, &serialManager);

    if (eigenProgram == nullptr) {

// Command line interpreter
// ------------------------

        while (terminate == false) {
            text_waitString(serialManager, ascii, (KSZ_INPUT - 4));

// Check the "quit"

            terminate = (strcmp(ascii, aStrTerminated) == 0);
            if (terminate == false) {
                size = strlen(ascii);
                ascii[size] = '\r'; ascii[size + 1] = '\n'; ascii[size + 2] = '\0';
                run((char_t *)ascii);
            }
        }

        kern_setPrivilegeMode(KPROC_USER);
        return (KERR_EIGENMATH_NOERR);
    }

// Script / program interpreter
// ----------------------------

    run((char_t *)eigenProgram);

    kern_setPrivilegeMode(KPROC_USER);
    return (KERR_EIGENMATH_NOERR);
}

// Local routines
// ==============

void    printbuf(char_t *s, int color) {

    (void)snprintf(vCasOutput, vCasSize, "%s", s);

// The blue is replaced by the green

    switch (color) {
        case BLUE: { (void)dprintf(KSYST, "%c[32m%s%c[0m", 0x1B, vCasOutput, 0x1B); break; }
        case RED:  { (void)dprintf(KSYST, "%c[31m%s%c[0m", 0x1B, vCasOutput, 0x1B); break; }
        default:   { (void)dprintf(KSYST, "%s", vCasOutput);                        break; }
    }
}

// Upstream's readfile.c needs open(), lseek() and read(). uKOS-X has no such file
// layer: run("file") reports that the file cannot be read

char    *readfile(char *filename) {

    (void)filename;

    return (nullptr);
}

void    display(void) {

    fmt();
}

void    eval_draw(struct atom *p1) {

    (void)p1;

    push_symbol(NIL);
}

void    eval_exit(struct atom *p1) {

    (void)p1;

    push_symbol(NIL);
}
