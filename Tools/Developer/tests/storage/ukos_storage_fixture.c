/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Shared fixture of the FatFs storage suites.
 */

#include    "ukos_storage_fixture.h"

#include    <stdbool.h>
#include    <stddef.h>
#include    <stdint.h>
#include    <string.h>

#include    "ff.h"
#include    "fsys/fsys.h"
#include    "kern/kern.h"
#include    "kern/private/private_processes.h"
#include    "modules.h"
#include    "os_errors.h"
#include    "types.h"
#include    "ukos_fakes.h"
#include    "ukos_fakes_kern.h"
#include    "ukos_fakes_kernenv.h"
#include    "ukos_test.h"

extern  const   uKOS_module_t   aFs_Specifications;

static  const   char_t  *const  vDevices[] = { "/sdcard", "/sdnand", "/flash0", "/flash1" };

#define KNB_DEVICES     (sizeof(vDevices) / sizeof(vDevices[0]))

// 3 MiB: larger than the 2 MiB flash, so a write of the whole window can run
// the volume out of space.

#define KSZ_IMAGE       (3U * 1024U * 1024U)

static  proc_t      vRunning;
static  uint8_t     vImage[KSZ_IMAGE];

/*
 * \brief Unmount everything, whoever mounted it
 *
 * The model counts mounts; fsys_unmount() only calls f_unmount() on the last
 * one, so it is called until the count is back to zero. 64 is far more than
 * any test mounts. f_unmount() afterwards is unconditional and cheap: it only
 * clears FatFs's pointer for the drive, which drops a registration fs.c made.
 *
 */
static  void    local_drain(void) {

    for (size_t i = 0U; i < KNB_DEVICES; i++) {
        for (uint32_t j = 0U; j < 64U; j++) {
            (void)fsys_unmount(vDevices[i]);
        }
        (void)f_unmount(vDevices[i]);
    }
}

/*
 * \brief Every elevate restored, nesting allowed
 *
 * ukos_fake_privilegeBalanced() also forbids nesting, which is right for a
 * single kernel call and wrong here: fsys.c and the storage managers
 * elevate and then call the kernel, which elevates again. The real kern_setPrivilegeMode()
 * counts that nesting (oNestedPrivilege, privileges.c), so what matters is that
 * the depth never goes negative and ends at zero.
 *
 */
static  bool    local_privilegeNested(void) {
    int32_t     depth = 0;

    for (uint32_t i = 0U; i < g_kernenv.oPrivTraceLen; i++) {
        depth += (g_kernenv.oPrivTrace[i] == KPROC_PRIVILEGED) ? 1 : -1;
        if (depth < 0) {
            return false;
        }
    }
    return (g_kernenv.oNbElevate == g_kernenv.oNbRestorePriv);
}

void    ukos_storage_setup(void) {
    static  bool    vTableReady = false;

    ukos_t_begin("UTC0");

    (void)memset(&vRunning, 0, sizeof(vRunning));
    ukos_fake_setRunningProcess(&vRunning);

// Once per process: fsys.c and ffsystem.c keep mutex handles in statics that
// survive between tests, and re-initialising the table under them would hand
// those slots to the next creator.

    if (!vTableReady) {
        mutexes_init();
        vTableReady = true;
    }

    local_drain();
    g_fakes.outLen = 0U;
    g_fakes.out[0] = '\0';
    g_fakes.dprintfCalls = 0U;
}

void    ukos_storage_teardown(void) {
    DWORD   freeClusters;
    FATFS   *fs;

    local_drain();

    for (size_t i = 0U; i < KNB_DEVICES; i++) {
        EXPECT_EQ_I(f_getfree(vDevices[i], &freeClusters, &fs), FR_NOT_ENABLED);
    }
    EXPECT_TRUE(local_privilegeNested());
    EXPECT_TRUE(ukos_fake_interruptsBalanced());
}

void    ukos_storage_formatAndMount(const char_t *device) {

    EXPECT_EQ_I(fsys_mkfs(device),  KERR_FSYS_NOERR);
    EXPECT_EQ_I(fsys_mount(device), KERR_FSYS_NOERR);
}

int32_t ukos_storage_fs(const char_t *device, const char_t *option, const char_t *arg) {
    const   char_t  *argv[] = { "fs", device, option, arg };

    return aFs_Specifications.oExecution((arg == nullptr) ? 3U : 4U, argv);
}

void    ukos_storage_putFile(const char_t *path, const void *data, size_t size) {
    FIL     file;
    UINT    written = 0U;

    EXPECT_EQ_I(f_open(&file, path, (BYTE)(FA_WRITE | FA_CREATE_ALWAYS)), FR_OK);
    EXPECT_EQ_I(f_write(&file, data, (UINT)size, &written), FR_OK);
    EXPECT_EQ_U(written, size);
    EXPECT_EQ_I(f_close(&file), FR_OK);
}

void    ukos_storage_setImage(const char_t *text, uintptr_t length) {
    uKOS_header_t   header;

    (void)memset(&vImage[0], 0, sizeof(vImage));
    (void)memset(&header, 0, sizeof(header));
    header.oMemLocation   = KMEMU;
    header.oLnApplication = length;

    (void)memcpy(&vImage[0], &header, sizeof(header));
    if (text != nullptr) {
        (void)memcpy(&vImage[sizeof(header)], text, strlen(text));
    }
    ukos_fake_setUserMemory(&vImage[0], sizeof(vImage));
}
