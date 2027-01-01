/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Goal:    Important macros.
 */

#pragma once

#include <stdint.h>

#include "Registers/RP2350_sio.h"

// Multicore macro
// ---------------

#define KNB_CORES               2U
#define KCORE_0                 0U
#define KCORE_1                 1U

#ifndef GET_RUNNING_CORE
#ifdef SECURE_S
#define GET_RUNNING_CORE        (SIO_S->CPUID & 1U)
#elifdef SECURE_NS
#define GET_RUNNING_CORE        (SIO_NS->CPUID & 1U)
#else
#define GET_RUNNING_CORE        (SIO_S->CPUID & 1U)
#endif
#endif

#ifndef MCSET
#if     (KNB_CORES == 1)
#define MCSET(v)                { (v) }
#elif   (KNB_CORES == 2)
#define MCSET(v)                { (v), (v) }
#else
#error  "*** The number of cores (KNB_CORES) exceed 2"
#endif
#endif

// Baudrate macro
// --------------

#define BAUDRATE(UART, ck, baudrate)                                                                                            \
    do {                                                                                                                        \
        const uint32_t _div = (uint32_t)(((4ULL * (uint32_t)(ck)) + ((uint32_t)(baudrate) / 2U)) / (uint32_t)(baudrate));       \
                                                                                                                                \
        REG(UART)->UARTIBRD = _div >> 6U;                                    /* round(64 ck/16b) = IBRD<<6 | FBRD */             \
        REG(UART)->UARTFBRD = _div & 0x3FU;                                                                                     \
    } while (0)

// Interruption macros
// -------------------

enum : uint8_t {

// Reserved names: all the possible levels
// Priorities used to set the NVIC. levels indicated with _KERNEL_
// are reserved for the uKernel (!!! do not change those values)

        KINT_LEVEL_KERNEL_SWI = 1U,
        KINT_LEVEL_VERY_HS_PERIPHERALS,
        KINT_LEVEL_COMMUNICATIONS,
        KINT_LEVEL_PERIPHERALS,
        KINT_LEVEL_KERNEL_TIMERS,
        KINT_LEVEL_KERNEL_PREEMPTION,
        KINT_LEVEL_ALL,
};

// Reserved names: all the possible masks
// Masks used to filter some priorities
// KINT_IMASK_OFF               Allows only NMI, SWI
// KINT_IMASK_KERNEL_SWI        Allows only NMI, SWI
// KINT_LEVEL_VERY_HS_PERIPHERALS   Allows only NMI, SWI, HS peripherals, communications
// KINT_IMASK_COMMUNICATIONS        Allows only NMI, SWI, HS peripherals, communications
// KINT_IMASK_PERIPHERALS           Allows only NMI, SWI, HS peripherals, communications, peripherals
// KINT_IMASK_KERNEL_TIMERS         Allows only NMI, SWI, HS peripherals, communications, peripherals, kernel timers
// KINT_IMASK_KERNEL_PREEMPTION     Allows only NMI, SWI, HS peripherals, communications, peripherals, kernel timers, kernel preemptions
// KINT_IMASK_ALL               Allows all

#define KINT_IMASK_OFF                  (KINT_LEVEL_KERNEL_SWI + 1U)
#define KINT_IMASK_KERNEL_SWI           (KINT_LEVEL_KERNEL_SWI + 1U)
#define KINT_IMASK_VERY_HS_PERIPHERALS  (KINT_LEVEL_VERY_HS_PERIPHERALS + 1U)
#define KINT_IMASK_COMMUNICATIONS       (KINT_LEVEL_COMMUNICATIONS + 1U)
#define KINT_IMASK_PERIPHERALS          (KINT_LEVEL_PERIPHERALS + 1U)
#define KINT_IMASK_KERNEL_TIMERS        (KINT_LEVEL_KERNEL_TIMERS + 1U)
#define KINT_IMASK_KERNEL_PREEMPTION    (KINT_LEVEL_KERNEL_PREEMPTION + 1U)
#define KINT_IMASK_ALL                  (KINT_LEVEL_ALL + 1U)

// Names for the user applications

#define KHW_PRIORITY_LOW                KINT_LEVEL_KERNEL_PREEMPTION
#define KHW_PRIORITY_MODERATE           KINT_LEVEL_KERNEL_TIMERS
#define KHW_PRIORITY_HIGH               KINT_LEVEL_PERIPHERALS
#define KHW_PRIORITY_VERY_HIGH          KINT_LEVEL_COMMUNICATIONS

// 2^4 priority levels
// Priority shift inside the NVIC->PR (P3 P2 P1 P0 x x x x) !!! Vendor specific

#define KNVIC_PRIORITY_BITS     4U
#define KNVIC_PRIORITY_SHIFT    (8U - KNVIC_PRIORITY_BITS)

// PENDSVSET used for preemption (change the context)

#define BKERN_PREEMPTION        28U

// EXCEPTION_VECTOR and INTERRUPT_VECTOR macros moved to macros_core.h for IWYU compliance
