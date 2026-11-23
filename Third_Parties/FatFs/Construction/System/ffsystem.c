/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    uKOS code of user Provided OS Dependent Functions for FatFs
 */

#include    "ff.h"
#include    "osal_ukos_interface.h"

// Allocate/Free a Memory Block
// ============================

#if (FF_USE_LFN == 3)

void    *ff_memalloc(UINT msize) {
    uint8_t     *address;

    address= (uint8_t *)memo_malloc(KMEMO_ALIGN_8, (msize * sizeof(uint8_t)), "FatFs");
    return (address);
}

void    ff_memfree(void *mblock) {

    memo_free(mblock);
}
#endif

// Mutex management
// ================

#if (FF_FS_REENTRANT == 1)

// Mutex handle table

static  mutx_t  *Mutex[FF_VOLUMES + 1] = { nullptr };

// Create mutex primitive

int ff_mutex_create(int vol) {
    int32_t     status;
    mutx_t      *mutex = nullptr;

    if ((vol < 0) || (vol > FF_VOLUMES) || (Mutex[vol] != nullptr)) {
        return (0);
    }

    status = kern_createMutex(nullptr, &mutex);
    if ((status != KERR_KERN_NOERR) || (mutex == nullptr)) {
        return (0);
    }

    Mutex[vol] = mutex;
    return (1);
}

// Delete mutex primitive

void    ff_mutex_delete(int vol) {
    int32_t     status;
    mutx_t      *mutex;

    if ((vol < 0) || (vol > FF_VOLUMES) || (Mutex[vol] == nullptr)) {
        return;
    }

    mutex = Mutex[vol];
    status = kern_killMutex(mutex);

    if (status == KERR_KERN_NOERR) {
        Mutex[vol] = nullptr;
    }
}

// Request mutex primitive

int ff_mutex_take(int vol) {
    int32_t     status;
    mutx_t      *mutex;

    if ((vol < 0) || (vol > FF_VOLUMES) || (Mutex[vol] == nullptr)) {
        return 0;
    }

    mutex = Mutex[vol];
    status = kern_lockMutex(mutex, FF_FS_TIMEOUT);
    return ((status == KERR_KERN_NOERR) ? (1) : (0));
}

// Release mutex primitive

void    ff_mutex_give(int vol) {
    mutx_t      *mutex;

    if ((vol < 0) || (vol > FF_VOLUMES) || (Mutex[vol] == nullptr)) {
        return;
    }

    mutex = Mutex[vol];
    kern_unlockMutex(mutex);
}

#endif

