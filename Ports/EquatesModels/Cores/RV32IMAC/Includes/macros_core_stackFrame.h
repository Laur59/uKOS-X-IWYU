/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Goal:    Stack frame management macros.
 *          This file conains the most sensitive macros
 *          for the uKernel management
 */

#pragma once

#include <stdlib.h>      // IWYU pragma: keep (for exit)

#include "crt0.h"        // IWYU pragma: keep (for exit_terminate)
#include "kern/kern.h"
#include "macros_soc.h"
#include "record/record.h"
#include "types.h"       // IWYU pragma: keep (for EXIT_OS_PANIC_STACK_UNDERFLOW)

// For the stack sanity

#ifndef KMAGICSTACK
#define KMAGICSTACK             (((uint32_t)'u'<<24U) | ((uint32_t)'K'<<16U) | ((uint32_t)'O'<<8U) | (uint32_t)'S')
#endif

#ifndef BREAK_IFDEBUGGING
#define BREAK_IFDEBUGGING
#endif

#ifndef CHECK_STACK_SANITY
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
#define KSTACK_ALIGNMENT        (16U)
#define KSTACK_ALIGNMENT_MASK   (~(KSTACK_ALIGNMENT - 1U))
#define KSTACK_ALIGNMENT_MEMO   (KMEMO_ALIGN_16)
#endif

// Critical stack size when < (40+10) 32-bit words (stack frame + reserve)

#ifndef KKERN_CRITICAL_SZ_STACK
#define KKERN_CRITICAL_SZ_STACK     (40U + 10U)
#endif

// Stack sizes (in machine words of 32-bit)

#ifndef KKERN_SZ_STACK_SS
#define KKERN_SZ_STACK_SS           400U
#endif
#ifndef KKERN_SZ_STACK_MM
#define KKERN_SZ_STACK_MM           600U
#endif
#ifndef KKERN_SZ_STACK_LL
#define KKERN_SZ_STACK_LL           900U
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
// The frame is 40 words (160 bytes), two halves of 20 words (80 bytes) each: the
// upper half is what INTERRUPTION_IN saves, the lower half what KERN_SAVE_FRAME_NO_VECT
// adds, so each half keeps sp 16-byte aligned on its own. oStack (P0) is 16-byte
// aligned and KERN_NEW_FRAME pops the whole frame, so the running sp is P0 itself,
// 16-byte aligned per the RISC-V ABI (otherwise variadic doubles, e.g.
// dprintf("%f", ...), are mis-fetched). The padding words are not KMAGICSTACK: the
// stack daemon scans from the bottom of the stack, so they do not matter to it.
//
//  +160    sp              = sp before the frame / after its restoration
//  +156    "uKOS"          = KMAGICSTACK (initial frame only)
//  +152    Padding         =
//  +148    Padding         =
//  +144    x1 ra           = address of the routine exit_terminate()
//  +140    x5 t0           =
//  +136    x6 t1           =
//  +132    x7 t2           =
//  +128    x8 s0 fp        =
//  +124    x10 a0          = process arguments
//  +120    x11 a1          =
//  +116    x12 a2          =
//  +112    x13 a3          =
//  +108    x14 a4          =
//  +104    x15 a5          =
//  +100    x16 a6          =
//  +96     x17 a7          =
//  +92     x28 t3          =
//  +88     x29 t4          =
//  +84     x30 t5          =
//  +80     x31 t6          =
//  +76     Padding         =
//  +72     Padding         =
//  +68     void (skip x0)  =
//  +64     x3 gp           =
//  +60     x4 tp           =
//  +56     x9 s1           =
//  +52     x18 s2          =
//  +48     x19 s3          =
//  +44     x20 s4          =
//  +40     x21 s5          =
//  +36     x22 s6          =
//  +32     x23 s7          =
//  +28     x24 s8          =
//  +24     x25 s9          =
//  +20     x26 s10         =
//  +16     x27 s11         =
//  +12     ECLIC-mth       = ECLIC-mth priority (if available)
//  +8      mstatus         =
//  +4      mcause          =
//  +0      mepc            = process address

#ifndef KERN_PREPARE_FRAME
#define KERN_PREPARE_FRAME(stack, code, core, argument, priority)                                                               \
                                *(--(stack)) = KMAGICSTACK;                           /* "uKOS"           */                      \
                                *(--(stack)) = 0U;                                    /* Padding          */                      \
                                *(--(stack)) = 0U;                                    /* Padding          */                      \
                                *(--(stack)) = (uintptr_t)exit_terminate;             /* x1 ra            */                      \
                                *(--(stack)) = 0x05050505U;                           /* x5 t0            */                      \
                                *(--(stack)) = 0x06060606U;                           /* x6 t1            */                      \
                                *(--(stack)) = 0x07070707U;                           /* x7 t2            */                      \
                                *(--(stack)) = 0x08080808U;                           /* x8 s0 fp         */                      \
                                *(--(stack)) = (uintptr_t)(argument);                   /* x10 a0           */                      \
                                *(--(stack)) = 0x11111111U;                           /* x11 a1           */                      \
                                *(--(stack)) = 0x12121212U;                           /* x12 a2           */                      \
                                *(--(stack)) = 0x13131313U;                           /* x13 a3           */                      \
                                *(--(stack)) = 0x14141414U;                           /* x14 a4           */                      \
                                *(--(stack)) = 0x15151515U;                           /* x15 a5           */                      \
                                *(--(stack)) = 0x16161616U;                           /* x16 a6           */                      \
                                *(--(stack)) = 0x17171717U;                           /* x17 a7           */                      \
                                *(--(stack)) = 0x28282828U;                           /* x28 t3           */                      \
                                *(--(stack)) = 0x29292929U;                           /* x29 t4           */                      \
                                *(--(stack)) = 0x30303030U;                           /* x30 t5           */                      \
                                *(--(stack)) = 0x31313131U;                           /* x31 t6           */                      \
                                *(--(stack)) = 0U;                                    /* Padding          */                      \
                                *(--(stack)) = 0U;                                    /* Padding          */                      \
                                --(stack);                                            /* void (skip x0)   */                      \
                                *(--(stack)) = 0x03030303U;                           /* x3 gp            */                      \
                                *(--(stack)) = 0x04040404U;                           /* x4 tp            */                      \
                                *(--(stack)) = 0x09090909U;                           /* x9 s1            */                      \
                                *(--(stack)) = 0x18181818U;                           /* x18 s2           */                      \
                                *(--(stack)) = 0x19191919U;                           /* x19 s3           */                      \
                                *(--(stack)) = 0x20202020U;                           /* x20 s4           */                      \
                                *(--(stack)) = 0x21212121U;                           /* x21 s5           */                      \
                                *(--(stack)) = 0x22222222U;                           /* x22 s6           */                      \
                                *(--(stack)) = 0x23232323U;                           /* x23 s7           */                      \
                                *(--(stack)) = 0x24242424U;                           /* x24 s8           */                      \
                                *(--(stack)) = 0x25252525U;                           /* x25 s9           */                      \
                                *(--(stack)) = 0x26262626U;                           /* x26 s10          */                      \
                                *(--(stack)) = 0x27272727U;                           /* x27 s11          */                      \
                                *(--(stack)) = (priority);                            /* Priority         */                      \
                                *(--(stack)) = MSTATUS_MPP | MSTATUS_MPIE;            /* mstatus          */                      \
                                *(--(stack)) = KPROCESS_INIT_MCAUSE;                  /* mcause           */                      \
                                *(--(stack)) = (uintptr_t)(code);                     /* mepc             */                      \
                                (void)(core)
#endif

// Recover the message
//
//  +160    Message         = uKOS-X message
//  +156    Padding         =
//  +152    Padding         =
//  +148    Padding         =
//  +144    x1 ra           =
//  +140    x5 t0           =
//  +136    x6 t1           =
//  +132    x7 t2           =
//  +128    x8 s0 fp        =
//  +124    x10 a0          = process arguments
//  +120    x11 a1          =
//  +116    x12 a2          =
//  +112    x13 a3          =
//  +108    x14 a4          =
//  +104    x15 a5          =
//  +100    x16 a6          =
//  +96     x17 a7          =
//  +92     x28 t3          =
//  +88     x29 t4          =
//  +84     x30 t5          =
//  +80     x31 t6          =
//  +76     Padding         =
//  +72     Padding         =
//  +68     void (skip x0)  =
//  +64     x3 gp           =
//  +60     x4 tp           =
//  +56     x9 s1           =
//  +52     x18 s2          =
//  +48     x19 s3          =
//  +44     x20 s4          =
//  +40     x21 s5          =
//  +36     x22 s6          =
//  +32     x23 s7          =
//  +28     x24 s8          =
//  +24     x25 s9          =
//  +20     x26 s10         =
//  +16     x27 s11         =
//  +12     ECLIC-mth       = (reserve the place; it is filled in the model_kernel)
//  +8      mstatus         =
//  +4      mcause          =
//  +0      mepc            = process address
//
// Prepare for the model
//
// a0 -> *stack
// a1 -> message

#ifndef KERN_RECOVER_MESSAGE
#define KERN_RECOVER_MESSAGE    __asm volatile ("                                                                            \n \
                                lw          t0,40*4(sp)                                                                      \n \
                                add         a1,x0,t0"                                                                           \
                                )
#endif

// Save the frame
//
//  +160    sp              = sp before the frame allocation / after the restoration
//  +156    Padding         =
//  +152    Padding         =
//  +148    Padding         =
//  +144    x1 ra           =
//  +140    x5 t0           =
//  +136    x6 t1           =
//  +132    x7 t2           =
//  +128    x8 s0 fp        =
//  +124    x10 a0          = process arguments
//  +120    x11 a1          =
//  +116    x12 a2          =
//  +112    x13 a3          =
//  +108    x14 a4          =
//  +104    x15 a5          =
//  +100    x16 a6          =
//  +96     x17 a7          =
//  +92     x28 t3          =
//  +88     x29 t4          =
//  +84     x30 t5          =
//  +80     x31 t6          =
//  +76     Padding         =
//  +72     Padding         =
//  +68     void (skip x0)  =
//  +64     x3 gp           =
//  +60     x4 tp           =
//  +56     x9 s1           =
//  +52     x18 s2          =
//  +48     x19 s3          =
//  +44     x20 s4          =
//  +40     x21 s5          =
//  +36     x22 s6          =
//  +32     x23 s7          =
//  +28     x24 s8          =
//  +24     x25 s9          =
//  +20     x26 s10         =
//  +16     x27 s11         =
//  +12     ECLIC-mth       = (reserve the place; it is filled in the model_kernel)
//  +8      mstatus         =
//  +4      mcause          =
//  +0      mepc            = process address
//
// Prepare for the model
//
// a0 -> *stack

#ifndef KERN_SAVE_FRAME
#define KERN_SAVE_FRAME         __asm volatile ("           \n \
                                addi        sp,sp,-(40*4)   \n \
                                sw          ra,36*4(sp)     \n \
                                sw          t0,35*4(sp)     \n \
                                sw          t1,34*4(sp)     \n \
                                sw          t2,33*4(sp)     \n \
                                sw          s0,32*4(sp)     \n \
                                sw          a0,31*4(sp)     \n \
                                sw          a1,30*4(sp)     \n \
                                sw          a2,29*4(sp)     \n \
                                sw          a3,28*4(sp)     \n \
                                sw          a4,27*4(sp)     \n \
                                sw          a5,26*4(sp)     \n \
                                sw          a6,25*4(sp)     \n \
                                sw          a7,24*4(sp)     \n \
                                sw          t3,23*4(sp)     \n \
                                sw          t4,22*4(sp)     \n \
                                sw          t5,21*4(sp)     \n \
                                sw          t6,20*4(sp)     \n \
                                sw          gp,16*4(sp)     \n \
                                sw          tp,15*4(sp)     \n \
                                sw          s1,14*4(sp)     \n \
                                sw          s2,13*4(sp)     \n \
                                sw          s3,12*4(sp)     \n \
                                sw          s4,11*4(sp)     \n \
                                sw          s5,10*4(sp)     \n \
                                sw          s6,9*4(sp)      \n \
                                sw          s7,8*4(sp)      \n \
                                sw          s8,7*4(sp)      \n \
                                sw          s9,6*4(sp)      \n \
                                sw          s10,5*4(sp)     \n \
                                sw          s11,4*4(sp)     \n \
                                csrr        t0,mstatus      \n \
                                sw          t0,2*4(sp)      \n \
                                csrr        t0,mcause       \n \
                                sw          t0,1*4(sp)      \n \
                                csrr        t0,mepc         \n \
                                sw          t0,0*4(sp)      \n \
                                add         a0,x0,sp"          \
                                )
#endif

// Only for non vectorised interruption cores
//
// Caller registers already saved on stack with INTERRUPTION_IN macro (stack already increased by 80, 64 remaining):
// Save the frame
//
//  +160    sp              = sp before the frame allocation / after the restoration
//  +156    Padding         =
//  +152    Padding         =
//  +148    Padding         =
//  +144    x1 ra           =
//  +140    x5 t0           =
//  +136    x6 t1           =
//  +132    x7 t2           =
//  +128    x8 s0 fp        =
//  +124    x10 a0          = process arguments
//  +120    x11 a1          =
//  +116    x12 a2          =
//  +112    x13 a3          =
//  +108    x14 a4          =
//  +104    x15 a5          =
//  +100    x16 a6          =
//  +96     x17 a7          =
//  +92     x28 t3          =
//  +88     x29 t4          =
//  +84     x30 t5          =
//  +80     x31 t6          =
//  +76     Padding         =
//  +72     Padding         =
//
//  +68     void (skip x0)  =
//  +64     x3 gp           =
//  +60     x4 tp           =
//  +56     x9 s1           =
//  +52     x18 s2          =
//  +48     x19 s3          =
//  +44     x20 s4          =
//  +40     x21 s5          =
//  +36     x22 s6          =
//  +32     x23 s7          =
//  +28     x24 s8          =
//  +24     x25 s9          =
//  +20     x26 s10         =
//  +16     x27 s11         =
//  +12     ECLIC-mth       = (reserve the place; it is filled in the model_kernel)
//  +8      mstatus         =
//  +4      mcause          =
//  +0      mepc            = process address
//
// Prepare for the model
//
// a0 -> *stack

#ifndef KERN_SAVE_FRAME_NO_VECT
#define KERN_SAVE_FRAME_NO_VECT __asm volatile ("                                \n \
                                addi        sp,sp,-(20*4)                        \n \
                                sw          gp,16*4(sp)                          \n \
                                sw          tp,15*4(sp)                          \n \
                                sw          s1,14*4(sp)                          \n \
                                sw          s2,13*4(sp)                          \n \
                                sw          s3,12*4(sp)                          \n \
                                sw          s4,11*4(sp)                          \n \
                                sw          s5,10*4(sp)                          \n \
                                sw          s6,9*4(sp)                           \n \
                                sw          s7,8*4(sp)                           \n \
                                sw          s8,7*4(sp)                           \n \
                                sw          s9,6*4(sp)                           \n \
                                sw          s10,5*4(sp)                          \n \
                                sw          s11,4*4(sp)                          \n \
                                csrr        t0,mstatus                           \n \
                                sw          t0,2*4(sp)                           \n \
                                csrr        t0,mcause                            \n \
                                sw          t0,1*4(sp)                           \n \
                                csrr        t0,mepc                              \n \
                                sw          t0,0*4(sp)                           \n \
                                add         a0,x0,sp"                               \
                                );
#endif

// New frame
//
//  +160    sp              = sp before the frame allocation / after the restoration
//  +156    Padding         =
//  +152    Padding         =
//  +148    Padding         =
//  +144    x1 ra           =
//  +140    x5 t0           =
//  +136    x6 t1           =
//  +132    x7 t2           =
//  +128    x8 s0 fp        =
//  +124    x10 a0          = process arguments
//  +120    x11 a1          =
//  +116    x12 a2          =
//  +112    x13 a3          =
//  +108    x14 a4          =
//  +104    x15 a5          =
//  +100    x16 a6          =
//  +96     x17 a7          =
//  +92     x28 t3          =
//  +88     x29 t4          =
//  +84     x30 t5          =
//  +80     x31 t6          =
//  +76     Padding         =
//  +72     Padding         =
//  +68     void (skip x0)  =
//  +64     x3 gp           =
//  +60     x4 tp           =
//  +56     x9 s1           =
//  +52     x18 s2          =
//  +48     x19 s3          =
//  +44     x20 s4          =
//  +40     x21 s5          =
//  +36     x22 s6          =
//  +32     x23 s7          =
//  +28     x24 s8          =
//  +24     x25 s9          =
//  +20     x26 s10         =
//  +16     x27 s11         =
//  +12     ECLIC-mth       = (reserve the place; it is filled in the model_kernel)
//  +8      mstatus         =
//  +4      mcause          =
//  +0      mepc            = process address
//
// Prepare for the model
//
// a0 -> *stack

#ifndef KERN_NEW_FRAME
#define KERN_NEW_FRAME   __asm volatile ("           \n \
                         add         sp,x0,a0        \n \
                         lw          t0,0*4(sp)      \n \
                         csrw        mepc,t0         \n \
                         lw          t0,1*4(sp)      \n \
                         csrw        mcause,t0       \n \
                         lw          t0,2*4(sp)      \n \
                         csrw        mstatus,t0      \n \
                         lw          s11,4*4(sp)     \n \
                         lw          s10,5*4(sp)     \n \
                         lw          s9,6*4(sp)      \n \
                         lw          s8,7*4(sp)      \n \
                         lw          s7,8*4(sp)      \n \
                         lw          s6,9*4(sp)      \n \
                         lw          s5,10*4(sp)     \n \
                         lw          s4,11*4(sp)     \n \
                         lw          s3,12*4(sp)     \n \
                         lw          s2,13*4(sp)     \n \
                         lw          s1,14*4(sp)     \n \
                         lw          tp,15*4(sp)     \n \
                         lw          gp,16*4(sp)     \n \
                         lw          t6,20*4(sp)     \n \
                         lw          t5,21*4(sp)     \n \
                         lw          t4,22*4(sp)     \n \
                         lw          t3,23*4(sp)     \n \
                         lw          a7,24*4(sp)     \n \
                         lw          a6,25*4(sp)     \n \
                         lw          a5,26*4(sp)     \n \
                         lw          a4,27*4(sp)     \n \
                         lw          a3,28*4(sp)     \n \
                         lw          a2,29*4(sp)     \n \
                         lw          a1,30*4(sp)     \n \
                         lw          a0,31*4(sp)     \n \
                         lw          s0,32*4(sp)     \n \
                         lw          t2,33*4(sp)     \n \
                         lw          t1,34*4(sp)     \n \
                         lw          t0,35*4(sp)     \n \
                         lw          ra,36*4(sp)     \n \
                         addi        sp,sp,(40*4)"      \
                         )
#endif

// Return to a new context

#ifndef KERN_RETURN
#define KERN_RETURN             __asm volatile ("                                                                            \n \
                                mret"                                                                                           \
                                )
#endif

// Messages: GOTO_KERN, GOTO_KERN_I and GOTO_KERN_M depend on the SoC (see macros_soc.h)

// Interruption macros (IN / OUT)
// 20 words (80 bytes), the upper half of the full frame: t6 at 0*4 up to ra at 16*4,
// 17*4..19*4 padding (the +148..+156 words of the full frame).
//
//  +80     sp              = sp before the allocation / after the restoration
//  +76     Padding         =
//  +72     Padding         =
//  +68     Padding         =
//  +64     x1 ra           =
//  +60     x5 t0           =
//  +56     x6 t1           =
//  +52     x7 t2           =
//  +48     x8 s0 fp        =
//  +44     x10 a0          =
//  +40     x11 a1          =
//  +36     x12 a2          =
//  +32     x13 a3          =
//  +28     x14 a4          =
//  +24     x15 a5          =
//  +20     x16 a6          =
//  +16     x17 a7          =
//  +12     x28 t3          =
//  +8      x29 t4          =
//  +4      x30 t5          =
//  +0      x31 t6          =

#ifndef INTERRUPTION_IN
#define INTERRUPTION_IN         __asm volatile ("                                                                            \n \
                                addi        sp,sp,-(20*4)                                                                    \n \
                                sw          ra,16*4(sp)                                                                      \n \
                                sw          t0,15*4(sp)                                                                      \n \
                                sw          t1,14*4(sp)                                                                      \n \
                                sw          t2,13*4(sp)                                                                      \n \
                                sw          s0,12*4(sp)                                                                      \n \
                                sw          a0,11*4(sp)                                                                      \n \
                                sw          a1,10*4(sp)                                                                      \n \
                                sw          a2,9*4(sp)                                                                       \n \
                                sw          a3,8*4(sp)                                                                       \n \
                                sw          a4,7*4(sp)                                                                       \n \
                                sw          a5,6*4(sp)                                                                       \n \
                                sw          a6,5*4(sp)                                                                       \n \
                                sw          a7,4*4(sp)                                                                       \n \
                                sw          t3,3*4(sp)                                                                       \n \
                                sw          t4,2*4(sp)                                                                       \n \
                                sw          t5,1*4(sp)                                                                       \n \
                                sw          t6,0*4(sp)"                                                                         \
                                )
#endif

#ifndef INTERRUPTION_OUT
#define INTERRUPTION_OUT        __asm volatile ("                                                                            \n \
                                lw          ra,16*4(sp)                                                                      \n \
                                lw          t0,15*4(sp)                                                                      \n \
                                lw          t1,14*4(sp)                                                                      \n \
                                lw          t2,13*4(sp)                                                                      \n \
                                lw          s0,12*4(sp)                                                                      \n \
                                lw          a0,11*4(sp)                                                                      \n \
                                lw          a1,10*4(sp)                                                                      \n \
                                lw          a2,9*4(sp)                                                                       \n \
                                lw          a3,8*4(sp)                                                                       \n \
                                lw          a4,7*4(sp)                                                                       \n \
                                lw          a5,6*4(sp)                                                                       \n \
                                lw          a6,5*4(sp)                                                                       \n \
                                lw          a7,4*4(sp)                                                                       \n \
                                lw          t3,3*4(sp)                                                                       \n \
                                lw          t4,2*4(sp)                                                                       \n \
                                lw          t5,1*4(sp)                                                                       \n \
                                lw          t6,0*4(sp)                                                                       \n \
                                addi        sp,sp,(20*4)                                                                     \n \
                                mret"                                                                                           \
                                )
#endif

// Core dump register collection
// 44 words (176 bytes) lie between the sp of the interrupted code and the sp the
// dump runs on: 20 saved by INTERRUPTION_IN, the 4-word frame of <irq>_local_IRQHandler
// (the size GCC and Clang both give it; check the listing if the handler macros change)
// and the 20 saved here. Each part is a multiple of 16 bytes, so the dump's C code
// keeps the 16-byte alignment of the RISC-V ABI.
//
//  +176    sp              = sp before INTERRUPTION_IN (stackBefore)
//  +172    Padding         =
//  +168    Padding         =
//  +164    Padding         =
//  +160    x1 ra           =
//  +156    x5 t0           =
//  +152    x6 t1           =
//  +148    x7 t2           =
//  +144    x8 s0 fp        =
//  +140    x10 a0          =
//  +136    x11 a1          =
//  +132    x12 a2          =
//  +128    x13 a3          =
//  +124    x14 a4          =
//  +120    x15 a5          =
//  +116    x16 a6          =
//  +112    x17 a7          =
//  +108    x28 t3          =
//  +104    x29 t4          =
//  +100    x30 t5          =
//  +96     x31 t6          = <---- Saved by INTERRUPTION_IN
//  +92     Compiler frame  =
//  +88     Compiler frame  =
//  +84     Compiler frame  =
//  +80     Compiler frame  = <---- Frame of <irq>_local_IRQHandler
//  +76     Padding         =
//  +72     x0              =
//  +68     x3 gp           =
//  +64     x4 tp           =
//  +60     x9 s1           =
//  +56     x18 s2          =
//  +52     x19 s3          =
//  +48     x20 s4          =
//  +44     x21 s5          =
//  +40     x22 s6          =
//  +36     x23 s7          =
//  +32     x24 s8          =
//  +28     x25 s9          =
//  +24     x26 s10         =
//  +20     x27 s11         =
//  +16     Reserve         =
//  +12     mstatus         =
//  +8      mcause          =
//  +4      mepc            = process address
//  +0      sp              =
//
// Prepare for the model
//
// a0 -> *stackBefore saving the frame
// a1 -> *stackAfter having saved the frame

enum {
        KFRM_SP = 0U,                                                       // sp + 0
        KFRM_EPCM = 1U, KFRM_CAUSEM = 2U, KFRM_STATUSM = 3U,                // sp + 1..3
        KFRM_RESERVE = 4U,                                                  // sp + 4
        KFRM_S11 = 5U, KFRM_S10 = 6U, KFRM_S9 = 7U,                         // sp + 5..7
        KFRM_S8 = 8U, KFRM_S7 = 9U, KFRM_S6 = 10U,                          // sp + 8..10
        KFRM_S5 = 11U, KFRM_S4 = 12U, KFRM_S3 = 13U,                        // sp + 11..13
        KFRM_S2 = 14U, KFRM_S1 = 15U,                                       // sp + 14..15
        KFRM_TP = 16U, KFRM_GP = 17U,                                       // sp + 16..17
        KFRM_X0 = 18U,                                                      // sp + 18
        KFRM_S0 = 19U,                                                      // sp + 19
        KFRM_RA = (KFRM_S0 + 1 + 4),                                        // sp + 24
        KFRM_T0 = 25U, KFRM_T1 = 26U, KFRM_T2 = 27U,                        // sp + 25..27
        KFRM_A0 = 28U, KFRM_A1 = 29U, KFRM_A2 = 30U, KFRM_A3 = 31U,         // sp + 28..31
        KFRM_A4 = 32U, KFRM_A5 = 33U, KFRM_A6 = 34U, KFRM_A7 = 35U,         // sp + 32..35
        KFRM_T3 = (KFRM_A7 + 3),                                            // sp + 38
        KFRM_T4 = 39U, KFRM_T5 = 40U, KFRM_T6 = 41U,                        // sp + 39..41
        KFRM_ENDREG = 42U,                                                  // sp + 42
};

// IMPORTANT! This macro HAS to prepare a0 & a1 with
// the value of the stack before and after the stacking
// to comply with the ABI of local_processException(uintptr_t *stackBefore, uintptr_t *stackAfter)

#ifndef CORE_DUMP_SAVE_STACK_FRAME
#define CORE_DUMP_SAVE_STACK_FRAME                                                                                              \
                                __asm volatile ("                                                                            \n \
                                addi        sp,sp,-(20*4)                                                                    \n \
                                sw          x0,18*4(sp)                                                                      \n \
                                sw          gp,17*4(sp)                                                                      \n \
                                sw          tp,16*4(sp)                                                                      \n \
                                sw          s1,15*4(sp)                                                                      \n \
                                sw          s2,14*4(sp)                                                                      \n \
                                sw          s3,13*4(sp)                                                                      \n \
                                sw          s4,12*4(sp)                                                                      \n \
                                sw          s5,11*4(sp)                                                                      \n \
                                sw          s6,10*4(sp)                                                                      \n \
                                sw          s7,9*4(sp)                                                                       \n \
                                sw          s8,8*4(sp)                                                                       \n \
                                sw          s9,7*4(sp)                                                                       \n \
                                sw          s10,6*4(sp)                                                                      \n \
                                sw          s11,5*4(sp)                                                                      \n \
                                add         t0,x0,x0                                                                         \n \
                                sw          t0,4*4(sp)                                                                       \n \
                                csrr        t0,mstatus                                                                       \n \
                                sw          t0,3*4(sp)                                                                       \n \
                                csrr        t0,mcause                                                                        \n \
                                sw          t0,2*4(sp)                                                                       \n \
                                csrr        t0,mepc                                                                          \n \
                                sw          t0,1*4(sp)                                                                       \n \
                                add         t0,x0,sp                                                                         \n \
                                sw          t0,0*4(sp)                                                                       \n \
                                add         a0,x0,((20 + 4 + 20)*4)                                                          \n \
                                add         a0,a0,sp                                                                         \n \
                                add         a1,x0,sp"                                                                           \
                                )
#endif
