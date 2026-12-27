/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Goal:    Stack frame management macros.
 *          This file conains the most sensitive macros
 *          for the uKernel management
 */

#pragma once

#include <stdlib.h>      // IWYU pragma: keep (for exit)

#include "Registers/core_debug.h"
#include "crt0.h"        // IWYU pragma: keep (for exit_terminate)
#include "kern/kern.h"
#include "macros.h"
#include "macros_soc.h"
#include "record/record.h"
#include "types.h"       // IWYU pragma: keep (for EXIT_OS_PANIC_STACK_UNDERFLOW)

// For the stack sanity

#ifndef KMAGICSTACK
#define KMAGICSTACK             (((uint32_t)'u'<<24U) | ((uint32_t)'K'<<16U) | ((uint32_t)'O'<<8U) | (uint32_t)'S')
#endif

#ifndef BREAK_IFDEBUGGING
#define BREAK_IFDEBUGGING       if ((CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA) != 0U) {                                        \
                                    __asm volatile ("bkpt       #1");                                                           \
                                }
#endif

#ifndef CHECK_STACK_SANITY
extern              proc_t  *vKern_runProc[KNB_CORES];  // NOLINT(readability-redundant-declaration): also needed where private_processes.h is not included
#define CHECK_STACK_SANITY(core)                                                                                                \
                                if ((vKern_runProc[(core)]->oInternal.oState != 0U) &&                                          \
                                    ((vKern_runProc[(core)]->oInternal.oState & (1U<<BPROC_FIRST)) == 0U)) {                    \
                                    if ((vKern_runProc[(core)]->oSpecification.oStackStart > vKern_stackProc[(core)]) ||        \
                                        (vKern_runProc[(core)]->oSpecification.oStackStart[(core)] != KMAGICSTACK)) {           \
                                        LOG(KFATAL_KERNEL, "kern: stack underflow");                                            \
                                        BREAK_IFDEBUGGING;                                                                      \
                                        exit(EXIT_OS_PANIC_STACK_UNDERFLOW);                                                    \
                                    }                                                                                           \
                                }
#endif

// Stack alignment (see processes.h)

#ifndef KSTACK_ALIGNMENT
#define KSTACK_ALIGNMENT        (8U)
#define KSTACK_ALIGNMENT_MASK   (~(KSTACK_ALIGNMENT - 1U))
#define KSTACK_ALIGNMENT_MEMO   (KMEMO_ALIGN_8)
#endif

// Critical stack size when < (51+10) 32-bit words (stack frame + reserve)

#ifndef KKERN_CRITICAL_SZ_STACK
#define KKERN_CRITICAL_SZ_STACK     (51U + 10U)
#endif

// Stack sizes (in machine words of 32-bit)

#ifndef KKERN_SZ_STACK_SS
#define KKERN_SZ_STACK_SS           200U
#endif
#ifndef KKERN_SZ_STACK_MM
#define KKERN_SZ_STACK_MM           400U
#endif
#ifndef KKERN_SZ_STACK_LL
#define KKERN_SZ_STACK_LL           600U
#endif
#ifndef KKERN_SZ_STACK_XL
#define KKERN_SZ_STACK_XL           1000U
#endif
#ifndef KKERN_SZ_STACK_MIN
#define KKERN_SZ_STACK_MIN          300U
#endif
#ifndef KKERN_SZ_STACK_XLIB
#define KKERN_SZ_STACK_XLIB         (400U + 1000U)
#endif
#ifndef KKERN_SZ_STACK_MPY
#define KKERN_SZ_STACK_MPY          (800U + 2000U)
#endif
#ifndef KKERN_SZ_STACK_EIG
#define KKERN_SZ_STACK_EIG          (400U + 1000U)
#endif

// Stack frame macros
// ------------------

// Prepare the stack frame
//
// The stack has to be aligned on boundary of 8-bytes
// In this case the (68 + 4) mod 8 has to be 0
//
//  +68 xPSR        = 0x01000000
//  +64 pc          = process address
//  +60 lr          = address of the routine exit_terminate()
//  +56 r12         =
//  +52 r3          =
//  +48 r2          =
//  +44 r1          = init registers
//  +40 r0          = process arguments
//  +36 r11         =
//  +32 r10         =
//  +28 r9          =
//  +24 r8          =
//  +20 r7          =
//  +16 r6          =
//  +12 r5          =
//  +8  r4          = init registers
//  +4  basepri     = NVIC priority
//  +0  0xFFFFFFFD  = Initial exception return (Thread mode without FPU, SP = PSP)

#ifndef KERN_PREPARE_FRAME
#define KERN_PREPARE_FRAME(stack, code, core, argument, priority)                                                               \
                                *(--(stack)) = 0x01000000U;                                                                       \
                                *(--(stack)) = (uintptr_t)(code);                                                                   \
                                *(--(stack)) = (uintptr_t)exit_terminate;                                                         \
                                *(--(stack)) = 0x12121212U;                                                                       \
                                *(--(stack)) = 0x03030303U;                                                                       \
                                *(--(stack)) = 0x02020202U;                                                                       \
                                *(--(stack)) = 0x01010101U;                                                                       \
                                *(--(stack)) = (uintptr_t)(argument);                                                               \
                                *(--(stack)) = 0x11111111U;                                                                       \
                                *(--(stack)) = 0x10101010U;                                                                       \
                                *(--(stack)) = 0x09090909U;                                                                       \
                                *(--(stack)) = 0x08080808U;                                                                       \
                                *(--(stack)) = 0x07070707U;                                                                       \
                                *(--(stack)) = 0x06060606U;                                                                       \
                                *(--(stack)) = 0x05050505U;                                                                       \
                                *(--(stack)) = 0x04040404U;                                                                       \
                                *(--(stack)) = ((uintptr_t)(priority)<<(uintptr_t)KNVIC_PRIORITY_SHIFT);                            \
                                *(--(stack)) = 0xFFFFFFFDU;                                                                       \
                                (void)(core)
#endif

// Recover the message & save the frame message
//
// Case without FPU
//
//  +40 (36)    Message                 uKOS-X message
//  +36 (32)    Message                 uKOS-X message
//  +32         (possible aligner)      (implementation dependent)
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0  <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -40         lr  <-- Stacked manually
//
// Case with FPU
//
//  +108 (104)  Message                 uKOS-X message
//  +104 (100)  Message                 uKOS-X message
//  +100        (possible aligner)      (implementation dependent)
//  +96         FPSCR
//  +92         s15..s0
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0  <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -100        s31..s16
//  -104        lr  <-- Stacked manually
//
// Prepare for the model
//
// r0 -> *stack
// r1 -> message

#ifdef NOFPU_S
#ifndef KERN_RECOVER_MESSAGE
#define KERN_RECOVER_MESSAGE    __asm volatile ("                                                                            \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r0,msp                                                                           \n \
                                mrsne       r0,psp                                                                           \n \
                                add         r1,r0,#(32+4)                                                                    \n \
                                ldr         r1,[r1]"                                                                            \
                                )
#endif

#ifndef KERN_SAVE_FRAME_MESSAGE
#define KERN_SAVE_FRAME_MESSAGE __asm volatile ("                                                                            \n \
                                mrs         r2,basepri                                                                       \n \
                                stmdb       r0!,{r2,r4-r11}                                                                  \n \
                                stmdb       r0!,{lr}                                                                         \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0"                                                                             \
                                )
#endif

#else
#ifndef KERN_RECOVER_MESSAGE
#define KERN_RECOVER_MESSAGE    __asm volatile ("                                                                            \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r0,msp                                                                           \n \
                                mrsne       r0,psp                                                                           \n \
                                add         r1,r0,#(32+4)                                                                    \n \
                                tst         lr,#0x10                                                                         \n \
                                it          eq                                                                               \n \
                                addeq       r1,r0,#(32+68+4)                                                                 \n \
                                ldr         r1,[r1]"                                                                            \
                                )
#endif

#ifndef KERN_SAVE_FRAME_MESSAGE
#define KERN_SAVE_FRAME_MESSAGE __asm volatile ("                                                                            \n \
                                mrs         r2,basepri                                                                       \n \
                                stmdb       r0!,{r2,r4-r11}                                                                  \n \
                                tst         lr,#0x10                                                                         \n \
                                it          eq                                                                               \n \
                                vstmdbeq    r0!,{s16-s31}                                                                    \n \
                                stmdb       r0!,{lr}                                                                         \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0"                                                                             \
                                )
#endif
#endif

// Save the frame
//
// Case without FPU
//
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0      <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -40         lr      <-- Stacked manually
//
// Case with FPU
//
//  +96         FPSCR
//  +92         s15..s0
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0      <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -100        s31..s16
//  -104        lr      <-- Stacked manually
//
// Prepare for the model
//
// r0 -> *stack

#ifdef NOFPU_S
#ifndef KERN_SAVE_FRAME_NORMAL
#define KERN_SAVE_FRAME_NORMAL  __asm volatile ("                                                                            \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r0,msp                                                                           \n \
                                mrsne       r0,psp                                                                           \n \
                                mrs         r1,basepri                                                                       \n \
                                stmdb       r0!,{r1,r4-r11}                                                                  \n \
                                stmdb       r0!,{lr}                                                                         \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0"                                                                             \
                                )
#endif

#else
#ifndef KERN_SAVE_FRAME_NORMAL
#define KERN_SAVE_FRAME_NORMAL  __asm volatile ("                                                                            \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r0,msp                                                                           \n \
                                mrsne       r0,psp                                                                           \n \
                                mrs         r1,basepri                                                                       \n \
                                stmdb       r0!,{r1,r4-r11}                                                                  \n \
                                tst         lr,#0x10                                                                         \n \
                                it          eq                                                                               \n \
                                vstmdbeq    r0!,{s16-s31}                                                                    \n \
                                stmdb       r0!,{lr}                                                                         \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0"                                                                             \
                                )
#endif
#endif

// New frame
//
// Case without FPU (from the contaxt stack frame)
//
//  -40         lr
//  -36         basepri
//  -32         r4..r11 <-- De-stacked manually
//  +0          r0
//  +4          r1
//  +8          r2
//  +12         r3
//  +16         r12
//  +20         lr
//  +24         pc
//  +28         xPSR    <-- De-stacked automatically
//
// Case with FPU (from the contaxt stack frame)
//
//  -104        lr
//  -100        s31..s16
//  -36         basepri
//  -32         r4..r11 <-- De-stacked manually
//  +0          r0
//  +4          r1
//  +8          r2
//  +12         r3
//  +16         r12
//  +20         lr
//  +24         pc
//  +28         xPSR
//  +92         s15..s0
//  +96         FPSCR   <-- De-stacked automatically
//
// Prepare for the model
//
// r0 -> *stack of the new process

#ifdef NOFPU_S
#ifndef KERN_NEW_FRAME
#define KERN_NEW_FRAME          __asm volatile ("                                                                            \n \
                                ldmia       r0!,{lr}                                                                         \n \
                                ldmia       r0!,{r1,r4-r11}                                                                  \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0                                                                           \n \
                                msr         basepri,r1"                                                                         \
                                )
#endif

#else
#ifndef KERN_NEW_FRAME
#define KERN_NEW_FRAME          __asm volatile ("                                                                            \n \
                                ldmia       r0!,{lr}                                                                         \n \
                                tst         lr,#0x10                                                                         \n \
                                it          eq                                                                               \n \
                                vldmiaeq    r0!,{s16-s31}                                                                    \n \
                                ldmia       r0!,{r1,r4-r11}                                                                  \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                msreq       msp,r0                                                                           \n \
                                msrne       psp,r0                                                                           \n \
                                msr         basepri,r1"                                                                         \
                                )
#endif
#endif

// Return to a new context

#ifndef KERN_RETURN
#define KERN_RETURN             __asm volatile ("                                                                            \n \
                                dmb                                                                                          \n \
                                dsb                                                                                          \n \
                                isb                                                                                          \n \
                                bx          lr"                                                                                 \
                                )
#endif

// Messages: _I (immediate) _M (memory)

extern void stub_kern_gotoKernel(uint32_t message);

#ifndef GOTO_KERN_I
#define GOTO_KERN_I(msg)                                                                                                        \
                                do {                                                                                            \
                                    stub_kern_stopProcessTimeout();                                                             \
                                    stub_kern_gotoKernel((uint32_t)(msg));                                                      \
                                } while (0)
#endif

#ifndef GOTO_KERN_M
#define GOTO_KERN_M(msg)                                                                                                        \
                                do {                                                                                            \
                                    stub_kern_stopProcessTimeout();                                                             \
                                    stub_kern_gotoKernel((uint32_t)(msg));                                                      \
                                } while (0)
#endif

#ifndef GOTO_KERN
#define GOTO_KERN               __asm volatile ("                                                                            \n \
                                push        {r0}                                                                             \n \
                                push        {r0}                                                                             \n \
                                svc         " STRG(KKERN_MESSAGE) "                                                          \n \
                                dmb                                                                                          \n \
                                dsb                                                                                          \n \
                                isb                                                                                          \n \
                                add         sp,sp,#8                                                                         \n \
                                bx          lr"                                                                                 \
                                );
#endif

// Core dump register collection
//
// Case without FPU
//
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0      <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -40         lr
//  -44         psp
//  -48         msp     <-- Stacked manually
//  -52         spp
//
// Case with FPU
//
//  +96         FPSCR
//  +92         s15..s0
//  +28         xPSR
//  +24         pc
//  +20         lr
//  +16         r12
//  +12         r3
//  +8          r2
//  +4          r1
//  +0          r0      <-- Stacked automatically
//  -32         r11..r4
//  -36         basepri
//  -100        s31..s16
//  -104        lr
//  -108        psp
//  -112        msp     <-- Stacked manually
//  -116        spp
//
// Prepare for the model
//
// r0 -> *stackBefore saving the frame
// r1 -> *stackAfter having saved the frame

#ifdef NOFPU_S

// Stack frame without FPU

enum : uint8_t {
        KFRM_SPP = 0U,                                                      // spp + 0
        KFRM_PSP, KFRM_MSP,                                                 // spp + 1..2
        KFRM_LR,                                                            // spp + 3
        KFRM_BASEPRI,                                                       // spp + 4
        KFRM_R04, KFRM_R05, KFRM_R06, KFRM_R07, KFRM_R08, KFRM_R09,         // spp + 5..10
        KFRM_R10, KFRM_R11, KFRM_R00, KFRM_R01, KFRM_R02, KFRM_R03,         // spp + 11..16
        KFRM_R12, KFRM_R14,                                                 // spp + 17..18
        KFRM_PC, KFRM_XPSR,                                                 // spp + 19..20
        KFRM_ENDREG,                                                        // spp + 21
};

#else

// Stack frame with FPU

enum : uint8_t {
        KFRM_SPP = 0U,                                                      // spp + 0
        KFRM_PSP, KFRM_MSP,                                                 // spp + 1..2
        KFRM_LR,                                                            // spp + 3
        KFRM_S16, KFRM_S17, KFRM_S18, KFRM_S19, KFRM_S20, KFRM_S21,         // spp + 4..9
        KFRM_S22, KFRM_S23, KFRM_S24, KFRM_S25, KFRM_S26, KFRM_S27,         // spp + 10..15
        KFRM_S28, KFRM_S29, KFRM_S30, KFRM_S31,                             // spp + 16..19
        KFRM_BASEPRI,                                                       // spp + 20
        KFRM_R04, KFRM_R05, KFRM_R06, KFRM_R07, KFRM_R08, KFRM_R09,         // spp + 21..26
        KFRM_R10, KFRM_R11, KFRM_R00, KFRM_R01, KFRM_R02, KFRM_R03,         // spp + 27..32
        KFRM_R12, KFRM_R14,                                                 // spp + 33..34
        KFRM_PC, KFRM_XPSR,                                                 // spp + 35..36
        KFRM_S00, KFRM_S01, KFRM_S02, KFRM_S03, KFRM_S04, KFRM_S05,         // spp + 37..42
        KFRM_S06, KFRM_S07, KFRM_S08, KFRM_S09, KFRM_S10, KFRM_S11,         // spp + 43..48
        KFRM_S12, KFRM_S13, KFRM_S14, KFRM_S15,                             // spp + 49..52
        KFRM_FPSCR,                                                         // spp + 53
        KFRM_ENDREG,                                                        // spp + 54
};
#endif

// IMPORTANT!
// On exception entry, Cortex-M automatically stacks the basic CPU context.
// model_coreDump_displayExceptions(lr, msp) receives:
//   - r0 = lr  : EXC_RETURN value
//   - r1 = msp : Main Stack Pointer value at handler entry
//
// This macro reconstructs the interrupted stack context, detects whether
// MSP or PSP was active before the exception, then saves the additional
// registers required for core dump analysis.
//
// Output:
//   - r0 = pointer to the original stacked context (stackBefore)
//   - r1 = pointer to the extended saved context (stackAfter)
//
// These outputs match the ABI expected by:
//   local_processException(uintptr_t *stackBefore, uintptr_t *stackAfter)

#ifdef NOFPU_S
#ifndef CORE_DUMP_SAVE_STACK_FRAME
#define CORE_DUMP_SAVE_STACK_FRAME                                                                                              \
                                __asm volatile ("                                                                            \n \
                                cpsid       i                                                                                \n \
                                mov         lr,r0                                                                            \n \
                                msr         msp,r1                                                                           \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r1,msp                                                                           \n \
                                mrsne       r1,psp                                                                           \n \
                                push        {r1}                                                                             \n \
                                mrs         r2,basepri                                                                       \n \
                                stmdb       r1!,{r2,r4-r11}                                                                  \n \
                                stmdb       r1!,{lr}                                                                         \n \
                                mrs         r2,msp                                                                           \n \
                                stmdb       r1!,{r2}                                                                         \n \
                                mrs         r2,psp                                                                           \n \
                                stmdb       r1!,{r2}                                                                         \n \
                                pop         {r0}"                                                                               \
                                )
#endif

#else
#ifndef CORE_DUMP_SAVE_STACK_FRAME
#define CORE_DUMP_SAVE_STACK_FRAME                                                                                              \
                                __asm volatile ("                                                                            \n \
                                cpsid       i                                                                                \n \
                                mov         lr,r0                                                                            \n \
                                msr         msp,r1                                                                           \n \
                                tst         lr,#0x4                                                                          \n \
                                ite         eq                                                                               \n \
                                mrseq       r1,msp                                                                           \n \
                                mrsne       r1,psp                                                                           \n \
                                push        {r1}                                                                             \n \
                                mrs         r2,basepri                                                                       \n \
                                stmdb       r1!,{r2,r4-r11}                                                                  \n \
                                vstmdb      r1!,{s16-s31}                                                                    \n \
                                stmdb       r1!,{lr}                                                                         \n \
                                mrs         r2,msp                                                                           \n \
                                stmdb       r1!,{r2}                                                                         \n \
                                mrs         r2,psp                                                                           \n \
                                stmdb       r1!,{r2}                                                                         \n \
                                pop         {r0}"                                                                               \
                                )
#endif
#endif
