/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    Indirect Exception Vectors for the RP2350 Hazard3 (RV32IMAC).
 *          The "reset" exception is not considered. The indirect table
 *          is reserved in the first.c file.
 */

#pragma once

#define KNB_EXCEPTIONS      16U

// RISC-V mcause exception codes — used as vExce_indExcVectors table indices.
// Cx_IRQn aliases share the same standard code on both harts.

#define InstructionAddressMisaligned_C0_IRQn    0U
#define InstructionAddressMisaligned_C1_IRQn    0U
#define InstructionAccessFault_C0_IRQn          1U
#define InstructionAccessFault_C1_IRQn          1U
#define IllegalInstruction_C0_IRQn              2U
#define IllegalInstruction_C1_IRQn              2U
#define Breakpoint_C0_IRQn                      3U
#define Breakpoint_C1_IRQn                      3U
#define LoadAddressMisaligned_C0_IRQn           4U
#define LoadAddressMisaligned_C1_IRQn           4U
#define LoadAccessFault_C0_IRQn                 5U
#define LoadAccessFault_C1_IRQn                 5U
#define StoreAddressMisaligned_C0_IRQn          6U
#define StoreAddressMisaligned_C1_IRQn          6U
#define StoreAccessFault_C0_IRQn                7U
#define StoreAccessFault_C1_IRQn                7U
#define ECallUser_C0_IRQn                       8U
#define ECallUser_C1_IRQn                       8U
// 9  = ECallSupervisor — no S-mode on Hazard3; unreachable
// 10 = reserved
#define ECallMachine_C0_IRQn                    11U
#define ECallMachine_C1_IRQn                    11U
#define InstructionPageFault_C0_IRQn            12U
#define InstructionPageFault_C1_IRQn            12U
#define LoadPageFault_C0_IRQn                   13U
#define LoadPageFault_C1_IRQn                   13U
// 14 = reserved
#define StorePageFault_C0_IRQn                  15U     // > KNB_EXCEPTIONS; unreachable (no MMU on Hazard3)
#define StorePageFault_C1_IRQn                  15U

// Machine Software (mip.MSIP bit 3) and Timer (mip.MTIP bit 7) interrupt indices
#define MSIP_C0_IRQn                            3U
#define MSIP_C1_IRQn                            3U
#define MTIP_C0_IRQn                            7U
#define MTIP_C1_IRQn                            7U

typedef enum IRQn {

// SOC Specific Interrupt Numbers

    TIMER0_IRQ_0_IRQn       = 0,    //
    TIMER0_IRQ_1_IRQn       = 1,    //
    TIMER0_IRQ_2_IRQn       = 2,    //
    TIMER0_IRQ_3_IRQn       = 3,    //
    TIMER1_IRQ_0_IRQn       = 4,    //
    TIMER1_IRQ_1_IRQn       = 5,    //
    TIMER1_IRQ_2_IRQn       = 6,    //
    TIMER1_IRQ_3_IRQn       = 7,    //
    PWM_IRQ_WRAP_0_IRQn     = 8,    //
    PWM_IRQ_WRAP_1_IRQn     = 9,    //
    DMA_IRQ_0_IRQn          = 10,   //
    DMA_IRQ_1_IRQn          = 11,   //
    DMA_IRQ_2_IRQn          = 12,   //
    DMA_IRQ_3_IRQn          = 13,   //
    USBCTRL_IRQ_IRQn        = 14,   //
    PIO0_IRQ_0_IRQn         = 15,   //
    PIO0_IRQ_1_IRQn         = 16,   //
    PIO1_IRQ_0_IRQn         = 17,   //
    PIO1_IRQ_1_IRQn         = 18,   //
    PIO2_IRQ_0_IRQn         = 19,   //
    PIO2_IRQ_1_IRQn         = 20,   //
    IO_IRQ_BANK0_IRQn       = 21,   //
    IO_IRQ_BANK0_NS_IRQn    = 22,   //
    IO_IRQ_QSPI_IRQn        = 23,   //
    IO_IRQ_QSPI_NS_IRQn     = 24,   //
    SIO_IRQ_FIFO_IRQn       = 25,   //
    SIO_IRQ_BELL_IRQn       = 26,   //
    SIO_IRQ_FIFO_NS_IRQn    = 27,   //
    SIO_IRQ_BELL_NS_IRQn    = 28,   //
    SIO_IRQ_MTIMECMP_IRQn   = 29,   //
    CLOCKS_IRQ_IRQn         = 30,   //
    SPI0_IRQ_IRQn           = 31,   //
    SPI1_IRQ_IRQn           = 32,   //
    UART0_IRQ_IRQn          = 33,   //
    UART1_IRQ_IRQn          = 34,   //
    ADC_IRQ_FIFO_IRQn       = 35,   //
    I2C0_IRQ_IRQn           = 36,   //
    I2C1_IRQ_IRQn           = 37,   //
    OTP_IRQ_IRQn            = 38,   //
    TRNG_IRQ_IRQn           = 39,   //
    PLL_SYS_IRQ_IRQn        = 42,   //
    PLL_USB_IRQ_IRQn        = 43,   //
    POWMAN_IRQ_POW_IRQn     = 44,   //
    POWMAN_IRQ_TIMER_IRQn   = 45,   //
} IRQn_Type;

#define KNB_INTERRUPTIONS   46U

// SOC Specific Interrupt Numbers

// For the core 0
// --------------

#define TIMER0_IRQ_0_C0_IRQn        TIMER0_IRQ_0_IRQn
#define TIMER0_IRQ_1_C0_IRQn        TIMER0_IRQ_1_IRQn
#define TIMER0_IRQ_2_C0_IRQn        TIMER0_IRQ_2_IRQn
#define TIMER0_IRQ_3_C0_IRQn        TIMER0_IRQ_3_IRQn
#define TIMER1_IRQ_0_C0_IRQn        TIMER1_IRQ_0_IRQn
#define TIMER1_IRQ_1_C0_IRQn        TIMER1_IRQ_1_IRQn
#define TIMER1_IRQ_2_C0_IRQn        TIMER1_IRQ_2_IRQn
#define TIMER1_IRQ_3_C0_IRQn        TIMER1_IRQ_3_IRQn
#define PWM_IRQ_WRAP_0_C0_IRQn      PWM_IRQ_WRAP_0_IRQn
#define PWM_IRQ_WRAP_1_C0_IRQn      PWM_IRQ_WRAP_1_IRQn
#define DMA_IRQ_0_C0_IRQn           DMA_IRQ_0_IRQn
#define DMA_IRQ_1_C0_IRQn           DMA_IRQ_1_IRQn
#define DMA_IRQ_2_C0_IRQn           DMA_IRQ_2_IRQn
#define DMA_IRQ_3_C0_IRQn           DMA_IRQ_3_IRQn
#define USBCTRL_IRQ_C0_IRQn         USBCTRL_IRQ_IRQn
#define PIO0_IRQ_0_C0_IRQn          PIO0_IRQ_0_IRQn
#define PIO0_IRQ_1_C0_IRQn          PIO0_IRQ_1_IRQn
#define PIO1_IRQ_0_C0_IRQn          PIO1_IRQ_0_IRQn
#define PIO1_IRQ_1_C0_IRQn          PIO1_IRQ_1_IRQn
#define PIO2_IRQ_0_C0_IRQn          PIO2_IRQ_0_IRQn
#define PIO2_IRQ_1_C0_IRQn          PIO2_IRQ_1_IRQn
#define IO_IRQ_BANK0_C0_IRQn        IO_IRQ_BANK0_IRQn
#define IO_IRQ_BANK0_NS_C0_IRQn     IO_IRQ_BANK0_NS_IRQn
#define IO_IRQ_QSPI_C0_IRQn         IO_IRQ_QSPI_IRQn
#define IO_IRQ_QSPI_NS_C0_IRQn      IO_IRQ_QSPI_NS_IRQn
#define SIO_IRQ_FIFO_C0_IRQn        SIO_IRQ_FIFO_IRQn
#define SIO_IRQ_BELL_C0_IRQn        SIO_IRQ_BELL_IRQn
#define SIO_IRQ_FIFO_NS_C0_IRQn     SIO_IRQ_FIFO_NS_IRQn
#define SIO_IRQ_BELL_NS_C0_IRQn     SIO_IRQ_BELL_NS_IRQn
#define SIO_IRQ_MTIMECMP_C0_IRQn    SIO_IRQ_MTIMECMP_IRQn
#define CLOCKS_IRQ_C0_IRQn          CLOCKS_IRQ_IRQn
#define SPI0_IRQ_C0_IRQn            SPI0_IRQ_IRQn
#define SPI1_IRQ_C0_IRQn            SPI1_IRQ_IRQn
#define UART0_IRQ_C0_IRQn           UART0_IRQ_IRQn
#define UART1_IRQ_C0_IRQn           UART1_IRQ_IRQn
#define ADC_IRQ_FIFO_C0_IRQn        ADC_IRQ_FIFO_IRQn
#define I2C0_IRQ_C0_IRQn            I2C0_IRQ_IRQn
#define I2C1_IRQ_C0_IRQn            I2C1_IRQ_IRQn
#define OTP_IRQ_C0_IRQn             OTP_IRQ_IRQn
#define TRNG_IRQ_C0_IRQn            TRNG_IRQ_IRQn
#define PLL_SYS_IRQ_C0_IRQn         PLL_SYS_IRQ_IRQn
#define PLL_USB_IRQ_C0_IRQn         PLL_USB_IRQ_IRQn
#define POWMAN_IRQ_POW_C0_IRQn      POWMAN_IRQ_POW_IRQn
#define POWMAN_IRQ_TIMER_C0_IRQn    POWMAN_IRQ_TIMER_IRQn

// For the core 1
// --------------

#define TIMER0_IRQ_0_C1_IRQn        TIMER0_IRQ_0_IRQn
#define TIMER0_IRQ_1_C1_IRQn        TIMER0_IRQ_1_IRQn
#define TIMER0_IRQ_2_C1_IRQn        TIMER0_IRQ_2_IRQn
#define TIMER0_IRQ_3_C1_IRQn        TIMER0_IRQ_3_IRQn
#define TIMER1_IRQ_0_C1_IRQn        TIMER1_IRQ_0_IRQn
#define TIMER1_IRQ_1_C1_IRQn        TIMER1_IRQ_1_IRQn
#define TIMER1_IRQ_2_C1_IRQn        TIMER1_IRQ_2_IRQn
#define TIMER1_IRQ_3_C1_IRQn        TIMER1_IRQ_3_IRQn
#define PWM_IRQ_WRAP_0_C1_IRQn      PWM_IRQ_WRAP_0_IRQn
#define PWM_IRQ_WRAP_1_C1_IRQn      PWM_IRQ_WRAP_1_IRQn
#define DMA_IRQ_0_C1_IRQn           DMA_IRQ_0_IRQn
#define DMA_IRQ_1_C1_IRQn           DMA_IRQ_1_IRQn
#define DMA_IRQ_2_C1_IRQn           DMA_IRQ_2_IRQn
#define DMA_IRQ_3_C1_IRQn           DMA_IRQ_3_IRQn
#define USBCTRL_IRQ_C1_IRQn         USBCTRL_IRQ_IRQn
#define PIO0_IRQ_0_C1_IRQn          PIO0_IRQ_0_IRQn
#define PIO0_IRQ_1_C1_IRQn          PIO0_IRQ_1_IRQn
#define PIO1_IRQ_0_C1_IRQn          PIO1_IRQ_0_IRQn
#define PIO1_IRQ_1_C1_IRQn          PIO1_IRQ_1_IRQn
#define PIO2_IRQ_0_C1_IRQn          PIO2_IRQ_0_IRQn
#define PIO2_IRQ_1_C1_IRQn          PIO2_IRQ_1_IRQn
#define IO_IRQ_BANK0_C1_IRQn        IO_IRQ_BANK0_IRQn
#define IO_IRQ_BANK0_NS_C1_IRQn     IO_IRQ_BANK0_NS_IRQn
#define IO_IRQ_QSPI_C1_IRQn         IO_IRQ_QSPI_IRQn
#define IO_IRQ_QSPI_NS_C1_IRQn      IO_IRQ_QSPI_NS_IRQn
#define SIO_IRQ_FIFO_C1_IRQn        SIO_IRQ_FIFO_IRQn
#define SIO_IRQ_BELL_C1_IRQn        SIO_IRQ_BELL_IRQn
#define SIO_IRQ_FIFO_NS_C1_IRQn     SIO_IRQ_FIFO_NS_IRQn
#define SIO_IRQ_BELL_NS_C1_IRQn     SIO_IRQ_BELL_NS_IRQn
#define SIO_IRQ_MTIMECMP_C1_IRQn    SIO_IRQ_MTIMECMP_IRQn
#define CLOCKS_IRQ_C1_IRQn          CLOCKS_IRQ_IRQn
#define SPI0_IRQ_C1_IRQn            SPI0_IRQ_IRQn
#define SPI1_IRQ_C1_IRQn            SPI1_IRQ_IRQn
#define UART0_IRQ_C1_IRQn           UART0_IRQ_IRQn
#define UART1_IRQ_C1_IRQn           UART1_IRQ_IRQn
#define ADC_IRQ_FIFO_C1_IRQn        ADC_IRQ_FIFO_IRQn
#define I2C0_IRQ_C1_IRQn            I2C0_IRQ_IRQn
#define I2C1_IRQ_C1_IRQn            I2C1_IRQ_IRQn
#define OTP_IRQ_C1_IRQn             OTP_IRQ_IRQn
#define TRNG_IRQ_C1_IRQn            TRNG_IRQ_IRQn
#define PLL_SYS_IRQ_C1_IRQn         PLL_SYS_IRQ_IRQn
#define PLL_USB_IRQ_C1_IRQn         PLL_USB_IRQ_IRQn
#define POWMAN_IRQ_POW_C1_IRQn      POWMAN_IRQ_POW_IRQn
#define POWMAN_IRQ_TIMER_C1_IRQn    POWMAN_IRQ_TIMER_IRQn
