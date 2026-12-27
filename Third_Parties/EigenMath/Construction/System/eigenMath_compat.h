/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Keep the EigenMath archive independent of the C library it is linked with.
 *
 * The archive is compiled once, against newlib, and linked with newlib, picolibc or
 * LLVM libc. The ctype.h and math.h macros of newlib expand to internals (_ctype_,
 * __fpclassifyd) that the other libraries do not have: replace them here and in
 * eigenMath_libm.h.
 */

#pragma once

#include    <ctype.h>
#include    <math.h>
#include    <setjmp.h>

#include    "eigenMath_libm.h"

// Character classes (ASCII, "C" locale)

#undef  isalnum
#undef  isalpha
#undef  isdigit
#undef  islower
#undef  isupper

#define isalnum(c)      eigenMath_isalnum(c)
#define isalpha(c)      eigenMath_isalpha(c)
#define isdigit(c)      eigenMath_isdigit(c)
#define islower(c)      eigenMath_islower(c)
#define isupper(c)      eigenMath_isupper(c)

static  inline  int eigenMath_isdigit(int c) { return ((c >= '0') && (c <= '9')); }
static  inline  int eigenMath_islower(int c) { return ((c >= 'a') && (c <= 'z')); }
static  inline  int eigenMath_isupper(int c) { return ((c >= 'A') && (c <= 'Z')); }
static  inline  int eigenMath_isalpha(int c) { return (eigenMath_islower(c) || eigenMath_isupper(c)); }
static  inline  int eigenMath_isalnum(int c) { return (eigenMath_isalpha(c) || eigenMath_isdigit(c)); }

// Non-local jumps. LLVM libc has none on RISC-V (eigenMath_setjmp.c). On Arm the
// jmp_buf of newlib is the largest of the three, so the one of the library is used.

#if (defined(__riscv))
typedef struct { unsigned long oReg[14]; double oFpReg[12]; } eigenMath_jmpBuf_t[1];

extern  int     eigenMath_setjmp(eigenMath_jmpBuf_t environment) __attribute__((returns_twice));
extern  void    eigenMath_longjmp(eigenMath_jmpBuf_t environment, int value) __attribute__((noreturn));

#undef  setjmp
#undef  longjmp
#define jmp_buf         eigenMath_jmpBuf_t
#define setjmp(e)       eigenMath_setjmp(e)
#define longjmp(e, v)   eigenMath_longjmp((e), (v))
#endif
