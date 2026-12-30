#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "em_sub.h"
#include "pad.h"
#include "sce_at.h"
#include "sub.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "em_func.h"
#include "joint.h"
#include "sca.h"
#include "angle.h"

/* Small spiders (em26, ID_KOKUMO): they crawl, jump at the player, swim and drown. */

/* ENEMY_WORK.Free as this enemy uses it. */
typedef struct EM26_FREE {
  ENEMY_WORK *pTarget_pl; /* 0x1CC */
  short No_catch_cnt;     /* 0x1D0 */
  char kasakasarot;       /* 0x1D2 */
  char Catch_dir;         /* 0x1D3 */
  uchar First_catch;      /* 0x1D4 */
  uchar Atck_flg;         /* 0x1D5 */
  uchar Jump_flg;         /* 0x1D6 */
  char Chase_rot;         /* 0x1D7 */
  char Jump_wait;         /* 0x1D8 */
} EM26_FREE;

#define EM26_FP(pEm) ((EM26_FREE *)(pEm)->Free)

/* The hit work at ENEMY_WORK 0x80. */
typedef struct EM26_ATD {
  uchar No;               /* 0x80 */
  uchar At_flg;           /* 0x81 */
  uchar At_type;          /* 0x82 */
  uchar At_em_no;         /* 0x83 */
  ENEMY_WORK *pEm;        /* 0x84 */
  uchar pad08[0x12];      /* 0x88 */
  ushort W;               /* 0x9A */
  ushort At_d;            /* 0x9C */
  ushort D;               /* 0x9E */
  uchar pad20[4];         /* 0xA0 */
  short Ofs_x;            /* 0xA4 */
  short Ofs_y;            /* 0xA6 */
  short Ofs_z;            /* 0xA8 */
} EM26_ATD;

/* One blood effect. */
typedef struct EM26_BLOOD_TBL {
  uchar Id;
  uchar Type;
  ushort Zoom;
  ushort Dir;
  ushort Ofs;
} EM26_BLOOD_TBL;

#define KILL_ENEMY_WORK(pEm)                                                                                           \
  do {                                                                                                                 \
    (pEm)->Be_flg = 0;                                                                                                 \
    *(ulong *)&(pEm)->Routine_0 = 0;                                                                                   \
    G.Em_cnt--;                                                                                                        \
  } while (0)

void Em126(ENEMY_WORK *pEm);
static void Em26_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_dummy(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_walk00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_walk10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_jump(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Mv_swim(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Damage(void);
static void Em26_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Die10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em26_Scenario(void);
static void Em26_Dead(void);
static ulong Em26_atck_ck(ENEMY_WORK *pEm, ulong pl);
static void Set_blood(ENEMY_WORK *pTg, uchar parts, uchar type);
static void Em26_Pl_to_dmg(ENEMY_WORK *pPl, uchar dir);
static long Get_sc_hit(ENEMY_WORK *pEm);

static void (*Em26_routine_0[8])() = {Em26_Init, Em26_Move, Em26_Damage, Em26_Die, Em26_Scenario, 0, 0, Em26_Dead};
static void (*em26_move_tbl[5])() = {Em26_Mv_dummy, Em26_Mv_walk, Em26_Mv_fall, Em26_Mv_jump, Em26_Mv_swim};
static uchar dieblood_type_tbl[32] = {0, 0, 0, 0, 0, 0, 3, 4, 4, 0, 4, 0, 0, 0, 0, 0,
                               0, 0, 0, 0, 0, 0, 0, 3, 4, 0, 3, 0, 3, 0, 0, 0};
static EM26_BLOOD_TBL blood_id_tbl[5] = {{0x00, 0x04, 0x0001, 0x0000, 0x1000},
                                  {0x00, 0x00, 0x0000, 0x0800, 0x0800},
                                  {0x1C, 0x09, 0x0000, 0x0000, 0x0400},
                                  {0x05, 0x02, 0x0000, 0x0000, 0x1000},
                                  {0x03, 0x14, 0x0000, 0x0000, 0x0C00}};
static uchar routine_tbl[6] = {0, 0, 1, 4, 2, 2};
static void (*mv_walk_tbl[2])() = {Em26_Mv_walk00, Em26_Mv_walk10};

void Em126(ENEMY_WORK *pEm) {
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em26_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  }
}

static void Em26_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  ENEMY_WORK *pE;
  EM26_ATD *pAt;

  pEm->Life = 1;
  pEm->Be_flg |= BE_BLOOD(1);
  pEm->Sce_flg = 0;
  for (i = 0; i < 12; i++) {
    *(ulong *)&pEm->Free[i * 4] = 0;
  }
  SET_MOTION(pEm, 0, 0, 15, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  pEm->Neck_flg = 0;
  pEm->Neck_no = 0;
  EM26_FP(pEm)->kasakasarot = 120;
  EM26_FP(pEm)->No_catch_cnt = Rnd() & 0x1f;
  EM26_FP(pEm)->pTarget_pl = PL;
  EM26_FP(pEm)->Jump_wait = 0;
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 300;
  pEm->Hit_top = -300;
  pEm->Hit_rate0 = 80;
  pEm->Hit_rate1 = 160;
  pEm->Hit_r = 300;
  pEm->unk140 = 0;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->Cdir_x = 0;
  pEm->Cdir_z = 0;
  pEm->Damage_cnt = 6;
  pEm->Timer0 = 0;
  pAt = (EM26_ATD *)&pEm->At_no;
  pAt->pEm = pEm;
  pAt->W = pEm->At_d = 30;
  pAt->D = 100;
  pAt->Ofs_x = 0;
  pAt->Ofs_z = 0;
  pAt->Ofs_y = 0;
  pAt->At_flg = 0;
  pAt->At_type = 2;
  SET_ROUTINE_W(pEm, (routine_tbl[(uchar)pEm->Type] << 8) + RT_MOVE);
  if (Water_ck(pEm->Pos_x, pEm->Pos_z)) {
    pEm->Be_flg |= BE_NO_SHADOW;
  }
  switch ((uchar)pEm->Type) {
    case EM26_TYPE_SPARE:
      pEm->Be_flg |= BE_NO_OBA | BE_NO_SCA | BE_NO_OMA | BE_NO_SHADOW | BE_NO_DRAW;
      pEm->Type |= TYPE_SCE;
      pEm->Life = -1;
      for (i = 0; i < 16; i++) {
        pE = Em_work_copy(pEm);
        SET_MOTION(pEm, 0, 0, 15, 0);
        Joint_move(pE, Kan, Seq, 0x400);
        pE->pHit_m = &pE->pSin_parts_ptr->Workm;
        pE->Hit_bot = 300;
        pE->Hit_top = -300;
        pE->Hit_rate0 = 80;
        pE->Hit_rate1 = 160;
        pE->Hit_r = 300;
        pE->unk140 = 0;
        pAt = (EM26_ATD *)&pE->At_no;
        pAt->pEm = pE;
        pAt->W = pE->At_d = 30;
        pAt->D = 100;
        pAt->Ofs_x = 0;
        pAt->Ofs_z = 0;
        pAt->Ofs_y = 0;
        pAt->At_flg = 0;
        pAt->At_type = 2;
        Oba_add((OM_ATD *)&pE->At_no, 0);
        Kage_work_set(&pE->pKage_work, 0, 0xc800c8, 0, &pE->Pos_x);
      }
      break;
    case EM26_TYPE_WALK:
    case EM26_TYPE_SWIM:
      pEm->Be_flg |= BE_BLOOD(1);
      pEm->Be_flg |= BE_NO_OBA;
      break;
    case EM26_TYPE_FALL:
    case EM26_TYPE_FALL_WATER:
      pEm->Be_flg |= BE_BLOOD(1);
      pEm->Be_flg |= BE_NO_OBA;
      pEm->Spd_x = 200;
      break;
    case 1:
      break;
  }
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  Kage_work_set(&pEm->pKage_work, 0, 0xc800c8, 0, &pEm->Pos_x);
}

static void Em26_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*em26_move_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em26_Mv_dummy(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Joint_move(pEm, Kan, Seq, 0x400);
}

static void Em26_Mv_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dir0;
  long dist;

  (*mv_walk_tbl[pEm->Routine_2])(pEm, Kan, Seq);
  pTg = EM26_FP(pEm)->pTarget_pl;
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 256);
  if (EM26_FP(pEm)->No_catch_cnt) {
    EM26_FP(pEm)->No_catch_cnt--;
  }
  if (EM26_FP(pEm)->Jump_wait) {
    EM26_FP(pEm)->Jump_wait--;
  }
  dist = pTg == PL ? pEm->L_pl : pEm->L_spl;
  if (dist < 2000 && !Dir0 && !EM26_FP(pEm)->Jump_wait && !EM26_FP(pEm)->No_catch_cnt &&
      !(pTg->Damage_cnt & DAMAGE_TIMER_MASK)) {
    pEm->Routine_1 = 3;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  pTg = PL;
  if ((long)pEm->L_pl < 550 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK)) && pEm->nFloor == pTg->nFloor) {
    if ((pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == PL_MV_WALK) ||
        (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == PL_MV_RUN) ||
        (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == PL_MV_BACK) ||
        (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == PL_MV_TURN)) {
      SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
      Rumble_pulse(1, 0);
      Rumble_set(3, 80, 0);
    }
  }
  if (G.Status_flg & STAT_SUB_PLAYER) {
    pTg = G.pEnemy[1];
    if (pEm->nFloor == pTg->nFloor && (long)(pEm->L_spl & 0x3fffffff) < 550) {
      if ((pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == AIDA_MV_WALK) ||
          (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == AIDA_MV_RUN) ||
          (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == AIDA_MV_MAKE_WAY) ||
          (pTg->Routine_0 == RT_MOVE && pTg->Routine_1 == AIDA_MV_FACE_PLAYER)) {
        SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
      }
    }
  }
}

static void Em26_Mv_walk00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort dist;

  dist = pEm->L_pl;
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = (Rnd() + 30) & (EM26_FP(pEm)->Atck_flg * 30 + 63);
      EM26_FP(pEm)->Atck_flg = 0;
      EM26_FP(pEm)->Chase_rot = (1 << (Rnd() & 0xf)) & 0x1111 ? -64 : 64;
      if (G.Status_flg & STAT_SUB_PLAYER) {
        if ((long)pEm->L_pl < (long)(pEm->L_spl & 0x3fffffff)) {
          EM26_FP(pEm)->pTarget_pl = PL;
        } else {
          EM26_FP(pEm)->pTarget_pl = G.pEnemy[1];
        }
      }
    case 1:
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      }
  }
  if (!Get_sc_hit(pEm)) {
    pEm->Routine_1 = 2;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void Em26_Mv_walk10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM26_FP(pEm)->pTarget_pl;
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Spd_x = (Rnd() & 0x3f) + 90;
      pEm->Spd_z = 0;
      pEm->Timer0 = Rnd() & 0x2e;
    case 1:
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, EM26_FP(pEm)->Chase_rot);
      pEm->Cdir_y += EM26_FP(pEm)->kasakasarot;
      EM26_FP(pEm)->kasakasarot *= -1;
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
  }
  Add_speedXZ(pEm, EM26_FP(pEm)->kasakasarot);
  if (Water_ck(pEm->Pos_x, pEm->Pos_z)) {
    pEm->Pos_x = pEm->Old_x;
    pEm->Pos_y = pEm->Old_y;
    pEm->Pos_z = pEm->Old_z;
  } else if (!Get_sc_hit(pEm)) {
    pEm->Routine_1 = 2;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void Em26_Mv_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long hit;

  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_y = 40;
    pEm->Be_flg |= BE_NO_OBA;
    pEm->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, pEm->At_w, 0x200, 8);
    pEm->nFloor = pEm->Ground / -1800;
    EM26_FP(pEm)->Jump_flg = 1;
  }
  Add_speedXYZ(pEm, 0, 0);
  if (pEm->Spd_y < 800) {
    pEm->Spd_y += 40;
  } else {
    pEm->Spd_y = 800;
  }
  pEm->Damage_cnt = DAMAGE_LOCK | DAMAGE_TIMER_MASK;
  hit = Get_sc_hit(pEm);
  if (hit) {
    pEm->Damage_cnt = 0;
    EM26_FP(pEm)->Jump_flg = 0;
    if (hit < 0) {
      pEm->Pos_y = hit + 10;
      pEm->Routine_1 = 4;
      Set_blood(pEm, 0, 0x82);
      pEm->Be_flg |= BE_NO_SHADOW;
    } else {
      pEm->Pos_y = pEm->Ground;
      pEm->Routine_1 = 1;
      pEm->Be_flg &= ~BE_NO_SHADOW;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void Em26_Mv_jump(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  EM26_FREE *pFp;
  long hit;

  pPl = PL;
  pFp = EM26_FP(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = (Rnd() & 0x3f) + 90;
    pEm->Spd_y = -300;
    pFp->Atck_flg = 0;
    pFp->Jump_flg = 1;
  }
  Add_speedXYZ(pEm, 0, 0);
  pEm->Spd_y += 40;
  if (!Em26_atck_ck(pEm, 0) && (G.Status_flg & STAT_SUB_PLAYER)) {
    Em26_atck_ck(pEm, 1);
  }
  hit = Get_sc_hit(pEm);
  if (hit) {
    pFp->Jump_flg = 0;
    EM26_FP(pEm)->Jump_wait = (Rnd() & 0x3f) + 90;
    if (hit < 0) {
      Set_blood(pEm, 0, 0x82);
      pEm->Life = -1;
      pEm->Pos_y = hit + 10;
      SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
      pEm->Be_flg |= BE_NO_SHADOW;
    } else {
      pEm->Routine_1 = 1;
      SET_ROUTINE_2_3(pEm, 0, 0);
      pFp->No_catch_cnt = (Rnd() & 0x1f) + 30;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Pos_y = pEm->Ground;
    }
  }
}

static void Em26_Mv_swim(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dir0;
  long dist;

  pTg = EM26_FP(pEm)->pTarget_pl;
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Timer0 = 450;
    pEm->Timer1 = Rnd() & 1 ? 32 : -32;
    pEm->Timer2 = Rnd() & 0x1f;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 256);
  pEm->Cdir_y += EM26_FP(pEm)->kasakasarot + pEm->Timer1;
  EM26_FP(pEm)->kasakasarot *= -1;
  Joint_move(pEm, Kan, Seq, 0x400);
  if (!(++pEm->Timer2 % 16)) {
    Set_blood(pEm, 0, 130);
    pEm->Timer2 += Rnd() & 7;
  }
  dist = EM26_FP(pEm)->pTarget_pl == PL ? pEm->L_pl : pEm->L_spl;
  if (dist < 2000 && !Dir0 && !(pTg->Damage_cnt & DAMAGE_TIMER_MASK)) {
    pEm->Routine_1 = 3;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  pEm->Pos_y = pEm->Water + 10;
  if (Get_sc_hit(pEm) >= 0) {
    pEm->Routine_1 = 1;
    SET_ROUTINE_2_3(pEm, 0, 0);
  } else if (--pEm->Timer0 == 0) {
    pEm->Life = -1;
    SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
  }
}

static void Em26_Damage(void) {
}

static void Em26_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Water_ck(pEm->Pos_x, pEm->Pos_z) >= pEm->Ground || EM26_FP(pEm)->Jump_flg) {
    Em26_Die00(pEm, Kan, Seq);
  } else {
    Em26_Die10(pEm, Kan, Seq);
  }
}

static void Em26_Die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;

  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pKage = (KAGE_WORK *)pEm->pKage_work;
    if (EM26_FP(pEm)->Jump_flg == 0) {
      pKage->Prim[0].Code &= Swap32(0xff000000);
      pKage->Prim[0].Code |= Swap32(0xbf10bf);
      pKage->Prim[1].Code &= Swap32(0xff000000);
      pKage->Prim[1].Code |= Swap32(0xbf10bf);
    } else {
      pEm->Be_flg |= BE_NO_SHADOW;
    }
    Snd_se_enem(7, pEm);
    if (pEm->Routine_1 == 0) {
      Set_blood(pEm, 0, dieblood_type_tbl[0]);
    } else {
      Set_blood(pEm, 0, dieblood_type_tbl[pEm->Routine_1 - 1]);
    }
    pEm->At_no = 0;
    pEm->pSin_parts_ptr->Be_flg = 0;
  } else {
    KILL_ENEMY_WORK(pEm);
  }
}

static void Em26_Die10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Be_flg |= BE_NO_OBA;
  pEm->Pos_y += 30;
  pEm->Cdir_y += 32;
  pEm->Cdir_z += 64;
  Joint_move(pEm, Kan, Seq, 0x400);
  if (pEm->Pos_y >= pEm->Ground || pEm->Pos_y < pEm->Water) {
    KILL_ENEMY_WORK(pEm);
  }
}

static void Em26_Scenario(void) {
}

static void Em26_Dead(void) {
}

static ulong Em26_atck_ck(ENEMY_WORK *pEm, ulong pl) {
  ulong dist;
  ENEMY_WORK *pPl;
  EM26_FREE *pFp;

  pFp = EM26_FP(pEm);
  if (pl == 0) {
    pPl = PL;
    dist = pEm->L_pl;
  } else {
    pPl = G.pEnemy[1];
    dist = pEm->L_spl & 0x3fffffff;
  }
  if (dist < pPl->At_w + 40 && (ulong)(pPl->Pos_y - pEm->Pos_y) < 3000 && pFp->Atck_flg == 0 &&
      pPl->Damage_cnt == 0) {
    if (pl == 0) {
      Em26_Pl_to_dmg(pPl, Cdir_ck(pEm, pPl));
      Pl_life_down(1, 1);
      Rumble_pulse(3, 0);
    }
    Set_blood(pEm, 0, 1);
    pFp->Atck_flg = 1;
    pEm->Spd_x = 90;
    pEm->Cdir_y += ANG_180;
    return 1;
  }
  return 0;
}

static void Set_blood(ENEMY_WORK *pTg, uchar parts, uchar type) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  long dir;
  EM26_BLOOD_TBL *tbl;

  tbl = &blood_id_tbl[type & 0x7f];
  dir = pTg->Cdir_y + tbl->Dir;
  pP_ptr = pTg->pSin_parts_ptr;
  pP_ptr += parts;
  Sv.vx = pP_ptr->Workm.t[0];
  Sv.vy = pP_ptr->Workm.t[1];
  if ((type & 0x80) && pTg->Water < pTg->Ground) {
    Sv.vy = pTg->Water + 10;
  }
  Sv.vz = pP_ptr->Workm.t[2];
  Esp_call(ESP_BIT((uchar)(tbl->Zoom & 0xf), 0, tbl->Type, tbl->Id), ESP_MAG_DIR(tbl->Ofs, dir),
           &IDMATRIX, &Sv, 0);
}

static void Em26_Pl_to_dmg(ENEMY_WORK *pPl, uchar dir) {
  pPl->Routine_0 = RT_DAMAGE;
  pPl->Routine_1 = dir;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static long Get_sc_hit(ENEMY_WORK *pEm) {
  long wat;

  wat = Water_ck(pEm->Pos_x, pEm->Pos_z);
  if (pEm->Ground <= pEm->Pos_y) {
    return 1;
  }
  if (wat <= pEm->Pos_y - 10) {
    return wat;
  }
  return 0;
}
