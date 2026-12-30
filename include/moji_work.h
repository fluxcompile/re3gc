#ifndef MOJI_WORK_H
#define MOJI_WORK_H

/* The message and text work (mojidisp.c). */

#include "types.h"

/* Mess_flg bits */
#define MESSF_CLOSED 0x40 /* the message was closed with the action button, which is still held */
#define MESSF_ACTIVE 0x80 /* a message is on screen */

typedef struct MOJI_GX_WORK {
  uchar Tpage[0x10][0x10];        /* 0x0 */
  uchar Sprt8_work[2][0x800];     /* 0x100, 0x100 sprites of 0x10 per frame buffer */
  uchar Sprt_work[2][0x3200];     /* 0x1100, 0x280 sprites of 0x14 per frame buffer */
  ulong pSprt_keep8;              /* 0x7500 */
  ulong pSprt_keep14;             /* 0x7504 */
  uchar unk7508[2][4][0x18];      /* 0x7508, POLY_F4 box per frame buffer */
  uchar Mess_flg;                 /* 0x75C8 */
  uchar Print_mode;               /* 0x75C9, set by Print_mode_set */
  uchar Mess_cnt;                 /* 0x75CA */
  uchar Mess_item;                /* 0x75CB */
  uchar Mcol_init;                /* 0x75CC */
  uchar Mcol_next;                /* 0x75CD */
  uchar Blink_cnt;                /* 0x75CE, Branch_disp blink counter */
  uchar Cut_no_save;              /* 0x75CF, saved G.Cut_no */
  uchar *pMess;                   /* 0x75D0 */
  uchar *Mess_end;                /* 0x75D4, end of the shown text */
  uchar *Mess_svp;                /* 0x75D8, return point after a name */
  ushort Mess_pos_x;              /* 0x75DC */
  ushort Mess_pos_y;              /* 0x75DE, current line y */
  ushort Mess_x;                  /* 0x75E0 */
  ushort Mess_y;                  /* 0x75E2 */
  ushort Print_attr;              /* 0x75E4 */
  ushort Mess_attr;               /* 0x75E6 */
  ulong Mess_wait;                /* 0x75E8, text speed */
  ulong Mess_time;                /* 0x75EC, wait counter */
  ulong Stop_flg;                 /* 0x75F0, copy of G.Stop_flg */
  ulong Stop_data;                /* 0x75F4 */
  char Str[0x100];                /* 0x75F8, print buffer */
  uchar unk76F8[0x85F8 - 0x76F8]; /* 0x76F8 */
} MOJI_GX_WORK;

extern MOJI_GX_WORK Moji;

#endif
