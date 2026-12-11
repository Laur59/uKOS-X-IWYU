/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Test double for the storage manager: three RAM disks behind storage_*().
 */

#ifndef UKOS_FAKES_STORAGE_H
#define UKOS_FAKES_STORAGE_H    1

#include    <stdbool.h>
#include    <stdint.h>

#include    "storage/storage.h"

// One RAM disk per storage manager
// ================================
//
// diskio.c (Third_Parties/FatFs/Construction/System) is compiled for real and
// reaches the media only through storage_reserve / _initialise / _isPresent /
// _read / _write / _ioctl / _release. This file implements those seven over
// memory, so FatFs runs end to end on the host with nothing faked above the
// storage manager.
//
// The geometry mirrors the boards: 512-byte sectors on the two cards, 4096-byte
// sectors on the two serial flashes (KFLASH_xSPI_SZ_SECTOR), which is the only way to
// exercise the FF_MAX_SS != FF_MIN_SS arm of FatFs. The cards are 64 MiB, the
// smallest size FatFs will format as FAT32 with the options the fsys model
// passes; each flash is 2 MiB, which formats as FAT12. The memory is allocated
// on first access and zero-filled, so an untouched disk costs nothing and reads
// as unformatted.
//
// The reservation is modelled as a depth, not a lock: the real one is a
// recursive kernel mutex, so the process that leaks it can reserve again and
// only ANOTHER process blocks - forever, since diskio.c waits KWAIT_INFINITY.
// A host test has one process, so what it can assert is the depth after a call
// returns: anything but 0 is a reservation that will never be released.

typedef enum {
            KUKOS_DISK_SDCARD = 0U,
            KUKOS_DISK_SDNAND,
            KUKOS_DISK_FLASH0,
            KUKOS_DISK_FLASH1,
            KUKOS_DISK_NB
} ukos_diskId_t;

typedef struct {
            uint8_t     *oData;             // nullptr until first access
            uint32_t    oSectorSize;        // Bytes
            uint32_t    oNbSectors;
            bool        oAbsent;            // storage_isPresent() fails

            int32_t     oReserveDepth;      // reserves - releases
            uint32_t    oNbReserve;
            uint32_t    oNbRelease;
            uint32_t    oNbInitialise;
            uint32_t    oNbRead;
            uint32_t    oNbWrite;
            uint32_t    oNbIoctl;

// Failure injection: the Nth call (1-based) of that kind fails; 0 never does.

            uint32_t    oFailReadOnCall;
            uint32_t    oFailWriteOnCall;
            uint32_t    oFailIoctlOnCall;

// The last transfer, as storage_read / storage_write received it

            uint32_t    oLastSize;
            uint32_t    oLastSector;

// The specification storage_initialise received last

            void        *oLastSpecification;
} ukos_ramDisk_t;

extern  ukos_ramDisk_t  g_disk[KUKOS_DISK_NB];

// Change a disk's geometry. Only before its first access in a test.

extern  void    ukos_fake_setDiskGeometry(ukos_diskId_t disk, uint32_t sectorSize, uint32_t nbSectors);

// Direct access to the media, for tests that check what reached the disk.

extern  uint8_t *ukos_fake_diskData(ukos_diskId_t disk);

#endif
