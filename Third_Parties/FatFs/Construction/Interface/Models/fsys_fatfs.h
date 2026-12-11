/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    private definition of FatFs.
 */

#pragma once

#include    <stdint.h>

#include    "ff.h"

/*!
 * \addtogroup Lib_storages
 */
/**@{*/

/*!
 * \defgroup fsys_fatfs Fsys_fatfs
 *
 * \brief Fsys_fatfs
 *
 * Storage management
 *
 * @{
 */

// fsys volume
// -----------

typedef struct  fsysVolume  fsysVolume_t;

struct fsysVolume {
    FATFS       oFs;                                            // File system
    uint32_t    oMountCount;                                    // Number of mounts
    uint32_t    oOpenCount;                                     // Number of opens
};

// fsys file
// ---------

typedef struct  fsysFile    fsysFile_t;

struct  fsysFile {
    FIL             oFile;                                      // FatFs file object
    bool            oOpened;                                    // File is open
    fsysVolume_t    *oVolume;                                   // Associated volume
};

/**@}*/
/**@}*/
