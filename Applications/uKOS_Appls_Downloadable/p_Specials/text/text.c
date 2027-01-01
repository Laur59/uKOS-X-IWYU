/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    Demo of a C application.
 *          This application shows how to operate with the uKOS-X uKernel.
 */

#include    "modules.h"
#include    "types.h"

extern  const   char_t          aText[];
extern          uintptr_t       linker_lnApplication;
extern          uKOS_module_t   aUserAppl_Specifications;

[[gnu::section(".header")]]
const   uKOS_header_t   appHeader = {
                            KMEMU,
                            nullptr,
                            (uintptr_t)&linker_lnApplication,
                            (const uKOS_module_t *)(const void *)aText
                        };

const   char_t  aText[] =
#include    "text.h"
