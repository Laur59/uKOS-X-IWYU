/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * What the recording fsys model double saw - see model_fsys.c_inc next door.
 */

#ifndef UKOS_DOUBLE_FSYS_H
#define UKOS_DOUBLE_FSYS_H      1

#include    <stdbool.h>
#include    <stdint.h>

#include    "kern/kern.h"
#include    "types.h"

typedef enum {
            KUKOS_FSYS_NONE = 0U,
            KUKOS_FSYS_MKFS,
            KUKOS_FSYS_MOUNT,
            KUKOS_FSYS_UNMOUNT,
            KUKOS_FSYS_MKDIR,
            KUKOS_FSYS_OPEN,
            KUKOS_FSYS_CLOSE,
            KUKOS_FSYS_READ,
            KUKOS_FSYS_WRITE,
            KUKOS_FSYS_RM,
            KUKOS_FSYS_DIR,
            KUKOS_FSYS_TREE
} ukos_fsysOp_t;

typedef struct {
            ukos_fsysOp_t   oOp;
    const   char_t          *oDevice;
    const   void            *oArg1;             // The arguments after the device, in order
    const   void            *oArg2;
    const   void            *oArg3;
    const   mutx_t          *oMutex;            // "Protect_Fsys_API" on the running core, or nullptr
            bool            oMutexHeld;         // ... and locked by a process during the call
            int32_t         oMutexCounter;
            int32_t         oPrivilegeOpen;     // Elevates minus restores so far
            uint32_t        oIntDepth;          // Open INTERRUPTION_OFF scopes
} ukos_fsysCall_t;

typedef struct {
            int32_t         oRc;                // What every stub returns
            uint32_t        oNbCalls;
            ukos_fsysCall_t oLast;
} ukos_fsysDouble_t;

extern  ukos_fsysDouble_t   g_fsysDouble;

#endif
