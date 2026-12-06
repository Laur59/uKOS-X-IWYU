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
#include    "ukos_fakes_storage.h"
#include    "ukos_storage_fixture.h"
#include    "ukos_test.h"

extern  const   uKOS_module_t   aFs_Specifications;

#define KPROTOCOL   "ERR: Protocol error\n"
#define KNODEVICE   "ERR: The device does not exist\n"
#define KFSPROBLEM  "ERR: FS problem\n"

/*
 * \brief Format and mount /flash through the command itself
 *
 */
static  void    local_flashReady(void) {

    (void)ukos_storage_fs("/flash", "-mkfs", nullptr);
    (void)ukos_storage_fs("/flash", "-mount", nullptr);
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
    const   char_t  *two[]  = { "fs", "/flash" };
    const   char_t  *five[] = { "fs", "/flash", "-mkdir", "/a", "/b" };

    ukos_storage_setup();

    (void)aFs_Specifications.oExecution(2U, two);
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)aFs_Specifications.oExecution(5U, five);
    EXPECT_OUT_IS(KPROTOCOL);

    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH].oNbReserve, 0U);
    ukos_storage_teardown();
}

TEST(fs_unknown_option_is_a_protocol_error) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash", "-format", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);

// An argc-3 option given with an argument, and the reverse, are both unknown:
// the dispatch is by count first.

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-mkfs", "/a");
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-mkdir", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);

    EXPECT_EQ_U(g_disk[KUKOS_DISK_FLASH].oNbReserve, 0U);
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

    status = ukos_storage_fs("/flash", "-format", nullptr);
    EXPECT_OUT_IS(KPROTOCOL);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    status = ukos_storage_fs("/usb", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);
    KNOWN_BUG("fs-failure-returns-success-cli", status == EXIT_OS_SUCCESS_CLI);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    status = ukos_storage_fs("/flash", "-mount", nullptr);           // blank disk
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

    (void)ukos_storage_fs("/flash/", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flas", "-mount", nullptr);
    EXPECT_OUT_IS(KNODEVICE);

    ukos_storage_teardown();
}

// ============================================================================
// -mkfs / -mount / -unmount
// ============================================================================

TEST(fs_mkfs_formats_the_flash_as_fat12) {
    FATFS       fs;
    int32_t     status;

    ukos_storage_setup();

    status = ukos_storage_fs("/flash", "-mkfs", nullptr);
    EXPECT_EQ_I(status, EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("f_mkfs needs some time ...\n/flash formatted\n\n");

// Read the result back with FatFs's own mount, not the command's.

    (void)memset(&fs, 0, sizeof(fs));
    EXPECT_EQ_I(f_mount(&fs, "/flash", 1), FR_OK);
    EXPECT_EQ_U(fs.fs_type, FS_FAT12);
    EXPECT_EQ_U(fs.ssize, 4096U);
    EXPECT_EQ_U(fs.n_fats, 1U);
    EXPECT_EQ_U(fs.n_rootdir, 512U);
    EXPECT_EQ_I(f_unmount("/flash"), FR_OK);

    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH].oReserveDepth, 0);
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

    g_disk[KUKOS_DISK_FLASH].oFailWriteOnCall = 1U;
    (void)ukos_storage_fs("/flash", "-mkfs", nullptr);
    EXPECT_OUT_IS("f_mkfs needs some time ...\nf_mkfs /flash error (1)\n" KFSPROBLEM);

    ukos_storage_teardown();
}

TEST(fs_mount_and_unmount) {
    DWORD   freeClusters;
    FATFS   *fs;

    ukos_storage_setup();
    (void)ukos_storage_fs("/flash", "-mkfs", nullptr);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash", "-mount", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/flash mounted\n\n");
    EXPECT_EQ_I(f_getfree("/flash", &freeClusters, &fs), FR_OK);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash", "-unmount", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/flash unmounted\n\n");
    EXPECT_EQ_I(f_getfree("/flash", &freeClusters, &fs), FR_NOT_ENABLED);

    ukos_storage_teardown();
}

TEST(fs_mount_of_a_blank_device_fails) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash", "-mount", nullptr);
    EXPECT_OUT_IS("f_mount /flash error (13)\n" KFSPROBLEM);         // FR_NO_FILESYSTEM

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

    EXPECT_EQ_I(ukos_storage_fs("/flash", "-mkdir", "/Docs"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\n");
    EXPECT_EQ_I(f_stat("/flash/Docs", &info), FR_OK);
    EXPECT_TRUE((info.fattrib & AM_DIR) != 0U);

// FR_EXIST is accepted on purpose: -mkdir is idempotent.

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash", "-mkdir", "/Docs"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\n");

    ukos_storage_teardown();
}

TEST(fs_mkdir_needs_the_parent) {

    ukos_storage_setup();
    local_flashReady();

    (void)ukos_storage_fs("/flash", "-mkdir", "/a/b");
    EXPECT_OUT_IS("f_mkdir /flash/a/b error (5)\n" KFSPROBLEM);       // FR_NO_PATH

    ukos_storage_teardown();
}

TEST(fs_mkdir_on_an_unmounted_device_fails) {

    ukos_storage_setup();

    (void)ukos_storage_fs("/flash", "-mkdir", "/a");
    EXPECT_OUT_IS("f_mkdir /flash/a error (12)\n" KFSPROBLEM);        // FR_NOT_ENABLED

    ukos_storage_teardown();
}

// The path is composed in an 80-byte buffer: device + argument + NUL. "/flash"
// and a 74-character argument need 81 bytes and are refused; 73 fit exactly.

TEST(fs_path_longer_than_the_buffer_is_refused) {
    char_t  name[80];

    ukos_storage_setup();
    local_flashReady();

    (void)memset(&name[0], 'a', sizeof(name));
    name[0] = '/';

    name[74] = '\0';
    (void)ukos_storage_fs("/flash", "-mkdir", &name[0]);
    EXPECT_OUT_IS(KPROTOCOL);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    name[73] = '\0';
    (void)ukos_storage_fs("/flash", "-mkdir", &name[0]);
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

    status = ukos_storage_fs("/flash", "-write", "/app.x");
    EXPECT_EQ_I(status, EXIT_OS_SUCCESS_CLI);
    (void)snprintf(expected, sizeof(expected), "/app.x written %" PRIuPTR "\n\n", length);
    EXPECT_OUT_IS(expected);
    EXPECT_EQ_I(local_fileSize("/flash/app.x"), (int64_t)length);

    ukos_storage_teardown();
}

TEST(fs_read_displays_the_image_after_its_header) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("line 1\nline 2\n", sizeof(uKOS_header_t) + 14U);
    (void)ukos_storage_fs("/flash", "-write", "/app.x");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    EXPECT_EQ_I(ukos_storage_fs("/flash", "-read", "/app.x"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\nline 1\nline 2\n\n");

    ukos_storage_teardown();
}

// Control characters other than \n and bytes >= 0x7F are shown as '.'; a NUL
// ends the 80-byte chunk it is in (alignment padding), not the file.

TEST(fs_read_masks_non_printable_bytes) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("a\tb\x7F" "c\xC3\xA9" "d\r\n", sizeof(uKOS_header_t) + 10U);
    (void)ukos_storage_fs("/flash", "-write", "/app.x");

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-read", "/app.x");
    EXPECT_OUT_IS("\na.b.c..d.\n\n");

    ukos_storage_teardown();
}

TEST(fs_write_refuses_a_memory_without_an_image) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("x", 0U);                                  // a zero length is no image

    (void)ukos_storage_fs("/flash", "-write", "/app.x");
    EXPECT_OUT_IS("header  error (0)\n" KPROTOCOL);
    EXPECT_EQ_I(local_fileSize("/flash/app.x"), -1);

    ukos_storage_teardown();
}

TEST(fs_write_refuses_a_length_beyond_the_window) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("x", (3U * 1024U * 1024U) + 1U);

    (void)ukos_storage_fs("/flash", "-write", "/app.x");
    EXPECT_OUT_IS("header  error (0)\n" KPROTOCOL);

    ukos_storage_teardown();
}

// f_write() returns FR_OK with fewer bytes written when the volume fills up;
// fs.c checks only the result code, so it reports the short count as a
// success and leaves a truncated file. See DEFECTS.md.

TEST(fs_write_reports_a_full_volume_as_success) {
            int32_t     status;
    const   uintptr_t   length = 3U * 1024U * 1024U;
            int64_t     size;

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_setImage("big", length);

    status = ukos_storage_fs("/flash", "-write", "/big.x");
    size   = local_fileSize("/flash/big.x");

    EXPECT_TRUE((size > 0) && (size < (int64_t)length));
    KNOWN_BUG("fs-write-ignores-short-write",
              (status == EXIT_OS_SUCCESS_CLI) && (strstr(&g_fakes.out[0], "ERR") == nullptr));

    ukos_storage_teardown();
}

TEST(fs_read_refuses_a_file_without_a_header) {
    static  const   char    vText[] = "not an application image, just text, long enough for a header";

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash/t.txt", vText, sizeof(vText));

    (void)ukos_storage_fs("/flash", "-read", "/t.txt");
    EXPECT_OUT_IS("header /flash/t.txt error (0)\n" KPROTOCOL);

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
        ukos_storage_putFile("/flash/h.x", &header, sizeof(header));

        (void)ukos_storage_fs("/flash", "-read", "/h.x");
        (void)snprintf(expected, sizeof(expected), "header /flash/h.x error (0)\n%s", KPROTOCOL);
        EXPECT_OUT_IS(expected);

        ukos_storage_teardown();
    }
}

TEST(fs_read_refuses_a_file_shorter_than_a_header) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash/t.txt", "abc", 3U);

    (void)ukos_storage_fs("/flash", "-read", "/t.txt");
    EXPECT_OUT_IS("header /flash/t.txt error (0)\n" KPROTOCOL);

    ukos_storage_teardown();
}

TEST(fs_read_of_a_missing_file) {

    ukos_storage_setup();
    local_flashReady();

    (void)ukos_storage_fs("/flash", "-read", "/none.x");
    EXPECT_OUT_IS("f_open /flash/none.x error (4)\n" KFSPROBLEM);     // FR_NO_FILE

    ukos_storage_teardown();
}

// ============================================================================
// -rm
// ============================================================================

TEST(fs_rm_removes_a_file_and_an_empty_folder) {

    ukos_storage_setup();
    local_flashReady();
    ukos_storage_putFile("/flash/t.txt", "abc", 3U);
    EXPECT_EQ_I(f_mkdir("/flash/d"), FR_OK);

    EXPECT_EQ_I(ukos_storage_fs("/flash", "-rm", "/t.txt"), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("/t.txt removed\n\n");
    EXPECT_EQ_I(local_fileSize("/flash/t.txt"), -1);

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-rm", "/d");
    EXPECT_OUT_IS("/d removed\n\n");

    ukos_storage_teardown();
}

TEST(fs_rm_refuses_a_missing_file_and_a_full_folder) {

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash/d"), FR_OK);
    ukos_storage_putFile("/flash/d/t.txt", "abc", 3U);

    (void)ukos_storage_fs("/flash", "-rm", "/none");
    EXPECT_OUT_IS("f_unlink /flash/none error (4)\n" KFSPROBLEM);     // FR_NO_FILE

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    (void)ukos_storage_fs("/flash", "-rm", "/d");
    EXPECT_OUT_IS("f_unlink /flash/d error (7)\n" KFSPROBLEM);        // FR_DENIED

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
    EXPECT_EQ_I(f_mkdir("/flash/Docs"), FR_OK);
    ukos_storage_putFile("/flash/a.txt", "12345", 5U);

    EXPECT_EQ_I(ukos_storage_fs("/flash", "-dir", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_HAS("\nDirectory /flash/\n"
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

    (void)ukos_storage_fs("/flash", "-dir", nullptr);
    EXPECT_OUT_IS("\nDirectory /flash/\nf_opendir /flash/ error (12)\n" KFSPROBLEM);

    ukos_storage_teardown();
}

// ============================================================================
// -tree
// ============================================================================

TEST(fs_tree_walks_four_levels) {

    ukos_storage_setup();
    local_flashReady();
    EXPECT_EQ_I(f_mkdir("/flash/a"),         FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash/a/b"),       FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash/a/b/c"),     FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash/a/b/c/d"),   FR_OK);
    EXPECT_EQ_I(f_mkdir("/flash/a/b/c/d/e"), FR_OK);
    ukos_storage_putFile("/flash/a/f.txt", "x", 1U);

// 2025-03-31 18:00:22 UTC, the pinned clock. Directories are opened down to
// depth 3, so d is listed and its content (e) is not. The command does not
// indent by depth.

    EXPECT_EQ_I(ukos_storage_fs("/flash", "-tree", nullptr), EXIT_OS_SUCCESS_CLI);
    EXPECT_OUT_IS("\nDevice /flash/\n"
                  "31-03-2025   18:00:22  a/\n"
                  "31-03-2025   18:00:22  b/\n"
                  "31-03-2025   18:00:22  c/\n"
                  "31-03-2025   18:00:22  d/\n"
                  "31-03-2025   18:00:22     f.txt\n"
                  "\n\n");

    ukos_storage_teardown();
}

// listDirectoryTree() returns void and swallows every FatFs error, so the
// command cannot fail: an unmounted volume, or one that does not exist, prints
// an empty tree and reports success. See DEFECTS.md.

TEST(fs_tree_cannot_report_an_error) {
    int32_t     status;

    ukos_storage_setup();

    status = ukos_storage_fs("/flash", "-tree", nullptr);
    KNOWN_BUG("fs-tree-swallows-errors",
              (status == EXIT_OS_SUCCESS_CLI) && (strcmp(&g_fakes.out[0], "\nDevice /flash/\n\n\n") == 0));

    g_fakes.outLen = 0U; g_fakes.out[0] = '\0';
    status = ukos_storage_fs("/usb", "-tree", nullptr);
    KNOWN_BUG("fs-tree-swallows-errors",
              (status == EXIT_OS_SUCCESS_CLI) && (strstr(&g_fakes.out[0], "ERR") == nullptr));

    ukos_storage_teardown();
}

// ============================================================================
// The storage reservation
// ============================================================================

// A whole session leaves no reservation behind when nothing fails.

TEST(fs_session_balances_the_reservation) {

    ukos_storage_setup();
    local_flashReady();
    (void)ukos_storage_fs("/flash", "-mkdir", "/d");
    ukos_storage_setImage("abc", sizeof(uKOS_header_t) + 3U);
    (void)ukos_storage_fs("/flash", "-write", "/d/a.x");
    (void)ukos_storage_fs("/flash", "-read", "/d/a.x");
    (void)ukos_storage_fs("/flash", "-dir", nullptr);
    (void)ukos_storage_fs("/flash", "-tree", nullptr);
    (void)ukos_storage_fs("/flash", "-rm", "/d/a.x");
    (void)ukos_storage_fs("/flash", "-unmount", nullptr);

    EXPECT_TRUE(g_disk[KUKOS_DISK_FLASH].oNbReserve > 0U);
    EXPECT_EQ_I(g_disk[KUKOS_DISK_FLASH].oReserveDepth, 0);

    ukos_storage_teardown();
}
