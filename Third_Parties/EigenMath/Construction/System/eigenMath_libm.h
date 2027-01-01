/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
 *
 * Private names of the double-precision functions that EigenMath carries itself
 * (Construction/System/libm), because not every C library has them.
 */

#pragma once

#include    <math.h>

#undef  acos
#undef  acosh
#undef  asin
#undef  asinh
#undef  atanh
#undef  erf
#undef  erfc
#undef  lgamma
#undef  tgamma

#define acos            eigenMath_acos
#define acosh           eigenMath_acosh
#define asin            eigenMath_asin
#define asinh           eigenMath_asinh
#define atanh           eigenMath_atanh
#define erf             eigenMath_erf
#define erfc            eigenMath_erfc
#define lgamma          eigenMath_lgamma
#define tgamma          eigenMath_tgamma

// Classification macros: those of newlib call its internals (__fpclassifyd, __signbitd)

#undef  isfinite
#undef  signbit
#define isfinite(x)     __builtin_isfinite(x)
#define signbit(x)      __builtin_signbit(x)

// Internal functions of the libm directory

#define __sin           eigenMath_kernelSin
#define __cos           eigenMath_kernelCos
#define __lgamma_r      eigenMath_lgamma_r

// Prototypes

extern  double  acos(double x);
extern  double  acosh(double x);
extern  double  asin(double x);
extern  double  asinh(double x);
extern  double  atanh(double x);
extern  double  erf(double x);
extern  double  erfc(double x);
extern  double  lgamma(double x);
extern  double  tgamma(double x);
