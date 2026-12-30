#ifndef SELECT_H
#define SELECT_H

#include "types.h"
#include "prim.h"

/* The sprites and model tables of the two select screens (select.c, jill_sel.c). */

/* A sprite table entry (Sel_spr_set, Jill_spr_set). */
typedef struct SEL_SP_TBL {
  short X;                  /* 0x0 */
  short Y;                  /* 0x2 */
  short W;                  /* 0x4 */
  short H;                  /* 0x6 */
  uchar U;                  /* 0x8 */
  uchar V;                  /* 0x9 */
  uchar Abe;                /* 0xA, 1 semi-transparent */
  uchar Abr;                /* 0xB */
  uchar Ofs_x;              /* 0xC */
  uchar Ofs_y;              /* 0xD */
} SEL_SP_TBL;

/* A 0x50-byte sprite entry, two packets per frame buffer. */
typedef struct SEL_SP {
  uchar Flg;                /* 0x00 */
  uchar Timer;              /* 0x01 */
  uchar Ofs_x;              /* 0x02 */
  uchar Ofs_y;              /* 0x03 */
  uchar Mode;               /* 0x04 */
  uchar pad5[3];
  short X;                  /* 0x08 */
  short Y;                  /* 0x0A */
  SPRT Sp[2];               /* 0x0C */
  DR_MODE Dm[2];            /* 0x34 */
  struct SEL_SP *pParent;   /* 0x4C */
} SEL_SP;

/* A model table entry (one per character or costume). */
typedef struct SEL_MODEL {
  uchar Id;                 /* 0x00 */
  uchar Type;               /* 0x01 */
  short Pos_x;              /* 0x02 */
  short Pos_y;              /* 0x04 */
  short Pos_z;              /* 0x06 */
  short pad8;               /* 0x08 */
  short Cdir_x;             /* 0x0A */
  short Cdir_y;             /* 0x0C */
  short Cdir_z;             /* 0x0E */
  short pad10[2];           /* 0x10 */
  ulong Rgb;                /* 0x14 */
  short Parts0_pos_y;       /* 0x18 */
  short pad1A;              /* 0x1A */
} SEL_MODEL;

void Sel_main(void);

extern uchar Spu_rev_work[0x4844];
extern uchar Spu_main_vb[0x38800];
extern uchar Spu_door_vb[0x5370];
extern uchar Spu_enem_vb[0x1F9FC];
extern uchar Spu_room_vb[0x9E14];
extern uchar Spu_arms_vb[0x8CA0];
extern uchar Spu_core_vb[0xA780];
extern uchar Spu_ram[0x1020];

#endif
