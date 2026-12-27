/*
 * initinfo.h - Info screen at startup
 *
 * Copyright (C) 2001-2021 by Authors:
 *
 * Authors:
 *  MAD     Martin Doering
 *
 * This file is distributed under the GPL, version 2 or at your
 * option any later version.  See doc/license.txt for details.
 */



#ifndef INITINFO_H
#define INITINFO_H

#define LOGO_WIDTH  34      /* must equal length of strings in EmuTOS logo */
#define LOGO_HEIGHT 5

extern const char emutos_logo[LOGO_HEIGHT][LOGO_WIDTH+1];

/*==== Prototypes =========================================================*/

WORD initinfo(ULONG *pshiftbits);
void display_startup_msg(void);

#endif /* INITINFO_H */
