/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    stub for the connection of the "sdcard" manager with the SDMMC1 device.
 */

#include    "sdcard/sdcard.h"

#include    <stdint.h>

#include    "board.h"
#include    "clockTree.h"
#include    "macros_core.h"
#include    "soc_reg.h"

#define WITH_SD_INSERTED_S

// Connect the physical device to the logical manager
// --------------------------------------------------

#define SDMMC                       REG(SDMMC2)
#define SDMMC_FREQUENCY             KFREQUENCY_HCL

#define model_sdcard_init           stub_sdcard_init
#define model_sdcard_initialise     stub_sdcard_initialise
#define model_sdcard_isPresent      stub_sdcard_isPresent
#define model_sdcard_read           stub_sdcard_read
#define model_sdcard_write          stub_sdcard_write
#define model_sdcard_ioctl          stub_sdcard_ioctl

enum : uint8_t {
        KSDCARD_INIT = 0U,
};

// Model callbacks
// ---------------

/*
 * \brief cb_isPresent
 *
 * - Verify if the sdcard is inserted
 *
 */
static bool cb_isPresent(void) {

    return ((REG(GPION)->IDR & (1U<<BSDCARD_INSERTED)) == 0U);
}

/*
 * \brief cb_control
 *
 * - Control of the SDMMC interface
 *   - Initialise
 *
 */
static void cb_control([[maybe_unused]] uint8_t mode) {

    REG(RCC)->AHB5ENR |= RCC_AHB5ENR_SDMMC2EN;
    (void)REG(RCC)->AHB5ENR;
    STRONG_BARRIER;

    REG(RCC)->AHB5RSTSR = RCC_AHB5RSTSR_SDMMC2RSTS;
    STRONG_BARRIER;

    REG(RCC)->AHB5RSTCR = RCC_AHB5RSTCR_SDMMC2RSTC;
    STRONG_BARRIER;
}

#include    "model_sdcard_SDMMC.c_inc"
