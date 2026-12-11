/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Spurious exception and interrupt handler — public API.
 */

#pragma once

#include <stdint.h>

#include "macros_soc.h"      // KNB_CORES
#include "Registers/soc_vectors.h"   // KNB_EXCEPTIONS, KNB_INTERRUPTIONS

#ifdef __cplusplus
extern  "C" {
#endif

// Public variables
// ----------------

extern  uintptr_t   vVectors[KNB_EXCEPTIONS + KNB_INTERRUPTIONS];
extern  void    (*vExce_indExcVectors[KNB_CORES][KNB_EXCEPTIONS])(void);
extern  void    (*vExce_indIntVectors[KNB_CORES][KNB_INTERRUPTIONS])(void);

// Prototypes
// ----------

extern  void    exce_init(void);    // NOLINT(readability-redundant-declaration): also in crt0.h, the only declaration on SoCs without soc_vectors.h (K210)

#ifdef __cplusplus
}
#endif
