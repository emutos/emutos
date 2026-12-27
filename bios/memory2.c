/*
 * memory2.c - Memory functions
 *
 * Copyright (C) 2016-2022 The EmuTOS development team
 *
 * Authors:
 *  VRI   Vincent Rivière
 *
 * This file is distributed under the GPL, version 2 or at your
 * option any later version.  See doc/license.txt for details.
 */

/* #define ENABLE_KDEBUG */

#include "emutos.h"
#include "asm.h"
#include "memory.h"
#include "tosvars.h"
#include "machine.h"
#include "has.h"
#include "cookie.h"
#include "biosext.h"    /* for cache control routines */
#include "bios.h"
#include "vectors.h"
#include "../bdos/bdosstub.h"
#include "amiga.h"
#include "string.h"
#include "nls.h"
#include "processor.h"
#include "initinfo.h"
#include "lineavars.h"
#include "kprint.h"

UBYTE meminit_flags;

#if CONF_WITH_TTRAM

/* Detect hardware TT-RAM size */
static ULONG detect_ttram_size(void)
{
#if CONF_TTRAM_SIZE
    /* Fixed-size TT-RAM */
    return CONF_TTRAM_SIZE;
#else
    volatile UBYTE *addr;
    volatile UBYTE *const memdetect_start = TTRAM_START + 1024UL*1024 - 1;

    /* By design, TT-RAM is always in 32-bit address space */
    if (!IS_BUS32)
        return 0;

    /* Special note for TT: we can safely use the TT-RAM here, as the refresh
     * rate has already been set in memconf(). */

    /* Detect TT-RAM size. Assume that the size is always a multiple of 1 MB.
     * Try to read the last byte of each TT-RAM megabyte. If it does not cause
     * a Bus Error, write a value to check memory exists and is not mirrored.
     * The check for mirrored TT-RAM is needed on the FRAK/2 (PAK3 add-on).
     * We artificially limit TT-RAM detection to positive addresses to avoid
     * shocking BDOS. */
    for (addr = memdetect_start;
        (long)addr > 0; addr += 1024UL*1024)
    {
        /* Write unique test pattern to first MB to enable mirror test */
        const UBYTE pat  = (addr == memdetect_start)? 0x21 : 0x12;
        const UBYTE pat2 = 0x34;

        /* First check for bus error, then try writing to memory and
         * reading back. */
        if (!check_read_byte((long)addr))
            break;

        *addr     = pat;
        *(addr-1) = pat2;
        invalidate_data_cache((UBYTE *)(addr-1), 2);
        invalidate_data_cache((UBYTE *)(memdetect_start-1), 2);
        if ((*addr != pat) || (*(addr-1) != pat2))
            break;
        /* If the value written was mirrored into the first MB of TT-RAM,
         * the end of actual TT-RAM has been reached. */
        if (*memdetect_start == 0x12)
            break;

    }

    /* Valid TT-RAM stops at the beginning of current megabyte */
    return ((ULONG)addr & 0xfff00000) - (ULONG)TTRAM_START;
#endif /* !CONF_TTRAM_SIZE */
}

#endif /* CONF_WITH_TTRAM */

/* Detect TT-RAM and set ramtop/ramvalid */
void ttram_detect(void)
{
#if CONF_WITH_TTRAM
    if (ramvalid == RAMVALID_MAGIC)
    {
        /* Previous TT-RAM settings were valid. */
        if (ramtop != NULL)
        {
            /* There was some TT-RAM. Be sure it is still valid.
             * TT-RAM may disappear on CT60, after reset into 68030 mode. */
            if (ramtop < (TTRAM_START + 1)
                || !IS_BUS32
#if CONF_WITH_BUS_ERROR
                || !check_read_byte((long)TTRAM_START) /* First byte */
                || !check_read_byte((long)(ramtop - 1)) /* Last byte */
#endif
            ) {
                /* Previous TT-RAM settings aren't valid any more */
                ramtop = NULL;
            }
        }
    }
    else
    {
        /* Previous TT-RAM settings were invalid, detect them now. */
        ULONG ttram_size = detect_ttram_size();

        if (ttram_size)
            ramtop = TTRAM_START + ttram_size;
        else
            ramtop = NULL;

        /* Always validate ramvalid even if ramtop == 0, like TOS 1.6+ */
        ramvalid = RAMVALID_MAGIC;
    }
#else
    /* Force no TT-RAM */
    ramtop = NULL;
    ramvalid = RAMVALID_MAGIC;
#endif

    KDEBUG(("ttram_detect(): ramtop=%p\n", ramtop));
}

#if CONF_WITH_ALT_RAM

/* Initialize all Alt-RAM */
void altram_init(void)
{
#if CONF_WITH_STATIC_ALT_RAM && defined(STATIC_ALT_RAM_SIZE)
    KDEBUG(("xmaddalt() static adr=%p size=%ld\n",
        (UBYTE *)STATIC_ALT_RAM_ADDRESS, STATIC_ALT_RAM_SIZE));
    xmaddalt((UBYTE *)STATIC_ALT_RAM_ADDRESS, STATIC_ALT_RAM_SIZE);
    return;
#endif

#if CONF_WITH_TTRAM
    /* Add eventual TT-RAM to BDOS pool */
    if (ramtop != NULL)
        xmaddalt(TTRAM_START, ramtop - TTRAM_START);
#endif

#if CONF_WITH_MONSTER
    /* Add MonSTer Alt-RAM detected in machine.c */
    if (has_monster)
    {
        /* Dummy read from MonSTer register to initiate write sequence. */
        unsigned short monster_reg = *(volatile unsigned short *)MONSTER_REG;

        /* Only enable 6Mb when on a Mega STE due to address conflict with
           VME bus. Todo: This should be made configurable. */
        if (cookie_mch == MCH_MSTE)
            monster_reg = 6;
        else
            monster_reg = 8;

        /* Register write sequence: read - write - write */
        *(volatile unsigned short *)MONSTER_REG = monster_reg;
        *(volatile unsigned short *)MONSTER_REG = monster_reg;
        KDEBUG(("xmaddalt()\n"));
        xmaddalt((UBYTE *)0x400000L, monster_reg*0x100000L);
    }
#endif

#if CONF_WITH_MAGNUM
    /* Size and add Magnum Alt-RAM. The Magnum is detected in machine.c. */
    if (has_magnum)
    {
        unsigned short magnum_ram;
        const unsigned short magnum_check1 = 0x55AA;
        const unsigned short magnum_check2 = 0xAA55;

        if (!HAS_NOVA && check_read_byte(0xC00000))
        {
            /*
             * If a 16 MB SIMM is installed, only 10 MB can be used.
             * If Nova/Vofa is installed that also uses address 0xC00000
             * in the ST/STE, at most 8 MB of Magnum Alt-RAM can be used.
             */
            magnum_ram = 10;
        }
        else if (check_read_byte(0x800000))
        {
            magnum_ram = 8;
        }
        else
        {
            /* detect_magnum() has already checked at address 0x400000. */
            magnum_ram = 4;
        }

        /* Only enable 6 MB on a Mega STE due to address conflict with
           VME bus. */
        if ((cookie_mch == MCH_MSTE) && (magnum_ram > 6))
            magnum_ram = 6;

        /* Due to its HW design, when no SIMM is inserted at all, the
           Magnum will report 8 MB of RAM. Thus, do a sanity check. */
        *((volatile short *)0x400000L) = magnum_check1;
        *((volatile short *)0x400002L) = magnum_check2;
        if (*((volatile short *)0x400000L) != magnum_check1)
            magnum_ram = 0;

        KDEBUG(("xmaddalt()\n"));
        xmaddalt((UBYTE *)0x400000L, magnum_ram*0x100000L);
    }
#endif  /* CONF_WITH_MAGNUM */

#ifdef MACHINE_AMIGA
    KDEBUG(("amiga_add_alt_ram()\n"));
    amiga_add_alt_ram();
#endif
}

#endif /* CONF_WITH_ALT_RAM */

#if CONF_WITH_MEMORY_TEST

/* size of ST-RAM in bytes */
#define phystop_size()  ((ULONG)phystop)

/*
 * The memory test draws the EmuTOS logo in black and fills it from left to
 * right as RAM is tested: green where good, red where bad.  In monochrome,
 * untested parts are dotted, good parts solid and bad parts crossed out.
 * Below it are the machine, the address under test and what failed.
 */

#define CHUNK_SIZE      0x4000L     /* bytes tested between screen updates */
#define MAX_REPORTS     8           /* failure lines shown */
#define LOGO_TOP        1           /* screen row of the logo */
#define INFO_TOP        (LOGO_TOP+LOGO_HEIGHT+1)
#define REPORT_TOP      (INFO_TOP+5)

#define CELL_WAIT       0
#define CELL_GOOD       1
#define CELL_BAD        2

static struct {
    ULONG total;        /* bytes to test */
    ULONG done;         /* bytes tested */
    WORD column;        /* next logo column to complete */
    WORD left;          /* screen column of the logo */
    BOOL column_bad;    /* a fault in the current logo column */
    ULONG bad_start;    /* banks with an address line fault: all of */
    ULONG bad_end;      /*  their memory is shown as bad            */
    WORD faults;        /* failures found */
} mt;

/* draw one column of the logo in the given state */
static void draw_column(WORD col, WORD state)
{
    WORD row;

    for (row = 0; row < LOGO_HEIGHT; row++)
    {
        if (emutos_logo[row][col] == ' ')
            continue;
        cprintf("\033Y%c%c", 32 + LOGO_TOP + row, 32 + mt.left + col);
        if (v_planes == 1)
        {
            if (state == CELL_GOOD)
                cprintf("\033p \033q");
            else
                cprintf((state == CELL_BAD) ? "X" : ".");
        }
        else
        {
            WORD color = (state == CELL_GOOD) ? 2 : (state == CELL_BAD) ? 1 : 15;
            cprintf("\033c%c \033c ", 32 + color);
        }
    }
}

/* the state to draw the current logo column in, once it is complete */
static WORD column_state(void)
{
    ULONG width = mt.total / LOGO_WIDTH;
    ULONG start = mt.column * width;

    if (mt.column_bad || ((start < mt.bad_end) && (start + width > mt.bad_start)))
        return CELL_BAD;

    return CELL_GOOD;
}

/* move to a new failure line; returns FALSE when the list is full */
static BOOL report_line(void)
{
    if (mt.faults++ >= MAX_REPORTS)
        return FALSE;
    cprintf("\033Y%c%c", 32 + REPORT_TOP + mt.faults - 1, 32);

    return TRUE;
}

/*
 * return the size of the first ST-RAM bank, or 'size' if unknown
 */
static ULONG bank0_size(ULONG size)
{
    ULONG bank0;
    WORD conf;

    if ((cookie_mch != MCH_ST) && (cookie_mch != MCH_STE) && (cookie_mch != MCH_MSTE))
        return size;

    conf = (*(volatile UBYTE *)0xffff8001L >> 2) & 3;
    bank0 = (conf == 0) ? 0x20000L : (conf == 1) ? 0x80000L : 0x200000L;

    return (bank0 < size) ? bank0 : size;
}

/* show which data lines failed, and where */
static void report_data(ULONG *where, ULONG bits)
{
    UWORD lanes = HIWORD(bits) | LOWORD(bits);
    ULONG address = (ULONG)where;
    WORD i, shown;

    if (!report_line())
        return;

    cprintf("$%06lx data", address);
    for (i = 0, shown = 0; i < 16; i++)
    {
        if (!(lanes & (1U << i)))
            continue;
        if (shown++ == 3)
        {
            cprintf(" +");
            break;
        }
        cprintf(" D%d", i);
    }
    if (address < phystop_size())
    {
        cprintf(" bank %d", address < bank0_size(phystop_size()) ? 0 : 1);
        cprintf(!(lanes & 0xff00) ? " low" : !(lanes & 0x00ff) ? " high" : " both");
    }
}

/*
 * Check the address lines of one bank of ST-RAM: an address with one line set
 * must not reach the same cell as the base, nor as another such address
 */
static void test_address_lines(WORD bank, ULONG base, ULONG size)
{
    ULONG bit, other;
    WORD i;
    BOOL bad;

    /*
     * the anchor has two address bits set, so that flipping any one line never
     * gives $0-$f, where a write would cause a bus error
     */
    base += 48;
    for (i = 1, bit = 2; bit < size; i++, bit <<= 1)
    {
        bad = memtest_aliased((UWORD *)base, (UWORD *)(base ^ bit));
        for (other = 2; !bad && (other < bit); other <<= 1)
            bad = memtest_aliased((UWORD *)(base ^ other), (UWORD *)(base ^ bit));
        if (bad)
        {
            if (mt.bad_end == 0)
                mt.bad_start = base - 48;
            mt.bad_end = base - 48 + size;
            if (report_line())
                cprintf("Address line A%d fault, bank %d", i, bank);
        }
    }
}

/*
 * test one contiguous area of RAM, updating the logo as it goes
 *
 * returns FALSE if the user aborted the test
 */
static BOOL test_area(ULONG start, ULONG end)
{
    ULONG address, next, *where, bits;

    for (address = start; address < end; address = next)
    {
        next = address + CHUNK_SIZE;
        if (next > end)
            next = end;

        cprintf("\033Y%c%c$%06lx", 32 + INFO_TOP + 3, 32 + mt.left + 8, address);

        where = NULL;
        bits = 0;
        /* the first 8 bytes of address space are ROM, and can't be written */
        memtest_range((ULONG *)(address ? address : 16),
                      (next - (address ? address : 16)) >> 4, &bits, &where);
        if (where)
        {
            report_data(where, bits);
            mt.column_bad = TRUE;
        }

        /* show red as soon as it is known, and fill completed columns */
        mt.done += next - address;
        if ((mt.column < LOGO_WIDTH) && (column_state() == CELL_BAD))
            draw_column(mt.column, CELL_BAD);
        while ((mt.column < LOGO_WIDTH)
            && ((mt.column + 1) * (mt.total / LOGO_WIDTH) <= mt.done))
        {
            draw_column(mt.column, column_state());
            mt.column++;
            mt.column_bad = FALSE;
        }

        if (bconstat(2))    /* abort */
        {
            bconin(2);
            return FALSE;
        }
    }

    return TRUE;
}

/*
 * On the 68030 and later, and on ColdFire, the processor may be relying
 * on tables in the memory that EmuTOS is using, so that part is not tested.
 * ColdFire builds do not set mcpu.
 */
#ifdef __mcoldfire__
# define PROTECT_SYSTEM_RAM     1
#else
# define PROTECT_SYSTEM_RAM     (mcpu >= 30)
#endif

/*
 * perform a memory test with visual feedback and the option to abort
 *
 * The contents of memory are preserved, so all of ST-RAM is tested, including
 * the parts in use.  Processors of 68030 and above may keep MMU tables in the
 * low part of ST-RAM, so there only the free memory is tested.  TT-RAM is
 * tested after ST-RAM.  Failures are listed with their address and the data or
 * address lines involved, and are left on screen until a key is pressed.
 *
 * returns MEMTEST_OK, MEMTEST_FAILED or MEMTEST_ABORTED
 */
WORD memory_test(void)
{
    ULONG st_start = 0, st_end = phystop_size();
    ULONG tt_size = 0;
    ULONG bank0;
    WORD col, result;
    BOOL finished;
#if CONF_WITH_CACHE_CONTROL
    WORD cache_state;
#endif

    if (PROTECT_SYSTEM_RAM)
    {
        st_start = ((ULONG)membot + 15) & ~15UL;
        st_end = (ULONG)memtop & ~15UL;
    }
#if CONF_WITH_TTRAM
    if (ramtop)
        tt_size = ramtop - TTRAM_START;
#endif

    bzero(&mt, sizeof(mt));
    mt.total = (st_end - st_start) + tt_size;
    mt.left = (v_cel_mx + 1 - LOGO_WIDTH) / 2;

    cprintf("\033E\033f");      /* clear screen, hide the cursor */
    for (col = 0; col < LOGO_WIDTH; col++)
        draw_column(col, CELL_WAIT);
#ifdef __mcoldfire__
    cprintf("\033Y%c%c%s, ColdFire", 32 + INFO_TOP, 32 + mt.left, machine_name());
#else
    cprintf("\033Y%c%c%s, 680%02ld", 32 + INFO_TOP, 32 + mt.left, machine_name(), mcpu);
#endif
    cprintf("\033Y%c%cST-RAM %ld KB", 32 + INFO_TOP + 1, 32 + mt.left, (LONG)(phystop_size() >> 10));
    if (tt_size)
        cprintf(", TT-RAM %ld KB", (LONG)(tt_size >> 10));
    cprintf("\033Y%c%cTesting", 32 + INFO_TOP + 3, 32 + mt.left);

#if CONF_WITH_CACHE_CONTROL
    cache_state = get_cache();
    set_cache(0);               /* we must read the RAM, not the cache */
#endif

    if (st_start == 0)
    {
        bank0 = bank0_size(st_end);
        test_address_lines(0, 0, bank0);
        if (st_end > bank0)
            test_address_lines(1, bank0, st_end - bank0);
    }

    finished = test_area(st_start, st_end);
#if CONF_WITH_TTRAM
    if (finished && tt_size)
        finished = test_area((ULONG)TTRAM_START, (ULONG)TTRAM_START + tt_size);
#endif

#if CONF_WITH_CACHE_CONTROL
    set_cache(cache_state);
#endif

    if (mt.faults)
        result = MEMTEST_FAILED;
    else
        result = finished ? MEMTEST_OK : MEMTEST_ABORTED;

    cprintf("\033Y%c%c\033K", 32 + INFO_TOP + 3, 32 + mt.left);
    cprintf("%s %s", _("Memory test"), (result == MEMTEST_OK) ? _("complete")
            : (result == MEMTEST_FAILED) ? _("FAILED") : _("aborted"));
    if ((st_start != 0) && (result == MEMTEST_OK))
        cprintf(" (system RAM not tested)");

    if (result == MEMTEST_FAILED)
    {
        cprintf("\033Y%c%c%s", 32 + REPORT_TOP + MAX_REPORTS + 1, 32 + mt.left, _("Press any key to continue"));
        while (bconstat(2))
            bconin(2);
        bconin(2);
    }
    else
    {
        LONG end = hz_200 + CLOCKS_PER_SEC;
        while (hz_200 < end)
            ;
    }
    cprintf("\033E");

    return result;
}

#endif
