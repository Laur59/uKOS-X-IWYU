/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Generated using the .svd description
 * Goal:    stm32U5Gx_gfxtim equates.
 */

#pragma once

#include <stdint.h>

// GFXTIM address definitions
// --------------------------

typedef struct {
    volatile    uint32_t    CR;
    volatile    uint32_t    CGCR;
    volatile    uint32_t    TCR;
    volatile    uint32_t    TDR;
    volatile    uint32_t    EVCR;
    volatile    uint32_t    EVSR;
    volatile    uint32_t    RESERVED0[2];
    volatile    uint32_t    WDGTCR;
    volatile    uint32_t    RESERVED1[3];
    volatile    uint32_t    ISR;
    volatile    uint32_t    ICR;
    volatile    uint32_t    IER;
    volatile    uint32_t    TSR;
    volatile    uint32_t    LCCRR;
    volatile    uint32_t    FCCRR;
    volatile    uint32_t    RESERVED2[2];
    volatile    uint32_t    ATR;
    volatile    uint32_t    AFCR;
    volatile    uint32_t    ALCR;
    volatile    uint32_t    RESERVED3;
    volatile    uint32_t    AFCC1R;
    volatile    uint32_t    RESERVED4[3];
    volatile    uint32_t    ALCC1R;
    volatile    uint32_t    ALCC2R;
    volatile    uint32_t    RESERVED5[2];
    volatile    uint32_t    RFC1R;
    volatile    uint32_t    RFC1RR;
    volatile    uint32_t    RFC2R;
    volatile    uint32_t    RFC2RR;
    volatile    uint32_t    RESERVED6[4];
    volatile    uint32_t    WDGCR;
    volatile    uint32_t    WDGRR;
    volatile    uint32_t    WDGPAR;
} GFXTIM_TypeDef;

#ifdef __cplusplus
#define GFXTIM_NS   reinterpret_cast<GFXTIM_TypeDef *>(0x40016400U)
#define GFXTIM_S    reinterpret_cast<GFXTIM_TypeDef *>(0x50016400U)

#else
#define GFXTIM_NS   ((GFXTIM_TypeDef *)0x40016400U)
#define GFXTIM_S    ((GFXTIM_TypeDef *)0x50016400U)
#endif

// CR Configuration

#define GFXTIM_CR_LCCOE                 (0x1U<<17U)
#define GFXTIM_CR_FCCOE                 (0x1U<<16U)
#define GFXTIM_CR_SYNCS                 (0x3U<<8U)
#define GFXTIM_CR_SYNCS_0               (0x1U<<8U)
#define GFXTIM_CR_TEPOL                 (0x1U<<4U)
#define GFXTIM_CR_TES                   (0x3U<<0U)
#define GFXTIM_CR_TES_0                 (0x1U<<0U)

#define GFXTIM_CR_LCCOE_B_0X0           (0x0U<<17U)
#define GFXTIM_CR_LCCOE_B_0X1           (0x1U<<17U)
#define GFXTIM_CR_FCCOE_B_0X0           (0x0U<<16U)
#define GFXTIM_CR_FCCOE_B_0X1           (0x1U<<16U)
#define GFXTIM_CR_SYNCS_B_0X0           (0x0U<<8U)
#define GFXTIM_CR_SYNCS_B_0X1           (0x1U<<8U)
#define GFXTIM_CR_SYNCS_B_0X2           (0x2U<<8U)
#define GFXTIM_CR_SYNCS_B_0X3           (0x3U<<8U)
#define GFXTIM_CR_TEPOL_B_0X0           (0x0U<<4U)
#define GFXTIM_CR_TEPOL_B_0X1           (0x1U<<4U)
#define GFXTIM_CR_TES_B_0X0             (0x0U<<0U)
#define GFXTIM_CR_TES_B_0X1             (0x1U<<0U)
#define GFXTIM_CR_TES_B_0X2             (0x2U<<0U)
#define GFXTIM_CR_TES_B_0X3             (0x3U<<0U)

// CGCR Configuration

#define GFXTIM_CGCR_FCCHRS              (0x7U<<28U)
#define GFXTIM_CGCR_FCCHRS_0            (0x1U<<28U)
#define GFXTIM_CGCR_FCCFR               (0x1U<<24U)
#define GFXTIM_CGCR_FCCCS               (0x7U<<20U)
#define GFXTIM_CGCR_FCCCS_0             (0x1U<<20U)
#define GFXTIM_CGCR_FCS                 (0x7U<<16U)
#define GFXTIM_CGCR_FCS_0               (0x1U<<16U)
#define GFXTIM_CGCR_LCCHRS              (0x7U<<12U)
#define GFXTIM_CGCR_LCCHRS_0            (0x1U<<12U)
#define GFXTIM_CGCR_LCCFR               (0x1U<<8U)
#define GFXTIM_CGCR_LCCCS               (0x1U<<4U)
#define GFXTIM_CGCR_LCS                 (0x7U<<0U)
#define GFXTIM_CGCR_LCS_0               (0x1U<<0U)

#define GFXTIM_CGCR_FCCHRS_B_0X0        (0x0U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X1        (0x1U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X2        (0x2U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X3        (0x3U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X4        (0x4U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X5        (0x5U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X6        (0x6U<<28U)
#define GFXTIM_CGCR_FCCHRS_B_0X7        (0x7U<<28U)
#define GFXTIM_CGCR_FCCFR_B_0X0         (0x0U<<24U)
#define GFXTIM_CGCR_FCCFR_B_0X1         (0x1U<<24U)
#define GFXTIM_CGCR_FCCCS_B_0X0         (0x0U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X1         (0x1U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X2         (0x2U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X3         (0x3U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X4         (0x4U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X5         (0x5U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X6         (0x6U<<20U)
#define GFXTIM_CGCR_FCCCS_B_0X7         (0x7U<<20U)
#define GFXTIM_CGCR_FCS_B_0X0           (0x0U<<16U)
#define GFXTIM_CGCR_FCS_B_0X1           (0x1U<<16U)
#define GFXTIM_CGCR_FCS_B_0X2           (0x2U<<16U)
#define GFXTIM_CGCR_FCS_B_0X3           (0x3U<<16U)
#define GFXTIM_CGCR_FCS_B_0X4           (0x4U<<16U)
#define GFXTIM_CGCR_FCS_B_0X5           (0x5U<<16U)
#define GFXTIM_CGCR_FCS_B_0X6           (0x6U<<16U)
#define GFXTIM_CGCR_FCS_B_0X7           (0x7U<<16U)
#define GFXTIM_CGCR_LCCHRS_B_0X0        (0x0U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X1        (0x1U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X2        (0x2U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X3        (0x3U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X4        (0x4U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X5        (0x5U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X6        (0x6U<<12U)
#define GFXTIM_CGCR_LCCHRS_B_0X7        (0x7U<<12U)
#define GFXTIM_CGCR_LCCFR_B_0X0         (0x0U<<8U)
#define GFXTIM_CGCR_LCCFR_B_0X1         (0x1U<<8U)
#define GFXTIM_CGCR_LCCCS_B_0X0         (0x0U<<4U)
#define GFXTIM_CGCR_LCCCS_B_0X1         (0x1U<<4U)
#define GFXTIM_CGCR_LCS_B_0X0           (0x0U<<0U)
#define GFXTIM_CGCR_LCS_B_0X1           (0x1U<<0U)
#define GFXTIM_CGCR_LCS_B_0X2           (0x2U<<0U)
#define GFXTIM_CGCR_LCS_B_0X3           (0x3U<<0U)
#define GFXTIM_CGCR_LCS_B_0X4           (0x4U<<0U)
#define GFXTIM_CGCR_LCS_B_0X5           (0x5U<<0U)
#define GFXTIM_CGCR_LCS_B_0X6           (0x6U<<0U)
#define GFXTIM_CGCR_LCS_B_0X7           (0x7U<<0U)

// TCR Configuration

#define GFXTIM_TCR_FRFC2R               (0x1U<<22U)
#define GFXTIM_TCR_RFC2CM               (0x1U<<21U)
#define GFXTIM_TCR_RFC2EN               (0x1U<<20U)
#define GFXTIM_TCR_FRFC1R               (0x1U<<18U)
#define GFXTIM_TCR_RFC1CM               (0x1U<<17U)
#define GFXTIM_TCR_RFC1EN               (0x1U<<16U)
#define GFXTIM_TCR_FALCR                (0x1U<<5U)
#define GFXTIM_TCR_ALCEN                (0x1U<<4U)
#define GFXTIM_TCR_FAFCR                (0x1U<<1U)
#define GFXTIM_TCR_AFCEN                (0x1U<<0U)

#define GFXTIM_TCR_FRFC2R_B_0X0         (0x0U<<22U)
#define GFXTIM_TCR_FRFC2R_B_0X1         (0x1U<<22U)
#define GFXTIM_TCR_RFC2CM_B_0X0         (0x0U<<21U)
#define GFXTIM_TCR_RFC2CM_B_0X1         (0x1U<<21U)
#define GFXTIM_TCR_RFC2EN_B_0X0         (0x0U<<20U)
#define GFXTIM_TCR_RFC2EN_B_0X1         (0x1U<<20U)
#define GFXTIM_TCR_FRFC1R_B_0X0         (0x0U<<18U)
#define GFXTIM_TCR_FRFC1R_B_0X1         (0x1U<<18U)
#define GFXTIM_TCR_RFC1CM_B_0X0         (0x0U<<17U)
#define GFXTIM_TCR_RFC1CM_B_0X1         (0x1U<<17U)
#define GFXTIM_TCR_RFC1EN_B_0X0         (0x0U<<16U)
#define GFXTIM_TCR_RFC1EN_B_0X1         (0x1U<<16U)
#define GFXTIM_TCR_FALCR_B_0X0          (0x0U<<5U)
#define GFXTIM_TCR_FALCR_B_0X1          (0x1U<<5U)
#define GFXTIM_TCR_ALCEN_B_0X0          (0x0U<<4U)
#define GFXTIM_TCR_ALCEN_B_0X1          (0x1U<<4U)
#define GFXTIM_TCR_FAFCR_B_0X0          (0x0U<<1U)
#define GFXTIM_TCR_FAFCR_B_0X1          (0x1U<<1U)
#define GFXTIM_TCR_AFCEN_B_0X0          (0x0U<<0U)
#define GFXTIM_TCR_AFCEN_B_0X1          (0x1U<<0U)

// TDR Configuration

#define GFXTIM_TDR_RFC2DIS              (0x1U<<20U)
#define GFXTIM_TDR_RFC1DIS              (0x1U<<16U)
#define GFXTIM_TDR_ALCDIS               (0x1U<<4U)
#define GFXTIM_TDR_AFCDIS               (0x1U<<0U)

#define GFXTIM_TDR_RFC2DIS_B_0X0        (0x0U<<20U)
#define GFXTIM_TDR_RFC2DIS_B_0X1        (0x1U<<20U)
#define GFXTIM_TDR_RFC1DIS_B_0X0        (0x0U<<16U)
#define GFXTIM_TDR_RFC1DIS_B_0X1        (0x1U<<16U)
#define GFXTIM_TDR_ALCDIS_B_0X0         (0x0U<<4U)
#define GFXTIM_TDR_ALCDIS_B_0X1         (0x1U<<4U)
#define GFXTIM_TDR_AFCDIS_B_0X0         (0x0U<<0U)
#define GFXTIM_TDR_AFCDIS_B_0X1         (0x1U<<0U)

// EVCR Configuration

#define GFXTIM_EVCR_EV4EN               (0x1U<<3U)
#define GFXTIM_EVCR_EV3EN               (0x1U<<2U)
#define GFXTIM_EVCR_EV2EN               (0x1U<<1U)
#define GFXTIM_EVCR_EV1EN               (0x1U<<0U)

#define GFXTIM_EVCR_EV4EN_B_0X0         (0x0U<<3U)
#define GFXTIM_EVCR_EV4EN_B_0X1         (0x1U<<3U)
#define GFXTIM_EVCR_EV3EN_B_0X0         (0x0U<<2U)
#define GFXTIM_EVCR_EV3EN_B_0X1         (0x1U<<2U)
#define GFXTIM_EVCR_EV2EN_B_0X0         (0x0U<<1U)
#define GFXTIM_EVCR_EV2EN_B_0X1         (0x1U<<1U)
#define GFXTIM_EVCR_EV1EN_B_0X0         (0x0U<<0U)
#define GFXTIM_EVCR_EV1EN_B_0X1         (0x1U<<0U)

// EVSR Configuration

#define GFXTIM_EVSR_FES4                (0x7U<<28U)
#define GFXTIM_EVSR_FES4_0              (0x1U<<28U)
#define GFXTIM_EVSR_LES4                (0x7U<<24U)
#define GFXTIM_EVSR_LES4_0              (0x1U<<24U)
#define GFXTIM_EVSR_FES3                (0x7U<<20U)
#define GFXTIM_EVSR_FES3_0              (0x1U<<20U)
#define GFXTIM_EVSR_LES3                (0x7U<<16U)
#define GFXTIM_EVSR_LES3_0              (0x1U<<16U)
#define GFXTIM_EVSR_FES2                (0x7U<<12U)
#define GFXTIM_EVSR_FES2_0              (0x1U<<12U)
#define GFXTIM_EVSR_LES2                (0x7U<<8U)
#define GFXTIM_EVSR_LES2_0              (0x1U<<8U)
#define GFXTIM_EVSR_FES1                (0x7U<<4U)
#define GFXTIM_EVSR_FES1_0              (0x1U<<4U)
#define GFXTIM_EVSR_LES1                (0x7U<<0U)
#define GFXTIM_EVSR_LES1_0              (0x1U<<0U)

#define GFXTIM_EVSR_FES4_B_0X0          (0x0U<<28U)
#define GFXTIM_EVSR_FES4_B_0X1          (0x1U<<28U)
#define GFXTIM_EVSR_FES4_B_0X2          (0x2U<<28U)
#define GFXTIM_EVSR_FES4_B_0X4          (0x4U<<28U)
#define GFXTIM_EVSR_FES4_B_0X5          (0x5U<<28U)
#define GFXTIM_EVSR_LES4_B_0X0          (0x0U<<24U)
#define GFXTIM_EVSR_LES4_B_0X1          (0x1U<<24U)
#define GFXTIM_EVSR_LES4_B_0X2          (0x2U<<24U)
#define GFXTIM_EVSR_LES4_B_0X4          (0x4U<<24U)
#define GFXTIM_EVSR_LES4_B_0X5          (0x5U<<24U)
#define GFXTIM_EVSR_FES3_B_0X0          (0x0U<<20U)
#define GFXTIM_EVSR_FES3_B_0X1          (0x1U<<20U)
#define GFXTIM_EVSR_FES3_B_0X2          (0x2U<<20U)
#define GFXTIM_EVSR_FES3_B_0X4          (0x4U<<20U)
#define GFXTIM_EVSR_FES3_B_0X5          (0x5U<<20U)
#define GFXTIM_EVSR_LES3_B_0X0          (0x0U<<16U)
#define GFXTIM_EVSR_LES3_B_0X1          (0x1U<<16U)
#define GFXTIM_EVSR_LES3_B_0X2          (0x2U<<16U)
#define GFXTIM_EVSR_LES3_B_0X4          (0x4U<<16U)
#define GFXTIM_EVSR_LES3_B_0X5          (0x5U<<16U)
#define GFXTIM_EVSR_FES2_B_0X0          (0x0U<<12U)
#define GFXTIM_EVSR_FES2_B_0X1          (0x1U<<12U)
#define GFXTIM_EVSR_FES2_B_0X2          (0x2U<<12U)
#define GFXTIM_EVSR_FES2_B_0X4          (0x4U<<12U)
#define GFXTIM_EVSR_FES2_B_0X5          (0x5U<<12U)
#define GFXTIM_EVSR_LES2_B_0X0          (0x0U<<8U)
#define GFXTIM_EVSR_LES2_B_0X1          (0x1U<<8U)
#define GFXTIM_EVSR_LES2_B_0X2          (0x2U<<8U)
#define GFXTIM_EVSR_LES2_B_0X4          (0x4U<<8U)
#define GFXTIM_EVSR_LES2_B_0X5          (0x5U<<8U)
#define GFXTIM_EVSR_FES1_B_0X0          (0x0U<<4U)
#define GFXTIM_EVSR_FES1_B_0X1          (0x1U<<4U)
#define GFXTIM_EVSR_FES1_B_0X2          (0x2U<<4U)
#define GFXTIM_EVSR_FES1_B_0X4          (0x4U<<4U)
#define GFXTIM_EVSR_FES1_B_0X5          (0x5U<<4U)
#define GFXTIM_EVSR_LES1_B_0X0          (0x0U<<0U)
#define GFXTIM_EVSR_LES1_B_0X1          (0x1U<<0U)
#define GFXTIM_EVSR_LES1_B_0X2          (0x2U<<0U)
#define GFXTIM_EVSR_LES1_B_0X4          (0x4U<<0U)
#define GFXTIM_EVSR_LES1_B_0X5          (0x5U<<0U)

// WDGTCR Configuration

#define GFXTIM_WDGTCR_FWDGR             (0x1U<<16U)
#define GFXTIM_WDGTCR_WDGCS             (0xFU<<8U)
#define GFXTIM_WDGTCR_WDGCS_0           (0x1U<<8U)
#define GFXTIM_WDGTCR_WDGHRC            (0x3U<<4U)
#define GFXTIM_WDGTCR_WDGHRC_0          (0x1U<<4U)
#define GFXTIM_WDGTCR_WDGS              (0x1U<<2U)
#define GFXTIM_WDGTCR_WDGDIS            (0x1U<<1U)
#define GFXTIM_WDGTCR_WDGEN             (0x1U<<0U)

#define GFXTIM_WDGTCR_FWDGR_B_0X0       (0x0U<<16U)
#define GFXTIM_WDGTCR_FWDGR_B_0X1       (0x1U<<16U)
#define GFXTIM_WDGTCR_WDGCS_B_0X0       (0x0U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X1       (0x1U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X2       (0x2U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X3       (0x3U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X4       (0x4U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X5       (0x5U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X6       (0x6U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X7       (0x7U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X8       (0x8U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0X9       (0x9U<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0XA       (0xAU<<8U)
#define GFXTIM_WDGTCR_WDGCS_B_0XB       (0xBU<<8U)
#define GFXTIM_WDGTCR_WDGHRC_B_0X0      (0x0U<<4U)
#define GFXTIM_WDGTCR_WDGHRC_B_0X1      (0x1U<<4U)
#define GFXTIM_WDGTCR_WDGHRC_B_0X2      (0x2U<<4U)
#define GFXTIM_WDGTCR_WDGHRC_B_0X3      (0x3U<<4U)
#define GFXTIM_WDGTCR_WDGS_B_0X0        (0x0U<<2U)
#define GFXTIM_WDGTCR_WDGS_B_0X1        (0x1U<<2U)
#define GFXTIM_WDGTCR_WDGDIS_B_0X0      (0x0U<<1U)
#define GFXTIM_WDGTCR_WDGDIS_B_0X1      (0x1U<<1U)
#define GFXTIM_WDGTCR_WDGEN_B_0X0       (0x0U<<0U)
#define GFXTIM_WDGTCR_WDGEN_B_0X1       (0x1U<<0U)

// ISR Configuration

#define GFXTIM_ISR_WDGPF                (0x1U<<25U)
#define GFXTIM_ISR_WDGAF                (0x1U<<24U)
#define GFXTIM_ISR_EV4F                 (0x1U<<19U)
#define GFXTIM_ISR_EV3F                 (0x1U<<18U)
#define GFXTIM_ISR_EV2F                 (0x1U<<17U)
#define GFXTIM_ISR_EV1F                 (0x1U<<16U)
#define GFXTIM_ISR_RFC2RF               (0x1U<<13U)
#define GFXTIM_ISR_RFC1RF               (0x1U<<12U)
#define GFXTIM_ISR_ALCC2F               (0x1U<<9U)
#define GFXTIM_ISR_ALCC1F               (0x1U<<8U)
#define GFXTIM_ISR_AFCC1F               (0x1U<<4U)
#define GFXTIM_ISR_TEF                  (0x1U<<2U)
#define GFXTIM_ISR_ALCOF                (0x1U<<1U)
#define GFXTIM_ISR_AFCOF                (0x1U<<0U)

#define GFXTIM_ISR_WDGPF_B_0X0          (0x0U<<25U)
#define GFXTIM_ISR_WDGPF_B_0X1          (0x1U<<25U)
#define GFXTIM_ISR_WDGAF_B_0X0          (0x0U<<24U)
#define GFXTIM_ISR_WDGAF_B_0X1          (0x1U<<24U)
#define GFXTIM_ISR_EV4F_B_0X0           (0x0U<<19U)
#define GFXTIM_ISR_EV4F_B_0X1           (0x1U<<19U)
#define GFXTIM_ISR_EV3F_B_0X0           (0x0U<<18U)
#define GFXTIM_ISR_EV3F_B_0X1           (0x1U<<18U)
#define GFXTIM_ISR_EV2F_B_0X0           (0x0U<<17U)
#define GFXTIM_ISR_EV2F_B_0X1           (0x1U<<17U)
#define GFXTIM_ISR_EV1F_B_0X0           (0x0U<<16U)
#define GFXTIM_ISR_EV1F_B_0X1           (0x1U<<16U)
#define GFXTIM_ISR_RFC2RF_B_0X0         (0x0U<<13U)
#define GFXTIM_ISR_RFC2RF_B_0X1         (0x1U<<13U)
#define GFXTIM_ISR_RFC1RF_B_0X0         (0x0U<<12U)
#define GFXTIM_ISR_RFC1RF_B_0X1         (0x1U<<12U)
#define GFXTIM_ISR_ALCC2F_B_0X0         (0x0U<<9U)
#define GFXTIM_ISR_ALCC2F_B_0X1         (0x1U<<9U)
#define GFXTIM_ISR_ALCC1F_B_0X0         (0x0U<<8U)
#define GFXTIM_ISR_ALCC1F_B_0X1         (0x1U<<8U)
#define GFXTIM_ISR_AFCC1F_B_0X0         (0x0U<<4U)
#define GFXTIM_ISR_AFCC1F_B_0X1         (0x1U<<4U)
#define GFXTIM_ISR_TEF_B_0X0            (0x0U<<2U)
#define GFXTIM_ISR_TEF_B_0X1            (0x1U<<2U)
#define GFXTIM_ISR_ALCOF_B_0X0          (0x0U<<1U)
#define GFXTIM_ISR_ALCOF_B_0X1          (0x1U<<1U)
#define GFXTIM_ISR_AFCOF_B_0X0          (0x0U<<0U)
#define GFXTIM_ISR_AFCOF_B_0X1          (0x1U<<0U)

// ICR Configuration

#define GFXTIM_ICR_CWDGPF               (0x1U<<25U)
#define GFXTIM_ICR_CWDGAF               (0x1U<<24U)
#define GFXTIM_ICR_CEV4F                (0x1U<<19U)
#define GFXTIM_ICR_CEV3F                (0x1U<<18U)
#define GFXTIM_ICR_CEV2F                (0x1U<<17U)
#define GFXTIM_ICR_CEV1F                (0x1U<<16U)
#define GFXTIM_ICR_CRFC2RF              (0x1U<<13U)
#define GFXTIM_ICR_CRFC1RF              (0x1U<<12U)
#define GFXTIM_ICR_CALCC2F              (0x1U<<9U)
#define GFXTIM_ICR_CALCC1F              (0x1U<<8U)
#define GFXTIM_ICR_CAFCC1F              (0x1U<<4U)
#define GFXTIM_ICR_CTEF                 (0x1U<<2U)
#define GFXTIM_ICR_CALCOF               (0x1U<<1U)
#define GFXTIM_ICR_CAFCOF               (0x1U<<0U)

#define GFXTIM_ICR_CWDGPF_B_0X0         (0x0U<<25U)
#define GFXTIM_ICR_CWDGPF_B_0X1         (0x1U<<25U)
#define GFXTIM_ICR_CWDGAF_B_0X0         (0x0U<<24U)
#define GFXTIM_ICR_CWDGAF_B_0X1         (0x1U<<24U)
#define GFXTIM_ICR_CEV4F_B_0X0          (0x0U<<19U)
#define GFXTIM_ICR_CEV4F_B_0X1          (0x1U<<19U)
#define GFXTIM_ICR_CEV3F_B_0X0          (0x0U<<18U)
#define GFXTIM_ICR_CEV3F_B_0X1          (0x1U<<18U)
#define GFXTIM_ICR_CEV2F_B_0X0          (0x0U<<17U)
#define GFXTIM_ICR_CEV2F_B_0X1          (0x1U<<17U)
#define GFXTIM_ICR_CEV1F_B_0X0          (0x0U<<16U)
#define GFXTIM_ICR_CEV1F_B_0X1          (0x1U<<16U)
#define GFXTIM_ICR_CRFC2RF_B_0X0        (0x0U<<13U)
#define GFXTIM_ICR_CRFC2RF_B_0X1        (0x1U<<13U)
#define GFXTIM_ICR_CRFC1RF_B_0X0        (0x0U<<12U)
#define GFXTIM_ICR_CRFC1RF_B_0X1        (0x1U<<12U)
#define GFXTIM_ICR_CALCC2F_B_0X0        (0x0U<<9U)
#define GFXTIM_ICR_CALCC2F_B_0X1        (0x1U<<9U)
#define GFXTIM_ICR_CALCC1F_B_0X0        (0x0U<<8U)
#define GFXTIM_ICR_CALCC1F_B_0X1        (0x1U<<8U)
#define GFXTIM_ICR_CAFCC1F_B_0X0        (0x0U<<4U)
#define GFXTIM_ICR_CAFCC1F_B_0X1        (0x1U<<4U)
#define GFXTIM_ICR_CTEF_B_0X0           (0x0U<<2U)
#define GFXTIM_ICR_CTEF_B_0X1           (0x1U<<2U)
#define GFXTIM_ICR_CALCOF_B_0X0         (0x0U<<1U)
#define GFXTIM_ICR_CALCOF_B_0X1         (0x1U<<1U)
#define GFXTIM_ICR_CAFCOF_B_0X0         (0x0U<<0U)
#define GFXTIM_ICR_CAFCOF_B_0X1         (0x1U<<0U)

// IER Configuration

#define GFXTIM_IER_WDGPIE               (0x1U<<25U)
#define GFXTIM_IER_WDGAIE               (0x1U<<24U)
#define GFXTIM_IER_EV4IE                (0x1U<<19U)
#define GFXTIM_IER_EV3IE                (0x1U<<18U)
#define GFXTIM_IER_EV2IE                (0x1U<<17U)
#define GFXTIM_IER_EV1IE                (0x1U<<16U)
#define GFXTIM_IER_RFC2RIE              (0x1U<<13U)
#define GFXTIM_IER_RFC1RIE              (0x1U<<12U)
#define GFXTIM_IER_ALCC2IE              (0x1U<<9U)
#define GFXTIM_IER_ALCC1IE              (0x1U<<8U)
#define GFXTIM_IER_AFCC1IE              (0x1U<<4U)
#define GFXTIM_IER_TEIE                 (0x1U<<2U)
#define GFXTIM_IER_ALCOIE               (0x1U<<1U)
#define GFXTIM_IER_AFCOIE               (0x1U<<0U)

#define GFXTIM_IER_WDGPIE_B_0X0         (0x0U<<25U)
#define GFXTIM_IER_WDGPIE_B_0X1         (0x1U<<25U)
#define GFXTIM_IER_WDGAIE_B_0X0         (0x0U<<24U)
#define GFXTIM_IER_WDGAIE_B_0X1         (0x1U<<24U)
#define GFXTIM_IER_EV4IE_B_0X0          (0x0U<<19U)
#define GFXTIM_IER_EV4IE_B_0X1          (0x1U<<19U)
#define GFXTIM_IER_EV3IE_B_0X0          (0x0U<<18U)
#define GFXTIM_IER_EV3IE_B_0X1          (0x1U<<18U)
#define GFXTIM_IER_EV2IE_B_0X0          (0x0U<<17U)
#define GFXTIM_IER_EV2IE_B_0X1          (0x1U<<17U)
#define GFXTIM_IER_EV1IE_B_0X0          (0x0U<<16U)
#define GFXTIM_IER_EV1IE_B_0X1          (0x1U<<16U)
#define GFXTIM_IER_RFC2RIE_B_0X0        (0x0U<<13U)
#define GFXTIM_IER_RFC2RIE_B_0X1        (0x1U<<13U)
#define GFXTIM_IER_RFC1RIE_B_0X0        (0x0U<<12U)
#define GFXTIM_IER_RFC1RIE_B_0X1        (0x1U<<12U)
#define GFXTIM_IER_ALCC2IE_B_0X0        (0x0U<<9U)
#define GFXTIM_IER_ALCC2IE_B_0X1        (0x1U<<9U)
#define GFXTIM_IER_ALCC1IE_B_0X0        (0x0U<<8U)
#define GFXTIM_IER_ALCC1IE_B_0X1        (0x1U<<8U)
#define GFXTIM_IER_AFCC1IE_B_0X0        (0x0U<<4U)
#define GFXTIM_IER_AFCC1IE_B_0X1        (0x1U<<4U)
#define GFXTIM_IER_TEIE_B_0X0           (0x0U<<2U)
#define GFXTIM_IER_TEIE_B_0X1           (0x1U<<2U)
#define GFXTIM_IER_ALCOIE_B_0X0         (0x0U<<1U)
#define GFXTIM_IER_ALCOIE_B_0X1         (0x1U<<1U)
#define GFXTIM_IER_AFCOIE_B_0X0         (0x0U<<0U)
#define GFXTIM_IER_AFCOIE_B_0X1         (0x1U<<0U)

// TSR Configuration

#define GFXTIM_TSR_RFC2S                (0x1U<<20U)
#define GFXTIM_TSR_RFC1S                (0x1U<<16U)
#define GFXTIM_TSR_ALCS                 (0x1U<<4U)
#define GFXTIM_TSR_AFCS                 (0x1U<<0U)

#define GFXTIM_TSR_RFC2S_B_0X0          (0x0U<<20U)
#define GFXTIM_TSR_RFC2S_B_0X1          (0x1U<<20U)
#define GFXTIM_TSR_RFC1S_B_0X0          (0x0U<<16U)
#define GFXTIM_TSR_RFC1S_B_0X1          (0x1U<<16U)
#define GFXTIM_TSR_ALCS_B_0X0           (0x0U<<4U)
#define GFXTIM_TSR_ALCS_B_0X1           (0x1U<<4U)
#define GFXTIM_TSR_AFCS_B_0X0           (0x0U<<0U)
#define GFXTIM_TSR_AFCS_B_0X1           (0x1U<<0U)

// LCCRR Configuration

#define GFXTIM_LCCRR_RELOAD             (0x3FFFFFU<<0U)
#define GFXTIM_LCCRR_RELOAD_0           (0x1U<<0U)

// FCCRR Configuration

#define GFXTIM_FCCRR_RELOAD             (0xFFFU<<0U)
#define GFXTIM_FCCRR_RELOAD_0           (0x1U<<0U)

// ATR Configuration

#define GFXTIM_ATR_FRAME                (0xFFFFFU<<12U)
#define GFXTIM_ATR_FRAME_0              (0x1U<<12U)
#define GFXTIM_ATR_LINE                 (0xFFFU<<0U)
#define GFXTIM_ATR_LINE_0               (0x1U<<0U)

// AFCR Configuration

#define GFXTIM_AFCR_FRAME               (0xFFFFFU<<0U)
#define GFXTIM_AFCR_FRAME_0             (0x1U<<0U)

// ALCR Configuration

#define GFXTIM_ALCR_LINE                (0xFFFU<<0U)
#define GFXTIM_ALCR_LINE_0              (0x1U<<0U)

// AFCC1R Configuration

#define GFXTIM_AFCC1R_FRAME             (0xFFFFFU<<0U)
#define GFXTIM_AFCC1R_FRAME_0           (0x1U<<0U)

// ALCC1R Configuration

#define GFXTIM_ALCC1R_LINE              (0xFFFU<<0U)
#define GFXTIM_ALCC1R_LINE_0            (0x1U<<0U)

// ALCC2R Configuration

#define GFXTIM_ALCC2R_LINE              (0xFFFU<<0U)
#define GFXTIM_ALCC2R_LINE_0            (0x1U<<0U)

// RFC1R Configuration

#define GFXTIM_RFC1R_FRAME              (0xFFFU<<0U)
#define GFXTIM_RFC1R_FRAME_0            (0x1U<<0U)

// RFC1RR Configuration

#define GFXTIM_RFC1RR_FRAME             (0xFFFU<<0U)
#define GFXTIM_RFC1RR_FRAME_0           (0x1U<<0U)

// RFC2R Configuration

#define GFXTIM_RFC2R_FRAME              (0xFFFU<<0U)
#define GFXTIM_RFC2R_FRAME_0            (0x1U<<0U)

// RFC2RR Configuration

#define GFXTIM_RFC2RR_FRAME             (0xFFFU<<0U)
#define GFXTIM_RFC2RR_FRAME_0           (0x1U<<0U)

// WDGCR Configuration

#define GFXTIM_WDGCR_VALUE              (0xFFFFU<<0U)
#define GFXTIM_WDGCR_VALUE_0            (0x1U<<0U)

// WDGRR Configuration

#define GFXTIM_WDGRR_RELOAD             (0xFFFFU<<0U)
#define GFXTIM_WDGRR_RELOAD_0           (0x1U<<0U)

// WDGPAR Configuration

#define GFXTIM_WDGPAR_PREALARM          (0xFFFFU<<0U)
#define GFXTIM_WDGPAR_PREALARM_0        (0x1U<<0U)
