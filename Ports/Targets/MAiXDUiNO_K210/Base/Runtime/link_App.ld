/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    Linker description for uKOS-X applications.
 *          Privileged only support
 *
 *                       CODE
 * linker_stTEXT     +-----------------+
 *                   |                 |
 *                   | .header         |
 *                   | .text           |
 *                   | .ctor           |
 *                   | .dtor           |
 * linker_enCTOR     |                 |
 * linker_enDTOR     |                 |
 * linker_enTEXT     |                 |
 * linker_stRODATA   +-----------------+
 *                   |                 |
 *                   | .rodata         |
 * linker_enRODATA   |                 |
 * linker_stDATA     +-----------------+
 *                   |                 |
 *                   | .data           |
 * linker_enDATA     |                 |
 * linker_stBSS      +-----------------+
 *                   |                 |
 *                   | .bss            |
 * linker_enBSS      | COMMON          |
 *                   |                 |
 * _end              +-----------------+
 */

ENTRY(aStart)
EXTERN(aStart)                                  /* Lets PROVIDE define it for data-only apps */

MEMORY {
    prgm_code (rx)  : ORIGIN = 0x80400000, LENGTH = 512K
    prgm_data (rwx) : ORIGIN = 0x80480000, LENGTH = 512K
}

PROVIDE(aStart = ORIGIN(prgm_code));

INCLUDE     application.ld
