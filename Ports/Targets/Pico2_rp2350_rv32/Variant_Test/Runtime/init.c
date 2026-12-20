/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Goal:    Low level init for the uKOS-X Pico2_rp2350_rv32 module.
 *
 *          !!! This code HAS not to contain static data.
 *          !!! It is called before to copy and to initialise
 *          !!! the variable into the RAM.
 */

#include "init.h"

#include <stdint.h>
#include <stdlib.h>          // for exit

#ifdef PRIVILEGED_USER_S
#include "Registers/soc_addendum.h"   // SET_PMP_REGION – static PMP partition
#endif
#include "board.h"
#include "clockTree.h"
#include "cmns.h"
#include "core.h"            // IWYU pragma: keep (core_setBitCSR used via INTERRUPTION_ON_HARD)
#include "crt0.h"            // for exce_init, init_relocate, boot
#include "macros_core.h"
#include "macros_soc.h"
#include "memo/private/private_memo.h"   // for vMemo_heapInfo
#include "soc_reg.h"

// RISC-V specific runtime
// =======================

static  inline  void    fence(void) { __asm volatile ("fence" ::: "memory"); }
static  inline  void    sev(void) { __asm volatile ("slt x0, x0, x1" ::: "memory"); }

// Prototypes

static  void        local_PLL_Configuration(void);
static  void        local_USB_Configuration(void);
static  void        local_emptyRxFifo(void);
static  void        local_writeRTxFifo(uint32_t data);
static  uint32_t    local_readRxFifo(void);
static  void        init_C0_init(void);
#ifdef PRIVILEGED_USER_S
static  void        local_PMP_Configuration(void);
#endif

extern  void        first_handle_trap(void);
extern  void        Reset_C1_Handler(void);
extern  uint8_t     linker_topStackFirst_C1[];

/*
 * \brief init_init
 *
 * - Configure PLLs and clocks (common to both cores, run by core 0 only).
 *   GPIO and pad configuration is core-0-specific and lives in init_C0.c.
 *
 * \note This function does not return a value (None).
 *
 */
void    init_init(void) {

    local_PLL_Configuration();
    init_C0_init();

#ifdef PRIVILEGED_USER_S
    local_PMP_Configuration();      // core 0 PMP (per-hart)
#endif

    if (GET_RUNNING_CORE == KCORE_0) {
        local_USB_Configuration();

        // NOTE: Core 1 launch is deferred to init_relocate() below.
        // crt0 calls init_init() before BSS clear and __stack_chk_guard setup;
        // releasing Core 1 here would let it run canary-protected functions
        // while __stack_chk_guard is still 0, producing a "Stack smashing!"
        // panic when Core 0 later writes the real guard value.
    }
}

/*
 * \brief init_relocate
 *
 * - Hook called by crt0 after BSS clear, heap init, and
 *   __stack_chk_guard = KSTACK_GUARD_VALUE.
 * - Safe point to release Core 1 from reset: by now any canary-protected
 *   function it runs will see the stable, final guard value.
 *
 */
void    init_relocate(void) {       // NOLINT(misc-use-internal-linkage): overrides weak symbol from crt0

    if (GET_RUNNING_CORE == KCORE_0) {
        init_launchCore_1(Reset_C1_Handler);
    }
}

#ifdef PRIVILEGED_USER_S
/*
 * \brief local_PMP_Configuration
 *
 * - Program the per-hart static PMP partition, mirroring the ARM MPU table.
 * - U-grant list: kernel RAM (0x20000000..0x2001FFFF) gets no region and is therefore
 *   inaccessible to U-mode; the user RAM domain (3 NAPOT regions) and flash are granted.
 * - Peripherals stay U-accessible via Hazard3's hardwired PMP regions.
 * - Rules are unlocked, so M-mode bypasses them: with processes still in M-mode
 *   this has no runtime effect; it takes hold when processes drop to U-mode.
 *
 * \note This function does not return a value (None).
 *
 */
static  void    local_PMP_Configuration(void) {

    SET_PMP_DISABLE_ALL();
    SET_PMP_REGION(0, ST_USER_RAM_0,  17, KPMP_RWX_ALL);    // 0x20020000 128K: stacks, data_u, heap
    SET_PMP_REGION(1, ST_USER_RAM_1,  18, KPMP_RWX_ALL);    // 0x20040000 256K: heap, user memory, shared
    SET_PMP_REGION(2, ST_USER_RAM_2,  13, KPMP_RWX_ALL);    // 0x20080000   8K: shared (tail)
    SET_PMP_REGION(3, ST_FLASH_INT_0, 22, KPMP_RX_ALL);     // 0x10000000   4M: code + rodata
}
#endif

/*
 * \brief local_PLL_Configuration
 *
 * - Configure PLLs and clocks for 150 MHz system
 * - Same configuration as ARM version (registers are identical)
 *
 */
static  void    local_PLL_Configuration(void) {

#define PLL_USB_PWR_PD              PLL_SYS_PWR_PD
#define PLL_USB_PWR_VCOPD           PLL_SYS_PWR_VCOPD
#define PLL_USB_PWR_POSTDIVPD       PLL_SYS_PWR_POSTDIVPD
#define PLL_USB_CS_LOCK             PLL_SYS_CS_LOCK
#define PLL_USB_PRIM_POSTDIV1_0     PLL_SYS_PRIM_POSTDIV1_0
#define PLL_USB_PRIM_POSTDIV2_0     PLL_SYS_PRIM_POSTDIV2_0
#define PLL_USB_CS_REFDIV_0         PLL_SYS_CS_REFDIV_0
#define PLL_USB_FBDIV_INT_FBDIV_INT_0   PLL_SYS_FBDIV_INT_FBDIV_INT_0

// Disable clock resuscitation (may have been enabled by bootrom)

    REG(CLOCKS)->CLK_SYS_RESUS_CTRL = 0x0U;

// Before touching PLLs or XOSC, switch clk_sys and clk_ref to safe
// default sources (ROSC). This prevents killing the clock if the
// bootrom left clk_sys running from PLL or clk_ref running from XOSC.

    REG(CLOCKS)->CLK_SYS_CTRL &= ~CLOCKS_CLK_SYS_CTRL_SRC;
    while ((REG(CLOCKS)->CLK_SYS_SELECTED & 0x1U) == 0x0U) { ; }

    REG(CLOCKS)->CLK_REF_CTRL &= ~CLOCKS_CLK_REF_CTRL_SRC;
    while ((REG(CLOCKS)->CLK_REF_SELECTED & 0x1U) == 0x0U) { ; }

// Turn on the 12-MHz crystal oscillator

    REG(XOSC)->CTRL    = XOSC_CTRL_FREQ_RANGE_1_15MHZ;
    REG(XOSC)->STARTUP = 0x00C4U;
    REG(XOSC)->CTRL   |= XOSC_CTRL_ENABLE_ENABLE;
    while ((REG(XOSC)->STATUS & XOSC_STATUS_STABLE) == 0x0U) { ; }

// Switch clk_ref to XOSC (glitchless)

    REG(CLOCKS)->CLK_REF_DIV  = 1U * CLOCKS_CLK_REF_DIV_INT_0;
    REG(CLOCKS)->CLK_REF_CTRL = (REG(CLOCKS)->CLK_REF_CTRL & ~0x3U) | 0x2U;
    while ((REG(CLOCKS)->CLK_REF_SELECTED & (1U<<0x2U)) == 0x0U) { ; }

// Reset PLL_SYS

    REG(RESETS)->RESET |= RESETS_RESET_PLL_SYS;
    cmns_wait(10);
    REG(RESETS)->RESET &= ~RESETS_RESET_PLL_SYS;
    while ((REG(RESETS)->RESET_DONE & RESETS_RESET_DONE_PLL_SYS) == 0x0U) { ; }

    REG(PLL_SYS)->PWR |= (PLL_SYS_PWR_PD | PLL_SYS_PWR_VCOPD | PLL_SYS_PWR_POSTDIVPD);

// Configure PLL_SYS for 150-MHz
// FVCO min..max, 750-MHz..1600-MHz
// For f(ck in) = 12-MHz (XOSC)
// f(ref) = f(ck in) / REFDIV                   REFDIV = 1                  ---> f(ref) = 12-MHz
// f(vco) = f(ref) * FBDIV                      FBDIV = 125                 ---> f(vco) = 1500-MHz
// f(out) = f(vco) / (POSTDIV1 * POSTDIV2)      POSTDIV1 = 5, POSTDIV2 = 2  ---> f(out) = 150-MHz

    KPLL_STATIC_CHECKS(SYS, KCFG_PLLSYS_REFDIV, KCFG_PLLSYS_FBDIV, KCFG_PLLSYS_POSTDIV1, KCFG_PLLSYS_POSTDIV2);
    KPLL_STATIC_CHECK_FVCO(SYS, KCFG_PLLSYS_REFDIV, KCFG_PLLSYS_FBDIV);

    REG(PLL_SYS)->CS        = (KCFG_PLLSYS_REFDIV * PLL_SYS_CS_REFDIV_0);
    REG(PLL_SYS)->FBDIV_INT = (KCFG_PLLSYS_FBDIV * PLL_SYS_FBDIV_INT_FBDIV_INT_0);

    // Turn on the VCO

    REG(PLL_SYS)->PWR &= ~(PLL_SYS_PWR_PD | PLL_SYS_PWR_VCOPD);
    while ((REG(PLL_SYS)->CS & PLL_SYS_CS_LOCK) == 0U) { ; }

    REG(PLL_SYS)->PRIM = (KCFG_PLLSYS_POSTDIV1 * PLL_SYS_PRIM_POSTDIV1_0) | (KCFG_PLLSYS_POSTDIV2 * PLL_SYS_PRIM_POSTDIV2_0);
    REG(PLL_SYS)->PWR &= ~PLL_SYS_PWR_POSTDIVPD;

    // Switch clk_sys to PLL_SYS (glitchless via SRC/AUXSRC)

    REG(CLOCKS)->CLK_SYS_DIV  = 1U * CLOCKS_CLK_SYS_DIV_INT_0;
    REG(CLOCKS)->CLK_SYS_CTRL = (REG(CLOCKS)->CLK_SYS_CTRL & ~(0x7U<<5U)) | (0x0U<<5U);
    REG(CLOCKS)->CLK_SYS_CTRL = (REG(CLOCKS)->CLK_SYS_CTRL & ~0x1U) | 0x1U;
    while ((REG(CLOCKS)->CLK_SYS_SELECTED & (1U<<0x1U)) == 0x0U) { ; }

    // Configure clk_peri = clk_sys (for UART, etc.)

    REG(CLOCKS)->CLK_PERI_CTRL = (0x0U<<5U) | (1U<<0x0BU);

// The USB PLL
// -----------

// Reset the PLL_USB

    REG(RESETS)->RESET |= RESETS_RESET_PLL_USB;
    cmns_wait(10U);
    REG(RESETS)->RESET &= ~RESETS_RESET_PLL_USB;
    while ((REG(RESETS)->RESET_DONE & RESETS_RESET_DONE_PLL_USB) == 0x0U) { ; }

    REG(PLL_USB)->PWR |= (PLL_USB_PWR_PD | PLL_USB_PWR_VCOPD | PLL_USB_PWR_POSTDIVPD);

// Configure PLL_USB for 48-MHz
// FVCO min..max, 750-MHz..1600-MHz
// For f(ck in) = 12-MHz (XOSC)
// f(ref) = f(ck in) / REFDIV                   REFDIV = 1                  ---> f(ref) = 12-MHz
// f(vco) = f(ref) * FBDIV                      FBDIV = 40                  ---> f(vco) = 480-MHz
// f(out) = f(vco) / (POSTDIV1 * POSTDIV2)      POSTDIV1 = 5, POSTDIV2 = 2  ---> f(out) = 48-MHz
//
// !!! f(vco) = 480-MHz is below FVCO min, so KPLL_STATIC_CHECK_FVCO is not applied here

    KPLL_STATIC_CHECKS(USB, KCFG_PLLUSB_REFDIV, KCFG_PLLUSB_FBDIV, KCFG_PLLUSB_POSTDIV1, KCFG_PLLUSB_POSTDIV2);

    REG(PLL_USB)->CS        = (KCFG_PLLUSB_REFDIV * PLL_USB_CS_REFDIV_0);
    REG(PLL_USB)->FBDIV_INT = (KCFG_PLLUSB_FBDIV * PLL_USB_FBDIV_INT_FBDIV_INT_0);

// Turn on the VCO

    REG(PLL_USB)->PWR &= ~(PLL_USB_PWR_PD | PLL_USB_PWR_VCOPD);
    while ((REG(PLL_USB)->CS & PLL_USB_CS_LOCK) == 0U) { ; }

    REG(PLL_USB)->PRIM = (KCFG_PLLUSB_POSTDIV1 * PLL_USB_PRIM_POSTDIV1_0) | (KCFG_PLLUSB_POSTDIV2 * PLL_USB_PRIM_POSTDIV2_0);
    REG(PLL_USB)->PWR &= ~PLL_USB_PWR_POSTDIVPD;

// Switch the clk_usb on the PLL_USB (via SRC/AUXSRC)

    REG(CLOCKS)->CLK_USB_DIV  = 1U * CLOCKS_CLK_USB_DIV_INT_0;
    REG(CLOCKS)->CLK_USB_CTRL = (REG(CLOCKS)->CLK_USB_CTRL & ~(0x7U<<5U)) | (0x0U<<5U);
    REG(CLOCKS)->CLK_USB_CTRL = (REG(CLOCKS)->CLK_USB_CTRL | CLOCKS_CLK_USB_CTRL_ENABLE);

// The timer clocks
// ----------------

// Timer 0 clocked to 1-MHz

    REG(TICKS)->TIMER0_CTRL   = TICKS_TIMER0_CTRL_ENABLE;
    REG(TICKS)->TIMER0_CYCLES = KCRYSTAL / KFREQUENCY_TIM;
    REG(TIMER0)->SOURCE       = 0U;

// Timer 1 clocked to 1-MHz

    REG(TICKS)->TIMER1_CTRL   = TICKS_TIMER1_CTRL_ENABLE;
    REG(TICKS)->TIMER1_CYCLES = KCRYSTAL / KFREQUENCY_TIM;
    REG(TIMER1)->SOURCE       = 0U;
}

/*
 * \brief local_USB_Configuration
 *
 * - Release the USB controller from reset and enable the PHY
 *
 */
static  void    local_USB_Configuration(void) {

    REG(RESETS)->RESET &= ~RESETS_RESET_USBCTRL;
    while ((REG(RESETS)->RESET_DONE & RESETS_RESET_DONE_USBCTRL) == 0x0U) { ; }

    REG(USB)->MAIN_CTRL &= ~USB_MAIN_CTRL_PHY_ISO;
    REG(USB)->MAIN_CTRL |= USB_MAIN_CTRL_CONTROLLER_EN;
}

/*
 * \brief init_launchCore_1
 *
 * - Launch the core 1 using the RP2350 SIO FIFO mailbox protocol
 * - Sends {0, 0, 1, vtor, sp, pc} sequence and waits for echoes
 *
 */
void    init_launchCore_1(void (*entry)(void)) {
            uint32_t    i, cmd, echo;
    const   uint32_t    vtor   = (uint32_t)(uintptr_t)first_handle_trap;
    const   uint32_t    sptr   = (uint32_t)(uintptr_t)linker_topStackFirst_C1;
    const   uint32_t    pc     = (uint32_t)(uintptr_t)entry;
    const   uint32_t    seq[6] = { 0U, 0U, 1U, vtor, sptr, pc };

    i = 0U;
    do {
        cmd = seq[i];

// Before each 0 : empty RX + SEV

        if (cmd == 0U) { local_emptyRxFifo(); sev(); }

// Send and waiting for the echo

        local_writeRTxFifo(cmd);
        fence();

        echo = local_readRxFifo();
        i = (echo == cmd) ? (i + 1U) : 0U;
    } while (i < 6U);
}

/*
 * \brief local_emptyRxFifo
 *
 * - Empty the Rx SIO fifo
 *
 */
static  void    local_emptyRxFifo(void) {
    uint8_t     i;

    for (i = 0U; i < 8U; i++) {
        if ((REG(SIO)->FIFO_ST & SIO_FIFO_ST_VLD) != 0U) {
            (void)REG(SIO)->FIFO_RD;
        }
        else { break; }
    }
}

/*
 * \brief local_writeRTxFifo
 *
 * - Send a word to the Tx SIO fifo
 *
 */
static  void    local_writeRTxFifo(uint32_t data) {

// Waiting for a room in the Tx fifo, and write
// Wake-up the core 1

    while ((REG(SIO)->FIFO_ST & SIO_FIFO_ST_RDY) == 0U) { ; }
    REG(SIO)->FIFO_WR = data;
    sev();
}

/*
 * \brief local_readRxFifo
 *
 * - Read a word from the Rx SIO fifo
 *
 */
static  uint32_t    local_readRxFifo(void) {

// Waiting for data in the Rx fifo, and read

    while ((REG(SIO)->FIFO_ST & SIO_FIFO_ST_VLD) == 0U) { ; }
    return (REG(SIO)->FIFO_RD);
}

/*
 * init_C0.c
 * Pico2_rp2350_rv32 – Core-0 GPIO and pad initialisation.
 */

/*
 * \brief init_C0_init
 *
 * - Release IO_BANK0 and PADS_BANK0 from reset
 * - Configure GPIO pins for the system and user LEDs
 * - Mux GPIO16/17 to UART0 TX/RX (core 0 serial console)
 * - Mux GPIO4/5   to UART1 TX/RX (core 1 serial console)
 *
 * \note This function does not return a value (None).
 *
 */
void    init_C0_init(void) {

    // Release IO_BANK0 and PADS_BANK0 from reset

    REG(RESETS)->RESET &= ~(RESETS_RESET_IO_BANK0 | RESETS_RESET_PADS_BANK0);
    while ((REG(RESETS)->RESET_DONE & (RESETS_RESET_IO_BANK0 | RESETS_RESET_PADS_BANK0)) !=
           (RESETS_RESET_IO_BANK0 | RESETS_RESET_PADS_BANK0)) { ; }

// LED outputs — clear ISO bit, set to SIO function, enable output

    REG(PADS_BANK0)->GPIO11 &= ~PADS_BANK0_GPIO11_ISO;
    REG(PADS_BANK0)->GPIO12 &= ~PADS_BANK0_GPIO12_ISO;
    REG(PADS_BANK0)->GPIO13 &= ~PADS_BANK0_GPIO13_ISO;
    REG(PADS_BANK0)->GPIO25 &= ~PADS_BANK0_GPIO25_ISO;

    REG(IO_BANK0)->GPIO11_CTRL = IO_BANK0_GPIO11_CTRL_FUNCSEL_SIOB_PROC_11;
    REG(IO_BANK0)->GPIO12_CTRL = IO_BANK0_GPIO12_CTRL_FUNCSEL_SIOB_PROC_12;
    REG(IO_BANK0)->GPIO13_CTRL = IO_BANK0_GPIO13_CTRL_FUNCSEL_SIOB_PROC_13;
    REG(IO_BANK0)->GPIO25_CTRL = IO_BANK0_GPIO25_CTRL_FUNCSEL_SIOB_PROC_25;

    REG(SIO)->GPIO_OE_SET = (1U << BLED_s) | (1U << BLED_0) | (1U << BLED_1) | (1U << BLED_2);

// UART0: GPIO16 (TX) output, GPIO17 (RX) input with Schmitt trigger

    REG(PADS_BANK0)->GPIO16    = PADS_BANK0_GPIO16_SCHMITT;
    REG(PADS_BANK0)->GPIO17    = PADS_BANK0_GPIO17_IE | PADS_BANK0_GPIO17_SCHMITT;
    REG(IO_BANK0)->GPIO16_CTRL = IO_BANK0_GPIO16_CTRL_FUNCSEL_UART0_TX;
    REG(IO_BANK0)->GPIO17_CTRL = IO_BANK0_GPIO17_CTRL_FUNCSEL_UART0_RX;

// UART1: GPIO4 (TX) output, GPIO5 (RX) input with Schmitt trigger

    REG(PADS_BANK0)->GPIO4    = PADS_BANK0_GPIO4_SCHMITT;
    REG(PADS_BANK0)->GPIO5    = PADS_BANK0_GPIO5_IE | PADS_BANK0_GPIO5_SCHMITT;
    REG(IO_BANK0)->GPIO4_CTRL = IO_BANK0_GPIO4_CTRL_FUNCSEL_UART1_TX;
    REG(IO_BANK0)->GPIO5_CTRL = IO_BANK0_GPIO5_CTRL_FUNCSEL_UART1_RX;
}

/*
 * \brief init_C1_init
 *
 * - Pico2_rp2350_rv32 – Core-1 specific initialisation and entry point.
 * - Enable machine interrupts so Core 1 can receive ecalls and timer events.
 *
 */
static  void    init_C1_init(void) {

// Heap-init race guard. memo.c's local_init() runs the heap-descriptor
// initialisation only on KCORE_0 and *outside* its own cross-core spinlock,
// so on RV32 (where Core 1 boots roughly in parallel with Core 0) Core 1's
// first memo_malloc can walk an uninitialised or partially-initialised
// first heap block. The ARM Pico2 port doesn't hit this because its
// Core 1 bootrom release is much slower than Hazard3's.
//
// Spin until Core 0 has executed local_init(): vMemo_heapInfo.oNbBlocks is
// 0 in BSS at reset and gets set to 1 as part of the heap-init sequence.
// This happens when Core 0's launcher creates the first KID_FAM_PROCESSES
// process via PROCESS_STACKMALLOC.

    while (vMemo_heapInfo.oNbBlocks == 0U) {
        __asm volatile ("nop");
    }
    __asm volatile ("fence r,r" ::: "memory");

#ifdef PRIVILEGED_USER_S
    local_PMP_Configuration();      // core 1 PMP (per-hart)
#endif

    INTERRUPTION_ON_HARD;
}

/*
 * \brief main_C1
 *
 * - Core 1 entry point (strong override of the weak symbol in first-riscv.c).
 * - Called from Reset_C1_Handler after gp, mtvec, and sp are set up.
 * - Mirrors core 0's tail of crt0(): per-core exception-vector init, then
 *   into boot() which installs the per-core idle daemon and launcher
 *   process. The launcher then iterates the module table and creates
 *   any process whose oExecutionCore mask includes core 1 (e.g.,
 *   startUp running its core-1 branch on UART0).
 *
 */
// NOLINTNEXTLINE(misc-use-internal-linkage): called from Reset_C1_Handler in first.c
void    main_C1(void) {
    init_C1_init();
    exce_init();
    init_relocate();
    exit(boot());
}
