/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Goal:    Vectors for the uKOS-X system (first).
 */

#include "first.h"

#include <stdint.h>

#include "Registers/core_addendum.h"
#include "Registers/soc_vectors.h"
#include "core.h"
#include "exce.h"
#ifdef PRIVILEGED_USER_S
#include "kern/privileges.h"
#endif
#include "macros_core.h"
#include "macros_core_stackFrame.h" // IWYU pragma: keep (for INTERRUPTION_IN INTERRUPTION_OUT)
#include "macros_soc.h"

// vPriv_insideException (kern/privileges.h): kern_setPrivilegeMode() checks this flag
// and skips the RIGHTS_ELEVATION ecall when set, so a kernel service called from an
// interrupt or exception handler does not trigger a nested ecall that would clobber the
// non-reentrant mscratch trap-stack swap.

// Ecall context-switch support
// These are used by the trap handler to pass the message and save/restore sp.
// Per-hart arrays: each core stores its own ecall state, indexed by mhartid,
// so concurrent ecalls from the two cores cannot corrupt each other's frame.

volatile    uintptr_t   vSaveStack[KNB_CORES];
volatile    uint32_t    vMessage[KNB_CORES];

// Trap frame of the last exception or interrupt dispatched on each core, read
// by the core dump. first_handle_trap's assembly addresses the frame with the
// literal word offsets below; keep them in step with the layout.

const       uintptr_t   *vFirst_trapFrame[KNB_CORES];
volatile    uint32_t    vFirst_trapIRQ[KNB_CORES];

static_assert((KFRM_RA == 0U) && (KFRM_T0 == 1U) && (KFRM_A0 == 4U) && (KFRM_A7 == 11U) && (KFRM_CAUSEM == 12U) && (KFRM_EPCM == 13U)
              && (KFRM_T3 == 14U) && (KFRM_T6 == 17U) && (KFRM_SP == 18U) && (KFRM_GP == 19U) && (KFRM_TP == 20U) && (KFRM_S0 == 21U)
              && (KFRM_S1 == 22U) && (KFRM_S2 == 23U) && (KFRM_S11 == 32U) && (KFRM_STATUSM == 33U) && (KFRM_ENDREG == 36U),
              "first_handle_trap's word offsets no longer match the trap frame layout");

// Trap handling for RP2350 Hazard3 (RV32IMAC)
// Hazard3 has no PLIC: peripheral IRQs arrive as machine external interrupts
// (mcause = 11) and are demuxed via the Xh3irq custom CSRs (MEIEA, MEIPA,
// MEIFA, MEIPRA, MEINEXT). The trap handler reads MEINEXT to find the
// pending peripheral IRQ number and dispatches it through the indirection
// table vExce_indIntVectors[core][irq].

/*
 * \brief Reset_C0_Handler
 *
 * This code is called directly by the reset handler for core 0
 * - Initialise the first stack
 * - call the crt0
 *
 */
[[gnu::naked, gnu::section(".isr_vector")]]
// NOLINTNEXTLINE(misc-use-internal-linkage): called by hardware reset vector
void    Reset_C0_Handler(void) {

// Initialise the RISC-V global pointer (required for small data access)

    __asm volatile (
        ".option    push                        \n"
        ".option    norelax                     \n"
        "la         gp, __global_pointer$       \n"
        ".option    pop                         \n"
    );

// Initialise the first stack

    __asm volatile (
        "la         sp,linker_topStackFirst_C0        \n"
        "andi       sp,sp,-16");                // 16-byte aligned (RISC-V ABI)

// Arm the per-hart M-mode trap stack (System stack) consumed by the mscratch
// swap in first_handle_trap. Must be set before the first trap is taken.

#ifdef PRIVILEGED_USER_S
    __asm volatile (
        "la         t0,linker_topStackSystem_C0     \n"
        "andi       t0,t0,-16                       \n"  // 16-byte aligned (RISC-V ABI)
        "csrw       mscratch,t0                     \n"
    );
#endif

// Install the trap handler, last: it needs the stacks set above

    __asm volatile (
        "la         t0,first_handle_trap            \n"
        "csrw       mtvec,t0                        \n"
    );

// Continue with the crt0

    CALL_FNCT(crt0);
}

/*
 * \brief Reset_C1_Handler
 *
 * Entry point of core 1, which core 0 launches from init.c
 * - Initialise the global pointer (per-hart on RISC-V)
 * - Install the trap handler (mtvec is a per-hart CSR)
 * - Initialise the first stack for core 1
 * - Jump to the core 1 entry point
 *
 * Core 1 must NOT call crt0: BSS clearing, .data copy and ctors have
 * already been performed by core 0 and re-running them would clobber
 * state core 0 has set up before launching core 1.
 */
[[gnu::naked]]
// NOLINTNEXTLINE(misc-use-internal-linkage): launched by core 0 from init.c
void    Reset_C1_Handler(void) {

// Initialise the RISC-V global pointer (per-hart)

    __asm volatile (
        ".option    push                        \n"
        ".option    norelax                     \n"
        "la         gp, __global_pointer$       \n"
        ".option    pop                         \n"
    );

// Initialise the first stack for core 1

    __asm volatile (
        "la         sp,linker_topStackFirst_C1  \n"
        "andi       sp,sp,-16");                // 16-byte aligned (RISC-V ABI)

// Arm the per-hart M-mode trap stack (System stack) for core 1 (mscratch is per-hart).

#ifdef PRIVILEGED_USER_S
    __asm volatile (
        "la         t0,linker_topStackSystem_C1 \n"
        "andi       t0,t0,-16                   \n"  // 16-byte aligned (RISC-V ABI)
        "csrw       mscratch,t0                 \n"
    );
#endif

// Install the trap handler, last: it needs the stacks set above

    __asm volatile (
        "la         t0,first_handle_trap        \n"
        "csrw       mtvec,t0                    \n"
    );

// Jump to the core 1 entry point (NOT crt0)

    CALL_FNCT(main_C1);
}

/*
 * \brief main_C1
 *
 * Weak default core 1 entry point. Tests that bring core 1 online
 * provide their own strong definition; for single-core tests core 1
 * is never released by the bootrom, but the symbol must still resolve
 * at link time.
 */
[[gnu::weak]]
// NOLINTNEXTLINE(misc-use-internal-linkage): called by Reset_C1_Handler, overridden in init.c
void    main_C1(void) {
    while (true) {
        __asm volatile ("wfi");
    }
}

/*
 * \brief first_handle_trap
 *
 * - Main RISC-V trap entry point
 * - Dispatches to exception or interrupt handlers based on mcause
 *
 * This function is called from trapEntry in vectors_rv.S
 * It reads mcause to determine the cause and dispatches to the appropriate handler
 */
[[gnu::naked, gnu::aligned(4)]]
// NOLINTNEXTLINE(misc-use-internal-linkage): the trap vector init.c and the reset handlers install
void    first_handle_trap(void) {

    // Save context: the whole trap frame (layout in macros_core_stackFrame.h).
    // t3..t6 are caller-saved like t0..t2 and a0..a7: the C code called below
    // may clobber them (the TinyUSB interrupt does), so they are restored at
    // the exit. sp, gp, tp, s0..s11 and mstatus are only recorded, for the
    // core dump, which runs after the dispatch chain has reused the registers.

    __asm volatile (
        // Privileged/user split: swap to the per-hart M-mode trap stack so the
        // handler never runs on a (U-mode) process stack. mscratch holds the M
        // trap-stack top in process context; after the swap sp = M stack and
        // mscratch = the interrupted (process) sp. Re-armed before every mret.
#ifdef PRIVILEGED_USER_S
        "   csrrw   sp,mscratch,sp \n"  // sp <-> mscratch
#endif
        "   addi    sp,sp,-36*4  \n"  // Allocate the trap frame (144 bytes)
        "   sw      ra,0*4(sp)   \n"  // Save return address
        "   sw      t0,1*4(sp)   \n"  // Save t0
        "   sw      t1,2*4(sp)   \n"  // Save t1
        "   sw      t2,3*4(sp)   \n"  // Save t2
        "   sw      a0,4*4(sp)   \n"  // Save a0
        "   sw      a1,5*4(sp)   \n"  // Save a1
        "   sw      a2,6*4(sp)   \n"  // Save a2
        "   sw      a3,7*4(sp)   \n"  // Save a3
        "   sw      a4,8*4(sp)   \n"  // Save a4
        "   sw      a5,9*4(sp)   \n"  // Save a5
        "   sw      a6,10*4(sp)  \n"  // Save a6
        "   sw      a7,11*4(sp)  \n"  // Save a7
        "   sw      t3,14*4(sp)  \n"  // Save t3
        "   sw      t4,15*4(sp)  \n"  // Save t4
        "   sw      t5,16*4(sp)  \n"  // Save t5
        "   sw      t6,17*4(sp)  \n"  // Save t6
        "   sw      gp,19*4(sp)  \n"  // Record gp
        "   sw      tp,20*4(sp)  \n"  // Record tp
        "   sw      s0,21*4(sp)  \n"  // Record s0
        "   sw      s1,22*4(sp)  \n"  // Record s1
        "   sw      s2,23*4(sp)  \n"  // Record s2
        "   sw      s3,24*4(sp)  \n"  // Record s3
        "   sw      s4,25*4(sp)  \n"  // Record s4
        "   sw      s5,26*4(sp)  \n"  // Record s5
        "   sw      s6,27*4(sp)  \n"  // Record s6
        "   sw      s7,28*4(sp)  \n"  // Record s7
        "   sw      s8,29*4(sp)  \n"  // Record s8
        "   sw      s9,30*4(sp)  \n"  // Record s9
        "   sw      s10,31*4(sp) \n"  // Record s10
        "   sw      s11,32*4(sp) \n"  // Record s11
#ifdef PRIVILEGED_USER_S
        "   csrr    t0,mscratch  \n"  // sp of the interrupted code (swapped above)
#else
        "   addi    t0,sp,36*4   \n"  // sp of the interrupted code (above the frame)
#endif
        "   sw      t0,18*4(sp)  \n"  // Record sp
        "   csrr    t0,mstatus   \n"  // Read mstatus
        "   sw      t0,33*4(sp)  \n"  // Record mstatus
        "   csrr    t0,mcause    \n"  // Read mcause
        "   sw      t0,12*4(sp)  \n"  // Save mcause
        "   csrr    t1,mepc      \n"  // Read mepc
        "   sw      t1,13*4(sp)  \n"  // Save mepc
    );

    // Dispatch and restore. A second statement only to keep each string under
    // the 4095 characters C requires compilers to support (-Woverlength-strings);
    // the function is naked, so the two are emitted back to back, and t0/t1 still
    // hold mcause/mepc. Every local label is in this statement.

    __asm volatile (
        // Determine exception vs interrupt
        "   bltz    t0,1f                           \n"     // If MSB set, it's an interrupt

        // Exception handling
        "   andi    t0,t0,0x1F                      \n"     // Extract exception code (bits 0-4)
        "   li      t1,11                           \n"     // Ecall from M-mode?
        "   beq     t0,t1,3f                        \n"     // Yes, branch to ecall path
#ifdef PRIVILEGED_USER_S
        "   li      t1,8                            \n"     // Ecall from U-mode (user process)?
        "   beq     t0,t1,3f                        \n"     // Yes, same context-switch path
#endif
        "   mv      a0,sp                           \n"     // a0 = trap frame
        "   call    first_dispatch_exception        \n"     // Call exception dispatcher
        "   j       2f                              \n"

        // Ecall context-switch path – use full 40-word KERN_SAVE_FRAME layout so
        // KERN_NEW_FRAME (and KERN_PREPARE_FRAME for new processes) restores correctly.
        "3:                                         \n"

        // t0/t1 were overwritten by the mcause/mepc reads above; recover
        // the original register values from the trap frame (no other register
        // has changed since the entry).
        "   lw      t0,1*4(sp)                      \n"
        "   lw      t1,2*4(sp)                      \n"

        // Undo the trap frame – sp now points at the M trap-stack top
        // (_pu) / the original trap-entry process sp (_p).
        "   addi    sp,sp,36*4                      \n"

        // _pu: swap back to the interrupted process sp so the 40-word frame is built
        // on the PROCESS stack (vSaveStack tracks per-process frames). This also
        // re-arms mscratch with the M trap-stack top for the dispatch swap below.
#ifdef PRIVILEGED_USER_S
        "   csrrw   sp,mscratch,sp                  \n"  // sp = process sp; mscratch = M top
#endif

        // Build the full 40-word frame (matches KERN_SAVE_FRAME / KERN_PREPARE_FRAME)
        "   addi    sp,sp,-(40*4) \n"
        "   sw      ra,36*4(sp)   \n"
        "   sw      t0,35*4(sp)   \n"
        "   sw      t1,34*4(sp)   \n"
        "   sw      t2,33*4(sp)   \n"
        "   sw      s0,32*4(sp)   \n"
        "   sw      a0,31*4(sp)   \n"
        "   sw      a1,30*4(sp)   \n"
        "   sw      a2,29*4(sp)   \n"
        "   sw      a3,28*4(sp)   \n"
        "   sw      a4,27*4(sp)   \n"
        "   sw      a5,26*4(sp)   \n"
        "   sw      a6,25*4(sp)   \n"
        "   sw      a7,24*4(sp)   \n"
        "   sw      t3,23*4(sp)   \n"
        "   sw      t4,22*4(sp)   \n"
        "   sw      t5,21*4(sp)   \n"
        "   sw      t6,20*4(sp)   \n"
        "   sw      gp,16*4(sp)   \n"
        "   sw      tp,15*4(sp)   \n"
        "   sw      s1,14*4(sp)   \n"
        "   sw      s2,13*4(sp)   \n"
        "   sw      s3,12*4(sp)   \n"
        "   sw      s4,11*4(sp)   \n"
        "   sw      s5,10*4(sp)   \n"
        "   sw      s6,9*4(sp)    \n"
        "   sw      s7,8*4(sp)    \n"
        "   sw      s8,7*4(sp)    \n"
        "   sw      s9,6*4(sp)    \n"
        "   sw      s10,5*4(sp)   \n"
        "   sw      s11,4*4(sp)   \n"
        "   csrr    t0,mstatus    \n"
        "   sw      t0,2*4(sp)    \n"
        "   csrr    t0,mcause     \n"
        "   sw      t0,1*4(sp)    \n"
        "   csrr    t0,mepc       \n"
        "   addi    t0,t0,4       \n"
        "   sw      t0,0*4(sp)    \n"
        "   csrw    mepc,t0       \n"

        // Compute per-hart array offset (mhartid * 4) into t3.
        "   csrr    t3,mhartid    \n"
        "   slli    t3,t3,2       \n"

        // a0 at entry held the kernel message (GOTO_KERN: ecall).
        // It is now saved at sp[31]; copy it to vMessage[hart] for first_dispatch_ecall.
        "   lw      t1,31*4(sp)   \n"
        "   la      t2,vMessage   \n"
        "   add     t2,t2,t3      \n"
        "   sw      t1,0(t2)      \n"

        // Save current process sp to vSaveStack[hart].
        "   la      t2,vSaveStack \n"
        "   add     t2,t2,t3      \n"
        "   sw      sp,0(t2)      \n"

        // _pu: run the scheduler dispatch on the M trap stack (mscratch holds its top),
        // not the process stack – mirrors the ARM SVC handler running on the MSP.
#ifdef PRIVILEGED_USER_S
        "   csrr    sp,mscratch   \n"  // sp = M trap-stack top (mscratch unchanged)
#endif

        // Dispatch – kernel_message_C{0,1} may switch vSaveStack[hart] to a new frame

        "   call    first_dispatch_ecall \n"

        // Recompute per-hart offset (call may have used t3) and load new sp

        "   csrr    t3,mhartid     \n"
        "   slli    t3,t3,2        \n"
        "   la      t2,vSaveStack  \n"
        "   add     t2,t2,t3       \n"
        "   lw      sp,0(t2)       \n"

        // Restore full context (inline KERN_NEW_FRAME)

        "   lw      t0,0*4(sp)     \n"
        "   csrw    mepc,t0        \n"
        "   lw      t0,2*4(sp)     \n"
        "   csrw    mstatus,t0     \n"
        "   lw      s11,4*4(sp)    \n"
        "   lw      s10,5*4(sp)    \n"
        "   lw      s9,6*4(sp)     \n"
        "   lw      s8,7*4(sp)     \n"
        "   lw      s7,8*4(sp)     \n"
        "   lw      s6,9*4(sp)     \n"
        "   lw      s5,10*4(sp)    \n"
        "   lw      s4,11*4(sp)    \n"
        "   lw      s3,12*4(sp)    \n"
        "   lw      s2,13*4(sp)    \n"
        "   lw      s1,14*4(sp)    \n"
        "   lw      tp,15*4(sp)    \n"

        // KERN_PREPARE_FRAME stores 0x03030303 as gp fill – always reload the
        // real global pointer so gp-relative accesses work in the new process

        "   .option push          \n"
        "   .option norelax       \n"
        "   la      gp,__global_pointer$ \n"
        "   .option pop           \n"

        // Restore remaining registers

        "   lw      t6,20*4(sp)   \n"
        "   lw      t5,21*4(sp)   \n"
        "   lw      t4,22*4(sp)   \n"
        "   lw      t3,23*4(sp)   \n"
        "   lw      a7,24*4(sp)   \n"
        "   lw      a6,25*4(sp)   \n"
        "   lw      a5,26*4(sp)   \n"
        "   lw      a4,27*4(sp)   \n"
        "   lw      a3,28*4(sp)   \n"
        "   lw      a2,29*4(sp)   \n"
        "   lw      a1,30*4(sp)   \n"
        "   lw      a0,31*4(sp)   \n"
        "   lw      s0,32*4(sp)   \n"
        "   lw      t2,33*4(sp)   \n"
        "   lw      t1,34*4(sp)   \n"
        "   lw      t0,35*4(sp)   \n"
        "   lw      ra,36*4(sp)   \n"
        "   addi    sp,sp,(40*4)  \n"
        "   mret                  \n"

        // Interrupt handling

        "1:                       \n"
        "   mv      a0,sp         \n"     // a0 = trap frame
        "   call    first_dispatch_interrupt \n"     // Call interrupt dispatcher

        // Restore context (the caller-saved registers; the others were only recorded)

        "2:                       \n"
        "   lw      t1,13*4(sp)   \n"     // Restore mepc
        "   csrw    mepc,t1       \n"
        "   lw      t6,17*4(sp)   \n"     // Restore t6
        "   lw      t5,16*4(sp)   \n"     // Restore t5
        "   lw      t4,15*4(sp)   \n"     // Restore t4
        "   lw      t3,14*4(sp)   \n"     // Restore t3
        "   lw      a7,11*4(sp)   \n"     // Restore a7
        "   lw      a6,10*4(sp)   \n"     // Restore a6
        "   lw      a5,9*4(sp)    \n"     // Restore a5
        "   lw      a4,8*4(sp)    \n"     // Restore a4
        "   lw      a3,7*4(sp)    \n"     // Restore a3
        "   lw      a2,6*4(sp)    \n"     // Restore a2
        "   lw      a1,5*4(sp)    \n"     // Restore a1
        "   lw      a0,4*4(sp)    \n"     // Restore a0
        "   lw      t2,3*4(sp)    \n"     // Restore t2
        "   lw      t1,2*4(sp)    \n"     // Restore t1
        "   lw      t0,1*4(sp)    \n"     // Restore t0
        "   lw      ra,0*4(sp)    \n"     // Restore ra
        "   addi    sp,sp,36*4    \n"     // Deallocate the trap frame (sp -> M top in _pu)

        // _pu: swap back to the interrupted context sp; re-arm mscratch = M top.
#ifdef PRIVILEGED_USER_S
        "   csrrw   sp,mscratch,sp \n"
#endif
        "   mret                  \n"     // Return from trap
        :::
    );
}

/*
 * \brief first_dispatch_exception
 *
 * - Publishes the trap frame for the core dump
 * - Dispatches to the exception handler of the exception code (mcause)
 *
 * \param[in]   *frame  Trap frame saved by first_handle_trap
 *
 */
// NOLINTNEXTLINE(misc-use-internal-linkage): called by name from the assembly of first_handle_trap
void first_dispatch_exception(const uintptr_t *frame) {
    uint32_t    core;
    uint32_t    exception;

    core = GET_RUNNING_CORE;

    vFirst_trapFrame[core] = frame;
    exception = (uint32_t)frame[KFRM_CAUSEM] & 0x7FFFFFFFU;

    if (exception < KNB_EXCEPTIONS && vExce_indExcVectors[core][exception] != nullptr) {
        #ifdef PRIVILEGED_USER_S
        vPriv_insideException[core] = true;
        #endif
        vExce_indExcVectors[core][exception]();
        #ifdef PRIVILEGED_USER_S
        vPriv_insideException[core] = false;
        #endif
    }
}

/*
 * \brief first_dispatch_interrupt
 *
 * - Publishes the trap frame for the core dump, and the peripheral IRQ number
 *   it dispatches (KFIRST_NO_IRQ for a core-local interrupt)
 * - Dispatches to the interrupt handler of the interrupt number (mcause)
 * - For Machine External Interrupt (MEIP, code 11), reads the Hazard3
 *   meinext CSR to determine the actual peripheral IRQ number
 *
 * \param[in]   *frame  Trap frame saved by first_handle_trap
 *
 */
// NOLINTNEXTLINE(misc-use-internal-linkage): called by name from the assembly of first_handle_trap
void first_dispatch_interrupt(const uintptr_t *frame) {
    uint32_t    core;
    uint32_t    interrupt;

    core = GET_RUNNING_CORE;

    vFirst_trapFrame[core] = frame;
    interrupt = (uint32_t)frame[KFRM_CAUSEM] & 0x7FFFFFFFU;

    if (interrupt == 11U) {

        // Machine External Interrupt (MEIP)
        // Read meinext to get the pending peripheral IRQ number

        uint32_t    meinext = core_getNextExternalIRQ();
        if ((meinext & MEINEXT_NOIRQ) == 0U) {
            uint32_t    irqNum = (meinext & MEINEXT_IRQ_MASK)>>MEINEXT_IRQ_SHIFT;
            vFirst_trapIRQ[core] = irqNum;
            if (irqNum < KNB_INTERRUPTIONS && vExce_indIntVectors[core][irqNum] != nullptr) {
                #ifdef PRIVILEGED_USER_S
                vPriv_insideException[core] = true;
                #endif
                vExce_indIntVectors[core][irqNum]();
                #ifdef PRIVILEGED_USER_S
                vPriv_insideException[core] = false;
                #endif
            }
        }
    }
    else if (interrupt < KNB_INTERRUPTIONS && vExce_indIntVectors[core][interrupt] != nullptr) {
        vFirst_trapIRQ[core] = KFIRST_NO_IRQ;
        #ifdef PRIVILEGED_USER_S
        vPriv_insideException[core] = true;
        #endif
        vExce_indIntVectors[core][interrupt]();
        #ifdef PRIVILEGED_USER_S
        vPriv_insideException[core] = false;
        #endif
    }
}

/*
 * \brief first_dispatch_ecall
 *
 * - Dispatches to the ecall exception handler (exception code 11)
 * - Called from the ecall path of first_handle_trap after saving
 *   the full process context and setting vMessage/vSaveStack
 */
// NOLINTNEXTLINE(misc-use-internal-linkage): called by name from the assembly of first_handle_trap
void first_dispatch_ecall(void) {
    uint32_t    core;

    core = GET_RUNNING_CORE;

    if (vExce_indExcVectors[core][11U] != nullptr) {
        vExce_indExcVectors[core][11U]();
    }
}

/*
 * \brief default_handler
 *
 * - Catch-all handler for unused vector slots (exceptions, MSI, MTI)
 * - Spins so the failure is visible under a debugger
 *
 */
[[gnu::interrupt("machine"), gnu::aligned(4), gnu::used]]
static  void    default_handler(void) {

    while (true) {
        NOP;
    }
}

[[gnu::interrupt("machine"), gnu::weak, gnu::alias("default_handler")]]
void MTVEC_EXCEPTION_Handler_C0(void);

[[gnu::interrupt("machine"), gnu::weak, gnu::alias("default_handler")]]
void MTVEC_MSI_Handler_C0(void);

[[gnu::interrupt("machine"), gnu::weak, gnu::alias("default_handler")]]
void MTVEC_MTI_Handler_C0(void);

/*
 * \brief MTVEC_MEI_Handler_C0
 *
 * - Vectored-mode handler for the Machine External Interrupt (mcause = 11)
 * - Drains the Hazard3 meinext queue and dispatches each pending peripheral
 *   IRQ through the project's vExce_indIntVectors table
 *
 */
[[gnu::interrupt("machine"), gnu::aligned(4), gnu::used]]
static void MTVEC_MEI_Handler_C0(void) {
    uint32_t    core;
    uint32_t    meinext;

    core    = GET_RUNNING_CORE;
    meinext = core_getNextExternalIRQ();

    while ((meinext & MEINEXT_NOIRQ) == 0U) {
        uint32_t    irqNum = (meinext & MEINEXT_IRQ_MASK)>>MEINEXT_IRQ_SHIFT;

        if ((irqNum < KNB_INTERRUPTIONS) && (vExce_indIntVectors[core][irqNum] != nullptr)) {
            vExce_indIntVectors[core][irqNum]();
        }
        meinext = core_getNextExternalIRQ();
    }
}

/*
 * \brief vector_table_C0
 *
 * - Hazard3 vectored-mode trap table (mtvec.MODE = 1)
 * - Must be aligned on 64 bytes (RP2350 Hazard3 requirement)
 * - One 4-byte slot per cause; .option norvc keeps the C extension from
 *   compressing the j instructions to 2 bytes and corrupting the layout
 *
 *   offset  0 : synchronous exception
 *   offset 12 : Machine Software Interrupt   (cause 3)
 *   offset 28 : Machine Timer Interrupt      (cause 7)
 *   offset 44 : Machine External Interrupt   (cause 11)
 *
 */
[[gnu::naked, gnu::aligned(64), gnu::section(".isr_vector"), gnu::used]]
void    vector_table_C0(void) {
    __asm__ volatile (
        ".option push                           \n"
        ".option norvc                          \n"
        ".option norelax                        \n"
        "j      MTVEC_EXCEPTION_Handler_C0      \n"     // 0 : Exception
        ".word  0                               \n"     // 4
        ".word  0                               \n"     // 8
        "j      MTVEC_MSI_Handler_C0            \n"     // 12: MSI
        ".word  0                               \n"     // 16
        ".word  0                               \n"     // 20
        ".word  0                               \n"     // 24
        "j      MTVEC_MTI_Handler_C0            \n"     // 28: MTI
        ".word  0                               \n"     // 32
        ".word  0                               \n"     // 36
        ".word  0                               \n"     // 40
        "j      MTVEC_MEI_Handler_C0            \n"     // 44: MEI
        ".option pop                            \n"
    );
}
