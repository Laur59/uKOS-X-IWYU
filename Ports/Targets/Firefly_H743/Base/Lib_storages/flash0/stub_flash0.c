/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    stub for the connection of the "flash0" manager device by qspi device.
 */

#include <stdint.h>

#include "Registers/stm32H7x3_quadspi.h"  // for QUADSPI
#include "Registers/stm32H7x3_rcc.h"
#include "W25Q128J/W25Q128J.h"            // IWYU pragma: keep (for the model_flash_qspi.c_inc)
#include "clockTree.h"                    // for KFREQUENCY_AHB3
#include "kern/temporal.h"

// Connect the physical device to the logical manager
// --------------------------------------------------

#define KQSPI_UNIT                      0U

#define model_flash_qspi_init           stub_flash0_init
#define model_flash_qspi_initialise     stub_flash0_initialise
#define model_flash_qspi_isPresent      stub_flash0_isPresent
#define model_flash_qspi_read           stub_flash0_read
#define model_flash_qspi_write          stub_flash0_write
#define model_flash_qspi_ioctl          stub_flash0_ioctl

#define QSPI                                    QUADSPI
#define KQSPI_SPEED                             50000000U
#define KQSPI_FREQUENCY                         KFREQUENCY_AHB3
#define KQSPI_READ_CHUNK                        1024U

// Model callbacks
// ---------------

/*
 * \brief cb_enable
 *
 * - Enable the qspi
 *
 */
static  void    cb_enable(void) {

    RCC->AHB3ENR |= RCC_AHB3ENR_QSPIEN;
}

/*
 * \brief cb_select
 *
 * - Select the flash x (bank 1 or 2)
 *
 */
static  void    cb_select(void) {

    while ((QSPI->SR & QUADSPI_SR_BUSY) != 0U) { kern_switchFast(); }

    QSPI->CR = (QSPI->CR & (uint32_t)~QUADSPI_CR_FSEL) | (KQSPI_UNIT * QUADSPI_CR_FSEL);
}

#include "model_flash_qspi.c_inc"
