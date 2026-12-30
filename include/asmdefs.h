/*
 * asmdefs.h - definitions to include in top of all assembler files
 *
 * Copyright (C) 2001-2025 The EmuTOS development team
 *
 * Authors:
 *  LVL   Laurent Vogel
 *
 * This file is distributed under the GPL, version 2 or at your
 * option any later version.  See doc/license.txt for details.
 */

/* this symbol will be defined in all ASM source.
 * use it to filter out definitions that would generate syntax
 * errors in asm.
 */
#define ASM_SOURCE

/* general-purpose configuration file */
#include "config.h"

#if CONF_WITH_ADVANCED_CPU

/* generate constants for opcodes that are 68010 and above */
#define MOVEW_CCR_D0        .dc.w 0x42c0            /* 68010-68060 */

#define MOVEC_CACR_D0       .dc.l 0x4e7a0002        /* 68020-68060 */
#define MOVEC_CACR_D1       .dc.l 0x4e7a1002

#define MOVEC_PCR_D0        .dc.l 0x4e7a0808        /* 68060 */
#define MOVEC_PCR_D1        .dc.l 0x4e7a1808
#define MOVEC_PCR_D2        .dc.l 0x4e7a2808

#define MOVEC_D0_CACR       .dc.l 0x4e7b0002        /* 68020-68060 */
#define MOVEC_D1_CACR       .dc.l 0x4e7b1002
#define MOVEC_D2_CACR       .dc.l 0x4e7b2002

#define MOVEC_D0_VBR        .dc.l 0x4e7b0801        /* 68010-68060 */
#define MOVEC_D0_CAAR       .dc.l 0x4e7b0802        /* 68020-68030 */
#define MOVEC_D0_PCR        .dc.l 0x4e7b0808        /* 68060 */
#define MOVEC_D2_PCR        .dc.l 0x4e7b2808        /* 68060 */

#define MOVEC_D0_TC         .dc.l 0x4e7b0003        /* 68040-68060 (except 68ec040) */
#define MOVEC_D0_ITT0       .dc.l 0x4e7b0004        /* 68040-68060 */
#define MOVEC_D0_ITT1       .dc.l 0x4e7b0005        /* 68040-68060 */
#define MOVEC_D0_DTT0       .dc.l 0x4e7b0006        /* 68040-68060 */
#define MOVEC_D0_DTT1       .dc.l 0x4e7b0007        /* 68040-68060 */

#define PMOVE_FROM_TC(addr) .dc.l 0xf0394200,addr   /* 68030 (except 68ec030) */

#define PMOVE_TO_TC(addr)   .dc.l 0xf0394000,addr   /* 68030 (except 68ec030) */
#define PMOVE_TO_CRP(addr)  .dc.l 0xf0394c00,addr   /* 68030 (except 68ec030) */
#define PMOVE_TO_TTR0(addr) .dc.l 0xf0390800,addr   /* 68030 */
#define PMOVE_TO_TTR1(addr) .dc.l 0xf0390c00,addr   /* 68030 */

#define PMOVE_A0_TC         .dc.l 0xf0104000        /* 68030 (except 68ec030) */
#define PMOVE_A0_TTR0       .dc.l 0xf0100800        /* 68030 */
#define PMOVE_A0_TTR1       .dc.l 0xf0100c00        /* 68030 */

#define FNOP                .dc.l 0xf2800000        /* 6888X, 68040-68060 (except 68ec040/68ec060) */
#define FSAVE_MINUS_SP      .dc.w 0xf327            /* 6888X, 68040-68060 (except 68ec040/68ec060) */
#define FRESTORE_SP_PLUS    .dc.w 0xf35f            /* 6888X, 68040-68060 (except 68ec040/68ec060) */

#define CPUSHA_DC           .dc.w 0xf478            /* 68040-68060 */
#define CPUSHA_BC           .dc.w 0xf4f8            /* 68040-68060 */
#define CINVA_DC            .dc.w 0xf458            /* 68040-68060 */
#define CINVA_IC            .dc.w 0xf498            /* 68040-68060 */
#define CINVA_BC            .dc.w 0xf4d8            /* 68040-68060 */

#define ADDIWL_0_A0         .dc.l 0x06d00000        /* 68080 */

#endif /* CONF_WITH_ADVANCED_CPU */

/* Read-only data section */
#ifdef __ELF__
/* ELF objects have real support for .rodata */
#define SECTION_RODATA .section .rodata
#else
/* a.out objects have no .rodata section, default to .text */
#define SECTION_RODATA .text
#endif

/* Pseudo-ops not yet understood by gas */
#define jhs jcc
#define jlo jcs
