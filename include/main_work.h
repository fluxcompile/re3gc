#ifndef MAIN_WORK_H
#define MAIN_WORK_H

/* The main work (Main, 0x374 bytes). */

#include "types.h"
#include "prim.h"

typedef struct MAIN_PRIM {
  uchar tag[4];
  uchar r0, g0, b0, code;
  short x0, y0, w, h;
} MAIN_PRIM;

/* One per draw buffer, stride 0x124. */
typedef struct MAIN_DB {
  uchar pad0[0xA];
  short Ofs_y;            /* 0x00A */
  uchar padC[0x16 - 0xC];
  uchar Dtd;              /* 0x016 */
  uchar Dfe;              /* 0x017 */
  uchar pad18[0x5E - 0x18];
  short Disp_y;           /* 0x05E */
  short Width;            /* 0x060, set by the movie player */
  uchar pad62[0xD4 - 0x62];
  ulong Bg_tag;           /* 0x0D4 */
  uchar Bg_rgb[4];        /* 0x0D8: r, g, b */
  ulong Bg_xy;            /* 0x0DC */
  ulong Bg_wh;            /* 0x0E0 */
  MAIN_PRIM Curtain[2];   /* 0x0E4: the curtain bars */
  MAIN_PRIM Bg;           /* 0x104: the BG fill */
  DR_TPAGE Curtain_tp;    /* 0x114 */
  DR_TPAGE Bg_tp;         /* 0x11C */
} MAIN_DB;

typedef struct MAIN_FADE {
  uchar Rtn;              /* 0x0: 0 when off */
  uchar Hrate;            /* 0x1 */
  uchar Rgb0[3];          /* 0x2 */
  uchar Rgb1[3];          /* 0x5 */
  ushort Time;            /* 0x8 */
  ushort Timer;           /* 0xA */
  ulong T[2][4];          /* 0xC: fill packet per draw buffer */
  DR_TPAGE Tpage[2];      /* 0x2C */
  short Rect[4];          /* 0x3C */
} MAIN_FADE;

/* MAIN_WORK.Ctrl_flg: OPTION controller settings */
#define CTRL_AIM_MANUAL 0x40 /* clear: AIM AUTO */
#define CTRL_RUMBLE_OFF 0x80

typedef struct MAIN_WORK {
  MAIN_DB Db[2];          /* 0x000 */
  MAIN_DB *pDb;           /* 0x248 */
  short Rect[4];          /* 0x24C */
  uchar Vloop;            /* 0x254 */
  uchar Bg_mode;          /* 0x255 */
  uchar Bg_chg_flg;       /* 0x256 */
  uchar pad257[0x259 - 0x257];
  uchar Scrl_type;        /* 0x259 */
  uchar Curtain_kido;     /* 0x25A, curtain level */
  uchar Warning_flg;      /* 0x25B, set around the warning screen */
  uchar Padoff_stop_flg;  /* 0x25C */
  uchar Key_idx;          /* 0x25D */
  uchar Ctrl_flg;         /* 0x25E, CTRL_* */
  uchar pad25F[0x260 - 0x25F];
  ulong Status_flg_old;   /* 0x260 */
  MAIN_FADE Fade[4];      /* 0x264 */
} MAIN_WORK;

extern MAIN_WORK Main;

#endif
