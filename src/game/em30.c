#include "types.h"
#include "byteorder.h"
#include "gte_types.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sys_flg.h"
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
#include "misc_bgm.h"
#include "pad.h"
#include "root_ck.h"
#include "sce_at.h"
#include "em_id.h"

/* Worm (em30). */

#define EM30_AT(pEm) ((EM_ATD *)&(pEm)->At_no)


void Em30_parts_hide(ENEMY_WORK *pEm);
void Em30_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_br00(ENEMY_WORK *pEm);
void Em30_mv_nop(ENEMY_WORK *pEm);
void Em30_br02(ENEMY_WORK *pEm);
void Em30_br03(ENEMY_WORK *pEm);
void Em30_rock_set(ENEMY_WORK *pEm, long Parts_no);
void Em30_br04(ENEMY_WORK *pEm);
void Em30_br05(ENEMY_WORK *pEm);
void Em30_br06(ENEMY_WORK *pEm);
void Em30_br07(ENEMY_WORK *pEm);
ENEMY_WORK *Em30_alloc(ENEMY_WORK *pSrc);
void Em30_mouth_morph(ENEMY_WORK *pEm, long Add, long Sub);
void Em30_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em130(ENEMY_WORK *pEm);

static void (*Em30_br[16])();
static void (*Em30_mv[16])();
static void (*Em30_dm[32][2])();
static void (*Em30_die[31])();

void Em30_escape_set(ENEMY_WORK *pEm);
void Em30_body_swell(ENEMY_WORK *pEm);
void Em30_shock_spark(ENEMY_WORK *pEm);
void Em30_puff_set(ENEMY_WORK *pEm);
void Em30_seg_set(ENEMY_WORK *pEm, ulong No, ENEMY_WORK *pTop, long Parts_no);
void Em30_body_place(ENEMY_WORK *pEm);
void Em30_dust_burst(ENEMY_WORK *pEm, long Parts_no, long Big);
void Em30_dust_set(ENEMY_WORK *pEm, long Parts_no, long Big);
void Em30_part_place(ENEMY_WORK *pEm, PARTS_W *pP, PARTS_W *pQ, short Scale);
void Em30_set_blood(ENEMY_WORK *pEm);
void Em30_parts_out(ENEMY_WORK *pEm);
void Em30_shock_set(ENEMY_WORK *pEm);
void Em30_dm3b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_sink_blood(ENEMY_WORK *pEm);
void Em30_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_br01(ENEMY_WORK *pEm);
void Em30_br08(ENEMY_WORK *pEm);
void Em30_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_dm3a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_dm3e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_dm40(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em30_dm5d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em130(ENEMY_WORK *pEm);

extern ushort Em30_rumble_tbl[0x11C];
extern void (*Em30_routine_0[9])();
extern short Em30_seg_at_w[20];

ushort Em30_rumble_tbl[0x11C] = {
    0x14, 0x32, 0x42, 0x70, 0xA4, 0xC2, 0xE0, 0x136,
    0x146, 0x1FE, 0x2, 0x8, 0xFF, 0x0, 0x3, 0x1D,
    0x289C, 0x8, 0x1, 0x4, 0x0, 0x1, 0x2, 0x8,
    0xFFFF, 0x2, 0x8, 0x64, 0x0, 0x1, 0x1, 0x0,
    0xFFFF, 0x2, 0x5, 0xFF, 0x0, 0x3, 0x19, 0x58A8,
    0x5, 0x2, 0x5, 0xC8, 0x1E, 0x3, 0x19, 0x3C80,
    0x23, 0x1, 0x4, 0x0, 0x1, 0x2, 0x1E, 0xFFFF,
    0x2, 0x8, 0xFF, 0x0, 0x3, 0x16, 0xA4D4, 0x8,
    0x2, 0x7, 0x80, 0x1E, 0x3, 0x20, 0x3064, 0x26,
    0x1, 0x4, 0x0, 0x1, 0x2, 0x8, 0x1, 0x3,
    0xD, 0xFFFF, 0x2, 0x6, 0xFF, 0x0, 0x3, 0x40,
    0x2CA8, 0x6, 0x1, 0x4, 0x0, 0x1, 0x3, 0x7,
    0xFFFF, 0x2, 0x5, 0x80, 0x0, 0x3, 0x9, 0x84F0,
    0x12, 0x1, 0x2, 0x0, 0x1, 0x4, 0x12, 0xFFFF,
    0x2, 0x1E, 0x64, 0x0, 0x2, 0x5, 0xBC, 0x3C,
    0x2, 0x5, 0xBC, 0x50, 0x2, 0xF, 0x78, 0x1E,
    0x2, 0xF, 0x50, 0x2D, 0x2, 0xF, 0x64, 0x41,
    0x2, 0x13, 0x78, 0x55, 0x2, 0x10, 0x50, 0x68,
    0x2, 0x14, 0x68, 0x78, 0x1, 0x2, 0x3F, 0x1,
    0x2, 0x53, 0xFFFF, 0x2, 0x1E, 0x50, 0x0, 0x1,
    0x3, 0x1B, 0xFFFF, 0x2, 0xC, 0xFF, 0x0, 0x2,
    0x13, 0xA4, 0xC, 0x2, 0x9, 0x84, 0x1F, 0x2,
    0xC, 0xBC, 0x28, 0x2, 0x8, 0x90, 0x34, 0x2,
    0x8, 0xFF, 0x3C, 0x2, 0x6, 0x90, 0x44, 0x2,
    0x5, 0xFF, 0x4A, 0x2, 0xB, 0x58, 0x4F, 0x2,
    0x8, 0xFF, 0x5A, 0x2, 0x6, 0x90, 0x62, 0x2,
    0x5, 0xFF, 0x68, 0x2, 0xB, 0x58, 0x6D, 0x2,
    0x12, 0xC8, 0x78, 0x2, 0xC, 0xA4, 0x8A, 0x3,
    0x16, 0x3478, 0x96, 0x1, 0x4, 0x0, 0x1, 0x5,
    0x1B, 0x1, 0x5, 0x3C, 0x1, 0x4, 0x4D, 0x1,
    0x5, 0x5A, 0x1, 0x4, 0x6B, 0x1, 0x5, 0x7F,
    0x1, 0x2, 0x8A, 0x1, 0x3, 0x95, 0xFFFF, 0x2,
    0x23, 0x68, 0x0, 0x2, 0x13, 0xC8, 0x27, 0x2,
    0x4, 0x50, 0x3A, 0x2, 0x8, 0xE0, 0x3F, 0x1,
    0x4, 0x0, 0x1, 0x4, 0x18, 0x1, 0x5, 0x22,
    0x1, 0x3, 0x3D, 0xFFFF,
};
void (*Em30_routine_0[9])() = {Em30_Init, Em30_Move, Em30_Damage, Em30_Die, 0, 0, 0, 0, 0};
short Em30_seg_at_w[20] = {0, 1100, 1100, 1000, 1000, 1000, 900, 0, 1100, 0, 0, 1000, 1000, 800, 800, 800, 700, 0, 1400, 0};
static void (*Em30_br[16])() = {Em30_br00, Em30_br01, Em30_br02, Em30_br03, Em30_br04, Em30_br05, Em30_br06, Em30_br07, Em30_br08, Em30_br00, Em30_br00, Em30_br00, Em30_br00, Em30_br00, Em30_br00, Em30_br00};
static void (*Em30_mv[16])() = {Em30_mv_nop, Em30_mv01, Em30_mv02, Em30_mv03, Em30_mv04, Em30_mv05, Em30_mv06, Em30_mv07, Em30_mv08, Em30_mv_nop, Em30_mv_nop, Em30_mv_nop, Em30_mv_nop, Em30_mv_nop, Em30_mv_nop, Em30_mv_nop};
static void (*Em30_dm[32][2])() = {{Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm00, Em30_dm00}, {Em30_dm3a, Em30_dm3b}, {Em30_dm00, Em30_dm00}, {Em30_dm3e, Em30_dm3e}};
static void (*Em30_die[31])() = {Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm40, Em30_dm5d, Em30_dm40};

void Em130(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long y;
  PARTS_W *pP;
  VECTOR *pDest;
  ENEMY_WORK *pTop;
  VECTOR V;
  MATRIX M;
  VECTOR Out;

  if (!(pEm->Type & EM30_TYPE_SEG)) {
    Em30_escape_set(pEm);
    if (pEm->Routine_1 == 7 || pEm->Routine_1 == 8 || (pEm->Routine_1 == 3 && pEm->Routine_2 == 2)) {
      if (EM30_FP(pEm)->Escape_no == 1) {
        V.vx = -19412;
        V.vz = -11400;
        if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
          V.vz = -8000;
        }
        pDest = &V;
      } else if (EM30_FP(pEm)->Escape_no == 9) {
        V.vx = -2155;
        V.vz = -11400;
        if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
          V.vz = -8000;
        }
        pDest = &V;
      } else {
        pDest = (VECTOR *)&pPl->Pos_x;
      }
      if (pEm->Routine_1 == 3 && pEm->Routine_2 == 2 && pEm->Spd_x < 0 &&
          (EM30_FP(pEm)->Escape_no == 1 || EM30_FP(pEm)->Escape_no == 9)) {
        pEm->Spd_x = -pEm->Spd_x;
      }
    } else {
      pDest = (VECTOR *)&pPl->Pos_x;
    }
    pEm->Type &= ~TYPE_SCE;
    Root_ck(pEm, pDest, 0, 0);
    (*Em30_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    pEm->pEnemy_ptr = pPl;
    if (pEm->Id != EM_MIMIZU) {
      Rot_neck_em(pEm, pEm->Cdir_y);
    }
    Em_seq_sound(pEm);
    if (EM30_FP(pEm)->Swell) {
      Em30_body_swell(pEm);
    }
    if (pEm->Routine_0 != RT_DIE && !(G.System_flg & SYS_EM_KILL)) {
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
    }
    y = pEm->Pos_y;
    if (y < 0) {
      EM30_AT(pEm)->Ofs_y = -y;
      EM30_AT(pEm)->At_h = 800 - y;
    } else {
      EM30_AT(pEm)->Ofs_y = 0;
      EM30_AT(pEm)->At_h = 800;
    }
  } else {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (pTop->Routine_0 != RT_DIE && !(G.System_flg & SYS_EM_KILL)) {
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
    }
    if (pEm->Routine_0 == RT_DAMAGE) {
      (*Em30_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    } else if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    M = *(MATRIX *)&IDMATRIX;
    MulMatrix2(EM30_AT(pEm)->pM, &M);
    EM30_AT(pEm)->Ofs_y = 0;
    ApplyMatrix(&M, (SVECTOR *)&EM30_AT(pEm)->Ofs_x, &Out);
    y = EM30_AT(pEm)->pM->t[1] + Out.vy;
    if (y < 0) {
      EM30_AT(pEm)->Ofs_y = -y;
      EM30_AT(pEm)->At_h = 800 - y;
    } else {
      EM30_AT(pEm)->At_h = 800;
    }
    pEm->Pos_x = EM30_AT(pEm)->Pos_x;
    pEm->Pos_y = EM30_AT(pEm)->Pos_y;
    pEm->Pos_z = EM30_AT(pEm)->Pos_z;
  }
  Em30_shock_spark(pEm);
  Em30_puff_set(pEm);
}

void Em30_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  EM_ATD *pAt;
  PARTS_W *pP = pEm->pSin_parts_ptr;
  uchar i;

  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Spray_no = pEm->Spray_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Free[0] = 0;
  EM30_FP(pEm)->Sa_step = 0;
  EM30_FP(pEm)->Mv_alt = 0;
  EM30_FP(pEm)->Shrink = 0;
  EM30_FP(pEm)->Shocked = 0;
  EM30_FP(pEm)->Underground = 0;
  EM30_FP(pEm)->Escape_no2 = 10;
  EM30_FP(pEm)->Burst_flg = 0;
  EM30_FP(pEm)->Escape_no = 0;
  EM30_FP(pEm)->Hit_cnt = 0;
  EM30_FP(pEm)->Shock_cnt = 0;
  EM30_FP(pEm)->Near_cnt = 0;
  EM30_FP(pEm)->Pl_type = 0;
  EM30_FP(pEm)->Shock_cnt = 1;
  EM30_FP(pEm)->Under_cnt = 0;
  EM30_FP(pEm)->Escape_no2 = 0;
  EM30_FP(pEm)->Swell = 0x210;
  EM30_FP(pEm)->unk1E2 = 0;
  EM30_FP(pEm)->Fade_cnt = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[0].Workm.t);
  pEm->Be_flg |= BE_NO_PUSH | BE_NO_OMA;
  pEm->Status_flg |= ACT_HALF_BLAST;
  pAt = (EM_ATD *)&pEm->At_no;
  pAt->pEm = pEm;
  pAt->At_w = pAt->At_d = 1100;
  pAt->At_h = 800;
  pAt->Ofs_x = 400;
  pAt->Ofs_z = 0;
  pAt->Ofs_y = 0;
  pAt->At_flg = 0;
  pAt->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->At_no |= 0x80;
  EM30_FP(pEm)->At_no_save = pEm->At_no;
  pEm->pHit_m = &pEm->pSin_parts_ptr[0].Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -1200;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 180;
  pEm->Hit_r = 1000;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 8;
  pP = pEm->pSin_parts_ptr + 8;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 0;
  NECK_FP(pP)->L_rot_y = 0x300;
  NECK_FP(pP)->L_rot_z = 0;
  pEm->Be_flg |= BE_BLOOD(3);
  if (G.System_flg & SYS_EASY) {
    EM30_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 600;
  } else {
    EM30_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 800;
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 100;
    pEm->Life += 100;
  }
  if (Flg_ck(G.Enemy_flg, 0xDC)) {
    pEm->Life *= 3;
    pEm->Life /= 4;
  }
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 1, pEm, 8);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[8].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 2, pEm, 1);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[1].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 3, pEm, 2);
  Kage_work_set(&pE->pKage_work, 0, 0x5140514, 0, pEm->pSin_parts_ptr[2].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 4, pEm, 3);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[3].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 5, pEm, 4);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[4].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 6, pEm, 5);
  Kage_work_set(&pE->pKage_work, 0, 0x44C044C, 0, pEm->pSin_parts_ptr[5].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  pE = Em30_alloc(pEm);
  pE->Be_flg |= (BE_BLOOD(3) | BE_NO_DRAW);
  Em30_seg_set(pE, 7, pEm, 6);
  Kage_work_set(&pE->pKage_work, 0, 0x3E803E8, 0, pEm->pSin_parts_ptr[6].Workm.t);
  ((uchar *)pE->pKage_work)[0xE] |= 0x80;
  G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em130;
  i = 0;
  do {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg |= PBE_CUT_CK;
  } while (++i < 17);
  EM30_FP(pEm)->Se_timer = 0;
  EM30_FP(pEm)->Esp_timer = 0;
  pEm->Sce_free0 = 0;
  i = 0;
  do {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_DRAW;
  } while (++i < 18);
  pEm->Pos_y += 5400;
  SET_MOTION(pEm, 5, 0, 0, 0);
  G.Room_enemy_flg = 0;
}

void Em30_seg_set(ENEMY_WORK *pEm, ulong No, ENEMY_WORK *pTop, long Parts_no) {
  EM_ATD *pAt;

  pEm->Type = EM30_TYPE_SEG;
  pEm->Spray_no = pEm->Spray_cnt = 0;
  EM30_FP(pEm)->Shocked = 0;
  EM30_FP(pEm)->Shock_cnt = 0;
  pEm->Free[0] = No;
  pAt = (EM_ATD *)&pEm->At_no;
  pAt->pEm = pEm;
  pAt->At_w = pAt->At_d = Em30_seg_at_w[Parts_no];
  pAt->At_h = 800;
  pAt->Ofs_x = Parts_no == 8 ? 600 : 0;
  pAt->Ofs_z = 0;
  pAt->Ofs_y = 0;
  pAt->At_flg = 0;
  pAt->At_type = 2;
  Oba_add((OM_ATD *)pAt, EM30_FP(pTop)->At_no_save);
  pAt->pM = &pTop->pSin_parts_ptr[Parts_no].Workm;
  pEm->pHit_m = &pTop->pSin_parts_ptr[Parts_no].Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -1200;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 180;
  pEm->Hit_r = Parts_no == 8 ? 1400 : 800;
  pEm->unk140 = 0;
  EM30_FP(pEm)->Old_life = pEm->Max_life = pEm->Life = 30000;
  EM30_SEG_FP(pEm)->Parts_no = Parts_no;
  EM30_SEG_FP(pEm)->Head_em_no = Em_no_get(pTop);
  PART_EM_NO(&pTop->pSin_parts_ptr[Parts_no]) = Em_no_get(pEm);
  pEm->Status_flg |= ACT_HALF_BLAST;
}

void Em30_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  Em30_Move_type00(pEm, Kan, Seq);
}

void Em30_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em30_br[pEm->Routine_1])(pEm);
  (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em30_br00(ENEMY_WORK *pEm) {
  EM30_FP(pEm)->Touch_cnt = 0;
  pEm->Timer0 = 60;
  Em30_parts_hide(pEm);
  SET_ROUTINE(pEm, RT_MOVE, 3, 3, 0);
}

void Em30_mv_nop(ENEMY_WORK *pEm) {
}

void Em30_br01(ENEMY_WORK *pEm) {
  uchar Se[2] = {9, 6};

  if ((long)pEm->L_pl < 4500 && EM30_FP(pEm)->Shrink == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if ((long)pEm->L_pl < 4500 && EM30_FP(pEm)->Mv_alt == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if ((long)pEm->L_pl < 8000 && (long)pEm->L_pl > 7000 && (PL->Life > 80 || EM30_FP(pEm)->Mv_alt == 0)) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if ((long)pEm->L_pl < 5000) {
    if (PL->Life < 80 && !((Rnd() >> (Rnd() & 3)) & 3)) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      if (EM30_FP(pEm)->Mv_alt == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
    } else if (EM30_FP(pEm)->Mv_alt != 0) {
      SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    }
  }
  if ((PL->At_em_flg & 0x3FFF) || (long)pEm->L_pl < 1200) {
    EM30_FP(pEm)->Touch_cnt++;
    if (EM30_FP(pEm)->Spd > 1) {
      EM30_FP(pEm)->Spd -= 2;
    }
    if (EM30_FP(pEm)->Touch_cnt > 60) {
      EM30_FP(pEm)->Touch_cnt = 0;
      SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
    }
  } else {
    EM30_FP(pEm)->Touch_cnt = 0;
  }
  if (EM30_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
    EM30_FP(pEm)->Se_timer = 25;
  } else {
    EM30_FP(pEm)->Se_timer--;
  }
}

void Em30_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mv[4] = {0, 1, 2, 3};
  uchar Se[2] = {9, 6};

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x1F0000 + Mv[(EM30_FP(pEm)->Shrink << 1) + EM30_FP(pEm)->Mv_alt]);
    pEm->Routine_2 = 1;
    EM30_FP(pEm)->Spd = 40;
    EM30_FP(pEm)->Spd_lim = 80;
    EM30_FP(pEm)->Spd_add = 2;
    pEm->Spd_z = 0;
  case 1:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
    Joint_move(pEm, Kan, Seq, 0x80);
    pEm->Spd_x = EM30_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    EM30_FP(pEm)->Spd += EM30_FP(pEm)->Spd_add;
    if (EM30_FP(pEm)->Spd_add > 0 && EM30_FP(pEm)->Spd > EM30_FP(pEm)->Spd_lim) {
      EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
    }
    Em30_body_place(pEm);
  }
}

void Em30_br02(ENEMY_WORK *pEm) {
}

void Em30_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;
  uchar Mv[2] = {0xB, 0xA};
  uchar Se[2] = {9, 6};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    EM30_FP(pEm)->Shrink = Rnd() & 1;
    if (EM30_FP(pEm)->Mv_alt != 0 && EM30_FP(pEm)->Shrink != 0) {
      EM30_FP(pEm)->Shrink = 0;
    }
    SET_MOTION_W(pEm, 0x1F0000 + Mv[EM30_FP(pEm)->Shrink]);
    pEm->Routine_2 = 1;
  case 1:
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
    if (Joint_move(pEm, Kan, Seq, (EM30_FP(pEm)->Mv_alt << 16) | 0x80)) {
      EM30_FP(pEm)->Mv_alt ^= 1;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      if (EM30_FP(pEm)->Mv_alt != 0) {
        Snd_se_enem(4, pEm);
        Sv.vx = 850;
        Sv.vy = 660;
        Sv.vz = -420;
        Rot_vector(pEm->Cdir_y, &Sv, &Sv);
        pP = pEm->pSin_parts_ptr;
        pP += 8;
        Sv.vx += pP->Workm.t[0];
        Sv.vy += pP->Workm.t[1];
        Sv.vz += pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0, 0x39), ESP_MAG_DIR(0x1400, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
        Sv.vx = 850;
        Sv.vy = 670;
        Sv.vz = -440;
        Rot_vector(pEm->Cdir_y, &Sv, &Sv);
        pP = pEm->pSin_parts_ptr;
        pP += 8;
        Sv.vx += pP->Workm.t[0];
        Sv.vy += pP->Workm.t[1];
        Sv.vz += pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0, 0x39), ESP_MAG_DIR(0x1200, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
    }
    pEm->Spd_x = 5;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
  }
  if (EM30_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
    EM30_FP(pEm)->Se_timer = 25;
  } else {
    EM30_FP(pEm)->Se_timer--;
  }
}

void Em30_br03(ENEMY_WORK *pEm) {
}

void Em30_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  ulong i;
  ulong Flg;
  long D;
  uchar Se[2] = {9, 6};
  SVECTOR Sv;
  long Pos[7];

  switch (pEm->Routine_2) {
  case 0:
    EM30_FP(pEm)->Underground = 1;
    SET_MOTION(pEm, 4, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Spd_x = 10;
    pEm->Spd_z = 0;
    i = 17;
    pP = pEm->pSin_parts_ptr;
    do {
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP++;
    } while (--i != 0);
    EM30_FP(pEm)->Dust_parts_no = 8;
    if (G.System_flg & SYS_EASY) {
      EM30_FP(pEm)->Lunge_cnt = (Rnd() & 1) + 2;
    } else {
      EM30_FP(pEm)->Lunge_cnt = (Rnd() & 1) + (Rnd() & 1) + 3;
    }
    pEm->Timer2 = 0;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pP = &pEm->pSin_parts_ptr[4];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      pP = &pEm->pSin_parts_ptr[5];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      pP = &pEm->pSin_parts_ptr[6];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      pEm->Routine_2 = 2;
      pEm->Timer0 = 50;
      SET_MOTION(pEm, 0, 0, 0, 0);
      pEm->Pos_y += 5400;
      pEm->Spd_x = 150;
      pEm->Spd_z = 0;
      G.Status_flg &= ~STAT_QUAKE1;
      if (++pEm->Sce_free0 > 100) {
        pEm->Sce_free0 = 100;
      }
    }
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
    if (pEm->Move_cnt == 60) {
      Rumble_play(Em30_rumble_tbl, 4);
      G.Status_flg |= STAT_QUAKE1;
      pP = &pEm->pSin_parts_ptr[7];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[8];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 &= ~BE2_DRAW;
    }
    if (pEm->Move_cnt == 70) {
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 &= ~BE2_DRAW;
      pEm->Be_flg |= BE_NO_SHADOW;
      EM30_FP(pEm)->Dust_parts_no = 0;
    }
    if (pEm->Move_cnt == 77) {
      pP = &pEm->pSin_parts_ptr[1];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 1;
    }
    if (pEm->Move_cnt == 86) {
      pP = &pEm->pSin_parts_ptr[2];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 2;
      Snd_se_enem(10, pEm);
    }
    if (pEm->Move_cnt == 96) {
      pP = &pEm->pSin_parts_ptr[3];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 3;
    }
    if (pEm->Move_cnt == 40) {
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 150);
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 200);
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 250);
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 300);
      Snd_se_enem(7, pEm);
      Snd_se_enem(10, pEm);
    }
    if (pEm->Move_cnt > 40) {
      Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    }
    break;
  case 2:
    EM30_FP(pEm)->Near_cnt = 0;
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    Joint_move(pEm, Kan, Seq, 0x80);
    Add_speedXZ(pEm, 0);
    if (pEm->Timer0 == 0) {
      Flg = 0;
      if (Flg_ck(G.Room_flg, 4) && pEm->Pos_z < -15000) {
        Flg = 1;
      }
      if (EM30_FP(pEm)->Lunge_cnt) {
        EM30_FP(pEm)->Escape_no = 0;
        EM30_FP(pEm)->Under_cnt = 0;
        SET_ROUTINE(pEm, RT_MOVE, 7, 4, 0);
      } else if ((long)pEm->L_pl > 2500 && Flg == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 5, 0, 0, 0);
        EM30_FP(pEm)->Dust_parts_no = 8;
        pEm->Timer0 = 45;
      } else {
        if (EM30_FP(pEm)->Escape_no != 1 && EM30_FP(pEm)->Escape_no != 9) {
          if (pEm->Spd_x < 0) {
            if (pEm->Spd_x > -100) {
              pEm->Spd_x = -300;
            }
          } else if (pEm->Spd_x < 100) {
            pEm->Spd_x = 300;
          }
          D = (long)pEm->L_pl < 2500 ? 1 : ((long)pEm->L_pl > 6500 ? 2 : 0);
          if (((long)pEm->L_pl < 2500 || (long)pEm->L_pl > 6500) && D == EM30_FP(pEm)->Old_l_band) {
            if ((long)pEm->L_pl > 6500) {
              pEm->Spd_x += (Rnd() & 0x1F) - 15;
              if (EM30_FP(pEm)->Old_l_pl <= (long)pEm->L_pl) {
                pEm->Spd_x = -pEm->Spd_x;
              }
            }
            if ((long)pEm->L_pl < 2500) {
              pEm->Spd_x += (Rnd() & 0x1F) - 15;
              if (EM30_FP(pEm)->Old_l_pl >= (long)pEm->L_pl) {
                pEm->Spd_x = -pEm->Spd_x;
              }
            }
          }
          EM30_FP(pEm)->Old_l_pl = pEm->L_pl;
          EM30_FP(pEm)->Old_l_band = D;
        }
        pEm->Timer0 = (Rnd() + 30) & 0x1F;
      }
    } else {
      pEm->Timer0--;
    }
    Em30_body_place(pEm);
    if (EM30_FP(pEm)->Se_timer == 0) {
      Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
      EM30_FP(pEm)->Se_timer = 25;
    } else {
      EM30_FP(pEm)->Se_timer--;
    }
    break;
  case 3:
    if (pEm->Timer0 == 45) {
      Pos[0] = pEm->Pos_x;
      Pos[1] = 0;
      Pos[2] = pEm->Pos_z;
      Snd_se_stad(0x10210, (struct SND_POS *)Pos, 0, 0);
      G.Status_flg |= STAT_QUAKE2;
    }
    if (pEm->Timer0 == 42) {
      G.Status_flg &= ~STAT_QUAKE2;
    }
    if (pEm->Timer0 != 0) {
      if (pEm->Timer0 < 45 && pEm->Timer0 > 38) {
        Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
      } else if (pEm->Timer0 < 10) {
        Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
      }
      pEm->Timer0--;
      break;
    }
    pEm->Pos_y -= 5400;
    Joint_move(pEm, Kan, Seq, 0x80);
    Snd_se_enem(8, pEm);
    Snd_se_enem(10, pEm);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 150);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 200);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 250);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 300);
    pEm->Spd_x = 40;
    pEm->Timer0 = 0;
    pEm->Timer2 = 0;
    pEm->Routine_2++;
    Rumble_play(Em30_rumble_tbl, 3);
    G.Status_flg |= STAT_QUAKE1;
    break;
  case 4:
    if (pEm->Move_cnt < 10) {
      Em30_rock_set(pEm, 14);
    }
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM30_FP(pEm)->Underground = 0;
      EM30_FP(pEm)->Shrink = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      i = 17;
      pP = pEm->pSin_parts_ptr;
      do {
        pP->Be_flg2 &= ~BE2_FLOOR_CLIP;
        pP++;
      } while (--i != 0);
      G.Status_flg &= ~STAT_QUAKE1;
    }
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
    if (pEm->Move_cnt == 2) {
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 |= BE2_DRAW;
    }
    if (pEm->Move_cnt == 6) {
      pP = &pEm->pSin_parts_ptr[7];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[8];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
    }
    if (pEm->Move_cnt == 7) {
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 |= BE2_DRAW;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      EM30_FP(pEm)->Dust_parts_no = 0;
    }
    if (pEm->Move_cnt == 15) {
      pP = &pEm->pSin_parts_ptr[1];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 1;
    }
    if (pEm->Move_cnt == 34) {
      pP = &pEm->pSin_parts_ptr[2];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 2;
    }
    if (pEm->Move_cnt == 35) {
      Snd_se_enem(4, pEm);
    }
    if (pEm->Move_cnt == 50) {
      pP = &pEm->pSin_parts_ptr[3];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 3;
    }
    if (pEm->Move_cnt == 71) {
      pP = &pEm->pSin_parts_ptr[4];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      pP = &pEm->pSin_parts_ptr[5];
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 5;
    }
    if (pEm->Move_cnt == 40 || pEm->Move_cnt == 80) {
      Snd_se_enem(10, pEm);
    }
    if (pEm->Move_cnt == 99) {
      pP = &pEm->pSin_parts_ptr[6];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 6;
    }
    if (pEm->Move_cnt > 30) {
      Sv.vx = 600;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 1400;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sv, pPl) && pEm->Timer0 == 0) {
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        pEm->Timer0 = 1;
        pEm->Timer2 = 5;
      }
    }
    if (pEm->Timer2) {
      pPl->Spd_x = pEm->Timer2 * (Cdir_ck(pEm, pPl) ? 20 : -20);
      pPl->Spd_z = 0;
      Add_speedXZ(pPl, 0);
      pEm->Timer2--;
    }
    break;
  }
}

void Em30_dust_burst(ENEMY_WORK *pEm, long Parts_no, long Big) {
  SVECTOR Sv;
  long Lo;
  long Kind;
  long Hi;

  Sv.vx = (Rnd() & 0xFF) - 0x7F;
  Sv.vy = -(Big + (Rnd() & 0xFF));
  Sv.vz = (Rnd() & 0xFF) - 0x7F;
  Sv.vx <<= 3;
  Sv.vz <<= 3;
  Lo = (Rnd() & 0xFF) << 4;
  if (Big) {
    Kind = Rnd() & 0xF;
  } else {
    Kind = (Rnd() & 3) + (Rnd() & 1);
  }
  Hi = ((Rnd() & 3) + 2) * 0x500;
  Sv.vx += pEm->pSin_parts_ptr[Parts_no].Workm.t[0];
  Sv.vz += pEm->pSin_parts_ptr[Parts_no].Workm.t[2];
  if (Water_ck(Sv.vx, Sv.vz)) {
    Esp_call(ESP_BIT(0, 0, 0xE, ESP_SPLASH), ESP_MAG_DIR(Hi, Lo), (MATRIX *)&IDMATRIX, &Sv, 0);
  } else {
    Esp_call(ESP_BIT(0, 0, Kind, ESP_ROCK), ESP_MAG_DIR(Hi, Lo), (MATRIX *)&IDMATRIX, &Sv, 0);
    Esp_call(ESP_BIT(4, 0, 0x31, ESP_SMOKE), ESP_MAG_DIR(Hi, Lo), (MATRIX *)&IDMATRIX, &Sv, 0);
  }
}

void Em30_dust_set(ENEMY_WORK *pEm, long Parts_no, long Big) {
  SVECTOR Sv;
  long Lo;
  long Hi;

  Sv.vx = (Rnd() & 0xFF) - 0x7F;
  Sv.vy = -(Big + (Rnd() & 0xFF));
  Sv.vz = (Rnd() & 0xFF) - 0x7F;
  if (Big) {
    Sv.vx <<= 3;
    Sv.vz <<= 3;
    Hi = ((Rnd() & 3) + 2) * 0x500;
  } else {
    Sv.vx <<= 2;
    Sv.vz <<= 2;
    Hi = ((Rnd() & 3) + 2) * 0x300;
  }
  Lo = (Rnd() & 0xFF) << 4;
  Sv.vx += pEm->pSin_parts_ptr[Parts_no].Workm.t[0];
  Sv.vz += pEm->pSin_parts_ptr[Parts_no].Workm.t[2];
  Esp_call(ESP_BIT(4, 0, 0x31, ESP_SMOKE), ESP_MAG_DIR(Hi, Lo), (MATRIX *)&IDMATRIX, &Sv, 0);
}

void Em30_rock_set(ENEMY_WORK *pEm, long Parts_no) {
  SVECTOR Sv;

  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0, ESP_ROCK), ESP_MAG_DIR(0x1400, pEm->Cdir_y), &pEm->pSin_parts_ptr[Parts_no].Workm, &Sv, 0);
}

void Em30_parts_hide(ENEMY_WORK *pEm) {
  long i;
  PARTS_W *pParts;

  i = 0;
  do {
    if (i > 8 && (i & 1)) {
      i++;
    }
    pParts = &pEm->pSin_parts_ptr[i];
    pParts->Be_flg2 |= BE2_FLOOR_CLIP;
    i++;
  } while (i < 17);
}

void Em30_parts_out(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr;
  pP->Be_flg2 |= BE2_DRAW;
  pEm->Be_flg &= ~BE_NO_SHADOW;
  pP = &pEm->pSin_parts_ptr[1];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 1, 100);
    Em30_dust_set(pEm, 1, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
  pP = &pEm->pSin_parts_ptr[2];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 2, 100);
    Em30_dust_set(pEm, 2, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
  pP = &pEm->pSin_parts_ptr[3];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 3, 100);
    Em30_dust_set(pEm, 3, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
  pP = &pEm->pSin_parts_ptr[4];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 4, 100);
    Em30_dust_set(pEm, 4, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[5];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 5, 100);
    Em30_dust_set(pEm, 5, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[6];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 6, 100);
    Em30_dust_set(pEm, 6, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[7];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 7, 100);
    Em30_dust_set(pEm, 7, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[8];
  if (!(pP->Be_flg2 & BE2_DRAW)) {
    Em30_dust_set(pEm, 8, 100);
    Em30_dust_set(pEm, 8, 150);
  }
  pP->Be_flg2 |= BE2_DRAW;
  ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
  pP = &pEm->pSin_parts_ptr[10];
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[12];
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[14];
  pP->Be_flg2 |= BE2_DRAW;
  pP = &pEm->pSin_parts_ptr[16];
  pP->Be_flg2 |= BE2_DRAW;
}

void Em30_br04(ENEMY_WORK *pEm) {
}

void Em30_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  uchar Mv[2] = {0xC, 0xD};
  uchar Se[2] = {9, 6};
  SVECTOR Sv;
  PL_HIT Hit;
  long Add;
  long Ret;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x1F0000 + Mv[EM30_FP(pEm)->Mv_alt]);
    pEm->Routine_2 = 1;
    pEm->Timer1 = 0;
    pEm->Timer2 = 0;
    pEm->Spd_x = 100;
    pEm->Spd_z = 0;
    if (EM30_FP(pEm)->Mv_alt == 0) {
      EM30_FP(pEm)->Spd = 100;
      EM30_FP(pEm)->Spd_lim = 200;
      EM30_FP(pEm)->Spd_add = 10;
    }
  case 1:
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      if (EM30_FP(pEm)->Mv_alt == 1) {
        EM30_FP(pEm)->Mv_alt = 0;
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
    }
    if ((pEm->Move_cnt == 24 || pEm->Move_cnt == 42) && pEm->Timer1 == 0) {
      Snd_se_enem(0, pEm);
    }
    if ((Get_le16(pEm->pNow_seq) >> 10) & 1) {
      if (EM30_FP(pEm)->Mv_alt == 1) {
        Sv.vx = 2000;
        Sv.vy = 0;
        Sv.vz = 1400;
        Sv.pad = 1400;
      } else {
        Sv.vx = 1800;
        Sv.vy = 0;
        Sv.vz = 1400;
        Sv.pad = 1400;
      }
      Hit.pPos = &pEm->pSin_parts_ptr[8].Workm.t[0];
      Hit.pSize = (short *)&Sv;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = 0x85;
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    }
    if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
      Sv.vx = 400;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 800;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sv, pPl) &&
          pEm->Timer1 == 0) {
        Snd_se_enem(1, pEm);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl) + 2;
        pPl->Routine_2 = 0;
        pEm->Timer1 = 1;
        Ret = Pl_life_down(35, 0);
        if (Ret & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        pEm->Timer2 = 5;
      }
    }
    if (EM30_FP(pEm)->Mv_alt == 0) {
      if (pEm->Move_cnt == 12) {
        EM30_FP(pEm)->Spd_add = -20;
        EM30_FP(pEm)->Spd_lim = 100;
      }
      if (pEm->Move_cnt == 28) {
        if (pEm->Timer1) {
          EM30_FP(pEm)->Mv_alt = 0;
          SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        }
        EM30_FP(pEm)->Spd_add = 40;
        EM30_FP(pEm)->Spd_lim = 350;
      }
      if (pEm->Move_cnt > 28 && pEm->Timer1) {
        EM30_FP(pEm)->Spd_add = -50;
        EM30_FP(pEm)->Spd_lim = 50;
      }
      if (pEm->Move_cnt == 38 && pEm->Timer1 == 0) {
        EM30_FP(pEm)->Spd_add = -50;
        EM30_FP(pEm)->Spd_lim = 100;
      }
      pEm->Spd_x = EM30_FP(pEm)->Spd;
      EM30_FP(pEm)->Spd += EM30_FP(pEm)->Spd_add;
      if (EM30_FP(pEm)->Spd_add > 0) {
        if (EM30_FP(pEm)->Spd > EM30_FP(pEm)->Spd_lim) {
          EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
        }
      } else if (EM30_FP(pEm)->Spd < EM30_FP(pEm)->Spd_lim) {
        EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
      }
    }
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
    if (pEm->Timer2) {
      EM30_FP(pEm)->Spd = 10;
      EM30_FP(pEm)->Spd_add = 0;
      Sv.vx = Rnd() & 0x3F;
      Sv.vy = 150;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
      if (Cdir_ck(pEm, pPl)) {
        Add = 30;
      } else {
        Add = -30;
      }
      pPl->Spd_x = pEm->Timer2 * Add;
      pPl->Spd_z = 0;
      Add_speedXZ(pPl, 0);
      pEm->Timer2--;
    }
  }
  if (EM30_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
    EM30_FP(pEm)->Se_timer = 25;
  } else {
    EM30_FP(pEm)->Se_timer--;
  }
}

void Em30_br05(ENEMY_WORK *pEm) {
}

void Em30_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  PARTS_W *pP;
  ENEMY_WORK *pPl = PL;
  long Hi;
  SVECTOR Sv;

  pP = pP = pP = pP = pP = pP;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xE, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer1 = 0;
    pEm->Spd_x = 100;
    pEm->Spd_z = 0;
  case 1:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 4;
    }
    Sv.vx = 800;
    Sv.vy = 0;
    Sv.vz = 0;
    Sv.pad = 1000;
    if (Em_at_point_ck(&pEm->pSin_parts_ptr[8].Workm, &Sv, pPl) && pEm->Timer1 == 0) {
      pEm->Timer1 = 1;
    }
    if (pEm->Move_cnt == 42) {
      if (pEm->Timer1) {
        Snd_se_enem(1, pEm);
        pPl->Be_flg |= BE_GRAB;
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pEm->Be_flg |= BE_GRAB;
        pEm->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 8;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 1;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 2;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 3;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 4;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 5;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pP = pEm->pSin_parts_ptr + 6;
        PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
        pPl->Routine_0 = RT_EM_DIE;
        pPl->Routine_1 = 0;
        pPl->Routine_2 = 0;
        pPl->pEnemy_ptr = pEm;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        pPl->Neck_flg |= NECK_OFF;
        G.System_flg |= SYS_PL_DEAD;
        G.System_flg |= SYS_EM_KILL;
        Rumble_pulse(4, 0);
        Rumble_pulse(4, 27);
        Rumble_ramp(26, 228, 60, 0);
        Rumble_ramp(28, 220, 12, 27);
        Rumble_ramp(12, 184, 216, 61);
        Rumble_ramp(42, 216, 16, 73);
      } else {
        pEm->Routine_2++;
      }
    }
    if (pEm->Timer1) {
      pEm->Timer1++;
      if (pEm->Timer1 < 25) {
        Sv.vx = 700;
        Sv.vy = Rnd() - 128;
        Sv.vz = Rnd() - 128;
        Hi = ((Rnd() & 7) << 7) + 0x1400;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(Hi, pEm->Cdir_y), &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
      }
    }
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
    break;
  case 2:
    SET_MOTION(pEm, 0xF, 0, 0x1F, 0);
    pEm->Routine_2 = 3;
    pEm->Timer1 = 0;
    pEm->Spd_x = 100;
    pEm->Spd_z = 0;
  case 3:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM30_FP(pEm)->Mv_alt = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    Em30_body_place(pEm);
    break;
  case 4:
    Em30_body_place(pEm);
    break;
  }
}

void Em30_br06(ENEMY_WORK *pEm) {
}

void Em30_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  uchar Mv[2] = {9, 0xA};
  uchar Se[2] = {9, 6};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x1F0000 + Mv[EM30_FP(pEm)->Mv_alt]);
    pEm->Routine_2 = 1;
    pEm->Timer0 = EM30_FP(pEm)->Shrink;
    EM30_FP(pEm)->Spd = 40;
    EM30_FP(pEm)->Spd_lim = 0;
    EM30_FP(pEm)->Spd_add = -5;
    pEm->Spd_z = 0;
  case 1:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
    if (pEm->Move_cnt == 55) {
      EM30_FP(pEm)->Shrink ^= 1;
      if (EM30_FP(pEm)->Shrink != 0) {
        Snd_se_enem(4, pEm);
        Sv.vx = 850;
        Sv.vy = 660;
        Sv.vz = -420;
        Rot_vector(pEm->Cdir_y, &Sv, &Sv);
        pP = pEm->pSin_parts_ptr;
        pP += 8;
        Sv.vx += pP->Workm.t[0];
        Sv.vy += pP->Workm.t[1];
        Sv.vz += pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0, 0x39), ESP_MAG_DIR(0x1400, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
        Sv.vx = 850;
        Sv.vy = 670;
        Sv.vz = -440;
        Rot_vector(pEm->Cdir_y, &Sv, &Sv);
        pP = pEm->pSin_parts_ptr;
        pP += 8;
        Sv.vx += pP->Workm.t[0];
        Sv.vy += pP->Workm.t[1];
        Sv.vz += pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0, 0x39), ESP_MAG_DIR(0x1200, 0), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
    }
    if (pEm->Move_cnt > 55) {
      Em30_mouth_morph(pEm, 0x80, EM30_FP(pEm)->Shrink);
    }
    if (Joint_move(pEm, Kan, Seq, (pEm->Timer0 << 16) | 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
    pEm->Spd_x = EM30_FP(pEm)->Spd;
    Add_speedXZ(pEm, 0);
    EM30_FP(pEm)->Spd += EM30_FP(pEm)->Spd_add;
    if (EM30_FP(pEm)->Spd_add > 0) {
      if (EM30_FP(pEm)->Spd > EM30_FP(pEm)->Spd_lim) {
        EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
      }
      if (EM30_FP(pEm)->Se_timer == 0) {
        Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
        EM30_FP(pEm)->Se_timer = 25;
      } else {
        EM30_FP(pEm)->Se_timer--;
      }
    } else if (EM30_FP(pEm)->Spd < EM30_FP(pEm)->Spd_lim) {
      EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
    }
    Em30_body_place(pEm);
  }
}

void Em30_br07(ENEMY_WORK *pEm) {
  uchar Se[2] = {9, 6};

  if (pEm->Routine_2 == 4) {
    if (EM30_FP(pEm)->Se_timer == 0) {
      Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
      EM30_FP(pEm)->Se_timer = 25;
    } else {
      EM30_FP(pEm)->Se_timer--;
    }
  }
  if (EM30_FP(pEm)->Under_cnt < 500) {
    EM30_FP(pEm)->Under_cnt++;
  } else if (pEm->Routine_2 == 4) {
    SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
  }
}

void Em30_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long i;
  PL_HIT Hit;
  SVECTOR Sv;
  long Ret;
  long Flg;
  long D;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Timer0 = (Rnd() + 15) & 0xF;
    EM30_FP(pEm)->Old_l_pl = pEm->L_pl;
    EM30_FP(pEm)->Old_l_band = (long)pEm->L_pl < 4500 ? 1 : ((long)pEm->L_pl > 10000 ? 2 : 0);
    EM30_FP(pEm)->Near_cnt = 0;
    pEm->Routine_2++;
  case 1:
    if (pEm->Timer0 == 15) {
      G.Status_flg |= STAT_QUAKE2;
    }
    if (pEm->Timer0 == 5) {
      G.Status_flg &= ~STAT_QUAKE2;
    }
    if (pEm->Timer0 > 8) {
      Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    }
    if (pEm->Timer0 != 0) {
      pEm->Timer0--;
    }
    if (pEm->Timer0 == 0) {
      pEm->Routine_2++;
      pEm->Timer3 = 0;
    }
    break;
  case 2:
    SET_MOTION(pEm, 0x11, 0, 0x1F, 0);
    pEm->Routine_2++;
    pEm->Timer1 = 0;
    pEm->Timer2 = 0;
    pEm->Pos_y -= 5400;
    Snd_se_enem(8, pEm);
    Snd_se_enem(10, pEm);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 150);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 200);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 250);
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 300);
    for (i = 0; i < 17; i++) {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Be_flg &= ~PBE_KEEP_WORKM;
    }
    EM30_FP(pEm)->Dust_parts_no = 8;
    Rumble_play(Em30_rumble_tbl, 2);
  case 3:
    if (pEm->Move_cnt < 10) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
    }
    Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    if (pEm->Move_cnt == 0) {
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 |= BE2_DRAW;
    }
    if (pEm->Move_cnt == 4) {
      pP = &pEm->pSin_parts_ptr[7];
      pP->Be_flg2 |= BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[8];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
    }
    if (pEm->Move_cnt == 7) {
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 |= BE2_DRAW;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      EM30_FP(pEm)->Dust_parts_no = 0;
    }
    if (pEm->Move_cnt == 8) {
      Snd_se_enem(4, pEm);
    }
    if (pEm->Move_cnt == 11) {
      pP = &pEm->pSin_parts_ptr[1];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 1;
    }
    if (pEm->Move_cnt == 17) {
      pP = &pEm->pSin_parts_ptr[2];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 2;
    }
    if (pEm->Move_cnt == 30) {
      pP = &pEm->pSin_parts_ptr[3];
      pP->Be_flg2 |= BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] |= 0x80;
      EM30_FP(pEm)->Dust_parts_no = 3;
    }
    if (pEm->Move_cnt == 49) {
      pP = &pEm->pSin_parts_ptr[3];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 2;
    }
    if (pEm->Move_cnt == 51) {
      pP = &pEm->pSin_parts_ptr[2];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 1;
      Snd_se_enem(10, pEm);
    }
    if (pEm->Move_cnt == 54) {
      pP = &pEm->pSin_parts_ptr[1];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 0;
    }
    if (pEm->Move_cnt == 61) {
      pP = &pEm->pSin_parts_ptr[7];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[8];
      pP->Be_flg2 &= ~BE2_DRAW;
      ((uchar *)PART_EM(pP)->pKage_work)[0xE] &= ~0x80;
      EM30_FP(pEm)->Dust_parts_no = 8;
    }
    if (pEm->Move_cnt == 63) {
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 &= ~BE2_DRAW;
      pEm->Be_flg |= BE_NO_SHADOW;
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 &= ~BE2_DRAW;
      pEm->Pos_y += 5400;
      if (--EM30_FP(pEm)->Lunge_cnt) {
        SET_MOTION(pEm, 0, 0, 0, 0);
        EM30_FP(pEm)->Burst_flg = Rnd() & 3;
        pEm->Routine_2++;
      } else {
        EM30_FP(pEm)->Escape_no = 0;
        pEm->Timer0 = 90;
        SET_ROUTINE(pEm, RT_MOVE, 3, 2, 0);
        SET_MOTION(pEm, 0, 0, 0, 0);
        pEm->Spd_x = 150;
        pEm->Spd_z = 0;
        G.Status_flg &= ~STAT_QUAKE1;
      }
    }
    if (pEm->Move_cnt != 0 && pEm->Timer1 == 0) {
      if (pEm->Move_cnt < 7) {
        Sv.vx = 3000;
        Sv.vy = 0;
        Sv.vz = 1700;
        Sv.pad = 1500;
        Hit.pPos = &pEm->pSin_parts_ptr[8].Workm.t[0];
        Hit.pSize = (short *)&Sv;
        Hit.Dir = pEm->Cdir_y;
        Hit.Flg = 0x85;
        Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      } else if (pEm->Move_cnt < 18) {
        Sv.vx = 2000;
        Sv.vy = 0;
        Sv.vz = 1200;
        Sv.pad = 1400;
        Hit.pPos = &pEm->pSin_parts_ptr[8].Workm.t[0];
        Hit.pSize = (short *)&Sv;
        Hit.Dir = pEm->Cdir_y;
        Hit.Flg = 0x85;
        Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      }
    }
    if (pEm->Move_cnt > 7 && pEm->Move_cnt < 22) {
      Sv.vx = 1000;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 950;
      if (Em_at_point_ck(&pEm->pSin_parts_ptr[8].Workm, &Sv, pPl) && pPl->Damage_cnt == 0 && pEm->Timer1 == 0) {
        Snd_se_enem(1, pEm);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl) + 2;
        pPl->Routine_2 = 0;
        pEm->Timer1 = 1;
        Ret = Pl_life_down(50, 0);
        if (Ret & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        pEm->Timer2 = 5;
      }
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Timer2) {
      Sv.vx = Rnd() & 0x3F;
      Sv.vy = 150;
      Sv.vz = 0;
      if (pEm->Timer2 == 5) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
      }
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1800, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
      pPl->Spd_x = pEm->Timer2 * (Cdir_ck(pEm, pPl) ? 100 : -100);
      pPl->Spd_z = 0;
      Add_speedXZ(pPl, 0);
      pEm->Timer2--;
    }
    break;
  case 4:
    if ((long)pEm->L_pl > 8000 ||
        (pEm->Timer0 == 0 && EM30_FP(pEm)->Escape_no2 == 1 && (long)pEm->L_pl < 2000) ||
        (pEm->Timer0 == 0 && EM30_FP(pEm)->Escape_no2 == 9 && (long)pEm->L_pl < 2000)) {
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = -pEm->Spd_x;
      }
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    Joint_move(pEm, Kan, Seq, 0x80);
    Add_speedXZ(pEm, 0);
    if (pEm->Timer0 == 0) {
      Flg = 0;
      if (Flg_ck(G.Room_flg, 4)) {
        Flg = 1;
      }
      if ((long)pEm->L_pl < 5000 && (long)pEm->L_pl > 3450 && Flg == 0 && pPl->Damage_cnt == 0) {
        pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
        pEm->Routine_2 = 0;
      } else if (Flg_ck(G.Room_flg, 4)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        break;
      } else {
        if ((long)pEm->L_pl < 3450) {
          EM30_FP(pEm)->Near_cnt++;
        } else {
          EM30_FP(pEm)->Near_cnt = 0;
          EM30_FP(pEm)->Escape_no = 0;
        }
        if (EM30_FP(pEm)->Escape_no == 1 || EM30_FP(pEm)->Escape_no == 9) {
          if (pEm->Spd_x < 0) {
            pEm->Spd_x = -pEm->Spd_x;
          }
        } else {
          if (pEm->Spd_x < 0) {
            if (pEm->Spd_x > -100) {
              pEm->Spd_x = -300;
            }
          } else if (pEm->Spd_x < 100) {
            pEm->Spd_x = 300;
          }
          D = (long)pEm->L_pl < 3450 ? 1 : ((long)pEm->L_pl > 5000 ? 2 : 0);
        }
        if (EM30_FP(pEm)->Escape_no == 0) {
          if (((long)pEm->L_pl < 3450 || (long)pEm->L_pl > 5000) && D == EM30_FP(pEm)->Old_l_band) {
            if ((long)pEm->L_pl > 5000) {
              pEm->Spd_x += (Rnd() & 0x1F) - 15;
              if (EM30_FP(pEm)->Old_l_pl <= (long)pEm->L_pl) {
                pEm->Spd_x = -pEm->Spd_x;
              }
            }
            if ((long)pEm->L_pl < 3450) {
              pEm->Spd_x += (Rnd() & 0x1F) - 15;
              if (EM30_FP(pEm)->Old_l_pl >= (long)pEm->L_pl) {
                pEm->Spd_x = -pEm->Spd_x;
              }
            }
          }
          EM30_FP(pEm)->Old_l_pl = pEm->L_pl;
          EM30_FP(pEm)->Old_l_band = D;
        }
        if (Rnd() & 3) {
          pEm->Timer0 = (Rnd() + 30) & 0x1F;
        } else {
          pEm->Timer0 = (Rnd() + 10) & 0xF;
        }
        pEm->Timer3 = 30;
        EM30_FP(pEm)->Burst_flg = Rnd() & 3;
      }
    } else {
      pEm->Timer0--;
      if (pEm->Timer0 < 40 && pEm->Timer0 > 35) {
        if (EM30_FP(pEm)->Burst_flg) {
          Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
        }
        Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
        if (pEm->Timer0 == 39) {
          G.Status_flg |= STAT_QUAKE1;
        }
        if (pEm->Timer0 == 36) {
          G.Status_flg &= ~STAT_QUAKE1;
        }
      }
      if (pEm->Timer0 < 20 && pEm->Timer0 > 15) {
        if (EM30_FP(pEm)->Burst_flg) {
          Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
          Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
        }
        if (pEm->Timer0 == 19) {
          G.Status_flg |= STAT_QUAKE1;
        }
        if (pEm->Timer0 == 16) {
          G.Status_flg &= ~STAT_QUAKE1;
        }
      }
      if (pEm->Timer0 < 10) {
        if (EM30_FP(pEm)->Burst_flg) {
          Em30_dust_burst(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
          Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 0);
        }
        if (pEm->Timer0 == 9) {
          G.Status_flg |= STAT_QUAKE1;
        }
        if (pEm->Timer0 == 6) {
          G.Status_flg &= ~STAT_QUAKE1;
        }
      }
    }
    Em30_body_place(pEm);
    break;
  case 5:
    break;
  }
}

void Em30_br08(ENEMY_WORK *pEm) {
  uchar Se[2] = {9, 6};
  VECTOR V;
  ENEMY_WORK *pPl = PL;

  if (EM30_FP(pEm)->Se_timer == 0) {
    Snd_se_enem(Se[EM30_FP(pEm)->Underground], pEm);
    EM30_FP(pEm)->Se_timer = 25;
  } else {
    EM30_FP(pEm)->Se_timer--;
  }
  if (pEm->Routine_2 == 1) {
    if (EM30_FP(pEm)->Escape_no == 1) {
      V.vx = -19412;
      V.vz = -11400;
      if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
        V.vz = -8000;
      }
    } else {
      V.vx = -2155;
      V.vz = -11400;
      if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
        V.vz = -8000;
      }
    }
    if (SquareRoot0((V.vx - pEm->Pos_x) * (V.vx - pEm->Pos_x) + (V.vz - pEm->Pos_z) * (V.vz - pEm->Pos_z)) < 200) {
      pEm->Be_flg &= ~BE_NO_SCA;
      EM30_FP(pEm)->Lunge_cnt = 0;
      pEm->Timer0 = 0;
      SET_ROUTINE(pEm, RT_MOVE, 3, 2, 0);
      SET_MOTION(pEm, 0, 0, 0, 0);
      G.Status_flg &= ~STAT_QUAKE1;
    }
  }
}

void Em30_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR V;
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Be_flg |= BE_NO_SCA;
    pEm->Timer0 = 0;
    pEm->Routine_2++;
  case 1:
    if (EM30_FP(pEm)->Escape_no == 1) {
      V.vx = -19412;
      V.vz = -11400;
      if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
        V.vz = -8000;
      }
    } else {
      V.vx = -2155;
      V.vz = -11400;
      if (SquareRoot0((pPl->Pos_x - V.vx) * (pPl->Pos_x - V.vx) + (pPl->Pos_z - V.vz) * (pPl->Pos_z - V.vz)) < 2600) {
        V.vz = -8000;
      }
    }
    Goto00(pEm, V.vx, V.vz, 384);
    if (SquareRoot0((V.vx - pEm->Pos_x) * (V.vx - pEm->Pos_x) + (V.vz - pEm->Pos_z) * (V.vz - pEm->Pos_z)) < 900) {
      pEm->Spd_x = 50;
      pEm->Spd_z = 0;
    } else {
      pEm->Spd_x = 150;
      pEm->Spd_z = 0;
    }
    Joint_move(pEm, Kan, Seq, 0x80);
    Add_speedXZ(pEm, 0);
    if (++pEm->Timer0 == 3) {
      G.Status_flg |= STAT_QUAKE1;
    }
    if (pEm->Timer0 == 6) {
      G.Status_flg &= ~STAT_QUAKE1;
    }
    if (pEm->Timer0 == 20) {
      pEm->Timer0 = 0;
    }
  }
}

void Em30_body_place(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pQ;

  pP = pEm->pSin_parts_ptr;
  PART_ROT(pP) = pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 1;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 2;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 3;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 4;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 5;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr + 6;
  PART_ROT(pP) = PART_ROT(&pP[-1]) + pP->Cdir_z;
  pP = pEm->pSin_parts_ptr;
  pQ = pEm->pSin_parts_ptr + 1;
  Em30_part_place(pEm, pP, pQ, 0x1000);
  pP = pEm->pSin_parts_ptr + 1;
  pQ = pEm->pSin_parts_ptr + 2;
  Em30_part_place(pEm, pP, pQ, 0x1000);
  pP = pEm->pSin_parts_ptr + 2;
  pQ = pEm->pSin_parts_ptr + 3;
  Em30_part_place(pEm, pP, pQ, 0x1000);
  pP = pEm->pSin_parts_ptr + 3;
  pQ = pEm->pSin_parts_ptr + 4;
  Em30_part_place(pEm, pP, pQ, 0x1000);
  pP = pEm->pSin_parts_ptr + 4;
  pQ = pEm->pSin_parts_ptr + 5;
  Em30_part_place(pEm, pP, pQ, 0x1000);
  pP = pEm->pSin_parts_ptr + 5;
  pQ = pEm->pSin_parts_ptr + 6;
  Em30_part_place(pEm, pP, pQ, 0x1000);
}

void Em30_part_place(ENEMY_WORK *pEm, PARTS_W *pP, PARTS_W *pQ, short Scale) {
  VECTOR V;
  VECTOR W;
  SVECTOR Rot;
  long Dx;
  long Dz;

  pQ->Be_flg |= PBE_KEEP_WORKM;
  ApplyMatrixLV(&pP->Workm, (VECTOR *)&pQ->Pos_x, &V);
  V.vx = pP->Workm.t[0] + V.vx * Scale / 4096;
  V.vy = pP->Workm.t[1] + V.vy * Scale / 4096;
  V.vz = pP->Workm.t[2] + V.vz * Scale / 4096;
  W.vx = -800;
  W.vy = 0;
  W.vz = 0;
  ApplyMatrixLV(&pQ->Workm, &W, &W);
  W.vx = pQ->Workm.t[0] + W.vx;
  W.vy = pQ->Workm.t[1] + W.vy;
  W.vz = pQ->Workm.t[2] + W.vz;
  Dx = V.vx - W.vx;
  Dz = V.vz - W.vz;
  if (Dx) {
    Rot.vy = ANG_360 - (Dx < 0) * ANG_180 - catan((Dz << 12) / Dx);
  } else {
    Rot.vy = (Dz > 0) * ANG_180 + ANG_90;
  }
  Rot.vx = 0;
  Rot.vz = PART_ROT(pQ);
  RotMatrix(&Rot, &pQ->Workm);
  pQ->Workm.t[0] = V.vx;
  pQ->Workm.t[1] = V.vy;
  pQ->Workm.t[2] = V.vz;
}

ENEMY_WORK *Em30_alloc(ENEMY_WORK *pSrc) {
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

void Em30_body_swell(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long d;

  pParts = pEm->pSin_parts_ptr + 1;
  if (*(ushort *)&pEm->Routine_0 != Swap16(3 << 8 | RT_MOVE) || pEm->Routine_2 == 2) {
    d = EM30_FP(pEm)->Swell * pEm->Spd_x / 50;
    if (d < 0) {
      d = 0;
    }
    switch (EM30_FP(pEm)->Sa_step) {
    case 0:
      SA_RATE(&pParts[0], 0) += d;
      SA_RATE(&pParts[1], 0) += d;
      SA_RATE(&pParts[2], 0) += d;
      if (SA_RATE(&pParts[0], 0) > 0xC00) {
        SA_RATE(&pParts[0], 0) = 0xC00;
        SA_RATE(&pParts[1], 0) = 0xC00;
        SA_RATE(&pParts[2], 0) = 0xC00;
        EM30_FP(pEm)->Sa_step = 1;
      }
      break;
    case 1:
      SA_RATE(&pParts[0], 0) -= d;
      SA_RATE(&pParts[1], 0) -= d;
      SA_RATE(&pParts[2], 0) -= d;
      if (SA_RATE(&pParts[0], 0) < 0) {
        SA_RATE(&pParts[0], 0) = 0;
        SA_RATE(&pParts[1], 0) = 0;
        SA_RATE(&pParts[2], 0) = 0;
      }
      SA_RATE(&pParts[0], 1) += d;
      SA_RATE(&pParts[1], 1) += d;
      SA_RATE(&pParts[2], 1) += d;
      if (SA_RATE(&pParts[0], 1) > 0xC00) {
        SA_RATE(&pParts[0], 1) = 0xC00;
        SA_RATE(&pParts[1], 1) = 0xC00;
        SA_RATE(&pParts[2], 1) = 0xC00;
        EM30_FP(pEm)->Sa_step = 2;
      }
      break;
    case 2:
      SA_RATE(&pParts[0], 1) -= d;
      SA_RATE(&pParts[1], 1) -= d;
      SA_RATE(&pParts[2], 1) -= d;
      if (SA_RATE(&pParts[0], 1) < 0) {
        SA_RATE(&pParts[0], 1) = 0;
        SA_RATE(&pParts[1], 1) = 0;
        SA_RATE(&pParts[2], 1) = 0;
      }
      SA_RATE(&pParts[0], 2) += d;
      SA_RATE(&pParts[1], 2) += d;
      SA_RATE(&pParts[2], 2) += d;
      if (SA_RATE(&pParts[0], 2) > 0xC00) {
        SA_RATE(&pParts[0], 2) = 0xC00;
        SA_RATE(&pParts[1], 2) = 0xC00;
        SA_RATE(&pParts[2], 2) = 0xC00;
        EM30_FP(pEm)->Sa_step = 3;
      }
      break;
    case 3:
      SA_RATE(&pParts[0], 2) -= d;
      SA_RATE(&pParts[1], 2) -= d;
      SA_RATE(&pParts[2], 2) -= d;
      if (SA_RATE(&pParts[0], 2) < 0) {
        SA_RATE(&pParts[0], 2) = 0;
        SA_RATE(&pParts[1], 2) = 0;
        SA_RATE(&pParts[2], 2) = 0;
        EM30_FP(pEm)->Sa_step = 0;
      }
      break;
    }
    Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
    Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)(pParts + 1));
    Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)(pParts + 2));
  }
}

void Em30_mouth_morph(ENEMY_WORK *pEm, long Add, long Sub) {
  PARTS_W *pParts = &pEm->pSin_parts_ptr[8];

  if (Sub) {
    SA_RATE(pParts, 0) -= Add;
    if (SA_RATE(pParts, 0) < 0) {
      SA_RATE(pParts, 0) = 0;
    }
  } else {
    SA_RATE(pParts, 0) += Add;
    if (SA_RATE(pParts, 0) > 0x1000) {
      SA_RATE(pParts, 0) = 0x1000;
    }
  }
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pParts);
}

void Em30_escape_set(ENEMY_WORK *pEm) {
  uchar *pPl = G.Player;
  long Unk = 0;
  long L0 = 60000;
  long L1 = 60000;
  long Flg = 0;

  if ((pEm->Routine_1 == 7 || pEm->Routine_1 == 8 || (pEm->Routine_1 == 3 && pEm->Routine_2 == 2))
      && Flg_ck(G.Room_flg, 4)) {
    Flg = 1;
  }
  if ((Flg || EM30_FP(pEm)->Near_cnt > 10) && EM30_FP(pEm)->Escape_no != 1 && EM30_FP(pEm)->Escape_no != 9) {
    if (pEm->Pos_x < -10000) {
      EM30_FP(pEm)->Escape_no = 1;
    } else {
      EM30_FP(pEm)->Escape_no = 9;
    }
  }
}

void Em30_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_1 = 0;
  if (pEm->Damage_no == 30 && !(pEm->Damage_flg & DMGF_RANGE_MID)) {
    pEm->Routine_1 = 1;
  }
  (*Em30_dm[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
}

void Em30_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTop;
  long d;

  if (!(pEm->Type & EM30_TYPE_SEG)) {
    EM30_FP(pEm)->Hit_cnt++;
    if (EM30_FP(pEm)->Hit_cnt > 15 && EM30_FP(pEm)->Underground != 1) {
      EM30_FP(pEm)->Hit_cnt = 0;
      pEm->Damage_no = 0x20;
      pEm->Routine_1 = 0;
      if (pEm->Damage_no == 30 && !(pEm->Damage_flg & DMGF_RANGE_MID)) {
        pEm->Routine_1 = 1;
      }
      (*Em30_dm[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
      EM30_FP(pEm)->Shrink = 0;
    } else {
      if (pEm->Life < 0) {
        EM30_FP(pEm)->Old_life = pEm->Life = 0;
      }
      *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
      if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
        pEm->Damage_cnt--;
      }
      (*Em30_br[pEm->Routine_1])(pEm);
      (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
      Snd_se_enem(2, pEm);
    }
  } else {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if ((ulong)EM30_SEG_FP(pEm)->Parts_no == 8) {
      if (EM30_FP(pTop)->Shrink) {
        EM30_FP(pTop)->Hit_cnt += 5;
        if (pTop->Damage_cnt == 0) {
          d = EM30_FP(pEm)->Old_life - pEm->Life;
          pTop->Damage_cnt = pEm->Damage_cnt;
          pTop->Life -= d;
        }
      } else if (pTop->Damage_cnt == 0) {
        d = EM30_FP(pEm)->Old_life - pEm->Life;
        pTop->Damage_cnt = pEm->Damage_cnt;
        pTop->Life -= d;
      }
    } else if (pTop->Damage_cnt == 0) {
      d = EM30_FP(pEm)->Old_life - pEm->Life;
      d *= 2;
      d /= 3;
      pTop->Damage_cnt = pEm->Damage_cnt;
      pTop->Life -= d;
    }
    if (pTop->Life < 0) {
      if (pTop->Routine_0 == RT_MOVE && EM30_FP(pTop)->Underground != 1) {
        pTop->Damage_no = pEm->Damage_no;
        SET_ROUTINE(pTop, RT_DIE, 0, 0, 0);
      } else {
        EM30_FP(pTop)->Old_life = pTop->Life = 0;
      }
    }
    EM30_FP(pTop)->Hit_cnt++;
    Snd_se_enem(2, pTop);
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  }
  if (pEm->Damage_no == 5) {
    pEm->Spray_no = 1;
    EM30_FP(pEm)->Old_life = pEm->Life;
  } else {
    Em30_set_blood(pEm);
  }
}

void Em30_dm3e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mv[4] = {0x12, 0x13, 0x14, 0x15};
  uchar Se[2] = {7, 8};
  ENEMY_WORK *pTop;

  if (pEm->Type & EM30_TYPE_SEG) {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    pTop->Damage_no = pEm->Damage_no;
    if (pTop->Routine_0 == RT_MOVE) {
      pTop->Tmp_routine = *(ulong *)&pTop->Routine_0;
    }
    *(ulong *)&pTop->Routine_0 = *(ulong *)&pEm->Routine_0;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em30_set_blood(pEm);
  } else {
    switch (pEm->Routine_2) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      SET_MOTION_W(pEm, 0x1F0000 + Mv[(EM30_FP(pEm)->Mv_alt << 1) + EM30_FP(pEm)->Shrink]);
      Em30_set_blood(pEm);
      EM30_FP(pEm)->Spd = 40;
      EM30_FP(pEm)->Spd_lim = 80;
      EM30_FP(pEm)->Spd_add = 5;
      pEm->Spd_z = 0;
      Snd_se_enem(3, pEm);
      Em30_parts_out(pEm);
      pEm->Routine_2++;
    case 1:
      if (pEm->Move_cnt == 3 || pEm->Move_cnt == 9) {
        Em30_set_blood(pEm);
      }
      Em30_parts_out(pEm);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
      }
      pEm->Spd_x = EM30_FP(pEm)->Spd;
      Add_speedXZ(pEm, 0);
      EM30_FP(pEm)->Spd += EM30_FP(pEm)->Spd_add;
      if (EM30_FP(pEm)->Spd_add > 0) {
        if (EM30_FP(pEm)->Spd > EM30_FP(pEm)->Spd_lim) {
          EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
          EM30_FP(pEm)->Spd_add = -8;
          EM30_FP(pEm)->Spd_lim = 40;
        }
      } else if (EM30_FP(pEm)->Spd < EM30_FP(pEm)->Spd_lim) {
        EM30_FP(pEm)->Spd = EM30_FP(pEm)->Spd_lim;
        EM30_FP(pEm)->Spd_add = 5;
        EM30_FP(pEm)->Spd_lim = 80;
      }
      Em30_body_place(pEm);
    }
  }
}

void Em30_dm3a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTop;

  if (pEm->Type & EM30_TYPE_SEG) {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (!Flg_ck(G.Room_flg, 0) && EM30_FP(pTop)->Underground != 1) {
      pTop->Damage_no = pEm->Damage_no;
      pTop->Damage_flg = pEm->Damage_flg;
      pTop->Damage_cnt = 10;
      pTop->Tmp_routine = *(ulong *)&pTop->Routine_0;
      *(ulong *)&pTop->Routine_0 = *(ulong *)&pEm->Routine_0;
      Em30_shock_set(pEm);
      Flg_on(G.Room_flg, 0);
      G.Room_enemy_flg = ROOM_EM30_SEG_SHOCK;
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Damage_cnt = 10;
  } else if (EM30_FP(pEm)->Underground == 1) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em30_br[pEm->Routine_1])(pEm);
    (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else if (EM30_FP(pEm)->Shocked == 1) {
    Em30_dm3b(pEm, Kan, Seq);
  } else {
    pEm->Damage_cnt = 10;
    pEm->Life /= 3;
    EM30_FP(pEm)->Shocked = 1;
    Em30_shock_set(pEm);
    if (G.Room_enemy_flg) {
      G.Room_enemy_flg = 0;
    } else {
      Flg_on(G.Room_flg, 0);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em30_br[pEm->Routine_1])(pEm);
    (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em30_dm3b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTop;

  if (pEm->Type & EM30_TYPE_SEG) {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (!Flg_ck(G.Room_flg, 0) && EM30_FP(pTop)->Underground != 1) {
      pTop->Damage_no = pEm->Damage_no;
      pTop->Damage_flg = pEm->Damage_flg;
      pTop->Tmp_routine = *(ulong *)&pTop->Routine_0;
      *(ulong *)&pTop->Routine_0 = *(ulong *)&pEm->Routine_0;
      Em30_shock_set(pEm);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Damage_cnt = 10;
  } else if (EM30_FP(pEm)->Underground == 1) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em30_br[pEm->Routine_1])(pEm);
    (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else {
    pEm->Life = -1;
    Flg_on(G.Room_flg, 0);
    if (EM30_FP(pEm)->Shock_cnt == 0) {
      Em30_shock_set(pEm);
    }
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em30_br[pEm->Routine_1])(pEm);
    (*Em30_mv[pEm->Routine_1])(pEm, Kan, Seq);
    SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
  }
}

void Em30_set_blood(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  long Cnt;
  ENEMY_WORK *pTop;
  long Hi;
  long Dm;

  Cnt = 2;
  Dm = EM30_FP(pEm)->Old_life - pEm->Life;
  EM30_FP(pEm)->Old_life = pEm->Life;
  if (Dm > 20) {
    Cnt += 2;
  }
  if (Dm > 50) {
    Cnt += 2;
  }
  if (Dm > 100) {
    Cnt += 2;
  }
  if (pEm->Type & EM30_TYPE_SEG) {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = (Rnd() & 0xFF) - 0x7F;
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      Hi = (Rnd() & 3) * 0x300 + 0x1200;
      Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(Hi, pTop->Cdir_y),
                  &pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm, &Sv, 0);
    }
  } else {
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = (Rnd() & 0xFF) - 0x7F;
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      Hi = (Rnd() & 3) * 0x300 + 0x1200;
      Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(Hi, pEm->Cdir_y), &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
    }
  }
}

void Em30_sink_blood(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  VECTOR Pos;
  ENEMY_WORK *pTop;
  long Hi;
  long Cnt;

  Cnt = 3;
  if (pEm->Type & EM30_TYPE_SEG) {
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = -(Rnd() & 0xFF);
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      Hi = (Rnd() & 3) * 0x300 + 0x1000;
      Sv.vx += pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm.t[0];
      Sv.vz += pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm.t[2];
      if (Rnd() & 1) {
        Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(Hi, pTop->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      } else {
        Esp_call(ESP_BIT(7, 0, 1, ESP_BLOOD), ESP_MAG_DIR(Hi, pTop->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
    }
    Pos.vx = Sv.vx;
    Pos.vy = Sv.vy;
    Pos.vz = Sv.vz;
    Snd_se_stad(0x1020F, (struct SND_POS *)&Pos, 0, 0);
  } else {
    while (Cnt--) {
      Sv.vx = (Rnd() & 0xFF) - 0x7F;
      Sv.vy = -(Rnd() & 0xFF) - 0x7F;
      Sv.vz = (Rnd() & 0xFF) - 0x7F;
      Sv.vx <<= 2;
      Sv.vy <<= 2;
      Sv.vz <<= 2;
      Hi = (Rnd() & 3) * 0x300 + 0x1000;
      Sv.vx += pEm->pSin_parts_ptr[8].Workm.t[0];
      Sv.vz += pEm->pSin_parts_ptr[8].Workm.t[2];
      if (Rnd() & 1) {
        Esp_call(ESP_BIT(7, 0, 7, ESP_BLOOD), ESP_MAG_DIR(Hi, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      } else {
        Esp_call(ESP_BIT(7, 0, 1, ESP_BLOOD), ESP_MAG_DIR(Hi, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
    }
    Pos.vx = Sv.vx;
    Pos.vy = Sv.vy;
    Pos.vz = Sv.vz;
    Snd_se_stad(0x1020F, (struct SND_POS *)&Pos, 0, 0);
  }
}

void Em30_puff_set(ENEMY_WORK *pEm) {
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
    Esp_call(0x7001900, ESP_MAG_DIR(0x1280 - pEm->Spray_cnt * 70 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 1 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 1 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1300 - pEm->Spray_cnt * 70 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + (Step.vx << 1);
    Sv.vz = pP->Workm.t[2] + Base.vz + (Step.vz << 1);
    Esp_call(0x7001900, ESP_MAG_DIR(0x1380 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 3 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 3 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1400 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + (Step.vx << 2);
    Sv.vz = pP->Workm.t[2] + Base.vz + (Step.vz << 2);
    Esp_call(0x7001900, ESP_MAG_DIR(0x1480 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 5 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 5 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1500 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 6;
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 6;
    Esp_call(0x7001900, ESP_MAG_DIR(0x1580 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    pEm->Spray_cnt++;
    Sv.vx = pP->Workm.t[0] + Base.vx + Step.vx * 7 + 128 - Rnd();
    Sv.vz = pP->Workm.t[2] + Base.vz + Step.vz * 7 + 128 - Rnd();
    Esp_call(0x7001900, ESP_MAG_DIR(0x1600 - pEm->Spray_cnt * 128 - Rnd(), 0), (MATRIX *)&IDMATRIX, &Sv, 0);
    if (pEm->Spray_cnt++ > 16) {
      pEm->Spray_no = 0;
    }
  }
}

void Em30_shock_set(ENEMY_WORK *pEm) {
  long Back;
  long Fore;
  ENEMY_WORK *pTop;
  long Val = 10;
  PARTS_W *pP;

  if (pEm->Type & EM30_TYPE_SEG) {
    Back = EM30_SEG_FP(pEm)->Parts_no;
    Fore = Back;
    pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
    if (Back > 6) {
      Back = 6;
    }
  } else {
    Back = 0;
    Fore = Back;
    pTop = pEm;
  }
  while (Fore < 7 || Back >= 0) {
    if (Fore < 7 && Fore != 0) {
      pP = &pTop->pSin_parts_ptr[Fore];
      EM30_FP(PART_EM(pP))->Shock_cnt = Val;
    }
    if (Fore == 0) {
      EM30_FP(pTop)->Shock_cnt = Val;
    }
    if (Back > 0) {
      pP = &pTop->pSin_parts_ptr[Back];
      EM30_FP(PART_EM(pP))->Shock_cnt = Val;
    }
    if (Back == 0) {
      EM30_FP(pTop)->Shock_cnt = Val;
    }
    Fore++;
    Back--;
    Val += 3;
  }
}

void Em30_shock_spark(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  VECTOR Pos;
  ENEMY_WORK *pTop;
  long Cnt;

  Cnt = 1;
  if (EM30_FP(pEm)->Shock_cnt) {
    EM30_FP(pEm)->Shock_cnt--;
    if (EM30_FP(pEm)->Shock_cnt == 1 || EM30_FP(pEm)->Shock_cnt == 3 || EM30_FP(pEm)->Shock_cnt == 8) {
      if (EM30_FP(pEm)->Shock_cnt == 8) {
        if (pEm->Type & EM30_TYPE_SEG) {
          pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
          Pos.vx = pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm.t[0];
          Pos.vy = pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm.t[1];
          Pos.vz = pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm.t[2];
        } else {
          Pos.vx = pEm->pSin_parts_ptr[8].Workm.t[0];
          Pos.vy = pEm->pSin_parts_ptr[8].Workm.t[1];
          Pos.vz = pEm->pSin_parts_ptr[8].Workm.t[2];
        }
        if (Rnd() & 3) {
          Snd_se_stad(0x1020C, (struct SND_POS *)&Pos, 0, 0);
        } else {
          Snd_se_stad(0x1020D, (struct SND_POS *)&Pos, 0, 0);
        }
      }
      while (Cnt--) {
        Sv.vx = (Rnd() & 0xFF) - 0x7F;
        Sv.vy = (Rnd() & 0xFF) - 0x7F;
        Sv.vz = (Rnd() & 0xFF) - 0x7F;
        Sv.vx <<= 2;
        Sv.vy <<= 2;
        Sv.vz <<= 2;
        if (pEm->Type & EM30_TYPE_SEG) {
          pTop = G.pEnemy[EM30_SEG_FP(pEm)->Head_em_no];
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x4000, pTop->Cdir_y),
                      &pTop->pSin_parts_ptr[EM30_SEG_FP(pEm)->Parts_no].Workm, &Sv, 0);
        } else {
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x4000, pEm->Cdir_y), &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[12].Workm, &Sv, 0);
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[14].Workm, &Sv, 0);
          Esp_call(ESP_BIT(0, 0, 0, ESP_ELECTRIC), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &pEm->pSin_parts_ptr[16].Workm, &Sv, 0);
        }
      }
    }
  }
}

void Em30_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM30_FP(pEm)->Underground == 1) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Life = 1;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    Em30_br[pEm->Routine_1](pEm);
    Em30_mv[pEm->Routine_1](pEm, Kan, Seq);
  } else {
    Em30_die[pEm->Damage_no - 1](pEm, Kan, Seq);
  }
}

void Em30_dm40(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  char Tbl[32] = {0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0};
  SVECTOR Sv;
  PARTS_W *pP;
  long D;
  long i;
  KAGE_WORK *pK;
  ENEMY_WORK *pE;
  long Add;

  pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP;
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2++;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_enem(5, pEm);
    SET_MOTION_W(pEm, 0x1F0017);
    Em30_parts_out(pEm);
    i = 17;
    pP = pEm->pSin_parts_ptr;
    do {
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP++;
    } while (--i != 0);
    pEm->Neck_flg |= NECK_OFF;
    pEm->Life = -1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[1];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[2];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[3];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[4];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[5];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[6];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    EM30_FP(pEm)->Pl_type = pPl->Type;
    if (Tbl[EM30_FP(pEm)->Pl_type]) {
      pP = &pEm->pSin_parts_ptr[8];
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP = &pEm->pSin_parts_ptr[10];
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP = &pEm->pSin_parts_ptr[12];
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP = &pEm->pSin_parts_ptr[14];
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP = &pEm->pSin_parts_ptr[17];
      pP->Be_flg2 |= (BE2_DRAW | BE2_COLOR_CH | BE2_FLOOR_CLIP);
      COLOR_CH_FP(pP)->Color1 = 0x20;
      COLOR_CH_FP(pP)->Color2 = 0x101030;
    }
    G.Status_flg &= ~STAT_QUAKE1;
    G.Status_flg &= ~STAT_QUAKE2;
    pP = pEm->pSin_parts_ptr;
    Sv.vx = 2500;
    Sv.vy = 0;
    Sv.vz = -700;
    Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, 2360), &pP->Workm, &Sv, 0);
    Sv.vz = 700;
    Esp_call(0x7001500, ESP_MAG_DIR(0x3200, 1360), &pP->Workm, &Sv, 0);
    Sv.vy = 700;
    Sv.vz = 0;
    Esp_call(0x7001500, ESP_MAG_DIR(0x2000, ANG_180), &pP->Workm, &Sv, 0);
    Sv.vy = -700;
    Esp_call(0x7001500, ESP_MAG_DIR(0x1800, ANG_180), &pP->Workm, &Sv, 0);
    Sv.vy = 0;
    Esp_call(0x7001500, ESP_MAG_DIR(0x2200, ANG_180), &pP->Workm, &Sv, 0);
    Sv.vy = 0;
    Sv.vz = -600;
    Esp_call(0x7000000, ESP_MAG_DIR(0x3400, 2360), &pP->Workm, &Sv, 0);
    Sv.vz = 550;
    Esp_call(0x7000000, ESP_MAG_DIR(0x2500, 1360), &pP->Workm, &Sv, 0);
    Sv.vy = 750;
    Sv.vz = 0;
    Esp_call(0x7000000, ESP_MAG_DIR(0x1800, ANG_180), &pP->Workm, &Sv, 0);
    Sv.vy = -700;
    Esp_call(0x7000000, ESP_MAG_DIR(0x4200, ANG_180), &pP->Workm, &Sv, 0);
    pEm->Timer0 = 0;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    Rumble_play(Em30_rumble_tbl, 9);
  case 1:
    D = pEm->Cdir_y + (pEm->Move_cnt % 7 - 3) * 256;
    if (pEm->Move_cnt < 50 && Tbl[EM30_FP(pEm)->Pl_type]) {
      if (pEm->Move_cnt < 32) {
        pP = &pEm->pSin_parts_ptr[8];
        pP->Poly_rgb -= 0x40202;
        pP = &pEm->pSin_parts_ptr[10];
        pP->Poly_rgb -= 0x40202;
        pP = &pEm->pSin_parts_ptr[12];
        pP->Poly_rgb -= 0x40202;
        pP = &pEm->pSin_parts_ptr[14];
        pP->Poly_rgb -= 0x40202;
        pP = &pEm->pSin_parts_ptr[16];
        pP->Poly_rgb -= 0x40202;
      }
      if (pEm->Move_cnt == 33) {
        pP = &pEm->pSin_parts_ptr[8];
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D), &pP->Workm, &Sv, 0);
        pP->Be_flg2 &= ~BE2_DRAW;
        pP = &pEm->pSin_parts_ptr[10];
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D), &pP->Workm, &Sv, 0);
        pP->Be_flg2 &= ~BE2_DRAW;
        pP = &pEm->pSin_parts_ptr[12];
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D), &pP->Workm, &Sv, 0);
        pP->Be_flg2 &= ~BE2_DRAW;
        pP = &pEm->pSin_parts_ptr[14];
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D), &pP->Workm, &Sv, 0);
        pP->Be_flg2 &= ~BE2_DRAW;
        pP = &pEm->pSin_parts_ptr[16];
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D), &pP->Workm, &Sv, 0);
        pP->Be_flg2 &= ~BE2_DRAW;
      }
      if (pEm->Move_cnt % 4 == 0) {
        pP = pEm->pSin_parts_ptr;
        Sv.vx = 2500;
        Sv.vy = 0;
        Sv.vz = -700;
        Esp_call(0x7001500, ESP_MAG_DIR(0x2E00, D + 2360), &pP->Workm, &Sv, 0);
        Sv.vz = 700;
        Esp_call(0x7001500, ESP_MAG_DIR(0x3200, D + 1360), &pP->Workm, &Sv, 0);
        Sv.vy = 700;
        Sv.vz = 0;
        Esp_call(0x7001500, ESP_MAG_DIR(0x2000, D + ANG_180), &pP->Workm, &Sv, 0);
        Sv.vy = -700;
        Esp_call(0x7001500, ESP_MAG_DIR(0x1800, D + ANG_180), &pP->Workm, &Sv, 0);
        Sv.vy = 0;
        Esp_call(0x7001500, ESP_MAG_DIR(0x2200, D + ANG_180), &pP->Workm, &Sv, 0);
        Sv.vy = 0;
        Sv.vz = -600;
        Esp_call(0x7000000, ESP_MAG_DIR(0x1400, D + 2360), &pP->Workm, &Sv, 0);
        Sv.vz = 550;
        Esp_call(0x7000000, ESP_MAG_DIR(0x2500, D + 1360), &pP->Workm, &Sv, 0);
        Sv.vy = 750;
        Sv.vz = 0;
        Esp_call(0x7000000, ESP_MAG_DIR(0x1800, D + ANG_180), &pP->Workm, &Sv, 0);
        Sv.vy = -700;
        Esp_call(0x7000000, ESP_MAG_DIR(0x3200, D + ANG_180), &pP->Workm, &Sv, 0);
      }
    } else if (pEm->Move_cnt % 8 == 0) {
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 2500;
      Sv.vy = 0;
      Sv.vz = -700;
      Esp_call(0x7001500, ESP_MAG_DIR(0x2400, D + 2360), &pP->Workm, &Sv, 0);
      Sv.vz = 700;
      Esp_call(0x7001500, ESP_MAG_DIR(0x2200, D + 1360), &pP->Workm, &Sv, 0);
      Sv.vy = 700;
      Sv.vz = 0;
      Esp_call(0x7001500, ESP_MAG_DIR(0x1800, D + ANG_180), &pP->Workm, &Sv, 0);
      Sv.vy = -700;
      Esp_call(0x7001500, ESP_MAG_DIR(0x1200, D + ANG_180), &pP->Workm, &Sv, 0);
      Sv.vy = 0;
      Esp_call(0x7001500, ESP_MAG_DIR(0x1E00, D + ANG_180), &pP->Workm, &Sv, 0);
    }
    Sv.vx = 500;
    if (pEm->Move_cnt == 30) {
      pP = pEm->pSin_parts_ptr;
      Sv.vy = 300;
      Sv.vz = -700;
      Esp_call(0x1403, ESP_MAG_DIR(0x2000, D + 2360), &pP->Workm, &Sv, 0);
    }
    if (pEm->Move_cnt == 45) {
      pP = &pEm->pSin_parts_ptr[3];
      Sv.vy = 200;
      Sv.vz = -700;
      Esp_call(0x1403, ESP_MAG_DIR(0x1E00, D + 2360), &pP->Workm, &Sv, 0);
    }
    if (pEm->Move_cnt == 60) {
      pP = &pEm->pSin_parts_ptr[1];
      Sv.vy = 0;
      Sv.vz = -100;
      Esp_call(0x1403, ESP_MAG_DIR(0x2000, D + 2360), &pP->Workm, &Sv, 0);
    }
    if (pEm->Move_cnt == 75) {
      pP = &pEm->pSin_parts_ptr[4];
      Sv.vy = 0;
      Sv.vz = -400;
      Esp_call(0x1403, ESP_MAG_DIR(0x1800, D + 2360), &pP->Workm, &Sv, 0);
    }
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x80);
    Em30_body_place(pEm);
    break;
  case 2:
    Em_dead_flg_on(pEm);
    i = 0;
    do {
      if (i == 7) {
        i++;
      }
      if (i == 0) {
        pK = (KAGE_WORK *)pEm->pKage_work;
      } else {
        pP = &pEm->pSin_parts_ptr[i];
        pK = (KAGE_WORK *)PART_EM(pP)->pKage_work;
      }
      pK->Prim[0].Code &= Swap32(0xFF000000);
      pK->Prim[0].Code |= Swap32(0xBF3030);
      pK->Prim[1].Code &= Swap32(0xFF000000);
      pK->Prim[1].Code |= Swap32(0xBF3030);
    } while (++i < 9);
    pEm->Timer0 = 20;
    pEm->Routine_2++;
    break;
  case 3:
    if (--pEm->Timer0 != 0) {
      i = 0;
      do {
        if (i == 7) {
          i++;
        }
        if (i == 0) {
          pK = (KAGE_WORK *)pEm->pKage_work;
        } else {
          pP = &pEm->pSin_parts_ptr[i];
          pK = (KAGE_WORK *)PART_EM(pP)->pKage_work;
        }
        pK->Half_x++;
        pK->Half_z++;
      } while (++i < 9);
    } else {
      pEm->Routine_2++;
    }
    break;
  case 4:
    break;
  }
  if (pEm->Pos_y < 1200 && pEm->Pos_y > 1100) {
    i = 0;
    do {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Poly_rgb -= 0x201;
    } while (++i < 18);
    if (pEm->Pos_y & 2) {
      i = 0;
      do {
        pP = &pEm->pSin_parts_ptr[i];
        pP->Poly_rgb -= 0x10000;
      } while (++i < 18);
    }
  }
  if (pEm->Pos_y > 1100 && pEm->At_no) {
    pEm->At_no = 0;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[1];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[2];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[3];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[4];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[5];
    PART_EM(pP)->At_no = 0;
    pP = &pEm->pSin_parts_ptr[6];
    PART_EM(pP)->At_no = 0;
  }
  if (pEm->Pos_y < 1400) {
    if (pEm->Pos_y < 1000) {
      Add = 6;
    } else {
      Add = 2;
    }
    pEm->Pos_y += Add;
    pP = &pEm->pSin_parts_ptr[8];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[1];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[2];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[3];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[4];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[5];
    pP->Workm.t[1] += 2;
    pP = &pEm->pSin_parts_ptr[6];
    pP->Workm.t[1] += 2;
    pE = G.pEnemy[(Rnd() & 7) + 2];
    if (++pEm->Timer2 == 8) {
      pEm->Timer2 = 0;
      if ((pE->Be_flg & BE_ACTIVE) && pE->Id == EM_MIMIZU) {
        Em30_sink_blood(pE);
      }
    }
  } else if (pEm->Timer3 == 0) {
    pEm->Timer3 = 1;
    Esp_kill(0x1403, 0);
    D = pEm->Cdir_y + (pEm->Move_cnt % 7 - 3) * 256;
    Sv.vx = 500;
    pP = pEm->pSin_parts_ptr;
    Sv.vy = 300;
    Sv.vz = -700;
    Esp_call(0x1C03, ESP_MAG_DIR(0x2000, D + 2360), &pP->Workm, &Sv, 0);
    pP = &pEm->pSin_parts_ptr[3];
    Sv.vy = 200;
    Sv.vz = -700;
    Esp_call(0x1C03, ESP_MAG_DIR(0x1E00, D + 2360), &pP->Workm, &Sv, 0);
    pP = &pEm->pSin_parts_ptr[1];
    Sv.vy = 0;
    Sv.vz = -100;
    Esp_call(0x1C03, ESP_MAG_DIR(0x2000, D + 2360), &pP->Workm, &Sv, 0);
    pP = &pEm->pSin_parts_ptr[4];
    Sv.vy = 0;
    Sv.vz = -400;
    Esp_call(0x1C03, ESP_MAG_DIR(0x1800, D + 2360), &pP->Workm, &Sv, 0);
  }
  if (EM30_FP(pEm)->Swell != 0) {
    EM30_FP(pEm)->Swell -= 4;
  }
}

static inline void Em30_smoke(ENEMY_WORK *pEm, long Parts_no, ulong Id) {
  SVECTOR Sv;
  short Mag;

  Sv.vx = (Rnd() & 0xFF) - 0x7F;
  Sv.vz = (Rnd() & 0xFF) - 0x7F;
  Sv.vy = -50;
  Sv.vx += pEm->pSin_parts_ptr[Parts_no].Workm.t[0];
  Sv.vz += pEm->pSin_parts_ptr[Parts_no].Workm.t[2];
  Mag = ((Rnd() & 3) << 9) + 0x2000;
  Esp_call(Id, ESP_MAG_DIR(Mag, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
}

void Em30_dm5d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR Pos;
  PARTS_W *pP;
  long i;
  ENEMY_WORK *pE;

  switch (pEm->Routine_2) {
  case 0:
    Flg_on(G.Room_flg, 0);
    Flg_on(G.Room_flg, 1);
    Em30_parts_out(pEm);
    pEm->Life = -1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[8];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[1];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[2];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[3];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[4];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[5];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pP = &pEm->pSin_parts_ptr[6];
    PART_EM(pP)->Life = -1;
    PART_EM(pP)->Damage_cnt |= DAMAGE_LOCK;
    pEm->Routine_2++;
    Rumble_play(Em30_rumble_tbl, 8);
    pEm->Timer0 = 0;
    pEm->Timer3 = 0;
    break;
  case 1:
    pEm->Timer1 = 0;
    Snd_se_enem(5, pEm);
    SET_MOTION(pEm, 0x18, 0, 0x1F, 0);
    i = 17;
    pP = pEm->pSin_parts_ptr;
    do {
      pP->Be_flg2 |= BE2_FLOOR_CLIP;
      pP->Be_flg &= ~PBE_KEEP_WORKM;
      pP++;
    } while (--i != 0);
    pEm->Neck_flg |= NECK_OFF;
    G.Status_flg &= ~STAT_QUAKE1;
    G.Status_flg &= ~STAT_QUAKE2;
    pEm->Pos_x = -7424;
    pEm->Pos_z = -15982;
    pEm->Cdir_y = 2443;
    pEm->Routine_2++;
    pEm->Timer2 = 0;
    Oba_pos_reset((OM_ATD *)EM30_AT(pEm));
  case 2:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x80);
    if (EM30_FP(pEm)->Shock_cnt == 0) {
      Em30_shock_set(pEm);
    }
    if (pEm->Move_cnt == 37) {
      G.Status_flg |= STAT_QUAKE1;
      pEm->Timer2 = 3;
      Em30_smoke(pEm, 0, ESP_BIT(1, 0, 0x12, ESP_SMOKE));
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x1020E, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
      Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
      Em30_dust_set(pEm, EM30_FP(pEm)->Dust_parts_no, 100);
    }
    if (pEm->Move_cnt == 49) {
      G.Status_flg |= STAT_QUAKE1;
      pEm->Timer2 = 3;
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x1020E, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, 0, 100);
      Em30_dust_set(pEm, 2, 100);
      Em30_dust_set(pEm, 4, 100);
    }
    if (pEm->Move_cnt == 56) {
      G.Status_flg |= STAT_QUAKE1;
      pEm->Timer2 = 3;
      Em30_smoke(pEm, 3, ESP_BIT(1, 0, 0x12, ESP_SMOKE));
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x1020E, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, 1, 100);
      Em30_dust_set(pEm, 2, 100);
      Em30_dust_set(pEm, 5, 100);
    }
    if (pEm->Move_cnt == 74) {
      G.Status_flg |= STAT_QUAKE2;
      pEm->Timer2 = 10;
      Em30_smoke(pEm, 1, ESP_BIT(1, 0, 0x12, ESP_SMOKE));
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x10210, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, 0, 100);
      Em30_dust_set(pEm, 1, 100);
      Em30_dust_set(pEm, 2, 100);
      Em30_dust_set(pEm, 3, 100);
      Em30_dust_set(pEm, 4, 100);
    }
    if (pEm->Move_cnt == 97) {
      G.Status_flg |= STAT_QUAKE1;
      pEm->Timer2 = 3;
      Em30_smoke(pEm, 4, ESP_BIT(1, 0, 0x12, ESP_SMOKE));
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x1020E, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, 0, 100);
      Em30_dust_set(pEm, 2, 100);
      Em30_dust_set(pEm, 4, 100);
    }
    if (pEm->Move_cnt == 115) {
      G.Status_flg |= STAT_QUAKE2;
      pEm->Timer2 = 10;
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      Snd_se_stad(0x10210, (struct SND_POS *)&Pos, 0, 0);
      Em30_dust_set(pEm, 0, 100);
      Em30_dust_set(pEm, 1, 100);
      Em30_dust_set(pEm, 2, 100);
      Em30_dust_set(pEm, 3, 100);
      Em30_dust_set(pEm, 4, 100);
    }
    if (pEm->Timer2) {
      if (--pEm->Timer2 == 0) {
        G.Status_flg &= ~STAT_QUAKE1;
        G.Status_flg &= ~STAT_QUAKE2;
      }
    }
    if (pEm->Move_cnt & 1) {
      pP = pEm->pSin_parts_ptr;
      i = 0;
      do {
        pP->Poly_rgb -= 0x10101;
        pP++;
      } while (++i < pEm->Parts_num);
    }
    break;
  case 3:
    SET_MOTION(pEm, 0x19, 0, 7, 0);
    pEm->Routine_2++;
    break;
  case 4:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 5:
    if ((Rnd() & 0xF) == 0) {
      pEm->Routine_2 -= 2;
    }
    break;
  }
  if (pEm->Routine_2 > 3) {
    if (pEm->Pos_y < 600) {
      Em_dead_flg_on(pEm);
    }
    if (pEm->Pos_y < 900 && pEm->At_no) {
      pEm->At_no = 0;
      pP = &pEm->pSin_parts_ptr[8];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[1];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[2];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[3];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[4];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[5];
      PART_EM(pP)->At_no = 0;
      pP = &pEm->pSin_parts_ptr[6];
      PART_EM(pP)->At_no = 0;
    }
    if (pEm->Pos_y < 1400) {
      pEm->Pos_y += 2;
      if (++pEm->Timer0 == 8) {
        pEm->Timer0 = 0;
        pE = G.pEnemy[(Rnd() & 7) + 2];
        if ((pE->Be_flg & BE_ACTIVE) && pE->Id == EM_MIMIZU) {
          Em30_sink_blood(pE);
        }
      }
    } else if (pEm->Timer3 == 0) {
      pEm->Timer3 = 1;
      Esp_kill(0x1203, 0);
      Em30_smoke(pEm, 0, ESP_BIT(1, 0, 0x1B, ESP_SMOKE));
      Em30_smoke(pEm, 1, ESP_BIT(1, 0, 0x1B, ESP_SMOKE));
      Em30_smoke(pEm, 3, ESP_BIT(1, 0, 0x1B, ESP_SMOKE));
      Em30_smoke(pEm, 4, ESP_BIT(1, 0, 0x1B, ESP_SMOKE));
    }
  }
  if (EM30_FP(pEm)->Swell != 0) {
    EM30_FP(pEm)->Swell -= 4;
  }
}

void Pldie_Em130(ENEMY_WORK *pEm) {
  ENEMY_WORK *pOya = pEm->pEnemy_ptr;

  pEm->Be_flg |= BE_NO_DRAW;
}
