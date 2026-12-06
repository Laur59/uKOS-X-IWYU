/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    file system manager.
 */

#include    "fsys.h"

#include    <stdint.h>
#include    <stdlib.h>         // for exit

#include    "kern/kern.h"      // for KWAIT_INFINITY, kern_lockMutex, kern_unlo...
#include    "macros.h"
#include    "macros_core.h"
#include    "macros_soc.h"
#include    "modules.h"
#include    "os_errors.h"
#include    "record/record.h"
#include    "spin.h"

#ifdef CONFIG_MAN_FSYS_S

#include    "model_fsys.c_inc"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "fsys         file system manager.                      (c) EFr-2026";
STRG_LOC_CONST(aStrHelp[])        = "file system manager\n"
                                    "===================\n\n"

                                    "This manager ...\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2026\n\n";

MODULE(
    Fsys,                           // Module name (the first letter has to be upper case)
    KID_FAM_STORAGE,                // Family (defined in the module.h)
    KNUM_FSYS,                      // Module identifier (defined in the module.h)
    nullptr,                        // Address of the initialisation code (early pre-init)
    nullptr,                        // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    nullptr,                        // Address of the clean code (clean the module)
    " 1.0",                         // Revision string (major . minor)
    (1U<<BSHOW),                    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    0                               // Execution cores
);

// Library specific
// ================

#define KFSYS_MUTEX_API "Protect_Fsys_API"

static  mutx_t      *vFsys_API[KNB_CORES];


        #if (KNB_CORES > 1)
        spinlock_t  vFsys = SPIN_LOCK_INIT;
        #endif

// Prototypes

static  void        local_init(void);

/*
 * \brief Format the device
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 *
 *    status = fsys_mkfs(device);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_mkfs(const char_t *device) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_mkfs(device);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Mount the device
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 *
 *    status = fsys_mount(device);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_mount(const char_t *device) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_mount(device);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Unmount the device
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 *
 *    status = fsys_unmount(device);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_unmount(const char_t *device) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_unmount(device);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Create a folder
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 * const    char_t     *folder = "/myFolder";
 *
 *    status = fsys_mkdir(device, folder);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \param[in]   *folder             Ptr on the folder id
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_mkdir(const char_t *device, const char_t *folder) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_mkdir(device, folder);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Open a file
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t       status;
 *          fsysFile_t    fp = { 0 };
 * const    char_t        *device = "/sdcard";
 * const    char_t        *file = "/myFolder/file.xyz";
 * const    char_t        *opt = "r+";
 *
 *    status = fsys_open(device, file, opt, &fp);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \param[in]   *file               Ptr on the file id
 * \param[in]   *opt                Ptr on the option id
 * \param[out]  *fp                 Ptr on the file
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_open(const char_t *device, const char_t *file, const char_t *opt, fsysFile_t *fp) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_open(device, file, opt, fp);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Close a file
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t       status;
 * fsysFile_t    fp;
 *
 *    status = fsys_close(&fp);
 *    ....
 * \endcode
 *
 * \param[in, out]  *fp                 Ptr on the file
 * \return          KERR_FSYS_NOERR     OK
 * \return          KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_close(fsysFile_t *fp) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_close(fp);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Read a file
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t       status;
 * fsysFile_t    fp;
 * uint32_t      size = 34u;
 * uint8_t       memory[1000];
 *
 *    status = fsys_read(&fp, memory, &size);
 *    ....
 * \endcode
 *
 * \param[in]       *fp                 Ptr on the file
 * \param[out]      *memory             Ptr on the memory
 * \param[in, out]  *size               Ptr on the number of bytes to read, updated with the number of bytes actually read
 * \return          KERR_FSYS_NOERR     OK
 * \return          KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_read(fsysFile_t *fp, void *memory, uint32_t *size) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_read(fp, memory, size);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Write a file
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t       status;
 *          fsysFile_t    fp;
 *          uint32_t      size = 34u;
 * const    uint8_t       memory[1000] = "This is an example ...";
 *
 *    status = fsys_write(&fp, memory, &size);
 *    ....
 * \endcode
 *
 * \param[in]       *fp                 Ptr on the file
 * \param[in]       *memory             Ptr on the memory
 * \param[in, out]  *size               Ptr on the number of bytes to write, updated with the number of bytes actually written
 * \return          KERR_FSYS_NOERR     OK
 * \return          KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_write(fsysFile_t *fp, const void *memory, uint32_t *size) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_write(fp, memory, size);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief Remove a file (or an empty folder)
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 * const    char_t     *file = "/myFolder/file.xyz";
 *
 *    status = fsys_rm(device, file);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \param[in]   *file               Ptr on the file id
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_rm(const char_t *device, const char_t *file) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_rm(device, file);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief List of the device directory
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 *
 *    status = fsys_dir(device, KSYST);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \param[in]   serialManager       Serial Communication Manager
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_dir(const char_t *device, serialManager_t serialManager) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_dir(device, serialManager);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

/*
 * \brief List of the device directory tree
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     *device = "/sdcard";
 *
 *    status = fsys_tree(device, KSYST);
 *    ....
 * \endcode
 *
 * \param[in]   *device             Ptr on the device id (/sdcard, /sdnand, /flash)
 * \param[in]   serialManager       Serial Communication Manager
 * \return      KERR_FSYS_NOERR     OK
 * \return      KERR_FSYS_XXXXX     Error code (see \ref os_errors)
 *
 */
int32_t fsys_tree(const char_t *device, serialManager_t serialManager) {
    int32_t     status;
    uint32_t    core;

    core = GET_RUNNING_CORE;

    PRIVILEGE_ELEVATE;
    local_init();

    kern_lockMutex(vFsys_API[core], KWAIT_INFINITY);
    SPIN_LOCK(vFsys);

    status = stub_fsys_tree(device, serialManager);

    SPIN_UNLOCK(vFsys);
    kern_unlockMutex(vFsys_API[core]);

    PRIVILEGE_RESTORE;
    return status;
}

// Local routines
// ==============

/*
 * \brief local_init
 *
 * - This function initialises the manager and
 *   has to be called at least once
 *
 */
static  void    local_init(void) {
            uint32_t    core;
    static  bool        vInit[KNB_CORES] = MCSET(false);

    core = GET_RUNNING_CORE;

    INTERRUPTION_OFF;
    if (!vInit[core]) {
        vInit[core] = true;

        if (kern_createMutex(KFSYS_MUTEX_API, &vFsys_API[core]) != KERR_KERN_NOERR) { LOG(KFATAL_MANAGER, "fsys: create mutx"); exit(EXIT_OS_PANIC); }
    }
    INTERRUPTION_RESTORE;
}

#endif

