/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Host unit tests for OS/CLI/fs/fs.c, on a real FatFs over RAM disks.
 *
 * Storage tier. fs.c calls FatFs directly - it does not go through the fsys
 * manager - so a fake ff.h would only have tested the fake. Instead the real
 * ff.c runs on the real diskio.c, and only the storage manager underneath is a
 * double (storage/ukos_fakes_storage.c). Every command here therefore leaves a
 * real FAT volume behind, and the assertions read it back.
 *
 * The matrix follows prgm()'s dispatch: argc 3 (-mkfs -mount -unmount -dir
 * -tree), argc 4 (-mkdir -read -write -rm), anything else; then, per command,
 * the device lookup, the path composition (80-byte buffer) and each FatFs
 * failure the command reports.
 *
 * The clock is pinned (KUKOS_T_EPOCH, UTC), so FAT timestamps - and with them
 * the -tree output - are exact.
 */

#include    <inttypes.h>
#include    <stdbool.h>
#include    <stdint.h>
#include    <stdio.h>
#include    <string.h>

#include    "exit_codes.h"
#include    "ff.h"
#include    "modules.h"
#include    "types.h"
#include    "ukos_fakes.h"
#include    "ukos_fakes_kernenv.h"
#include    "ukos_fakes_storage.h"
#include    "ukos_storage_fixture.h"
#include    "ukos_test.h"

extern  const   uKOS_module_t   aFs_Specifications;

#define KPROTOCOL   "ERR: Protocol error\n"
#define KNODEVICE   "ERR: The device does not exist\n"
#define KFSPROBLEM  "ERR: FS problem\n"

/*
 * \brief Format and mount /flash0 through the command itself
 *
 */
static  void    local_flashReady(void) {

    (void)ukos_storage_fs("/flash0", "-mkfs", nullptr);
    (void)ukos_storage_fs("/flash0", "-mount", nullptr);
    g_fakes.outLen = 0U;
    g_fakes.out[0] = '\0';
}

/*
 * \brief Size of a file, or -1
 *
 */
static  int64_t local_fileSize(const char_t *path) {
    FILINFO     info;

    if (f_stat(path, &info) != FR_OK) {
        return -1;
    }
    return (int64_t)info.fsize;
}

// ============================================================================
// Module metadata
// ============================================================================

TEST(fs_module_metadata) {

    ukos_storage_setup();

    EXPECT_EQ_U(aFs_Specifications.oIdModule,
                (((uint32_t)KID_FAM_CLI << 24U) | ((uint32_t)KNUM_FS << 8U) | (uint32_t)(uint8_t)'_'));
    EXPECT_EQ_U(aFs_Specifications.oFlag, (1U << BSHOW) | (1U << BEXE_CONSOLE));

    ukos_storage_teardown();
}

// ============================================================================
// Argument parsing
// ============================================================================

TEST(fs_wrong_argument_count_is_a_protocol_error) {
    const   char_t  *two[]  = { "fs", "/flash0" };
    const   char_t  *five[] = { "fs", "/flash0", "-mkdir", "/a", "/b" };

    ukos_storage_setup();

    (void)aFs_Specifications.oExecution(2U, two);
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)aFs_Specifications.oExecution(5U, five);
    EXPECT_OUT_IS(KPROTOCOL);

    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbReserve, 0U);
    ukos_storage_teardown();
}

TEST(fs_unknown_option_is_a_protocol_error) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0", "-format", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);

// An argc-3 option given with an argument, and the reverse, are both unknown:
// the dispatch is by count first.

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-mkfs", "/a");
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-mkdir", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);

    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbReserve, 0U);
    ukos_storage_teardown();
}

// The other 33 CLI modules return EXIT_OS_FAILURE (2) on an error. fs.c returns
// the C library's EXIT_FAILURE, which is 1 - and 1 is EXIT_OS_SUCCESS_CLI. So
// every failure of this command is reported to its caller as a success. See
// DEFECTS.md.

TEST(fs_failure_is_returned_as_the_cli_success_code) {
    int32_t     status;

    ukos_storage_setup();

// All three error arms, so that fixing only some of them still turns this red.

    status = ukos_storage_fs("/flash0", "-format", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    status = ukos_storage_fs("/usb", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    status = ukos_storage_fs("/flash0", "-mount", nullptr);           // blank disk
    EXPECT_OUT_HAS(KFSPROBLEM);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    ukos_storage_teardown();
}

// ============================================================================
// Device lookup
// ============================================================================

TEST(fs_unknown_device_is_reported_by_the_device_commands) {
    static  const   char_t  *const  vOptions[] = { "-mkfs", "-mount", "-unmount", "-dir" };

    for (size_t i = 0U; i < (sizeof(vOptions) / sizeof(vOptions[0])); i++) {
        ukos_storage_setup();

        (void)ukos_storage_fs("/usb", vOptions[i], nullptr);
        EXPECT_OUT_IS(KNODEVICE);

        ukos_storage_teardown();
    }
}

// The device must be the whole word: text_checkAsciiBuffer() compares up to the
// end of the argument, so a trailing slash is a different device.

TEST(fs_device_must_match_exactly) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0/", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flas", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);

    ukos_storage_teardown();
}

// /flash is an alias of /flash0, resolved before any command runs: every
// message names /flash0, and the second flash is left alone.

TEST(fs_flash_is_an_alias_of_flash0) {
    DWORD       freeClusters;
    FATFS       *fs;

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash", "-mkfs", nullptr);
    EXPECT_OUT_IS("f_mkfs needs some time ...\n/flash0 formatted\n\n");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-mount", nullptr);
    EXPECT_OUT_IS("/flash0 mounted\n\n");
    EXPECT_EQ_I(f_getfree("/flash0", &freeClusters, &fs), FR_OK);
    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH0].oNbWrite > 0U);
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH1].oNbWrite, 0U);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-tree", nullptr);
    EXPECT_OUT_IS("\nDevice /flash0/\n\n\n");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash/", "-mount", nullptr);           // the alias is the whole word
    EXPECT_OUT_IS(KNODEVICE);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-unmount", nullptr);
    EXPECT_OUT_IS("/flash0 unmounted\n\n");

    ukos_storage_teardown();
}

// The second flash is a volume of its own: formatting and filling it leaves
// the first one blank.

TEST(fs_flash1_is_a_volume_of_its_own) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash1", "-mkfs", nullptr);
    (void)ukos_storage_fs("/flash1", "-mount", nullptr);
    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash1", "-mkdir", "/only1"), EXIT_OS_SUCCESS_CLI);
    EXPECT_EQ_I(ukos_storage_fs("/flash1", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\n"
                  "\nDevice /flash1/\n"
                  "31-03-2025   18:00:22  |-- only1/\n"
                  "\n\n");
    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH0].oNbWrite, 0U);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-mount", nullptr);
    EXPECT_OUT_IS("f_mount /flash0 error (13)\n" KFSPROBLEM);        // FR_NO_FILESYSTEM

    ukos_storage_teardown();
}

// Both flashes mounted at once, each with its own work area: mounting the
// second must not take the first one's.

TEST(fs_both_flashes_mounted_together) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0", "-mkfs",  nullptr);
    (void)ukos_storage_fs("/flash1", "-mkfs",  nullptr);
    (void)ukos_storage_fs("/flash0", "-mount", nullptr);
    (void)ukos_storage_fs("/flash1", "-mount", nullptr);
    (void)ukos_storage_fs("/flash0", "-mkdir", "/zero");
    (void)ukos_storage_fs("/flash1", "-mkdir", "/one");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-tree", nullptr);
    (void)ukos_storage_fs("/flash1", "-tree", nullptr);
    EXPECT_OUT_IS("\nDevice /flash0/\n"
                  "31-03-2025   18:00:22  |-- zero/\n"
                  "\n\n"
                  "\nDevice /flash1/\n"
                  "31-03-2025   18:00:22  |-- one/\n"
                  "\n\n");

    ukos_storage_teardown();
}

// ============================================================================
// -mkfs / -mount / -unmount
// ============================================================================

TEST(fs_mkfs_formats_the_flash_as_fat12) {
    FATFS       fs;
    int32_t     status;

    ukos_storage_setup();

    status = ukos_storage_fs("/flash0", "-mkfs", nullptr);
    EXPECT_EQ_I(status, EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("f_mkfs needs some time ...\n/flash0 formatted\n\n");

// Read the result back with FatFs's own mount, not the command's.

    (void)memset(&fs, 0, sizeof(fs));
    EXPECT_EQ_I(f_mount(&fs, "/flash0", 1), FR_OK);
    EXPECT_EQ_U(fs.fs_type, FS_FAT12);
    EXPECT_EQ_U(fs.ssize, 4096U);
    EXPECT_EQ_U(fs.n_fats, 1U);
    EXPECT_EQ_U(fs.n_rootdir, 512U);
    EXPECT_EQ_I(f_unmount("/flash0"), FR_OK);

    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH0].oReserveDepth, 0);
    ukos_storage_teardown();
}

TEST(fs_mkfs_formats_the_cards_as_fat32) {
    static  const   char_t  *const  vCards[] = { "/sdcard", "/sdnand" };
    FATFS   fs;

    for (size_t i = 0U; i < (sizeof(vCards) / sizeof(vCards[0])); i++) {
        ukos_storage_setup();

        EXPECT_EQ_I(ukos_storage_fs(vCards[i], "-mkfs", nullptr), EXIT_OS_SUCCESS_CLI);

        (void)memset(&fs, 0, sizeof(fs));
        EXPECT_EQ_I(f_mount(&fs, vCards[i], 1), FR_OK);
        EXPECT_EQ_U(fs.fs_type, FS_FAT32);
        EXPECT_EQ_U(fs.n_fats, 2U);
        EXPECT_EQ_I(f_unmount(vCards[i]), FR_OK);

        ukos_storage_teardown();
    }
}

TEST(fs_mkfs_reports_a_disk_error) {

    ukos_storage_setup();

    g_disk[KUKOS_DISK_FLASH0].oFailWriteOnCall = 1U;
    (void)ukos_storage_fs("/flash0", "-mkfs", nullptr);
    EXPECT_OUT_IS("f_mkfs needs some time ...\nf_mkfs /flash0 error (1)\n" KFSPROBLEM);

    ukos_storage_teardown();
}

TEST(fs_mount_and_unmount) {
    DWORD   freeClusters;
    FATFS   *fs;

    ukos_storage_setup();
    (void)ukos_storage_fs("/flash0", "-mkfs", nullptr);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-mount", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/flash0 mounted\n\n");
    EXPECT_EQ_I(f_getfree("/flash0", &freeClusters, &fs), FR_OK);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-unmount", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/flash0 unmounted\n\n");
    EXPECT_EQ_I(f_getfree("/flash0", &freeClusters, &fs), FR_NOT_ENABLED);

    ukos_storage_teardown();
}

TEST(fs_mount_of_a_blank_device_fails) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0", "-mount", nullptr);
    EXPECT_OUT_IS("f_mount /flash0 error (13)\n" KFSPROBLEM);         // FR_NO_FILESYSTEM

    ukos_storage_teardown();
}

TEST(fs_mount_of_an_absent_device_fails) {

    ukos_storage_setup();

    g_disk[KUKOS_DISK_SDCARD].oAbsent = true;
    (void)ukos_storage_fs("/sdcard", "-mount", nullptr);
    EXPECT_OUT_IS("f_mount /sdcard error (3)\n" KFSPROBLEM);         // FR_NOT_READY

    ukos_storage_teardown();
}

// ============================================================================
// -mkdir
// ============================================================================

TEST(fs_mkdir_creates_a_folder_and_tolerates_an_existing_one) {
    FILINFO     info;

    ukos_storage_setup();
    local_flashReady();

    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-mkdir", "/Docs"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\n");
    EXPECT_EQ_I(f_stat("/flash0/Docs", &info), FR_OK);
    EXPECT_TRUE((info.fattrib & AM_DIR) != 0U);

// FR_EXIST is accepted on purpose: -mkdir is idempotent.

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-mkdir", "/Docs"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\n");

    ukos_storage_teardown();
}

TEST(fs_mkdir_needs_the_parent) {

    ukos_storage_setup();
    local_flashReady();

    (void)ukos_storage_fs("/flash0", "-mkdir", "/a/b");
    EXPECT_OUT_IS("f_mkdir /flash0/a/b error (5)\n" KFSPROBLEM);       // FR_NO_PATH

    ukos_storage_teardown();
}

TEST(fs_mkdir_on_an_unmounted_device_fails) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0", "-mkdir", "/a");
    EXPECT_OUT_IS("f_mkdir /flash0/a error (12)\n" KFSPROBLEM);        // FR_NOT_ENABLED

    ukos_storage_teardown();
}

// The path is composed in an 80-byte buffer: device + argument + NUL. "/flash0"
// and a 74-character argument need 81 bytes and are refused; 73 fit exactly.

TEST(fs_path_longer_than_the_buffer_is_refused) {
    char_t  name[80];

    ukos_storage_setup();
    local_flashReady();

    (void)memset(&name[0], 'a', sizeof(name));
    name[0] = '/';

    name[73] = '\0';                                                 // "/flash0" + 73 + NUL = 81
    (void)ukos_storage_fs("/flash0", "-mkdir", &name[0]);
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    name[72] = '\0';                                                 // 80: fits exactly
    (void)ukos_storage_fs("/flash0", "-mkdir", &name[0]);
    EXPECT_OUT_IS("\n");

    ukos_storage_teardown();
}

// ============================================================================
// -write and -read
// ============================================================================

TEST(fs_write_saves_the_user_memory_image) {
            int32_t     status;
            char_t      expected[64];
    const   uintptr_t   length = sizeof(uKOS_header_t) + 12U;

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("Hello world\n", length);

    status = ukos_storage_fs("/flash0", "-write", "/app.x");
    EXPECT_EQ_I(status, EXIT_OS_SUCCESS_CLI);
    (void)snprintf(expected, sizeof(expected), "/app.x written %" PRIuPTR "\n\n", length);
    EXPECT_OUT_IS(expected);
    EXPECT_EQ_I(local_fileSize("/flash0/app.x"), (int64_t)length);

    ukos_storage_teardown();
}

TEST(fs_read_displays_the_image_after_its_header) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("line 1\nline 2\n", sizeof(uKOS_header_t) + 14U);
    (void)ukos_storage_fs("/flash0", "-write", "/app.x");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-read", "/app.x"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\nline 1\nline 2\n\n");

    ukos_storage_teardown();
}

// Control characters other than \n and bytes >= 0x7F are shown as '.'; a NUL
// ends the 80-byte chunk it is in (alignment padding), not the file.

TEST(fs_read_masks_non_printable_bytes) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("a\tb\x7F" "c\xC3\xA9" "d\r\n", sizeof(uKOS_header_t) + 10U);
    (void)ukos_storage_fs("/flash0", "-write", "/app.x");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-read", "/app.x");
    EXPECT_OUT_IS("\na.b.c..d.\n\n");

    ukos_storage_teardown();
}

TEST(fs_write_refuses_a_memory_without_an_image) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("x", 0U);                                  // a zero length is no image

    (void)ukos_storage_fs("/flash0", "-write", "/app.x");
    EXPECT_OUT_IS("header  error (0)\n" KPROTOCOL);
    EXPECT_EQ_I(local_fileSize("/flash0/app.x"), -1);

    ukos_storage_teardown();
}

TEST(fs_write_refuses_a_length_beyond_the_window) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("x", (3U * 1024U * 1024U) + 1U);

    (void)ukos_storage_fs("/flash0", "-write", "/app.x");
    EXPECT_OUT_IS("header  error (0)\n" KPROTOCOL);

    ukos_storage_teardown();
}

// f_write() returns FR_OK with fewer bytes written when the volume fills up.
// The command compares the count and fails; the truncated file stays behind
// (the fsys model does the same with KERR_FSYS_NOSPC).

TEST(fs_write_reports_a_full_volume) {
            int32_t     status;
    const   uintptr_t   length = 3U * 1024U * 1024U;
            int64_t     size;

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("big", length);

    status = ukos_storage_fs("/flash0", "-write", "/big.x");
    size   = local_fileSize("/flash0/big.x");

    EXPECT_TRUE((size > 0) && (size < (int64_t)length));
    EXPECT_OUT_IS("ERR: Incomplete file write\n" KFSPROBLEM);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    ukos_storage_teardown();
}

TEST(fs_read_refuses_a_file_without_a_header) {
    static  const   char    vText[] = "not an application image, just text, long enough for a header";

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash0/t.txt", vText, sizeof(vText));

    (void)ukos_storage_fs("/flash0", "-read", "/t.txt");
    EXPECT_OUT_IS("header /flash0/t.txt error (0)\n" KPROTOCOL);

    ukos_storage_teardown();
}

// A well-formed header is not enough: the length it claims must be neither 0
// nor larger than the user memory window it would be loaded into.

TEST(fs_read_refuses_a_header_length_out_of_range) {
    static  const   uintptr_t   vLengths[] = { 0U, (3U * 1024U * 1024U) + 1U };
            uKOS_header_t       header;
            char_t              expected[64];

    for (size_t i = 0U; i < (sizeof(vLengths) / sizeof(vLengths[0])); i++) {
        ukos_storage_setup();
        local_flashReady();
        ukos_storage_setImage(nullptr, sizeof(uKOS_header_t));       // a 3 MiB window

        (void)memset(&header, 0, sizeof(header));
        header.oMemLocation   = KMEMU;
        header.oLnApplication = vLengths[i];
        ukos_storage_putFile("/flash0/h.x", &header, sizeof(header));

        (void)ukos_storage_fs("/flash0", "-read", "/h.x");
        (void)snprintf(expected, sizeof(expected), "header /flash0/h.x error (0)\n%s", KPROTOCOL);
        EXPECT_OUT_IS(expected);

        ukos_storage_teardown();
    }
}

TEST(fs_read_refuses_a_file_shorter_than_a_header) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash0/t.txt", "abc", 3U);

    (void)ukos_storage_fs("/flash0", "-read", "/t.txt");
    EXPECT_OUT_IS("header /flash0/t.txt error (0)\n" KPROTOCOL);

    ukos_storage_teardown();
}

TEST(fs_read_of_a_missing_file) {

    ukos_storage_setup();
    local_flashReady();

    (void)ukos_storage_fs("/flash0", "-read", "/none.x");
    EXPECT_OUT_IS("f_open /flash0/none.x error (4)\n" KFSPROBLEM);     // FR_NO_FILE

    ukos_storage_teardown();
}

// ============================================================================
// -rm
// ============================================================================

TEST(fs_rm_removes_a_file_and_an_empty_folder) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash0/t.txt", "abc", 3U);
    EXPECT_EQ_I(f_mkdir("/flash0/d"), FR_OK);

    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-rm", "/t.txt"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/t.txt removed\n\n");
    EXPECT_EQ_I(local_fileSize("/flash0/t.txt"), -1);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-rm", "/d");
    EXPECT_OUT_IS("/d removed\n\n");

    ukos_storage_teardown();
}

TEST(fs_rm_refuses_a_missing_file_and_a_full_folder) {

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash0/d"), FR_OK);
    ukos_storage_putFile("/flash0/d/t.txt", "abc", 3U);

    (void)ukos_storage_fs("/flash0", "-rm", "/none");
    EXPECT_OUT_IS("f_unlink /flash0/none error (4)\n" KFSPROBLEM);     // FR_NO_FILE

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash0", "-rm", "/d");
    EXPECT_OUT_IS("f_unlink /flash0/d error (7)\n" KFSPROBLEM);        // FR_DENIED

    ukos_storage_teardown();
}

// ============================================================================
// -dir
// ============================================================================

TEST(fs_dir_lists_the_root_and_the_space) {
    unsigned long long  total = 0U, used = 0U, avail = 0U;
    const   char        *sizes;

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash0/Docs"), FR_OK);
    ukos_storage_putFile("/flash0/a.txt", "12345", 5U);

    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-dir", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_HAS("\nDirectory /flash0/\n"
                   "   <DIR>   Docs\n"
                   "         5 a.txt\n"
                   "1 dirs, 1 files.\n\n");

// The total follows from the geometry: 512 sectors of 4096 bytes, one sector
// per cluster. The model's options do not set FM_SFD, so f_mkfs() writes an MBR
// and starts the partition at sector 63 (ff.c, N_SEC_TRACK); the volume then
// spends one reserved sector, one FAT sector and four root-directory sectors
// (512 entries of 32 bytes). 512 - 63 - 6 = 443 clusters. On a 4 KiB-sector
// flash that MBR gap alone is 252 KiB.

    sizes = strstr(&g_fakes.out[0], "Device:");
    EXPECT_TRUE((sizes != nullptr)
             && (sscanf(sizes, "Device: %llu [Bytes] \nUsed: %llu [Bytes] \nFree: %llu [Bytes] \n",
                        &total, &used, &avail) == 3));
    EXPECT_EQ_U(total, 443U * 4096U);
    EXPECT_EQ_U(used,  2U * 4096U);                                  // one cluster each
    EXPECT_EQ_U(avail, total - used);

    ukos_storage_teardown();
}

TEST(fs_dir_of_an_unmounted_device_fails) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash0", "-dir", nullptr);
    EXPECT_OUT_IS("\nDirectory /flash0/\nf_opendir /flash0/ error (12)\n" KFSPROBLEM);

    ukos_storage_teardown();
}

// ============================================================================
// -tree
// ============================================================================

TEST(fs_tree_walks_four_levels) {

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash0/a"),         FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b"),       FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b/c"),     FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b/c/d"),   FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b/c/d/e"), FR_OK);
    ukos_storage_putFile("/flash0/a/f.txt", "x", 1U);

// 2025-03-31 18:00:22 UTC, the pinned clock. Directories are opened down to
// depth 3, so d is listed and its content (e) is not. Each level is indented
// by one "|   ".

    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\nDevice /flash0/\n"
                  "31-03-2025   18:00:22  |-- a/\n"
                  "31-03-2025   18:00:22  |   |-- b/\n"
                  "31-03-2025   18:00:22  |   |   |-- c/\n"
                  "31-03-2025   18:00:22  |   |   |   |-- d/\n"
                  "31-03-2025   18:00:22  |   |-- f.txt\n"
                  "\n\n");

    ukos_storage_teardown();
}

// The walk keeps its state in one heap block, not on the console's stack (a
// recursive walk overflowed it on a Firefly_H743). The block is given back,
// and an allocation failure is reported before anything is printed. What the
// host cannot show is the stack itself: a host thread has megabytes of it.

TEST(fs_tree_gives_its_walk_state_back) {
    uint32_t    nbMalloc, nbFree;

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash0/a"),   FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b"), FR_OK);

    nbMalloc = g_kernenv.oNbMalloc;
    nbFree   = g_kernenv.oNbFree;
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_TRUE(g_kernenv.oNbMalloc > nbMalloc);
    EXPECT_EQ_U(g_kernenv.oNbMalloc - nbMalloc, g_kernenv.oNbFree - nbFree);

    ukos_storage_teardown();
}

TEST(fs_tree_reports_an_allocation_failure) {
    int32_t     status;

    ukos_storage_setup();
    local_flashReady();

    g_kernenv.oFailMallocOnCall = g_kernenv.oNbMalloc + 1U;
    status = ukos_storage_fs("/flash0", "-tree", nullptr);
    EXPECT_OUT_IS("ERR: Cannot allocate directory tree workspace\n" KFSPROBLEM);   // not even the "Device" line
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);
    g_kernenv.oFailMallocOnCall = 0U;

    ukos_storage_teardown();
}

// A directory whose path, with its trailing '/', would not fit in 80 bytes is
// listed but not opened: 79 bytes descend, 80 do not. The refusal is an error,
// but the walk goes on with the next entry.

TEST(fs_tree_refuses_a_path_longer_than_its_buffer) {
    int32_t     status;
    char_t      a[60], b[11], c[12], path[128], expected[512];

    ukos_storage_setup();
    local_flashReady();

    (void)memset(a, 'a', 59U); a[59] = '\0';                        // "/flash0/" + 59 + "/" = 68
    (void)memset(b, 'b', 10U); b[10] = '\0';                        // 68 + 11 = 79: descends
    (void)memset(c, 'c', 11U); c[11] = '\0';                        // 68 + 12 = 80: refused

    (void)snprintf(path, sizeof(path), "/flash0/%s", a);       EXPECT_EQ_I(f_mkdir(path), FR_OK);
    (void)snprintf(path, sizeof(path), "/flash0/%s/%s", a, b); EXPECT_EQ_I(f_mkdir(path), FR_OK);
    (void)snprintf(path, sizeof(path), "/flash0/%s/%s", a, c); EXPECT_EQ_I(f_mkdir(path), FR_OK);
    (void)snprintf(path, sizeof(path), "/flash0/%s/%s/x", a, b); ukos_storage_putFile(path, "x", 1U);
    (void)snprintf(path, sizeof(path), "/flash0/%s/%s/y", a, c); ukos_storage_putFile(path, "y", 1U);
    (void)snprintf(path, sizeof(path), "/flash0/%s/.hidden", a); ukos_storage_putFile(path, "h", 1U);   // only "." and ".." are skipped

    status = ukos_storage_fs("/flash0", "-tree", nullptr);
    (void)snprintf(expected, sizeof(expected),
                   "\nDevice /flash0/\n"
                   "31-03-2025   18:00:22  |-- %s/\n"
                   "31-03-2025   18:00:22  |   |-- %s/\n"
                   "31-03-2025   18:00:22  |   |   |-- x\n"
                   "31-03-2025   18:00:22  |   |-- %s/\n"
                   "Path too long\n"
                   "31-03-2025   18:00:22  |   |-- .hidden\n"
                   "\n" KFSPROBLEM, a, b, c);
    EXPECT_OUT_IS(expected);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    ukos_storage_teardown();
}

TEST(fs_tree_of_an_unmounted_device_fails) {
    int32_t     status;

    ukos_storage_setup();

    status = ukos_storage_fs("/flash0", "-tree", nullptr);
    EXPECT_OUT_IS("\nDevice /flash0/\nf_opendir /flash0/ error (12)\n\n" KFSPROBLEM);   // FR_NOT_ENABLED
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    ukos_storage_teardown();
}

// -tree does not look the device up: FatFs refuses the volume name
// (FR_INVALID_DRIVE), so the error is an FS problem rather than the missing
// device the other commands report. The walk state is still given back.

TEST(fs_tree_of_an_unknown_device_fails) {
    uint32_t    nbMalloc, nbFree;

    ukos_storage_setup();

    nbMalloc = g_kernenv.oNbMalloc;
    nbFree   = g_kernenv.oNbFree;
    (void)ukos_storage_fs("/usb", "-tree", nullptr);
    EXPECT_OUT_IS("\nDevice /usb/\nf_opendir /usb/ error (11)\n\n" KFSPROBLEM);
    EXPECT_EQ_U(g_kernenv.oNbMalloc - nbMalloc, g_kernenv.oNbFree - nbFree);

    ukos_storage_teardown();
}

// Fail each disk read of a listing in turn, from the first to the last one a
// clean listing makes: every failure must be reported, end the command with
// an error, and give the walk state back. A failure inside a subfolder closes
// it and the walk goes on in its parent. The volume is remounted first so the
// FatFs window holds no directory sector.

TEST(fs_tree_reports_every_read_failure) {
    uint32_t    nbReads, call, nbMalloc, nbFree;
    bool        deep = false, child = false, root = false;

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash0/a"),   FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash0/a/b"), FR_OK);
    ukos_storage_putFile("/flash0/a/b/f.txt", "x", 1U);
    (void)ukos_storage_fs("/flash0", "-unmount", nullptr);
    (void)ukos_storage_fs("/flash0", "-mount", nullptr);

    nbReads = g_disk[KUKOS_DISK_FLASH0].oNbRead;
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    nbReads = g_disk[KUKOS_DISK_FLASH0].oNbRead - nbReads;
    EXPECT_TRUE(nbReads >= 3U);                                     // root, a and b

    for (call = 1U; call <= nbReads; call++) {
        g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
        nbMalloc = g_kernenv.oNbMalloc;
        nbFree   = g_kernenv.oNbFree;
        g_disk[KUKOS_DISK_FLASH0].oFailReadOnCall = g_disk[KUKOS_DISK_FLASH0].oNbRead + call;

        (void)ukos_storage_fs("/flash0", "-tree", nullptr);
        EXPECT_OUT_HAS(" error (1)\n");                             // FR_DISK_ERR
        EXPECT_TRUE((g_fakes.outLen >= strlen("\n\n" KFSPROBLEM))
                 && (strcmp(&g_fakes.out[g_fakes.outLen - strlen("\n\n" KFSPROBLEM)], "\n\n" KFSPROBLEM) == 0));
        EXPECT_EQ_U(g_kernenv.oNbMalloc - nbMalloc, g_kernenv.oNbFree - nbFree);
        if (strstr(&g_fakes.out[0], "f_readdir /flash0/a/b/ error (1)\n") != nullptr) { deep  = true; }
        if (strstr(&g_fakes.out[0], "f_opendir /flash0/a/b/ error (1)\n") != nullptr) { child = true; }
        if (strstr(&g_fakes.out[0], "f.txt\nf_readdir /flash0/ error (1)\n") != nullptr) { root = true; }
    }

// The sweep reaches a read in the deepest level, the opening of a subfolder,
// and the root again after the walk climbed back

    EXPECT_TRUE(deep);
    EXPECT_TRUE(child);
    EXPECT_TRUE(root);

// The failures leave the volume usable

    g_disk[KUKOS_DISK_FLASH0].oFailReadOnCall = 0U;
    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash0", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\nDevice /flash0/\n"
                  "31-03-2025   18:00:22  |-- a/\n"
                  "31-03-2025   18:00:22  |   |-- b/\n"
                  "31-03-2025   18:00:22  |   |   |-- f.txt\n"
                  "\n\n");

    ukos_storage_teardown();
}

// ============================================================================
// The storage reservation
// ============================================================================

// A whole session leaves no reservation behind when nothing fails.

TEST(fs_session_balances_the_reservation) {

    ukos_storage_setup();
    local_flashReady();
    (void)ukos_storage_fs("/flash0", "-mkdir", "/d");
    ukos_storage_setImage("abc", sizeof(uKOS_header_t) + 3U);
    (void)ukos_storage_fs("/flash0", "-write", "/d/a.x");
    (void)ukos_storage_fs("/flash0", "-read", "/d/a.x");
    (void)ukos_storage_fs("/flash0", "-dir", nullptr);
    (void)ukos_storage_fs("/flash0", "-tree", nullptr);
    (void)ukos_storage_fs("/flash0", "-rm", "/d/a.x");
    (void)ukos_storage_fs("/flash0", "-unmount", nullptr);

    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH0].oNbReserve > 0U);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH0].oReserveDepth, 0);

    ukos_storage_teardown();
}
