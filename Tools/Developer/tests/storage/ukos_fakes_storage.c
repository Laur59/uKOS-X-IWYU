/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Test double for the storage manager: three RAM disks behind storage_*().
 */

#include    "ukos_fakes_storage.h"

#include    <stdbool.h>
#include    <stdint.h>
#include    <stdlib.h>
#include    <string.h>

#include    "os_errors.h"
#include    "storage/storage.h"
#include    "types.h"
#include    "ukos_test.h"

ukos_ramDisk_t  g_disk[KUKOS_DISK_NB];

// Local routines
// ==============

/*
 * \brief Map a manager to its disk
 *
 */
static  ukos_ramDisk_t  *local_disk(storage_manager_t manager) {

    switch (manager) {
        case KSDCARD: { return &g_disk[KUKOS_DISK_SDCARD]; }
        case KSDNAND: { return &g_disk[KUKOS_DISK_SDNAND]; }
        case KFLASH0: { return &g_disk[KUKOS_DISK_FLASH0]; }
        case KFLASH1: { return &g_disk[KUKOS_DISK_FLASH1]; }
        default:      { return nullptr;                    }
    }
}

/*
 * \brief The media, allocated on first access
 *
 */
static  uint8_t *local_media(ukos_ramDisk_t *disk) {

    if (disk->oData == nullptr) {
        disk->oData = (uint8_t *)calloc((size_t)disk->oNbSectors, (size_t)disk->oSectorSize);
        if (disk->oData == nullptr) {
            abort();
        }
    }
    return disk->oData;
}

/*
 * \brief A transfer must cover whole sectors and stay on the media
 *
 */
static  bool    local_inRange(const ukos_ramDisk_t *disk, uint32_t size, uint32_t sector) {
    uint64_t    end;

    if ((size == 0U) || ((size % disk->oSectorSize) != 0U)) {
        return false;
    }

    end = (uint64_t)sector * disk->oSectorSize + size;
    return (end <= ((uint64_t)disk->oNbSectors * disk->oSectorSize));
}

// The storage manager
// ===================

int32_t storage_reserve(storage_manager_t manager, [[maybe_unused]] reserveMode_t reserveMode,
                        [[maybe_unused]] uint32_t timeout) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbReserve++;
    disk->oReserveDepth++;
    return KERR_STORAGE_NOERR;
}

int32_t storage_release(storage_manager_t manager, [[maybe_unused]] reserveMode_t reserveMode) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbRelease++;
    disk->oReserveDepth--;
    return KERR_STORAGE_NOERR;
}

int32_t storage_initialise(storage_manager_t manager, void *specification) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbInitialise++;
    disk->oLastSpecification = specification;
    return (disk->oAbsent) ? KERR_STORAGE_CANRE : KERR_STORAGE_NOERR;
}

int32_t storage_isPresent(storage_manager_t manager) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    return (disk->oAbsent) ? KERR_STORAGE_CANRE : KERR_STORAGE_NOERR;
}

int32_t storage_read(storage_manager_t manager, uint8_t *buffer, uint32_t size, uint32_t sector) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbRead++;
    disk->oLastSize   = size;
    disk->oLastSector = sector;

    if ((disk->oNbRead == disk->oFailReadOnCall) || !local_inRange(disk, size, sector)) {
        return KERR_STORAGE_TRANT;
    }

    (void)memcpy(buffer, local_media(disk) + (size_t)sector * disk->oSectorSize, size);
    return KERR_STORAGE_NOERR;
}

int32_t storage_write(storage_manager_t manager, const uint8_t *buffer, uint32_t size, uint32_t sector) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbWrite++;
    disk->oLastSize   = size;
    disk->oLastSector = sector;

    if ((disk->oNbWrite == disk->oFailWriteOnCall) || !local_inRange(disk, size, sector)) {
        return KERR_STORAGE_TRANT;
    }

    (void)memcpy(local_media(disk) + (size_t)sector * disk->oSectorSize, buffer, size);
    return KERR_STORAGE_NOERR;
}

// The widths follow the board models (Generic/Models/model_flash_spi.c_inc):
// the sector size is a uint16_t, the count and the block size uint32_t.

int32_t storage_ioctl(storage_manager_t manager, storageIoctl_t command, void *buffer) {
    ukos_ramDisk_t  *disk = local_disk(manager);

    if (disk == nullptr) { return KERR_STORAGE_NODEV; }

    disk->oNbIoctl++;
    if (disk->oNbIoctl == disk->oFailIoctlOnCall) {
        return KERR_STORAGE_TRANT;
    }

    switch (command) {
        case KGET_CNTRL_SYNC:   {                                                    break; }
        case KGET_SECTOR_COUNT: { *(uint32_t *)buffer = disk->oNbSectors;            break; }
        case KGET_SECTOR_SIZE:  { *(uint16_t *)buffer = (uint16_t)disk->oSectorSize; break; }
        case KGET_BLOCK_SIZE:   { *(uint32_t *)buffer = 1U;                          break; }
        case KGET_CTRL_TRIM:    {                                                    break; }
        default:                { return KERR_STORAGE_GEERR;                                }
    }
    return KERR_STORAGE_NOERR;
}

// Test API
// ========

void    ukos_fake_setDiskGeometry(ukos_diskId_t disk, uint32_t sectorSize, uint32_t nbSectors) {

    free(g_disk[disk].oData);
    g_disk[disk].oData       = nullptr;
    g_disk[disk].oSectorSize = sectorSize;
    g_disk[disk].oNbSectors  = nbSectors;
}

uint8_t *ukos_fake_diskData(ukos_diskId_t disk) {

    return local_media(&g_disk[disk]);
}

// Reset
// =====

/*
 * \brief Blank disks and default geometry for every test
 *
 */
static  void    local_reset(void) {

    for (uint32_t i = 0U; i < (uint32_t)KUKOS_DISK_NB; i++) {
        free(g_disk[i].oData);
    }
    (void)memset(&g_disk[0], 0, sizeof(g_disk));

    g_disk[KUKOS_DISK_SDCARD] = (ukos_ramDisk_t){ .oSectorSize = 512U,  .oNbSectors = 131072U };
    g_disk[KUKOS_DISK_SDNAND] = (ukos_ramDisk_t){ .oSectorSize = 512U,  .oNbSectors = 131072U };
    g_disk[KUKOS_DISK_FLASH0] = (ukos_ramDisk_t){ .oSectorSize = 4096U, .oNbSectors = 512U    };
    g_disk[KUKOS_DISK_FLASH1] = (ukos_ramDisk_t){ .oSectorSize = 4096U, .oNbSectors = 512U    };
}

__attribute__((constructor)) static void local_register(void) {

    local_reset();
    ukos_t_addResetHook(local_reset);
}
