#include "types.h"
#include "byteorder.h"
#include "gte_types.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "pad_key.h"
#include "sce_at.h"
#include "debug_print.h"
#include "esp.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "pad.h"
#include "sca.h"
#include "root_ck.h"
#include "player.h"
#include "em_id.h"

/* Worm (em32). */

/* ENEMY_WORK.Type */
#define EM32_TYPE_KIND_MASK 0xF
#define EM32_TYPE_FADE_IN 1  /* fades in on the spot */
#define EM32_TYPE_DROP 2     /* drops from the ceiling */
#define EM32_TYPE_WAIT 3     /* waits until the player is near */
#define EM32_TYPE_SLOW 4     /* never the fast crawl */
#define EM32_TYPE_ONCE 0x100 /* stays dead; without it, any kind but 0 starts again */

/* ENEMY_WORK.Free as this enemy uses it. */
typedef struct EM32_FREE {
  uchar pad1CC[0x1E0 - 0x1CC];
  char nFloor_bak;  /* 0x1E0 */
  uchar pad1E1;
  short Cling_dir;  /* 0x1E2: where it hangs on the player, angle from the player's facing */
  short Fade;       /* 0x1E4 */
  char Fade_cnt;    /* 0x1E6 */
  char Cling_flg;   /* 0x1E7: set while it hangs on the player */
  short Cling_cnt;  /* 0x1E8: worms on the player, copied to every worm (3: the player goes down) */
  short Near_cnt;   /* 0x1EA: ticks with the player nearer than 2000; over 30: turns (mv04/mv07) */
  short Turn_timer; /* 0x1EC: count-down; no turn toward the player (mv04/mv07) while set */
  short Awake;      /* 0x1EE: 0 (EM32_TYPE_WAIT): waits until the player is near; 1: hunts */
  short Awake_cnt;  /* 0x1F0: ticks at a wall with the player near, Awake 0; over 15: attacks (mv05) */
  short Pl_y;       /* 0x1F2: the player's 0x122 last frame */
  char Fast_ok;     /* 0x1F4: 0 (EM32_TYPE_SLOW): never the fast crawl (motion 4) */
  char Flee;        /* 0x1F5: moves away from the player instead of toward */
} EM32_FREE;

#define EM32_FP(pEm) ((EM32_FREE *)(pEm)->Free)

/* ENEMY_WORK.Free as routine 7 reads it: the values to start from. */
typedef struct EM32_SET {
  ushort Type;      /* 0x1CC */
  short Pos_x;      /* 0x1CE */
  short Pos_y;      /* 0x1D0 */
  short Pos_z;      /* 0x1D2 */
  short Pl_y;       /* 0x1D4: to Ground */
  short Cdir_y;     /* 0x1D6 */
  short Timer0;     /* 0x1D8 */
  short Area;       /* 0x1DA: to nFloor */
  ulong Be_flg;     /* 0x1DC */
} EM32_SET;

#define EM32_SP(pEm) ((EM32_SET *)(pEm)->Free)

void Em32_fade(ENEMY_WORK *pEm);

extern void (*Em32_routine_0[])();
extern void (*Em32_appear_tbl[])();
extern void (*Pldamage_Em32_tbl[])();
long Em32_rno_free_ck(ENEMY_WORK *pSelf, ushort Routine);
long Em32_cling_cnt_set(long v);
void Em32_cling_pos(ENEMY_WORK *pEm, long Len, short Dir, long *pPos);
long Em32_shake_off(void);
void Em32_Appear(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em32_br01(ENEMY_WORK *pEm);
void Em32_br02(ENEMY_WORK *pEm);
void Em32_br03(ENEMY_WORK *pEm);
void Em32_br06(ENEMY_WORK *pEm);
void Em32_br07(ENEMY_WORK *pEm);
void Pldamege_Em132(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em132(ENEMY_WORK *pEm);

long Em32_step_up_ck(ENEMY_WORK *);
long Em32_step_down_ck(ENEMY_WORK *);
void Em32_mouth_morph(ENEMY_WORK *pEm);
void Em32_Init(ENEMY_WORK *, ulong, ulong);
void Em32_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em32_Die(ENEMY_WORK *, ulong, ulong);
void Em32_Dead(ENEMY_WORK *);
void Em32_br00(ENEMY_WORK *);
void Em32_br04(ENEMY_WORK *);
void Em32_br05(ENEMY_WORK *);
void Em32_mv00(ENEMY_WORK *, ulong, ulong);
void Em32_mv01(ENEMY_WORK *, ulong, ulong);
void Em32_mv02(ENEMY_WORK *, ulong, ulong);
void Em32_mv03(ENEMY_WORK *, ulong, ulong);
void Em32_mv04(ENEMY_WORK *, ulong, ulong);
void Em32_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em32_mv06(ENEMY_WORK *, ulong, ulong);
void Em32_mv07(ENEMY_WORK *, ulong, ulong);
void Em32_appear_fade(ENEMY_WORK *, ulong, ulong);
void Em32_appear_drop(ENEMY_WORK *, ulong, ulong);
void Em32_pldm00(ENEMY_WORK *, ulong, ulong);
void Em32_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em32_pldm02(ENEMY_WORK *, ulong, ulong);

extern void (*Em32_br[8])();
extern void (*Em32_mv[8])();
extern short Em32_br04_turn[36];
extern short Em32_mv04_spd[36];
extern short Em32_mv07_spd[60];

void (*Em32_routine_0[8])() = {Em32_Init, Em32_Move, 0, Em32_Die, Em_Scenario, Em32_Appear, 0, Em32_Dead};
void (*Em32_br[8])() = {Em32_br00, Em32_br01, Em32_br02, Em32_br03, Em32_br04, Em32_br05, Em32_br06, Em32_br07};
void (*Em32_mv[8])() = {Em32_mv00, Em32_mv01, Em32_mv02, Em32_mv03, Em32_mv04, Em32_mv05, Em32_mv06, Em32_mv07};
short Em32_br04_turn[36] = {0, 56, 56, 48, 66, 178, -44, 68, 68, 136, 0, 170, 70, -80, 68, 136, 24, 22, 46, 102, 80, 102, -34, 46, 46, 56, 80, 80, 34, 56, 46, 68, 58, 68, 46, 56};
short Em32_mv04_spd[36] = {0, 57, 91, 91, 97, 163, 168, 158, 125, 136, 130, 125, 144, 165, 168, 177, 194, 185, 167, 151, 148, 145, 144, 147, 152, 148, 136, 132, 139, 122, 108, 94, 132, 132, 94, 45};
short Em32_mv07_spd[60] = {0, 22, 48, 54, 58, 64, 70, 84, 86, 83, 93, 96, 103, 99, 76, 71, 59, 66, 83, 99, 89, 89, 96, 102, 109, 109, 108, 105, 105, 111, 121, 128, 136, 128, 104, 100, 101, 113, 114, 107, 98, 96, 93, 98, 102, 112, 146, 138, 106, 102, 100, 100, 100, 94, 145, 105, 70, 58, 32, 0};

void Em132(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  (*Em32_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  if (Water_ck(pEm->Pos_x, pEm->Pos_z) == 0) {
    pEm->Be_flg &= ~BE_NO_SHADOW;
  } else {
    pEm->Be_flg |= BE_NO_SHADOW;
  }
  if (pEm->Routine_0 != EM32_RT_APPEAR) {
    Em32_fade(pEm);
  }
}

void Em32_fade(ENEMY_WORK *pEm) {
  long b;
  long i;
  PARTS_W *pParts;
  long rg;

  i = 0;
  b = 0x80;
  b -= EM32_FP(pEm)->Fade >> 2;
  rg = 0x80;
  rg -= EM32_FP(pEm)->Fade;
  pParts = pEm->pSin_parts_ptr;

  do {
    pParts->Poly_rgb = rg << 16 | rg << 8 | b;
    pParts++;
    i++;
  } while (i < 6);
  if (pEm->Routine_1 != 3) {
    if (++EM32_FP(pEm)->Fade_cnt & 4) {
      EM32_FP(pEm)->Fade_cnt = 0;
      if (EM32_FP(pEm)->Fade) {
        EM32_FP(pEm)->Fade--;
      }
    }
  }
}

void Em32_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM_ATD *pAtd;
  PARTS_W *pP;

  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  SET_MOTION(pEm, 1, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set(&pEm->pKage_work, 0, 0x1900320, 0, pEm->pSin_parts_ptr[3].Workm.t);
  pEm->pHit_m = &pEm->pSin_parts_ptr[3].Workm;
  pEm->Hit_bot = 1400;
  pEm->Hit_top = -250;
  pEm->Hit_rate0 = 0x78;
  pEm->Hit_rate1 = 0xBC;
  pEm->Hit_r = 400;
  pEm->unk140 = 0;
  pAtd = (EM_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pAtd->At_w = pAtd->At_d = 750;
  pAtd->At_h = 600;
  pAtd->Ofs_x = 0;
  pAtd->Ofs_z = 0;
  pAtd->Ofs_y = 0;
  pAtd->At_flg = 0;
  pAtd->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, PL->At_no);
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
  pEm->Timer0 = 0;
  pEm->Timer1 = 0;
  pEm->Life = 1;
  EM32_FP(pEm)->Awake = 1;
  EM32_FP(pEm)->Fast_ok = 1;
  pEm->Be_flg |= BE_BLOOD(3);
  SET_ROUTINE_W(pEm, ((pEm->Type & EM32_TYPE_KIND_MASK) << 8) + EM32_RT_APPEAR);
  switch (pEm->Type & TYPE_KIND_MASK) {
  case EM32_TYPE_FADE_IN:
    pEm->Be_flg |= BE_NO_SCA;
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Timer0 = 2;
    pEm->Damage_cnt = DAMAGE_LOCK;
    break;
  case EM32_TYPE_DROP:
    pEm->Be_flg |= (BE_NO_SCA | BE_NO_GROUND);
    SET_MOTION(pEm, 6, 0, 0, 0);
    pEm->Damage_cnt = DAMAGE_LOCK;
    pEm->Ground = pEm->Sce_free0;
    break;
  case EM32_TYPE_WAIT:
    EM32_FP(pEm)->Awake = 0;
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    break;
  case EM32_TYPE_SLOW:
    EM32_FP(pEm)->Fast_ok = 0;
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    break;
  default:
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    break;
  }
  EM32_SP(pEm)->Type = pEm->Type & EM32_TYPE_KIND_MASK;
  if (pEm->Type & EM32_TYPE_ONCE) {
    EM32_SP(pEm)->Type = 0;
  }
  EM32_SP(pEm)->Pos_x = pEm->Pos_x;
  EM32_SP(pEm)->Pos_y = pEm->Pos_y;
  EM32_SP(pEm)->Pos_z = pEm->Pos_z;
  EM32_SP(pEm)->Pl_y = pEm->Ground;
  EM32_SP(pEm)->Cdir_y = pEm->Cdir_y;
  EM32_SP(pEm)->Timer0 = pEm->Timer0;
  EM32_SP(pEm)->Area = pEm->nFloor;
  EM32_SP(pEm)->Be_flg = pEm->Be_flg & ~BE_NO_DRAW;
  EM32_FP(pEm)->Fade = 0;
  EM32_FP(pEm)->Fade_cnt = 0;
  EM32_FP(pEm)->Cling_flg = 0;
  EM32_FP(pEm)->Cling_cnt = 0;
  EM32_FP(pEm)->Near_cnt = 0;
  EM32_FP(pEm)->Turn_timer = 0;
  EM32_FP(pEm)->Awake_cnt = 0;
  EM32_FP(pEm)->Flee = 0;
  G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em132;
}

void Em32_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  if (Guide_check(pEm->Pos_x, pEm->Pos_z, pEm->nFloor) != 0xFF) {
    Root_ck(pEm, (VECTOR *)&pPl->Pos_x, 0, 0);
  } else {
    pEm->Dest_x = pPl->Pos_x;
    pEm->Dest_z = pPl->Pos_z;
  }
  (*Em32_br[pEm->Routine_1])(pEm);
  (*Em32_mv[pEm->Routine_1])(pEm, Kan, Seq);
  if (pEm->Sca_info & SCAF_STAIRS) {
    Sway_set(pEm, 400, 80, pEm->Slope);
  } else {
    pEm->Be_flg |= BE_SWAY_RETURN;
  }
  if (pPl->Damage_cnt) {
    pPl->Be_flg &= ~BE_DODGE;
  }
}

void Em32_br00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  ushort *pHit;

  if (pEm->At_w < 750) {
    pEm->At_w += 50;
    pEm->At_d = pEm->At_w;
  }
  if (EM32_FP(pEm)->Awake) {
    if (Em32_step_up_ck(pEm)) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
    if (Em32_step_down_ck(pEm)) {
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    }
    pHit = pEm->pSca_hit_data;
    if (pHit && (pHit[4] & 0xF) == 8 && (Rnd() & 1)) {
      EM32_FP(pEm)->Near_cnt = 50;
      EM32_FP(pEm)->Flee = 1;
    }
    if (EM32_FP(pEm)->Fade == 0 && (pPl->Sca_info & SCAF_CLIMB) == 0) {
      if ((long)pEm->L_pl < 1000 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) == 0) {
        DEBUG_NOP();
      }
      if ((long)pEm->L_pl > 1500 && (long)pEm->L_pl < 2500 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) == 0 &&
          pPl->Routine_0 == RT_MOVE) {
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      }
    }
    if (EM32_FP(pEm)->Turn_timer) {
      EM32_FP(pEm)->Turn_timer--;
    } else if (EM32_FP(pEm)->Flee) {
      EM32_FP(pEm)->Flee = 0;
    }
    if (EM32_FP(pEm)->Turn_timer == 0 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300)) {
      pEm->Move_cnt = 0;
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    }
    if ((long)pEm->L_pl < 2000) {
      EM32_FP(pEm)->Near_cnt++;
    }
    if (EM32_FP(pEm)->Near_cnt > 30) {
      EM32_FP(pEm)->Near_cnt = 0;
      pEm->Move_cnt = 0;
      if ((Rnd() & 3) == 0) {
        EM32_FP(pEm)->Flee = 1;
      }
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    }
  } else if ((long)pEm->L_pl < 4500 && Em32_rno_free_ck(pEm, 5 << 8 | RT_MOVE) && (pEm->Sca_info & SCAF_HIT_WALL) &&
             ++EM32_FP(pEm)->Awake_cnt > 15 && pEm->nFloor == pPl->nFloor && pEm->Pos_y == pPl->Pos_y) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
}

void Em32_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Dir;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2++;
    pEm->Timer3 = 0;
    if (pEm->Water != 0 && pEm->Water < pEm->Pos_y) {
      SET_MOTION(pEm, 1, 0, 0xF, 0);
    } else if (Rnd() & 1) {
      SET_MOTION(pEm, 3, 0, 0xF, 0);
      if ((Rnd() & 1) && EM32_FP(pEm)->Fast_ok) {
        SET_MOTION(pEm, 4, 0, 0xF, 0);
      }
    } else {
      SET_MOTION(pEm, 2, 0, 0xF, 0);
    }
    pEm->Move_cnt = Rnd() & 7;
    pEm->Timer2 = 1;
    Spd_get(pEm, Kan, Seq, 0);
  case 1:
    Dir = pEm->Cdir_y;
    if (EM32_FP(pEm)->Flee == 0) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
    } else {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, -16);
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Timer2) {
      pEm->Timer2 = 0;
      pEm->Spd_x = 0;
    }
    if ((pEm->Move_cnt & 0xF) == 12 && pEm->Move_no != 1) {
      Snd_se_enem(8, pEm);
    }
    Joint_move(pEm, Kan, Seq, 0x100);
    Add_speedXZ(pEm, 0);
    Em32_mouth_morph(pEm);
    break;
  }
}

long Em32_step_up_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;
  long Pos[7];
  long Y;
  ushort *pHit;

  pHit = pEm->pSca_hit_data;
  if (pHit && (pHit[4] & 0xF) == 7) {
    if (Oma_obj_ck_all(Pos, pEm)) {
      return 0;
    }
    Sv.vx = 1600;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y - 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 0);
    if (Y != Pos[1]) {
      return 0;
    }
    Sv.vx = pEm->At_w + 1600;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y - 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 0);
    if (Y != Pos[1]) {
      return 0;
    }
    Sv.vx = 1000;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y - 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 0);
    if (Y != Pos[1]) {
      return 0;
    }
    Sv.vx = 1767;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y + 285, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y - 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 0);
    if (Y != Pos[1]) {
      return 0;
    }
    Rot_vector(pEm->Cdir_y - 285, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y - 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 0);
    if (Y != Pos[1]) {
      return 0;
    }
    return 1;
  }
  return 0;
}

void Em32_br01(ENEMY_WORK *pEm) {
}

void Em32_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR V;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    V.vx = 1600;
    V.vz = 0;
    pEm->Spd_x = V.vx / 25;
    pEm->Spd_z = V.vz / 25;
    pEm->Spd_y = 0;
    pEm->pSin_parts_ptr[3].Be_flg &= ~PBE_KEEP_WORKM;
    SET_MOTION(pEm, 5, 0, 0xF, 0);
    pEm->Routine_2++;
    pEm->Be_flg |= BE_NO_GROUND;
    EM32_FP(pEm)->nFloor_bak = pEm->nFloor;
    pEm->nFloor = -1;
    if (pEm->Water != 0 && pEm->Water < pEm->Pos_y) {
      Snd_se_enem(6, pEm);
    }
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x100) == 0) {
      Add_speedXYZ(pEm, 0, 0);
    } else {
      pEm->Routine_2++;
    }
    break;
  case 2:
    pEm->Timer3 = 0;
    if (pEm->Water != 0 && pEm->Water < pEm->Pos_y) {
      SET_MOTION(pEm, 1, 0, 0xF, 0);
    } else if (Rnd() & 1) {
      SET_MOTION(pEm, 3, 0, 0xF, 0);
      if ((Rnd() & 1) && EM32_FP(pEm)->Fast_ok) {
        SET_MOTION(pEm, 4, 0, 0xF, 0);
      }
    } else {
      SET_MOTION(pEm, 2, 0, 0xF, 0);
    }
    pEm->Be_flg &= ~BE_NO_GROUND;
    pEm->Move_cnt = Rnd() & 7;
    pEm->Timer2 = 1;
    Spd_get(pEm, Kan, Seq, 0);
    Oba_pos_reset((OM_ATD *)&pEm->At_no);
    SET_ROUTINE(pEm, RT_MOVE, 0, 1, 0);
    pEm->nFloor = EM32_FP(pEm)->nFloor_bak + 1;
    pP = pEm->pSin_parts_ptr;
    pP->Old_y += 1800;
    pEm->Ground = pEm->Pos_y = pEm->nFloor * -1800;
    Joint_move(pEm, Kan, Seq, 0x100);
    break;
  }
}

long Em32_step_down_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;
  long Pos[7];
  long Y;
  ushort *pHit;

  pHit = pEm->pSca_hit_data;
  if (pHit && (pHit[4] & 0xF) == 8) {
    Sv.vx = 1500;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y + 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 4);
    if (Y < Pos[1]) {
      return 0;
    }
    Sv.vx = pEm->At_w + 1500;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y + 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 4);
    if (Y < Pos[1]) {
      return 0;
    }
    Sv.vx = 1000;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    Pos[0] = Sv.vx + pEm->Pos_x;
    Pos[1] = pEm->Pos_y + 1800;
    Pos[2] = Sv.vz + pEm->Pos_z;
    Y = Sca_get_ground((VECTOR *)Pos, pEm->At_w, 0x8000, 4);
    if (Y < Pos[1]) {
      return 0;
    }
    if (Oma_obj_ck_all(Pos, pEm)) {
      return 0;
    }
    return 1;
  }
  return 0;
}

void Em32_br02(ENEMY_WORK *pEm) {
}

void Em32_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Pos[3];
  SVECTOR V;
  short Spd;

  switch (pEm->Routine_2) {
  case 0:
    V.vx = 1500;
    V.vz = 0;
    pEm->Spd_y = 90;
    pEm->pSin_parts_ptr[3].Be_flg &= ~PBE_KEEP_WORKM;
    pEm->Timer2 = 16;
    pEm->Timer3 = 0;
    pEm->Routine_2++;
    pEm->Be_flg |= BE_NO_GROUND;
    EM32_FP(pEm)->nFloor_bak = pEm->nFloor;
    pEm->nFloor = -1;
    SET_MOTION(pEm, 6, 0, 0xF, 0);
  case 1:
    Spd = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_y = Spd;
    if (Joint_move(pEm, Kan, Seq, 0x100) == 0) {
      Add_speedXZ(pEm, 0);
      if (pEm->Water != 0 && pEm->Pos_y > Water_ck(pEm->Pos_x, pEm->Pos_z)) {
        Snd_se_enem(0, pEm);
      }
      if (pEm->Move_cnt == 5) {
        pEm->Ground = pEm->Pos_y + 1800;
      }
      if (pEm->Move_cnt > 4 && pEm->Move_cnt < 25) {
        pEm->Pos_y += pEm->Spd_y;
      }
      pEm->Timer2--;
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Be_flg &= ~BE_NO_GROUND;
      Oba_pos_reset((OM_ATD *)&pEm->At_no);
      pEm->nFloor = EM32_FP(pEm)->nFloor_bak - 1;
      pEm->Pos_y = pEm->nFloor * -1800;
    }
    if (pEm->Water != 0 && pEm->pSin_parts_ptr->Workm.t[1] > pEm->Water && pEm->Timer3 == 0) {
      pEm->Timer3 = 1;
      Pos[0] = pEm->Pos_x;
      Pos[1] = pEm->Water;
      Pos[2] = pEm->Pos_z;
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1C00, pEm->Cdir_y - ANG_180), &IDMATRIX, (SVECTOR *)Pos, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1800, pEm->Cdir_y - 2348), &IDMATRIX, (SVECTOR *)Pos, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1800, pEm->Cdir_y - 1748), &IDMATRIX, (SVECTOR *)Pos, 0);
      Snd_se_enem(5, pEm);
    }
  }
}

void Em32_br03(ENEMY_WORK *pEm) {
}

void Em32_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long X;
  long Z;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Timer2 = 120;
    pEm->Routine_2++;
    SET_MOTION(pEm, 9, 0, 3, 0);
    Sway_set(pEm, 300, 60, pEm->Slope);
    SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | RT_EM_DAMAGE);
    pPl->pEnemy_ptr = pEm;
    Set_base_pos(pPl, Kan, Seq, 0);
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pEm->Be_flg |= (BE_GRAB | BE_NO_PUSH);
    pPl->Be_flg |= (BE_GRAB | BE_NO_PUSH);
  case 1:
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    Null_pos_set(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2++;
    }
    pEm->Pos_x -= pEm->Hokan_flg * (pEm->Pos_x - X) >> 2;
    pEm->Pos_z -= pEm->Hokan_flg * (pEm->Pos_z - Z) >> 2;
    break;
  case 2:
    SET_MOTION(pEm, 0xA, 0, 0xF, 0);
    Set_base_pos(pPl, Kan, Seq, 0);
    pEm->Routine_2++;
  case 3:
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    Null_pos_set(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      pEm->Routine_2++;
    }
    if (pEm->Move_cnt == 22 || pEm->Move_cnt == 30 || pEm->Move_cnt == 60) {
      V.vx = 100;
      V.vy = V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &V, 0);
      V.vx = 0;
      V.vy = V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &V, 0);
    }
    if (Gacha_ch()) {
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
      }
      if (pEm->Move_cnt) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &V, 0);
      }
    }
    pEm->Pos_x -= pEm->Hokan_flg * (pEm->Pos_x - X) >> 3;
    pEm->Pos_z -= pEm->Hokan_flg * (pEm->Pos_z - Z) >> 3;
    break;
  case 4:
    SET_MOTION(pEm, 0xB, 0, 0xF, 0);
    Set_base_pos(pPl, Kan, Seq, 0);
    pEm->Routine_2++;
  case 5:
    if (pEm->At_w < 750) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    Null_pos_set(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Be_flg |= BE_SWAY_RETURN;
    }
    break;
  }
}

void Em32_br04(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  short Dx;
  short Dz;

  pEm->Cdir_y += Em32_br04_turn[pEm->Move_cnt];
  pEm->Cdir_y += (Rnd() & 0xF) - 7;
  if (pEm->Routine_2 == 1 && pEm->Move_cnt > 7 && pEm->Move_cnt < 20) {
    if (EM32_FP(pEm)->Flee == 0) {
      if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 420) == 0) {
        pEm->Move_cnt = 20;
        pEm->Hokan_flg = 7;
      }
    } else {
      Dx = pPl->Pos_x - pEm->Pos_x;
      Dz = pPl->Pos_z - pEm->Pos_z;
      if (Goto00_ck(pEm, pEm->Pos_x - Dx, pEm->Pos_z - Dz, 420) == 0) {
        pEm->Move_cnt = 20;
        pEm->Hokan_flg = 7;
      }
    }
  }
}

void Em32_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 7, 0, 7, 0);
    pEm->Routine_2++;
    pEm->pSin_parts_ptr->Hokan_y = 0;
  case 1:
    if (pEm->At_w < 750) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    pEm->Spd_x = Em32_mv04_spd[pEm->Move_cnt];
    pEm->Spd_x += (Rnd() & 0x1F) - 15;
    pEm->Spd_z = 0;
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM32_FP(pEm)->Turn_timer = Rnd() & 0x58;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    Em32_mouth_morph(pEm);
    if ((pEm->Water == 0 || pEm->Water > pEm->Pos_y) && (pEm->Move_cnt & 0xF) == 12) {
      Snd_se_enem(8, pEm);
    }
    break;
  }
}

void Em32_br07(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (pEm->Move_cnt > 20 && pEm->Move_cnt < 53) {
    pEm->Cdir_y -= 64;
  }
}

void Em32_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 8, 0, 7, 0);
    pEm->Routine_2++;
    pEm->pSin_parts_ptr->Hokan_y = 0;
  case 1:
    if (pEm->At_w < 750) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    pEm->Spd_x = Em32_mv07_spd[pEm->Move_cnt];
    pEm->Spd_x += (Rnd() & 0x1F) - 15;
    pEm->Spd_z = 0;
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM32_FP(pEm)->Turn_timer = Rnd() & 0x58;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    Em32_mouth_morph(pEm);
    if ((pEm->Water == 0 || pEm->Water > pEm->Pos_y) && (pEm->Move_cnt & 0xF) == 12) {
      Snd_se_enem(8, pEm);
    }
    break;
  }
}

void Em32_br05(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Add;

  if (pEm->Routine_2 == 1 && pEm->Move_cnt > 5 && pEm->Move_cnt < 20 && (long)pEm->L_pl < 1000 &&
      Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) == 0 && pPl->Routine_0 == RT_MOVE && pPl->Routine_1 < PL_MV_DODGE) {
    if (EM32_FP(pEm)->Cling_cnt < 3 && pEm->pSin_parts_ptr->Workm.t[1] < pPl->Pos_y - 1200) {
      EM32_FP(pEm)->Cling_cnt++;
      Em32_cling_cnt_set(EM32_FP(pEm)->Cling_cnt);
      if (EM32_FP(pEm)->Cling_cnt < 3) {
        pPl->pEnemy_ptr = pEm;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        SET_ROUTINE(pPl, RT_EM_DAMAGE, 1, 0, 0);
      } else {
        pPl->pEnemy_ptr = pEm;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        SET_ROUTINE(pPl, RT_EM_DAMAGE, 2, 0, 0);
      }
      pEm->pSin_parts_ptr->Old_y = 0;
      pEm->Pos_y = pEm->pSin_parts_ptr->Workm.t[1];
      pEm->Routine_2++;
      Snd_se_enem(1, pEm);
      if (EM32_FP(pEm)->Awake == 0) {
        pEm->Be_flg &= ~BE_NO_SCA;
        EM32_FP(pEm)->Awake = 1;
      }
    } else {
      if (Rnd() & 1) {
        Add = 400;
      } else {
        Add = -400;
      }
      pEm->Cdir_y += Add;
    }
  }
  if ((pPl->Routine_0 == RT_DIE || pPl->Routine_0 == RT_DEAD) && EM32_FP(pEm)->Cling_flg == 1) {
    EM32_FP(pEm)->Cling_flg = 0;
    EM32_FP(pEm)->Cling_cnt--;
    Em32_cling_cnt_set(EM32_FP(pEm)->Cling_cnt);
    if (EM32_FP(pEm)->Cling_cnt == 0) {
      pPl->Damage_cnt &= ~DAMAGE_LOCK;
    }
    pEm->Type &= ~TYPE_NO_TARGET;
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em32_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR Pos;
  PL_HIT Hit0;
  PL_HIT Hit1;
  SVECTOR Sv0;
  SVECTOR Sv1;
  long Ret0;
  long Ret1;
  long Life;
  ENEMY_WORK *pPl = PL;

  Sv0.vx = 1200;
  Sv0.vy = 400;
  Sv0.vz = 800;
  Sv0.pad = 400;
  Hit0.pPos = &pEm->pSin_parts_ptr[3].Workm.t[0];
  Hit0.pSize = (short *)&Sv0;
  Hit0.Dir = pEm->Cdir_y;
  Hit0.Flg = 0x81;
  Sv1.vx = 1200;
  Sv1.vy = -400;
  Sv1.vz = 800;
  Sv1.pad = 400;
  Hit1.pPos = &pEm->pSin_parts_ptr[3].Workm.t[0];
  Hit1.pSize = (short *)&Sv1;
  Hit1.Dir = pEm->Cdir_y;
  Hit1.Flg = 0x82;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xC, 0, 7, 0);
    pEm->Timer2 = 0;
    pEm->Routine_2++;
    pEm->Type |= TYPE_NO_TARGET;
    if (EM32_FP(pEm)->Awake == 0) {
      pEm->Be_flg |= BE_NO_SCA;
    }
  case 1:
    if (pEm->Move_cnt < 10) {
      Ret0 = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit0, pPl);
    }
    Ret1 = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit1, pPl);
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Type &= ~TYPE_NO_TARGET;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
    }
    if (EM32_FP(pEm)->Awake == 0 && pEm->Move_cnt >= 15 && Sca_get_ground((VECTOR *)&pEm->Pos_x, pEm->At_w, 0x200, 0) <= 0) {
      pEm->Be_flg &= ~BE_NO_SCA;
      EM32_FP(pEm)->Awake = 1;
    }
    if (pEm->Move_cnt == 23) {
      Snd_se_enem(0, pEm);
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    SET_MOTION(pEm, 0xD, 0, 7, 0);
    EM32_FP(pEm)->Cling_flg = 1;
    pEm->Be_flg |= BE_NO_GROUND;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    EM32_FP(pEm)->Cling_dir = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
    EM32_FP(pEm)->Cling_dir = (EM32_FP(pEm)->Cling_dir - pPl->Cdir_y) & 0xfff;
    Sv0.vx = (Rnd() & 8) - 4;
    Sv0.vy = 0;
    Sv0.vz = (Rnd() & 8) - 4;
    Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv0, 0);
    Rumble_pulse(2, 0);
    pEm->At_d = pEm->At_w = 100;
    pEm->Routine_2++;
    EM32_FP(pEm)->Pl_y = pPl->Ground;
  case 3:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
    pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
    Pos.vx = pPl->pSin_parts_ptr->Workm.t[0];
    Pos.vz = pPl->pSin_parts_ptr->Workm.t[2];
    Em32_cling_pos(pEm, 350, EM32_FP(pEm)->Cling_dir + pPl->Cdir_y, &Pos.vx);
    break;
  case 4:
    SET_MOTION(pEm, 0xE, 0, 7, 0);
    pEm->Timer2 = 0;
    EM32_FP(pEm)->Fade = 0;
    pEm->Routine_2++;
  case 5:
    if (Gacha_ch() && pEm->Timer2 < 15) {
      pEm->Timer2++;
    }
    if (pEm->Move_cnt == 0) {
      Rumble_ramp(7, 90, 110, 0);
    }
    if (pEm->Move_cnt == 15) {
      Rumble_ramp(10, 110, 130, 0);
    }
    if (pEm->Move_cnt == 30) {
      Rumble_ramp(10, 130, 110, 0);
      Sv0.vx = (Rnd() & 7) - 4;
      Sv0.vy = 0;
      Sv0.vz = (Rnd() & 7) - 4;
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv0, 0);
    }
    if (pEm->Move_cnt == 45) {
      Rumble_ramp(7, 110, 90, 0);
    }
    if (pEm->Move_cnt & 1) {
      EM32_FP(pEm)->Fade += 2;
      if (EM32_FP(pEm)->Fade > 60) {
        EM32_FP(pEm)->Fade = 60;
      }
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      if (pEm->Timer2 >= 15 && pPl->Routine_0 == RT_MOVE && pPl->Routine_1 < PL_MV_DODGE) {
        pPl->pEnemy_ptr = pEm;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | ROUTINE(RT_EM_DAMAGE, 2, 4, 0));
      }
      if (EM32_FP(pEm)->Fade == 60 && pPl->Routine_0 == RT_MOVE && pPl->Routine_1 < PL_MV_DODGE) {
        pPl->pEnemy_ptr = pEm;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | ROUTINE(RT_EM_DAMAGE, 2, 0, 0));
      }
      Life = Pl_life_down(1, 0);
      Rumble_pulse(2, 0);
      Sv0.vx = (Rnd() & 7) - 4;
      Sv0.vy = 0;
      Sv0.vz = (Rnd() & 7) - 4;
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0xA00, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &Sv0, 0);
      if (Life & 2) {
        SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
      }
    }
    pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
    Pos.vx = pPl->pSin_parts_ptr->Workm.t[0];
    Pos.vz = pPl->pSin_parts_ptr->Workm.t[2];
    Em32_cling_pos(pEm, 350, EM32_FP(pEm)->Cling_dir + pPl->Cdir_y, &Pos.vx);
    pEm->Pos_y -= 5;
    if (pEm->Pos_y < pPl->Pos_y - 2000) {
      pEm->Pos_y = pPl->Pos_y - 2000;
    }
    break;
  case 6:
    pPl->Damage_cnt &= ~DAMAGE_LOCK;
    SET_MOTION(pEm, 0xF, 0, 7, 0);
    pEm->Routine_2++;
  case 7:
    if (pEm->At_w < 750) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Type &= ~TYPE_NO_TARGET;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      pEm->Pos_y = pEm->Ground = Sca_get_ground(&Pos, pEm->At_w, 0x8000, 4);
      pEm->nFloor = pEm->Pos_y / -1800;
    }
    break;
  }
}

/* How a worm enters the room, by Type & EM32_TYPE_KIND_MASK */
void (*Em32_appear_tbl[3])() = {Em32_appear_fade, Em32_appear_fade, Em32_appear_drop};
void Em32_cling_pos(ENEMY_WORK *pEm, long Len, short Dir, long *pPos) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;
  MATRIX M;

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
  pEm->Pos_y += pPl->Ground - EM32_FP(pEm)->Pl_y;
  EM32_FP(pEm)->Pl_y = pPl->Ground;
}

void Em32_br06(ENEMY_WORK *pEm) {
}

void Em32_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Spd_y;

  switch (pEm->Routine_2) {
  case 0:
    Snd_se_enem(2, pEm);
    SET_MOTION(pEm, 0xB, 0, 0xF, 0);
    pEm->Spd_y = (pEm->Ground - pEm->Pos_y) / 8;
    pEm->Routine_2++;
    pEm->Move_cnt = 33;
    Spd_y = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_y = Spd_y;
  case 1:
    Spd_y = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Pos_y += Spd_y;
    pEm->Spd_y = Spd_y;
    if (pEm->At_w < 750) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      pEm->Be_flg &= ~BE_NO_GROUND;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Pos_y = pEm->Ground;
      pEm->Be_flg |= BE_SWAY_RETURN;
    }
    pEm->Spd_x -= Rnd() & 7;
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em32_mouth_morph(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Step;

  pP = pEm->pSin_parts_ptr;
  Step = pEm->Timer1 < 3 ? 0x200 : 0x100;
  switch (pEm->Timer1) {
  case 0:
    SA_RATE(pP, 1) = 0x1000;
    if ((long)pEm->L_pl < 3000) {
      pEm->Timer1 = 1;
    }
    break;
  case 1:
    SA_RATE(pP, 0) += Step;
    if (SA_RATE(pP, 0) > 0x1000) {
      SA_RATE(pP, 0) = 0x1000;
    }
    SA_RATE(pP, 1) -= Step;
    if (SA_RATE(pP, 1) < 0) {
      SA_RATE(pP, 1) = 0;
      pEm->Timer1 = 2;
    }
    break;
  case 2:
    SA_RATE(pP, 0) -= Step;
    if (SA_RATE(pP, 0) < 0) {
      SA_RATE(pP, 0) = 0;
      if ((long)pEm->L_pl > 4000) {
        pEm->Timer1 = 3;
      }
    }
    break;
  case 3:
    SA_RATE(pP, 0) += Step;
    if (SA_RATE(pP, 0) > 0x1000) {
      SA_RATE(pP, 0) = 0x1000;
      pEm->Timer1 = 4;
    }
    break;
  case 4:
    SA_RATE(pP, 1) += Step;
    if (SA_RATE(pP, 1) > 0x1000) {
      SA_RATE(pP, 1) = 0x1000;
    }
    SA_RATE(pP, 0) -= Step;
    if (SA_RATE(pP, 0) < 0) {
      SA_RATE(pP, 0) = 0;
      pEm->Timer1 = 0;
    }
    break;
  }
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
}

void Em32_Appear(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em32_appear_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em32_appear_fade(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long i;
  long Pos[3];

  switch (pEm->Routine_2) {
  case 0:
    pP = pEm->pSin_parts_ptr;
    i = 0;
    do {
      pP->Poly_rgb = 0;
      pP++;
      i++;
    } while (i < 6);
    Pos[0] = pEm->Pos_x;
    Pos[2] = pEm->Pos_z;
    if (Oma_obj_ck_all(Pos, pEm)) {
      break;
    }
    pEm->Be_flg &= ~BE_NO_DRAW;
    pEm->Routine_2++;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      if (pEm->Timer0) {
        pEm->Timer0--;
      } else if (pEm->Type & EM32_TYPE_KIND_MASK) {
        pEm->Be_flg &= ~BE_NO_SCA;
        Oba_pos_reset((OM_ATD *)&pEm->At_no);
        pEm->Type &= 0xF0;
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        pEm->Damage_cnt = 0;
      }
    }
    Add_speedXZ(pEm, 0);
    pP = pEm->pSin_parts_ptr;
    i = 0;
    do {
      if (pP->Poly_rgb != 0x808080) {
        pP->Poly_rgb += 0x80808;
      }
      pP++;
      i++;
    } while (i < 6);
  }
  pEm->Timer1 = 0;
  Em32_mouth_morph(pEm);
}

void Em32_appear_drop(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Pos[3];
  short Sv[3];
  short Spd;

  switch (pEm->Routine_2) {
  case 0:
    Pos[0] = pEm->Pos_x;
    Pos[2] = pEm->Pos_z;
    if (Oma_obj_ck_all(Pos, pEm) != 0) {
      break;
    }
    pEm->Be_flg &= ~BE_NO_DRAW;
    pEm->Routine_2++;
  case 1:
    pEm->Spd_y = (pEm->Ground - pEm->Pos_y) / 20;
    pEm->Timer2 = 16;
    pEm->Timer3 = 0;
    pEm->Routine_2++;
    pEm->Be_flg |= BE_NO_GROUND;
  case 2:
    Spd = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_y = Spd;
    if (Joint_move(pEm, Kan, Seq, 0x200) == 0) {
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 4 && pEm->Move_cnt < 25) {
        pEm->Pos_y += pEm->Spd_y;
      }
      if (pEm->Move_cnt == 25 && pEm->Water == 0) {
        Snd_se_enem(0, pEm);
      }
      pEm->Timer2--;
    } else if (pEm->Type & EM32_TYPE_KIND_MASK) {
      pEm->Be_flg &= ~BE_NO_GROUND;
      pEm->Be_flg &= ~BE_NO_SCA;
      Oba_pos_reset((OM_ATD *)&pEm->At_no);
      pEm->Type &= 0xF0;
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Pos_y = pEm->Ground;
    }
    if (pEm->Water != 0 && pEm->pSin_parts_ptr->Workm.t[1] > pEm->Water && pEm->Timer3 == 0) {
      pEm->Timer3 = 1;
      Sv[0] = pEm->Pos_x;
      Sv[1] = pEm->Water;
      Sv[2] = pEm->Pos_z;
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1C00, pEm->Cdir_y - ANG_180), &IDMATRIX, (SVECTOR *)Sv, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1800, pEm->Cdir_y - 2348), &IDMATRIX, (SVECTOR *)Sv, 0);
      Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(0x1800, pEm->Cdir_y - 1748), &IDMATRIX, (SVECTOR *)Sv, 0);
      Snd_se_enem(5, pEm);
    }
  }
  pEm->Timer1 = 0;
  Em32_mouth_morph(pEm);
}

void Em32_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long i;
  long Spd;
  SVECTOR V;

  pEm->Type &= ~TYPE_NO_TARGET;
  if (pEm->Routine_2 == 0 && pEm->Pos_y != pEm->Ground) {
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Life = -1;
    pEm->Routine_2 = 7;
  }
  if (pEm->Routine_2 == 0) {
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Life = -1;
    if (pEm->Damage_no < 4 || (pEm->Damage_no > 11 && pEm->Damage_no < 16) || pEm->Damage_no > 16) {
      pEm->Routine_2 = 2;
    }
    if (Rnd() & 1) {
      pEm->Routine_2 = 2;
    }
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, (Rnd() & 1) + 0xF0012);
    pEm->Timer0 = pPl->Cdir_y + ANG_180;
    pEm->Timer0 &= 0xFFF;
    pEm->Routine_2++;
  case 1:
    Goto01(pEm, pEm->Timer0, 0x100);
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    pEm->Be_flg |= BE_SCALE;
    pEm->Timer0 = 0x1000;
    pEm->Timer3 = 0;
    if (EM32_FP(pEm)->Cling_flg == 1) {
      EM32_FP(pEm)->Cling_flg = 0;
      EM32_FP(pEm)->Cling_cnt--;
      Em32_cling_cnt_set(EM32_FP(pEm)->Cling_cnt);
      if (EM32_FP(pEm)->Cling_cnt == 0) {
        pPl->Damage_cnt &= ~DAMAGE_LOCK;
      }
    }
    SET_MOTION_W(pEm, (Rnd() & 1) + 0x70014);
    Snd_se_enem(3, pEm);
    pEm->Routine_2++;
    pP = pEm->pSin_parts_ptr;
    i = 0;
    do {
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP++;
      i++;
    } while (i < 6);
    V.vx = 0;
    V.vy = 0;
    V.vz = 0;
    Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &V, 0);
    V.vx = (Rnd() & 0xF) - 8;
    V.vy = 0;
    V.vz = (Rnd() & 0xF) - 8;
    Esp_call(ESP_BIT(7, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0xC00, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &V, 0);
  case 3:
    if (pEm->Timer0) {
      pEm->Timer0 -= 0x100;
      pEm->Size_y = pEm->Timer0;
    } else {
      pEm->Routine_2++;
    }
    if (pEm->Timer0 > 0x800 && (pEm->Timer0 & 0x100)) {
      V.vx = (Rnd() & 7) - 4;
      V.vy = 0;
      V.vz = (Rnd() & 7) - 4;
      Esp_call(ESP_BIT(7, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0xA00, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &V, 0);
    }
    if (pEm->Timer3 == 0) {
      pEm->Timer3 = Joint_move(pEm, Kan, Seq, 0x200);
    }
    break;
  case 4:
    pEm->Be_flg |= BE_PARTS_SCALE;
    pEm->Timer0 = 0x1000;
    pEm->Routine_2++;
  case 5:
    if (pEm->Timer0) {
      pP = pEm->pSin_parts_ptr;
      i = 0;
      do {
        pP->Be_flg |= PBE_SCALE;
        pP->Size_x = pEm->Timer0;
        pP->Size_y = 0;
        pP->Size_z = pEm->Timer0;
        pP++;
        i++;
      } while (i < 6);
      pEm->Timer0 -= 0x100;
    } else {
      pP = pEm->pSin_parts_ptr;
      i = 0;
      do {
        pP->Be_flg2 |= BE2_FLOOR_CLIP;
        pP++;
        i++;
      } while (i < 6);
      pEm->Routine_2++;
    }
    if (pEm->Timer3 == 0) {
      pEm->Timer3 = Joint_move(pEm, Kan, Seq, 0x200);
    }
    break;
  case 6:
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    break;
  case 7:
    SET_MOTION(pEm, 0xB, 0, 0xF, 0);
    pEm->Spd_y = (pEm->Ground - pEm->Pos_y) / 8;
    pEm->Routine_2++;
    pEm->Move_cnt = 33;
    Spd = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_y = Spd;
  case 8:
    Spd = pEm->Spd_y;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Pos_y += Spd;
    pEm->Spd_y = Spd;
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      pP = pEm->pSin_parts_ptr;
      i = 0;
      do {
        pP->Be_flg2 |= BE2_FLOOR_CLIP;
        pP++;
        i++;
      } while (i < 6);
      pEm->Routine_2 = 0;
      pEm->Pos_y = pEm->Ground;
      pEm->Be_flg &= ~BE_NO_GROUND;
      pEm->Be_flg |= BE_SWAY_RETURN;
    } else {
      pEm->Spd_x -= Rnd() & 7;
      Add_speedXZ(pEm, 0);
    }
    break;
  }
}

void (*Pldamage_Em32_tbl[4])() = {Em32_pldm00, Em32_pldm01, Em32_pldm02, Em32_pldm00};
void Em32_Dead(ENEMY_WORK *pEm) {
  long *pPos;
  KAGE_WORK *pKage;
  PARTS_W *pP;
  long i;

  switch (pEm->Routine_2) {
  case 0:
    if ((EM32_SP(pEm)->Type & EM32_TYPE_KIND_MASK) == 0) {
      pEm->Routine_2 = 3;
      Em_dead_flg_on(pEm);
      pEm->Type |= TYPE_SCE;
      pEm->At_no = 0;
      break;
    }
    pEm->Pos_x = pEm->Old_x = EM32_SP(pEm)->Pos_x;
    pEm->Pos_y = pEm->Old_y = EM32_SP(pEm)->Pos_y;
    pEm->Pos_z = pEm->Old_z = EM32_SP(pEm)->Pos_z;
    pPos = &pEm->Pos_x;
    pEm->Routine_2++;
  case 1:
    pEm->Life = 1;
    pEm->Type = EM32_SP(pEm)->Type;
    pEm->Ground = EM32_SP(pEm)->Pl_y;
    pEm->Cdir_y = EM32_SP(pEm)->Cdir_y;
    pEm->Timer0 = EM32_SP(pEm)->Timer0;
    pEm->nFloor = EM32_SP(pEm)->Area;
    pEm->Be_flg = EM32_SP(pEm)->Be_flg | BE_NO_DRAW;
    Oba_pos_reset((OM_ATD *)&pEm->At_no);
    pEm->Be_flg &= ~(BE_PARTS_SCALE | BE_SCALE);
    pEm->Size_y = 0x1000;
    pP = pEm->pSin_parts_ptr;
    i = 0;
    do {
      pP->Be_flg2 &= ~BE2_FLOOR_CLIP;
      pP->Poly_rgb = 0x808080;
      pP++;
      i++;
    } while (i < 6);
    pEm->Timer1 = 0;
    pEm->Damage_cnt = 0;
    EM32_FP(pEm)->Awake = 1;
    SET_ROUTINE_W(pEm, ((pEm->Type & EM32_TYPE_KIND_MASK) << 8) + EM32_RT_APPEAR);
    switch (pEm->Type & EM32_TYPE_KIND_MASK) {
    case EM32_TYPE_FADE_IN:
      pEm->Be_flg |= BE_NO_SCA;
      SET_MOTION(pEm, 0, 0, 0, 0);
      pEm->Damage_cnt = DAMAGE_LOCK;
      break;
    case EM32_TYPE_DROP:
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_GROUND);
      SET_MOTION(pEm, 6, 0, 0, 0);
      pEm->Damage_cnt = DAMAGE_LOCK;
      pEm->Ground = pEm->Sce_free0;
      break;
    case EM32_TYPE_ONCE | EM32_TYPE_WAIT:
      EM32_FP(pEm)->Awake = 0;
    default:
      SET_MOTION(pEm, 1, 0, 0, 0);
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      break;
    }
    break;
  case 2:
    break;
  case 3:
    pKage = (KAGE_WORK *)pEm->pKage_work;
    pKage->Prim[0].Code &= Swap32(0xFF000000);
    pKage->Prim[0].Code |= Swap32(0xBF3030);
    pKage->Prim[1].Code &= Swap32(0xFF000000);
    pKage->Prim[1].Code |= Swap32(0xBF3030);
    pEm->Timer0 = 60;
    pEm->Routine_2++;
  case 4:
    pKage = (KAGE_WORK *)pEm->pKage_work;
    if (pEm->Timer0) {
      pEm->Timer0--;
      pKage->Half_x += 8;
      pKage->Half_z += 8;
    }
    break;
  case 5:
    break;
  }
  EM32_FP(pEm)->Fade = 0;
  EM32_FP(pEm)->Fade_cnt = 0;
  EM32_FP(pEm)->Cling_flg = 0;
  EM32_FP(pEm)->Near_cnt = 0;
  EM32_FP(pEm)->Turn_timer = 0;
}

long Em32_rno_free_ck(ENEMY_WORK *pSelf, ushort Routine) {
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;

  for (ppEm = &G.pEnemy[2]; ppEm != G.pEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (pEm != pSelf && pEm->Id == EM_MIMIZU_S && (pEm->Be_flg & BE_ACTIVE) &&
        *(ushort *)&pEm->Routine_0 == Swap16(Routine)) {
      return 0;
    }
  }
  return 1;
}

void Pldamege_Em132(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya = pEm->pEnemy_ptr;

  if (pOya->Routine_0 != RT_MOVE) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    pEm->Be_flg |= BE_SWAY_RETURN;
    pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pOya->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    Player_move(pEm);
  } else {
    (*Pldamage_Em32_tbl[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em32_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  ENEMY_WORK *pOya;
  short X;
  short Z;

  pOya = pEm->pEnemy_ptr;
  Dir = pEm->Routine_3 ? 0 : ANG_180;
  switch (pEm->Routine_2) {
  case 0:
    if (pEm->Routine_3) {
      SET_MOTION(pEm, 0, 0, 3, 0);
    } else {
      SET_MOTION(pEm, 0, 0, 3, 0);
    }
    Sway_set(pEm, 300, 60, pEm->Slope);
    pEm->Routine_2++;
  case 1:
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    Goto01(pEm, pOya->Cdir_y + Dir, 300);
    pEm->Cdir_y += Dir;
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= Dir;
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2++;
    }
    pEm->Pos_x -= pEm->Hokan_flg * (pEm->Pos_x - X) >> 2;
    pEm->Pos_z -= pEm->Hokan_flg * (pEm->Pos_z - Z) >> 2;
    break;
  case 2:
    if (pEm->Routine_3) {
      SET_MOTION(pEm, 1, 0, 7, 0);
    } else {
      SET_MOTION(pEm, 1, 0, 7, 0);
    }
    Rumble_pulse(3, 10);
    Rumble_set(3, 200, 14);
    Rumble_pulse(7, 15);
    Rumble_set(3, 250, 19);
    Rumble_pulse(3, 20);
    Rumble_set(3, 210, 24);
    Rumble_pulse(3, 25);
    Rumble_set(3, 150, 29);
    pEm->Routine_2++;
  case 3:
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    pEm->Cdir_y += Dir;
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= Dir;
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2++;
      Rumble_pulse(3, 10);
      Rumble_set(3, 200, 14);
      Rumble_pulse(7, 15);
      Rumble_set(3, 150, 19);
      Rumble_pulse(3, 20);
    }
    if (Gacha_ch() && Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2++;
      Rumble_pulse(3, 10);
      Rumble_set(3, 200, 14);
      Rumble_pulse(7, 15);
      Rumble_set(3, 150, 19);
      Rumble_pulse(3, 20);
    }
    pEm->Pos_x -= pEm->Hokan_flg * (pEm->Pos_x - X) >> 3;
    pEm->Pos_z -= pEm->Hokan_flg * (pEm->Pos_z - Z) >> 3;
    break;
  case 4:
    if (pEm->Routine_3) {
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Be_flg |= BE_SWAY_RETURN;
    } else {
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Be_flg |= BE_SWAY_RETURN;
    }
    pEm->Routine_2++;
  case 5:
    pEm->Cdir_y += Dir;
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= Dir;
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Neck_flg &= ~NECK_FORWARD;
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pOya->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
    break;
  }
}

void Em32_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  ENEMY_WORK *pOya;

  pOya = pEm->pEnemy_ptr;
  Dir = pEm->Routine_3 ? 0 : ANG_180;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 6, 0, 7, 0);
    Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Routine_2++;
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Neck_flg &= ~NECK_FORWARD;
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}

void Em32_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya;
  long Ret;

  pOya = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 6, 0, 7, 0);
    pEm->Routine_2++;
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2++;
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    SET_MOTION(pEm, 7, 0, 7, 0);
    pEm->Routine_2++;
    pEm->Routine_3 = 0;
    pEm->Neck_flg |= NECK_FORWARD;
  case 3:
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 9;
    }
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_3++;
      if (pEm->Routine_3 > 2) {
        pEm->Routine_2++;
      }
      Ret = Pl_life_down(4, 0);
      if (Ret & 2) {
        SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
      }
    } else if ((G.Padd_trg & (PADD_AIM_BOTH | PADD_R_FULL | PADD_L | PADD_R | PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT)) && Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_3++;
      if (pEm->Routine_3 > 2) {
        pEm->Routine_2++;
      }
      Ret = Pl_life_down(4, 0);
      if (Ret & 2) {
        SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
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
      pEm->Spd_x = -5;
      pEm->Spd_z = -6;
    }
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Neck_flg &= ~NECK_FORWARD;
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 12) {
      Em32_shake_off();
      Em32_cling_cnt_set(0);
    }
    break;
  }
}

long Em32_shake_off(void) {
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;

  for (ppEm = &G.pEnemy[2]; ppEm != G.pEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (pEm->Id == EM_MIMIZU_S && (pEm->Be_flg & BE_ACTIVE) && EM32_FP(pEm)->Cling_flg == 1) {
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Routine_3 = 0;
      EM32_FP(pEm)->Cling_flg = 0;
    }
  }
  return 0;
}

long Em32_cling_cnt_set(long v) {
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;

  for (ppEm = &G.pEnemy[2]; ppEm != G.pEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (pEm->Id == EM_MIMIZU_S && (pEm->Be_flg & BE_ACTIVE)) {
      EM32_FP(pEm)->Cling_cnt = v;
    }
  }
  return 0;
}
