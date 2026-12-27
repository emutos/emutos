/*
 * memory.h - Memory functions
 *
 * Copyright (C) 2016-2022 The EmuTOS development team
 *
 * Authors:
 *  VRI   Vincent Rivière
 *
 * This file is distributed under the GPL, version 2 or at your
 * option any later version.  See doc/license.txt for details.
 */

#ifndef MEMORY_H
#define MEMORY_H

/* Bit definitions for meminit_flags */

#define MEMINIT_BIT_FIRST_BOOT 0
/* If this bit is set, this means it is the first time that this EmuTOS
 * instance is run. This is always true for a cold boot from ROM. This is
 * always false for a reset. If EmuTOS lives in RAM, it is only true the first
 * time it is run. */

#if CONF_WITH_FALCON_MMU
# define MEMINIT_BIT_FALCON_MMU 1 /* This machine has Falcon MMU */
#endif

#if CONF_WITH_TT_MMU
# define MEMINIT_BIT_TT_MMU 2 /* This machine has TT MMU */
#endif

#ifndef ASM_SOURCE

void ttram_detect(void);

#if CONF_WITH_ALT_RAM

void altram_init(void);

#endif /* CONF_WITH_ALT_RAM */

#if CONF_WITH_MEMORY_TEST
#define MEMTEST_OK          0       /* results of memory_test() */
#define MEMTEST_FAILED      1
#define MEMTEST_ABORTED     2

WORD memory_test(void);
void memtest_range(ULONG *start, LONG units, ULONG *bits, ULONG **where);  /* in memtest.S */
WORD memtest_aliased(UWORD *a, UWORD *b);                                  /* in memtest.S */
#endif

/* These flags will be set up early by meminit() */
extern UBYTE meminit_flags;
#define MEMINIT_FIRST_BOOT (1 << MEMINIT_BIT_FIRST_BOOT)

#if CONF_WITH_FALCON_MMU
# define MEMINIT_FALCON_MMU (1 << MEMINIT_BIT_FALCON_MMU)
#endif

#if CONF_WITH_TT_MMU
# define MEMINIT_TT_MMU (1 << MEMINIT_BIT_TT_MMU)
#endif

#endif /* ASM_SOURCE */

#endif /* MEMORY_H */
