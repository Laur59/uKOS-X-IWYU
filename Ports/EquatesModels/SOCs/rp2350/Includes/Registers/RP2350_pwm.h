/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Generated using the .svd description
 * Goal:    RP2350_pwm equates.
 */

#pragma once

#include <stdint.h>

// PWM address definitions
// -----------------------

typedef struct {
    volatile    uint32_t    CH0_CSR;
    volatile    uint32_t    CH0_DIV;
    volatile    uint32_t    CH0_CTR;
    volatile    uint32_t    CH0_CC;
    volatile    uint32_t    CH0_TOP;
    volatile    uint32_t    CH1_CSR;
    volatile    uint32_t    CH1_DIV;
    volatile    uint32_t    CH1_CTR;
    volatile    uint32_t    CH1_CC;
    volatile    uint32_t    CH1_TOP;
    volatile    uint32_t    CH2_CSR;
    volatile    uint32_t    CH2_DIV;
    volatile    uint32_t    CH2_CTR;
    volatile    uint32_t    CH2_CC;
    volatile    uint32_t    CH2_TOP;
    volatile    uint32_t    CH3_CSR;
    volatile    uint32_t    CH3_DIV;
    volatile    uint32_t    CH3_CTR;
    volatile    uint32_t    CH3_CC;
    volatile    uint32_t    CH3_TOP;
    volatile    uint32_t    CH4_CSR;
    volatile    uint32_t    CH4_DIV;
    volatile    uint32_t    CH4_CTR;
    volatile    uint32_t    CH4_CC;
    volatile    uint32_t    CH4_TOP;
    volatile    uint32_t    CH5_CSR;
    volatile    uint32_t    CH5_DIV;
    volatile    uint32_t    CH5_CTR;
    volatile    uint32_t    CH5_CC;
    volatile    uint32_t    CH5_TOP;
    volatile    uint32_t    CH6_CSR;
    volatile    uint32_t    CH6_DIV;
    volatile    uint32_t    CH6_CTR;
    volatile    uint32_t    CH6_CC;
    volatile    uint32_t    CH6_TOP;
    volatile    uint32_t    CH7_CSR;
    volatile    uint32_t    CH7_DIV;
    volatile    uint32_t    CH7_CTR;
    volatile    uint32_t    CH7_CC;
    volatile    uint32_t    CH7_TOP;
    volatile    uint32_t    CH8_CSR;
    volatile    uint32_t    CH8_DIV;
    volatile    uint32_t    CH8_CTR;
    volatile    uint32_t    CH8_CC;
    volatile    uint32_t    CH8_TOP;
    volatile    uint32_t    CH9_CSR;
    volatile    uint32_t    CH9_DIV;
    volatile    uint32_t    CH9_CTR;
    volatile    uint32_t    CH9_CC;
    volatile    uint32_t    CH9_TOP;
    volatile    uint32_t    CH10_CSR;
    volatile    uint32_t    CH10_DIV;
    volatile    uint32_t    CH10_CTR;
    volatile    uint32_t    CH10_CC;
    volatile    uint32_t    CH10_TOP;
    volatile    uint32_t    CH11_CSR;
    volatile    uint32_t    CH11_DIV;
    volatile    uint32_t    CH11_CTR;
    volatile    uint32_t    CH11_CC;
    volatile    uint32_t    CH11_TOP;
    volatile    uint32_t    EN;
    volatile    uint32_t    INTR;
    volatile    uint32_t    IRQ0_INTE;
    volatile    uint32_t    IRQ0_INTF;
    volatile    uint32_t    IRQ0_INTS;
    volatile    uint32_t    IRQ1_INTE;
    volatile    uint32_t    IRQ1_INTF;
    volatile    uint32_t    IRQ1_INTS;
} PWM_TypeDef;

#ifdef __cplusplus
#define PWM_NS  reinterpret_cast<PWM_TypeDef *>(0x400A8000U)
#define PWM_S   reinterpret_cast<PWM_TypeDef *>(0x400A8000U)

#else
#define PWM_NS  ((PWM_TypeDef *)0x400A8000U)
#define PWM_S   ((PWM_TypeDef *)0x400A8000U)
#endif

// CH0_CSR Configuration

#define PWM_CH0_CSR_EN                  (0x1U<<0U)
#define PWM_CH0_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH0_CSR_A_INV               (0x1U<<2U)
#define PWM_CH0_CSR_B_INV               (0x1U<<3U)
#define PWM_CH0_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH0_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH0_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH0_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH0_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH0_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH0_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH0_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH0_DIV Configuration

#define PWM_CH0_DIV_FRAC                (0xFU<<0U)
#define PWM_CH0_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH0_DIV_INT                 (0xFFU<<4U)
#define PWM_CH0_DIV_INT_0               (0x1U<<4U)

// CH0_CTR Configuration

#define PWM_CH0_CTR_CH0_CTR             (0xFFFFU<<0U)
#define PWM_CH0_CTR_CH0_CTR_0           (0x1U<<0U)

// CH0_CC Configuration

#define PWM_CH0_CC_A                    (0xFFFFU<<0U)
#define PWM_CH0_CC_A_0                  (0x1U<<0U)
#define PWM_CH0_CC_B                    (0xFFFFU<<16U)
#define PWM_CH0_CC_B_0                  (0x1U<<16U)

// CH0_TOP Configuration

#define PWM_CH0_TOP_CH0_TOP             (0xFFFFU<<0U)
#define PWM_CH0_TOP_CH0_TOP_0           (0x1U<<0U)

// CH1_CSR Configuration

#define PWM_CH1_CSR_EN                  (0x1U<<0U)
#define PWM_CH1_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH1_CSR_A_INV               (0x1U<<2U)
#define PWM_CH1_CSR_B_INV               (0x1U<<3U)
#define PWM_CH1_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH1_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH1_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH1_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH1_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH1_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH1_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH1_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH1_DIV Configuration

#define PWM_CH1_DIV_FRAC                (0xFU<<0U)
#define PWM_CH1_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH1_DIV_INT                 (0xFFU<<4U)
#define PWM_CH1_DIV_INT_0               (0x1U<<4U)

// CH1_CTR Configuration

#define PWM_CH1_CTR_CH1_CTR             (0xFFFFU<<0U)
#define PWM_CH1_CTR_CH1_CTR_0           (0x1U<<0U)

// CH1_CC Configuration

#define PWM_CH1_CC_A                    (0xFFFFU<<0U)
#define PWM_CH1_CC_A_0                  (0x1U<<0U)
#define PWM_CH1_CC_B                    (0xFFFFU<<16U)
#define PWM_CH1_CC_B_0                  (0x1U<<16U)

// CH1_TOP Configuration

#define PWM_CH1_TOP_CH1_TOP             (0xFFFFU<<0U)
#define PWM_CH1_TOP_CH1_TOP_0           (0x1U<<0U)

// CH2_CSR Configuration

#define PWM_CH2_CSR_EN                  (0x1U<<0U)
#define PWM_CH2_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH2_CSR_A_INV               (0x1U<<2U)
#define PWM_CH2_CSR_B_INV               (0x1U<<3U)
#define PWM_CH2_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH2_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH2_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH2_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH2_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH2_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH2_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH2_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH2_DIV Configuration

#define PWM_CH2_DIV_FRAC                (0xFU<<0U)
#define PWM_CH2_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH2_DIV_INT                 (0xFFU<<4U)
#define PWM_CH2_DIV_INT_0               (0x1U<<4U)

// CH2_CTR Configuration

#define PWM_CH2_CTR_CH2_CTR             (0xFFFFU<<0U)
#define PWM_CH2_CTR_CH2_CTR_0           (0x1U<<0U)

// CH2_CC Configuration

#define PWM_CH2_CC_A                    (0xFFFFU<<0U)
#define PWM_CH2_CC_A_0                  (0x1U<<0U)
#define PWM_CH2_CC_B                    (0xFFFFU<<16U)
#define PWM_CH2_CC_B_0                  (0x1U<<16U)

// CH2_TOP Configuration

#define PWM_CH2_TOP_CH2_TOP             (0xFFFFU<<0U)
#define PWM_CH2_TOP_CH2_TOP_0           (0x1U<<0U)

// CH3_CSR Configuration

#define PWM_CH3_CSR_EN                  (0x1U<<0U)
#define PWM_CH3_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH3_CSR_A_INV               (0x1U<<2U)
#define PWM_CH3_CSR_B_INV               (0x1U<<3U)
#define PWM_CH3_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH3_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH3_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH3_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH3_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH3_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH3_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH3_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH3_DIV Configuration

#define PWM_CH3_DIV_FRAC                (0xFU<<0U)
#define PWM_CH3_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH3_DIV_INT                 (0xFFU<<4U)
#define PWM_CH3_DIV_INT_0               (0x1U<<4U)

// CH3_CTR Configuration

#define PWM_CH3_CTR_CH3_CTR             (0xFFFFU<<0U)
#define PWM_CH3_CTR_CH3_CTR_0           (0x1U<<0U)

// CH3_CC Configuration

#define PWM_CH3_CC_A                    (0xFFFFU<<0U)
#define PWM_CH3_CC_A_0                  (0x1U<<0U)
#define PWM_CH3_CC_B                    (0xFFFFU<<16U)
#define PWM_CH3_CC_B_0                  (0x1U<<16U)

// CH3_TOP Configuration

#define PWM_CH3_TOP_CH3_TOP             (0xFFFFU<<0U)
#define PWM_CH3_TOP_CH3_TOP_0           (0x1U<<0U)

// CH4_CSR Configuration

#define PWM_CH4_CSR_EN                  (0x1U<<0U)
#define PWM_CH4_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH4_CSR_A_INV               (0x1U<<2U)
#define PWM_CH4_CSR_B_INV               (0x1U<<3U)
#define PWM_CH4_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH4_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH4_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH4_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH4_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH4_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH4_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH4_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH4_DIV Configuration

#define PWM_CH4_DIV_FRAC                (0xFU<<0U)
#define PWM_CH4_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH4_DIV_INT                 (0xFFU<<4U)
#define PWM_CH4_DIV_INT_0               (0x1U<<4U)

// CH4_CTR Configuration

#define PWM_CH4_CTR_CH4_CTR             (0xFFFFU<<0U)
#define PWM_CH4_CTR_CH4_CTR_0           (0x1U<<0U)

// CH4_CC Configuration

#define PWM_CH4_CC_A                    (0xFFFFU<<0U)
#define PWM_CH4_CC_A_0                  (0x1U<<0U)
#define PWM_CH4_CC_B                    (0xFFFFU<<16U)
#define PWM_CH4_CC_B_0                  (0x1U<<16U)

// CH4_TOP Configuration

#define PWM_CH4_TOP_CH4_TOP             (0xFFFFU<<0U)
#define PWM_CH4_TOP_CH4_TOP_0           (0x1U<<0U)

// CH5_CSR Configuration

#define PWM_CH5_CSR_EN                  (0x1U<<0U)
#define PWM_CH5_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH5_CSR_A_INV               (0x1U<<2U)
#define PWM_CH5_CSR_B_INV               (0x1U<<3U)
#define PWM_CH5_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH5_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH5_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH5_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH5_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH5_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH5_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH5_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH5_DIV Configuration

#define PWM_CH5_DIV_FRAC                (0xFU<<0U)
#define PWM_CH5_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH5_DIV_INT                 (0xFFU<<4U)
#define PWM_CH5_DIV_INT_0               (0x1U<<4U)

// CH5_CTR Configuration

#define PWM_CH5_CTR_CH5_CTR             (0xFFFFU<<0U)
#define PWM_CH5_CTR_CH5_CTR_0           (0x1U<<0U)

// CH5_CC Configuration

#define PWM_CH5_CC_A                    (0xFFFFU<<0U)
#define PWM_CH5_CC_A_0                  (0x1U<<0U)
#define PWM_CH5_CC_B                    (0xFFFFU<<16U)
#define PWM_CH5_CC_B_0                  (0x1U<<16U)

// CH5_TOP Configuration

#define PWM_CH5_TOP_CH5_TOP             (0xFFFFU<<0U)
#define PWM_CH5_TOP_CH5_TOP_0           (0x1U<<0U)

// CH6_CSR Configuration

#define PWM_CH6_CSR_EN                  (0x1U<<0U)
#define PWM_CH6_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH6_CSR_A_INV               (0x1U<<2U)
#define PWM_CH6_CSR_B_INV               (0x1U<<3U)
#define PWM_CH6_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH6_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH6_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH6_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH6_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH6_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH6_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH6_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH6_DIV Configuration

#define PWM_CH6_DIV_FRAC                (0xFU<<0U)
#define PWM_CH6_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH6_DIV_INT                 (0xFFU<<4U)
#define PWM_CH6_DIV_INT_0               (0x1U<<4U)

// CH6_CTR Configuration

#define PWM_CH6_CTR_CH6_CTR             (0xFFFFU<<0U)
#define PWM_CH6_CTR_CH6_CTR_0           (0x1U<<0U)

// CH6_CC Configuration

#define PWM_CH6_CC_A                    (0xFFFFU<<0U)
#define PWM_CH6_CC_A_0                  (0x1U<<0U)
#define PWM_CH6_CC_B                    (0xFFFFU<<16U)
#define PWM_CH6_CC_B_0                  (0x1U<<16U)

// CH6_TOP Configuration

#define PWM_CH6_TOP_CH6_TOP             (0xFFFFU<<0U)
#define PWM_CH6_TOP_CH6_TOP_0           (0x1U<<0U)

// CH7_CSR Configuration

#define PWM_CH7_CSR_EN                  (0x1U<<0U)
#define PWM_CH7_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH7_CSR_A_INV               (0x1U<<2U)
#define PWM_CH7_CSR_B_INV               (0x1U<<3U)
#define PWM_CH7_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH7_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH7_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH7_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH7_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH7_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH7_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH7_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH7_DIV Configuration

#define PWM_CH7_DIV_FRAC                (0xFU<<0U)
#define PWM_CH7_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH7_DIV_INT                 (0xFFU<<4U)
#define PWM_CH7_DIV_INT_0               (0x1U<<4U)

// CH7_CTR Configuration

#define PWM_CH7_CTR_CH7_CTR             (0xFFFFU<<0U)
#define PWM_CH7_CTR_CH7_CTR_0           (0x1U<<0U)

// CH7_CC Configuration

#define PWM_CH7_CC_A                    (0xFFFFU<<0U)
#define PWM_CH7_CC_A_0                  (0x1U<<0U)
#define PWM_CH7_CC_B                    (0xFFFFU<<16U)
#define PWM_CH7_CC_B_0                  (0x1U<<16U)

// CH7_TOP Configuration

#define PWM_CH7_TOP_CH7_TOP             (0xFFFFU<<0U)
#define PWM_CH7_TOP_CH7_TOP_0           (0x1U<<0U)

// CH8_CSR Configuration

#define PWM_CH8_CSR_EN                  (0x1U<<0U)
#define PWM_CH8_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH8_CSR_A_INV               (0x1U<<2U)
#define PWM_CH8_CSR_B_INV               (0x1U<<3U)
#define PWM_CH8_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH8_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH8_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH8_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH8_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH8_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH8_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH8_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH8_DIV Configuration

#define PWM_CH8_DIV_FRAC                (0xFU<<0U)
#define PWM_CH8_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH8_DIV_INT                 (0xFFU<<4U)
#define PWM_CH8_DIV_INT_0               (0x1U<<4U)

// CH8_CTR Configuration

#define PWM_CH8_CTR_CH8_CTR             (0xFFFFU<<0U)
#define PWM_CH8_CTR_CH8_CTR_0           (0x1U<<0U)

// CH8_CC Configuration

#define PWM_CH8_CC_A                    (0xFFFFU<<0U)
#define PWM_CH8_CC_A_0                  (0x1U<<0U)
#define PWM_CH8_CC_B                    (0xFFFFU<<16U)
#define PWM_CH8_CC_B_0                  (0x1U<<16U)

// CH8_TOP Configuration

#define PWM_CH8_TOP_CH8_TOP             (0xFFFFU<<0U)
#define PWM_CH8_TOP_CH8_TOP_0           (0x1U<<0U)

// CH9_CSR Configuration

#define PWM_CH9_CSR_EN                  (0x1U<<0U)
#define PWM_CH9_CSR_PH_CORRECT          (0x1U<<1U)
#define PWM_CH9_CSR_A_INV               (0x1U<<2U)
#define PWM_CH9_CSR_B_INV               (0x1U<<3U)
#define PWM_CH9_CSR_DIVMODE             (0x3U<<4U)
#define PWM_CH9_CSR_DIVMODE_0           (0x1U<<4U)
#define PWM_CH9_CSR_PH_RET              (0x1U<<6U)
#define PWM_CH9_CSR_PH_ADV              (0x1U<<7U)

#define PWM_CH9_CSR_DIVMODE_DIV         (0x0U<<4U)
#define PWM_CH9_CSR_DIVMODE_LEVEL       (0x1U<<4U)
#define PWM_CH9_CSR_DIVMODE_RISE        (0x2U<<4U)
#define PWM_CH9_CSR_DIVMODE_FALL        (0x3U<<4U)

// CH9_DIV Configuration

#define PWM_CH9_DIV_FRAC                (0xFU<<0U)
#define PWM_CH9_DIV_FRAC_0              (0x1U<<0U)
#define PWM_CH9_DIV_INT                 (0xFFU<<4U)
#define PWM_CH9_DIV_INT_0               (0x1U<<4U)

// CH9_CTR Configuration

#define PWM_CH9_CTR_CH9_CTR             (0xFFFFU<<0U)
#define PWM_CH9_CTR_CH9_CTR_0           (0x1U<<0U)

// CH9_CC Configuration

#define PWM_CH9_CC_A                    (0xFFFFU<<0U)
#define PWM_CH9_CC_A_0                  (0x1U<<0U)
#define PWM_CH9_CC_B                    (0xFFFFU<<16U)
#define PWM_CH9_CC_B_0                  (0x1U<<16U)

// CH9_TOP Configuration

#define PWM_CH9_TOP_CH9_TOP             (0xFFFFU<<0U)
#define PWM_CH9_TOP_CH9_TOP_0           (0x1U<<0U)

// CH10_CSR Configuration

#define PWM_CH10_CSR_EN                 (0x1U<<0U)
#define PWM_CH10_CSR_PH_CORRECT         (0x1U<<1U)
#define PWM_CH10_CSR_A_INV              (0x1U<<2U)
#define PWM_CH10_CSR_B_INV              (0x1U<<3U)
#define PWM_CH10_CSR_DIVMODE            (0x3U<<4U)
#define PWM_CH10_CSR_DIVMODE_0          (0x1U<<4U)
#define PWM_CH10_CSR_PH_RET             (0x1U<<6U)
#define PWM_CH10_CSR_PH_ADV             (0x1U<<7U)

#define PWM_CH10_CSR_DIVMODE_DIV        (0x0U<<4U)
#define PWM_CH10_CSR_DIVMODE_LEVEL      (0x1U<<4U)
#define PWM_CH10_CSR_DIVMODE_RISE       (0x2U<<4U)
#define PWM_CH10_CSR_DIVMODE_FALL       (0x3U<<4U)

// CH10_DIV Configuration

#define PWM_CH10_DIV_FRAC               (0xFU<<0U)
#define PWM_CH10_DIV_FRAC_0             (0x1U<<0U)
#define PWM_CH10_DIV_INT                (0xFFU<<4U)
#define PWM_CH10_DIV_INT_0              (0x1U<<4U)

// CH10_CTR Configuration

#define PWM_CH10_CTR_CH10_CTR           (0xFFFFU<<0U)
#define PWM_CH10_CTR_CH10_CTR_0         (0x1U<<0U)

// CH10_CC Configuration

#define PWM_CH10_CC_A                   (0xFFFFU<<0U)
#define PWM_CH10_CC_A_0                 (0x1U<<0U)
#define PWM_CH10_CC_B                   (0xFFFFU<<16U)
#define PWM_CH10_CC_B_0                 (0x1U<<16U)

// CH10_TOP Configuration

#define PWM_CH10_TOP_CH10_TOP           (0xFFFFU<<0U)
#define PWM_CH10_TOP_CH10_TOP_0         (0x1U<<0U)

// CH11_CSR Configuration

#define PWM_CH11_CSR_EN                 (0x1U<<0U)
#define PWM_CH11_CSR_PH_CORRECT         (0x1U<<1U)
#define PWM_CH11_CSR_A_INV              (0x1U<<2U)
#define PWM_CH11_CSR_B_INV              (0x1U<<3U)
#define PWM_CH11_CSR_DIVMODE            (0x3U<<4U)
#define PWM_CH11_CSR_DIVMODE_0          (0x1U<<4U)
#define PWM_CH11_CSR_PH_RET             (0x1U<<6U)
#define PWM_CH11_CSR_PH_ADV             (0x1U<<7U)

#define PWM_CH11_CSR_DIVMODE_DIV        (0x0U<<4U)
#define PWM_CH11_CSR_DIVMODE_LEVEL      (0x1U<<4U)
#define PWM_CH11_CSR_DIVMODE_RISE       (0x2U<<4U)
#define PWM_CH11_CSR_DIVMODE_FALL       (0x3U<<4U)

// CH11_DIV Configuration

#define PWM_CH11_DIV_FRAC               (0xFU<<0U)
#define PWM_CH11_DIV_FRAC_0             (0x1U<<0U)
#define PWM_CH11_DIV_INT                (0xFFU<<4U)
#define PWM_CH11_DIV_INT_0              (0x1U<<4U)

// CH11_CTR Configuration

#define PWM_CH11_CTR_CH11_CTR           (0xFFFFU<<0U)
#define PWM_CH11_CTR_CH11_CTR_0         (0x1U<<0U)

// CH11_CC Configuration

#define PWM_CH11_CC_A                   (0xFFFFU<<0U)
#define PWM_CH11_CC_A_0                 (0x1U<<0U)
#define PWM_CH11_CC_B                   (0xFFFFU<<16U)
#define PWM_CH11_CC_B_0                 (0x1U<<16U)

// CH11_TOP Configuration

#define PWM_CH11_TOP_CH11_TOP           (0xFFFFU<<0U)
#define PWM_CH11_TOP_CH11_TOP_0         (0x1U<<0U)

// EN Configuration

#define PWM_EN_CH0                      (0x1U<<0U)
#define PWM_EN_CH1                      (0x1U<<1U)
#define PWM_EN_CH2                      (0x1U<<2U)
#define PWM_EN_CH3                      (0x1U<<3U)
#define PWM_EN_CH4                      (0x1U<<4U)
#define PWM_EN_CH5                      (0x1U<<5U)
#define PWM_EN_CH6                      (0x1U<<6U)
#define PWM_EN_CH7                      (0x1U<<7U)
#define PWM_EN_CH8                      (0x1U<<8U)
#define PWM_EN_CH9                      (0x1U<<9U)
#define PWM_EN_CH10                     (0x1U<<10U)
#define PWM_EN_CH11                     (0x1U<<11U)

// INTR Configuration

#define PWM_INTR_CH0                    (0x1U<<0U)
#define PWM_INTR_CH1                    (0x1U<<1U)
#define PWM_INTR_CH2                    (0x1U<<2U)
#define PWM_INTR_CH3                    (0x1U<<3U)
#define PWM_INTR_CH4                    (0x1U<<4U)
#define PWM_INTR_CH5                    (0x1U<<5U)
#define PWM_INTR_CH6                    (0x1U<<6U)
#define PWM_INTR_CH7                    (0x1U<<7U)
#define PWM_INTR_CH8                    (0x1U<<8U)
#define PWM_INTR_CH9                    (0x1U<<9U)
#define PWM_INTR_CH10                   (0x1U<<10U)
#define PWM_INTR_CH11                   (0x1U<<11U)

// IRQ0_INTE Configuration

#define PWM_IRQ0_INTE_CH0               (0x1U<<0U)
#define PWM_IRQ0_INTE_CH1               (0x1U<<1U)
#define PWM_IRQ0_INTE_CH2               (0x1U<<2U)
#define PWM_IRQ0_INTE_CH3               (0x1U<<3U)
#define PWM_IRQ0_INTE_CH4               (0x1U<<4U)
#define PWM_IRQ0_INTE_CH5               (0x1U<<5U)
#define PWM_IRQ0_INTE_CH6               (0x1U<<6U)
#define PWM_IRQ0_INTE_CH7               (0x1U<<7U)
#define PWM_IRQ0_INTE_CH8               (0x1U<<8U)
#define PWM_IRQ0_INTE_CH9               (0x1U<<9U)
#define PWM_IRQ0_INTE_CH10              (0x1U<<10U)
#define PWM_IRQ0_INTE_CH11              (0x1U<<11U)

// IRQ0_INTF Configuration

#define PWM_IRQ0_INTF_CH0               (0x1U<<0U)
#define PWM_IRQ0_INTF_CH1               (0x1U<<1U)
#define PWM_IRQ0_INTF_CH2               (0x1U<<2U)
#define PWM_IRQ0_INTF_CH3               (0x1U<<3U)
#define PWM_IRQ0_INTF_CH4               (0x1U<<4U)
#define PWM_IRQ0_INTF_CH5               (0x1U<<5U)
#define PWM_IRQ0_INTF_CH6               (0x1U<<6U)
#define PWM_IRQ0_INTF_CH7               (0x1U<<7U)
#define PWM_IRQ0_INTF_CH8               (0x1U<<8U)
#define PWM_IRQ0_INTF_CH9               (0x1U<<9U)
#define PWM_IRQ0_INTF_CH10              (0x1U<<10U)
#define PWM_IRQ0_INTF_CH11              (0x1U<<11U)

// IRQ0_INTS Configuration

#define PWM_IRQ0_INTS_CH0               (0x1U<<0U)
#define PWM_IRQ0_INTS_CH1               (0x1U<<1U)
#define PWM_IRQ0_INTS_CH2               (0x1U<<2U)
#define PWM_IRQ0_INTS_CH3               (0x1U<<3U)
#define PWM_IRQ0_INTS_CH4               (0x1U<<4U)
#define PWM_IRQ0_INTS_CH5               (0x1U<<5U)
#define PWM_IRQ0_INTS_CH6               (0x1U<<6U)
#define PWM_IRQ0_INTS_CH7               (0x1U<<7U)
#define PWM_IRQ0_INTS_CH8               (0x1U<<8U)
#define PWM_IRQ0_INTS_CH9               (0x1U<<9U)
#define PWM_IRQ0_INTS_CH10              (0x1U<<10U)
#define PWM_IRQ0_INTS_CH11              (0x1U<<11U)

// IRQ1_INTE Configuration

#define PWM_IRQ1_INTE_CH0               (0x1U<<0U)
#define PWM_IRQ1_INTE_CH1               (0x1U<<1U)
#define PWM_IRQ1_INTE_CH2               (0x1U<<2U)
#define PWM_IRQ1_INTE_CH3               (0x1U<<3U)
#define PWM_IRQ1_INTE_CH4               (0x1U<<4U)
#define PWM_IRQ1_INTE_CH5               (0x1U<<5U)
#define PWM_IRQ1_INTE_CH6               (0x1U<<6U)
#define PWM_IRQ1_INTE_CH7               (0x1U<<7U)
#define PWM_IRQ1_INTE_CH8               (0x1U<<8U)
#define PWM_IRQ1_INTE_CH9               (0x1U<<9U)
#define PWM_IRQ1_INTE_CH10              (0x1U<<10U)
#define PWM_IRQ1_INTE_CH11              (0x1U<<11U)

// IRQ1_INTF Configuration

#define PWM_IRQ1_INTF_CH0               (0x1U<<0U)
#define PWM_IRQ1_INTF_CH1               (0x1U<<1U)
#define PWM_IRQ1_INTF_CH2               (0x1U<<2U)
#define PWM_IRQ1_INTF_CH3               (0x1U<<3U)
#define PWM_IRQ1_INTF_CH4               (0x1U<<4U)
#define PWM_IRQ1_INTF_CH5               (0x1U<<5U)
#define PWM_IRQ1_INTF_CH6               (0x1U<<6U)
#define PWM_IRQ1_INTF_CH7               (0x1U<<7U)
#define PWM_IRQ1_INTF_CH8               (0x1U<<8U)
#define PWM_IRQ1_INTF_CH9               (0x1U<<9U)
#define PWM_IRQ1_INTF_CH10              (0x1U<<10U)
#define PWM_IRQ1_INTF_CH11              (0x1U<<11U)

// IRQ1_INTS Configuration

#define PWM_IRQ1_INTS_CH0               (0x1U<<0U)
#define PWM_IRQ1_INTS_CH1               (0x1U<<1U)
#define PWM_IRQ1_INTS_CH2               (0x1U<<2U)
#define PWM_IRQ1_INTS_CH3               (0x1U<<3U)
#define PWM_IRQ1_INTS_CH4               (0x1U<<4U)
#define PWM_IRQ1_INTS_CH5               (0x1U<<5U)
#define PWM_IRQ1_INTS_CH6               (0x1U<<6U)
#define PWM_IRQ1_INTS_CH7               (0x1U<<7U)
#define PWM_IRQ1_INTS_CH8               (0x1U<<8U)
#define PWM_IRQ1_INTS_CH9               (0x1U<<9U)
#define PWM_IRQ1_INTS_CH10              (0x1U<<10U)
#define PWM_IRQ1_INTS_CH11              (0x1U<<11U)
