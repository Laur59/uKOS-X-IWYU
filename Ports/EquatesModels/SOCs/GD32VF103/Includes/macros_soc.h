/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Goal:    Important macros.
 */

#pragma once

#include <stdint.h>

#include "Registers/GD32VF103_exti.h"    // IWYU pragma: export (for EXTI)
#include "Registers/soc_addendum.h"      // IWYU pragma: export (for ECLIC)

// Multicore macro
// ---------------

#define KNB_CORES               1U
#define KCORE_0                 0U

#ifndef GET_RUNNING_CORE
#define GET_RUNNING_CORE        0U
#endif

#ifndef MCSET
#if     (KNB_CORES == 1)
#define MCSET(v)                { (v) }
#else
#error  "*** The number of cores (KNB_CORES) exceed 1"
#endif
#endif

// Baudrate macro
// --------------

[[maybe_unused]] static inline uint32_t BAUDRATE(uint32_t ck, uint32_t baudrate) {
    return (ck + (baudrate / 2U)) / baudrate;                  // round(ck/b) = mantissa<<4 | fraction
}

// Interruption macros
// -------------------

// nlbit = 3 (LEVEL3) -> LLL1 1111 (set by default at the start-up)
//
// LLLH HHHH means that the possible interruption level should be:
//
// 000H HHHH    31
// 001H HHHH    63
// 010H HHHH    95
// 011H HHHH    127
// 100H HHHH    159
// 101H HHHH    191
// 110H HHHH    223
// 111H HHHH    255
//
// ctl = 7 -> LLL = 011, level = 127
// MTH = 31

enum : uint8_t {

// Reserved names: all the possible levels
// Priorities used to set the ECLIC. levels indicated with _KERNEL_
// are reserved for the uKernel (!!! do not change those values)

        KINT_LEVEL_ALL                 = 32U,
        KINT_LEVEL_KERNEL_PREEMPTION   = 64U,
        KINT_LEVEL_KERNEL_TIMERS       = 96U,
        KINT_LEVEL_PERIPHERALS         = 128U,
        KINT_LEVEL_COMMUNICATIONS      = 160U,
        KINT_LEVEL_VERY_HS_PERIPHERALS = 192U,
        KINT_LEVEL_KERNEL_SWI          = 224U,
};

// Reserved names: all the possible masks
// Masks used to filter some priorities
// KINT_IMASK_OFF                   Allows only NMI, SWI
// KINT_IMASK_KERNEL_SWI            Allows only NMI, SWI
// KINT_LEVEL_VERY_HS_PERIPHERALS   Allows only NMI, SWI, HS peripherals, communications
// KINT_IMASK_COMMUNICATIONS        Allows only NMI, SWI, HS peripherals, communications
// KINT_IMASK_PERIPHERALS           Allows only NMI, SWI, HS peripherals, communications, peripherals
// KINT_IMASK_KERNEL_TIMERS         Allows only NMI, SWI, HS peripherals, communications, peripherals, kernel timers
// KINT_IMASK_KERNEL_PREEMPTION     Allows only NMI, SWI, HS peripherals, communications, peripherals, kernel timers, kernel preemptions
// KINT_IMASK_ALL               Allows all

#define KINT_IMASK_ALL                  (KINT_LEVEL_ALL - 1U)
#define KINT_IMASK_KERNEL_PREEMPTION    (KINT_LEVEL_KERNEL_PREEMPTION - 1U)
#define KINT_IMASK_KERNEL_TIMERS        (KINT_LEVEL_KERNEL_TIMERS - 1U)
#define KINT_IMASK_PERIPHERALS          (KINT_LEVEL_PERIPHERALS - 1U)
#define KINT_IMASK_COMMUNICATIONS       (KINT_LEVEL_COMMUNICATIONS - 1U)
#define KINT_IMASK_VERY_HS_PERIPHERALS  (KINT_LEVEL_VERY_HS_PERIPHERALS - 1U)
#define KINT_IMASK_KERNEL_SWI           (KINT_LEVEL_KERNEL_SWI - 1U)
#define KINT_IMASK_OFF                  (KINT_LEVEL_KERNEL_SWI - 1U)

// Names for the user applications

#define KHW_PRIORITY_LOW                KINT_LEVEL_KERNEL_PREEMPTION
#define KHW_PRIORITY_MODERATE           KINT_LEVEL_KERNEL_TIMERS
#define KHW_PRIORITY_HIGH               KINT_LEVEL_PERIPHERALS
#define KHW_PRIORITY_VERY_HIGH          KINT_LEVEL_COMMUNICATIONS

// EXTI0 Used for passing messages (change the context)
// EXTI1 Used for preemption (change the context)

#define BKERN_MESSAGES          0U
#define BKERN_PREEMPTION        1U

// Messages: _I (immediate) _M (memory)

extern  void    stub_kern_gotoKernel(uint32_t message, uintptr_t address);

#ifndef GOTO_KERN_I
#define GOTO_KERN_I(msg)                                                                                                        \
                                do {                                                                                            \
                                    stub_kern_gotoKernel((uint32_t)(msg), (uintptr_t)&EXTI->SWIEV);                             \
                                } while (0)
#endif

#ifndef GOTO_KERN_M
#define GOTO_KERN_M(msg)                                                                                                        \
                                do {                                                                                            \
                                    stub_kern_gotoKernel((uint32_t)(msg), (uintptr_t)&EXTI->SWIEV);                             \
                                } while (0)
#endif

// GOTO_KERN parks the message at 0(sp), where KERN_RECOVER_MESSAGE finds it at 40*4(sp) once the
// software interrupt has saved the task frame, and lowers sp by 16 so the kernel C code called
// below that frame keeps the 16-byte alignment of the RISC-V ABI.

#ifndef GOTO_KERN
#define GOTO_KERN               __asm volatile ("                                                                            \n \
                                addi        sp,sp,-16                                                                        \n \
                                sw          a0,0(sp)                                                                         \n \
                                sw          a0,4(sp)                                                                         \n \
                                fence       rw,io                                                                            \n \
                                lw          t0,0(a1)                                                                         \n \
                                ori         t0,t0,1                                                                          \n \
                                sw          t0,0(a1)                                                                         \n \
                            1:  lw          t0,0(a1)                                                                         \n \
                                andi        t0,t0,1                                                                          \n \
                                bnez        t0,1b                                                                            \n \
                                addi        sp,sp,16                                                                         \n \
                                ret"                                                                                            \
                                )
#endif

#ifndef SET_MESSAGE
#define SET_MESSAGE             EXTI->SWIEV |= (1U<<BKERN_MESSAGES);                                                            \
                                while ((EXTI->SWIEV & (1U<<BKERN_MESSAGES)) != 0U) { ; }
#endif

#ifndef PREEMPTION
#define PREEMPTION              EXTI->SWIEV |= (1U<<BKERN_PREEMPTION)
#endif

#ifndef INTERRUPTION_SET
#define INTERRUPTION_SET        ECLIC->MTH = KINT_IMASK_ALL
#endif

#ifndef INTERRUPTION_SET_PERIPH
#define INTERRUPTION_SET_PERIPH ECLIC->MTH = KINT_IMASK_PERIPHERALS
#endif

#ifndef INTERRUPTION_OFF
#define INTERRUPTION_OFF        volatile    uint32_t    __saveECLIC_msk [[maybe_unused]];                                       \
                                __saveECLIC_msk = (uint32_t)ECLIC->MTH;                                                         \
                                (void)__saveECLIC_msk;                                                                          \
                                ECLIC->MTH = KINT_IMASK_OFF
#endif

#ifndef INTERRUPTION_RESTORE
#define INTERRUPTION_RESTORE    ECLIC->MTH = (uint8_t)__saveECLIC_msk
#endif

#ifndef INTERRUPTION_OFF_CRITICAL
#define INTERRUPTION_OFF_CRITICAL(savemMask)                                                                                    \
                                savemMask = (volatile uint32_t)ECLIC->MTH;                                                      \
                                ECLIC->MTH = KINT_IMASK_OFF
#endif

#ifndef INTERRUPTION_RESTORE_CRITICAL
#define INTERRUPTION_RESTORE_CRITICAL(savemMask)                                                                                \
                                ECLIC->MTH = (uint8_t)(savemMask)
#endif

#ifndef IS_EXCEPTION
#define IS_EXCEPTION            (vExce_isException[0])
#endif

// EXCEPTION_VECTOR and INTERRUPT_VECTOR macros moved to macros_core.h for IWYU compliance
// This resolves the circular dependency issue noted in the original comment
