#ifndef GAME_DATA_H
#define GAME_DATA_H

/* Data tables and small variables shared by game units that have no better header. */

#include "types.h"

extern uchar Free_work_buf[0x3B2D0];
/* The scene work area, carved from the top of the free work buffer; the background image sits below
   it. Units load files to BG_ADR + 0x9EC and keep data at WORK_TOP - 0x2C00. */
#define WORK_TOP ((uchar *)((ulong)Free_work_buf + 0x1e0000))
#define BG_ADR ((uchar *)((ulong)WORK_TOP - 0x60000))
extern signed char Sin8_tbl[0x106];
/* Player hit-shape table, indexed by enemy Id (pl_mv05.c, 64 entries). */
extern void *Aim_dat_tbl[16];
/* 4 bytes per item. */
extern uchar Item_data_tbl[0x2B0];
/* Rnd seed (sub.c), 8 bytes; only the first word is used. */
extern ulong Random[2];

#endif
