/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Host unit tests for the fsys manager with its real FatFs model.
 *
 * Storage tier, model half. fsys.c is compiled with
 * Third_Parties/FatFs/Construction/Interface/Models/model_fsys.c_inc - the file
 * the system build compiles - over the real FatFs and diskio.c. The manager's
 * own shell (lock, privilege, dispatch) is pinned by test_fsys.c; this file
 * covers what the model adds on top of FatFs:
 *
 *   - the device table (/sdcard, /sdnand, /flash) and its argument checks;
 *   - the open-mode strings, mapped to FA_* flags;
 *   - the mount and open counts, which make a volume busy;
 *   - the FRESULT -> KERR_FSYS_* mapping, on the paths a test can provoke;
 *   - dir and tree output.
 *
 * The last section puts fs.c in the same image, because the two modules share
 * FatFs's volume table and neither knows about the other.
 */

#include    <stdbool.h>
#include    <stdint.h>
#include    <stdio.h>
#include    <string.h>

#include    "ff.h"
#include    "fsys/fsys.h"
#include    "fsys_fatfs.h"
#include    "os_errors.h"
#include    "serial/serial.h"
#include    "types.h"
#include    "ukos_fakes.h"
#include    "ukos_fakes_storage.h"
#include    "ukos_storage_fixture.h"
#include    "ukos_test.h"

// A file handle as an application declares it: static, so zeroed. The model
// tests oOpened before anything else, so a handle on the stack must be zeroed
// by its owner.

static  fsysFile_t  vFile;
static  fsysFile_t  vOther;

static  void    local_resetFiles(void) {

    (void)memset(&vFile,  0, sizeof(vFile));
    (void)memset(&vOther, 0, sizeof(vOther));
}

static  void    local_setup(void) {

    ukos_storage_setup();
    local_resetFiles();
}

/*
 * \brief Write a whole string to a new file and close it
 *
 */
static  void    local_create(const char_t *file, const char_t *text) {
    uint32_t    size = (uint32_t)strlen(text);

    EXPECT_EQ_I(fsys_open("/flash", file, "w", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, text, &size), KERR_FSYS_NOERR);
    EXPECT_EQ_U(size, strlen(text));
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);
}

/*
 * \brief Read a whole file into buffer (NUL-terminated)
 *
 */
static  void    local_slurp(const char_t *file, char_t *buffer, uint32_t length) {
    uint32_t    size = length - 1U;

    EXPECT_EQ_I(fsys_open("/flash", file, "r", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_read(&vFile, buffer, &size), KERR_FSYS_NOERR);
    buffer[size] = '\0';
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);
}

// ============================================================================
// Arguments and the device table
// ============================================================================

TEST(fsys_fatfs_unknown_device_is_novol) {
    uint8_t     buffer[4];
    uint32_t    size = 4U;

    local_setup();

    EXPECT_EQ_I(fsys_mkfs("/usb"),                      KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_mount("/usb"),                     KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_unmount("/usb"),                   KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_mkdir("/usb", "/a"),               KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_open("/usb", "/a", "r", &vFile),   KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_rm("/usb", "/a"),                  KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_dir("/usb", KSYST),                KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_tree("/usb", KSYST),               KERR_FSYS_NOVOL);
    EXPECT_EQ_I(fsys_read(&vFile, buffer, &size),       KERR_FSYS_NOOPE);

    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH].oNbReserve, 0U);
    ukos_storage_teardown();
}

TEST(fsys_fatfs_null_arguments_are_inval) {
    uint8_t     buffer[4];
    uint32_t    size = 4U;

    local_setup();

    EXPECT_EQ_I(fsys_mkfs(nullptr),                          KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_mount(nullptr),                         KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_unmount(nullptr),                       KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_mkdir("/flash", nullptr),               KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_mkdir(nullptr, "/a"),                   KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_open("/flash", "/a", "r", nullptr),     KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_open("/flash", "/a", nullptr, &vFile),  KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_open("/flash", nullptr, "r", &vFile),   KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_open(nullptr, "/a", "r", &vFile),       KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_close(nullptr),                         KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_read(nullptr, buffer, &size),           KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_read(&vFile, nullptr, &size),           KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_read(&vFile, buffer, nullptr),          KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_write(nullptr, buffer, &size),          KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_write(&vFile, nullptr, &size),          KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_write(&vFile, buffer, nullptr),         KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_rm("/flash", nullptr),                  KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_dir(nullptr, KSYST),                    KERR_FSYS_INVAL);
    EXPECT_EQ_I(fsys_tree(nullptr, KSYST),                   KERR_FSYS_INVAL);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_path_longer_than_the_buffer_is_plong) {
    char_t  name[80];

    local_setup();
    ukos_storage_formatAndMount("/flash");

    (void)memset(&name[0], 'a', sizeof(name));
    name[0]  = '/';
    name[74] = '\0';                                                  // "/flash" + 74 + NUL = 81
    EXPECT_EQ_I(fsys_mkdir("/flash", &name[0]),               KERR_FSYS_PLONG);
    EXPECT_EQ_I(fsys_open("/flash", &name[0], "w", &vFile),   KERR_FSYS_PLONG);
    EXPECT_EQ_I(fsys_rm("/flash", &name[0]),                  KERR_FSYS_PLONG);

    name[73] = '\0';                                                  // 80: fits exactly
    EXPECT_EQ_I(fsys_mkdir("/flash", &name[0]),               KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

// ============================================================================
// Format and mount
// ============================================================================

TEST(fsys_fatfs_round_trip_on_every_device) {
    static  const   char_t  *const  vDevices[] = { "/sdcard", "/sdnand", "/flash" };
            char_t      text[32];
            uint32_t    size;

    for (size_t i = 0U; i < (sizeof(vDevices) / sizeof(vDevices[0])); i++) {
        local_setup();
        ukos_storage_formatAndMount(vDevices[i]);

        EXPECT_EQ_I(fsys_mkdir(vDevices[i], "/d"), KERR_FSYS_NOERR);

        size = 11U;
        EXPECT_EQ_I(fsys_open(vDevices[i], "/d/f.txt", "w", &vFile), KERR_FSYS_NOERR);
        EXPECT_EQ_I(fsys_write(&vFile, "hello world", &size), KERR_FSYS_NOERR);
        EXPECT_EQ_U(size, 11U);
        EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

        size = (uint32_t)sizeof(text);
        (void)memset(&text[0], 0, sizeof(text));
        EXPECT_EQ_I(fsys_open(vDevices[i], "/d/f.txt", "r", &vFile), KERR_FSYS_NOERR);
        EXPECT_EQ_I(fsys_read(&vFile, &text[0], &size), KERR_FSYS_NOERR);
        EXPECT_EQ_U(size, 11U);
        EXPECT_EQ_STR(&text[0], "hello world");

// End of file is not an error: a zero count.

        size = (uint32_t)sizeof(text);
        EXPECT_EQ_I(fsys_read(&vFile, &text[0], &size), KERR_FSYS_NOERR);
        EXPECT_EQ_U(size, 0U);
        EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

        ukos_storage_teardown();
    }
}

TEST(fsys_fatfs_mount_of_a_blank_device_leaves_it_unmounted) {
    DWORD   freeClusters;
    FATFS   *fs;

    local_setup();

    EXPECT_EQ_I(fsys_mount("/flash"), KERR_FSYS_NOFSY);

// The model unregisters the work area after a failed mount, and does not count
// it - so the device can still be formatted, which a counted mount forbids.

    EXPECT_EQ_I(f_getfree("/flash", &freeClusters, &fs), FR_NOT_ENABLED);
    EXPECT_EQ_I(fsys_mkfs("/flash"),  KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mount("/flash"), KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_mount_of_an_absent_device_is_nordy) {

    local_setup();
    g_disk[KUKOS_DISK_SDCARD].oAbsent = true;

    EXPECT_EQ_I(fsys_mount("/sdcard"), KERR_FSYS_NORDY);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_mounts_are_counted) {

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_mount("/flash"),         KERR_FSYS_NOERR);           // second user
    EXPECT_EQ_I(fsys_unmount("/flash"),       KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_dir("/flash", KSYST),    KERR_FSYS_NOERR);           // still mounted for the first
    EXPECT_EQ_I(fsys_unmount("/flash"),       KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_dir("/flash", KSYST),    KERR_FSYS_NOOPE);

// One unmount too many is not an error.

    EXPECT_EQ_I(fsys_unmount("/flash"),       KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_mkfs_refuses_a_mounted_volume) {

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_mkfs("/flash"), KERR_FSYS_VOLBY);

    EXPECT_EQ_I(fsys_unmount("/flash"), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkfs("/flash"),    KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_unmount_refuses_while_a_file_is_open) {

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_open("/flash", "/f", "w", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_unmount("/flash"), KERR_FSYS_VOLBY);
    EXPECT_EQ_I(fsys_close(&vFile),     KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_unmount("/flash"), KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_operations_on_an_unmounted_volume_are_noope) {
    uint8_t     buffer[4];
    uint32_t    size = 4U;

    local_setup();
    EXPECT_EQ_I(fsys_mkfs("/flash"), KERR_FSYS_NOERR);

    EXPECT_EQ_I(fsys_mkdir("/flash", "/a"),             KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_open("/flash", "/a", "w", &vFile), KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_rm("/flash", "/a"),                KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_dir("/flash", KSYST),              KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_tree("/flash", KSYST),             KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_close(&vFile),                     KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_read(&vFile, buffer, &size),       KERR_FSYS_NOOPE);
    EXPECT_EQ_I(fsys_write(&vFile, buffer, &size),      KERR_FSYS_NOOPE);

    ukos_storage_teardown();
}

// ============================================================================
// Open modes
// ============================================================================

TEST(fsys_fatfs_open_modes) {
    char_t      text[32];
    uint32_t    size;

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_open("/flash", "/f", "r", &vFile), KERR_FSYS_NOFIL);  // r does not create
    local_create("/f", "abc");

// a appends

    size = 3U;
    EXPECT_EQ_I(fsys_open("/flash", "/f", "a", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, "def", &size), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);
    local_slurp("/f", &text[0], sizeof(text));
    EXPECT_EQ_STR(&text[0], "abcdef");

// r+ overwrites in place, w truncates

    size = 1U;
    EXPECT_EQ_I(fsys_open("/flash", "/f", "r+", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, "X", &size), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);
    local_slurp("/f", &text[0], sizeof(text));
    EXPECT_EQ_STR(&text[0], "Xbcdef");

    local_create("/f", "w");
    local_slurp("/f", &text[0], sizeof(text));
    EXPECT_EQ_STR(&text[0], "w");

// The x variants refuse an existing file and create a new one

    EXPECT_EQ_I(fsys_open("/flash", "/f", "wx", &vFile),  KERR_FSYS_FEXIS);
    EXPECT_EQ_I(fsys_open("/flash", "/f", "w+x", &vFile), KERR_FSYS_FEXIS);
    EXPECT_EQ_I(fsys_open("/flash", "/g", "w+x", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

// The + variants can read back what they wrote

    size = 2U;
    EXPECT_EQ_I(fsys_open("/flash", "/h", "w+", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, "hi", &size), KERR_FSYS_NOERR);
    EXPECT_EQ_I(f_lseek(&vFile.oFile, 0U), FR_OK);
    size = (uint32_t)sizeof(text);
    EXPECT_EQ_I(fsys_read(&vFile, &text[0], &size), KERR_FSYS_NOERR);
    EXPECT_EQ_U(size, 2U);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

// r is read-only

    size = 1U;
    EXPECT_EQ_I(fsys_open("/flash", "/h", "r", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, "z", &size), KERR_FSYS_DENIE);
    EXPECT_EQ_U(size, 0U);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_unknown_open_mode_is_badop) {
    static  const   char_t  *const  vModes[] = { "x", "rw", "+", "R", "ra", "w++" };

    local_setup();
    ukos_storage_formatAndMount("/flash");

    for (size_t i = 0U; i < (sizeof(vModes) / sizeof(vModes[0])); i++) {
        EXPECT_EQ_I(fsys_open("/flash", "/f", vModes[i], &vFile), KERR_FSYS_BADOP);
    }

    ukos_storage_teardown();
}

TEST(fsys_fatfs_a_handle_opens_once) {

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_open("/flash", "/f", "w", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_open("/flash", "/g", "w", &vFile), KERR_FSYS_ALOPE);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOOPE);

    ukos_storage_teardown();
}

// ============================================================================
// Transfers
// ============================================================================

TEST(fsys_fatfs_write_past_the_end_of_the_volume_is_nospc) {
    static  uint8_t     vBig[3U * 1024U * 1024U];
            uint32_t    size = (uint32_t)sizeof(vBig);

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_open("/flash", "/big", "w", &vFile), KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_write(&vFile, &vBig[0], &size), KERR_FSYS_NOSPC);
    EXPECT_TRUE((size > 0U) && (size < sizeof(vBig)));               // what did fit
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_disk_errors_are_ioerr) {
    char_t      text[8];
    uint32_t    size = (uint32_t)sizeof(text);

    local_setup();
    ukos_storage_formatAndMount("/flash");
    local_create("/f", "abc");

    EXPECT_EQ_I(fsys_open("/flash", "/f", "r", &vFile), KERR_FSYS_NOERR);
    g_disk[KUKOS_DISK_FLASH].oFailReadOnCall = g_disk[KUKOS_DISK_FLASH].oNbRead + 1U;
    EXPECT_EQ_I(fsys_read(&vFile, &text[0], &size), KERR_FSYS_IOERR);
    EXPECT_EQ_U(size, 0U);
    EXPECT_EQ_I(fsys_close(&vFile), KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_mkdir_and_rm_map_fatfs_results) {

    local_setup();
    ukos_storage_formatAndMount("/flash");

    EXPECT_EQ_I(fsys_mkdir("/flash", "/d"),     KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/d"),     KERR_FSYS_FEXIS);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/x/y"),   KERR_FSYS_NOFIL);         // FR_NO_PATH
    local_create("/d/f", "abc");
    EXPECT_EQ_I(fsys_rm("/flash", "/d"),        KERR_FSYS_DENIE);         // not empty
    EXPECT_EQ_I(fsys_rm("/flash", "/none"),     KERR_FSYS_NOFIL);
    EXPECT_EQ_I(fsys_rm("/flash", "/d/f"),      KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_rm("/flash", "/d"),        KERR_FSYS_NOERR);

    ukos_storage_teardown();
}

// ============================================================================
// dir and tree
// ============================================================================

TEST(fsys_fatfs_dir_lists_and_writes_to_the_given_manager) {
    unsigned long long  total = 0U, used = 0U, avail = 0U;
    const   char        *sizes;

    local_setup();
    ukos_storage_formatAndMount("/flash");
    EXPECT_EQ_I(fsys_mkdir("/flash", "/Docs"), KERR_FSYS_NOERR);
    local_create("/a.txt", "12345");

    EXPECT_EQ_I(fsys_dir("/flash", KURT0), KERR_FSYS_NOERR);
    EXPECT_OUT_HAS("\nDirectory /flash/\n"
                   "   <DIR>   Docs\n"
                   "         5 a.txt\n"
                   "1 dirs, 1 files.\n\n");

    sizes = strstr(&g_fakes.out[0], "Device:");
    EXPECT_TRUE((sizes != nullptr)
             && (sscanf(sizes, "Device: %llu [Bytes] \nUsed: %llu [Bytes] \nFree: %llu [Bytes] \n",
                        &total, &used, &avail) == 3));
    EXPECT_EQ_U(total, used + avail);
    EXPECT_EQ_U(used, 2U * 4096U);

    for (unsigned i = 0U; (i < g_fakes.dprintfCalls) && (i < KUKOS_FAKE_MAX_CALLS); i++) {
        EXPECT_EQ_U(g_fakes.dprintfManager[i], (uint32_t)KURT0);
    }

    ukos_storage_teardown();
}

TEST(fsys_fatfs_tree_indents_and_stops_at_four_levels) {

    local_setup();
    ukos_storage_formatAndMount("/flash");
    EXPECT_EQ_I(fsys_mkdir("/flash", "/a"),         KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/a/b"),       KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/a/b/c"),     KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/a/b/c/d"),   KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mkdir("/flash", "/a/b/c/d/e"), KERR_FSYS_NOERR);
    local_create("/a/f.txt", "x");

    EXPECT_EQ_I(fsys_tree("/flash", KSYST), KERR_FSYS_NOERR);
    EXPECT_OUT_IS("\nDevice /flash/\n"
                  "31-03-2025   18:00:22  a/\n"
                  "31-03-2025   18:00:22     b/\n"
                  "31-03-2025   18:00:22        c/\n"
                  "31-03-2025   18:00:22           d/\n"
                  "31-03-2025   18:00:22     f.txt\n"
                  "\n");

    ukos_storage_teardown();
}

TEST(fsys_fatfs_tree_reports_a_path_too_long) {
    char_t  name[80];

    local_setup();
    ukos_storage_formatAndMount("/flash");

// "/flash/" + 72 + "/" is 80 characters: one more than the buffer holds.

    (void)memset(&name[0], 'n', sizeof(name));
    name[0]  = '/';
    name[73] = '\0';
    EXPECT_EQ_I(fsys_mkdir("/flash", &name[0]), KERR_FSYS_NOERR);

    EXPECT_EQ_I(fsys_tree("/flash", KSYST), KERR_FSYS_PLONG);
    EXPECT_OUT_HAS("Path too long\n");

    ukos_storage_teardown();
}

// ============================================================================
// fs and fsys on the same volume
// ============================================================================
//
// FatFs keeps one FATFS pointer per drive. fsys.c (through its model) and fs.c
// each own a FATFS for every device, and each registers its own with f_mount().
// Neither knows about the other, so the console command silently replaces or
// removes the work area an application is using. Once that happens the
// application's file can no longer be closed, the model's open count never
// returns to zero, and the volume stays busy for fsys until a reset. See
// DEFECTS.md.

/*
 * \brief Undo what the shared-volume tests leave behind
 *
 * The model's counts cannot be repaired through its API once its work area is
 * gone - which is the defect - so the test reaches into the handle, whose
 * layout fsys_fatfs.h publishes.
 *
 */
static  void    local_repair(fsysFile_t *fp) {

    if (fp->oVolume != nullptr) {
        fp->oVolume->oOpenCount  = 0U;
        fp->oVolume->oMountCount = 0U;
    }
    fp->oOpened = false;
    fp->oVolume = nullptr;
}

TEST(fsys_fatfs_fs_unmount_pulls_the_volume_from_under_fsys) {
    uint32_t    size = 3U;
    int32_t     writeStatus, closeStatus, unmountStatus;

    local_setup();
    ukos_storage_formatAndMount("/flash");
    EXPECT_EQ_I(fsys_open("/flash", "/f", "w", &vFile), KERR_FSYS_NOERR);

    (void)ukos_storage_fs("/flash", "-unmount", nullptr);
    EXPECT_OUT_IS("/flash unmounted\n\n");

    writeStatus   = fsys_write(&vFile, "abc", &size);
    closeStatus   = fsys_close(&vFile);
    unmountStatus = fsys_unmount("/flash");

    KNOWN_BUG("fs-and-fsys-share-volumes",
              (writeStatus == KERR_FSYS_NOOPE) && (closeStatus == KERR_FSYS_NOOPE)
           && (unmountStatus == KERR_FSYS_VOLBY));

    local_repair(&vFile);
    ukos_storage_teardown();
}

TEST(fsys_fatfs_fs_mount_replaces_the_fsys_work_area) {
    int32_t     dirStatus;

    local_setup();
    ukos_storage_formatAndMount("/flash");

    (void)ukos_storage_fs("/flash", "-mount", nullptr);
    EXPECT_OUT_IS("/flash mounted\n\n");

    dirStatus = fsys_dir("/flash", KSYST);
    KNOWN_BUG("fs-and-fsys-share-volumes", dirStatus == KERR_FSYS_NOOPE);

    ukos_storage_teardown();
}

TEST(fsys_fatfs_fs_mkfs_formats_a_volume_fsys_has_open) {
    uint32_t    size = 3U;
    int32_t     writeStatus;

// The model refuses to format a volume it has mounted (VOLBY). The command has
// no such check, and the volume is the same one.

    local_setup();
    ukos_storage_formatAndMount("/flash");
    EXPECT_EQ_I(fsys_mkfs("/flash"), KERR_FSYS_VOLBY);
    EXPECT_EQ_I(fsys_open("/flash", "/f", "w", &vFile), KERR_FSYS_NOERR);

    EXPECT_EQ_I(ukos_storage_fs("/flash", "-mkfs", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_HAS("/flash formatted\n");

    writeStatus = fsys_write(&vFile, "abc", &size);
    KNOWN_BUG("fs-and-fsys-share-volumes", writeStatus == KERR_FSYS_NOOPE);

    local_repair(&vFile);
    ukos_storage_teardown();
}
