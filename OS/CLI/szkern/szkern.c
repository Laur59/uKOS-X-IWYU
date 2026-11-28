/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Give the uKernel memory footprint.
 */

#include <inttypes.h>
#include <stdio.h>

#include "kern/kern.h"
#include "kern/private/private_mailboxes.h"  // IWYU pragma: keep (for sizeof(mbox_t))
#include "kern/private/private_mutexes.h"    // IWYU pragma: keep (for sizeof(mutx_t))
#if (KKERN_NB_POOLS > 0)
#include "kern/private/private_pools.h"      // IWYU pragma: keep (for sizeof(pool_t))
#endif
#include "kern/private/private_semaphores.h" // IWYU pragma: keep (for sizeof(sema_t))
#if (KKERN_NB_SIGNALS > 0)
#include "kern/private/private_signals.h"    // IWYU pragma: keep (for sizeof(signgrp_t))
#endif
#if (KKERN_NB_SIGNALS > 0)
#include "kern/private/private_softwareTimer.h"  // IWYU pragma: keep (for sizeof(stim_t))
#endif
#include "linker.h"
#include "macros.h"
#include "macros_core_stackFrame.h"
#include "modules.h"
#include "serial/serial.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "szkern       Give the uKernel memory footprint.        (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "Give the uKernel memory footprint\n"
                                    "=================================\n\n"

                                    "This tool displays information about the uKernel memory\n"
                                    "footprint.\n\n"

                                    "Input format:  szkern\n"
                                    "Output format: uKernel objects\n\n"

                                    "               Number of objects          m, object size n\n\n"

                                    "               uKernel memory footprint including the daemons stacks\n"
                                    "               Section text:      addr = 0x********, size = 0x********  xyz-K\n"
                                    "               Section rodata:    addr = 0x********, size = 0x********  xyz-K\n"
                                    "               Section data:      addr = 0x********, size = 0x********  xyz-K\n"
                                    "               section bss:       addr = 0x********, size = 0x********  xyz-K\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

static  int32_t     prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Szkern,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_SZ_KERN,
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

#define local_linker_stTEXT_KERN_p      linker_stTEXT_KERN_p
#define local_linker_enTEXT_KERN_p      linker_enTEXT_KERN_p
#define local_linker_stRODATA_KERN_p    linker_stRODATA_KERN_p
#define local_linker_enRODATA_KERN_p    linker_enRODATA_KERN_p
#define local_linker_stDATA_KERN_p      linker_stDATA_KERN_p
#define local_linker_enDATA_KERN_p      linker_enDATA_KERN_p
#define local_linker_stBSS_KERN_p       linker_stBSS_KERN_p
#define local_linker_enBSS_KERN_p       linker_enBSS_KERN_p

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm([[maybe_unused]] uint32_t argc, [[maybe_unused]] const char_t *argv[]) {
    uint16_t    nbDeamons = 2U;
    int32_t     szTEXT, szRODATA, szDATA, szBSS;
    float64_t   szTEXT_f, szRODATA_f, szDATA_f, szBSS_f;

    #if (KKERN_WITH_STATISTICS_S == true)
    nbDeamons += 1U;
    #endif

    szTEXT   = (int32_t)((uintptr_t)local_linker_enTEXT_KERN_p   - (uintptr_t)local_linker_stTEXT_KERN_p);
    szRODATA = (int32_t)((uintptr_t)local_linker_enRODATA_KERN_p - (uintptr_t)local_linker_stRODATA_KERN_p);
    szDATA   = (int32_t)((uintptr_t)local_linker_enDATA_KERN_p   - (uintptr_t)local_linker_stDATA_KERN_p);
    szBSS    = (int32_t)((uintptr_t)local_linker_enBSS_KERN_p    - (uintptr_t)local_linker_stBSS_KERN_p)
             + (int32_t)(nbDeamons * (KKERN_SZ_STACK_SS * sizeof(uintptr_t)));

    szTEXT_f   = (float64_t)szTEXT   / 1024.0;
    szRODATA_f = (float64_t)szRODATA / 1024.0;
    szDATA_f   = (float64_t)szDATA   / 1024.0;
    szBSS_f    = (float64_t)szBSS    / 1024.0;

    (void)dprintf(KSYST, "uKernel memory footprint information.\n");

    #if (KKERN_WITH_STATISTICS_S == true)
    (void)dprintf(KSYST, "uKernel objects - statistics on\n\n");

    #else
    (void)dprintf(KSYST, "uKernel objects - statistics off\n\n");
    #endif

// %u throughout, on values cast to unsigned int: the counts are unsigned int
// constants by default but plain int where a variant overrides them (-D),
// nbDeamons is a uint16_t and sizeof a size_t. %d and PRIu16 matched none of
// them in every configuration

    (void)dprintf(KSYST, "Number of daemons          %3u\n",
                  (unsigned int)nbDeamons);
    (void)dprintf(KSYST, "Number of processes        %3u, object size %4u [Bytes]\n",
                  KKERN_NB_PROCESSES - nbDeamons, (unsigned int)sizeof(proc_t));
    (void)dprintf(KSYST, "Number of mailboxes        %3u, object size %4u [Bytes]\n",
                  KKERN_NB_MAILBOXES,             (unsigned int)sizeof(mbox_t));
    (void)dprintf(KSYST, "Number of semaphores       %3u, object size %4u [Bytes]\n",
                  KKERN_NB_SEMAPHORES,            (unsigned int)sizeof(sema_t));
    (void)dprintf(KSYST, "Number of mutex            %3u, object size %4u [Bytes]\n",
                  KKERN_NB_MUTEXES,               (unsigned int)sizeof(mutx_t));
    (void)dprintf(KSYST, "Number of signals (x32)    %3u, object size %4u [Bytes]\n",
                  KKERN_NB_SIGNALS,               (unsigned int)sizeof(sign_t));

    #if (KKERN_NB_SOFTWARE_TIMERS > 0)
    (void)dprintf(KSYST,
                  "Number of software timers  %3u, object size %4u [Bytes]\n",
                  KKERN_NB_SOFTWARE_TIMERS,       (unsigned int)sizeof(stim_t));
    #endif

    #if (KKERN_NB_POOLS > 0)
    (void)dprintf(KSYST,
                  "Number of pools            %3u, object size %4u [Bytes]\n",
                  KKERN_NB_POOLS,                 (unsigned int)sizeof(pool_t));
    #endif

    #if (KKERN_NB_PRECISE_SIGNALS > 0)
    (void)dprintf(KSYST,
                  "Number of precise signals  %3u, object size %4u [Bytes]\n",
                  KKERN_NB_PRECISE_SIGNALS,       (unsigned int)sizeof(prcs_t));
    #endif

    (void)dprintf(KSYST, "\nuKernel memory footprint including the daemons stacks\n");
    (void)dprintf(KSYST,
                  "Section text:      addr = 0x%016"PRIXPTR", size = 0x%08"PRIX32" %5.2f [KBytes]\n",
                  (uintptr_t)local_linker_stTEXT_KERN_p,   szTEXT,   szTEXT_f);
    (void)dprintf(KSYST,
                  "Section rodata:    addr = 0x%016"PRIXPTR", size = 0x%08"PRIX32" %5.2f [KBytes]\n",
                  (uintptr_t)local_linker_stRODATA_KERN_p, szRODATA, szRODATA_f);
    (void)dprintf(KSYST,
                  "Section data:      addr = 0x%016"PRIXPTR", size = 0x%08"PRIX32" %5.2f [KBytes]\n",
                  (uintptr_t)local_linker_stDATA_KERN_p,   szDATA,   szDATA_f);
    (void)dprintf(KSYST,
                  "Section bss:       addr = 0x%016"PRIXPTR", size = 0x%08"PRIX32" %5.2f [KBytes]\n\n",
                  (uintptr_t)local_linker_stBSS_KERN_p,    szBSS,    szBSS_f);
    return EXIT_OS_SUCCESS_CLI;
}
