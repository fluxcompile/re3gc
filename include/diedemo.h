#ifndef DIEDEMO_H
#define DIEDEMO_H

#include "types.h"
#include "prim.h"
#include "em_work.h"
#include "room.h"

/* The "YOU DIED" sheet (a 17x17 grid) and the blood running down it. */
typedef struct DIESPR {
  ushort Rno;                     /* 0x0000 */
  short Ctr;                      /* 0x0002 */
  uchar Addpos;                   /* 0x0004 */
  uchar Addctr;                   /* 0x0005 */
  short Ctr2;                     /* 0x0006 */
  POLY_GT4 Pgt4[2][256];          /* 0x0008, one per frame buffer */
  SVECTOR Pos[17][17];            /* 0x6808 */
  short Dist[17][17];             /* 0x7110 */
  POLY_FT4 Blood[3][2][128];      /* 0x7354 */
  short Move_start;               /* 0xEB54 */
  short Free;                     /* 0xEB56 */
} DIESPR;

extern DIESPR *pDiespr;

typedef struct DIEDEMO {
  short Addpos;           /* 0x00 */
  short Free;             /* 0x02 */
  long Ctr;               /* 0x04 */
  ROOM_CUT Rcut;          /* 0x08: the camera cut the scene builds */
  long Radius;            /* 0x28 */
  short Theta;            /* 0x2C */
  ushort Prad;            /* 0x2E */
  long P_radius;          /* 0x30 */
  uchar Slow_ctr;         /* 0x34 */
  uchar S_trans_flg;      /* 0x35 */
  ushort Daddpos;         /* 0x36 */
  short Wait_ctr;         /* 0x38 */
  char Free2;             /* 0x3A: set when the sub player's sheet is loaded */
  char Jill_flg;          /* 0x3B: Nemesis killed Jill (pEnemy[1]) while the player is Carlos */
  ushort Id_ctr;          /* 0x3C */
  uchar pad3e[2];         /* 0x3E */
  long Rno;               /* 0x40 */
  long Jill_se_no;        /* 0x44 */
  struct CUTINFO *pCutinfo; /* 0x48 */
  ENEMY_WORK *pEm;        /* 0x4C */
  uchar pad50[4];         /* 0x50 */
  ushort Fade_parts;      /* 0x54 */
  ushort Fade_rgb;        /* 0x56 */
} DIEDEMO;

extern DIEDEMO Diedemo;

void Die_spr_init(void);
void Die_spr_move(void);
void Die_spr_move_init(void);
void Die_spr_move_main(void);
void Die_spr_move_hold(void);
void Die_spr_move_erase(void);
void Die_spr_move_end(void);
void Die_spr_load(void);
void Die_demo_init(void);
void Die_demo(void);
extern void (*pDie_spr_tbl[4])(void);

#endif
