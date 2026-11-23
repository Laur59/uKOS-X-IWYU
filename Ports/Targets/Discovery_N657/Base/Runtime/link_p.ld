/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Goal:    Linker description for the uKOS-X system.
 *          Privileged only support
 *
 *                       CODE
 * linker_stTEXT         +-----------------+
 *                       |                 |
 *                       | .isr_vector     |
 *                       | .text           |
 *                       | .rodata         |
 * linker_enRODATA       |                 |
 *                       +-----------------+
 * linker_stSignature    |                 |             DATA
 *                       +-----------------+ ........... +-----------------+ linker_stDATA
 * linker_stINDATA       |                 |             |                 |
 *                       | .data           |             | .data           |
 *                       |                 |             |                 | linker_enDATA
 *                       +-----------------+ ........... +-----------------+
 *                                                       |                 | linker_stBSS
 *                                                       | .bss            |
 *                                                       | COMMON          |
 *                                                       |                 | linker_enBSS
 *                                                       +-----------------+
 */

ENTRY(Reset_C0_Handler)

INCLUDE     STM32N657xD.ld

/* Mapping:                                                    */
/*                                                             */
/* SRAM2:    First Stage BootLoader 0x34100400 (400 signature) */
/*            └ 64K                                            */
/* SRAM1:    Signature           0x34000000                    */
/*            └ 1K                                             */
/*           Program Code        0x34000400                    */
/*            ├ (1024K - 1K)                                   */
/* SRAM2:     └ 776K             0x34100000                    */
/*           Stack System        0x341C2000                    */
/*            └ 8K                                             */
/*           Stack First         0x341C4000                    */
/*            └ 8K                                             */
/*           Program Data        0x341C6000                    */
/*            ├ 232K                                           */
/* SRAM3:     └ 8K               0x34200000                    */
/*           Heap                0x34202000                    */
/*            └ 256K                                           */
/*           Frame buffer        0x34242000                    */
/*            ├ 184K                                           */
/* SRAM4:     ├ 448K             0x34270000                    */
/* SRAM5:     ├ 448K             0x342E0000                    */
/* SRAM6:     └ 448K             0x34350000                    */
/* APSRAM:   User Memory         0x90000000                    */
/*            ├ 16M, for the applications                      */
/*            └ 16M, for the NUP                               */

linker_sizeStackSystem_C0   = 8K;                                                           /* Length of the System stack                               */
linker_sizeStackFirst_C0    = 8K;                                                           /* Length of the First stack                                */
config_sizeProgramCode1     = stm_lnAXISRAM1 - 1K;
config_sizeProgramCode2     = 776K;
config_sizeProgramCode      = stm_lnAXISRAM1 - 1K + 776K;                                   /* Code in RAM, no flash in N657                            */
config_sizeData             = 240K;
config_sizeUserMemory       = 512K;
config_sizeHeap             = 256K;

stm_lnAXISRAM3_6            = stm_lnAXISRAM3 + stm_lnAXISRAM4 + stm_lnAXISRAM5 + stm_lnAXISRAM6;    /* Length of internal memory SRAM3 to SRAM6                 */

/* IMPORTANT:                                               */
/* all the stacks have to be maintained aligned             */
/* on a boundary of 8-bytes                                 */

linker_lowStackFirst_C0     = stm_stAXISRAM2 + config_sizeProgramCode2;                     /* 0x341C2000:                                              */
linker_topStackFirst_C0     = linker_lowStackFirst_C0 + linker_sizeStackFirst_C0 - 8;       /* 0x341C3FF8:                                              */

linker_lowStackSystem_C0    = linker_lowStackFirst_C0 + linker_sizeStackFirst_C0;           /* 0x341C4000:                                              */
linker_topStackSystem_C0    = linker_lowStackSystem_C0 + linker_sizeStackSystem_C0 - 8;     /* 0x341C5FF8:                                              */

ASSERT((linker_lowStackSystem_C0 & 7) == 0, "Stack system must be 8-byte aligned")
ASSERT((linker_topStackSystem_C0 & 7) == 0, "Stack system must be 8-byte aligned")
ASSERT((linker_lowStackFirst_C0 & 7)  == 0, "Stack user must be 8-byte aligned")
ASSERT((linker_topStackFirst_C0 & 7)  == 0, "Stack user must be 8-byte aligned")

/* IMPORTANT:                                               */
/* External memory, User (download application) and shared  */

linker_stEXRAM              = 0x90000000;                                                   /* 0x90000000: EXRAM, start of the external memory          */
linker_lnEXRAM              = 32M;                                                          /* Length of the external memory                            */

linker_stUMemo              = linker_stEXRAM;                                               /* 0x90000000: UMemo, start of the user memory              */
linker_lnUMemo              = 16M;                                                          /* Length of the user memory                                */

linker_stExtFlash           = 0x70000000;                                                   /* 0x70000000: ExtFlash, start of the external flash memory */
linker_lnExtFlash           = 128M;                                                         /* Length of the external flash memory                      */

/* IMPORTANT:                                               */
/* The heap has to be maintained aligned                    */
/* on a boundary of 8-bytes                                 */

linker_stHeap               = linker_stPrgmData + config_sizeData;                          /* 0x34202000: start of the heap                            */
linker_lnHeap               = config_sizeHeap;                                              /* Length of the heap                                       */

/* IMPORTANT:                                               */
/* uKOS OS Flash + memory                                   */

linker_stPrgmCode           = stm_stAXISRAM1 + 1K;                                          /* 0x34000400: PrgmCode, start of the Flash                 */
linker_lnPrgmCode           = config_sizeProgramCode1 + config_sizeProgramCode2;            /* Length of the the Flash                                  */

linker_stPrgmData           = linker_lowStackSystem_C0 + linker_sizeStackSystem_C0;         /* 0x341C6000: start of program data                        */
linker_lnPrgmData           = config_sizeData;                                              /* Length of program data                                   */

linker_stLCD_F_BUFFER       = linker_stHeap + linker_lnHeap;                                /* 0x34242000: Privileged/User LCD Frame Buffer             */
linker_lnLCD_F_BUFFER       = 1500K;                                                        /* Length of the RAM                                        */

/* IMPORTANT:                                               */
/* equates necessary for the arm_v8 MPU regions             */
/* for the arm_v8 MPU the regions have to be 32-B aligned   */

linker_ST_RAM_INT_1         = stm_stAXISRAM1;                                               /* 0x34000000: Privileged/User RAM                          */
linker_EN_RAM_INT_1         = stm_stAXISRAM1 + stm_lnAXISRAM1 - 1;                          /* 0x340FFFFF: 1800-K                                       */

linker_ST_RAM_INT_2         = linker_lowStackFirst_C0;                                      /* 0x341C2000: Privileged/User RAM                          */
linker_EN_RAM_INT_2         = linker_stHeap + linker_lnHeap - 1;                             /* 0x34241FFF: 512-K                                        */

linker_ST_RAM_INT_3         = linker_stLCD_F_BUFFER;                                        /* 0x34242000: Privileged/User RAM                          */
linker_EN_RAM_INT_3         = linker_stLCD_F_BUFFER + 1500K - 1;                            /* 0x343B8FFF: 2816-K                                       */

linker_ST_APSRAM            = linker_stUMemo;                                               /* 0x90000000: Privileged/User RAM                          */
linker_EN_APSRAM            = linker_stUMemo + linker_lnUMemo - 1;                          /* 0x90FFFFFF: 512-K, the user memory                       */

linker_ST_OCTOFLASH         = linker_stExtFlash;                                            /* 0x70000000: Privileged/User RAM                          */
linker_EN_OCTOFLASH         = linker_stExtFlash + linker_lnExtFlash - 1;                    /* 0x77FFFFFF: 128-M                                        */

MEMORY {
    prgm_code (rwx) : ORIGIN = linker_stPrgmCode, LENGTH = linker_lnPrgmCode
    prgm_data (rwx) : ORIGIN = linker_stPrgmData, LENGTH = linker_lnPrgmData
}

INCLUDE     system_p.ld
