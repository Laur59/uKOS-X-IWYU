/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Board mapping.
 */

#pragma once

#ifndef Pico2_rp2350_rv32_S
#define Pico2_rp2350_rv32_S
#endif

#include "macros_core.h"

// GPIO settings
// -------------

#define LED_SYSTEM_ON       (REG(SIO)->GPIO_OUT_SET = (1U<<BLED_s))      //
#define LED_SYSTEM_OFF      (REG(SIO)->GPIO_OUT_CLR = (1U<<BLED_s))      //
#define LED_SYSTEM_TOGGLE   (REG(SIO)->GPIO_OUT_XOR = (1U<<BLED_s))      // Led macros

#define LED_YELLOW_ON       (REG(SIO)->GPIO_OUT_SET = (1U<<BLED_0))      //
#define LED_YELLOW_OFF      (REG(SIO)->GPIO_OUT_CLR = (1U<<BLED_0))      //
#define LED_YELLOW_TOGGLE   (REG(SIO)->GPIO_OUT_XOR = (1U<<BLED_0))      // Led macros

#define LED_GREEN_ON        (REG(SIO)->GPIO_OUT_SET = (1U<<BLED_1))      //
#define LED_GREEN_OFF       (REG(SIO)->GPIO_OUT_CLR = (1U<<BLED_1))      //
#define LED_GREEN_TOGGLE    (REG(SIO)->GPIO_OUT_XOR = (1U<<BLED_1))      // Led macros

#define LED_RED_ON          (REG(SIO)->GPIO_OUT_SET = (1U<<BLED_2))      //
#define LED_RED_OFF         (REG(SIO)->GPIO_OUT_CLR = (1U<<BLED_2))      //
#define LED_RED_TOGGLE      (REG(SIO)->GPIO_OUT_XOR = (1U<<BLED_2))      // Led macros

#define KNB_LED             4U                                          // Number of LEDs

// GPIO pin assignments

#define BLED_s              25U                                         // GPIO25, LED system
#define BLED_0              11U                                         // GPIO11, LED yellow
#define BLED_1              12U                                         // GPIO12, LED green
#define BLED_2              13U                                         // GPIO13, LED red

#define BSW_0               21U                                         // GPIO21, SW1
