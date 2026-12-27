# Double-precision functions of EigenMath

musl 1.1.16 functions (most of them from FreeBSD's msun, Copyright (C) 1993 Sun
Microsystems), copied from `lib/libm_dbl` of the MicroPython tree that
`Third_Parties/MicroPython` fetches. Each file keeps its own notice; the files without one
are covered by the MIT licence of musl, in `LICENSE`.

LLVM libc has no double-precision `acosh`, `asinh`, `atanh`, `erf`, `erfc`, `lgamma` and
`tgamma`, nor `acos` and `asin` on RISC-V. The archive carries them for every C library, so
that one `libEigenMath.a` serves newlib, picolibc and LLVM libc.

Two changes were made to the copies:

- `libm.h` includes `../eigenMath_libm.h` instead of `<math.h>`. That header gives every
  function a private `eigenMath_` name, so that none can collide with the C library
- `lgamma.c` includes `libm.h` instead of `<math.h>`

`lgamma` is the compact musl variant, `log(|tgamma(x)|)` below 128: its absolute error stays
around 1e-16 near its zeros (1, 2 and the negative ones), so the relative error grows there.
