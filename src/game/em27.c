#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sub.h"
#include "esp.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "em_sub.h"
#include "sound.h"
#include "pad.h"
#include "sca.h"
#include "em_id.h"
#include "sys_flg.h"

/* DD_EGG (em27). */

/* ENEMY_WORK as this enemy uses it. */
typedef struct EM27_WORK {
  uchar pad0[0x1C4];
  ulong Routine_keep;    /* 0x1C4: Routine_0..3 of the last Move frame */
  uchar pad1C8[0x1CC - 0x1C8];
  short Pl_dir;          /* 0x1CC: direction from the player, relative to the player's Cdir_y */
  short Wait;            /* 0x1CE */
  short Hatch_r0;        /* 0x1D0 */
  short Pl_pos_y;        /* 0x1D2: player's Ground at the last pos set */
} EM27_WORK;

#define EW(pEm) ((EM27_WORK *)(pEm))

/* PARTS_W as this enemy uses it. */
typedef struct EM27_PARTS {
  ulong Be_flg;          /* 0x00 */
  uchar pad04[0x28 - 0x04];
  long Pos_x;            /* 0x28 */
  long Pos_y;            /* 0x2C */
  long Pos_z;            /* 0x30 */
  uchar pad34[0x9C - 0x34];
  short Scale_x;         /* 0x9C */
  short Scale_y;         /* 0x9E */
  short Scale_z;         /* 0xA0 */
  short Be_flg2;         /* 0xA2 */
  uchar padA4[0xBC - 0xA4];
} EM27_PARTS;

#define PARTS(pEm) ((EM27_PARTS *)(pEm)->pSin_parts_ptr)

void Em27_Init(ENEMY_WORK *, ulong, ulong);
void Em27_Move(ENEMY_WORK *, ulong, ulong);
void Em27_Damage(ENEMY_WORK *);
void Em27_Die(ENEMY_WORK *, ulong, ulong);
void Em27_Egg(ENEMY_WORK *);
void Em27_Dead(ENEMY_WORK *, ulong, ulong);
void Em27_br00(ENEMY_WORK *);
void Em27_br01(ENEMY_WORK *);
void Em27_br02(ENEMY_WORK *);
void Em27_br03(ENEMY_WORK *);
void Em27_br04(ENEMY_WORK *);
void Em27_br05(ENEMY_WORK *);
void Em27_mv00(ENEMY_WORK *, ulong, ulong);
void Em27_mv01(ENEMY_WORK *, ulong, ulong);
void Em27_mv02(ENEMY_WORK *, ulong, ulong);
void Em27_mv03(ENEMY_WORK *, ulong, ulong);
void Em27_mv04(ENEMY_WORK *, ulong, ulong);
void Em27_mv05(ENEMY_WORK *, ulong, ulong);
void Em27_egg_set(ENEMY_WORK *);
void Pldamege_Em127(ENEMY_WORK *, ulong, ulong);
void Em27_pos_set(ENEMY_WORK *pEm, long Len, short Dir, long *pPos);
void Em27_hatch(ENEMY_WORK *pEm);
long Em27_dd2_cnt(ENEMY_WORK *pEm);

void (*Em27_routine_0[8])() = {Em27_Init, Em27_Move, Em27_Damage, Em27_Die,
                               Em_Scenario, Em27_Egg, 0, Em27_Dead};
void (*Em27_br[6])() = {Em27_br00, Em27_br01, Em27_br02, Em27_br03, Em27_br04, Em27_br05};
void (*Em27_mv[6])() = {Em27_mv00, Em27_mv01, Em27_mv02, Em27_mv03, Em27_mv04, Em27_mv05};

void Em127(ENEMY_WORK *pEm) {
  (*Em27_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

void Em27_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  EM_ATD *pAtd;
  ulong n;
  PARTS_W *pP;
  ulong i;

  SET_MOTION(pEm, 1, 0, 7, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  Kage_work_set(&pEm->pKage_work, 0, 0x12C0190, 0, pEm->pSin_parts_ptr->Workm.t);
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 100;
  pEm->Hit_top = -100;
  pEm->Hit_rate0 = 0x50;
  pEm->Hit_rate1 = 0xa0;
  pEm->Hit_r = 100;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr;
  pEm->Neck_no = 0;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  pEm->Max_life = pEm->Life = 1;
  pEm->Damage_cnt = 0;
  switch ((uchar)pEm->Type) {
  case EM27_TYPE_SPARE:
    pEm->Be_flg |= BE_NO_OBA | BE_NO_SCA | BE_NO_OMA | BE_NO_SHADOW | BE_NO_DRAW;
    pEm->Type |= TYPE_SCE;
    pEm->Life = -1;
    n = Em27_dd2_cnt(pEm);
    if (n != 0 && n < 3) {
      n = 3 - n;
      n *= 10;
      if (n != 0) {
        for (i = 0; i < n - 1; i++) {
          pE = Em_work_copy(pEm);
          Kage_work_set(&pE->pKage_work, 0, 0x12C0190, 0, &pE->Pos_x);
          pE->pHit_m = &pE->pSin_parts_ptr->Workm;
          pE->Hit_bot = 100;
          pE->Hit_top = -100;
          pE->Hit_rate0 = 0x50;
          pE->Hit_rate1 = 0xa0;
          pE->Hit_r = 100;
          pE->unk140 = 0;
          pAtd = (EM_ATD *)&pE->At_no;
          pAtd->pEm = pE;
          pAtd->At_w = pE->At_d = 30;
          pAtd->At_h = 100;
          pAtd->Ofs_x = 0;
          pAtd->Ofs_z = 0;
          pAtd->Ofs_y = 0;
          pAtd->At_flg = 0;
          pAtd->At_type = 2;
          Oba_add((OM_ATD *)&pE->At_no, 0);
        }
      }
    }
    pEm->Type |= TYPE_NO_MOVE;
    break;
  case EM27_TYPE_EGG:
    SET_ROUTINE(pEm, EM27_RT_EGG, 0, 1, 0);
    Em27_egg_set(pEm);
    break;
  case 2:
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    EW(pEm)->Wait = 0;
    break;
  }
  G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em127;
}

void Em27_egg_set(ENEMY_WORK *pEm) {
  EM27_PARTS *pP;
  SVECTOR Sv;

  pP = PARTS(pEm);
  pP->Be_flg |= PBE_SCALE;
  pP->Scale_x = pP->Scale_y = pP->Scale_z = 0;
  pP = PARTS(pEm) + 1;
  pP->Be_flg |= PBE_SCALE;
  pP->Scale_x = pP->Scale_y = pP->Scale_z = 0;
  pP = PARTS(pEm) + 2;
  pP->Pos_x = pEm->Pos_x;
  pP->Pos_y = pEm->Pos_y;
  pP->Pos_z = pEm->Pos_z;
  pP = PARTS(pEm) + 3;
  pP->Be_flg |= PBE_CUT_CK;
  pP->Be_flg2 |= BE2_PART_LIGHT;
  Sv.vx = -250;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y - 384, &Sv, &Sv);
  pP->Pos_x = pEm->Pos_x + Sv.vx;
  pP->Pos_y = pEm->Pos_y;
  pP->Pos_z = pEm->Pos_z + Sv.vz;
  pP = PARTS(pEm) + 4;
  pP->Be_flg |= PBE_CUT_CK;
  pP->Be_flg2 |= BE2_PART_LIGHT;
  Sv.vx = -250;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + 384, &Sv, &Sv);
  pP->Pos_x = pEm->Pos_x + Sv.vx;
  pP->Pos_y = pEm->Pos_y;
  pP->Pos_z = pEm->Pos_z + Sv.vz;
  EW(pEm)->Wait = (Rnd() & 0x7F) + 64;
  EW(pEm)->Hatch_r0 = 0;
  pEm->Timer0 = 30;
}

void Em27_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em27_br[pEm->Routine_1])(pEm);
  (*Em27_mv[pEm->Routine_1])(pEm, Kan, Seq);
  EW(pEm)->Routine_keep = *(ulong *)&pEm->Routine_0;
}

void Em27_br00(ENEMY_WORK *pEm) {
  if (EW(pEm)->Wait != 0) {
    EW(pEm)->Wait--;
  } else {
    EW(pEm)->Wait = (Rnd() & 0x2f) + 64;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em27_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Damage_cnt |= DAMAGE_LOCK;
    SET_MOTION(pEm, 0, 0, 7, 0);
    pEm->Routine_2++;
    pEm->Timer0 = 0;
    pEm->Spd_x = 300;
    if (Rnd() & 3) {
      pEm->Dest_x = pPl->Pos_x;
      pEm->Dest_z = pPl->Pos_z;
    } else {
      pEm->Dest_x = pEm->Pos_x + (Rnd() - 127) * 2;
      pEm->Dest_z = pEm->Pos_z + (Rnd() - 127) * 2;
    }
  case 1:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
    pEm->Spd_x -= 4;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    if (++pEm->Timer0 > 8) {
      pEm->Timer0 = 0;
      pEm->Spd_x = 300;
      pEm->Routine_2--;
      if (Rnd() & 3) {
        pEm->Dest_x = pPl->Pos_x;
        pEm->Dest_z = pPl->Pos_z;
      } else {
        pEm->Dest_x = pEm->Pos_x + (Rnd() - 127) * 2;
        pEm->Dest_z = pEm->Pos_z + (Rnd() - 127) * 2;
      }
    }
    break;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (Rnd() & 0xF) + 0x20);
}

void Em27_br01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (EW(pEm)->Wait) {
    EW(pEm)->Wait--;
  } else {
    EW(pEm)->Wait = (Rnd() & 0x1F) + 16;
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  }
  if ((long)pEm->L_pl < 3000 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45) == 0 &&
      pPl->Routine_0 == RT_MOVE && pPl->Routine_1 < PL_MV_QUICK_TURN) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if ((long)pEm->L_pl < 750 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK)) && pEm->nFloor == pPl->nFloor &&
      pEm->Pos_y == pEm->Ground &&
      ((pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_WALK) ||
       (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_RUN) ||
       (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_BACK) ||
       (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_TURN))) {
    SET_ROUTINE(pEm, RT_DIE, 0, 0, 1);
    Snd_se_enem(15, pEm);
    Rumble_pulse(1, 0);
    Rumble_set(3, 80, 0);
  }
}

void Em27_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Add;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 7, 0);
    if (Rnd() & 3) {
      pEm->Dest_x = pPl->Pos_x;
      pEm->Dest_z = pPl->Pos_z;
    } else {
      pEm->Dest_x = pEm->Pos_x + (Rnd() - 127) * 2;
      pEm->Dest_z = pEm->Pos_z + (Rnd() - 127) * 2;
    }
    pEm->Routine_2++;
  case 1:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (Rnd() & 0xF) + 0x40);
    Joint_move(pEm, Kan, Seq, 0x200);
    Add = Rnd() & 0xF;
    pEm->Cdir_y = Add - 8 + ((Rnd() & 3) - 1) * 32 + pEm->Cdir_y;
    pEm->Spd_x = 150;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em27_br02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if ((long)pEm->L_pl < 1000) {
    if (pEm->Move_cnt > 11 && pEm->Move_cnt < 15 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) == 0 &&
        pPl->Routine_0 == RT_MOVE && pPl->Routine_1 < PL_MV_DODGE && pPl->Damage_cnt == 0 &&
        pEm->pSin_parts_ptr->Workm.t[1] > pPl->pSin_parts_ptr[1].Workm.t[1] - 200) {
      pEm->pSin_parts_ptr->Old_y = 0;
      pEm->Pos_y = pEm->pSin_parts_ptr->Workm.t[1];
      pPl->Damage_cnt |= DAMAGE_LOCK;
      SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
    } else if ((long)pEm->L_pl < 600) {
      pEm->Cdir_y += (Rnd() & 1) ? 500 : -500;
    }
  }
}

void Em27_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 2, 0, 7, 0);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Routine_2++;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      SET_ROUTINE_W(pEm, ((Rnd() & 1) << 8) + RT_MOVE);
    }
    if (pEm->Move_cnt < 15) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em27_br03(ENEMY_WORK *pEm) {
}

void Em27_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Pos[7]; /* only [0] and [2] are used; the frame needs all 7 */
  SVECTOR Sv;
  long Ret;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2++;
    pEm->Timer0 = 0;
    pEm->Timer2 = 1;
    SET_MOTION(pEm, 3, 0, 7, 0);
    EW(pEm)->Pl_dir = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
    EW(pEm)->Pl_dir = (EW(pEm)->Pl_dir - pPl->Cdir_y) & 0xFFF;
    pPl->pEnemy_ptr = pEm;
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pPl->Routine_0 = RT_EM_DAMAGE;
    pPl->Routine_1 = 0;
    pPl->Routine_2 = 0;
    pPl->Routine_3 = 0;
    Ret = Pl_life_down(1, 1);
    Rumble_pulse(2, 0);
    Rumble_pulse(1, 4);
    Sv.vx = (Rnd() & 7) - 4;
    Sv.vy = 0;
    Sv.vz = (Rnd() & 7) - 4;
    Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0xA00, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &Sv, 0);
    EW(pEm)->Pl_pos_y = pPl->Ground;
    pEm->Be_flg |= BE_NO_GROUND;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200) && pEm->Timer2) {
      SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    }
    if (Gacha_ch()) {
      pEm->Timer2 = 1;
    }
    pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
    Pos[0] = pPl->pSin_parts_ptr->Workm.t[0];
    Pos[2] = pPl->pSin_parts_ptr->Workm.t[2];
    Em27_pos_set(pEm, 150, EW(pEm)->Pl_dir + pPl->Cdir_y, Pos);
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em27_br04(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if (pEm->Routine_2 > 1 && (long)pEm->L_pl < 750 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK)) &&
      pEm->nFloor == pPl->nFloor && pEm->Pos_y == pEm->Ground) {
    if ((pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_WALK) ||
        (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_RUN) ||
        (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_BACK) ||
        (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_TURN)) {
      SET_ROUTINE(pEm, RT_DIE, 0, 0, 1);
      Snd_se_enem(0xf, pEm);
      Rumble_pulse(1, 0);
      Rumble_set(3, 80, 0);
    }
  }
}

void Em27_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Timer0 = 5;
    pEm->Routine_2++;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x200);
    pEm->Spd_x = -100;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    pEm->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, pEm->At_w, 0x200, 9);
    pEm->Pos_y += pEm->Timer0;
    if (pEm->Timer0 < 800) {
      pEm->Timer0 += pEm->Timer0;
    }
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
      pEm->Routine_2++;
    }
    break;
  case 2:
    pEm->Be_flg &= ~BE_NO_GROUND;
    pEm->pSin_parts_ptr->Old_y = -300;
    pEm->Pos_y = pEm->Ground;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    SET_MOTION(pEm, 7, 0, 7, 0);
    pEm->Timer3 = Rnd() & 3;
    pEm->Routine_2++;
  case 3:
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = pEm->Spd_z = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      if (pEm->Timer3 == 0) {
        pEm->Routine_2++;
      } else {
        pEm->Timer3--;
      }
    }
    Add_speedXZ(pEm, 0);
    break;
  case 4:
    SET_MOTION(pEm, 8, 0, 7, 0);
    pEm->Routine_2++;
  case 5:
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = pEm->Spd_z = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em27_br05(ENEMY_WORK *pEm) {
}

void Em27_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Joint_move(pEm, Kan, Seq, 0x400);
}

void Em27_Egg(ENEMY_WORK *pEm) {
  EM27_PARTS *pP;
  EM27_PARTS *pQ;

  switch (pEm->Routine_2) {
  case 0:
    pP = PARTS(pEm);
    pP->Be_flg |= PBE_SCALE;
    pP->Scale_x = pP->Scale_y = pP->Scale_z = 0;
    pP = PARTS(pEm) + 1;
    pP->Be_flg |= PBE_SCALE;
    pP->Scale_x = pP->Scale_y = pP->Scale_z = 0;
    pP = PARTS(pEm) + 2;
    pP->Pos_x = pEm->Pos_x;
    pP->Pos_y = pEm->Pos_y;
    pP->Pos_z = pEm->Pos_z;
    pP = PARTS(pEm) + 3;
    pP->Be_flg2 &= ~BE2_DRAW;
    pP = PARTS(pEm) + 4;
    pP->Be_flg2 &= ~BE2_DRAW;
    EW(pEm)->Wait = (Rnd() & 0x7F) + 64;
    EW(pEm)->Hatch_r0 = 0;
    pEm->Timer0 = 120;
    pEm->Routine_2++;
  case 1:
    if (pEm->Timer0 == 0) {
      if ((long)pEm->L_pl < 3000) {
        pEm->Timer0 = 0;
        EW(pEm)->Hatch_r0 = 1;
        pEm->Routine_2++;
      }
    } else {
      pEm->Timer0--;
    }
    break;
  case 2:
    if (pEm->Timer0 != 0x1000) {
      pQ = PARTS(pEm);
      pQ->Be_flg |= PBE_SCALE;
      pQ->Scale_x = pQ->Scale_y = pQ->Scale_z = pEm->Timer0;
      pQ = PARTS(pEm) + 1;
      pQ->Be_flg |= PBE_SCALE;
      pQ->Scale_x = pQ->Scale_y = pQ->Scale_z = pEm->Timer0;
      pEm->Timer0 += 0x200;
    } else if (EW(pEm)->Hatch_r0 == 3) {
      pEm->Be_flg &= ~BE_SCALE;
      pEm->Type &= ~TYPE_SCE;
      pEm->Life = 1;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    break;
  }
  Em27_hatch(pEm);
}

void Em27_pos_set(ENEMY_WORK *pEm, long Len, short Dir, long *pPos) {
  ENEMY_WORK *pPl;
  SVECTOR Sv;
  MATRIX M;

  pPl = PL;
  Sv.vx = 0;
  Sv.vy = Dir;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  Sv.vx = Len;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrixSV(&M, &Sv, &Sv);
  pEm->Pos_x = Sv.vx + pPos[0];
  pEm->Pos_z = Sv.vz + pPos[2];
  pEm->Pos_y += pPl->Ground - EW(pEm)->Pl_pos_y;
  EW(pEm)->Pl_pos_y = pPl->Ground;
  pEm->nFloor = pPl->nFloor;
}

void Em27_hatch(ENEMY_WORK *pEm) {
  EM27_PARTS *pP;
  long Sub;

  pP = &PARTS(pEm)[2];
  Sub = 0x100;
  switch (EW(pEm)->Hatch_r0) {
    case 0:
      break;
    case 1:
      Snd_se_enem(0xe, pEm);
      pP->Be_flg |= PBE_SCALE;
      pP->Scale_y = pP->Scale_x = pP->Scale_z = 0x1000;
      EW(pEm)->Hatch_r0 = 2;
      break;
    case 2:
      pP->Scale_y -= Sub;
      if (pP->Scale_y < 0x400) {
        pP->Be_flg2 &= ~BE2_DRAW;
        EW(pEm)->Hatch_r0 = 3;
      }
      break;
    case 3:
      break;
  }
}

void Em27_Damage(ENEMY_WORK *pEm) {
}

void Em27_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;
  PARTS_W *pP;
  SVECTOR Sv;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  if (pEm->Routine_3 == 1) {
    pEm->Routine_2 = 2;
    pEm->Routine_3 = 0;
  }
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2++;
    Em_dead_flg_on(pEm);
    SET_MOTION(pEm, 5, 0, 7, 0);
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    }
    break;
  case 2:
    Em_dead_flg_on(pEm);
    pKage->Prim[0].Code &= Swap32(0xff000000);
    pKage->Prim[0].Code |= Swap32(0xef409f);
    pKage->Prim[1].Code &= Swap32(0xff000000);
    pKage->Prim[1].Code |= Swap32(0xef409f);
    pEm->At_no = 0;
    Sv.vx = (Rnd() & 7) - 4;
    Sv.vy = 0;
    Sv.vz = (Rnd() & 7) - 4;
    Esp_call(ESP_BIT(1, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1600, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &Sv, 0);
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg = 0;
    pEm->Routine_2++;
    break;
  case 3:
    pEm->Be_flg = 0;
    G.Em_cnt--;
    break;
  }
}

void Em27_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2++;
    pEm->Timer0 = 30;
    SET_MOTION(pEm, 6, 0, 7, 0);
    pKage->Prim[0].Code &= Swap32(0xff000000);
    pKage->Prim[0].Code |= Swap32(0xef409f);
    pKage->Prim[1].Code &= Swap32(0xff000000);
    pKage->Prim[1].Code |= Swap32(0xef409f);
  case 1:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 2:
    break;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
    pKage->Half_x += 4;
    pKage->Half_z += 4;
  }
}

void Pldamege_Em127(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 7, 0);
    Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Routine_2++;
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Neck_flg &= ~NECK_FORWARD;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}

long Em27_dd2_cnt(ENEMY_WORK *pEm) {
  ENEMY_WORK *pE;
  ENEMY_WORK **ppE;
  long n;

  n = 0;
  for (ppE = G.pEnemy; ppE != G.pEnemy_end; ppE++) {
    pE = *ppE;
    if ((pE->Be_flg & BE_ACTIVE) && (pE->Id == EM_NEW_ENEMY || pE->Id == EM_DD2) && pE != pEm) {
      n++;
    }
  }
  return n;
}
