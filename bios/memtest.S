/*
 * memtest.S - non-destructive RAM test primitives
 *
 * Copyright (C) 2026 The EmuTOS development team
 *
 * This file is distributed under the GPL, version 2 or at your
 * option any later version.  See doc/license.txt for details.
 *
 * Both routines keep the memory they overwrite in registers, run with
 * interrupts off and use no stack while memory holds a pattern.  So they can
 * be run on RAM which is in use: vectors, system variables, stack and screen.
 * The caller must have disabled the data cache.
 */

#include "asmdefs.h"

#if CONF_WITH_MEMORY_TEST

        .globl  _memtest_range
        .globl  _memtest_aliased

        .text

/*
 * void memtest_range(ULONG *start, LONG units, ULONG *bits, ULONG **where)
 *
 * Test 'units' (at least one) blocks of 16 bytes from 'start'.  ORs every
 * wrong data bit into *bits, and stores the address of the first bad long in
 * *where if that is NULL.  The contents of memory are preserved.
 */
_memtest_range:
        lea     -40(sp),sp
        movem.l d2-d7/a2-a3/a5-a6,(sp)
        movea.l 44(sp),a0               // a0 = start
        move.l  48(sp),d0               // units ...
        lsl.l   #4,d0
        movea.l a0,a6
        adda.l  d0,a6                   // ... a6 = end address
unit:
        move.w  sr,d6
        move.l  d6,d4
        ori.l   #0x700,d4
        move.w  d4,sr
        moveq   #0,d5                   // d5 = wrong bits in this unit
        suba.l  a5,a5                   // a5 = first bad long, or 0
        move.l  (a0),d0                 // save the contents
        move.l  4(a0),d1
        move.l  8(a0),d2
        move.l  12(a0),d3
        lea     patterns(pc),a2
pattern:
        move.l  (a2)+,d4
        jeq     restore
        movea.l a0,a1
        move.l  d4,(a1)+
        move.l  d4,(a1)+
        move.l  d4,(a1)+
        move.l  d4,(a1)+
        movea.l a0,a1
        cmp.l   (a1)+,d4
        jne     bad
        cmp.l   (a1)+,d4
        jne     bad
        cmp.l   (a1)+,d4
        jne     bad
        cmp.l   (a1)+,d4
        jeq     pattern
bad:
        movea.l a1,a5
        subq.l  #4,a5                   // the long which differed
        movea.l a0,a1
        lea     16(a0),a2
collect:
        move.l  (a1)+,d7
        eor.l   d4,d7
        or.l    d7,d5
        cmpa.l  a2,a1
        jne     collect
restore:
        move.l  d0,(a0)
        move.l  d1,4(a0)
        move.l  d2,8(a0)
        move.l  d3,12(a0)
        move.w  d6,sr
        move.l  a5,d7                   // report only after restoring, as the
        jeq     next                    // results may lie in the tested unit
        movea.l 52(sp),a1
        or.l    d5,(a1)
        movea.l 56(sp),a1
        tst.l   (a1)
        jne     next
        move.l  a5,(a1)
next:
        lea     16(a0),a0
        cmpa.l  a6,a0
        jne     unit
        movem.l (sp),d2-d7/a2-a3/a5-a6
        lea     40(sp),sp
        rts

/* complementary pairs, so every data bit is tried as 0 and as 1 */
patterns:
        .dc.l   0xAAAA5555,0x5555AAAA,0x33CC0FF0,0xCC33F00F,0

/*
 * WORD memtest_aliased(UWORD *a, UWORD *b)
 *
 * Write different words to two addresses and return 1 if 'a' then reads back
 * the word written to 'b', i.e. both addresses reach the same cell.  A bad
 * data bit reads as neither word, and is left to memtest_range() to report.
 */
_memtest_aliased:
        lea     -12(sp),sp
        movem.l d2-d4,(sp)
        movea.l 16(sp),a0
        movea.l 20(sp),a1
        moveq   #0,d0
        move.w  sr,d2
        move.l  d2,d1
        ori.l   #0x700,d1
        move.w  d1,sr
        move.w  (a0),d3
        move.w  (a1),d4
        move.w  #0x5A5A,(a0)
        move.w  #0xA5A5,(a1)
        moveq   #0,d1                   // compare as a long, as ColdFire
        move.w  (a0),d1                 //  has no compare with memory
        cmpi.l  #0xA5A5,d1
        jne     distinct
        moveq   #1,d0
distinct:
        move.w  d4,(a1)
        move.w  d3,(a0)
        move.w  d2,sr
        movem.l (sp),d2-d4
        lea     12(sp),sp
        rts

#endif /* CONF_WITH_MEMORY_TEST */
