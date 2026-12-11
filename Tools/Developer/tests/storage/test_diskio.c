/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Host unit tests for the FatFs port: diskio.c and ffsystem.c.
 *
 * Storage tier. Third_Parties/FatFs/Construction/System holds the two files
 * that connect FatFs to uKOS-X, and every fs and fsys operation goes through
 * them. diskio.c maps drives 0/1/2/3 to the sdcard, sdnand, flash0 and flash1
 * storage managers and brackets every access with storage_reserve / storage_release;
 * ffsystem.c gives FatFs its per-volume kernel mutexes and its LFN buffers.
 *
 * The disk_* functions are called directly here, so each arm can be driven on
 * its own; the storage manager underneath is storage/ukos_fakes_storage.c.
 */

#include    <stdbool.h>
#include    <stdint.h>
#include    <stdlib.h>
#include    <string.h>
#include    <time.h>

#include    "ff.h"                  // before diskio.h, which is not self-contained (upstream)
#include    "diskio.h"
#include    "exit_codes.h"
#include    "kern/kern.h"
#include    "kern/private/private_mutexes.h"
#include    "storage/storage.h"
#include    "types.h"
#include    "ukos_fakes.h"
#include    "ukos_fakes_kernenv.h"
#include    "ukos_fakes_storage.h"
#include    "ukos_storage_fixture.h"
#include    "ukos_test.h"

// diskio.c passes FatFs's ioctl command straight to storage_ioctl() with a
// cast, so the two numberings must agree. A compile-time guard, since a
// mismatch would only show on a board as a wrong sector count.

static_assert(CTRL_SYNC        == (int)KGET_CNTRL_SYNC,   "diskio: CTRL_SYNC");
static_assert(GET_SECTOR_COUNT == (int)KGET_SECTOR_COUNT, "diskio: GET_SECTOR_COUNT");
static_assert(GET_SECTOR_SIZE  == (int)KGET_SECTOR_SIZE,  "diskio: GET_SECTOR_SIZE");
static_assert(GET_BLOCK_SIZE   == (int)KGET_BLOCK_SIZE,   "diskio: GET_BLOCK_SIZE");
static_assert(CTRL_TRIM        == (int)KGET_CTRL_TRIM,    "diskio: CTRL_TRIM");

enum { KDRV_SDCARD = 0, KDRV_SDNAND = 1, KDRV_FLASH0 = 2, KDRV_FLASH1 = 3, KDRV_NONE = 4 };

// ffsystem.c's four mutex primitives are FatFs's, declared in ff.h.

// ============================================================================
// Drive mapping and transfers
// ============================================================================

TEST(diskio_drives_map_to_the_storage_managers) {
    uint32_t    count = 0U;

    ukos_storage_setup();

    EXPECT_EQ_I(disk_ioctl(KDRV_SDCARD, GET_SECTOR_COUNT, &count), RES_OK);
    EXPECT_EQ_U(count, g_disk[KUKOS_DISK_SDCARD].oNbSectors);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_SDCARD].oNbIoctl, 1U);

    EXPECT_EQ_I(disk_ioctl(KDRV_SDNAND, GET_SECTOR_COUNT, &count), RES_OK);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_SDNAND].oNbIoctl, 1U);

    EXPECT_EQ_I(disk_ioctl(KDRV_FLASH0, GET_SECTOR_COUNT, &count), RES_OK);
    EXPECT_EQ_U(count, g_disk[KUKOS_DISK_FLASH0].oNbSectors);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbIoctl, 1U);

    EXPECT_EQ_I(disk_ioctl(KDRV_FLASH1, GET_SECTOR_COUNT, &count), RES_OK);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH1].oNbIoctl, 1U);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbIoctl, 1U);

    ukos_storage_teardown();
}

TEST(diskio_unknown_drive) {
    uint8_t     buffer[512];
    uint32_t    count;

    ukos_storage_setup();

    EXPECT_EQ_U(disk_status(KDRV_NONE),                  STA_NODISK);
    EXPECT_EQ_U(disk_initialize(KDRV_NONE),              STA_NOINIT);
    EXPECT_EQ_I(disk_read(KDRV_NONE, buffer, 0U, 1U),    RES_PARERR);
    EXPECT_EQ_I(disk_write(KDRV_NONE, buffer, 0U, 1U),   RES_PARERR);
    EXPECT_EQ_I(disk_ioctl(KDRV_NONE, GET_SECTOR_COUNT, &count), RES_PARERR);

    ukos_storage_teardown();
}

// storage_read() and storage_write() take the size in BYTES and the position
// in SECTORS: count * sector size, and the LBA unchanged.

TEST(diskio_transfers_whole_sectors) {
    uint8_t     out[2U * 4096U];
    uint8_t     in[2U * 4096U];

    ukos_storage_setup();

    for (size_t i = 0U; i < sizeof(out); i++) {
        out[i] = (uint8_t)(i * 7U);
    }

    EXPECT_EQ_I(disk_write(KDRV_FLASH0, out, 5U, 2U), RES_OK);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oLastSector, 5U);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oLastSize,   2U * 4096U);
    EXPECT_TRUE(memcmp(ukos_fake_diskData(KUKOS_DISK_FLASH0) + (5U * 4096U), out, sizeof(out)) == 0);

    (void)memset(in, 0, sizeof(in));
    EXPECT_EQ_I(disk_read(KDRV_FLASH0, in, 5U, 2U), RES_OK);
    EXPECT_TRUE(memcmp(in, out, sizeof(in)) == 0);

    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH0].oReserveDepth, 0);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbReserve, 2U);

    ukos_storage_teardown();
}

TEST(diskio_status_and_initialise) {

    ukos_storage_setup();

    EXPECT_EQ_U(disk_initialize(KDRV_SDCARD), 0U);
    EXPECT_EQ_U(disk_status(KDRV_SDCARD),     0U);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_SDCARD].oNbInitialise, 1U);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_SDCARD].oReserveDepth, 0);

// Each card gets its own specification block; the flashes take none.

    EXPECT_EQ_U(disk_initialize(KDRV_SDNAND), 0U);
    EXPECT_EQ_U(disk_initialize(KDRV_FLASH0), 0U);
    EXPECT_EQ_U(disk_initialize(KDRV_FLASH1), 0U);
    EXPECT_TRUE(g_disk[KUKOS_DISK_SDCARD].oLastSpecification != nullptr);
    EXPECT_TRUE(g_disk[KUKOS_DISK_SDNAND].oLastSpecification != nullptr);
    EXPECT_TRUE(g_disk[KUKOS_DISK_SDCARD].oLastSpecification != g_disk[KUKOS_DISK_SDNAND].oLastSpecification);
    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH0].oNbInitialise == 1U);
    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH1].oNbInitialise == 1U);
    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH0].oLastSpecification == nullptr);
    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH1].oLastSpecification == nullptr);

    ukos_storage_teardown();
}

// ============================================================================
// The reservation on the error paths
// ============================================================================
//
// Every disk_* function must release the device on its error paths too. The
// real reservation is a recursive kernel mutex: a path that kept it would leave
// the device to the process that hit the error, and every other process would
// wait on KWAIT_INFINITY for ever - one CRC error on a card, or one card pulled
// during a read, was enough before the fix.

TEST(diskio_read_error_releases_the_device) {
    uint8_t     buffer[512];

    ukos_storage_setup();

    g_disk[KUKOS_DISK_SDCARD].oFailReadOnCall = 1U;
    EXPECT_EQ_I(disk_read(KDRV_SDCARD, buffer, 0U, 1U), RES_ERROR);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_SDCARD].oReserveDepth, 0);

    ukos_storage_teardown();
}

TEST(diskio_write_error_releases_the_device) {
    uint8_t     buffer[512] = { 0 };

    ukos_storage_setup();

    g_disk[KUKOS_DISK_SDNAND].oFailWriteOnCall = 1U;
    EXPECT_EQ_I(disk_write(KDRV_SDNAND, buffer, 0U, 1U), RES_ERROR);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_SDNAND].oReserveDepth, 0);

    ukos_storage_teardown();
}

TEST(diskio_ioctl_error_releases_the_device) {
    uint8_t     buffer[4096];
    uint32_t    count;

    ukos_storage_setup();

    g_disk[KUKOS_DISK_FLASH0].oFailIoctlOnCall = 1U;
    EXPECT_EQ_I(disk_ioctl(KDRV_FLASH0, GET_SECTOR_COUNT, &count), RES_ERROR);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH0].oReserveDepth, 0);

// The sector-size query inside disk_read() is released as well.

    g_disk[KUKOS_DISK_FLASH0].oFailIoctlOnCall = 2U;
    EXPECT_EQ_I(disk_read(KDRV_FLASH0, buffer, 0U, 1U), RES_ERROR);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH0].oReserveDepth, 0);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbRead, 0U);              // no transfer without a sector size

    ukos_storage_teardown();
}

TEST(diskio_absent_card_releases_the_device) {

    ukos_storage_setup();

    g_disk[KUKOS_DISK_SDCARD].oAbsent = true;
    EXPECT_EQ_U(disk_status(KDRV_SDCARD), STA_NODISK);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_SDCARD].oReserveDepth, 0);

    EXPECT_EQ_U(disk_initialize(KDRV_SDCARD), STA_NOINIT);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_SDCARD].oReserveDepth, 0);

    ukos_storage_teardown();
}

// ============================================================================
// get_fattime
// ============================================================================

static  DWORD   local_fat(unsigned year, unsigned month, unsigned day,
                          unsigned hour, unsigned minute, unsigned second) {

    return ((DWORD)(year - 1980U) << 25U) | ((DWORD)month << 21U) | ((DWORD)day << 16U)
         | ((DWORD)hour << 11U)           | ((DWORD)minute << 5U) | ((DWORD)second >> 1U);
}

TEST(diskio_fattime_packs_the_local_time) {

    ukos_storage_setup();                                            // UTC, Mon 2025-03-31 18:00:22

    EXPECT_EQ_U(get_fattime(), local_fat(2025U, 3U, 31U, 18U, 0U, 22U));

// localtime_r(), so the zone applies: CET is one hour ahead.

    EXPECT_EQ_I(setenv("TZ", "CET-1", 1), 0);
    tzset();
    EXPECT_EQ_U(get_fattime(), local_fat(2025U, 3U, 31U, 19U, 0U, 22U));

    EXPECT_EQ_I(setenv("TZ", "UTC0", 1), 0);
    tzset();
    g_fakes.timeRet = (time_t)1704067199;                            // 2023-12-31 23:59:59
    EXPECT_EQ_U(get_fattime(), local_fat(2023U, 12U, 31U, 23U, 59U, 58U));

    ukos_storage_teardown();
}

// FAT dates start in 1980. A clock before that - an RTC never set reads 1970 -
// gives a negative year offset, which wraps into a date near 2098 rather than
// being clamped to 1980-01-01.

TEST(diskio_fattime_before_1980_wraps) {

    ukos_storage_setup();
    g_fakes.timeRet = (time_t)0;                                     // 1970-01-01 00:00:00

    QUIRK("diskio-fattime-before-1980-wraps", (get_fattime() >> 25U) == 118U);

    ukos_storage_teardown();
}

// ============================================================================
// ffsystem.c
// ============================================================================

TEST(ffsystem_mutex_primitives) {
    uint16_t    nbBefore;

    ukos_storage_setup();
    nbBefore = vKern_nbMutx[0];

// The volume table has FF_VOLUMES + 1 slots; out of range is refused.

    EXPECT_EQ_I(ff_mutex_create(-1), 0);
    EXPECT_EQ_I(ff_mutex_create(FF_VOLUMES + 1), 0);

    EXPECT_EQ_I(ff_mutex_create(FF_VOLUMES), 1);
    EXPECT_EQ_I(ff_mutex_create(FF_VOLUMES), 0);                     // already created
    EXPECT_EQ_U(vKern_nbMutx[0], nbBefore + 1U);

    EXPECT_EQ_I(ff_mutex_take(FF_VOLUMES), 1);
    ff_mutex_give(FF_VOLUMES);

    ff_mutex_delete(FF_VOLUMES);
    EXPECT_EQ_U(vKern_nbMutx[0], nbBefore);
    EXPECT_EQ_I(ff_mutex_take(FF_VOLUMES), 0);                       // gone

    ukos_storage_teardown();
}

// A mount creates the volume's mutex and an unmount kills it, so mounting over
// and over must not use the mutex table up.

TEST(ffsystem_mount_cycles_do_not_leak_mutexes) {
    FATFS       fs;
    uint16_t    nbBefore;

    ukos_storage_setup();
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-mkfs", nullptr), EXIT_OS_SUCCESS_CLI);
    nbBefore = vKern_nbMutx[0];

    for (uint32_t i = 0U; i < 100U; i++) {
        (void)memset(&fs, 0, sizeof(fs));
        EXPECT_EQ_I(f_mount(&fs, "/flash0", 1), FR_OK);
        EXPECT_EQ_I(f_unmount("/flash0"), FR_OK);
    }
    EXPECT_EQ_U(vKern_nbMutx[0], nbBefore);

    ukos_storage_teardown();
}

// With FF_USE_LFN 3 every name-handling call borrows a buffer from the uKOS-X
// heap; a session must give back all it took.

TEST(ffsystem_lfn_buffers_are_returned) {
    uint32_t    nbMalloc;

    ukos_storage_setup();
    ukos_storage_formatAndMount("/flash0");
    nbMalloc = g_kernenv.oNbMalloc - g_kernenv.oNbFree;

    EXPECT_EQ_I(f_mkdir("/flash0/a long directory name"), FR_OK);
    ukos_storage_putFile("/flash0/a long directory name/a long file name.txt", "x", 1U);
    EXPECT_EQ_I(f_unlink("/flash0/a long directory name/a long file name.txt"), FR_OK);

    EXPECT_TRUE(g_kernenv.oNbMalloc > 0U);
    EXPECT_EQ_U(g_kernenv.oNbMalloc - g_kernenv.oNbFree, nbMalloc);

    ukos_storage_teardown();
}
