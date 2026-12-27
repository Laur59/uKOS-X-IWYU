/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * setjmp() and longjmp() for RISC-V, which LLVM libc does not provide there.
 * The layout is the one of eigenMath_jmpBuf_t: ra, sp, s0..s11, fs0..fs11.
 */

#if (defined(__riscv))
#include    <stddef.h>

#include    "eigenMath_compat.h"

#if (__riscv_xlen == 64)
#define KSZ_REG     "8"
#define KSTORE      "sd "
#define KLOAD       "ld "
#else
#define KSZ_REG     "4"
#define KSTORE      "sw "
#define KLOAD       "lw "
#endif

#if (defined(__riscv_float_abi_single))
#error "eigenMath_setjmp: the single-precision hard-float ABI is not supported"
#endif

_Static_assert(offsetof(__typeof__(((eigenMath_jmpBuf_t *)0)[0][0]), oFpReg) == (14 * sizeof(unsigned long)),
               "eigenMath_jmpBuf_t: the FP registers have to follow the 14 integer ones");

/*
 * \brief eigenMath_setjmp
 *
 * - Save the callee-saved registers and return 0
 *
 */
__attribute__((naked))
int     eigenMath_setjmp([[maybe_unused]] eigenMath_jmpBuf_t environment) {

    __asm volatile (
        KSTORE " ra, 0*" KSZ_REG "(a0)   \n"
        KSTORE " sp, 1*" KSZ_REG "(a0)   \n"
        KSTORE " s0, 2*" KSZ_REG "(a0)   \n"
        KSTORE " s1, 3*" KSZ_REG "(a0)   \n"
        KSTORE " s2, 4*" KSZ_REG "(a0)   \n"
        KSTORE " s3, 5*" KSZ_REG "(a0)   \n"
        KSTORE " s4, 6*" KSZ_REG "(a0)   \n"
        KSTORE " s5, 7*" KSZ_REG "(a0)   \n"
        KSTORE " s6, 8*" KSZ_REG "(a0)   \n"
        KSTORE " s7, 9*" KSZ_REG "(a0)   \n"
        KSTORE " s8, 10*" KSZ_REG "(a0)   \n"
        KSTORE " s9, 11*" KSZ_REG "(a0)   \n"
        KSTORE " s10, 12*" KSZ_REG "(a0)   \n"
        KSTORE " s11, 13*" KSZ_REG "(a0)   \n"
#if (defined(__riscv_float_abi_double))
        "fsd   fs0, 14*" KSZ_REG "+0*8(a0) \n"
        "fsd   fs1, 14*" KSZ_REG "+1*8(a0) \n"
        "fsd   fs2, 14*" KSZ_REG "+2*8(a0) \n"
        "fsd   fs3, 14*" KSZ_REG "+3*8(a0) \n"
        "fsd   fs4, 14*" KSZ_REG "+4*8(a0) \n"
        "fsd   fs5, 14*" KSZ_REG "+5*8(a0) \n"
        "fsd   fs6, 14*" KSZ_REG "+6*8(a0) \n"
        "fsd   fs7, 14*" KSZ_REG "+7*8(a0) \n"
        "fsd   fs8, 14*" KSZ_REG "+8*8(a0) \n"
        "fsd   fs9, 14*" KSZ_REG "+9*8(a0) \n"
        "fsd   fs10, 14*" KSZ_REG "+10*8(a0) \n"
        "fsd   fs11, 14*" KSZ_REG "+11*8(a0) \n"
#endif
        "li     a0, 0               \n"
        "ret                        \n"
    );
}

/*
 * \brief eigenMath_longjmp
 *
 * - Restore the callee-saved registers and return from eigenMath_setjmp()
 *   with the value, or with 1 if it is 0
 *
 */
__attribute__((naked))
void    eigenMath_longjmp([[maybe_unused]] eigenMath_jmpBuf_t environment, [[maybe_unused]] int value) {

    __asm volatile (
        KLOAD " ra, 0*" KSZ_REG "(a0)   \n"
        KLOAD " sp, 1*" KSZ_REG "(a0)   \n"
        KLOAD " s0, 2*" KSZ_REG "(a0)   \n"
        KLOAD " s1, 3*" KSZ_REG "(a0)   \n"
        KLOAD " s2, 4*" KSZ_REG "(a0)   \n"
        KLOAD " s3, 5*" KSZ_REG "(a0)   \n"
        KLOAD " s4, 6*" KSZ_REG "(a0)   \n"
        KLOAD " s5, 7*" KSZ_REG "(a0)   \n"
        KLOAD " s6, 8*" KSZ_REG "(a0)   \n"
        KLOAD " s7, 9*" KSZ_REG "(a0)   \n"
        KLOAD " s8, 10*" KSZ_REG "(a0)   \n"
        KLOAD " s9, 11*" KSZ_REG "(a0)   \n"
        KLOAD " s10, 12*" KSZ_REG "(a0)   \n"
        KLOAD " s11, 13*" KSZ_REG "(a0)   \n"
#if (defined(__riscv_float_abi_double))
        "fld   fs0, 14*" KSZ_REG "+0*8(a0) \n"
        "fld   fs1, 14*" KSZ_REG "+1*8(a0) \n"
        "fld   fs2, 14*" KSZ_REG "+2*8(a0) \n"
        "fld   fs3, 14*" KSZ_REG "+3*8(a0) \n"
        "fld   fs4, 14*" KSZ_REG "+4*8(a0) \n"
        "fld   fs5, 14*" KSZ_REG "+5*8(a0) \n"
        "fld   fs6, 14*" KSZ_REG "+6*8(a0) \n"
        "fld   fs7, 14*" KSZ_REG "+7*8(a0) \n"
        "fld   fs8, 14*" KSZ_REG "+8*8(a0) \n"
        "fld   fs9, 14*" KSZ_REG "+9*8(a0) \n"
        "fld   fs10, 14*" KSZ_REG "+10*8(a0) \n"
        "fld   fs11, 14*" KSZ_REG "+11*8(a0) \n"
#endif
        "seqz   a0, a1              \n"
        "add    a0, a0, a1          \n"
        "ret                        \n"
    );
}
#endif
