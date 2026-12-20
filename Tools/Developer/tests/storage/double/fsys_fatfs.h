/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Double of the FatFs model's private header, for the manager suite.
 */

// fsys.c includes "fsys_fatfs.h" for the definition of fsysFile_t. The manager
// never looks inside it, so the double supplies an opaque one: it precedes the
// real header on the include path, as model_fsys.c_inc does, and keeps the
// manager suite independent of the FatFs sources.

#pragma once

#include    <stdint.h>

struct fsysFile {
            uint32_t    oCanary;
};
