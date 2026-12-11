/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Shared fixture of the FatFs storage suites.
 */

#ifndef UKOS_STORAGE_FIXTURE_H
#define UKOS_STORAGE_FIXTURE_H  1

#include    <stddef.h>
#include    <stdint.h>

#include    "types.h"

// Every suite in ukos_tests_storage_fatfs shares ONE FatFs: one volume table in
// ff.c, one mutex table in ffsystem.c, the three fsysVolume_t of the model
// (statics inside fsys.c) and the three FATFS of fs.c. None of them can be
// reset from outside, and run-tests runs a suite both in one process and one
// process per test (-i). So a test must leave every volume unmounted, and the
// fixture checks that it did:
//
//   ukos_storage_setup()     blank RAM disks, pinned clock, then drain;
//   ukos_storage_teardown()  drain, then EXPECT every drive unregistered.
//
// Draining calls fsys_unmount() until the model's mount count is back to zero
// and then f_unmount() on each drive, which also drops a registration fs.c made.
// It cannot close a file a test left open: the test must close its own.

extern  void    ukos_storage_setup(void);
extern  void    ukos_storage_teardown(void);

// fsys_mkfs() then fsys_mount(), asserting both.

extern  void    ukos_storage_formatAndMount(const char_t *device);

// Run the fs command: "fs <device> <option> [<argument>]". arg may be nullptr.

extern  int32_t ukos_storage_fs(const char_t *device, const char_t *option, const char_t *arg);

// Create a file straight through FatFs, bypassing both modules under test.
// path is a full FatFs path such as "/flash0/a.txt". Asserts success.

extern  void    ukos_storage_putFile(const char_t *path, const void *data, size_t size);

// Point the user memory at a buffer holding a downloadable-application image:
// a uKOS-X header claiming `length` bytes, followed by `text`.

extern  void    ukos_storage_setImage(const char_t *text, uintptr_t length);

#endif
