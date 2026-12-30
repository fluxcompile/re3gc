#include "types.h"
#include "be_flg.h"
#include "byteorder.h"
#include "em_work.h"
#include "game_work.h"
#include "em_func.h"
#include "esp.h"
#include "libgte.h"
#include "sub.h"
#include "sca.h"
#include "em_id.h"

/* em37: Nemesis's tentacle (EM_TUISEKI_SYO, EM_TUISEKI12_SYO). */

/* ENEMY_WORK.Free of em37. Offsets are from the start of ENEMY_WORK. */
typedef struct EM37_FREE {
  ENEMY_WORK *pOya;      /* 0x1CC: the Nemesis it grows from */
  uchar pad1D0[2];       /* 0x1D0 */
  short Dest_size;       /* 0x1D2: the Size_y it grows or shrinks to (Em137) */
} EM37_FREE;

#define EM37_FP(pEm) ((EM37_FREE *)(pEm)->Free)

typedef void (*EM37_FN)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em37_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_Damage(void);
void Em37_Die(void);
void Em37_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern EM37_FN Em37_move_type[3];
extern EM37_FN Em37_mv[12];
extern EM37_FN Em37_sce[2];

long Em37_bleed(ENEMY_WORK *pEm);
void Em37_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em37_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em137(ENEMY_WORK *pEm);

extern void *Em37_routine_0[9];

void *Em37_routine_0[9] = {Em37_Init, Em37_Move, Em37_Damage, Em37_Die, Em37_Scenario, (void *)0x00000000, (void *)0x00000000, Em37_Dead, (void *)0x00000000};
EM37_FN Em37_move_type[3] = {Em37_move, Em37_move, Em37_move};
EM37_FN Em37_mv[12] = {Em37_mv00, Em37_mv01, Em37_mv02, Em37_mv03, Em37_mv04, Em37_mv05, Em37_mv06, Em37_mv07, Em37_mv08, Em37_mv09, Em37_mv0a, Em37_mv0b};
#pragma explicit_zero_data on
EM37_FN Em37_sce[2] = {0, 0};
#pragma explicit_zero_data reset

void Em137(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long n;
  short g;

  ((EM37_FN)Em37_routine_0[pEm->Routine_0])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  if ((pEm->Type & TYPE_KIND_MASK) != EM37_TYPE_LOOSE) {
    pP = pEm->pSin_parts_ptr;
    pEm->Pos_x = pP->Workm.t[0];
    pEm->Pos_y = pP->Workm.t[1];
    pEm->Pos_z = pP->Workm.t[2];
    if (pEm->Routine_1 != 0xB) {
      pP->Pos_x = -19;
      pP->Pos_y = 210;
      pP->Pos_z = 120;
      pP->Old_x = -19;
      pP->Old_y = 210;
      pP->Old_z = 120;
    }
    pP = pEm->pSin_parts_ptr + 1;
    if (EM37_FP(pEm)->Dest_size != (pP - 1)->Size_y) {
      if (EM37_FP(pEm)->Dest_size < (pP - 1)->Size_y) {
        (pP - 1)->Size_y -= pEm->Spd_x + 0xC0;
        if (EM37_FP(pEm)->Dest_size >= (pP - 1)->Size_y) {
          (pP - 1)->Size_y = EM37_FP(pEm)->Dest_size;
        }
      } else {
        (pP - 1)->Size_y += pEm->Spd_x + 0x10E;
        if (EM37_FP(pEm)->Dest_size <= (pP - 1)->Size_y) {
          (pP - 1)->Size_y = EM37_FP(pEm)->Dest_size;
        }
      }
      Em37_bleed(pEm);
    }
    n = 0;
    g = Sca_get_ground((VECTOR *)&pP[2].Workm.t, 500, 0x2000, 0);
    if (g < pP[2].Workm.t[1]) {
      n++;
    }
    g = Sca_get_ground((VECTOR *)&pP[4].Workm.t, 500, 0x2000, 0);
    if (g < pP[4].Workm.t[1]) {
      n++;
    }
    if (EM37_FP(pEm)->pOya->Damage_cnt & DAMAGE_LOCK) {
      n = 0;
    }
    (pP - 1)->Size_y -= n * 0xC0;
    if ((pP - 1)->Size_y < 0) {
      (pP - 1)->Size_y = 0;
    }
    pP->Size_y = (pP - 1)->Size_y;
    (pP + 1)->Size_y = (pP - 1)->Size_y;
    pP->Pos_y = (pP - 1)->Size_y * 0x139 / 0x1000;
    pP[1].Pos_y = pP->Size_y * 0x269 / 0x1000;
    pP[2].Pos_y = (pP + 1)->Size_y * 0x2DA / 0x1000;
    if (EM37_FP(pEm)->pOya->Id == EM_TUISEKI12) {
      pP = pEm->pSin_parts_ptr + 3;
      pP->Size_y = (pP - 1)->Size_y;
      (pP + 1)->Size_y = (pP - 1)->Size_y;
      (pP + 2)->Size_y = (pP - 1)->Size_y;
      pP[1].Pos_y = pP->Size_y * 0x2A6 / 0x1000;
      pP[2].Pos_y = (pP + 1)->Size_y * 0x257 / 0x1000;
    }
  }
}

void Em37_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  GAME_WORK *pG;
  ENEMY_WORK **ppE;
  ENEMY_WORK *pE;
  PARTS_W *pP2;

  pP = pEm->pSin_parts_ptr;
  pG = &G;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Damage_cnt = DAMAGE_LOCK;
  EM37_FP(pEm)->Dest_size = 0;
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 0;
  pEm->Hit_top = 0;
  pEm->Hit_rate0 = 0;
  pEm->Hit_rate1 = 0;
  pEm->Hit_r = 0;
  pEm->unk140 = 0;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr;
  pEm->Neck_no = 0;
  pEm->Max_life = pEm->Life = -1;
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  EM37_FP(pEm)->pOya = NULL;
  ppE = &pG->pEnemy[2];
  do {
    pE = *ppE;
    if (pE->Id == EM_TUISEKI2) {
      EM37_FP(pEm)->pOya = pE;
    }
    if (pE->Id == EM_TUISEKI12) {
      EM37_FP(pEm)->pOya = pE;
    }
    ppE++;
  } while (ppE != pG->pEnemy_end);
  if (EM37_FP(pEm)->pOya && (pEm->Type & TYPE_KIND_MASK) != EM37_TYPE_LOOSE) {
    pP = pEm->pSin_parts_ptr;
    pP2 = EM37_FP(pEm)->pOya->pSin_parts_ptr + 5;
    pP->pSuper = &pP2->Workm;
  }
  pP = pEm->pSin_parts_ptr;
  pP->Be_flg |= PBE_CUT_CK;
  pP[3].Be_flg |= PBE_CUT_CK;
  if ((pEm->Type & TYPE_KIND_MASK) != EM37_TYPE_LOOSE) {
    pP->Pos_x = -19;
    pP->Pos_y = 210;
    pP->Pos_z = 120;
    pP->Old_x = -19;
    pP->Old_y = 210;
    pP->Old_z = 120;
    pEm->Be_flg |= BE_PARTS_SCALE;
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0;
    pP->Size_z = 0x1000;
    pP++;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0;
    pP->Size_z = 0x1000;
    pP++;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0;
    pP->Size_z = 0x1000;
    if (EM37_FP(pEm)->pOya->Id == EM_TUISEKI12) {
      pP++;
      pP->Be_flg |= PBE_SCALE;
      pP->Size_x = 0x1000;
      pP->Size_y = 0;
      pP->Size_z = 0x1000;
      pP++;
      pP->Be_flg |= PBE_SCALE;
      pP->Size_x = 0x1000;
      pP->Size_y = 0;
      pP->Size_z = 0x1000;
      pP++;
      pP->Be_flg |= PBE_SCALE;
      pP->Size_x = 0x1000;
      pP->Size_y = 0;
      pP->Size_z = 0x1000;
    }
  }
}

void Em37_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em37_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em37_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em37_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em37_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[8] = {2, 4, 4, 2, 4, 2, 4, 2};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 2, 0, 0x3F, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0;
    pEm->Timer2 = (Rnd() & 0x1F) + 30;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x40);
    if (EM37_FP(pEm)->pOya->Routine_0 == RT_DAMAGE || EM37_FP(pEm)->pOya->Routine_0 == RT_DIE) {
      Joint_move(pEm, Kan, Seq, 0x40);
    }
    if (EM37_FP(pEm)->pOya->Routine_0 == RT_DEAD) {
      pEm->Routine_2 = 2;
      pEm->Hokan_flg = 0xF;
      pEm->Move_cnt = 0;
    }
    pP = pEm->pSin_parts_ptr;
    if (pP->Size_y == 0) {
      pEm->Spd_x = 0;
    }
    if (pEm->Timer2-- == 0) {
      pEm->Move_cnt >>= 1;
      pEm->Move_no = Tbl[Rnd() & 7];
      pEm->Hokan_flg = 0x3F;
      pEm->Timer2 = (Rnd() & 0x1F) + 30;
    }
    break;
  case 2:
    Joint_move(pEm, Kan, Seq, 0x100);
    pEm->Move_cnt--;
    if (pEm->Hokan_flg == 0) {
      pEm->Hokan_flg = 0xF;
      pEm->Move_cnt++;
      if (pEm->Timer2-- == 0) {
        pEm->Move_cnt >>= 1;
        pEm->Move_no = Tbl[Rnd() & 7];
        pEm->Timer2 = (Rnd() & 3) + 6;
      }
    }
  }
}

void Em37_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    pEm->Move_no = 8;
    pEm->Hokan_flg = 0xF;
    if (pEm->Type & EM37_TYPE_MUTATE) {
      pEm->Move_no++;
    }
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = pEm->Timer0;
    pEm->Spd_x = 0x80;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 30) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xA, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0xC00;
    pEm->Spd_x = 0x80;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 35) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Move_no = 0xB;
    pEm->Hokan_flg = 0xF;
    if (pEm->Type & EM37_TYPE_MUTATE) {
      pEm->Move_no++;
    }
    pEm->Routine_2 = 1;
    pEm->Spd_x = 0x100;
  case 1:
    EM37_FP(pEm)->Dest_size = 0x1400;
    if (pEm->Timer0 < 3500) {
      EM37_FP(pEm)->Dest_size = 0x1000;
    }
    if (pEm->Timer0 < 2000) {
      EM37_FP(pEm)->Dest_size = 0x800;
    }
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
  }
}

void Em37_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xD, 0, 7, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0x1000;
    pEm->Spd_x = 0;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 0xE, 0, 0, 0);
    }
    break;
  case 2:
    Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 3:
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
  }
}

void Em37_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x10, 0, 0xF, 0);
    if (pEm->Type & EM37_TYPE_MUTATE) {
      pEm->Move_no++;
    }
    pEm->Routine_2 = 1;
  case 1:
    if (pEm->Move_cnt < 46) {
      if (pEm->Timer0 < 0x400) {
        pEm->Timer0 = 0x400;
      }
      EM37_FP(pEm)->Dest_size = (pEm->Timer0 << 12) / 1660;
      pEm->Spd_x = 0x200;
      if (EM37_FP(pEm)->Dest_size > 0xC00) {
        EM37_FP(pEm)->Dest_size += 0x400;
      }
      if (EM37_FP(pEm)->Dest_size > 0x1600) {
        EM37_FP(pEm)->Dest_size = 0x1A00;
      }
    }
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 50) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x12, 0, 7, 0);
    pEm->Routine_2 = 1;
    pEm->Spd_x = 0;
  case 1:
    if (pEm->Move_cnt == 8) {
      EM37_FP(pEm)->Dest_size = 0x1000;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 20) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0x1000;
    pEm->Spd_x = 0x100;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 30) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0;
  case 1:
    if (pEm->Move_cnt == 20) {
      EM37_FP(pEm)->Dest_size = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (pEm->Move_cnt == 40) {
      EM37_FP(pEm)->Dest_size = pEm->Spd_y;
      pEm->Spd_x = 0x200;
    }
    if (pEm->Move_cnt == 60) {
      EM37_FP(pEm)->Dest_size = 0;
      pEm->Spd_x = 0x80;
    }
  }
}

void Em37_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x13, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0x1800;
    if (pEm->Routine_3 == 1) {
      pEm->Move_cnt = 10;
    }
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM37_FP(pEm)->Dest_size = 0;
    }
    if (pEm->Move_cnt == 40) {
      EM37_FP(pEm)->Dest_size = 0;
    }
  }
}

void Em37_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x14, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0;
    pEm->Spd_x = 0x400;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
  }
}

void Em37_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[8] = {2, 4, 4, 2, 4, 2, 4, 2};
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;
  PARTS_W *pP2;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    pEm->Timer3 = 0;
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x40;
    COLOR_CH_FP(pP)->Color2 = 0x202030;
    pP = pEm->pSin_parts_ptr + 3;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x40;
    COLOR_CH_FP(pP)->Color2 = 0x202030;
  case 1:
    pEm->Timer2 = (Rnd() & 0x1F) + 30;
    EM37_FP(pEm)->Dest_size = 0x800;
    pEm->Spd_x = 0x200;
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, 4, 0, 0x3F, 0);
    pEm->Timer0 = 0xD;
    pP = pEm->pSin_parts_ptr;
    pP2 = EM37_FP(pEm)->pOya->pSin_parts_ptr + 1;
    pP->pSuper = &pP2->Workm;
    switch (pEm->Timer3) {
    case 0:
      pEm->Cdir_x = 500;
      pEm->Cdir_y = 100;
      pEm->Cdir_z = 200;
      pP->Pos_x = -315;
      pP->Pos_y = -65;
      pP->Pos_z = 260;
      break;
    case 1:
      pEm->Cdir_x = -200;
      pEm->Cdir_y = 160;
      pEm->Cdir_z = 400;
      pP->Pos_x = -288;
      pP->Pos_y = -510;
      pP->Pos_z = -320;
      break;
    case 2:
      pEm->Cdir_x = -80;
      pEm->Cdir_y = -60;
      pEm->Cdir_z = 400;
      pP->Pos_x = -269;
      pP->Pos_y = 64;
      pP->Pos_z = -90;
      break;
    case 3:
      pEm->Cdir_x = -500;
      pEm->Cdir_y = 100;
      pEm->Cdir_z = -200;
      pP->Pos_x = 315;
      pP->Pos_y = -65;
      pP->Pos_z = -260;
      break;
    case 4:
      pEm->Cdir_x = 200;
      pEm->Cdir_y = 160;
      pEm->Cdir_z = -400;
      pP->Pos_x = 288;
      pP->Pos_y = -510;
      pP->Pos_z = 320;
      break;
    case 5:
      pEm->Cdir_x = 80;
      pEm->Cdir_y = -60;
      pEm->Cdir_z = -400;
      pP->Pos_x = 269;
      pP->Pos_y = 64;
      pP->Pos_z = 90;
      break;
    }
  case 2:
    Joint_move(pEm, Kan, Seq, 0x40);
    Joint_move(pEm, Kan, Seq, 0x40);
    pP = pEm->pSin_parts_ptr;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
    MulMatrix((MATRIX *)pP->M, &M);
    pP = pEm->pSin_parts_ptr;
    if (pP->Size_y == 0) {
      pEm->Spd_x = 0;
    }
    if (pEm->Timer2-- == 0) {
      pEm->Move_cnt >>= 1;
      pEm->Move_no = Tbl[Rnd() & 7];
      pEm->Hokan_flg = 0x3F;
      pEm->Timer2 = (Rnd() & 0x1F) + 30;
    }
    pEm->Timer0--;
    if (pEm->Timer0 == 0) {
      pEm->Routine_2 = 3;
      pEm->Timer3++;
    }
    if ((pEm->Move_cnt & 7) == 0) {
      pP = pEm->pSin_parts_ptr + 1;
      Sv.vx = 128 - Rnd();
      Sv.vy = 128 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 3;
      Sv.vx = 128 - Rnd();
      Sv.vy = 128 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, Rnd() & 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 4;
      Sv.vx = 128 - Rnd();
      Sv.vy = 128 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, Rnd() & 1, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, 0), &pP->Workm, &Sv, 0);
    }
    if ((pEm->Move_cnt & 7) == 0) {
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 128 - Rnd();
      Sv.vy = 0;
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 2;
      Sv.vx = 128 - Rnd();
      Sv.vy = 128 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, Rnd() & 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, 0), &pP->Workm, &Sv, 0);
    }
    break;
  case 3:
    EM37_FP(pEm)->Dest_size = 0;
    pEm->Spd_x = 0x300;
    pEm->Routine_2 = 4;
  case 4:
    Joint_move(pEm, Kan, Seq, 0x40);
    Joint_move(pEm, Kan, Seq, 0x40);
    pP = pEm->pSin_parts_ptr;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
    MulMatrix((MATRIX *)pP->M, &M);
  }
}

void Em37_Damage(void) {
}

void Em37_Die(void) {
}

void Em37_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em37_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em37_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[8] = {2, 4, 4, 2, 4, 2, 4, 2};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 2, 0, 0xF, 0);
    pEm->Routine_2 = 1;
    EM37_FP(pEm)->Dest_size = 0;
    pEm->Timer2 = (Rnd() & 0x1F) + 30;
    pEm->Spd_x = 0;
    pP = pEm->pSin_parts_ptr + 3;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0x1000;
    pP->Size_z = 0x1000;
    pP++;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0x1000;
    pP->Size_z = 0x1000;
    pP++;
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x1000;
    pP->Size_y = 0x1000;
    pP->Size_z = 0x1000;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x100);
    pEm->Move_cnt--;
    if (pEm->Hokan_flg == 0) {
      pEm->Hokan_flg = 0xF;
      pEm->Move_cnt++;
      if (pEm->Timer2-- == 0) {
        pEm->Move_cnt >>= 1;
        pEm->Move_no = Tbl[Rnd() & 7];
        pEm->Timer2 = (Rnd() & 3) + 6;
      }
    }
    pP = pEm->pSin_parts_ptr + 3;
    if (pP->Size_y > 0x400) {
      pP->Size_y -= 0x10;
      (pP + 1)->Size_y -= 0x10;
      (pP + 2)->Size_y -= 0x10;
      pP[1].Pos_y = pP->Size_y * 0x2A6 / 0x1000;
      pP[2].Pos_y = (pP + 1)->Size_y * 0x257 / 0x1000;
    }
  }
}

long Em37_bleed(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Move_cnt & 7) == 1) {
    Sv.vx = 11;
    Sv.vy = 268 + (Rnd() & 0xF);
    Sv.vz = 50;
    pP = pEm->pSin_parts_ptr;
    Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1400, Rnd() << 4), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(4, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
  if ((pEm->Move_cnt & 7) == 4 && (Rnd() & 1)) {
    Sv.vx = 11;
    Sv.vy = 300;
    Sv.vz = 50;
    pP = pEm->pSin_parts_ptr;
    Esp_call(ESP_BIT(2, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1400, Rnd() << 4), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(2, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
  return 0;
}
