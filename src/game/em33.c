#include "types.h"
#include "snd_work.h"
#include "byteorder.h"
#include "gte_types.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sub.h"
#include "msl_func.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sca.h"
#include "room.h"
#include "root_ck.h"
#include "em_id.h"

/* Worm (em33). */

#define EM33_AT(pEm) ((EM_ATD *)&(pEm)->At_no)

typedef struct EM33_TBL5 {
  short v[5];
} EM33_TBL5;

typedef struct EM33_TBL8 {
  short v[8];
} EM33_TBL8;

typedef struct EM33_POS {
  long x, y, z;
} EM33_POS;

void Em33_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_fade_in(ENEMY_WORK *pEm, long n);
void Em33_part_at_set(ENEMY_WORK *pEm, long n);
void Em33_rumble3(void);
ENEMY_WORK *Em33_alloc(ENEMY_WORK *pSrc);

void Em33_body_swell(ENEMY_WORK *pEm);
void Em33_hole_dust(ENEMY_WORK *pEm);
void Em33_puff_set(ENEMY_WORK *);
void Em33_seg_set(ENEMY_WORK *pEm, long a, ENEMY_WORK *pOya, long n);
void Em33_part_place(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB, short n);
void Em33_body_place(ENEMY_WORK *pEm);
void Em33_body_retract(ENEMY_WORK *pEm);
void Em33_crawl_disp(ENEMY_WORK *pEm);
void Em33_sound_at(long Id, ENEMY_WORK *pEm, EM33_POS *pPos);
void Em33_hole_pick(ENEMY_WORK *pEm, long Init);
void Em33_rumble5(void);
void Em33_hole_disp(ENEMY_WORK *pEm);
void Em33_set_blood(ENEMY_WORK *pEm);
void Em33_shock_set(ENEMY_WORK *pEm);
void Em33_dm3b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_Move(ENEMY_WORK *, ulong, ulong);
void Em33_Damage(ENEMY_WORK *, ulong, ulong);
void Em33_Die(ENEMY_WORK *, ulong, ulong);
void Em33_br00(ENEMY_WORK *);
void Em33_br01(ENEMY_WORK *);
void Em33_br03(ENEMY_WORK *);
void Em33_br04(ENEMY_WORK *);
void Em33_br06(ENEMY_WORK *);
void Em33_br07(ENEMY_WORK *pEm);
void Em33_br08(ENEMY_WORK *);
void Em33_br09(ENEMY_WORK *);
void Em33_br0a(ENEMY_WORK *);
void Em33_mv_nop();
void Em33_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv06();
void Em33_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em33_mv0a(ENEMY_WORK *, ulong, ulong);
void Em33_hole0_disp(ENEMY_WORK *);
void Em33_hole1_disp(ENEMY_WORK *);
void Em33_hole2_disp(ENEMY_WORK *);
void Em33_hole3_disp(ENEMY_WORK *);
void Em33_hide_all(ENEMY_WORK *);
void Em33_dm00(ENEMY_WORK *, ulong, ulong);
void Em33_dm3a(ENEMY_WORK *, ulong, ulong);
void Em33_dm3e(ENEMY_WORK *, ulong, ulong);
void Em133(ENEMY_WORK *pEm);

extern ushort Em33_rumble_tbl[0xF4];
extern void (*Em33_routine_0[9])();
extern short Em33_seg_at_w[10];

ushort Em33_rumble_tbl[0xF4] = {
    0x10, 0x30, 0xD0, 0xF0, 0x15E, 0x17E, 0x19E, 0x0,
    0x2, 0x4, 0x64, 0x0, 0x2, 0x8, 0xEC, 0x6,
    0x3, 0x16, 0x28B4, 0xE, 0x1, 0x6, 0x0, 0xFFFF,
    0x2, 0x3, 0x3C, 0x0, 0x2, 0x5, 0xD8, 0x3,
    0x2, 0x4E, 0x3C, 0x8, 0x2, 0xD, 0xF4, 0x56,
    0x3, 0x37, 0x543C, 0x63, 0x2, 0xB, 0xE4, 0x9A,
    0x3, 0x2D, 0x98, 0xA5, 0x2, 0x6, 0x58, 0x14,
    0x2, 0x4, 0x78, 0x1E, 0x2, 0xC, 0x4C, 0x30,
    0x2, 0x3, 0xC0, 0x41, 0x2, 0x4, 0x6C, 0x4A,
    0x2, 0x5, 0xA0, 0x7B, 0x2, 0x5, 0x5C, 0x8B,
    0x2, 0x7, 0xB4, 0x26, 0x2, 0x4, 0x78, 0x6E,
    0x1, 0x8, 0x0, 0x1, 0xC, 0x52, 0x1, 0x1,
    0x61, 0x1, 0xC, 0x96, 0x1, 0x2, 0xA6, 0xFFFF,
    0x3, 0x4, 0xE400, 0x0, 0x2, 0x5, 0xE4, 0x4,
    0x3, 0xB, 0x1898, 0x9, 0x1, 0x4, 0x4, 0xFFFF,
    0x2, 0x4, 0x7C, 0x0, 0x2, 0x10, 0xFF, 0x4,
    0x2, 0x4, 0x9C, 0x14, 0x3, 0x39, 0xB4, 0x18,
    0x3, 0x15, 0xFF00, 0x33, 0x2, 0x6, 0x80, 0x46,
    0x3, 0x16, 0xFF00, 0x53, 0x2, 0x7, 0x84, 0x64,
    0x3, 0x1A, 0x64, 0x6C, 0x1, 0x4, 0x4, 0x1,
    0x1, 0x33, 0x1, 0x6, 0x46, 0x1, 0x6, 0x65,
    0x1, 0x3, 0x72, 0x1, 0x1, 0x78, 0xFFFF, 0x2,
    0x4, 0x3C, 0x0, 0x2, 0x6, 0x9C, 0x4, 0x3,
    0xD, 0x46C, 0xA, 0x1, 0x3, 0x4, 0xFFFF, 0x2,
    0x4, 0x48, 0x0, 0x2, 0x7, 0xFF, 0x4, 0x3,
    0x13, 0x2890, 0xB, 0x1, 0x4, 0x3, 0xFFFF, 0x2,
    0x22, 0x5C, 0x0, 0x2, 0x19, 0x80, 0x2C, 0x2,
    0x6, 0xD8, 0x45, 0x2, 0x5, 0x3C, 0x27, 0x2,
    0x5, 0xB4, 0x22, 0x3, 0x8, 0x9C, 0x4B, 0x1,
    0x4, 0x1F, 0x1, 0x1, 0x26, 0x1, 0x4, 0x43,
    0x1, 0x1, 0x4A, 0xFFFF,
};
void (*Em33_routine_0[9])() = {Em33_Init, Em33_Move, Em33_Damage, Em33_Die, 0, 0, 0, 0, 0};
short Em33_seg_at_w[10] = {0, 1000, 1000, 800, 800, 800, 700, 0, 1400, 0};
void (*Em33_br[11])(ENEMY_WORK *pEm) = {Em33_br00, Em33_br01, Em33_br00, Em33_br03, Em33_br04, Em33_br00, Em33_br06, Em33_br07, Em33_br08, Em33_br09, Em33_br0a};
void (*Em33_mv[11])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em33_mv_nop, Em33_mv01, Em33_mv_nop, Em33_mv03, Em33_mv04, Em33_mv_nop, Em33_mv06, Em33_mv07, Em33_mv08, Em33_mv09, Em33_mv0a};

void Em133(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long y;
  PARTS_W *pP;
  ENEMY_WORK *pTop;
  MATRIX M;
  VECTOR Out;

  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (!(pEm->Type & EM30_TYPE_SEG)) {
    if (*(short *)&pEm->Routine_0 == Swap16(6 << 8 | RT_MOVE)) {
      pEm->At_no = 0;
    }
    (*Em33_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    pEm->pEnemy_ptr = pPl;
    Rot_neck_em(pEm, pEm->Cdir_y);
    Em_seq_sound(pEm);
    if (EM33_FP(pEm)->Swell) {
      Em33_body_swell(pEm);
    }
    if (EM33_FP(pEm)->Esp_timer) {
      EM33_FP(pEm)->Esp_timer--;
    }
    if (EM33_FP(pEm)->Dust_cnt) {
      EM33_FP(pEm)->Dust_cnt--;
      Em33_hole_dust(pEm);
    } else if (EM33_FP(pEm)->Break_in) {
      EM33_FP(pEm)->Break_in = 0;
    }
    pP = pEm->pSin_parts_ptr;
    if (pP->Be_flg2 & BE2_DRAW) {
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Type &= ~TYPE_SCE;
    } else {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_NO_SHADOW;
      pEm->Type |= TYPE_SCE;
    }
    y = pEm->Pos_y;
    if (y < 0) {
      EM33_AT(pEm)->Ofs_y = -y;
      EM33_AT(pEm)->At_h = 800 - y;
    } else {
      EM33_AT(pEm)->Ofs_y = 0;
      EM33_AT(pEm)->At_h = 800;
    }
  } else {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    pP = &pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no];
    if (pP->Be_flg2 & BE2_DRAW) {
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      ((uchar *)pEm->pKage_work)[0xE] |= 0x80;
      pEm->Type &= ~TYPE_SCE;
    } else {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      ((uchar *)pEm->pKage_work)[0xE] &= 0x7F;
      pEm->Type |= TYPE_SCE;
    }
    if (pEm->Routine_0 == RT_DAMAGE) {
      (*Em33_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    }
    if (*(short *)&pTop->Routine_0 == Swap16(6 << 8 | RT_DAMAGE)) {
      pEm->At_no = 0;
    }
    M = *(MATRIX *)&IDMATRIX;
    MulMatrix2(EM33_AT(pEm)->pM, &M);
    EM33_AT(pEm)->Ofs_y = 0;
    ApplyMatrix(&M, (SVECTOR *)&EM33_AT(pEm)->Ofs_x, &Out);
    y = EM33_AT(pEm)->pM->t[1] + Out.vy;
    if (y < 0) {
      EM33_AT(pEm)->Ofs_y = -y;
      EM33_AT(pEm)->At_h = 800 - y;
    } else {
      EM33_AT(pEm)->At_h = 800;
    }
    pEm->Pos_x = EM33_AT(pEm)->Pos_x;
    pEm->Pos_y = EM33_AT(pEm)->Pos_y;
    pEm->Pos_z = EM33_AT(pEm)->Pos_z;
  }
  Em33_puff_set(pEm);
}

void Em33_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  PARTS_W *pP = pEm->pSin_parts_ptr;
  uchar i;

  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Spray_no = pEm->Spray_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Free[0] = 0;
  EM33_FP(pEm)->Sa_step = 0;
  EM33_FP(pEm)->Mv_alt = 0;
  EM33_FP(pEm)->Shrink = 0;
  EM33_FP(pEm)->Shocked = 0;
  EM33_FP(pEm)->Underground = 0;
  EM33_FP(pEm)->Hole_no = 1;
  EM33_FP(pEm)->Hit_cnt = 0;
  EM33_FP(pEm)->Out_hole = 0;
  EM33_FP(pEm)->Out_hole = 1;
  EM33_FP(pEm)->Leave_flg = 0;
  EM33_FP(pEm)->unk1DE = 0;
  EM33_FP(pEm)->Dust_cnt = 0;
  EM33_FP(pEm)->Dying = 0;
  EM33_FP(pEm)->Swell = 0x210;
  EM33_FP(pEm)->unk1E2 = 0;
  EM33_FP(pEm)->Fade_cnt = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[0].Workm.t);
  pEm->Be_flg |= BE_NO_PUSH;
  pEm->At_pEm = pEm;
  if (pEm->Id == EM_MIMIZU0) {
    pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SCA);
  } else {
    pEm->Be_flg |= BE_NO_OMA;
  }
  if (pEm->Id == EM_MIMIZU0) {
    pEm->At_w = pEm->At_d = 1200;
    EM33_FP(pEm)->unk1DE = 1;
    pEm->Pos_y = 200;
  } else {
    pEm->Status_flg |= ACT_HALF_BLAST;
    pEm->At_w = pEm->At_d = 1100;
  }
  pEm->At_h = 800;
  pEm->Ofs_x = 400;
  pEm->Ofs_z = 0;
  pEm->Ofs_y = 0;
  pEm->At_flg = 0;
  pEm->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->At_no |= 0x80;
  EM33_FP(pEm)->At_no_save = pEm->At_no;
  pEm->pHit_m = &pEm->pSin_parts_ptr[0].Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -1400;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 180;
  pEm->Hit_r = 1000;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr + 8;
  pEm->Neck_no = 8;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 0;
  NECK_FP(pP)->L_rot_y = 0x300;
  NECK_FP(pP)->L_rot_z = 0;
  pEm->Be_flg |= BE_BLOOD(3);
  pEm->Pos_x = -4000;
  pEm->Pos_z = -19000;
  pEm->Cdir_y = ANG_180;
  pEm->Be_flg |= BE_NO_SCA;
  if (G.System_flg & SYS_EASY) {
    EM33_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 400;
  } else {
    EM33_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 500;
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 100;
    pEm->Life += 100;
  }
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 1, pEm, 8);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[8].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 2, pEm, 1);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[1].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 3, pEm, 2);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[2].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 4, pEm, 3);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[3].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 5, pEm, 4);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[4].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 6, pEm, 5);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[5].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em33_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em33_seg_set(pE, 7, pEm, 6);
  Kage_work_set(&pE->pKage_work, 0, 0x3E803E8, 0, pEm->pSin_parts_ptr[6].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  i = 0;
  do {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg |= PBE_CUT_CK;
  } while (++i < 17);
  if (pEm->Id == EM_MIMIZU0) {
    pEm->Type = EM33_TYPE_HEAD;
  }
  EM33_FP(pEm)->Se_timer = 0;
  EM33_FP(pEm)->Esp_timer = 0;
  pEm->Sce_free0 = 0;
  pP = pEm->pSin_parts_ptr + 17;
  pP->Be_flg2 &= ~BE2_DRAW;
}

void Em33_seg_set(ENEMY_WORK *pEm, long a, ENEMY_WORK *pOya, long n) {
  EM_ATD *pAtd;

  pEm->Type = EM30_TYPE_SEG;
  pEm->Spray_no = pEm->Spray_cnt = 0;
  EM33_FP(pEm)->Shocked = 0;
  EM33_FP(pEm)->Out_hole = 0;
  pEm->Free[0] = a;
  pAtd = (EM_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pAtd->At_w = pAtd->At_d = Em33_seg_at_w[n];
  pAtd->At_h = 800;
  pAtd->Ofs_x = n == 8 ? 600 : 0;
  pAtd->Ofs_z = 0;
  pAtd->Ofs_y = 0;
  pAtd->At_flg = 0;
  pAtd->At_type = 2;
  Oba_add((OM_ATD *)pAtd, EM33_FP(pOya)->At_no_save);
  ((MATRIX **)pAtd)[12] = &pOya->pSin_parts_ptr[n].Workm;
  pEm->pHit_m = &pOya->pSin_parts_ptr[n].Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = n == 8 ? -1800 : -1400;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 180;
  pEm->Hit_r = n == 8 ? 1400 : 1000;
  pEm->unk140 = 0;
  EM33_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 30000;
  EM30_SEG_FP(pEm)->Parts_no = n;
  EM30_SEG_FP(pEm)->Head_em_no = Em_no_get(pOya);
  PART_EM_NO(&pOya->pSin_parts_ptr[n]) = Em_no_get(pEm);
}

void Em33_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em33_Move_type00(pEm, Kan, Seq);
}

void Em33_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em33_br[pEm->Routine_1])(pEm);
  (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em33_br00(ENEMY_WORK *pEm) {
  if (Flg_ck(G.Room_flg, 0x1f) && ++pEm->Timer0 > 30) {
    pEm->Be_flg &= ~BE_NO_DRAW;
    pEm->Timer0 = 180;
    pEm->Routine_1 = 1;
    EM33_FP(pEm)->Break_in = 1;
    EM33_FP(pEm)->Dust_cnt = 100;
    Em33_rumble3();
  }
}

void Em33_mv_nop(ENEMY_WORK *pEm) {
}

void Em33_body_place(ENEMY_WORK *pEm) {
  PARTS_W *pA;
  PARTS_W *pB;

  pA = &pEm->pSin_parts_ptr[0];
  PART_ROT(pA) = pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[1];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[2];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[3];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[4];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[5];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[6];
  PART_ROT(pA) = PART_ROT(&pA[-1]) + pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[0];
  pB = &pEm->pSin_parts_ptr[1];
  Em33_part_place(pEm, pA, pB, 0x1000);
  pA = &pEm->pSin_parts_ptr[1];
  pB = &pEm->pSin_parts_ptr[2];
  Em33_part_place(pEm, pA, pB, 0x1000);
  pA = &pEm->pSin_parts_ptr[2];
  pB = &pEm->pSin_parts_ptr[3];
  Em33_part_place(pEm, pA, pB, 0x1000);
  pA = &pEm->pSin_parts_ptr[3];
  pB = &pEm->pSin_parts_ptr[4];
  Em33_part_place(pEm, pA, pB, 0x1000);
  pA = &pEm->pSin_parts_ptr[4];
  pB = &pEm->pSin_parts_ptr[5];
  Em33_part_place(pEm, pA, pB, 0x1000);
  pA = &pEm->pSin_parts_ptr[5];
  pB = &pEm->pSin_parts_ptr[6];
  Em33_part_place(pEm, pA, pB, 0x1000);
}

void Em33_part_place(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB, short n) {
  VECTOR v1;
  VECTOR v2;
  SVECTOR Rot;
  long dx;
  long dz;

  pB->Be_flg |= PBE_KEEP_WORKM;
  ApplyMatrixLV(&pA->Workm, (VECTOR *)&pB->Pos_x, &v1);
  v1.vx = pA->Workm.t[0] + v1.vx * n / 4096;
  v1.vy = pA->Workm.t[1] + v1.vy * n / 4096;
  v1.vz = pA->Workm.t[2] + v1.vz * n / 4096;
  v2.vx = -800;
  v2.vy = 0;
  v2.vz = 0;
  ApplyMatrixLV(&pB->Workm, &v2, &v2);
  v2.vx = pB->Workm.t[0] + v2.vx;
  v2.vy = pB->Workm.t[1] + v2.vy;
  v2.vz = pB->Workm.t[2] + v2.vz;
  dx = v1.vx - v2.vx;
  dz = v1.vz - v2.vz;
  if (dx != 0) {
    Rot.vy = ANG_360 - (((ulong)dx >> 31) << 11) - catan((dz << 12) / dx);
  } else {
    Rot.vy = ((dz > 0) << 11) + ANG_90;
  }
  Rot.vx = 0;
  Rot.vz = PART_ROT(pB);
  RotMatrix(&Rot, &pB->Workm);
  pB->Workm.t[0] = v1.vx;
  pB->Workm.t[1] = v1.vy;
  pB->Workm.t[2] = v1.vz;
}

#define EM33_LINK(pEm, pA, pB)                                                          \
  {                                                                                     \
    VECTOR v2;                                                                          \
    VECTOR v1;                                                                          \
    SVECTOR Rot;                                                                        \
    long dx;                                                                            \
    long dz;                                                                            \
                                                                                        \
    pB->Be_flg |= PBE_KEEP_WORKM;                                                                    \
    ApplyMatrixLV(&pA->Workm, (VECTOR *)&pB->Pos_x, &v1);                               \
    v1.vx = pA->Workm.t[0] + v1.vx * 0x1000 / 4096;                                     \
    v1.vy = pA->Workm.t[1] + v1.vy * 0x1000 / 4096;                                     \
    v1.vz = pA->Workm.t[2] + v1.vz * 0x1000 / 4096;                                     \
    v1.vz = v1.vz + (-19000 - v1.vz) * pEm->Move_cnt / 50;                              \
    v2.vx = -800;                                                                       \
    v2.vy = 0;                                                                          \
    v2.vz = 0;                                                                          \
    ApplyMatrixLV(&pB->Workm, &v2, &v2);                                                \
    v2.vx = pB->Workm.t[0] + v2.vx;                                                     \
    v2.vy = pB->Workm.t[1] + v2.vy;                                                     \
    v2.vz = pB->Workm.t[2] + v2.vz;                                                     \
    dx = v1.vx - v2.vx;                                                                 \
    dz = v1.vz - v2.vz;                                                                 \
    if (dx != 0) {                                                                      \
      Rot.vy = ANG_360 - (((ulong)dx >> 31) << 11) - catan((dz << 12) / dx);            \
    } else {                                                                            \
      Rot.vy = ((dz > 0) << 11) + ANG_90;                                               \
    }                                                                                   \
    Rot.vx = 0;                                                                         \
    Rot.vz = PART_ROT(pB);                                                              \
    RotMatrix(&Rot, &pB->Workm);                                                        \
    pB->Workm.t[0] = v1.vx;                                                             \
    pB->Workm.t[1] = v1.vy;                                                             \
    pB->Workm.t[2] = v1.vz;                                                             \
  }

void Em33_body_retract(ENEMY_WORK *pEm) {
  PARTS_W *pB;
  PARTS_W *pA;

  pA = &pEm->pSin_parts_ptr[6];
  PART_ROT(pA) = pA->Cdir_z;
  pA->Workm.t[0] += EM33_FP(pEm)->Hole_no ? 400 : -400;
  pA = &pEm->pSin_parts_ptr[5];
  PART_ROT(pA) = pA->Cdir_z;
  pA->Workm.t[0] += EM33_FP(pEm)->Hole_no ? 400 : -400;
  pA = &pEm->pSin_parts_ptr[4];
  PART_ROT(pA) = pA->Cdir_z;
  pA->Workm.t[0] += EM33_FP(pEm)->Hole_no ? 400 : -400;
  pA = &pEm->pSin_parts_ptr[3];
  PART_ROT(pA) = pA->Cdir_z;
  pA->Workm.t[0] += EM33_FP(pEm)->Hole_no ? 400 : -400;
  pA = &pEm->pSin_parts_ptr[2];
  PART_ROT(pA) = pA->Cdir_z;
  pA->Workm.t[0] += EM33_FP(pEm)->Hole_no ? 400 : -400;
  pA = &pEm->pSin_parts_ptr[1];
  PART_ROT(pA) = pA->Cdir_z;
  pA = &pEm->pSin_parts_ptr[0];
  PART_ROT(pA) = pA->Cdir_z;
  pB = &pEm->pSin_parts_ptr[6];
  pA = &pEm->pSin_parts_ptr[5];
  EM33_LINK(pEm, pA, pB);
  pB = &pEm->pSin_parts_ptr[5];
  pA = &pEm->pSin_parts_ptr[4];
  EM33_LINK(pEm, pA, pB);
  pB = &pEm->pSin_parts_ptr[4];
  pA = &pEm->pSin_parts_ptr[3];
  EM33_LINK(pEm, pA, pB);
  pB = &pEm->pSin_parts_ptr[3];
  pA = &pEm->pSin_parts_ptr[2];
  EM33_LINK(pEm, pA, pB);
  pB = &pEm->pSin_parts_ptr[2];
  pA = &pEm->pSin_parts_ptr[1];
  EM33_LINK(pEm, pA, pB);
  pB = &pEm->pSin_parts_ptr[1];
  pA = &pEm->pSin_parts_ptr[0];
  EM33_LINK(pEm, pA, pB);
}

ENEMY_WORK *Em33_alloc(ENEMY_WORK *pSrc) {
  GAME_WORK *pG = &G;
  long i = 0;

  while (1) {
    if (&pG->pEnemy[i] == pG->pEnemy_end) {
      break;
    }
    i++;
  }
  pG->Em_cnt++;
  pG->pEnemy[i] = (ENEMY_WORK *)pG->pFree_work;
  pG->pFree_work += 0x1fc;
  pG->pEnemy_end = &pG->pEnemy[i + 1];
  *pG->pEnemy[i] = *pSrc;
  return pG->pEnemy[i];
}

void Em33_body_swell(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long Add;

  pParts = &pEm->pSin_parts_ptr[1];
  Add = EM33_FP(pEm)->Swell * pEm->Spd_x / 50;
  if (Add < 0) {
    Add = 0;
  }
  switch (EM33_FP(pEm)->Sa_step) {
  case 0:
    SA_RATE(&pParts[0], 0) += Add;
    SA_RATE(&pParts[1], 0) += Add;
    SA_RATE(&pParts[2], 0) += Add;
    if (SA_RATE(&pParts[0], 0) > 0xC00) {
      SA_RATE(&pParts[0], 0) = 0xC00;
      SA_RATE(&pParts[1], 0) = 0xC00;
      SA_RATE(&pParts[2], 0) = 0xC00;
      EM33_FP(pEm)->Sa_step = 1;
    }
    break;
  case 1:
    SA_RATE(&pParts[0], 0) -= Add;
    SA_RATE(&pParts[1], 0) -= Add;
    SA_RATE(&pParts[2], 0) -= Add;
    if (SA_RATE(&pParts[0], 0) < 0) {
      SA_RATE(&pParts[0], 0) = 0;
      SA_RATE(&pParts[1], 0) = 0;
      SA_RATE(&pParts[2], 0) = 0;
    }
    SA_RATE(&pParts[0], 1) += Add;
    SA_RATE(&pParts[1], 1) += Add;
    SA_RATE(&pParts[2], 1) += Add;
    if (SA_RATE(&pParts[0], 1) > 0xC00) {
      SA_RATE(&pParts[0], 1) = 0xC00;
      SA_RATE(&pParts[1], 1) = 0xC00;
      SA_RATE(&pParts[2], 1) = 0xC00;
      EM33_FP(pEm)->Sa_step = 2;
    }
    break;
  case 2:
    SA_RATE(&pParts[0], 1) -= Add;
    SA_RATE(&pParts[1], 1) -= Add;
    SA_RATE(&pParts[2], 1) -= Add;
    if (SA_RATE(&pParts[0], 1) < 0) {
      SA_RATE(&pParts[0], 1) = 0;
      SA_RATE(&pParts[1], 1) = 0;
      SA_RATE(&pParts[2], 1) = 0;
    }
    SA_RATE(&pParts[0], 2) += Add;
    SA_RATE(&pParts[1], 2) += Add;
    SA_RATE(&pParts[2], 2) += Add;
    if (SA_RATE(&pParts[0], 2) > 0xC00) {
      SA_RATE(&pParts[0], 2) = 0xC00;
      SA_RATE(&pParts[1], 2) = 0xC00;
      SA_RATE(&pParts[2], 2) = 0xC00;
      EM33_FP(pEm)->Sa_step = 3;
    }
    break;
  case 3:
    SA_RATE(&pParts[0], 2) -= Add;
    SA_RATE(&pParts[1], 2) -= Add;
    SA_RATE(&pParts[2], 2) -= Add;
    if (SA_RATE(&pParts[0], 2) < 0) {
      SA_RATE(&pParts[0], 2) = 0;
      SA_RATE(&pParts[1], 2) = 0;
      SA_RATE(&pParts[2], 2) = 0;
      EM33_FP(pEm)->Sa_step = 0;
    }
    break;
  }
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)&pParts[1]);
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)&pParts[2]);
}

void Em33_fade_in(ENEMY_WORK *pEm, long n) {
  PARTS_W *pP;
  long c;
  long s;
  long f;

  n = 0x40 - n;
  s = n >> 3;
  EM33_FP(pEm)->Fade_cnt--;
  if (s == 3 || s == 5) {
    return;
  }
  f = n & 7;
  switch (s) {
    case 0:
      pP = &pEm->pSin_parts_ptr[8];
      break;
    case 1:
      pP = &pEm->pSin_parts_ptr[1];
      break;
    case 2:
      pP = &pEm->pSin_parts_ptr[2];
      break;
    case 4:
      pP = &pEm->pSin_parts_ptr[3];
      break;
    case 6:
      pP = &pEm->pSin_parts_ptr[4];
      break;
    case 7:
      pP = &pEm->pSin_parts_ptr[5];
      break;
    case 8:
      pP = &pEm->pSin_parts_ptr[6];
      break;
  }
  c = (f << 4) + 16;
  pP->Poly_rgb = c | ((c << 16) | (c << 8));
  if (pP->Poly_rgb == 0x101010) {
    pP->Be_flg2 |= BE2_DRAW;
  }
  if (s == 0) {
    pP = &pEm->pSin_parts_ptr[0];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[9];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[7];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[10];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[12];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[14];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    pP = &pEm->pSin_parts_ptr[16];
    pP->Poly_rgb = c | ((c << 16) | (c << 8));
    if (pP->Poly_rgb == 0x101010) {
      pP = &pEm->pSin_parts_ptr[0];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[9];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[7];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 |= BE2_DRAW;
    }
  }
}

void Em33_br01(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long Shrink;

  if (EM33_FP(pEm)->Fade_cnt) {
    Em33_fade_in(pEm, EM33_FP(pEm)->Fade_cnt);
  }
  Shrink = EM33_FP(pEm)->Shrink;
  pParts = &pEm->pSin_parts_ptr[8];
  if (Shrink) {
    SA_RATE(pParts, 0) -= 0x400;
    if (SA_RATE(pParts, 0) < 0) {
      SA_RATE(pParts, 0) = 0;
    }
  } else {
    SA_RATE(pParts, 0) += 0x400;
    if (SA_RATE(pParts, 0) > 0x1000) {
      SA_RATE(pParts, 0) = 0x1000;
    }
  }
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
}

void Em33_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM33_POS Pos;
  PARTS_W *pP;
  long c;
  long i;
  long s;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 5, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    EM33_FP(pEm)->Spd = 10;
    EM33_FP(pEm)->Spd_lim = 20;
    EM33_FP(pEm)->Spd_add = 2;
    pEm->Spd_z = 0;
    pEm->Cdir_y = (EM33_FP(pEm)->Hole_no & 1) ? ANG_180 : 0;
    pEm->Timer0 = 0;
    if (EM33_FP(pEm)->Leave_flg == 0) {
      EM33_FP(pEm)->Fade_cnt = 0x40;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
    Pos.x = pEm->Pos_x;
    Pos.y = pEm->Pos_y;
    Pos.z = pEm->Pos_z;
    Snd_se_stad(0x10206, (SND_POS *)&Pos, 0, 0);
  case 1:
    if (EM33_FP(pEm)->Leave_flg == 0) {
      i = 0;
      pP = pEm->pSin_parts_ptr;
      if (pEm->Move_cnt == 0) {
        do {
          pP->Be_flg &= ~PBE_KEEP_WORKM;
          pP++;
          i++;
        } while (i < pEm->Parts_num);
      }
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      if (EM33_FP(pEm)->Leave_flg == 0) {
        pEm->Neck_flg &= ~NECK_OFF;
        NECK_FP(pP)->N_rot_y = 0;
        NECK_FP(pP)->N_rot_z = 0;
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      } else {
        pEm->Routine_2++;
      }
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (pEm->Move_cnt != 1) {
      Em33_body_place(pEm);
    }
    if (EM33_FP(pEm)->Se_timer == 0) {
      Snd_se_enem(9, pEm);
      EM33_FP(pEm)->Se_timer = 25;
    } else {
      EM33_FP(pEm)->Se_timer--;
    }
    break;
  case 2:
    pEm->Timer0 = 0;
    pEm->Routine_2++;
    pEm->Be_flg |= BE_NO_SCA;
    pEm->Neck_flg |= NECK_OFF;
    EM33_FP(pEm)->Hole_no ^= 1;
    EM33_FP(pEm)->Dust_cnt = 60;
  case 3:
    if (++pEm->Timer0 > 150) {
      EM33_FP(pEm)->Leave_flg = 0;
      EM33_FP(pEm)->unk1DE = 1;
      if (EM33_FP(pEm)->Dying) {
        pEm->Be_flg |= BE_NO_DRAW;
        SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    }
    if (pEm->Timer0 < 0x40) {
      s = pEm->Timer0 >> 3;
      i = pEm->Timer0 & 7;
      switch (s) {
      case 0:
        pP = &pEm->pSin_parts_ptr[8];
        break;
      case 1:
        pP = &pEm->pSin_parts_ptr[0];
        break;
      case 2:
        pP = &pEm->pSin_parts_ptr[1];
        break;
      case 3:
        pP = &pEm->pSin_parts_ptr[2];
        break;
      case 4:
        pP = &pEm->pSin_parts_ptr[3];
        break;
      case 5:
        pP = &pEm->pSin_parts_ptr[4];
        break;
      case 6:
        pP = &pEm->pSin_parts_ptr[5];
        break;
      case 7:
        pP = &pEm->pSin_parts_ptr[6];
        break;
      }
      c = 0x80 - (i << 4);
      pP->Poly_rgb = c | ((c << 16) | (c << 8));
      if (pP->Poly_rgb == 0x101010) {
        pP->Be_flg2 &= ~BE2_DRAW;
        if (s == 7) {
          pEm->Damage_cnt |= DAMAGE_LOCK;
        }
      }
      if (s == 0) {
        pP = &pEm->pSin_parts_ptr[9];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        pP = &pEm->pSin_parts_ptr[7];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        pP = &pEm->pSin_parts_ptr[10];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        pP = &pEm->pSin_parts_ptr[12];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        pP = &pEm->pSin_parts_ptr[14];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        pP = &pEm->pSin_parts_ptr[16];
        pP->Poly_rgb = c | ((c << 16) | (c << 8));
        if (pP->Poly_rgb == 0x101010) {
          pP = &pEm->pSin_parts_ptr[9];
          pP->Be_flg2 &= ~BE2_DRAW;
          pP = &pEm->pSin_parts_ptr[7];
          pP->Be_flg2 &= ~BE2_DRAW;
          pP = &pEm->pSin_parts_ptr[10];
          pP->Be_flg2 &= ~BE2_DRAW;
          pP = &pEm->pSin_parts_ptr[12];
          pP->Be_flg2 &= ~BE2_DRAW;
          pP = &pEm->pSin_parts_ptr[14];
          pP->Be_flg2 &= ~BE2_DRAW;
          pP = &pEm->pSin_parts_ptr[16];
          pP->Be_flg2 &= ~BE2_DRAW;
        }
      }
      if (EM33_FP(pEm)->Se_timer == 0) {
        Snd_se_enem(9, pEm);
        EM33_FP(pEm)->Se_timer = 25;
      } else {
        EM33_FP(pEm)->Se_timer--;
      }
    }
  }
}

void Em33_br03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  EM33_POS Pos;
  HIT_BOX Area;

  pPl = PL;
  Pos.x = pPl->Pos_x;
  Pos.z = pPl->Pos_z;
  Area.W = 2400;
  Area.D = 4400;
  Area.X = -23650;
  Area.Z = -16000;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    if (EM33_FP(pEm)->Hole_no & 1) {
      pEm->Dest_x = -25500;
      pEm->Dest_z = -16500;
    } else {
      pEm->Dest_x = -18500;
      pEm->Dest_z = -16500;
    }
  }
  Area.X = -11100;
  Area.Z = -25800;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    if (EM33_FP(pEm)->Hole_no & 1) {
      pEm->Dest_x = -13500;
      pEm->Dest_z = -21500;
    } else {
      pEm->Dest_x = -6500;
      pEm->Dest_z = -21500;
    }
  }
  if (EM33_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(9, pEm);
    EM33_FP(pEm)->Se_timer = 25;
  } else {
    EM33_FP(pEm)->Se_timer--;
  }
  if (EM33_FP(pEm)->Fade_cnt) {
    Em33_fade_in(pEm, EM33_FP(pEm)->Fade_cnt);
  }
}

void Em33_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  VECTOR Pos;
  PARTS_W *pParts;

  switch (pEm->Routine_2) {
  case 0:
    if (__abs(pEm->Pos_x - pEm->Dest_x) < 800) {
      pEm->Routine_2++;
    }
    Joint_move(pEm, Kan, Seq, 0x80);
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    Em33_body_place(pEm);
    break;
  case 1:
    pEm->Be_flg &= ~BE_NO_SCA;
    SET_MOTION(pEm, 3, 0, 0x1F, 0);
    pEm->Routine_2 = 2;
    EM33_FP(pEm)->Spd = 10;
    EM33_FP(pEm)->Spd_lim = 40;
    EM33_FP(pEm)->Spd_add = 1;
    pEm->Spd_z = 0;
  case 2:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 64);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (EM33_FP(pEm)->Esp_timer == 0) {
      Sv.vx = -280;
      Sv.vz = 100;
      Sv.vy = 0;
      pParts = &pEm->pSin_parts_ptr[10];
      Pos.vx = pParts->Workm.t[0];
      Pos.vz = pParts->Workm.t[2];
      if (Sca_get_ground(&Pos, 0, 0x8000, 0)) {
        EM33_FP(pEm)->Esp_timer = 6;
        Esp_call(ESP_BIT(0, 0, 0, 0x16), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
      }
      pParts = &pEm->pSin_parts_ptr[12];
      Pos.vx = pParts->Workm.t[0];
      Pos.vz = pParts->Workm.t[2];
      if (Sca_get_ground(&Pos, 0, 0x8000, 0)) {
        EM33_FP(pEm)->Esp_timer = 6;
        Esp_call(ESP_BIT(0, 0, 0, 0x16), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[12].Workm, &Sv, 0);
      }
    }
    Em33_body_place(pEm);
    break;
  }
}

void Em33_br04(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  EM33_POS Pos;
  HIT_BOX Area;

  pPl = PL;
  Pos.x = pPl->Pos_x;
  Pos.z = pPl->Pos_z;
  Area.W = 2400;
  Area.D = 4400;
  Area.X = -23650;
  Area.Z = -16000;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    pEm->Dest_x = -22400;
    pEm->Dest_z = -16500;
    pEm->Timer1 = 0;
  }
  Area.X = -11100;
  Area.Z = -25300;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    pEm->Dest_x = -10000;
    pEm->Dest_z = -21500;
    pEm->Timer1 = 1;
  }
  if (EM33_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(9, pEm);
    EM33_FP(pEm)->Se_timer = 25;
  } else {
    EM33_FP(pEm)->Se_timer--;
  }
}

void Em33_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;
  PL_HIT Hit;
  long Dm;

  switch (pEm->Routine_2) {
  case 0:
    if (__abs(pEm->Pos_x - pEm->Dest_x) < 800) {
      pEm->Routine_2++;
    }
    Joint_move(pEm, Kan, Seq, 0x80);
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    if (EM33_FP(pEm)->Spd > 100) {
      EM33_FP(pEm)->Spd -= 10;
      if (EM33_FP(pEm)->Spd < 100) {
        EM33_FP(pEm)->Spd = 100;
      }
    }
    if (EM33_FP(pEm)->Spd < 100) {
      EM33_FP(pEm)->Spd += 10;
      if (EM33_FP(pEm)->Spd > 100) {
        EM33_FP(pEm)->Spd = 100;
      }
    }
    Add_speedXZ(pEm, 0);
    Em33_body_place(pEm);
    break;
  case 1:
    SET_MOTION(pEm, 6, 0, 0x1F, 0);
    pEm->Routine_2++;
    EM33_FP(pEm)->Spd = 40;
    EM33_FP(pEm)->Spd_lim = 80;
    EM33_FP(pEm)->Spd_add = 1;
    EM33_FP(pEm)->Shrink = 1;
    pEm->Spd_z = 0;
    Snd_se_enem(4, pEm);
  case 2:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 64);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2++;
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    {
      long Shrink;
      PARTS_W *pParts;

      Shrink = EM33_FP(pEm)->Shrink;
      pParts = &pEm->pSin_parts_ptr[8];
      if (Shrink) {
        SA_RATE(pParts, 0) -= 0x80;
        if (SA_RATE(pParts, 0) < 0) {
          SA_RATE(pParts, 0) = 0;
        }
      } else {
        SA_RATE(pParts, 0) += 0x80;
        if (SA_RATE(pParts, 0) > 0x1000) {
          SA_RATE(pParts, 0) = 0x1000;
        }
      }
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    }
    Em33_body_place(pEm);
    if (pEm->At_w > 600) {
      pEm->At_w -= 50;
      pEm->At_d = pEm->At_w;
    }
    break;
  case 3:
    SET_MOTION(pEm, 9, 0x1C, 0x1F, 0);
    pEm->Routine_2++;
    EM33_FP(pEm)->Spd = -10;
    EM33_FP(pEm)->Spd_lim = -70;
    EM33_FP(pEm)->Spd_add = -10;
    pEm->Spd_z = 0;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
  case 4:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Timer2 = 0;
      SET_MOTION(pEm, 9, 0x18, 0x1F, 0);
      EM33_FP(pEm)->Spd = -30;
      EM33_FP(pEm)->Spd_lim = -70;
      EM33_FP(pEm)->Spd_add = -10;
      if (++pEm->Routine_3 == 3) {
        EM33_FP(pEm)->Spd = 30;
        EM33_FP(pEm)->Spd_lim = 70;
        EM33_FP(pEm)->Spd_add = 10;
        pEm->Routine_2++;
      }
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    if ((Get_le16(pEm->pNow_seq) >> 10) & 1) {
      Sv.vx = 1800;
      Sv.vy = 0;
      Sv.vz = 1200;
      Sv.pad = 1200;
      Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit.pSize = &Sv.vx;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = 0x85;
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    }
    if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
      Sv.vx = 600;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 1200;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[8].Workm, &Sv, pPl) && pEm->Timer2 == 0) {
        Snd_se_enem(1, pEm);
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Dm = Pl_life_down(30, 0);
        if (Dm & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        pEm->Timer2 = 1;
        pEm->Timer3 = -100;
      }
    }
    if (pEm->Move_cnt == 36) {
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = 300;
      EM33_FP(pEm)->Spd_add = 50;
      pEm->Timer0 = Rnd() & 7;
    }
    if (pEm->Move_cnt == 38 && pEm->Timer0) {
      pEm->Timer0--;
      pEm->Move_cnt = 37;
    }
    if (pEm->Move_cnt == 43) {
      EM33_FP(pEm)->Spd = 300;
      EM33_FP(pEm)->Spd_lim = -50;
      EM33_FP(pEm)->Spd_add = -40;
    }
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    Em33_body_place(pEm);
    break;
  case 5:
    SET_MOTION(pEm, 6, 0, 0x1F, 0);
    pEm->Routine_2++;
    EM33_FP(pEm)->Spd = 30;
    EM33_FP(pEm)->Spd_lim = 70;
    EM33_FP(pEm)->Spd_add = 10;
    pEm->Spd_z = 0;
    EM33_FP(pEm)->Shrink = 0;
  case 6:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x10080)) {
      EM33_FP(pEm)->unk1DE = 0;
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_add = -80;
      EM33_FP(pEm)->Spd_lim = -70;
      SET_MOTION(pEm, 6, 0, 0, 0);
      EM33_FP(pEm)->Shrink = 0;
      pEm->Timer0 = 12;
      SET_ROUTINE(pEm, RT_MOVE, 7, 5, 1);
    }
    pEm->Spd_x = -EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    {
      long Shrink;
      PARTS_W *pParts;

      Shrink = EM33_FP(pEm)->Shrink;
      pParts = &pEm->pSin_parts_ptr[8];
      if (Shrink) {
        SA_RATE(pParts, 0) -= 0x80;
        if (SA_RATE(pParts, 0) < 0) {
          SA_RATE(pParts, 0) = 0;
        }
      } else {
        SA_RATE(pParts, 0) += 0x80;
        if (SA_RATE(pParts, 0) > 0x1000) {
          SA_RATE(pParts, 0) = 0x1000;
        }
      }
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    }
    Em33_body_retract(pEm);
    if (pEm->At_w < 1000) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
  }
  Em33_crawl_disp(pEm);
  if (pEm->Routine_2 == 2) {
    if (pEm->Timer1) {
      if (pEm->Pos_z < -19000) {
        pEm->Pos_z = -19000;
      }
    } else {
      if (pEm->Pos_z > -19000) {
        pEm->Pos_z = -19000;
      }
    }
  }
  if (pEm->Routine_2 == 6) {
    if (pEm->Timer1) {
      if (pEm->Pos_z > -19000) {
        pEm->Pos_z = -19000;
        if (EM33_FP(pEm)->Out_hole & 1) {
          pEm->Pos_x += EM33_FP(pEm)->Spd;
        } else {
          pEm->Pos_x -= EM33_FP(pEm)->Spd;
          if ((pEm->Cdir_y & 0xFFF) > ANG_180) {
            pEm->Cdir_y += 64;
          }
        }
      }
    } else {
      if (pEm->Pos_z < -19000) {
        pEm->Pos_z = -19000;
        if (EM33_FP(pEm)->Out_hole & 1) {
          pEm->Pos_x += EM33_FP(pEm)->Spd;
        } else {
          pEm->Pos_x -= EM33_FP(pEm)->Spd;
          if ((pEm->Cdir_y & 0xFFF) > ANG_180) {
            pEm->Cdir_y += 64;
          }
        }
      }
    }
  }
  if (pEm->Routine_2 == 4) {
    if (pEm->Timer1) {
      if (pEm->Pos_z < -20500) {
        pEm->Pos_z = -20500;
      }
    } else {
      if (pEm->Pos_z > -17500) {
        pEm->Pos_z = -17500;
      }
    }
  }
  if (pEm->Timer2 && pEm->Timer3) {
    Sv.vx = Rnd() & 0x3F;
    Sv.vy = 150;
    Sv.vz = 0;
    if (pEm->Timer3 == -100) {
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    }
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1800, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    pPl->Spd_x = pEm->Timer3;
    pPl->Spd_z = 0;
    Add_speedXZ(pPl, 0);
    pEm->Timer3 += 10;
  }
}

void Em33_hole_dust(ENEMY_WORK *pEm) {
  long Unused;
  SVECTOR Sv;

  Unused = 0;
  Sv.vx = -6500;
  if (EM33_FP(pEm)->Break_in) {
    if (EM33_FP(pEm)->Dust_cnt == 99) {
      Sv.vy = -2000;
      Sv.vz = -18400;
      Esp_call(ESP_BIT(0, 0, 0, 0x41), ESP_MAG_DIR(0x1000, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
      Sv.vy = -1800;
      Sv.vz = -18800;
      Esp_call(ESP_BIT(0, 0, 1, 0x41), ESP_MAG_DIR(0xE00, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    }
    if (EM33_FP(pEm)->Dust_cnt == 97) {
      Sv.vy = -1200;
      Sv.vz = -18000;
      Esp_call(ESP_BIT(0, 0, 1, 0x41), ESP_MAG_DIR(0xC00, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
      Sv.vy = -1400;
      Sv.vz = -19400;
      Esp_call(ESP_BIT(0, 0, 0, 0x41), ESP_MAG_DIR(0x1000, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    }
    if (EM33_FP(pEm)->Dust_cnt == 92) {
      Sv.vy = -1700;
      Sv.vz = -19000;
      Esp_call(ESP_BIT(0, 0, 2, 0x41), ESP_MAG_DIR(0x1000, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    }
    if (EM33_FP(pEm)->Dust_cnt % 3 == 0) {
      Sv.vy = (Rnd() & 7) * -300;
      Sv.vz = (Rnd() & 7) * -200 - 18000;
      Esp_call(ESP_BIT(0, 0, 3, 0x41), ESP_MAG_DIR(0x1000, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    }
  }
  if (EM33_FP(pEm)->Out_hole != 4) {
    switch (EM33_FP(pEm)->Out_hole) {
    case 0:
      Sv.vx = -26500;
      Sv.vy = (Rnd() & 7) * -300;
      Sv.vz = (Rnd() & 7) * -200 - 18000;
      break;
    case 1:
      Sv.vx = -6500;
      Sv.vy = (Rnd() & 7) * -400;
      Sv.vz = (Rnd() & 7) * -200 - 18000;
      break;
    case 2:
      Sv.vx = (Rnd() & 7) * -200 - 21500;
      Sv.vy = (Rnd() & 7) * -500;
      Sv.vz = -12420;
      break;
    case 3:
      Sv.vx = (Rnd() & 7) * -200 - 9000;
      Sv.vy = (Rnd() & 7) * -500;
      Sv.vz = -25950;
      break;
    }
    Esp_call(ESP_BIT(0, 0, 0x4B, ESP_SMOKE), ESP_MAG_DIR(0x1800, (Rnd() << 2) + ANG_90), (MATRIX *)&IDMATRIX, &Sv, 0);
  }
}

void Em33_br06(ENEMY_WORK *pEm) {
}

void Em33_mv06(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 1:
      if (++pEm->Timer0 > 70) {
        Em_dead_flg_on(pEm);
        pEm->Routine_2++;
      }
      break;
    case 2:
      break;
  }
}

void Em33_br07(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  HIT_BOX Area;
  VECTOR Se_pos;
  VECTOR Pos;

  pPl = PL;
  if (pEm->Routine_2 == 1) {
    if (EM33_FP(pEm)->Se_timer == 0) {
      Se_pos.vx = PL->Pos_x + (Rnd() & 0x7F) - 0x40;
      Se_pos.vz = -10000;
      Se_pos.vy = -500;
      Em33_sound_at(9, pEm, (EM33_POS *)&Se_pos);
      EM33_FP(pEm)->Se_timer = 25;
    } else {
      EM33_FP(pEm)->Se_timer--;
    }
  }
  if (pEm->Routine_2 < 2 && EM33_FP(pEm)->Dying) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (pEm->Routine_2 == 4) {
    if (EM33_FP(pEm)->Start_life - pEm->Life > 80 || EM33_FP(pEm)->Dying) {
      EM33_FP(pEm)->Spd = -10;
      EM33_FP(pEm)->Spd_lim = -10;
      EM33_FP(pEm)->Spd_add = 0;
      Snd_se_enem(3, pEm);
      SET_MOTION(pEm, 8, 0, 0x1F, 0);
      G.Status_flg |= STAT_QUAKE1;
      EM33_FP(pEm)->Dust_cnt = 60;
      pEm->Routine_2 = 6;
    }
    if (EM33_FP(pEm)->Out_hole == 0 && pEm->Pos_x < -25500) {
      Pos.vx = pPl->Pos_x;
      Pos.vz = pPl->Pos_z;
      Area.X = -23650;
      Area.Z = -16000;
      Area.W = 2400;
      Area.D = 4400;
      if (Hit_ck_box((long *)&Pos, &Area)) {
        EM33_FP(pEm)->Spd = 150;
        EM33_FP(pEm)->Spd_lim = 150;
        EM33_FP(pEm)->Spd_add = 10;
        G.Status_flg &= ~STAT_QUAKE2;
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      }
    }
  }
}

void Em33_hole_pick(ENEMY_WORK *pEm, long Init) {
  ENEMY_WORK *pPl;
  HIT_BOX Area;
  EM33_POS Pos;

  pPl = PL;
  Pos.x = pPl->Pos_x;
  Pos.z = pPl->Pos_z;
  EM33_FP(pEm)->Hole_no = 4;
  Area.W = 6500;
  Area.D = 2770;
  Area.X = -27420;
  Area.Z = -20300;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    EM33_FP(pEm)->Hole_no = 0;
  }
  Area.X = -12000;
  Area.Z = -20090;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    EM33_FP(pEm)->Hole_no = 1;
  }
  if (Flg_ck(G.Room_flg, 0) && Flg_ck(G.Room_flg, 1)) {
    Area.W = 2400;
    Area.D = 4400;
    Area.X = -23650;
    Area.Z = -17200;
  } else {
    Area.W = 2400;
    Area.D = 7500;
    Area.X = -23650;
    Area.Z = -20300;
  }
  if (Hit_ck_box((long *)&Pos, &Area)) {
    EM33_FP(pEm)->Hole_no = 2;
  }
  Area.W = 2400;
  Area.D = 7500;
  Area.X = -11100;
  Area.Z = -24800;
  if (Hit_ck_box((long *)&Pos, &Area)) {
    EM33_FP(pEm)->Hole_no = 3;
  }
  if (Init) {
    EM33_FP(pEm)->Start_life = pEm->Life;
    if (Flg_ck(G.Room_flg, 0)) {
      if (Flg_ck(G.Room_flg, 1)) {
        if (EM33_FP(pEm)->Hole_no == 2 || EM33_FP(pEm)->Hole_no == 4) {
          EM33_FP(pEm)->Hole_no = 0;
        }
      } else {
        if (EM33_FP(pEm)->Hole_no == 0 || EM33_FP(pEm)->Hole_no == 4) {
          EM33_FP(pEm)->Hole_no = 2;
        }
      }
    } else if (Flg_ck(G.Room_flg, 1)) {
      if (EM33_FP(pEm)->Hole_no == 1 || EM33_FP(pEm)->Hole_no == 4) {
        EM33_FP(pEm)->Hole_no = 3;
      }
    } else if (EM33_FP(pEm)->Hole_no != 4 && EM33_FP(pEm)->Hole_no < 2) {
      EM33_FP(pEm)->Hole_no += 2;
    }
  }
}

void Em33_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long n = 4;
  long Six = 6;
  PL_HIT Hit;
  EM33_TBL5 Tbl = {-10, 14, -20, 28, -24};
  VECTOR Pos;
  SVECTOR Sv;
  HIT_BOX Area;
  long Ret;
  ENEMY_WORK *pPl2;
  long Dm;

  switch (pEm->Routine_2) {
  case 0:
    if (G.System_flg & SYS_EASY) {
      pEm->Timer0 = (Rnd() & 7) + 20;
    } else {
      pEm->Timer0 = (Rnd() & 7) + 7;
    }
    if (EM33_FP(pEm)->Underground) {
      pEm->Timer0 += (Rnd() & 0xF) + 35;
      EM33_FP(pEm)->Underground = 0;
    }
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pP = &pEm->pSin_parts_ptr[8];
    NECK_FP(pP)->L_rot_y = 0x300;
    pEm->Routine_2++;
  case 1:
    if (--pEm->Timer0 == 0) {
      Em33_hole_pick(pEm, 1);
      if (EM33_FP(pEm)->Hole_no != EM33_FP(pEm)->Old_hole_no) {
        EM33_FP(pEm)->Old_hole_no = EM33_FP(pEm)->Hole_no;
        pEm->Timer0 += (Rnd() & 0xF) + 25;
        return;
      }
      if (EM33_FP(pEm)->Hole_no == 4) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        return;
      }
      if (EM33_FP(pEm)->Hole_no == 1) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        return;
      }
      switch (EM33_FP(pEm)->Hole_no) {
      case 0:
        pEm->Pos_x = -30000;
        pEm->Pos_y = 200;
        pEm->Pos_z = -19000;
        pEm->Cdir_y = 0;
        pEm->At_w = pEm->At_d = 2000;
        pP = &pEm->pSin_parts_ptr[8];
        PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1800;
        break;
      case 1:
        pEm->Pos_x = -4000;
        pEm->Pos_y = 200;
        pEm->Pos_z = -19000;
        pEm->Cdir_y = ANG_180;
        pEm->At_w = pEm->At_d = 2000;
        pP = &pEm->pSin_parts_ptr[8];
        PART_EM(pP)->At_w = PART_EM(pP)->At_d = 2000;
        break;
      case 2:
        pEm->Pos_x = -22700;
        pEm->Pos_y = -300;
        pEm->Pos_z = -9000;
        pEm->Cdir_y = ANG_90;
        break;
      case 3:
        pEm->Pos_x = -9650;
        pEm->Pos_y = -300;
        pEm->Pos_z = -28500;
        pEm->Cdir_y = ANG_270;
        break;
      }
      pEm->Routine_2++;
      pEm->Timer0 = 0;
      pEm->Timer1 = 10;
      pEm->Timer3 = 0;
      EM33_FP(pEm)->Spd = 10;
      EM33_FP(pEm)->Spd_lim = 50;
      EM33_FP(pEm)->Spd_add = 2;
      EM33_FP(pEm)->Dust_cnt = 60;
    }
    break;
  case 2:
    pPl2 = PL;
    Pos.vx = pPl2->Pos_x;
    Pos.vz = pPl2->Pos_z;
    switch (EM33_FP(pEm)->Hole_no) {
    case 0:
      Area.W = 6500;
      Area.D = 2740;
      Area.X = -27420;
      Area.Z = -20300;
      Ret = Hit_ck_box((long *)&Pos, &Area);
      break;
    case 1:
      Area.W = 6500;
      Area.D = 2740;
      Area.X = -12000;
      Area.Z = -20000;
      Ret = Hit_ck_box((long *)&Pos, &Area);
      break;
    case 2:
      Area.W = 2400;
      Area.D = 4400;
      Area.X = -23650;
      Area.Z = -17200;
      Ret = Hit_ck_box((long *)&Pos, &Area);
      break;
    case 3:
      Area.W = 2400;
      Area.D = 4400;
      Area.X = -11100;
      Area.Z = -24800;
      Ret = Hit_ck_box((long *)&Pos, &Area);
      break;
    default:
      Ret = 0;
    }
    if (Ret) {
      pEm->Timer1 = 0;
      pEm->Routine_2++;
    } else {
      if (--pEm->Timer1 == 0) {
        pEm->Routine_2 = 0;
      }
      break;
    }
  case 3:
    Snd_se_enem(4, pEm);
    SET_MOTION(pEm, 9, 0, 0x1F, 0);
    EM33_FP(pEm)->Out_hole = EM33_FP(pEm)->Hole_no;
    pEm->Spd_z = 0;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    pEm->Routine_2++;
    G.Status_flg |= STAT_QUAKE2;
    Em33_rumble5();
    EM33_FP(pEm)->Spd = 100;
    EM33_FP(pEm)->Spd_add = 100;
    EM33_FP(pEm)->Spd_lim = 100;
    EM33_FP(pEm)->Shrink = 1;
    {
      long Shrink;
      PARTS_W *pParts;

      Shrink = EM33_FP(pEm)->Shrink;
      pParts = &pEm->pSin_parts_ptr[8];
      if (Shrink) {
        SA_RATE(pParts, 0) -= 0x1000;
        if (SA_RATE(pParts, 0) < 0) {
          SA_RATE(pParts, 0) = 0;
        }
      } else {
        SA_RATE(pParts, 0) += 0x1000;
        if (SA_RATE(pParts, 0) > 0x1000) {
          SA_RATE(pParts, 0) = 0x1000;
        }
      }
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    }
  case 4:
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Timer2 = 0;
      SET_MOTION(pEm, 9, 0x18, 0x1F, 0);
      pEm->Spd_x = -90;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = -160;
      EM33_FP(pEm)->Spd_add = -40;
      pEm->Timer1 = EM33_FP(pEm)->Hole_no;
      Em33_hole_pick(pEm, 0);
      if (pEm->Timer1 != EM33_FP(pEm)->Hole_no) {
        G.Status_flg |= STAT_QUAKE1;
        EM33_FP(pEm)->Spd = -70;
        EM33_FP(pEm)->Spd_lim = -70;
        EM33_FP(pEm)->Spd_add = 0;
        EM33_FP(pEm)->Dust_cnt = 60;
        SET_MOTION(pEm, 6, 0, 0x1F, 0);
        EM33_FP(pEm)->Shrink = 0;
        pEm->Neck_flg |= NECK_NO_YAW;
        pP = &pEm->pSin_parts_ptr[8];
        NECK_FP(pP)->L_rot_y = 0x100;
        pEm->Routine_2++;
      } else {
        pEm->Timer1 = 0;
        SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      }
    }
    if ((Get_le16(pEm->pNow_seq) >> 10) & 1) {
      Sv.vx = 1800;
      Sv.vy = 0;
      Sv.vz = 1200;
      Sv.pad = 1200;
      Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit.pSize = &Sv.vx;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = 0x85;
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      EM33_FP(pEm)->Spd -= EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd < 30) {
        EM33_FP(pEm)->Spd = 30;
      }
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
      if (EM33_FP(pEm)->Out_hole == 0) {
        Sv.vx = pEm->Move_cnt < 23 ? 2000 : 1400;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 1200;
      } else {
        Sv.vx = pEm->Move_cnt < 23 ? 1800 : 800;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 1200;
      }
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[8].Workm, &Sv, pPl) && pEm->Timer2 == 0) {
        Snd_se_enem(1, pEm);
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Dm = Pl_life_down(30, 0);
        if (Dm & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        pEm->Timer2 = 1;
        pEm->Timer3 = -100;
      }
    }
    if (pEm->Move_cnt == 23 || pEm->Move_cnt == 42) {
      if (pEm->Timer2 == 0) {
        Snd_se_enem(0, pEm);
      }
      pEm->Timer2 = 0;
    }
    if (pEm->Move_cnt == 10) {
      G.Status_flg &= ~STAT_QUAKE2;
    }
    if (pEm->Move_cnt == 30) {
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = 300;
      EM33_FP(pEm)->Spd_add = 80;
    }
    if (pEm->Move_cnt == 36) {
      EM33_FP(pEm)->Spd = 300;
      EM33_FP(pEm)->Spd_lim = -70;
      EM33_FP(pEm)->Spd_add = -80;
      pEm->Timer0 = Rnd() & 7;
    }
    if (pEm->Move_cnt == 38 && pEm->Timer0) {
      pEm->Timer0--;
      pEm->Move_cnt = 37;
    }
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    break;
  case 5:
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    if (pEm->Timer0) {
      pEm->Timer0--;
      pEm->Move_cnt = 45;
    }
    do {
      if (Joint_move(pEm, Kan, Seq, 0x10080)) {
        if (EM33_FP(pEm)->Dying) {
          Snd_se_enem(5, pEm);
        }
        switch (EM33_FP(pEm)->Out_hole) {
        case 0:
          if (pEm->Pos_x <= -30000) {
                    EM33_FP(pEm)->unk1DE = 1;
                    G.Status_flg &= ~STAT_QUAKE1;
                    n = 1;
                    EM33_FP(pEm)->Out_hole = 4;
                    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
                  } else {
                    pEm->Move_cnt = 49;
                  }
                  break;
        case 1:
          if (pEm->Pos_x >= -4000) {
                    EM33_FP(pEm)->unk1DE = 1;
                    G.Status_flg &= ~STAT_QUAKE1;
                    n = 1;
                    EM33_FP(pEm)->Out_hole = 4;
                    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
                  } else {
                    pEm->Move_cnt = 49;
                  }
                  break;
        case 2:
          if (pEm->Pos_z >= -9000) {
                    EM33_FP(pEm)->unk1DE = 1;
                    G.Status_flg &= ~STAT_QUAKE1;
                    n = 1;
                    EM33_FP(pEm)->Out_hole = 4;
                    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
                  } else {
                    pEm->Move_cnt = 49;
                  }
                  break;
        case 3:
          if (pEm->Pos_z <= -28500) {
                    EM33_FP(pEm)->unk1DE = 1;
                    G.Status_flg &= ~STAT_QUAKE1;
                    n = 1;
                    EM33_FP(pEm)->Out_hole = 4;
                    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
                  } else {
                    pEm->Move_cnt = 49;
                  }
                  break;
        }
      }
      pEm->Spd_x = EM33_FP(pEm)->Spd;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
  {
        long Shrink;
        PARTS_W *pParts;

        Shrink = EM33_FP(pEm)->Shrink;
        pParts = &pEm->pSin_parts_ptr[8];
        if (Shrink) {
          SA_RATE(pParts, 0) -= 0x80;
          if (SA_RATE(pParts, 0) < 0) {
            SA_RATE(pParts, 0) = 0;
          }
        } else {
          SA_RATE(pParts, 0) += 0x80;
          if (SA_RATE(pParts, 0) > 0x1000) {
            SA_RATE(pParts, 0) = 0x1000;
          }
        }
        Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
      }
      if (EM33_FP(pEm)->Dying == 0 && (pEm->Move_cnt == 2 || pEm->Move_cnt == 38)) {
        Snd_se_enem(3, pEm);
      }
    } while (--n);
    break;
  case 6:
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM33_FP(pEm)->Underground = 1;
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = -70;
      EM33_FP(pEm)->Spd_add = 0;
      SET_MOTION(pEm, 6, 0, 0x1F, 0);
      pEm->Routine_2--;
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    {
      long Shrink;
      PARTS_W *pParts;

      Shrink = EM33_FP(pEm)->Shrink;
      pParts = &pEm->pSin_parts_ptr[8];
      if (Shrink) {
        SA_RATE(pParts, 0) -= 0x80;
        if (SA_RATE(pParts, 0) < 0) {
          SA_RATE(pParts, 0) = 0;
        }
      } else {
        SA_RATE(pParts, 0) += 0x80;
        if (SA_RATE(pParts, 0) > 0x1000) {
          SA_RATE(pParts, 0) = 0x1000;
        }
      }
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    }
  }
  Em33_hole_disp(pEm);
  if (pEm->Timer2 && pEm->Timer3) {
    Sv.vx = Rnd() & 0x3F;
    Sv.vy = 150;
    Sv.vz = 0;
    if (pEm->Timer3 == -100) {
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    }
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1800, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    pPl->Spd_x = pEm->Timer3;
    pPl->Spd_z = 0;
    Add_speedXZ(pPl, 0);
    pEm->Timer3 += 10;
  }
}

void (*Em33_hole_disp_tbl[5])(ENEMY_WORK *pEm) = {Em33_hole0_disp, Em33_hole1_disp, Em33_hole2_disp, Em33_hole3_disp, Em33_hide_all};
void (*Em33_dm[32][2])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm00, Em33_dm3a, Em33_dm3b, Em33_dm00, Em33_dm00, Em33_dm3e, Em33_dm3e};
void Em33_br08(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 < 2 && EM33_FP(pEm)->Dying) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (pEm->Routine_2 == 3) {
    if (EM33_FP(pEm)->Start_life - pEm->Life > 80 || EM33_FP(pEm)->Dying) {
      EM33_FP(pEm)->Spd = -10;
      EM33_FP(pEm)->Spd_lim = -10;
      EM33_FP(pEm)->Spd_add = 0;
      SET_MOTION(pEm, 0xC, 0, 0x1F, 0);
      Snd_se_enem(3, pEm);
      pEm->Neck_flg |= NECK_OFF;
      EM33_FP(pEm)->Dust_cnt = 60;
      pEm->Routine_2 = 5;
    }
  }
}

void Em33_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long n = 3;
  SVECTOR Sv;
  PL_HIT Hit;
  EM33_TBL8 Tbl = {-10, 14, -20, 28, -24, 20, -16, 8};
  long Dm;

  switch (pEm->Routine_2) {
  case 0:
    if (G.System_flg & SYS_EASY) {
      pEm->Timer0 = (Rnd() & 0xF) + 45;
    } else {
      pEm->Timer0 = (Rnd() & 0x1F) + 15;
    }
    pEm->Routine_2++;
  case 1:
    if (--pEm->Timer0 == 0) {
      Em33_hole_pick(pEm, 1);
      if (EM33_FP(pEm)->Hole_no == 4) {
        EM33_FP(pEm)->Hole_no = Rnd() & 3;
      }
      if (EM33_FP(pEm)->Hole_no != 1) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        return;
      }
      switch (EM33_FP(pEm)->Hole_no & 1) {
      case 0:
        pEm->Pos_x = -28400;
        pEm->Pos_y = 200;
        pEm->Pos_z = -19000;
        pEm->Cdir_y = 0;
        break;
      case 1:
        pEm->Pos_x = -3000;
        pEm->Pos_y = 200;
        pEm->Pos_z = -19000;
        pEm->Cdir_y = ANG_180;
        break;
      }
      SET_MOTION(pEm, 0xA, 0, 0x1F, 0);
      EM33_FP(pEm)->Shrink = 1;
      pEm->Routine_2++;
      pEm->Timer0 = 0;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EM33_FP(pEm)->Spd = 10;
      EM33_FP(pEm)->Spd_lim = 60;
      EM33_FP(pEm)->Spd_add = 4;
      pEm->At_w = pEm->At_d = 2000;
      pP = &pEm->pSin_parts_ptr[8];
      PART_EM(pP)->At_w = PART_EM(pP)->At_d = 2000;
      EM33_FP(pEm)->Dust_cnt = 60;
      Snd_se_enem(4, pEm);
      G.Status_flg |= STAT_QUAKE2;
      Em33_rumble5();
    }
    break;
  case 2:
    EM33_FP(pEm)->Out_hole = EM33_FP(pEm)->Hole_no;
    do {
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        n = 1;
        SET_MOTION(pEm, 0xB, 0, 0x1F, 0);
        EM33_FP(pEm)->Spd = -10;
        EM33_FP(pEm)->Spd_lim = -70;
        EM33_FP(pEm)->Spd_add = -10;
        pEm->Spd_z = 0;
        pEm->Timer2 = 0;
        pEm->Timer3 = 0;
        pEm->Routine_2++;
      }
  {
        long Shrink;
        PARTS_W *pParts;

        Shrink = EM33_FP(pEm)->Shrink;
        pParts = &pEm->pSin_parts_ptr[8];
        if (Shrink) {
          SA_RATE(pParts, 0) -= 0x80;
          if (SA_RATE(pParts, 0) < 0) {
            SA_RATE(pParts, 0) = 0;
          }
        } else {
          SA_RATE(pParts, 0) += 0x80;
          if (SA_RATE(pParts, 0) > 0x1000) {
            SA_RATE(pParts, 0) = 0x1000;
          }
        }
        Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
      }
      pEm->Spd_x = EM33_FP(pEm)->Spd;
      pEm->Spd_z = Tbl.v[pEm->Move_cnt / 10];
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
      if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
      if (pEm->Move_cnt == 10) {
        G.Status_flg &= ~STAT_QUAKE2;
      }
    } while (--n);
    break;
  case 3:
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_MOTION(pEm, 0xA, 0, 0x1F, 0);
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = -200;
      EM33_FP(pEm)->Spd_add = -1;
      pEm->Routine_2++;
      EM33_FP(pEm)->Dust_cnt = 60;
      if (EM33_FP(pEm)->Dying) {
        Snd_se_enem(5, pEm);
      }
    }
    if ((Get_le16(pEm->pNow_seq) >> 10) & 1) {
      Sv.vx = 1800;
      Sv.vy = 0;
      Sv.vz = 1200;
      Sv.pad = 1200;
      Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit.pSize = &Sv.vx;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = 0x85;
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      EM33_FP(pEm)->Spd -= EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd < 30) {
        EM33_FP(pEm)->Spd = 30;
      }
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
      Sv.vx = 2000;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 1200;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[8].Workm, &Sv, pPl) && pEm->Timer2 == 0) {
        Snd_se_enem(1, pEm);
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Dm = Pl_life_down(30, 0);
        if (Dm & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        pEm->Timer2 = 1;
        pEm->Timer3 = -100;
      }
    }
    if (pEm->Move_cnt == 24 && pEm->Timer2 == 0) {
      Snd_se_enem(0, pEm);
    }
    if (pEm->Move_cnt == 30) {
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = 350;
      EM33_FP(pEm)->Spd_add = 80;
    }
    if (pEm->Move_cnt == 36) {
      EM33_FP(pEm)->Spd = 350;
      EM33_FP(pEm)->Spd_lim = -70;
      EM33_FP(pEm)->Spd_add = -80;
    }
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    break;
  case 4:
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    do {
      if (Joint_move(pEm, Kan, Seq, 0x10080)) {
        n = 1;
        EM33_FP(pEm)->Out_hole = 4;
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
      pEm->Spd_x = EM33_FP(pEm)->Spd;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
  {
        long Shrink;
        PARTS_W *pParts;

        Shrink = EM33_FP(pEm)->Shrink;
        pParts = &pEm->pSin_parts_ptr[8];
        if (Shrink) {
          SA_RATE(pParts, 0) -= 0x80;
          if (SA_RATE(pParts, 0) < 0) {
            SA_RATE(pParts, 0) = 0;
          }
        } else {
          SA_RATE(pParts, 0) += 0x80;
          if (SA_RATE(pParts, 0) > 0x1000) {
            SA_RATE(pParts, 0) = 0x1000;
          }
        }
        Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
      }
      if (EM33_FP(pEm)->Dying == 0 && (pEm->Move_cnt == 2 || pEm->Move_cnt == 26)) {
        Snd_se_enem(3, pEm);
      }
    } while (--n);
    break;
  case 5:
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Neck_flg = 0;
      EM33_FP(pEm)->Underground = 1;
      SET_MOTION(pEm, 0xA, 0, 0x1F, 0);
      EM33_FP(pEm)->Spd = -10;
      EM33_FP(pEm)->Spd_lim = -70;
      EM33_FP(pEm)->Spd_add = -10;
      pEm->Spd_z = 0;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      pEm->Routine_2--;
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    {
      long Shrink;
      PARTS_W *pParts;

      Shrink = EM33_FP(pEm)->Shrink;
      pParts = &pEm->pSin_parts_ptr[8];
      if (Shrink) {
        SA_RATE(pParts, 0) -= 0x80;
        if (SA_RATE(pParts, 0) < 0) {
          SA_RATE(pParts, 0) = 0;
        }
      } else {
        SA_RATE(pParts, 0) += 0x80;
        if (SA_RATE(pParts, 0) > 0x1000) {
          SA_RATE(pParts, 0) = 0x1000;
        }
      }
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    }
  }
  Em33_hole_disp(pEm);
  if (pEm->Timer2 && pEm->Timer3) {
    Sv.vx = Rnd() & 0x3F;
    Sv.vy = 150;
    Sv.vz = 0;
    if (pEm->Timer3 == -100) {
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    }
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1800, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
    pPl->Spd_x = pEm->Timer3;
    pPl->Spd_z = 0;
    Add_speedXZ(pPl, 0);
    pEm->Timer3 += 10;
  }
}

void Em33_br09(ENEMY_WORK *pEm) {
}

void Em33_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long n = 3;
  EM33_TBL8 Tbl = {-10, 14, -20, 28, -24, 20, -16, 8};

  pP = pP;
  switch (pEm->Routine_2) {
  case 0:
    EM33_FP(pEm)->Hole_no = EM33_FP(pEm)->Out_hole = 1;
    EM33_FP(pEm)->Old_hole_no = 2;
    EM33_FP(pEm)->Dust_cnt = 60;
    pEm->Routine_2++;
  case 1:
    pEm->Pos_x = -3000;
    pEm->Pos_y = 200;
    pEm->Pos_z = -19000;
    pEm->Cdir_y = ANG_180;
    SET_MOTION(pEm, 0xA, 0, 0x1F, 0);
    EM33_FP(pEm)->Shrink = 1;
    pEm->Routine_2++;
    pEm->Timer0 = 0;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    EM33_FP(pEm)->Spd = 10;
    EM33_FP(pEm)->Spd_lim = 60;
    EM33_FP(pEm)->Spd_add = 4;
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    Snd_se_enem(4, pEm);
  case 2:
    do {
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        n = 1;
        SET_MOTION(pEm, 0xB, 0, 0x1F, 0);
        EM33_FP(pEm)->Spd = -10;
        EM33_FP(pEm)->Spd_lim = -70;
        EM33_FP(pEm)->Spd_add = -10;
        pEm->Spd_z = 0;
        pEm->Timer2 = 0;
        pEm->Timer3 = 0;
        pEm->Routine_2++;
      }
      {
        long Shrink;
        PARTS_W *pParts;

        pParts = pParts;
        Shrink = EM33_FP(pEm)->Shrink;
        pParts = &pEm->pSin_parts_ptr[8];
        if (Shrink) {
          SA_RATE(pParts, 0) -= 0x80;
          if (SA_RATE(pParts, 0) < 0) {
            SA_RATE(pParts, 0) = 0;
          }
        } else {
          SA_RATE(pParts, 0) += 0x80;
          if (SA_RATE(pParts, 0) > 0x1000) {
            SA_RATE(pParts, 0) = 0x1000;
          }
        }
        Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
      }
      pEm->Spd_x = EM33_FP(pEm)->Spd;
      pEm->Spd_z = Tbl.v[pEm->Move_cnt / 10];
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
      if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
      if (pEm->Move_cnt == 24) {
        Snd_se_enem(0, pEm);
      }
    } while (--n);
    break;
  case 3:
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_MOTION(pEm, 0xA, 0, 0x1F, 0);
      EM33_FP(pEm)->Dust_cnt = 60;
      pEm->Routine_2++;
    }
    pEm->Spd_x = EM33_FP(pEm)->Spd;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 30) {
      EM33_FP(pEm)->Spd = -70;
      EM33_FP(pEm)->Spd_lim = 350;
      EM33_FP(pEm)->Spd_add = 80;
    }
    if (pEm->Move_cnt == 36) {
      EM33_FP(pEm)->Spd = 350;
      EM33_FP(pEm)->Spd_lim = -100;
      EM33_FP(pEm)->Spd_add = -80;
    }
    EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
    if (EM33_FP(pEm)->Spd_add > 0 && EM33_FP(pEm)->Spd > EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    if (EM33_FP(pEm)->Spd_add < 0 && EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
      EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
    }
    break;
  case 4:
    pEm->At_w = pEm->At_d = 1200;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_w = PART_EM(pP)->At_d = 1400;
    do {
      if (Joint_move(pEm, Kan, Seq, 0x10080)) {
        n = 1;
        EM33_FP(pEm)->Out_hole = 4;
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
      pEm->Spd_x = EM33_FP(pEm)->Spd;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      EM33_FP(pEm)->Spd += EM33_FP(pEm)->Spd_add;
      if (EM33_FP(pEm)->Spd < EM33_FP(pEm)->Spd_lim) {
        EM33_FP(pEm)->Spd = EM33_FP(pEm)->Spd_lim;
      }
      {
        long Shrink;
        PARTS_W *pParts;

        pParts = pParts;
        Shrink = EM33_FP(pEm)->Shrink;
        pParts = &pEm->pSin_parts_ptr[8];
        if (Shrink) {
          SA_RATE(pParts, 0) -= 0x80;
          if (SA_RATE(pParts, 0) < 0) {
            SA_RATE(pParts, 0) = 0;
          }
        } else {
          SA_RATE(pParts, 0) += 0x80;
          if (SA_RATE(pParts, 0) > 0x1000) {
            SA_RATE(pParts, 0) = 0x1000;
          }
        }
        Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
      }
    } while (--n);
    Em33_hole_disp(pEm);
  }
}

void Em33_br0a(ENEMY_WORK *pEm) {
}

void Em33_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;

  pParts = &pEm->pSin_parts_ptr[8];
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xD, 0, 0xF, 0);
      pEm->Timer0 = (Rnd() + 15) & 7;
      pEm->Timer1 = pEm->Timer0;
      pEm->Timer2 = 1;
      pEm->Neck_flg |= NECK_NO_YAW;
      pEm->Routine_2++;
    case 1:
      if (pEm->Timer2) {
        if (pEm->Timer0) {
          pEm->Timer0--;
          Joint_move(pEm, Kan, Seq, 0x10080);
          Joint_move(pEm, Kan, Seq, 0x10080);
        } else {
          pEm->Neck_flg &= ~NECK_NO_YAW;
          pEm->Timer2 = 0;
          pEm->Move_cnt = 118 - pEm->Timer1 * 2;
        }
      } else if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Timer1 = pEm->Timer2 = 0;
        SET_MOTION(pEm, 9, 0x18, 0x1F, 0);
        SET_ROUTINE(pEm, RT_MOVE, 7, 4, 0);
      } else if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Timer1 = pEm->Timer2 = 0;
        SET_MOTION(pEm, 9, 0x18, 0x1F, 0);
        SET_ROUTINE(pEm, RT_MOVE, 7, 4, 0);
      }
      pEm->Spd_x = -50;
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em33_crawl_disp(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long i;
  ulong c;
  long t;

  c = c;
  i = 0;
  pParts = pEm->pSin_parts_ptr;
  do {
    t = pParts->Workm.t[0];
    if (t < -29000) {
      pParts->Be_flg2 &= ~BE2_DRAW;
    } else {
      pParts->Be_flg2 |= BE2_DRAW;
      pParts->Poly_rgb = 0x808080;
      if (t + 29000 < 0x100) {
        c = (t + 29000) >> 1;
        c |= (c << 16) | (c << 8);
        pParts->Poly_rgb = c;
      }
    }
    if (i < 9 && i != 7) {
      Em33_part_at_set(pEm, i);
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_hole_disp(ENEMY_WORK *pEm) {
  (*Em33_hole_disp_tbl[EM33_FP(pEm)->Out_hole])(pEm);
}

void Em33_hole0_disp(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long i;
  ulong c;
  long t;

  i = 0;
  pParts = pEm->pSin_parts_ptr;
  do {
    if (i != 7) {
      t = pParts->Workm.t[0];
      if (t < -29000) {
        pParts->Be_flg2 &= ~BE2_DRAW;
        if (i == 8) {
          pParts[-1].Be_flg2 &= ~BE2_DRAW;
        }
      } else {
        pParts->Be_flg2 |= BE2_DRAW;
        pParts->Poly_rgb = 0x808080;
        if (i == 8) {
          pParts[-1].Be_flg2 |= BE2_DRAW;
          pParts[-1].Poly_rgb = 0x808080;
        }
        if (t + 29000 < 0x100) {
          c = (t + 29000) >> 1;
          c |= (c << 16) | (c << 8);
          pParts->Poly_rgb = c;
          if (i == 8) {
            pParts[-1].Poly_rgb = c;
          }
        }
      }
      pParts->Be_flg &= ~PBE_KEEP_WORKM;
      if (i == 8) {
        pParts[-1].Be_flg &= ~PBE_KEEP_WORKM;
      }
      if (i < 9 && i != 7) {
        Em33_part_at_set(pEm, i);
      }
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_hole1_disp(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long i;
  ulong c;
  long t;

  i = 0;
  pParts = pEm->pSin_parts_ptr;
  do {
    if (i != 7) {
      t = pParts->Workm.t[0];
      if (t > -904) {
        pParts->Be_flg2 &= ~BE2_DRAW;
        if (i == 8) {
          pParts[-1].Be_flg2 &= ~BE2_DRAW;
        }
      } else {
        pParts->Be_flg2 |= BE2_DRAW;
        pParts->Poly_rgb = 0x808080;
        if (i == 8) {
          pParts[-1].Be_flg2 |= BE2_DRAW;
          pParts[-1].Poly_rgb = 0x808080;
        }
        if (-904 - t < 0x1000) {
          c = (-904 - t) >> 6;
          c |= (c << 16) | (c << 8);
          pParts->Poly_rgb = c;
          if (i == 8) {
            pParts[-1].Poly_rgb = c;
          }
        }
      }
      pParts->Be_flg &= ~PBE_KEEP_WORKM;
      if (i < 9 && i != 7) {
        Em33_part_at_set(pEm, i);
      }
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_hole2_disp(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long i;
  ulong c;
  long t;

  i = 0;
  pParts = pEm->pSin_parts_ptr;
  do {
    if (i != 7) {
      t = pParts->Workm.t[2];
      if (t > -8952) {
        pParts->Be_flg2 &= ~BE2_DRAW;
      } else {
        pParts->Be_flg2 |= BE2_DRAW;
        pParts->Poly_rgb = 0x808080;
        if (i == 8) {
          pParts[-1].Be_flg2 |= BE2_DRAW;
          pParts[-1].Poly_rgb = 0x808080;
        }
        if (-8952 - t < 0x800) {
          c = (-8952 - t) >> 4;
          c |= (c << 16) | (c << 8);
          pParts->Poly_rgb = c;
          if (i == 8) {
            pParts[-1].Poly_rgb = c;
          }
        }
      }
      pParts->Be_flg &= ~PBE_KEEP_WORKM;
      if (i < 9) {
        Em33_part_at_set(pEm, i);
      }
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_hole3_disp(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long i;
  ulong c;
  long t;

  i = 0;
  pParts = pEm->pSin_parts_ptr;
  do {
    if (i != 7) {
      t = pParts->Workm.t[2];
      if (t < -28024) {
        pParts->Be_flg2 &= ~BE2_DRAW;
        if (i == 8) {
          pParts[-1].Be_flg2 &= ~BE2_DRAW;
        }
      } else {
        pParts->Be_flg2 |= BE2_DRAW;
        pParts->Poly_rgb = 0x808080;
        if (i == 8) {
          pParts[-1].Be_flg2 |= BE2_DRAW;
          pParts[-1].Poly_rgb = 0x808080;
        }
        if (t + 28024 < 0x400) {
          c = (t + 28024) >> 3;
          c |= (c << 16) | (c << 8);
          pParts->Poly_rgb = c;
          if (i == 8) {
            pParts[-1].Poly_rgb = c;
          }
        }
      }
      pParts->Be_flg &= ~PBE_KEEP_WORKM;
      if (i < 9 && i != 7) {
        Em33_part_at_set(pEm, i);
      }
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_hide_all(ENEMY_WORK *pEm) {
  long i = 0;
  PARTS_W *pParts = pEm->pSin_parts_ptr;

  do {
    pParts->Be_flg2 &= ~BE2_DRAW;
    pParts->Be_flg &= ~PBE_KEEP_WORKM;
    pParts->Poly_rgb = 0x808080;
    if (i < 9 && i != 7) {
      Em33_part_at_set(pEm, i);
    }
    pParts++;
    i++;
  } while (i < pEm->Parts_num - 1);
}

void Em33_part_at_set(ENEMY_WORK *pEm, long n) {
  ENEMY_WORK *pT;
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  pParts += n;
  if (n != 0) {
    pT = PART_EM(pParts);
  } else {
    pT = pEm;
  }
  if (pParts->Be_flg2 & BE2_DRAW) {
    pParts->Be_flg2 &= ~BE2_FLOOR_CLIP;
    ((KAGE_WORK *)pT->pKage_work)->Use |= 0x80;
    pT->At_no = EM33_FP(pEm)->At_no_save;
    pT->Type &= ~TYPE_SCE;
    if (n == 0) {
      pT->Be_flg &= ~BE_NO_SHADOW;
    }
  } else {
    pParts->Be_flg2 |= BE2_FLOOR_CLIP;
    ((KAGE_WORK *)pT->pKage_work)->Use &= ~0x80;
    pT->At_no = PL->At_no;
    pT->Type |= TYPE_SCE;
    if (n == 0) {
      pT->Be_flg |= BE_NO_SHADOW;
    }
  }
}

void Em33_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_1 = 0;
  if (pEm->Damage_no == 30 && !(pEm->Damage_flg & DMGF_RANGE_MID)) {
    pEm->Routine_1 = 1;
  }
  (*Em33_dm[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
}

void Em33_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya;
  long d;

  if (!(pEm->Type & EM30_TYPE_SEG)) {
    EM33_FP(pEm)->Hit_cnt++;
    if (EM33_FP(pEm)->Spd > 10) {
      EM33_FP(pEm)->Spd -= 10;
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    (*Em33_br[pEm->Routine_1])(pEm);
    (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
    Snd_se_enem(2, pEm);
  } else {
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if ((ulong)EM30_SEG_FP(pEm)->Parts_no == 8) {
      if (EM33_FP(pOya)->Shrink) {
        EM33_FP(pOya)->Hit_cnt += 5;
        if (pOya->Damage_cnt == 0) {
          d = EM33_FP(pEm)->Old_life - pEm->Life;
          pOya->Damage_cnt = pEm->Damage_cnt;
          pOya->Life -= d;
        }
      } else if (pOya->Damage_cnt == 0) {
        d = EM33_FP(pEm)->Old_life - pEm->Life;
        pOya->Damage_cnt = pEm->Damage_cnt;
        pOya->Life -= d;
      }
    } else if (pOya->Damage_cnt == 0) {
      d = EM33_FP(pEm)->Old_life - pEm->Life;
      d *= 2;
      d /= 3;
      pOya->Damage_cnt = pEm->Damage_cnt;
      pOya->Life -= d;
    }
    if (pOya->Life < 0) {
      EM33_FP(pOya)->Dying = 1;
    }
    EM33_FP(pOya)->Hit_cnt++;
    Snd_se_enem(2, pOya);
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  }
  if (pEm->Damage_no == 5) {
    pEm->Spray_no = 1;
    EM33_FP(pEm)->Old_life = pEm->Life;
  } else {
    Em33_set_blood(pEm);
  }
}

void Em33_dm3e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya;
  uchar Mot[4] = {0x12, 0x13, 0x14, 0x15};
  uchar Mot2[2] = {7, 8};

  if (pEm->Type & EM30_TYPE_SEG) {
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    pOya->Damage_no = pEm->Damage_no;
    if (pOya->Routine_0 == RT_MOVE) {
      pOya->Tmp_routine = *(ulong *)&pOya->Routine_0;
    }
    *(ulong *)&pOya->Routine_0 = *(ulong *)&pEm->Routine_0;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em33_set_blood(pEm);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Mot2[EM33_FP(pEm)->Shrink] + 0x1F0000);
      Em33_set_blood(pEm);
      EM33_FP(pEm)->Spd = 40;
      EM33_FP(pEm)->Spd_lim = 80;
      EM33_FP(pEm)->Spd_add = 5;
      pEm->Spd_z = 0;
      Snd_se_enem(3, pEm);
      pEm->Routine_2++;
    case 1:
      if (pEm->Move_cnt == 3 || pEm->Move_cnt == 9) {
        Em33_set_blood(pEm);
      }
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        *(ulong *)&pEm->Routine_0 = *(ulong *)((uchar *)pEm + 0x1E8);
      }
      Em33_body_retract(pEm);
      break;
  }
}

void Em33_dm3a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya;

  if (pEm->Type & EM30_TYPE_SEG) {
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (!Flg_ck(G.Room_flg, 0) && EM33_FP(pOya)->Underground != 1) {
      pOya->Damage_no = pEm->Damage_no;
      pOya->Damage_flg = pEm->Damage_flg;
      pOya->Damage_cnt = 10;
      pOya->Tmp_routine = *(ulong *)&pOya->Routine_0;
      *(ulong *)&pOya->Routine_0 = *(ulong *)&pEm->Routine_0;
      Em33_shock_set(pEm);
      Flg_on(G.Room_flg, 0);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Damage_cnt = 10;
  } else if (EM33_FP(pEm)->Underground == 1) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    (*Em33_br[pEm->Routine_1])(pEm);
    (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else if (EM33_FP(pEm)->Shocked == 1) {
    Em33_dm3b(pEm, Kan, Seq);
  } else {
    pEm->Damage_cnt = 10;
    pEm->Life = pEm->Life / 3;
    EM33_FP(pEm)->Shocked = 1;
    Em33_shock_set(pEm);
    Flg_on(G.Room_flg, 0);
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    (*Em33_br[pEm->Routine_1])(pEm);
    (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em33_dm3b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pOya;

  if (pEm->Type & EM30_TYPE_SEG) {
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (!Flg_ck(G.Room_flg, 0) && EM33_FP(pOya)->Underground != 1) {
      pOya->Damage_no = pEm->Damage_no;
      pOya->Damage_flg = pEm->Damage_flg;
      pOya->Tmp_routine = *(ulong *)&pOya->Routine_0;
      *(ulong *)&pOya->Routine_0 = *(ulong *)&pEm->Routine_0;
      Em33_shock_set(pEm);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Damage_cnt = 10;
  } else if (EM33_FP(pEm)->Underground == 1) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    (*Em33_br[pEm->Routine_1])(pEm);
    (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else {
    pEm->Life = -1;
    Flg_on(G.Room_flg, 0);
    if (EM33_FP(pEm)->Out_hole == 0) {
      Em33_shock_set(pEm);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    (*Em33_br[pEm->Routine_1])(pEm);
    (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
    SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
  }
}

void Em33_set_blood(ENEMY_WORK *pEm) {
  long Cnt;
  ENEMY_WORK *pOya;
  long n;
  long d;
  SVECTOR Sv;

  Cnt = 2;
  d = EM33_FP(pEm)->Old_life - pEm->Life;
  EM33_FP(pEm)->Old_life = pEm->Life;
  if (d > 10) {
    Cnt += 2;
  }
  if (d > 40) {
    Cnt += 2;
  }
  if (d > 100) {
    Cnt += 2;
  }
  if (pEm->Type & EM30_TYPE_SEG) {
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = (Rnd() & 0xFF) - 0x7F;
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      n = (Rnd() & 3) * 0x300 + 0x1200;
      Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(n, pOya->Cdir_y),
                  &pOya->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm, &Sv, 0);
    }
  } else {
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = (Rnd() & 0xFF) - 0x7F;
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      n = (Rnd() & 3) * 0x300 + 0x1200;
      Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(n, pEm->Cdir_y), &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
    }
  }
}

void Em33_puff_set(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTop;
  PARTS_W *pP;
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Base;
  SVECTOR Step;
  short Dir;

  switch (pEm->Spray_no) {
  case 0:
    break;
  case 1:
    pEm->Spray_no = 2;
    pEm->Spray_cnt = 0;
  case 2:
    Sv.vx = 0;
    Dir = Sv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = pEm->Spray_cnt * -120;
    Sv.vy = -600;
    ApplyMatrixSV(&M, &Sv, &Base);
    Sv.vx = -120;
    Sv.vy = -600;
    Sv.vz = 0;
    ApplyMatrixSV(&M, &Sv, &Step);
    if (!(pEm->Type & EM30_TYPE_SEG)) {
      pP = pEm->pSin_parts_ptr;
    } else {
      pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
      pP = &pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no];
    }
    Sv.vx = pP->Workm.t[0] + Base.vx;
    Sv.vy = pP->Workm.t[1] + Base.vy;
    Sv.vz = pP->Workm.t[2] + Base.vz;
    Esp_call(0x7001900, ESP_MAG_DIR(0x1280 - pEm->Spray_cnt * 70 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 1 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 1 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1300 - pEm->Spray_cnt * 70 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt == 1;
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + (Step.vx << 1);
    Sv.vz = pP->Workm.t[2] + Base.vz + (Step.vz << 1);
    Esp_call(0x7001900, ESP_MAG_DIR(0x1380 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 3 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 3 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1400 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + (Step.vx << 2);
    Sv.vz = pP->Workm.t[2] + Base.vz + (Step.vz << 2);
    Esp_call(0x7001900, ESP_MAG_DIR(0x1480 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 5 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 5 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1500 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 6;
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 6;
    Esp_call(0x7001900, ESP_MAG_DIR(0x1580 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 7 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 7 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1600 - pEm->Spray_cnt * 128 - Rnd(), 0), &IDMATRIX, &Sv, 0);
    if (pEm->Spray_cnt++ > 16) {
      pEm->Spray_no = 0;
    }
  }
}

/* As Em30_shock_set, but here the byte is Out_hole and nothing counts it down. */
void Em33_shock_set(ENEMY_WORK *pEm) {
  long a;
  long b;
  ENEMY_WORK *pOya;
  long c;
  PARTS_W *pParts;

  c = 10;
  if (pEm->Type & EM30_TYPE_SEG) {
    a = EM30_SEG_FP(pEm)->Parts_no;
    b = a;
    pOya = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (a > 6) {
      a = 6;
    }
  } else {
    a = 0;
    b = a;
    pOya = pEm;
  }
  while (b < 7 || a >= 0) {
    if (b < 7 && b != 0) {
      pParts = pOya->pSin_parts_ptr + b;
      EM33_FP(PART_EM(pParts))->Out_hole = c;
    }
    if (b == 0) {
      EM33_FP(pOya)->Out_hole = c;
    }
    if (a > 0) {
      pParts = pOya->pSin_parts_ptr + a;
      EM33_FP(PART_EM(pParts))->Out_hole = c;
    }
    if (a == 0) {
      EM33_FP(pOya)->Out_hole = c;
    }
    b++;
    a--;
    c += 3;
  }
}

void Em33_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM33_FP(pEm)->Dying = 1;
  *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  (*Em33_br[pEm->Routine_1])(pEm);
  (*Em33_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em33_sound_at(long Id, ENEMY_WORK *pEm, EM33_POS *pPos) {
  EM33_POS Pos;

  Pos.x = pPos->x;
  Pos.y = pPos->y;
  Pos.z = pPos->z;

  if (pEm->Se_type == Cd.pSed[3]) {
    Id += 0x10;
  }
  Snd_se_stad(Id | 0x10300, (SND_POS *)&Pos, 0, 0);
}

void Em33_rumble3(void) {
  Rumble_play(Em33_rumble_tbl, 3);
}

void Em33_rumble5(void) {
  Rumble_play(Em33_rumble_tbl, 5);
}
