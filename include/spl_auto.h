#ifndef SPL_AUTO_H
#define SPL_AUTO_H

#include "types.h"

struct ENEMY_WORK;

/* ENEMY_WORK.Free as the sub players use it. */
typedef struct SPL_FREE {
  short Dest_x;       /* 0x00 */
  short Dest_z;       /* 0x02 */
  ushort Move_flg;    /* 0x04: MOVEF_* */
  ushort Dest_ll;     /* 0x06 */
  short Sake_dir;     /* 0x08 */
  uchar padA;         /* 0x0A */
  uchar Em_pos_flg;   /* 0x0B */
  short Sake_timer;   /* 0x0C */
  short Back_spd;     /* 0x0E */
  short pad10;        /* 0x10 */
  uchar Wait_timer;   /* 0x12 */
  uchar unk13;        /* 0x13 */
  ushort Spl_flg;     /* 0x14: SPL_FLG_* */
} SPL_FREE;

#define SPL_FP(pEm) ((SPL_FREE *)&(pEm)->Free)

/* SPL_FREE.Move_flg bits */
#define MOVEF_ST_POS_MASK 0x3     /* Dest: 0 at the player's side, 2 behind */
#define MOVEF_UNSTICK 0x1000      /* walks along Sake_dir for Sake_timer ticks, to get off a wall */
#define MOVEF_KEEP_FIRING 0x4000  /* the last shot hit; clear: lowers the weapon */
#define MOVEF_TYPE_CHANGED 0x8000 /* Type changed at the last check */

/* SPL_FREE.Spl_flg bits */
#define SPL_FLG_LEFT 0x2   /* AIDA_MV_AVOID: seen facing the enemy, goes to its left; clear: right */

void Spl_Auto(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_Root_ck_sys(struct ENEMY_WORK *pEm);
void Spl_Damage(struct ENEMY_WORK *pEm);
void Spl_Die(struct ENEMY_WORK *pEm);
void Spl_Dead(struct ENEMY_WORK *pEm);
ulong Spl_life_down(long Down_life, ulong Mode);
void Spl_fire_handgun(struct ENEMY_WORK *pEm);
void Spl_fire_rifle(struct ENEMY_WORK *pEm);

extern uchar Spl_life_lv;

#endif
