#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "em_sub.h"
#include "libgte.h"
#include "angle.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sub.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "em_func.h"
#include "sound.h"
#include "joint.h"
#include "sca.h"
#include "root_ck.h"
#include "md_sub.h"
#include "em_id.h"

/* Zombies (em10): ZON_NOR, ZON_WOMAN, ZON_DEBU, ZON_WOMAN2, ZON_POL, ZON_BK, ZON_NOR2, ZON_MURPHY, ZON_MARVIN. */

void Em110(ENEMY_WORK *pEm);
void Em10_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldamege_Em110(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em110(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Kahannsin_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Kubigoro(ENEMY_WORK *pEm);
void Em10_ude_down(ENEMY_WORK *pEm);
void Em10_mv00_br(ENEMY_WORK *pEm);
void Em10_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv01_br(ENEMY_WORK *pEm);
void Em10_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv02_br(ENEMY_WORK *pEm);
void Em10_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv03_br(ENEMY_WORK *pEm);
void Em10_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv04_br(ENEMY_WORK *pEm);
void Em10_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv05_br(ENEMY_WORK *pEm);
void Em10_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv06_br(ENEMY_WORK *pEm);
void Em10_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv07_br(ENEMY_WORK *pEm);
void Em10_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv08_br(ENEMY_WORK *pEm);
void Em10_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv09_br(ENEMY_WORK *pEm);
void Em10_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0a_br(ENEMY_WORK *pEm);
void Em10_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0b_br(ENEMY_WORK *pEm);
void Em10_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0c_br(ENEMY_WORK *pEm);
void Em10_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0d_br(ENEMY_WORK *pEm);
void Em10_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0e_br(ENEMY_WORK *pEm);
void Em10_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv0f_br(ENEMY_WORK *pEm);
void Em10_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv10_br(ENEMY_WORK *pEm);
void Em10_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_mv11_br(ENEMY_WORK *pEm);
void Em10_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_Firedm(ENEMY_WORK *pEm);
void Em10_Ryudm(ENEMY_WORK *pEm);
void Em10_Tudm(ENEMY_WORK *pEm);
void Em10_Spdm(ENEMY_WORK *pEm);
void Em10_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_dm0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_die07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em10_sub00(ENEMY_WORK *pEm, ulong Mode, ulong Foot_no);
void Em10_sub01(ENEMY_WORK *pEm);
void Em10_water(ENEMY_WORK *pEm);

ushort Em10_life[16] = {70, 84, 128, 75, 50, 95, 48, 75, 40, 83, 79, 56, 80, 35, 82, 55};

ushort Em10_life_b[16] = {50, 64, 80, 20, 50, 75, 48, 65, 30, 40, 20, 36, 50, 45, 30, 55};

void (*Em10_routine_0[9])() = {
  Em10_Init, Em10_Move, Em10_Damage, Em10_Die, Em10_Scenario, 0, 0, Em10_Dead, 0,
};

void (*Em10_Move_type[16])() = {
  Em10_Move_type00, Em10_Move_type01, Em10_Move_type00, Em10_Move_type01,
  Em10_Move_type00, Em10_Move_type01, Em10_Move_type00, Em10_Move_type01,
  Em10_Move_type00, Em10_Move_type01, Em10_Move_type00, Em10_Move_type01,
  Em10_Move_type00, Em10_Move_type01, Em10_Move_type00, Em10_Move_type01,
};

void (*Em10_mv_br_type00[16])() = {
  Em10_mv00_br, Em10_mv01_br, Em10_mv02_br, Em10_mv03_br,
  Em10_mv05_br, Em10_mv06_br, Em10_mv08_br, Em10_mv07_br,
  Em10_mv0a_br, Em10_mv0b_br, Em10_mv0c_br, Em10_mv0d_br,
  Em10_mv0e_br, Em10_mv0f_br, Em10_mv10_br, Em10_mv11_br,
};

void (*Em10_mv_type00[16])() = {
  Em10_mv00, Em10_mv01, Em10_mv02, Em10_mv03,
  Em10_mv05, Em10_mv06, Em10_mv08, Em10_mv07,
  Em10_mv0a, Em10_mv0b, Em10_mv0c, Em10_mv0d,
  Em10_mv0e, Em10_mv0f, Em10_mv10, Em10_mv11,
};

void (*Em10_mv_br_type01[4])() = {
  Em10_mv04_br, Em10_mv03_br, Em10_mv09_br, Em10_mv0f_br,
};

void (*Em10_mv_type01[4])() = {
  Em10_mv04, Em10_mv03, Em10_mv09, Em10_mv0f,
};

void (*Em10_dm[31][3])() = {
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_dm05, Em10_dm09, Em10_dm0a,
  Em10_dm05, Em10_dm01, Em10_die03,
  Em10_dm05, Em10_dm01, Em10_die03,
  Em10_dm05, Em10_dm01, Em10_die03,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm05, Em10_dm01, Em10_dm01,
  Em10_dm08, Em10_dm08, Em10_dm08,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_dm08, Em10_dm08, Em10_dm08,
  Em10_dm05, Em10_dm09, Em10_dm0a,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm05, Em10_dm09, Em10_dm0a,
  Em10_dm05, Em10_dm01, Em10_die02,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm05, Em10_dm01, Em10_die02,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm05, Em10_dm01, Em10_die02,
  Em10_dm00, Em10_dm00, Em10_dm00,
  Em10_die07, Em10_die07, Em10_die07,
  Em10_dm01, Em10_dm01, Em10_dm01,
  Em10_dm01, Em10_dm01, Em10_dm01,
};

void (*Em10_haidm[31])() = {
  Em10_dm06, Em10_dm06, Em10_dm06,
  Em10_dm0b, Em10_dm0b, Em10_dm0b,
  Em10_dm0b, Em10_dm0b, Em10_dm06,
  Em10_dm0b, Em10_dm06, Em10_dm06,
  Em10_dm06, Em10_dm06, Em10_dm06,
  Em10_dm06, Em10_dm06, Em10_dm06,
  Em10_dm0b, Em10_dm0b, Em10_dm06,
  Em10_dm06, Em10_dm06, Em10_dm0b,
  Em10_dm06, Em10_dm06, Em10_dm0b,
  Em10_dm06, Em10_dm06, Em10_dm06,
  Em10_dm06,
};

void (*Em10_die[31][3])() = {
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_dm05, Em10_die04, Em10_die03,
  Em10_dm05, Em10_die03, Em10_die03,
  Em10_dm05, Em10_die04, Em10_die03,
  Em10_dm05, Em10_die04, Em10_die03,
  Em10_die04, Em10_die04, Em10_die04,
  Em10_die04, Em10_die04, Em10_die04,
  Em10_dm05, Em10_die02, Em10_die02,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die04, Em10_die04, Em10_die04,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_dm05, Em10_die04, Em10_die03,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_dm05, Em10_die04, Em10_die03,
  Em10_die02, Em10_die02, Em10_die02,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die06, Em10_die06, Em10_die06,
  Em10_die04, Em10_die04, Em10_die04,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die02, Em10_die02, Em10_die02,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die07, Em10_die07, Em10_die07,
  Em10_die00, Em10_die00, Em10_die00,
  Em10_die00, Em10_die00, Em10_die00,
};

/* Em10_mv11 effect script: one effect per record when Routine_3 reaches Frame. */
typedef struct EM10_ESP_REC {
  short Frame;   /* 0x0: 0xFF ends the script */
  short Parts;   /* 0x2: part number, 0xEE = next Routine_2, 0xFF = around the enemy */
  short Ofs_x;   /* 0x4 */
  short Ofs_y;   /* 0x6 */
  short Ofs_z;   /* 0x8 */
  short Bit0;    /* 0xA */
  short Bit1;    /* 0xC */
  short Dir_hi;  /* 0xE */
} EM10_ESP_REC;

void (*Em10_sce[5])() = {
  Em10_sce00, Em10_sce01, Em10_sce02, Em10_sce03, Em10_sce04,
};

void (*Em10_pldie[2])() = {Em10_pldie00, Em10_pldie00};

void Em110(ENEMY_WORK *pEm) {
  ushort *pEtc;
  GAME_WORK *pG;
  VECTOR *pTv;
  PARTS_W *pP_ptr;
  ENEMY_WORK *pPl;

  pG = &G;
  pPl = (ENEMY_WORK *)pG->Player;
  pTv = (VECTOR *)&pPl->Pos_x;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    if ((pEm->L_spl & 0xc0000000) == 0x40000000) {
      pTv = (VECTOR *)&pG->pEnemy[1]->Pos_x;
    }
    if (pEm->Type & TYPE_TARGET_SUB) {
      pTv = (VECTOR *)&pG->pEnemy[1]->Pos_x;
    }
  }
  pEtc = &EM10_FP(pEm)->Etc_flg;
  Root_ck(pEm, pTv, EM10_FP(pEm)->Rnd_area, *pEtc & EM10_ETC_ROAM);
  if (EM10_FP(pEm)->Dam_s) {
    EM10_FP(pEm)->Dam_s--;
  }
  if (EM10_FP(pEm)->Atk_wait) {
    EM10_FP(pEm)->Atk_wait--;
  }
  if (EM10_FP(pEm)->Poison_wait) {
    EM10_FP(pEm)->Poison_wait--;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM10_FP(pEm)->Hanare_cnt) {
    if (!--EM10_FP(pEm)->Hanare_cnt) {
      G.Room_enemy_flg &= ~ROOM_EM10_HANARE;
    }
  }
  (*Em10_routine_0[pEm->Routine_0])(pEm, pEm->pSub0_kan_t_ptr, pEm->pSub0_seq_t_ptr);
  if (pEm->Water) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pP_ptr->Workm.t[1] - 500 < pEm->Water && (pEm->Move_cnt & 0xf) == 1 && pEm->Spd_x > 10) {
      Em10_water(pEm);
    }
    if ((Get_le16(pEm->pNow_seq) & 0xf000) == 0x1000) {
      Em10_water(pEm);
    }
    if ((Get_le16(pEm->pNow_seq) & 0xf000) == 0x7000) {
      Em10_water(pEm);
    }
  }
  Em_hit_y_set(pEm, 0xfda80001, 0x190000b);
  if (EM10_FP(pEm)->Ude_down_r0) {
    Em10_ude_down(pEm);
  }
  EM10_FP(pEm)->A_timer++;
  pEm->pEnemy_ptr = pPl;
  pEm->Neck_flg &= ~NECK_NO_YAW;
  if (pEm->Type & TYPE_SCE || *pEtc & EM10_ETC_LYING || !(pEm->Status_flg & ACT_SEE_PL)) {
    pEm->Neck_flg |= NECK_NO_YAW;
  }
  Rot_neck_em(pEm, pEm->Cdir_y);
  if (*pEtc & EM10_ETC_CUT_IN_HALF) {
    Em10_Kahannsin_walk(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr);
  }
  if (*pEtc & (EM10_ETC_HEAD_OFF | EM10_ETC_HEAD_ROLL)) {
    Em10_Kubigoro(pEm);
  }
  EM10_FP(pEm)->Old_r = Get_le32(&pEm->Routine_0);
  Em_seq_sound(pEm);
}

void Em10_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong Tex;
  ulong i;

  pP_ptr = pEm->pSin_parts_ptr;
  SET_MOTION(pEm, 0, 0, 0, 0);
  SET_ROUTINE(pEm, RT_MOVE, EM10_MV_IDLE, 0, 0);
  pEm->Damage_cnt = 0;
  pEm->Spd_x = 0;
  EM10_FP(pEm)->Walk_no = Rnd() % 3;
  EM10_FP(pEm)->Chase_no = Rnd() % 3 + 3;
  EM10_FP(pEm)->unk1FA = (Rnd() & 1) + 6;
  EM10_FP(pEm)->Etc_flg = 0;
  EM10_FP(pEm)->Kahan_r0 = 0;
  EM10_FP(pEm)->Dm_r0 = 0;
  EM10_FP(pEm)->Dm_cnt = (Rnd() & 0xf) + 16;
  EM10_FP(pEm)->Hanare_cnt = 0;
  EM10_FP(pEm)->Die_r0 = 0;
  EM10_FP(pEm)->A_timer = 0;
  EM10_FP(pEm)->Dam_s = 0;
  EM10_FP(pEm)->Fire_c = 0;
  EM10_FP(pEm)->Ude_down = 0;
  EM10_FP(pEm)->Ude_down_r0 = 0;
  EM10_FP(pEm)->Poison_wait = 0;
  EM10_FP(pEm)->Atk_wait = 0;
  EM10_FP(pEm)->Hanare_cnt = 0;
  if (!(Rnd() & 7) && !(pEm->Status_flg & EM10_ACT_NO_DOWN)) {
    EM10_FP(pEm)->Etc_flg |= EM10_ETC_FAST;
  }
  Kage_work_set(&pEm->pKage_work, 0, 0x2580190, 0, pEm->pSin_parts_ptr->Workm.t);
  pEm->At_pEm = pEm;
  pEm->At_w = 500;
  pEm->At_d = 500;
  pEm->At_h = 3000;
  pEm->Ofs_x = 0;
  pEm->Ofs_z = 0;
  pEm->Ofs_y = 0;
  pEm->At_flg = 0;
  pEm->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -1200;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 200;
  pEm->Hit_r = 400;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  pEm->Neck_no = 1;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 96;
  NECK_FP(pP_ptr)->Add_dir_z = 96;
  NECK_FP(pP_ptr)->L_rot_y = ANG_45;
  NECK_FP(pP_ptr)->L_rot_z = 312;
  i = Rnd() >> (Rnd() & 3) & 0xf;
  pEm->Max_life = pEm->Life = Em10_life[i];
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = Em10_life_b[i];
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 10;
    pEm->Life += 10;
  }
  if (pEm->Id == EM_ZON_WOMAN || pEm->Id == EM_ZON_DEBU) {
    pEm->Parts0_pos_y = 0xed4;
  }
  if (pEm->Id == EM_ZON_MARVIN) {
    pEm->Parts0_pos_y = 0xe86;
  }
  if (pEm->Type & EM10_TYPE_BURNING) {
    pEm->Status_flg |= ACT_BURNING;
    pEm->Type &= ~EM10_TYPE_BURNING;
    Em10_Firedm(pEm);
  }
  SET_MOTION(pEm, 0, 0, 0, 0);
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_WALK) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
    pEm->Type &= ~EM10_TYPE_KIND_MASK;
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_CRAWL) {
    SET_MOTION(pEm, 0x18, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_WAIT, 0, 0);
    pEm->Hit_bot = 200;
    pEm->Hit_top = -300;
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_CRAWL_MOVING) {
    SET_MOTION(pEm, 0x18, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
    pEm->Type &= ~EM10_TYPE_KIND_MASK;
    pEm->Type |= EM10_TYPE_CRAWL;
    pEm->Hit_bot = 200;
    pEm->Hit_top = -300;
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_LIE_FACE_UP) {
    SET_MOTION(pEm, 0x17, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 0, 0);
    EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
    if (pEm->Sce_free0) {
      SET_MOTION_W(pEm, (pEm->Sce_free0 << 8) + 0xa);
    }
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_LIE_FACE_DOWN) {
    SET_MOTION(pEm, 0x18, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 0, 0);
    if (pEm->Sce_free0) {
      SET_MOTION_W(pEm, (pEm->Sce_free0 << 8) + 0x9);
    }
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_CORPSE_FACE_UP) {
    SET_MOTION(pEm, 0x17, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 0, 0);
    EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
    pEm->Type = TYPE_SCE | EM10_TYPE_LIE_FACE_UP;
    pEm->Life = -1;
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_CORPSE_FACE_DOWN) {
    SET_MOTION(pEm, 0x18, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 0, 0);
    pEm->Type = TYPE_SCE | EM10_TYPE_LIE_FACE_DOWN;
    pEm->Life = -1;
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_EAT) {
    SET_MOTION(pEm, 0x13, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_EAT, 0, 0);
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_CRAWL_IN_PLACE) {
    pEm->Cdir_z = -ANG_90;
    SET_MOTION(pEm, 0x18, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_IN_PLACE, 0, 0);
  }
  if ((pEm->Type & EM10_TYPE_KIND_MASK) == EM10_TYPE_ROOM_EVENT) {
    SET_MOTION(pEm, 0, 0, 0, 0);
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_ROOM_EVENT, 0, 0);
    i = 15;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      pP_ptr->Be_flg2 |= BE2_FLOOR_CLIP;
      pP_ptr->Be_flg2 &= ~BE2_DRAW;
      pP_ptr++;
    } while (--i);
  }
  Joint_move(pEm, Kan, Seq, 0x100);
  if (pEm->Type & EM10_TYPE_CRAWL) {
    pEm->Type |= TYPE_NO_TARGET;
  }
  if (pEm->Id == EM_ZON_NOR) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pEm->Model_type & 8) {
      Tex = Rnd() & 3;
    }
    Tex = pEm->Model_type & 7;
    if (Tex == 1 || Tex == 3) {
      pP_ptr[0].pTmd = (ulong)pEm->pTex;
      pP_ptr[2].pTmd = (ulong)(pEm->pTex + 0x18);
      pP_ptr[5].pTmd = (ulong)(pEm->pTex + 0x30);
    }
    if (Tex == 2 || Tex == 3) {
      pP_ptr[8].pTmd = (ulong)(pEm->pTex + 0x48);
      pP_ptr[9].pTmd = (ulong)(pEm->pTex + 0x60);
      pP_ptr[10].pTmd = (ulong)(pEm->pTex + 0x78);
      pP_ptr[12].pTmd = (ulong)(pEm->pTex + 0x90);
      pP_ptr[13].pTmd = (ulong)(pEm->pTex + 0xa8);
    }
  }
  if (pEm->Id == EM_ZON_NOR2) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pEm->Model_type & 8) {
      Tex = Rnd() & 3;
    }
    Tex = pEm->Model_type & 7;
    if (Tex == 1 || Tex == 3) {
      pP_ptr[0].pTmd = (ulong)pEm->pTex;
      pP_ptr[2].pTmd = (ulong)(pEm->pTex + 0x18);
      pP_ptr[3].pTmd = (ulong)(pEm->pTex + 0x30);
      pP_ptr[5].pTmd = (ulong)(pEm->pTex + 0x48);
      pP_ptr[6].pTmd = (ulong)(pEm->pTex + 0x60);
    }
    if (Tex == 2 || Tex == 3) {
      pP_ptr[8].pTmd = (ulong)(pEm->pTex + 0x78);
      pP_ptr[9].pTmd = (ulong)(pEm->pTex + 0x90);
      pP_ptr[10].pTmd = (ulong)(pEm->pTex + 0xa8);
      pP_ptr[12].pTmd = (ulong)(pEm->pTex + 0xc0);
      pP_ptr[13].pTmd = (ulong)(pEm->pTex + 0xd8);
    }
  }
  if (pEm->Id == EM_ZON_WOMAN2) {
    pP_ptr = pEm->pSin_parts_ptr;
    Tex = pEm->Model_type & 7;
    if (pEm->Model_type & 8) {
      Tex = Rnd() & 1;
    }
    if (Tex == 1) {
      pP_ptr[0].pTmd = (ulong)pEm->pTex;
      pP_ptr[1].pTmd = (ulong)(pEm->pTex + 0x18);
      pP_ptr[2].pTmd = (ulong)(pEm->pTex + 0x30);
      pP_ptr[3].pTmd = (ulong)(pEm->pTex + 0x48);
      pP_ptr[4].pTmd = (ulong)(pEm->pTex + 0x60);
      pP_ptr[5].pTmd = (ulong)(pEm->pTex + 0x78);
      pP_ptr[6].pTmd = (ulong)(pEm->pTex + 0x90);
      pP_ptr[7].pTmd = (ulong)(pEm->pTex + 0xa8);
      pP_ptr[8].pTmd = (ulong)(pEm->pTex + 0xc0);
      pP_ptr[9].pTmd = (ulong)(pEm->pTex + 0xd8);
      pP_ptr[10].pTmd = (ulong)(pEm->pTex + 0xf0);
      pP_ptr[11].pTmd = (ulong)(pEm->pTex + 0x108);
      pP_ptr[12].pTmd = (ulong)(pEm->pTex + 0x120);
      pP_ptr[13].pTmd = (ulong)(pEm->pTex + 0x138);
      pP_ptr[14].pTmd = (ulong)(pEm->pTex + 0x150);
    }
  }
  G.pPldamage_Em[pEm->Id - 16] = Pldamege_Em110;
  G.pPldie_Em[pEm->Id - 16] = Pldie_Em110;
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[4];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[6];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[7];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[9];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[10];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[11];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[12];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[13];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
  pP_ptr = &pEm->pSin_parts_ptr[14];
  pP_ptr->Be_flg2 |= BE2_NO_PART_LIGHT;
}

void Em10_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em10_Move_type[pEm->Type & EM10_TYPE_KIND_MASK])(pEm, Kan, Seq);
}

void Em10_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em10_mv_br_type00[pEm->Routine_1])(pEm);
  (*Em10_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em10_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em10_mv_br_type01[pEm->Routine_1])(pEm);
  (*Em10_mv_type01[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em10_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short lim;

  if (!pEm->Routine_2) {
    if (pEm->Damage_flg & DMGF_FIRE && !(pEm->Status_flg & ACT_BURNING)) {
      Em10_Firedm(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB && !(pEm->Status_flg & ACT_BURNING)) {
      Em10_Tudm(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE && !(pEm->Status_flg & ACT_COATED)) {
      Em10_Spdm(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID && !(pEm->Status_flg & ACT_COATED)) {
      Em10_Ryudm(pEm);
    }
  }
  if (pEm->Type & EM10_TYPE_CRAWL) {
    (*Em10_haidm[pEm->Damage_no - 1])(pEm, Kan, Seq);
    return;
  }
  if (EM10_FP(pEm)->Etc_flg & EM10_ETC_GET_UP) {
    Em10_dm07(pEm, Kan, Seq);
    return;
  }
  lim = 0;
  if (pEm->Status_flg & EM10_ACT_NO_DOWN) {
    EM10_FP(pEm)->Dm_cnt = 15;
    EM10_FP(pEm)->Dm_r0 = 0;
    lim = 0;
  }
  if (!pEm->Routine_2 && EM10_FP(pEm)->Dm_cnt <= lim) {
    if (EM10_FP(pEm)->Dm_r0 == 1 || (pEm->Damage_no == 1 && !(G.Status_flg & STAT_SUB_PLAYER))) {
      Em10_sub01(pEm);
      EM10_FP(pEm)->Dm_r0 = 1;
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_DOWN, 0, 0);
      EM10_FP(pEm)->Dm_cnt = (Rnd() & 0xf) + 16;
      return;
    }
    EM10_FP(pEm)->Dm_r0 = 1;
  }
  if (EM10_FP(pEm)->Etc_flg & EM10_ETC_DOWN) {
    pEm->Timer3 = 1;
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_DOWN, 6, 0);
    return;
  }
  (*Em10_dm[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
}

void Em10_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_3 = 0;
    if (pEm->Damage_flg & DMGF_RANGE_FAR) {
      pEm->Routine_3 = 1;
    }
    if (!(pEm->Damage_flg & DMGF_RANGE_MASK) && !(Rnd() & 3) && !(pEm->Sca_info & SCAF_STAIRS) &&
        !(pEm->Type & EM10_TYPE_NO_CRAWL) && !(pEm->Status_flg & EM10_ACT_NO_DOWN)) {
      if (Blood_off_ck()) {
        pEm->Routine_3 = 0;
      } else {
        pEm->Routine_3 = 2;
      }
    }
  }
  switch (pEm->Routine_3) {
    case 0:
      Em10_dm01(pEm, Kan, Seq);
      break;
    case 1:
      Em10_dm00(pEm, Kan, Seq);
      break;
    case 2:
      Em10_dm02(pEm, Kan, Seq);
      break;
  }
}

void Em10_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_3 = 0;
    if (!(pEm->Damage_flg & DMGF_RANGE_MASK)) {
      pEm->Routine_3 = 1;
    }
  }
  switch (pEm->Routine_3) {
    case 0:
      Em10_dm01(pEm, Kan, Seq);
      break;
    case 1:
      Em10_die03(pEm, Kan, Seq);
      break;
  }
}

void Em10_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  if (!pEm->Routine_2) {
    if (pEm->Damage_flg & DMGF_FIRE && !(pEm->Status_flg & ACT_BURNING)) {
      Em10_Firedm(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB && !(pEm->Status_flg & ACT_BURNING)) {
      Em10_Tudm(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE && !(pEm->Status_flg & ACT_COATED)) {
      Em10_Spdm(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID && !(pEm->Status_flg & ACT_COATED)) {
      Em10_Ryudm(pEm);
    }
  }
  EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_LYING;
  if (pEm->Type & EM10_TYPE_CRAWL) {
    Em10_die01(pEm, Kan, Seq);
  } else if (EM10_FP(pEm)->Etc_flg & EM10_ETC_GET_UP) {
    Em10_die05(pEm, Kan, Seq);
  } else if (EM10_FP(pEm)->Etc_flg & EM10_ETC_DOWN) {
    pP_ptr = pEm->pSin_parts_ptr;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1F40, 0), &pP_ptr->Workm, 0, 0);
    if (Rnd() & 1) {
      Snd_se_enem(15, pEm);
    } else {
      Snd_se_enem(14, pEm);
    }
    SET_ROUTINE(pEm, RT_DEAD, 9, 0, 0);
  } else {
    (*Em10_die[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em10_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  if (pEm->Status_flg & ACT_BURNING) {
    i = 15;
    pP_ptr = pEm->pSin_parts_ptr;
    if ((pP_ptr->Poly_rgb & 0xff) != 0x20 && !(pEm->Timer1 & 3)) {
      do {
        pP_ptr->Poly_rgb -= 0x10101;
        pP_ptr++;
      } while (--i);
    }
  }
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em10_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em10_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em10_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, EM10_FP(pEm)->Walk_no + 0x1f0000);
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em10_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar mot[4][2] = {{12, 12}, {15, 15}, {12, 12}, {15, 15}};
  SVECTOR Sv;
  ENEMY_WORK *pAt = G.pEnemy[pEm->Sce_free1];
  uchar cnt[4][2] = {{16, 20}, {1, 5}, {16, 30}, {1, 10}};
  ulong t = pEm->Type & EM10_TYPE_CRAWL;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, mot[t][0] + 0xf0000);
      pEm->Routine_2 = 1;
      Goto00(pEm, pAt->Pos_x, pAt->Pos_z, ANG_180);
      pAt->pEnemy_ptr = pEm;
      Set_base_pos(pAt, Kan, Seq, 0);
      if (t & 1) {
        pAt->Routine_1 += 2;
      }
      pAt->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pAt->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pEm->Be_flg |= BE_GRAB;
      pAt->Be_flg |= BE_GRAB;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(13, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
    case 1:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_MOTION_W(pEm, mot[t][0] + 1);
      pEm->Routine_2 = 3;
    case 3:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Sce_free0) {
        pEm->Routine_2 = 4;
      }
      if (pEm->Move_cnt == cnt[t][0]) {
        Snd_se_enem((Rnd() & 1) + 4, pEm);
      }
      break;
    case 4:
      SET_MOTION_W(pEm, mot[t][0] + 0x70002);
      pEm->Routine_2 = 5;
    case 5:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      if (t & 1) {
        if (pEm->Move_cnt == 28) {
          EM10_FP(pEm)->Etc_flg |= EM10_ETC_HEAD_OFF;
          Snd_se_enem(10, pEm);
          Rumble_set(4, 250, 0);
        }
        if (pEm->Move_cnt > 22 && pEm->Move_cnt < 42 && pEm->Move_cnt & 1) {
          pP_ptr = pEm->pSin_parts_ptr + 1;
          Sv.vx = 0;
          Sv.vy = 100;
          Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, (Rnd() << 2) + pEm->Cdir_y - ANG_45), &pP_ptr->Workm, &Sv, 0);
        }
      }
      if (!(t & 1) && pEm->Move_cnt == 7) {
        pEm->Routine_2 = 7;
      }
      break;
    case 6:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      pEm->Life = -1;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      break;
    case 7:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 8;
    case 8:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Spd_x -= 10;
      Add_speedXZ(pEm, 0);
      break;
    case 9:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      break;
  }
}

void Em10_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (pEm->Sce_free2 << 8) + 0x70000 + pEm->Sce_free0);
      pEm->Routine_2 = 1;
      pEm->Timer3 = 0;
    case 1:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (pEm->Sce_free2 && !pEm->Timer3) {
        pEm->Timer3 = 1;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      if (pEm->Sce_free1) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        if (pEm->Sce_free1 & 2) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        }
        if (pEm->Sce_free1 & 4) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
        if (pEm->Sce_free1 & 8) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 2, 0);
          pEm->Sce_free0 = 0;
        }
        if (pEm->Type & EM10_TYPE_CRAWL) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
        }
      }
      break;
  }
}

void Em10_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em10_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;
  PARTS_W *pP_ptr;
  ulong i;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  if (pEm->Be_flg & BE_COAT) {
    if (pEm->Coat_z > 0) {
      pEm->Coat_z -= 16;
      if (pEm->Coat_z < 0) {
        pEm->Coat_z = 0;
      }
    }
    if (pEm->Coat_x > 0) {
      pEm->Coat_x -= 16;
      if (pEm->Coat_x < 0) {
        pEm->Coat_x = 0;
      }
    }
    if (pEm->Coat_z < 0) {
      pEm->Coat_z += 16;
      if (pEm->Coat_z > 0) {
        pEm->Coat_z = 0;
      }
    }
    if (pEm->Coat_x < 0) {
      pEm->Coat_x += 16;
      if (pEm->Coat_x > 0) {
        pEm->Coat_x = 0;
      }
    }
    if (!pEm->Coat_x && !pEm->Coat_z) {
      pEm->Be_flg &= ~BE_COAT;
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr->Be_flg2 &= ~BE2_COAT_LIT;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg2 &= ~BE2_COAT_LIT;
    }
  }
  switch (pEm->Routine_1) {
    case 0:
      pEm->Neck_flg |= NECK_OFF;
      pEm->Neck_no = 0;
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
        SET_MOTION(pEm, 0x17, 0, 7, 0);
      }
      if (pEm->Life == -30000) {
        pEm->Hokan_flg = 0;
        Joint_move(pEm, Kan, Seq, 0x200);
      }
      pEm->At_no = 0;
      pEm->Life = -1;
      pEm->Routine_1 = 1;
      if (!Blood_off_ck()) {
        pKage->Prim[0].Code &= Swap32(0xff000000);
        pKage->Prim[0].Code |= Swap32(0x808010);
        pKage->Prim[1].Code &= Swap32(0xff000000);
        pKage->Prim[1].Code |= Swap32(0x808010);
      }
      pEm->Timer2 = 120;
      pEm->Timer0 = 40;
      EM10_FP(pEm)->W_timer = 0;
      pEm->Spd_x = 0;
      Em_dead_flg_on(pEm);
      if (Blood_off_ck()) {
        pEm->Spray_no = 0;
      }
      if (!(pEm->Type & TYPE_SCE) && Rnd() % 3) {
        pEm->Routine_1 = 8;
        return;
      }
      pEm->Timer1 = 0;
    case 1:
      if (!Blood_off_ck() && pEm->Timer2) {
        pEm->Timer2--;
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      pEm->Routine_1 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      pEm->Timer3 = (Rnd() & 0xf) + 1;
      pEm->Routine_1 = 3;
      if (pEm->Timer0-- == 0) {
        pEm->Routine_1 = 4;
        pEm->Timer0 = 30;
        break;
      }
    case 3:
      if (!Blood_off_ck() && pEm->Timer2) {
        pEm->Timer2--;
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      if (pEm->Timer3-- == 0) {
        pEm->Routine_1 = 1;
      }
      break;
    case 4:
      if (pEm->Timer3-- == 0) {
        pEm->Routine_1 = 5;
      }
      break;
    case 5:
      pEm->Routine_1 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 6:
      pEm->Timer3 = (Rnd() & 0x3f) + 60;
      pEm->Routine_1 = 4;
      if (pEm->Timer0-- == 0) {
        pEm->Routine_1 = 7;
      }
      break;
    case 7:
      break;
    case 8:
      if (!Blood_off_ck() && pEm->Timer2) {
        pEm->Timer2--;
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      if (!pEm->Timer2) {
        pEm->Routine_1 = 7;
      }
      break;
    case 9:
      SET_MOTION(pEm, 8, 0, 7, 0);
      if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
        SET_MOTION(pEm, 0x17, 0, 7, 0);
      }
      pEm->Routine_1 = 10;
      Em_dead_flg_on(pEm);
    case 10:
      pEm->Routine_1 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 11:
      pEm->Routine_1 = 0;
      break;
  }
  pEm->Timer1++;
  if (pEm->Status_flg & ACT_BURNING) {
    i = 15;
    pP_ptr = pEm->pSin_parts_ptr;
    if ((pP_ptr->Poly_rgb & 0xff) != 0x20 && !(pEm->Timer1 & 3)) {
      do {
        pP_ptr->Poly_rgb -= 0x10101;
        pP_ptr++;
      } while (--i);
    }
  }
  if (pEm->Water && pEm->Water != 1) {
    if (!(EM10_FP(pEm)->W_timer & 0x80)) {
      pEm->Pos_y -= 5;
      if (pEm->Pos_y < pEm->Water + 300) {
        pEm->Pos_y = pEm->Water + 300;
        EM10_FP(pEm)->W_timer = 0x80;
      }
    } else {
      if (EM10_FP(pEm)->W_timer < 0xa0) {
        pEm->Pos_y -= 2;
      } else {
        pEm->Pos_y += 2;
        if (EM10_FP(pEm)->W_timer == 0xbf) {
          EM10_FP(pEm)->W_timer = 0x80;
        }
      }
      EM10_FP(pEm)->W_timer++;
    }
  }
  if (Blood_off_ck()) {
    switch (pEm->Spray_no) {
      case 0:
        pEm->Spray_cnt = 2;
        EM10_BLINK_CNT(pEm) = 15;
        pEm->Spray_no = 1;
      case 1:
        if (!pEm->Spray_cnt--) {
          pEm->Be_flg ^= BE_VANISHED;
          if (EM10_BLINK_CNT(pEm)-- == 0) {
            pEm->Spray_no = 2;
            EM10_BLINK_CNT(pEm) = 30;
          }
          pEm->Spray_cnt = 2;
        }
        break;
      case 2:
        pEm->Be_flg ^= BE_VANISHED;
        if (EM10_BLINK_CNT(pEm)-- == 0) {
          pEm->Spray_no = 3;
        }
        break;
      case 3:
        pEm->Be_flg |= BE_VANISHED;
        pP_ptr = pEm->pSin_parts_ptr;
        i = 15;
        do {
          Esp_kill(0xff05, &pP_ptr->Workm);
          pP_ptr++;
        } while (--i);
        break;
    }
  }
}

void (*Em10_pldm[4])() = {
  Em10_pldm00, Em10_pldm00, Em10_pldm02, Em10_pldm02,
};

void Pldamege_Em110(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  (*Em10_pldm[pEm->Routine_1])(pEm, Kan, Seq);
  if (pEm->Water) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pP_ptr->Workm.t[1] - 500 < pEm->Water && (pEm->Move_cnt & 7) == 1) {
      Em10_water(pEm);
    }
  }
}

void Em10_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pT;
  ENEMY_WORK *pAi;
  short Ck_flg;
  ulong i;
  PARTS_W *pP;
  short x;
  short z;
  uchar mot[2] = {0, 3};
  SVECTOR Sv;
  short blo[2][3] = {{0, 200, 100}, {-100, 100, -200}};

  pAi = pEm->pEnemy_ptr;
  if (pAi->Routine_0 == RT_DAMAGE || pAi->Routine_0 == RT_DIE) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    PL->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pAi->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pEm->Be_flg |= BE_SWAY_RETURN;
    return;
  }
  pEm->Be_flg |= BE_NO_PUSH;
  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 200, 20, pEm->Slope);
      SET_MOTION_W(pEm, mot[pEm->Routine_1] + 0x30000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = ANG_180;
      pEm->Timer2 = 0;
      if (pEm->Routine_1 & 1) {
        pEm->Timer0 = 0;
      }
      Snd_se_stad(0x10000 | (Rnd() & 1) << 1, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Timer1 = 0;
      pEm->Damage_no = 0;
    case 1:
      Goto01(pEm, pAi->Cdir_y + pEm->Timer0, 208);
      x = pEm->Pos_x;
      z = pEm->Pos_z;
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - x)) >> 2;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - z)) >> 2;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      SET_MOTION_W(pEm, mot[pEm->Routine_1] + 1);
      pEm->Routine_2 = 3;
    case 3:
      if (pEm->Move_cnt == 15) {
        pP = &pEm->pSin_parts_ptr[1];
        if (!Blood_off_ck()) {
          Sv.vx = blo[pEm->Routine_1 & 1][0];
          Sv.vy = blo[pEm->Routine_1 & 1][1];
          Sv.vz = blo[pEm->Routine_1 & 1][2];
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, pEm->Cdir_y + Rnd() * 2 - 0x100 + (pEm->Routine_1 & 1) * ANG_180),
                      &pP->Workm, &Sv, 0);
        }
        pEm->Timer2 = 0;
      }
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      Joint_move2(pEm, Kan, Seq, 0x800);
      break;
    case 4:
      SET_MOTION_W(pEm, mot[pEm->Routine_1] + 0x70002);
      pEm->Routine_2 = 5;
      if (pEm->Timer2) {
        pP = &pEm->pSin_parts_ptr[1];
        if (!Blood_off_ck()) {
          Sv.vx = blo[pEm->Routine_1 & 1][0];
          Sv.vy = blo[pEm->Routine_1 & 1][1];
          Sv.vz = blo[pEm->Routine_1 & 1][2];
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, pEm->Cdir_y + Rnd() * 2 - 0x100 + (pEm->Routine_1 & 1) * ANG_180),
                      &pP->Workm, &Sv, 0);
        }
      }
    case 5:
      x = pEm->Pos_x;
      z = pEm->Pos_z;
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - x)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - z)) >> 3;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt > 8 && pEm->Move_cnt < 14) {
        Ck_flg = pEm->At_em_flg;
        Ck_flg <<= 2;
        i = 2;
        while (Ck_flg) {
          if (Ck_flg & 0x8000 && !(pEm->Timer1 & (1 << i))) {
            pT = G.pEnemy[i];
            if ((pT->Id & 0x70) == 0x10 && pT->Life >= 0 && !(pT->Type & EM10_TYPE_CRAWL) && !pT->Damage_cnt &&
                !(EM10_FP(pT)->Etc_flg & EM10_ETC_PUSHED) && !(pT->Type & TYPE_NO_TARGET)) {
              SET_ROUTINE(pT, RT_MOVE, EM10_MV_PUSHED, 0, 0);
              pT->Timer3 = ~Cdir_ck2(pEm, pT) & 1;
            }
          }
          i++;
          Ck_flg <<= 1;
        }
        pEm->Timer1 |= pEm->At_em_flg;
      }
      break;
    case 6:
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Be_flg |= BE_SWAY_RETURN;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg &= ~NECK_FORWARD;
      pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pAi->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pEm->Damage_cnt = 3;
      pEm->Be_flg |= BE_SHOVE;
      break;
  }
}

void Em10_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pAi;
  PARTS_W *pP_ptr;
  short x;
  short z;
  uchar mot[2] = {6, 10};
  SVECTOR Sv;
  short blo[2][3] = {{-400, -100, 0}, {200, -100, 0}};

  pAi = pEm->pEnemy_ptr;
  if (pAi->Routine_0 == RT_DAMAGE || pAi->Routine_0 == RT_DIE) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    PL->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pAi->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    return;
  }
  pEm->Be_flg |= BE_NO_PUSH;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, mot[pEm->Routine_1 - 2] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = ANG_180;
      if (pEm->Routine_1 & 1) {
        pEm->Timer0 = 0;
      }
      Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Damage_no = 0;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pAi->Cdir_y + pEm->Timer0, 128);
      }
      x = pEm->Pos_x;
      z = pEm->Pos_z;
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - x)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - z)) >> 3;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_MOTION_W(pEm, mot[pEm->Routine_1 - 2] + 1);
      pEm->Routine_2 = 3;
    case 3:
      if (!Blood_off_ck()) {
        if (!pEm->Move_cnt) {
          pP_ptr = &pEm->pSin_parts_ptr[10];
          Sv.vx = blo[pEm->Routine_1 & 1][0];
          Sv.vy = blo[pEm->Routine_1 & 1][1];
          Sv.vz = blo[pEm->Routine_1 & 1][2];
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0xFD0, pEm->Cdir_y + Rnd() * 2 - 0x100 + (pEm->Routine_1 & 1) * ANG_180),
                      &pP_ptr->Workm, &Sv, 0);
        }
        if (pEm->Move_cnt == 3) {
          pP_ptr = &pEm->pSin_parts_ptr[10];
          Sv.vx = blo[pEm->Routine_1 & 1][0];
          Sv.vy = blo[pEm->Routine_1 & 1][1];
          Sv.vz = blo[pEm->Routine_1 & 1][2];
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, pEm->Cdir_y + Rnd() * 2 - 0x100 + (pEm->Routine_1 & 1) * ANG_180),
                      &pP_ptr->Workm, &Sv, 0);
        }
      }
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      Joint_move2(pEm, Kan, Seq, 0x800);
      break;
    case 4:
      SET_MOTION_W(pEm, mot[pEm->Routine_1 - 2] + 0x70002);
      pEm->Routine_2 = 5;
    case 5:
      x = pEm->Pos_x;
      z = pEm->Pos_z;
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - x)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - z)) >> 3;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 6:
      SET_MOTION(pEm, 9, 0, 0, 0);
      pEm->Routine_2 = 7;
      if (pEm->Routine_1 & 1) {
        pEm->Cdir_y += ANG_180;
        pEm->Timer0 = ANG_180;
      }
    case 7:
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg &= ~NECK_FORWARD;
      pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pAi->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      pEm->Damage_cnt = 3;
      pEm->Be_flg |= BE_SHOVE;
      break;
  }
}

void Pldie_Em110(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  (*Em10_pldie[pEm->Routine_1])(pEm, Kan, Seq);
  if (pEm->Water) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pP_ptr->Workm.t[1] - 500 < pEm->Water && (pEm->Move_cnt & 7) == 1) {
      Em10_water(pEm);
    }
  }
}

void Em10_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  uchar Ofs;
  uchar mot[2] = {13, 15};
  ENEMY_WORK *pAi;
  SVECTOR Sv;

  pAi = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, mot[pEm->Routine_1] + 0xf0000);
      Sway_set(pEm, 200, 20, pEm->Slope);
      pEm->Routine_2 = 1;
      pEm->Timer0 = ANG_180;
      if (pEm->Routine_1 & 1) {
        pEm->Timer0 = 0;
      }
      pEm->Neck_flg |= NECK_OFF;
      Snd_se_stad(0x10003, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Neck_flg |= NECK_FORWARD;
      Ofs = 0;
      Ofs = 15;
      Rumble_ramp(33, 50, 150, 0);
      Rumble_set(8, 250, 33 - Ofs);
      Rumble_pulse(50, 65 - Ofs);
      Rumble_set(6, 250, 75 - Ofs);
      Rumble_set(6, 250, 86 - Ofs);
      Rumble_set(6, 250, 115 - Ofs);
      Rumble_ramp(90, 250, 0, 121 - Ofs);
    case 1:
      pEm->Cdir_y += pEm->Timer0;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= pEm->Timer0;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x100);
      if (!Blood_off_ck()) {
        if (pEm->Move_cnt > 40 && pEm->Move_cnt < 99 && !(pEm->Move_cnt & 1)) {
          pP_ptr = &pEm->pSin_parts_ptr[1];
          Sv.vx = 0;
          Sv.vy = 0;
          Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 8 + 0xbd0, Rnd() * 16 * 1), &pP_ptr->Workm, &Sv, 0);
        }
        if (pEm->Move_cnt == 50) {
          pP_ptr = &pEm->pSin_parts_ptr[1];
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x20;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
          pP_ptr = pEm->pSin_parts_ptr;
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x20;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
          pP_ptr = &pEm->pSin_parts_ptr[2];
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x20;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
          pP_ptr = &pEm->pSin_parts_ptr[5];
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x20;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
        }
        if (pEm->Move_cnt >= 100 && pEm->Move_cnt <= 104) {
          pP_ptr = &pEm->pSin_parts_ptr[1];
          Sv.vx = 0;
          Sv.vy = 0;
          Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
          pP_ptr = &pEm->pSin_parts_ptr[1];
          Sv.vx = 0;
          Sv.vy = 0;
          Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1BD0, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
        }
      }
      break;
    case 2:
      pEm->Routine_2 = 3;
      pEm->Move_no++;
      pEm->Move_cnt = 0;
      pEm->Life = -0x8000;
    case 3:
      pEm->Hokan_flg = 10;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x100);
      break;
    case 4:
      pEm->Routine_2 = 5;
      pEm->Timer3 = (Rnd() & 0x1f) + 3;
    case 5:
      if (pEm->Timer3-- == 0) {
        pEm->Routine_2 = 3;
      }
      break;
    case 6:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em10_Kahannsin_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong *pKage;
  short Ground0;
  short Ground1;
  ulong Ret;
  short Tmp;
  SVECTOR Spd;
  SVECTOR Sv;
  MATRIX M;
  JOINT_P Jp = {0, 0, 0, 0, 0x7f00};

  Ground0 = Ground0 = Ground0 = Ground0;
  Ret = 0;
  switch (EM10_FP(pEm)->Kahan_r0) {
    case 0:
      EM10_FP(pEm)->K_move_no = EM10_FP(pEm)->Walk_no;
      EM10_FP(pEm)->K_move_cnt = 0;
      EM10_FP(pEm)->K_hokan_flg = 7;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pEm->Workm.t[0] = pP_ptr->Workm.t[0];
      pEm->Workm.t[2] = pP_ptr->Workm.t[2];
      EM10_FP(pEm)->Kahan_r0 = 1;
      EM10_FP(pEm)->K_dir_y = pEm->Cdir_y;
      EM10_FP(pEm)->K_timer0 = (Rnd() & 0x1f) + 20;
      Kage_work_set(&EM10_FP(pEm)->pK_kage, 0, 0x2bc01f4, 0, pEm->Workm.t);
    case 1:
      Jp.Move_no = EM10_FP(pEm)->K_move_no;
      Jp.Move_cnt = EM10_FP(pEm)->K_move_cnt;
      Jp.Hokan_flg = EM10_FP(pEm)->K_hokan_flg;
      Joint_move_p(&Jp, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
      EM10_FP(pEm)->K_move_no = Jp.Move_no;
      EM10_FP(pEm)->K_move_cnt = Jp.Move_cnt;
      EM10_FP(pEm)->K_hokan_flg = Jp.Hokan_flg;
      Spd.vx = 0;
      Spd.vy = EM10_FP(pEm)->K_dir_y;
      Spd.vz = 0;
      RotMatrix(&Spd, &M);
      Spd.vx = (Rnd() & 7) + 10;
      Spd.vy = 0;
      ApplyMatrixSV(&M, &Spd, &Sv);
      Ground0 = Sca_get_ground((VECTOR *)pEm->Workm.t, 500, 0x200, 1);
      pEm->Workm.t[0] += Sv.vx;
      pEm->Workm.t[2] += Sv.vz;
      Ground1 = Sca_get_ground((VECTOR *)pEm->Workm.t, 500, 0x200, 1);
      if (Ground0 != Ground1) {
        pEm->Workm.t[0] -= Sv.vx;
        pEm->Workm.t[2] -= Sv.vz;
      }
      MulKage((KAGE_WORK *)EM10_FP(pEm)->pK_kage, Ground0, EM10_FP(pEm)->K_dir_y, 0);
      if (EM10_FP(pEm)->K_timer0-- == 0) {
        EM10_FP(pEm)->Kahan_r0 = 2;
      }
      break;
    case 2:
      EM10_FP(pEm)->K_move_no = 2;
      EM10_FP(pEm)->K_move_cnt = 0;
      EM10_FP(pEm)->K_hokan_flg = 7;
      EM10_FP(pEm)->Kahan_r0 = 3;
    case 3:
      Jp.Move_no = EM10_FP(pEm)->K_move_no;
      Jp.Move_cnt = EM10_FP(pEm)->K_move_cnt;
      Jp.Hokan_flg = EM10_FP(pEm)->K_hokan_flg;
      Ret = Joint_move_p(&Jp, Kan, Seq, 0x200);
      EM10_FP(pEm)->Kahan_r0 += Ret & 1;
      EM10_FP(pEm)->K_move_no = Jp.Move_no;
      EM10_FP(pEm)->K_move_cnt = Jp.Move_cnt;
      EM10_FP(pEm)->K_hokan_flg = Jp.Hokan_flg;
      Spd.vx = 0;
      Spd.vy = EM10_FP(pEm)->K_dir_y;
      Spd.vz = 0;
      RotMatrix(&Spd, &M);
      Spd.vx = 30;
      Spd.vy = 0;
      ApplyMatrixSV(&M, &Spd, &Sv);
      Ground0 = Sca_get_ground((VECTOR *)pEm->Workm.t, 500, 0x200, 1);
      pEm->Workm.t[0] += Sv.vx;
      pEm->Workm.t[2] += Sv.vz;
      Ground1 = Sca_get_ground((VECTOR *)pEm->Workm.t, 500, 0x200, 1);
      if (Ground0 != Ground1) {
        pEm->Workm.t[0] -= Sv.vx;
        pEm->Workm.t[2] -= Sv.vz;
      }
      MulKage((KAGE_WORK *)EM10_FP(pEm)->pK_kage, Ground0, EM10_FP(pEm)->K_dir_y, 0);
      break;
    case 4:
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg |= PBE_KEEP_WORKM;
      EM10_FP(pEm)->Kahan_r0 = 5;
      EM10_FP(pEm)->K_move_no = 23;
      EM10_FP(pEm)->K_move_cnt = 0;
      EM10_FP(pEm)->K_hokan_flg = 7;
      EM10_FP(pEm)->K_timer0 = (Rnd() & 0x1f) + 10;
      pKage = EM10_FP(pEm)->pK_kage;
      pKage[7] &= Swap32(0xff000000);
      pKage[7] |= Swap32(0x808010);
      pKage[17] &= Swap32(0xff000000);
      pKage[17] |= Swap32(0x808010);
      if (Rnd() & 1) {
        EM10_FP(pEm)->Kahan_r0 = 8;
        return;
      }
    case 5:
      Jp.Move_no = EM10_FP(pEm)->K_move_no;
      Jp.Move_cnt = EM10_FP(pEm)->K_move_cnt;
      Jp.Hokan_flg = EM10_FP(pEm)->K_hokan_flg;
      EM10_FP(pEm)->Kahan_r0 += Joint_move_p(&Jp, Kan, Seq, 0x200);
      EM10_FP(pEm)->K_move_no = Jp.Move_no;
      EM10_FP(pEm)->K_move_cnt = Jp.Move_cnt;
      EM10_FP(pEm)->K_hokan_flg = Jp.Hokan_flg;
      break;
    case 6:
      EM10_FP(pEm)->K_timer0 = (Rnd() & 0x1f) + 60;
      EM10_FP(pEm)->Kahan_r0 = 7;
      if (!(Rnd() & 0xf)) {
        EM10_FP(pEm)->Kahan_r0 = 8;
        return;
      }
    case 7:
      Jp.Move_no = EM10_FP(pEm)->K_move_no;
      Jp.Move_cnt = 0;
      Jp.Hokan_flg = 0;
      Joint_move_p(&Jp, Kan, Seq, 0x200);
      if (EM10_FP(pEm)->K_timer0-- == 0) {
        EM10_FP(pEm)->Kahan_r0 = 5;
      }
      break;
    case 8:
      Jp.Move_no = EM10_FP(pEm)->K_move_no;
      Jp.Move_cnt = 0;
      Jp.Hokan_flg = 0;
      Joint_move_p(&Jp, Kan, Seq, 0x200);
      break;
  }
  if (EM10_FP(pEm)->Kahan_r0 < 4) {
    pP_ptr = pEm->pSin_parts_ptr;
    Tmp = pEm->Cdir_y;
    pEm->Cdir_y = EM10_FP(pEm)->K_dir_y;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    pEm->Cdir_y = Tmp;
    MulMatrix0((MATRIX *)pEm->M, &Jp.P0_m, &pEm->Workm);
    pEm->Workm.t[1] = Jp.P0_m.t[1] + EM10_FP(pEm)->Ground;
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr[0].Be_flg2 |= BE2_DRAW;
  pP_ptr[1].Be_flg2 |= BE2_DRAW;
  pP_ptr[2].Be_flg2 |= BE2_DRAW;
  pP_ptr[3].Be_flg2 |= BE2_DRAW;
  pP_ptr[4].Be_flg2 |= BE2_DRAW;
  pP_ptr[5].Be_flg2 |= BE2_DRAW;
  pP_ptr[6].Be_flg2 |= BE2_DRAW;
  if (!Hit_ck_point4((VECTOR *)pEm->Workm.t, G.Cccut)) {
    pP_ptr[0].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[1].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[2].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[3].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[4].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[5].Be_flg2 &= ~BE2_DRAW;
    pP_ptr[6].Be_flg2 &= ~BE2_DRAW;
  }
}

void Em10_Kubigoro(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short Ground;
  VECTOR *pV;
  short Ground0;
  SVECTOR Sv = {300, -300, 0, 0};
  VECTOR Tv0;
  MATRIX M;

  pP = pEm->pSin_parts_ptr + 1;
  if (EM10_FP(pEm)->Etc_flg & EM10_ETC_HEAD_OFF) {
    pEm->Neck_flg = NECK_OFF;
    pP->Be_flg |= (PBE_KEEP_WORKM | PBE_CUT_CK);
    EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_HEAD_OFF;
    EM10_FP(pEm)->Etc_flg |= EM10_ETC_HEAD_ROLL;
    M = IDMATRIX;
    RotMatrixY(pEm->Cdir_y + ANG_180, &M);
    ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pP->Old_x);
    pP->Timer1 = 2;
  }
  M = IDMATRIX;
  RotMatrixZ(128, &M);
  RotMatrixX(64, &M);
  CompM(&pP->Workm, &M, &pP->Workm);
  pV = (VECTOR *)pP->Workm.t;
  Tv0 = *pV;
  Ground0 = Sca_get_ground(pV, 100, 0x2000, 1);
  pP->Workm.t[0] += pP->Old_x;
  pP->Workm.t[1] += pP->Old_y;
  pP->Workm.t[2] += pP->Old_z;
  Ground = Sca_get_ground(pV, 100, 0x2000, 1);
  if (Ground0 > Ground) {
    *(VECTOR *)pP->Workm.t = Tv0;
    Ground = Ground0;
    pP->Old_x *= -1;
    pP->Old_z *= -1;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x3E8, Rnd() << 4), &pP->Workm, 0, 0);
    if (pP->Timer1-- == 0) {
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_HEAD_ROLL;
      pP->Be_flg = 0;
      Esp_kill(0x305, &pP->Workm);
      return;
    }
  }
  pP->Old_y += 50;
  if (pP->Workm.t[1] > Ground - 200) {
    pP->Workm.t[1] = Ground - 200;
    pP->Old_x >>= 1;
    pP->Old_z >>= 1;
    pP->Old_y >>= 2;
    pP->Old_y *= -1;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x3E8, Rnd() << 4), &pP->Workm, 0, 0);
    Snd_se_enem(9, pEm);
    if (pP->Timer1-- == 0) {
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_HEAD_ROLL;
      pP->Be_flg = 0;
      Esp_kill(0x305, &pP->Workm);
    }
  }
}

void Em10_ude_down(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;

  pP = &(pEm->pSin_parts_ptr + 2)[(EM10_FP(pEm)->Ude_flg >> 1) * 3];
  switch (EM10_FP(pEm)->Ude_down_r0) {
    case 0:
      break;
    case 1:
      pP->Be_flg |= PBE_KEEP_M;
      pP[2].Be_flg |= PBE_KEEP_M;
      pP->pSuper = &PL->pSin_parts_ptr->Workm;
      pP->pOya_parts = (ulong *)PL->pSin_parts_ptr;
      MulLMatrix(&PL->pSin_parts_ptr->Workm, &pP->Workm, (MATRIX *)pP->M);
      MulLMatrix(&PL->pSin_parts_ptr->Workm, &pP[2].Workm, &M);
      EM10_FP(pEm)->U_pos_x = M.t[0] >> 1;
      EM10_FP(pEm)->U_pos_y = M.t[1] + 200;
      EM10_FP(pEm)->U_pos_z = M.t[2] >> 1;
      EM10_FP(pEm)->Ude_down_r0 = 2;
      EM10_FP(pEm)->Ude_down = 90;
      Snd_se_enem(11, pEm);
      if (SquareRoot0(EM10_FP(pEm)->U_pos_x * EM10_FP(pEm)->U_pos_x +
                      EM10_FP(pEm)->U_pos_z * EM10_FP(pEm)->U_pos_z) > 800) {
        EM10_FP(pEm)->Ude_down_r0 = 3;
        break;
      }
    case 2:
      if (EM10_FP(pEm)->Ude_down-- == 0) {
        EM10_FP(pEm)->Ude_down_r0 = 3;
      }
      MulLMatrix(&PL->pSin_parts_ptr->Workm, &pP[2].Workm, &M);
      pP->Pos_x += EM10_FP(pEm)->U_pos_x - M.t[0];
      pP->Pos_y += EM10_FP(pEm)->U_pos_y - M.t[1];
      pP->Pos_z += EM10_FP(pEm)->U_pos_z - M.t[2];
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = (Rnd() & 7) * (1 - (EM10_FP(pEm)->Ude_down & 1) * 2) - 12;
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP->M, &M);
      if (!(EM10_FP(pEm)->Ude_down & 3)) {
        Esp_call(ESP_BIT(0, 0, Rnd() & 1, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0xc18, pEm->Cdir_y), &pP->Workm, 0, 0);
        Sv.vx = 0;
        Sv.vy = -500;
        Sv.vz = (EM10_FP(pEm)->Ude_flg >> 1) * 500 - 250;
        pP = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() & 1) + 0xc18, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      }
      break;
    case 3:
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = pEm->Cdir_y + ANG_180;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = -20;
      pP->Timer1 = 30;
      pP->Old_x2 = 0;
      pP->Old_y2 = PL->Cdir_y + ((~EM10_FP(pEm)->Ude_flg & 1) << 11);
      pP->Old_z2 = -0x400;
      EM10_FP(pEm)->Ude_down_r0 = 4;
      break;
    case 4:
      break;
  }
}

ushort Em10_walk_rnd[32] = {
  0x00BE, 0x8032, 0x0096, 0x8040, 0x006E, 0x8040, 0x00B4, 0x8034,
  0x008C, 0x8034, 0x0078, 0x803A, 0x0096, 0x804E, 0x008C, 0x8032,
  0x0096, 0x803E, 0x0096, 0x8048, 0x006E, 0x8046, 0x0078, 0x804A,
  0x00B4, 0x8022, 0x006E, 0x8034, 0x00C8, 0x8042, 0x00B4, 0x8042,
};

void Em10_mv00_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1300);
  if (!(pEm->Type & EM10_TYPE_STAY)) {
    if (LL < 5000 && !Dir0 && pEm->Status_flg & ACT_SEE_PL) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
    }
    if (Dir1 && LL < 2000 && !pPl->Damage_cnt && !EM10_FP(pEm)->Atk_wait) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
    }
  }
}

void Em10_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = Rnd() + 60;
      pEm->Move_cnt = (Rnd() & 0xf) << 1;
      Spd_get(pEm, Kan, Seq, 0);
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        if (!pEm->Move_no) {
          if (!(Rnd() & 0xf)) {
            SET_MOTION(pEm, 0x12, 0, 0x1F, 0);
            if (!EM10_FP(pEm)->Dam_s && Rnd() & 1) {
              Snd_se_enem(14, pEm);
              EM10_FP(pEm)->Dam_s = 150;
            }
          }
        } else {
          SET_MOTION(pEm, 0, 0, 0x1F, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      if (!(pEm->Type & EM10_TYPE_STAY)) {
        if (!pEm->Timer0 && (long)pEm->L_pl < 5000 && pEm->Status_flg & ACT_SEE_PL) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        }
        if (pEm->Type & EM10_TYPE_SEEK && !pEm->Timer0) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        }
      }
      if (pEm->Timer0) {
        pEm->Timer0--;
      }
      break;
  }
}

void Em10_mv01_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1300);
  if (!EM10_FP(pEm)->Poison_wait && (pEm->L_spl & 0xc0000000) && (long)(pEm->L_spl & 0x3fffffff) < 1500 &&
      !Goto01_ck(pEm, pEm->Dir_spl, 0x100)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
    return;
  }
  if (!EM10_FP(pEm)->Poison_wait && !Dir0 && LL < 1500 && pEm->Pos_y != pPl->Pos_y && !pPl->Damage_cnt &&
      !(pEm->Status_flg & EM10_ACT_NO_VOMIT)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
  }
  if (!Dir0 && LL < 1200 && !pPl->Damage_cnt && pEm->nFloor == pPl->nFloor &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_GRAB, 0, 0);
    if (pPl->Be_flg & BE_SHOVE) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_SHOVED, 0, 0);
    }
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
  if (Dir1 && LL < 2000 && !pPl->Damage_cnt && !EM10_FP(pEm)->Atk_wait) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
  }
}

void Em10_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  short Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, EM10_FP(pEm)->Walk_no + 0x1f0000);
      pEm->Routine_2 = 1;
      pEm->Timer1 = (Rnd() >> 3) + 100;
      pEm->Timer2 = (Rnd() & 0xf) + 30;
      pEm->Timer3 = (Rnd() & 0xf) << 1;
      pEm->Timer0 = (Em10_walk_rnd[pEm->Timer3] & 0x7fff) + (Rnd() & 0x3f);
      pEm->Move_cnt = Rnd() & 0x1f;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Spd_x = 0;
    case 1:
      if (pEm->Timer0-- == 0) {
        if (++pEm->Timer3 > 31) {
          pEm->Timer3 = 0;
        }
        pEm->Timer0 = (Em10_walk_rnd[pEm->Timer3] & 0x7fff) + (Rnd() & 0x1f);
        pEm->Cdir_y -= 16 - (Rnd() & 1) * 32;
      }
      if ((long)pEm->L_pl > 5000) {
        Dir = 8 - (Em10_walk_rnd[pEm->Timer3] >> 15) * 16;
      } else {
        Dir = 8;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Dir);
      if (pEm->Timer2-- == 0) {
        pEm->Timer2 = (Rnd() & 0xf) + 30;
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 24);
        if (!EM10_FP(pEm)->Dam_s) {
          if (!(Rnd() & 0x1f)) {
            Snd_se_enem(13, pEm);
            EM10_FP(pEm)->Dam_s = 150;
          } else if (!(Rnd() & 0x1f)) {
            Snd_se_enem(14, pEm);
            EM10_FP(pEm)->Dam_s = 150;
          }
        }
      }
      if ((long)pEm->L_pl < 3000) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Dir << 1);
      }
      Spd = pEm->Spd_x;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x80);
      pEm->Spd_x += pEm->Spd_x * 3 / 10 + 3;
      pEm->Spd_x = pEm->Spd_x - (pEm->Hokan_flg * (pEm->Spd_x - Spd) >> 5);
      Add_speedXZ(pEm, 0);
      pEm->Timer1--;
      if (!pEm->Timer1) {
        pEm->Timer1 = (Rnd() >> 3) + 100;
        if (!(Rnd() & 3) && (long)pEm->L_pl < 5000) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
      }
      if ((long)pEm->L_pl < 4000 && !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, ANG_90) && !(PL->Damage_cnt & DAMAGE_LOCK)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FAST) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
      }
  }
}

void Em10_mv02_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1300);
  if (!EM10_FP(pEm)->Poison_wait && (pEm->L_spl & 0xc0000000) && (long)(pEm->L_spl & 0x3fffffff) < 2000 &&
      !Goto01_ck(pEm, pEm->Dir_spl, 0x100)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
    return;
  }
  if (!EM10_FP(pEm)->Poison_wait && !Dir0 && LL < 2000 && pEm->Pos_y != pPl->Pos_y && !pPl->Damage_cnt &&
      !(pEm->Status_flg & EM10_ACT_NO_VOMIT)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
  }
  if (!Dir0 && LL < 1200 && !pPl->Damage_cnt && pEm->nFloor == pPl->nFloor &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_GRAB, 0, 0);
    if (pPl->Be_flg & BE_SHOVE) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_SHOVED, 0, 0);
    }
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
  if (Dir1 && LL < 2000 && !pPl->Damage_cnt && !EM10_FP(pEm)->Atk_wait) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
  }
}

void Em10_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  short Spd;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, EM10_FP(pEm)->Chase_no + 0x1f0000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0x7f) + 300;
      if (!EM10_FP(pEm)->Dam_s) {
        if (!(Rnd() & 1)) {
          Snd_se_enem(13, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Move_cnt = Rnd() & 0x1f;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Spd_x = 0;
      pEm->Timer1 = (Rnd() & 0x1f) + 45;
      pEm->Timer2 = 0;
      pEm->Timer3 = (Rnd() & 0xf) + 8;
    case 1:
      if (!pEm->Timer2) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Timer3);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -16);
        pEm->Timer2--;
      }
      if (pEm->Sca_info & SCAF_HIT && pEm->Timer1-- == 0) {
        pEm->Timer1 = (Rnd() & 0x1f) + 45;
        pEm->Timer2 = (Rnd() & 0x1f) + 45;
      }
      if (!pEm->Move_cnt && (Rnd() & 7) == 1) {
        pEm->Timer2 = (Rnd() & 0x1f) + 15;
      }
      Spd = pEm->Spd_x;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x80);
      pEm->Spd_x += pEm->Spd_x * 3 / 10 + 3;
      pEm->Spd_x = pEm->Spd_x - (pEm->Hokan_flg * (pEm->Spd_x - Spd) >> 5);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0 || (pPl->Damage_cnt && (long)pEm->L_pl < 3000)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        if (!pPl->Damage_cnt && (long)pEm->L_pl > 4000 && (Rnd() & 7) == 2) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
      }
  }
}

void Em10_mv03_br(ENEMY_WORK *pEm) {
}

void Em10_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv03_type[4][2] = {{12, 12}, {15, 15}, {12, 12}, {15, 15}};
  SVECTOR Sv;
  ENEMY_WORK *pPl = PL;
  uchar Em10_mv03_atck[4][2] = {{16, 20}, {1, 5}, {16, 30}, {1, 10}};
  PARTS_W *pP_ptr;
  ENEMY_WORK *pT;
  ulong Flg;
  ulong Life_ck;
  ulong Down;
  short Old_x;
  short Old_z;

  Flg = pEm->Type & EM10_TYPE_CRAWL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Em10_mv03_type[Flg][0] + 0xf0000);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      Sway_set(pEm, 200, 20, pEm->Slope);
      SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 8 | RT_EM_DAMAGE);
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      pPl->Be_flg |= BE_GRAB;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(13, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      Rumble_ramp(20, 0, 250, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      if (Flg & 1) {
        pPl->Routine_1 += 2;
        pEm->Damage_cnt |= DAMAGE_LOCK;
      }
    case 1:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_MOTION_W(pEm, Em10_mv03_type[Flg][0] + 1);
      pEm->Routine_2 = 3;
      pEm->Timer0 = 148;
      if (G.Room_enemy_flg & ROOM_EM10_HANARE) {
        pEm->Timer0 = 74;
      }
    case 3:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer0 -= Gacha_ch() * 5 + 2;
      if (pEm->Timer0 < 0) {
        pEm->Routine_2 = 4;
        pPl->Routine_2 = 4;
      }
      if (pEm->Move_cnt == Em10_mv03_atck[Flg][0]) {
        Rumble_set(6, 250, 0);
        Rumble_pulse(10, 0);
        Rumble_set(4, 250, 15);
        Rumble_pulse(4, 13);
        Snd_se_enem((Rnd() & 1) + 4, pEm);
        Life_ck = Pl_life_down(Em10_mv03_atck[Flg][1], Flg & 1);
        if (Life_ck & 1) {
          pEm->Routine_2 = 4;
          pPl->Routine_2 = 4;
          pPl->Timer2 = 1;
        }
        if (Life_ck & 2) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_KILL, 0, 0);
          SET_ROUTINE_W(PL, Cdir_ck(pEm, pPl) << 8 | RT_EM_DIE);
        }
      }
      break;
    case 4:
      SET_MOTION_W(pEm, Em10_mv03_type[Flg][0] + 0x70000 + 2);
      pEm->Routine_2 = 5;
      pEm->Timer0 = 0;
      pEm->Timer2 = 0;
      Rumble_set(4, 250, 10);
    case 5:
      Old_x = pEm->Pos_x;
      Old_z = pEm->Pos_z;
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Old_x)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Old_z)) >> 3;
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      if (Flg & 1) {
        if (pPl->Id > 7) {
          if (pEm->Move_cnt == 22) {
            if (Head_lost_ck()) {
              pP_ptr = &pEm->pSin_parts_ptr[1];
              pP_ptr->Be_flg2 |= BE2_BOMB;
              pP_ptr->Be_flg |= PBE_KEEP_WORKM;
              BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y;
              BOMB_FP(pP_ptr)->Cnt0 = 0;
              BOMB_FP(pP_ptr)->V0_z = 0;
              BOMB_FP(pP_ptr)->V0_y = 0;
              BOMB_FP(pP_ptr)->G = 0;
              BOMB_FP(pP_ptr)->Gxz = 0;
              pP_ptr->Poly_rgb = 0x101040;
            } else {
              pP_ptr = &pEm->pSin_parts_ptr[1];
              pEm->Neck_flg |= NECK_OFF;
              pP_ptr->Be_flg2 |= BE2_COLOR_CH;
              COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
              COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
            }
            pP_ptr = pEm->pSin_parts_ptr;
            Sv.vx = 0;
            Sv.vy = -600;
            Sv.vz = 0;
            if (!Blood_off_ck()) {
              Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
            }
            Snd_se_enem(2, pEm);
            Rumble_set(4, 250, 0);
          }
        } else if (pEm->Move_cnt == 28) {
          if (Head_lost_ck()) {
            EM10_FP(pEm)->Etc_flg |= EM10_ETC_HEAD_OFF;
          } else {
            pP_ptr = &pEm->pSin_parts_ptr[1];
            pEm->Neck_flg |= NECK_OFF;
            pP_ptr->Be_flg2 |= BE2_COLOR_CH;
            COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
            COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
          }
          Snd_se_enem(10, pEm);
          Rumble_set(4, 250, 0);
        }
        if (pEm->Move_cnt > 22 && pEm->Move_cnt < 42 && (pEm->Move_cnt & 1)) {
          pP_ptr = &pEm->pSin_parts_ptr[1];
          Sv.vx = 0;
          Sv.vy = 100;
          Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y + Rnd() * 4 - ANG_45), &pP_ptr->Workm, &Sv, 0);
        }
      }
      if (!(Flg & 1) && pEm->Move_cnt == 7) {
        pEm->Routine_2 = 7;
      }
      break;
    case 6:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      pEm->Life = -1;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      break;
    case 7:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 8;
    case 8:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Spd_x -= 10;
      Add_speedXZ(pEm, 0);
      Down = 0;
      if (pEm->Move_cnt == 22 && !(pEm->Status_flg & EM10_ACT_NO_DOWN) && (Rnd() & 3)) {
        Down = 1;
      }
      if (Down) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_DOWN, 0, 0);
        EM10_FP(pEm)->Dm_cnt = (Rnd() & 0xf) + 16;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_PUSHED;
        pEm->Timer2 = 1;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
        SET_MOTION_W(pEm, ((pEm->Timer2 * 10 + 10) << 8) + 0xf0000 + 3);
        pEm->Routine_2 = 1;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_DOWN;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_LYING;
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EM10_FP(pEm)->Dm_r0 = 0;
        pEm->Timer3 = 0;
        pEm->Type |= TYPE_NO_TARGET;
        if (Rnd() & 1) {
          Snd_se_enem(12, pEm);
        } else {
          Snd_se_enem(15, pEm);
        }
        pEm->Timer0 = 1;
        if (!(G.Room_enemy_flg & ROOM_EM10_HANARE)) {
          EM10_FP(pEm)->Hanare_cnt = 150;
          G.Room_enemy_flg |= ROOM_EM10_HANARE;
        }
        return;
      } else if (pEm->Move_cnt > 4 && pEm->Move_cnt < 25 && pEm->At_em_no != 0xff) {
        pT = G.pEnemy[pEm->At_em_no];
        if ((pT->Id & 0x70) == 0x10 && pT->Life >= 0 && !(pT->Type & EM10_TYPE_CRAWL) && !pT->Damage_cnt &&
            !(EM10_FP(pT)->Etc_flg & EM10_ETC_PUSHED) && !(pT->Type & TYPE_NO_TARGET)) {
          SET_ROUTINE(pT, RT_MOVE, EM10_MV_PUSHED, 0, 0);
          pT->Timer3 = Cdir_ck(pEm, pT);
          Snd_se_enem(6, pEm);
        }
      }
      break;
    case 9:
      pEm->Be_flg |= BE_SWAY_RETURN;
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      if (!(G.Room_enemy_flg & ROOM_EM10_HANARE)) {
        EM10_FP(pEm)->Hanare_cnt = 150;
        G.Room_enemy_flg |= ROOM_EM10_HANARE;
      }
      break;
  }
}

void Em10_mv04_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  PARTS_W *pP_ptr;
  ulong Flg;
  short Dir;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  Dir = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Flg = 0;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  if (pP_ptr->Workm.t[1] > pPl->Pos_y - 400 && pP_ptr->Workm.t[1] < pPl->Pos_y + 200) {
    Flg = 1;
  }
  if (Dir == 0 && LL < 1300 && !pPl->Damage_cnt && (pEm->nFloor == pPl->nFloor || Flg) &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_GRAB, 0, 0);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    Sway_set(pEm, 400, 40, pEm->Slope);
  } else {
    pEm->Be_flg |= BE_SWAY_RETURN;
  }
}

void Em10_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 7) + 7;
      pEm->Move_cnt = Rnd() & 0xf;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Timer1 = 0;
    case 1:
      if (pEm->Spd_x > 20) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 24);
        if (pEm->Timer0-- == 0) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 24);
          pEm->Timer0 = (Rnd() & 7) + 7;
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 150) {
          pEm->Routine_2 = 2;
          pEm->Timer0 = (Rnd() & 7) + 7;
        }
      }
      break;
    case 2:
      if (pEm->Spd_x > 20) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -24);
        if (pEm->Timer0-- == 0) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -24);
          pEm->Timer0 = (Rnd() & 7) + 7;
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer1-- == 0) {
        pEm->Routine_2 = 1;
        pEm->Timer0 = (Rnd() & 7) + 7;
      }
      break;
  }
}

void Em10_mv05_br(ENEMY_WORK *pEm) {
}

void Em10_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv05_type[4][2] = {{12, 12}, {15, 15}, {12, 12}, {15, 15}};
  ENEMY_WORK *pPl = PL;
  uchar Em10_mv05_atck[4][2] = {{16, 20}, {1, 5}, {16, 30}, {1, 10}};
  ulong Flg;

  Flg = pEm->Type & EM10_TYPE_CRAWL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Em10_mv05_type[Flg][0] + 0xf0000);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pPl->Damage_cnt |= DAMAGE_LOCK;
      pPl->Routine_0 = RT_MOVE;
      pPl->Routine_1 = PL_MV_SHOVE;
      pPl->Routine_2 = 0;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(13, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    case 1:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_MOTION_W(pEm, Em10_mv05_type[Flg][0] + 1);
      pEm->Routine_2 = 3;
      pEm->Timer0 = 13;
    case 3:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      }
      break;
  }
}

void Em10_mv06_br(ENEMY_WORK *pEm) {
}

void Em10_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv06_mot[3][2] = {{1, 3}, {24, 23}, {9, 10}};
  ushort Em10_mv06_timer[16] = {100, 30, 200, 160, 10, 40, 150, 50, 150, 60, 35, 110, 30, 180, 50, 300};
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer2 = Rnd() & 1;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      if (pEm->Timer2) {
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      }
      SET_MOTION_W(pEm, Em10_mv06_mot[0][pEm->Timer2] + (((pEm->Timer2 * 5 + 10) << 8) + 0xf0000));
      pEm->Routine_2 = 1;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_DOWN;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_LYING;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM10_FP(pEm)->Dm_r0 = 0;
      pEm->Timer3 = 0;
      pEm->Type |= TYPE_NO_TARGET;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(12, pEm);
        } else {
          Snd_se_enem(15, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Timer0 = 0;
    case 1:
      Sway_set(pEm, 400, 80, pEm->Slope);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      if (!pEm->Hokan_flg || pEm->Timer0) {
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      break;
    case 2:
      pEm->Routine_2 = 3;
      SET_MOTION_W(pEm, Em10_mv06_mot[1][pEm->Timer2] + 0xf0000);
      pEm->Timer1 = Em10_mv06_timer[Rnd() >> (Rnd() & 3) & 0xf] + (Rnd() & 0xf);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Spd_x = Rnd() & 3;
      pEm->At_d = 100;
      pEm->At_w = 100;
    case 3:
      if (!pEm->Spd_x) {
        pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      }
      if (pEm->Timer1-- == 0) {
        pEm->Routine_2 = 6;
      }
      break;
    case 4:
      pEm->Timer0 = (Rnd() & 0xf) + 3;
      pEm->Routine_2 = 5;
    case 5:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
      }
      if (pEm->Timer1-- == 0) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      SET_MOTION_W(pEm, Em10_mv06_mot[2][pEm->Timer2] + 0xf0000);
      pEm->Routine_2 = 7;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_GET_UP;
      EM10_FP(pEm)->Mot_dm = 1;
      if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
        EM10_FP(pEm)->Mot_dm = 0;
      }
      if (pEm->Timer3 == 1 && pEm->Damage_no != 26) {
        pP_ptr = pEm->pSin_parts_ptr;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1F40, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
      }
      if (!EM10_FP(pEm)->Dam_s && !(Rnd() & 3)) {
        Snd_se_enem(14, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_LYING;
      pEm->Damage_flg |= DMGF_NO_HIGH;
    case 7:
      if (pEm->Move_cnt < 55) {
        Sway_set(pEm, 400, 80, pEm->Slope);
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        pEm->Routine_2 = 8;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_DOWN;
      }
      pEm->At_d += 10;
      pEm->At_w += 10;
      if (pEm->At_d > 500) {
        pEm->At_d = 500;
        pEm->At_w = 500;
      }
      if (pEm->Move_cnt == 55) {
        pEm->Damage_flg &= ~DMGF_NO_HIGH;
        pEm->Be_flg |= BE_SWAY_RETURN;
        pEm->Sway_spd = 30;
      }
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      pEm->Type &= ~TYPE_NO_TARGET;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_DOWN;
      pEm->At_d = 500;
      pEm->At_w = 500;
      break;
  }
}

void Em10_mv07_br(ENEMY_WORK *pEm) {
}

void Em10_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_OFF;
      pEm->At_d = 100;
      pEm->At_w = 100;
    case 1:
      if (!(pEm->Type & TYPE_SCE)) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      if (!pEm->Sce_free0) {
        SET_MOTION_W(pEm, ((Rnd() & 0xf) << 8) + 0xf0000 + 9);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
          SET_MOTION_W(pEm, ((Rnd() & 0xf) << 8) + 0xf0000 + 10);
        }
      } else {
        SET_MOTION_W(pEm, (pEm->Sce_free0 << 8) + 0xf0000 + 9);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
          SET_MOTION_W(pEm, (pEm->Sce_free0 << 8) + 0xf0000 + 10);
        }
      }
      pEm->Routine_2 = 3;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(12, pEm);
        } else if (Rnd() & 1) {
          Snd_se_enem(14, pEm);
        } else {
          Snd_se_enem(13, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_GET_UP;
      EM10_FP(pEm)->Mot_dm = 1;
      if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) {
        EM10_FP(pEm)->Mot_dm = 0;
      }
      pEm->Damage_flg |= DMGF_NO_HIGH;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        pEm->Routine_2 = 4;
      }
      pEm->At_d += 10;
      pEm->At_w += 10;
      if (pEm->At_d > 500) {
        pEm->At_d = 500;
        pEm->At_w = 500;
      }
      if (pEm->Move_cnt == 55) {
        pEm->Damage_flg &= ~DMGF_NO_HIGH;
      }
      break;
    case 4:
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
      pEm->Neck_flg &= ~NECK_OFF;
      pEm->At_d = 500;
      pEm->At_w = 500;
      break;
  }
}

void Em10_mv08_br(ENEMY_WORK *pEm) {
}

void Em10_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x19, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      Set_base_pos(PL, Kan, Seq, 0);
      if (Rnd() & 1) {
        Snd_se_enem(0xd, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
      pEm->Damage_cnt |= DAMAGE_LOCK;
    case 1:
      Null_pos_set_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_EAT, 0, 0);
      pEm->Type |= TYPE_SCE;
  }
}

void Em10_mv09_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir1;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  if (!Dir1 && LL < 1300 && !pPl->Damage_cnt && pEm->nFloor == pPl->nFloor &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_GRAB, 0, 0);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
}

void Em10_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em10_mv0a_br(ENEMY_WORK *pEm) {
}

void Em10_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv0a_mot[8] = {0x13, 0x14, 0x15, 0x13, 0x14, 0x15, 0x13, 0x14};
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION_W(pEm, Em10_mv0a_mot[Rnd() & 7] + 0x70000);
      pEm->Damage_cnt |= DAMAGE_LOCK;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_MOTION_W(pEm, Em10_mv0a_mot[Rnd() & 7] + 0x300);
      }
      if (!pEm->Hokan_flg) {
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        Sv.vx = 200;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x13D0, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
        Snd_se_enem((Rnd() & 1) + 4, pEm);
      }
      if (!(pEm->Type & TYPE_SCE)) {
        pEm->Routine_2 = 3;
      }
      break;
    case 2:
      SET_MOTION_W(pEm, Em10_mv0a_mot[Rnd() & 7] + 0x300);
      pEm->Routine_2 = 1;
      break;
    case 3:
      pEm->Routine_2 = 4;
      SET_MOTION(pEm, 0x16, 0, 0xF, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_GET_UP;
      EM10_FP(pEm)->Mot_dm = 2;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(0xe, pEm);
        } else if (Rnd() & 1) {
          Snd_se_enem(0xd, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        pEm->Routine_2 = 5;
      }
      break;
    case 5:
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
      break;
    case 6:
      pEm->Routine_2 = 7;
      SET_MOTION_W(pEm, ((Rnd() & 7) << 8) + 0xf0016);
    case 7:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x10100);
      break;
    case 8:
      pEm->Routine_2 = 0;
      break;
  }
}

void Em10_mv0b_br(ENEMY_WORK *pEm) {
}

void Em10_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv0b_mot[2][2] = {{0x04, 0x04}, {0x05, 0x0E}};
  uchar Em10_mv06_mot[3][2] = {{0x01, 0x03}, {0x18, 0x17}, {0x09, 0x0A}};

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer2 = Rnd() & 1;
      SET_MOTION_W(pEm, Em10_mv0b_mot[pEm->Timer3][pEm->Timer2] + ((Rnd() & 3) << 8));
      if (pEm->Timer3 && pEm->Timer2) {
        pEm->Move_cnt = (Rnd() & 3) + 20;
      }
      pEm->Routine_2 = 1;
      pEm->Spd_x = 400;
      pEm->Spd_z = 0;
      pEm->Timer0 = pEm->Timer3 * 2048;
      pEm->Timer1 = 0;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_PUSHED;
      if (!EM10_FP(pEm)->Dam_s && (Rnd() & 1)) {
        Snd_se_enem(0xc, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
    case 1:
      Add_speedXZ(pEm, pEm->Timer0);
      pEm->Spd_x -= 30;
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
        pEm->Timer1++;
      }
      if (pEm->Timer1 == 1 && Rnd() >> (Rnd() & 3) & 7) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_DOWN, 0, 0);
        EM10_FP(pEm)->Dm_cnt = (Rnd() & 0xf) + 16;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_PUSHED;
        pEm->Timer2 = pEm->Timer3;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        if (pEm->Timer2) {
          EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
        }
        SET_MOTION_W(pEm, Em10_mv06_mot[0][pEm->Timer2] + (((pEm->Timer2 * 5 + 10) << 8) + 0xf0000));
        pEm->Routine_2 = 1;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_DOWN;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_LYING;
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EM10_FP(pEm)->Dm_r0 = 0;
        pEm->Timer3 = 0;
        pEm->Type |= TYPE_NO_TARGET;
        if (!EM10_FP(pEm)->Dam_s) {
          if (Rnd() & 1) {
            Snd_se_enem(0xc, pEm);
          } else {
            Snd_se_enem(0xf, pEm);
          }
          EM10_FP(pEm)->Dam_s = 150;
        }
        pEm->Timer0 = 0;
        break;
      }
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_PUSHED;
      break;
  }
}

void Em10_mv0c_br(ENEMY_WORK *pEm) {
}

void Em10_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

ushort Em10_mv0d_rnd[16] = {
  0x003C, 0x8008, 0x0028, 0x8007, 0x0037, 0x8009, 0x0050, 0x800A,
  0x0014, 0x8008, 0x0017, 0x8006, 0x003C, 0x800B, 0x0014, 0x8009,
};

void Em10_mv0d_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir1;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1300);
  if (!EM10_FP(pEm)->Poison_wait && (pEm->L_spl & 0xc0000000) && (long)(pEm->L_spl & 0x3fffffff) < 1500 &&
      !Goto01_ck(pEm, pEm->Dir_spl, 0x100)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
    return;
  }
  if (!EM10_FP(pEm)->Poison_wait && !Dir0 && LL < 1500 && pEm->Pos_y != pPl->Pos_y && !pPl->Damage_cnt &&
      !(pEm->Status_flg & EM10_ACT_NO_VOMIT)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_VOMIT, 0, 0);
  }
  if (!Dir0 && LL < 1100 && !pPl->Damage_cnt && pEm->nFloor == pPl->nFloor &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_GRAB, 0, 0);
    if (pPl->Be_flg & BE_SHOVE) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_SHOVED, 0, 0);
    }
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
}

void Em10_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  short Add;
  long LL;
  short Spd;

  pPl = PL;
  LL = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Rnd() & 1) + 0xf0006);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0x3f) + 300;
      if (!EM10_FP(pEm)->Dam_s) {
        if (!(Rnd() & 1)) {
          Snd_se_enem(0xd, pEm);
        } else {
          Snd_se_enem(0xe, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Move_cnt = Rnd() & 0xf;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Spd_x = 0;
      pEm->Timer3 = Rnd() & 0xf;
      pEm->Timer1 = Em10_mv0d_rnd[pEm->Timer3] & 0x7fff;
    case 1:
      if (pEm->Timer1-- == 0) {
        if (++pEm->Timer3 > 15) {
          pEm->Timer3 = 0;
        }
        pEm->Timer1 = Em10_mv0d_rnd[pEm->Timer3] & 0x7fff;
        pEm->Cdir_y -= 16 - ((Rnd() & 1) << 5);
      }
      Add = 32;
      if (Em10_mv0d_rnd[pEm->Timer3] & 0x8000) {
        Add = -32;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
      if (LL < 3000) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 48);
      }
      Spd = pEm->Spd_x;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 4;
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x100);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0 || (pPl->Damage_cnt && (long)pEm->L_pl < 3500)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      }
  }
}

void Em10_mv0e_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Dir;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  Dir = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  if (!Dir && LL < 1200 && !pPl->Damage_cnt && pEm->nFloor == pPl->nFloor &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, EM10_MV_GRAB, 0, 0);
    if (pPl->Be_flg & BE_SHOVE) {
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_SHOVED, 0, 0);
    }
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Damage_no = 0;
  }
}

void Em10_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1A, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      EM10_FP(pEm)->Atk_wait = (Rnd() & 0xf) + 70;
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(0xd, pEm);
        } else {
          Snd_se_enem(0xe, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Spd_x = 30;
      pEm->Spd_z = 0;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 212);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FAST) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em10_mv0f_br(ENEMY_WORK *pEm) {
}

void Em10_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 7) + 7;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x100);
      if (!(pEm->Type & TYPE_SCE)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
      }
  }
}

void Em10_mv10_br(ENEMY_WORK *pEm) {
}

void Em10_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x12, 0, 0xF, 0);
      pEm->Routine_2 = 1;
    case 1:
      if (pEm->Move_cnt == 20) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        Sv.vx = 300;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_POISON2), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
        Snd_se_enem(7, pEm);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        EM10_FP(pEm)->Poison_wait = 30;
      }
      Add_speedXZ(pEm, 0);
  }
}

EM10_ESP_REC Em10_mv11_esp[23] = {
  {0x0000, 0x00FF, 0x0190, 0xFCE0, 0x0000, 0x000B, 0x000B, 0x3000},
  {0x0000, 0x00FF, 0xFF38, 0xFDA8, 0x0000, 0x000B, 0x000B, 0x3000},
  {0x0002, 0x00FF, 0x01F4, 0xFE0C, 0x01F4, 0x000B, 0x000C, 0x2800},
  {0x0003, 0x00FF, 0x01F4, 0xFE0C, 0xFE0C, 0x000B, 0x000B, 0x2800},
  {0x0005, 0x00FF, 0xFE0C, 0xFE0C, 0x01F4, 0x000B, 0x000B, 0x2400},
  {0x0008, 0x00FF, 0xFE0C, 0xFE0C, 0xFE0C, 0x000B, 0x000C, 0x2400},
  {0x000A, 0x00EE, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000},
  {0x000B, 0x0000, 0xFDA8, 0xFF9C, 0x0000, 0x000B, 0x0006, 0x3800},
  {0x000B, 0x0001, 0x0000, 0xFED4, 0x0000, 0x000B, 0x0006, 0x3000},
  {0x000B, 0x0008, 0xFE0C, 0xFED4, 0x0000, 0x000B, 0x0007, 0x3000},
  {0x000B, 0x0006, 0x0000, 0x0000, 0x0000, 0x000B, 0x0008, 0x2200},
  {0x000B, 0x0006, 0x0000, 0x0000, 0x0000, 0x000B, 0x0008, 0x2200},
  {0x000B, 0x0000, 0xFF38, 0xFF9C, 0x0000, 0x000B, 0x0009, 0x3800},
  {0x000B, 0x0001, 0x0000, 0xFED4, 0x0000, 0x000B, 0x0008, 0x3000},
  {0x000B, 0x0008, 0xFF9C, 0xFED4, 0x0000, 0x000B, 0x000A, 0x3D00},
  {0x0014, 0x0005, 0x0000, 0x0000, 0x0000, 0x000B, 0x0007, 0x2800},
  {0x001A, 0x0002, 0x0000, 0x0000, 0x0000, 0x000B, 0x0008, 0x2200},
  {0x0024, 0x0006, 0x0000, 0x0000, 0x0000, 0x000B, 0x0008, 0x2200},
  {0x0042, 0x0001, 0x0000, 0x0000, 0x0000, 0x000B, 0x000A, 0x2000},
  {0x0056, 0x0000, 0x0000, 0x0000, 0x0000, 0x000B, 0x0009, 0x2E00},
  {0x006A, 0x0008, 0x0000, 0xFF9C, 0x0000, 0x000B, 0x0009, 0x2000},
  {0x0074, 0x0006, 0x0000, 0x0000, 0x0000, 0x000B, 0x000A, 0x1000},
  {0x00FF, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000},
};

void Em10_mv11_br(ENEMY_WORK *pEm) {
}

void Em10_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  EM10_ESP_REC *pR;
  ushort *pNo;
  ulong n;
  MATRIX *pM;
  SVECTOR Sv;

  n = 15;
  if (pEm->Id > 23) {
    n = 11;
  }
  pNo = (ushort *)&EM10_FP(pEm)->U_pos_z;
  if (!pEm->Routine_3) {
    *pNo = 0;
  }
  if (Em10_mv11_esp[*pNo].Frame != 0xff) {
    while (pEm->Routine_3 == (uchar)Em10_mv11_esp[*pNo].Frame) {
      pR = &Em10_mv11_esp[*pNo];
      if (pR->Parts == 0xee) {
        pEm->Routine_2++;
        (*pNo)++;
        continue;
      }
      if (pR->Parts == 0xff) {
        pM = &IDMATRIX;
        Sv.vx = pR->Ofs_x + pEm->Pos_x + ((char)Rnd() >> 2);
        Sv.vy = pR->Ofs_y + pEm->Pos_y;
        Sv.vz = pR->Ofs_z + pEm->Pos_z + ((char)Rnd() >> 2);
      } else {
        pP_ptr = &pEm->pSin_parts_ptr[pR->Parts];
        pM = &pP_ptr->Workm;
        Sv.vx = pR->Ofs_x;
        Sv.vy = pR->Ofs_y;
        Sv.vz = pR->Ofs_z;
      }
      Esp_call(ESP_BIT((uchar)(pEm->Sce_free2 & 0xf), 0, pR->Bit1, pR->Bit0), ESP_MAG_DIR(pR->Dir_hi + (Rnd() >> 1), pEm->Cdir_y), pM, &Sv, 0);
      (*pNo)++;
    }
    pEm->Routine_3++;
    switch (pEm->Routine_3) {
      case 0:
        pEm->Be_flg |= BE_NO_SHADOW;
        break;
      case 75:
        pEm->Be_flg &= ~BE_NO_SHADOW;
        break;
    }
    if (Em10_mv11_esp[*pNo].Frame == 0xff) {
      *pNo = 0;
    }
  }
  switch (pEm->Routine_2) {
    case 1:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2++;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_GET_UP;
      EM10_FP(pEm)->Mot_dm = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pP_ptr = &pEm->pSin_parts_ptr[1];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      pP_ptr = &pEm->pSin_parts_ptr[0];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      pP_ptr = &pEm->pSin_parts_ptr[3];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg2 |= BE2_DRAW;
      if (n == 15) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Be_flg2 |= BE2_DRAW;
        pP_ptr = &pEm->pSin_parts_ptr[7];
        pP_ptr->Be_flg2 |= BE2_DRAW;
      }
    case 2:
      if (pEm->Move_cnt == 70) {
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg2 |= BE2_DRAW;
      }
      if (pEm->Move_cnt == 75) {
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg2 |= BE2_DRAW;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg2 |= BE2_DRAW;
        pP_ptr = &pEm->pSin_parts_ptr[12];
        pP_ptr->Be_flg2 |= BE2_DRAW;
        pP_ptr = &pEm->pSin_parts_ptr[13];
        pP_ptr->Be_flg2 |= BE2_DRAW;
        if (n == 15) {
          pP_ptr = &pEm->pSin_parts_ptr[11];
          pP_ptr->Be_flg2 |= BE2_DRAW;
          pP_ptr = &pEm->pSin_parts_ptr[14];
          pP_ptr->Be_flg2 |= BE2_DRAW;
        }
      }
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        if (pEm->Sce_free1 & 2) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        }
        if (pEm->Sce_free1 & 4) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
        if (pEm->Sce_free1 & 8) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_LIE, 2, 0);
          pEm->Sce_free0 = 0;
        }
        if (pEm->Type & EM10_TYPE_CRAWL) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
        }
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pP_ptr = pEm->pSin_parts_ptr;
        do {
          pP_ptr->Be_flg2 &= ~BE2_FLOOR_CLIP;
          pP_ptr++;
        } while (--n);
      }
      Add_speedXZ(pEm, 0);
  }
}

uchar Em10_dm00_usonum[32] = {
  13, 12, 12, 10, 20, 30, 30, 30, 30, 30, 0, 50, 12, 3, 0, 10,
  12, 12, 20, 50, 0, 0, 0, 0, 0, 0, 0, 15, 0, 0, 0, 0,
};

void Em10_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  PARTS_W *pP_ptr;
  ulong LL;
  short Dir;
  ulong Cnt;
  SVECTOR Sv;
  signed char Tbl[8] = {24, 0, -24, 0, -12, 0, 12, 0};
  MATRIX M;
  MATRIX M1;

  pPl = PL;
  LL = pEm->L_pl;
  if (EM10_FP(pEm)->Dm_r0 == 1) {
    Em10_dm01(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Move_no > 7) {
        SET_MOTION_W(pEm, EM10_FP(pEm)->Walk_no + 0x1f0000);
      }
      if (!EM10_FP(pEm)->Dam_s) {
        if (!(Rnd() & 1)) {
          Snd_se_enem(12, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Timer3 = 12;
      pEm->Timer2 = Tbl[Rnd() & 7];
      Cnt = pEm->Move_cnt;
      pEm->Move_cnt = 0;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Move_cnt = Cnt;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      pEm->Timer1 = 1;
      Dir = 0;
      EM10_FP(pEm)->Dm_cnt -= Em10_dm00_usonum[pEm->Damage_no - 1];
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        pEm->Timer1 = -1;
        Dir = ANG_180;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Em10_sub01(pEm);
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x80);
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = pEm->Timer1 * -(pEm->Timer0 * pEm->Timer2 * 8);
      Sv.vz = pEm->Timer1 * -(pEm->Timer0 * pEm->Timer3 * 8);
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP_ptr->M, &M);
      pP_ptr = &pEm->pSin_parts_ptr[8];
      TransposeMatrix(&M, &M1);
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = pEm->Timer1 * -(pEm->Timer0 * 8 * 8);
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP_ptr->M, &M);
      pP_ptr++;
      TransposeMatrix(&M, &M1);
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      pP_ptr = &pEm->pSin_parts_ptr[12];
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      if (pEm->Timer0++ > 2) {
        pEm->Routine_2 = 2;
        pEm->Timer0 = 16;
      }
      break;
    case 2:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x80);
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = pEm->Timer1 * -(pEm->Timer0 * pEm->Timer2);
      Sv.vz = pEm->Timer1 * -(pEm->Timer0 * pEm->Timer3);
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP_ptr->M, &M);
      pP_ptr = &pEm->pSin_parts_ptr[8];
      TransposeMatrix(&M, &M1);
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      if (pEm->Timer0-- == 0) {
        if (pEm->Move_no <= 7) {
          if (pEm->Move_no <= 2) {
            SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 1, 0);
          } else if (pEm->Move_no <= 5) {
            SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 1, 0);
            if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FAST) {
              SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
            }
          } else {
            SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 1, 0);
          }
          pEm->Timer1 = (Rnd() >> 3) + 100;
          pEm->Timer2 = (Rnd() & 0x1f) + 30;
          pEm->Timer3 = (Rnd() & 0xf) << 1;
          pEm->Timer0 = Rnd();
          if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1100) && EM10_FP(pEm)->Atk_wait < 60) {
            SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
          }
          if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90) && EM10_FP(pEm)->Atk_wait < 60 && LL < 3000 &&
              Rnd() & 1) {
            SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
          }
          break;
        }
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1100) && EM10_FP(pEm)->Atk_wait < 30) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
        }
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90) && EM10_FP(pEm)->Atk_wait < 60 && LL < 3000 &&
            Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
        }
      }
      if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) && LL < 1200 && !pPl->Damage_cnt &&
          pEm->nFloor == pPl->nFloor && !(G.Status_flg & STAT_SUB_PLAYER) &&
          !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS)) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_GRAB, 0, 0);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pPl->Damage_no = 0;
        if (pPl->Be_flg & BE_SHOVE) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_SHOVED, 0, 0);
        }
      }
      break;
  }
  Add_speedXZ(pEm, 0);
}

void Em10_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-225, 0};
  uchar Mot[2] = {1, 3};
  PARTS_W *pP_ptr;
  short Dir;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x30005 - ((pEm->Damage_flg & DMGF_FROM_BEHIND) >> 4));
      pEm->Routine_2 = 1;
      pEm->Timer1 = 10;
      pEm->Spd_x = Spd[(pEm->Damage_flg & DMGF_FROM_BEHIND) >> 4];
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(12, pEm);
        } else {
          Snd_se_enem(15, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      Dir = 0;
      pEm->Timer2 = 1;
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        Dir = ANG_180;
        pEm->Timer2 = -1;
      }
      if (pEm->Damage_no != 26) {
        Em10_sub01(pEm);
        if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
          pEm->Timer2 = 0;
        }
      } else {
        pEm->Timer2 = 0;
      }
      pEm->Timer3 = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        pEm->Timer3 = 5;
      }
      if (pEm->Damage_no == 26 && !(Rnd() & 1)) {
        EM10_FP(pEm)->Dm_cnt = 0;
        EM10_FP(pEm)->Dm_r0 = 1;
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Damage_no == 26 && pEm->Move_cnt < 10) {
        pEm->Spd_x <<= 1;
      }
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer1 && pEm->Timer2) {
        if (!(pEm->Timer1 & 1)) {
          pP_ptr = pEm->pSin_parts_ptr;
          if (!EM10_FP(pEm)->Dm_r0) {
            Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(8000, pEm->Cdir_y + (Rnd() << 4) - (Rnd() << 4)), &pP_ptr->Workm,
                        (SVECTOR *)&pEm->Spd_x, 0);
          } else {
            pEm->Spd_y -= 500;
            Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(5096, pEm->Cdir_y + (Rnd() << 4) - (Rnd() << 4)), &pP_ptr->Workm,
                        (SVECTOR *)&pEm->Spd_x, 0);
          }
        }
        pEm->Timer1--;
      }
      if (pEm->Damage_no == 26 && pEm->Move_cnt == 13 && (Rnd() & 3) == 1 && !(pEm->Status_flg & EM10_ACT_NO_DOWN)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_DOWN, 0, 0);
        EM10_FP(pEm)->Dm_cnt = (Rnd() & 0xf) + 16;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_PUSHED;
        pEm->Timer2 = 1;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
        if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
          pEm->Timer2 = 0;
          EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        }
        SET_MOTION_W(pEm, Mot[pEm->Timer2] + (((pEm->Timer2 * 5 + 10) << 8) + 0xf0000));
        pEm->Routine_2 = 1;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_DOWN;
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_LYING;
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EM10_FP(pEm)->Dm_r0 = 0;
        pEm->Timer3 = 0;
        pEm->Type |= TYPE_NO_TARGET;
        if (!EM10_FP(pEm)->Dam_s) {
          if (Rnd() & 1) {
            Snd_se_enem(12, pEm);
          } else {
            Snd_se_enem(15, pEm);
          }
          EM10_FP(pEm)->Dam_s = 150;
        }
        pEm->Timer0 = 0;
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_FAST) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_FAST_CHASE, 0, 0);
        }
      }
      if (EM10_FP(pEm)->Dm_cnt <= 0) {
        EM10_FP(pEm)->Dm_cnt = (Rnd() & 0x10) + 15;
        EM10_FP(pEm)->Dm_r0 = 0;
      }
      if ((long)pEm->L_pl < 3000 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 900) && Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_TURN, 0, 0);
      }
      break;
  }
}

void Em10_Firedm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  pEm->Status_flg |= ACT_BURNING;
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
    pP_ptr = &pEm->pSin_parts_ptr[8];
    Sv.vx = 128 - Rnd();
    Sv.vy = 428 - Rnd();
    Sv.vz = 128 - Rnd();
    Esp_call(ESP_BIT(0, 0, 3, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1a00, 0), &pP_ptr->Workm, &Sv, 0);
    pP_ptr = &pEm->pSin_parts_ptr[13];
    Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x800, 0), &pP_ptr->Workm, 0, 0);
    pP_ptr = &pEm->pSin_parts_ptr[9];
    Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x800, 0), &pP_ptr->Workm, 0, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[8];
    Sv.vx = 128 - Rnd();
    Sv.vy = 428 - Rnd();
    Sv.vz = 128 - Rnd();
    Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1a00, 0), &pP_ptr->Workm, &Sv, 0);
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x800, 0), &pP_ptr->Workm, 0, 0);
    pP_ptr = &pEm->pSin_parts_ptr[5];
    Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x800, 0), &pP_ptr->Workm, 0, 0);
    pP_ptr = &pEm->pSin_parts_ptr[1];
    pP_ptr->Poly_rgb = 0x404040;
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Poly_rgb = 0x404040;
  pP_ptr = &pEm->pSin_parts_ptr[0];
  pP_ptr->Poly_rgb = 0x404040;
  pP_ptr = &pEm->pSin_parts_ptr[5];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[2];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[12];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[9];
  pP_ptr->Poly_rgb = 0x606060;
}

void Em10_Ryudm(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  pEm->Be_flg |= BE_COAT;
  pEm->Status_flg |= ACT_COATED;
  pEm->Coat_x = 0;
  pEm->Coat_y = 0;
  pEm->Coat_z = 0xfff;
  pEm->Coat_type = 0x230;
  pP_ptr = &pEm->pSin_parts_ptr[8];
  Sv.vx = 128 - Rnd();
  Sv.vy = -172 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, &Sv, 0);
  if (Rnd() & 1) {
    pP_ptr = &pEm->pSin_parts_ptr[9];
    Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, 0, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, 0, 0);
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Be_flg2 |= BE2_COAT_LIT;
  pP_ptr = &pEm->pSin_parts_ptr[0];
  pP_ptr->Be_flg2 |= BE2_COAT_LIT;
}

void Em10_Tudm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  pEm->Status_flg |= ACT_BURNING;
  if (pEm->Type & EM10_TYPE_CRAWL) {
    Em10_Firedm(pEm);
    return;
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  Sv.vx = 128 - Rnd();
  Sv.vy = -300;
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1a00, 0), &pP_ptr->Workm, &Sv, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0xa00, 0), &pP_ptr->Workm, 0, 0);
  Sv.vx = 64 - (Rnd() & 0x7f);
  Sv.vy = 0;
  Sv.vz = 64 - (Rnd() & 0x7f);
  if (Rnd() & 1) {
    pP_ptr = &pEm->pSin_parts_ptr[12];
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1400, 0), &pP_ptr->Workm, &Sv, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[5];
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP_ptr->Workm, &Sv, 0);
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Poly_rgb = 0x404040;
  pP_ptr = &pEm->pSin_parts_ptr[0];
  pP_ptr->Poly_rgb = 0x404040;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  pP_ptr->Poly_rgb = 0x404040;
  pP_ptr = &pEm->pSin_parts_ptr[5];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[2];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[12];
  pP_ptr->Poly_rgb = 0x606060;
  pP_ptr = &pEm->pSin_parts_ptr[9];
  pP_ptr->Poly_rgb = 0x606060;
}

void Em10_Spdm(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP_ptr;

  pEm->Be_flg |= BE_COAT;
  pEm->Status_flg |= ACT_COATED;
  Sv.vx = 0;
  Sv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - pEm->Cdir_y + 0x100;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  Sv.vx = 4000;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pEm->Coat_x);
  pEm->Coat_type = 0x40;
  pP_ptr = &pEm->pSin_parts_ptr[8];
  Sv.vx = 128 - Rnd();
  Sv.vy = -172 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, &Sv, 0);
  if (Rnd() & 1) {
    pP_ptr = &pEm->pSin_parts_ptr[9];
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, 0, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP_ptr->Workm, 0, 0);
  }
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Be_flg2 |= BE2_COAT_LIT;
  pP_ptr = &pEm->pSin_parts_ptr[0];
  pP_ptr->Be_flg2 |= BE2_COAT_LIT;
}

void Em10_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-125, 50};
  PARTS_W *pP_ptr;
  MATRIX M;
  MATRIX M1;
  ulong i;

  if (EM10_FP(pEm)->Die_r0 == 1) {
    Em10_die04(pEm, Kan, Seq);
    return;
  }
  if (EM10_FP(pEm)->Die_r0 == 2) {
    Em10_die03(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      if (Rnd() & 3 && pEm->Routine_0 == RT_DIE) {
        EM10_FP(pEm)->Die_r0 = 1;
        Em10_die04(pEm, Kan, Seq);
        return;
      }
      SET_MOTION_W(pEm, 0x30005 - ((pEm->Damage_flg & DMGF_FROM_BEHIND) >> 4));
      pEm->Routine_2 = 1;
      pEm->Sce_free0 = 0;
      pEm->Sce_free1 = 0;
      pEm->Sce_free2 = 0;
      pEm->Timer0 = 0;
      pEm->Timer3 = 0;
      pEm->Spd_x = Spd[(pEm->Damage_flg & DMGF_FROM_BEHIND) >> 4];
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, Rnd() << 4), &pP_ptr->Workm, 0, 0);
      if (!Blood_off_ck()) {
        Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR((Rnd() + 2000) * 2, Rnd() * 16), &pP_ptr->Workm, 0, 0);
      }
      i = (Rnd() & 3) + 2;
      do {
        if (!Blood_off_ck()) {
          Esp_call(ESP_BIT(0, 0, 2, ESP_FLESH), ESP_MAG_DIR(Rnd() + 0xc00, Rnd() << 4), &pP_ptr->Workm, 0, 0);
        }
      } while (--i);
      if (!EM10_FP(pEm)->Dam_s) {
        if (Rnd() & 1) {
          Snd_se_enem(0xc, pEm);
        } else {
          Snd_se_enem(0xf, pEm);
        }
        EM10_FP(pEm)->Dam_s = 150;
      }
      Snd_se_enem(0xb, pEm);
      EM10_FP(pEm)->Ground = pEm->Ground;
      Em_dead_flg_on(pEm);
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_NO_GROUND;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0);
      if (pEm->Routine_2 == 2) {
        pP_ptr = pEm->pSin_parts_ptr;
        RotMatrix((SVECTOR *)&pEm->Sce_free0, &M);
        MulMatrix((MATRIX *)pP_ptr->M, &M);
        pP_ptr = &pEm->pSin_parts_ptr[8];
        TransposeMatrix(&M, &M1);
        MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      }
      if (pEm->Move_cnt && !(pEm->Move_cnt & 3)) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 8 + 6000, Rnd() << 4), &pP_ptr->Workm,
                    (SVECTOR *)&pEm->Spd_x, 0);
      }
      break;
    case 2:
      Sway_set(pEm, 400, 80, pEm->Slope);
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr->Old_y = -200;
      pP_ptr->Cdir_x = 0;
      pP_ptr->Cdir_y = 0;
      pP_ptr->Cdir_z = ANG_90;
      pEm->Pos_y = EM10_FP(pEm)->Ground;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_CUT_IN_HALF;
      pEm->Life = pEm->Life >> 1;
      if (pEm->Routine_0 == RT_DIE) {
        pEm->Life = 10;
      }
      pEm->Type = EM10_TYPE_CRAWL;
      pEm->Type |= TYPE_NO_TARGET;
      pEm->Be_flg &= ~BE_NO_GROUND;
      if (pEm->Type & EM10_TYPE_NO_CRAWL || pEm->Status_flg & EM10_ACT_NO_DOWN) {
        pEm->Life = -1;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
        return;
      }
      SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
      SET_MOTION(pEm, 6, 0, 0xF, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      return;
  }
  if (pEm->Routine_2 < 2) {
    pP_ptr = pEm->pSin_parts_ptr;
    if (pEm->Move_cnt < 10) {
      pEm->Sce_free0 -= pEm->Timer3 * 16;
      pEm->Sce_free1 = 0;
      pEm->Sce_free2 += pEm->Timer3 * 24;
      pEm->Timer3++;
    }
    if (pEm->Move_cnt > 10 && pEm->Move_cnt < 30) {
      pEm->Sce_free0 += pEm->Timer3 * 8;
      pEm->Sce_free1 -= pEm->Timer0 * 2;
      pEm->Sce_free2 -= pEm->Timer3 * 2;
      pEm->Timer3--;
      pEm->Timer0++;
    }
    if (pEm->Move_cnt > 30 && pEm->Move_cnt < 50) {
      pEm->Sce_free0 -= pEm->Timer3 * 4;
      pEm->Sce_free1 += pEm->Timer0 * 2;
      pEm->Sce_free2 -= pEm->Timer3 * 2;
      pEm->Timer3++;
      pEm->Timer0--;
    }
    RotMatrix((SVECTOR *)&pEm->Sce_free0, &M);
    MulMatrix((MATRIX *)pP_ptr->M, &M);
    pP_ptr = &pEm->pSin_parts_ptr[8];
    TransposeMatrix(&M, &M1);
    MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
  }
  if (pEm->Move_cnt == 20 && pEm->Routine_2 == 1) {
    pP_ptr = &pEm->pSin_parts_ptr[8];
    pP_ptr->pSuper = &pEm->Workm;
    pEm->Workm = pEm->pSin_parts_ptr->Workm;
    pEm->Workm.t[0] = pEm->Pos_x;
    pEm->Workm.t[2] = pEm->Pos_z;
    pEm->Timer1 = 10;
    pEm->Timer2 = 2;
    pP_ptr = &pEm->pSin_parts_ptr[8];
    Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP_ptr->Workm, 0, 0);
    Snd_se_enem(0xb, pEm);
    pP_ptr = &pEm->pSin_parts_ptr[8];
    pP_ptr->Be_flg |= PBE_CUT_CK;
    pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    pP_ptr = &pEm->pSin_parts_ptr[9];
    pP_ptr->Be_flg |= PBE_CUT_CK;
    pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    pP_ptr->Be_flg |= PBE_CUT_CK;
    pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    pP_ptr = &pEm->pSin_parts_ptr[12];
    pP_ptr->Be_flg |= PBE_CUT_CK;
    pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    pP_ptr = &pEm->pSin_parts_ptr[13];
    pP_ptr->Be_flg |= PBE_CUT_CK;
    pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    if (pEm->Parts_num == 0xf) {
      pP_ptr = &pEm->pSin_parts_ptr[11];
      pP_ptr->Be_flg |= PBE_CUT_CK;
      pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
      pP_ptr = &pEm->pSin_parts_ptr[14];
      pP_ptr->Be_flg |= PBE_CUT_CK;
      pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
    }
  }
  if (pEm->Move_cnt >= 20 && pEm->Routine_2 == 1) {
    pP_ptr = pEm->pSin_parts_ptr;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    MulMatrix0((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &pEm->Workm);
    pEm->Workm.t[1] = pP_ptr->Pos_y + EM10_FP(pEm)->Ground;
    if (pEm->Timer2) {
      pEm->Pos_y += pEm->Timer1;
      pEm->Timer1 += 5;
      if (pEm->Move_cnt >= 35) {
        pEm->Timer1 += 50;
      }
    }
    if (pEm->Pos_y > -pP_ptr->Pos_y - 200 + EM10_FP(pEm)->Ground && pEm->Timer2) {
      pEm->Timer1 = pEm->Timer1 >> 3;
      pEm->Timer1 = pEm->Timer1 * -1;
      pEm->Pos_y = -pP_ptr->Pos_y - 300 + EM10_FP(pEm)->Ground;
      pEm->Timer2--;
      Snd_se_enem(6, pEm);
    }
  }
}

void Em10_dm05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-225, 125};
  SVECTOR Sv;
  PARTS_W *pP_ptr;
  ulong Clut;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0xF, 0);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Move_cnt = Rnd() & 7;
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Clut = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        Clut = 5;
      }
      if (Blood_off_ck()) {
        pEm->Timer3 = 0;
      } else {
        pEm->Timer3 = Rnd() & 1;
      }
      if (pEm->Timer3 && !(EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS)) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg2 |= BE2_BOMB;
        pP_ptr->Be_flg |= PBE_KEEP_WORKM;
        BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + ANG_180;
        BOMB_FP(pP_ptr)->Cnt0 = 0;
        BOMB_FP(pP_ptr)->V0_z = 0;
        BOMB_FP(pP_ptr)->V0_y = -10;
        BOMB_FP(pP_ptr)->G = 0;
        BOMB_FP(pP_ptr)->Gxz = 0;
        pP_ptr->Poly_rgb = 0x10104f;
        pP_ptr = &pEm->pSin_parts_ptr[11];
        pP_ptr->Be_flg = 0;
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        Snd_se_enem(2, pEm);
        if (Rnd() & 1) {
          if (pEm->Id != EM_ZON_WOMAN && pEm->Id != EM_ZON_WOMAN2) {
            pP_ptr = &pEm->pSin_parts_ptr[12];
            pP_ptr->Be_flg2 |= BE2_BOMB;
            pP_ptr->Be_flg |= PBE_KEEP_WORKM;
            BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + ANG_180;
            BOMB_FP(pP_ptr)->Cnt0 = 0;
            BOMB_FP(pP_ptr)->V0_z = 0;
            BOMB_FP(pP_ptr)->V0_y = -10;
            BOMB_FP(pP_ptr)->G = 0;
            BOMB_FP(pP_ptr)->Gxz = 0;
            pP_ptr->Poly_rgb = 0x10104f;
            Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, 0), &pP_ptr->Workm, 0, 0);
            if (!Blood_off_ck()) {
              Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP_ptr->Workm, 0, 0);
            }
          }
          pP_ptr = &pEm->pSin_parts_ptr[13];
          pP_ptr->Be_flg2 |= BE2_BOMB;
          pP_ptr->Be_flg |= PBE_KEEP_WORKM;
          BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + ANG_180;
          BOMB_FP(pP_ptr)->Cnt0 = 0;
          BOMB_FP(pP_ptr)->V0_z = 0;
          BOMB_FP(pP_ptr)->V0_y = -10;
          BOMB_FP(pP_ptr)->G = 0;
          BOMB_FP(pP_ptr)->Gxz = 0;
          pP_ptr->Poly_rgb = 0x10104f;
          Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, 0), &pP_ptr->Workm, 0, 0);
          pP_ptr = &pEm->pSin_parts_ptr[14];
          pP_ptr->Be_flg = 0;
        } else {
          pP_ptr = &pEm->pSin_parts_ptr[12];
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
          pP_ptr = &pEm->pSin_parts_ptr[13];
          pP_ptr->Be_flg2 |= BE2_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        }
      } else {
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = &pEm->pSin_parts_ptr[12];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = &pEm->pSin_parts_ptr[13];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      }
      pP_ptr = &pEm->pSin_parts_ptr[10];
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(5000, 0), &pP_ptr->Workm, &Sv, 0);
      Sv.vy = 400;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, Rnd() << 2), &pP_ptr->Workm, &Sv, 0);
      Sv.vy = 800;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(4000, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
      if (!Blood_off_ck()) {
        Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_GORE), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP_ptr->Workm, 0, 0);
      }
      if (!EM10_FP(pEm)->Dam_s) {
        Snd_se_enem(0xc, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
      Em_dead_flg_on(pEm);
      Sway_set(pEm, 400, 80, pEm->Slope);
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      if (pEm->Routine_0 == RT_DIE) {
        if (Rnd() & 3 || !pEm->Timer3) {
          pEm->Life = 10;
        } else {
          EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
          SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
          break;
        }
      }
      if (pEm->Type & EM10_TYPE_NO_CRAWL || pEm->Status_flg & EM10_ACT_NO_DOWN) {
        pEm->Life = -1;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
        break;
      }
      pEm->Type = EM10_TYPE_CRAWL;
      pEm->Type |= TYPE_NO_TARGET;
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_WAIT, 0, 0);
      }
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      break;
  }
}

void Em10_dm06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-450, 250};
  SVECTOR Sv;
  ulong Clut;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, ((Rnd() & 7) << 8) + 0x30007);
      pEm->Routine_2 = 1;
      Clut = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        Clut = 5;
      }
      if (pEm->Damage_no != 0x1a) {
        pP_ptr = pEm->pSin_parts_ptr;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, 0), &pP_ptr->Workm, &Sv, 0);
      }
      if (!EM10_FP(pEm)->Dam_s) {
        Snd_se_enem(0xc, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      pEm->Type = EM10_TYPE_CRAWL;
      SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
      break;
  }
}

void Em10_dm07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  MATRIX M;
  MATRIX M1;
  signed char Tbl[8] = {24, -8, -24, 0, -12, 0, 12, 8};

  switch (pEm->Routine_2) {
    case 0:
      pEm->Be_flg |= BE_SWAY_RETURN;
      pEm->Sway_spd = 30;
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      pEm->Timer1 = 1;
      pEm->Timer2 = 0;
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        pEm->Timer1 = -1;
      }
      Em10_sub01(pEm);
      pEm->Hokan_flg = 15;
      if ((EM10_FP(pEm)->Old_r & 0xff) == 1) {
        EM10_FP(pEm)->Next_r = EM10_FP(pEm)->Old_r;
      }
      if (pEm->Life < 0) {
        pEm->Life = 0;
        pEm->Timer2 = 1;
        pP_ptr = &pEm->pSin_parts_ptr[1];
        Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR(8000, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
        pEm->Hokan_flg = 15;
      }
      pEm->Timer3 = 12;
      pEm->Timer2 = Tbl[Rnd() & 7];
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE_W(pEm, EM10_FP(pEm)->Next_r);
        pEm->Routine_2++;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_DOWN;
        return;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -(pEm->Timer0 * pEm->Timer2 * 8) * pEm->Timer1;
      Sv.vz = -(pEm->Timer0 * pEm->Timer3 * 8) * pEm->Timer1;
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP_ptr->M, &M);
      pP_ptr = &pEm->pSin_parts_ptr[8];
      TransposeMatrix(&M, &M1);
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      if (pEm->Timer0++ > 2) {
        pEm->Routine_2 = 2;
        pEm->Timer0 = 16;
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE_W(pEm, EM10_FP(pEm)->Next_r);
        pEm->Routine_2++;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_DOWN;
        return;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -(pEm->Timer0 * pEm->Timer2) * pEm->Timer1;
      Sv.vz = -(pEm->Timer0 * pEm->Timer3) * pEm->Timer1;
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP_ptr->M, &M);
      pP_ptr = &pEm->pSin_parts_ptr[8];
      TransposeMatrix(&M, &M1);
      MulMatrix2(&M1, (MATRIX *)pP_ptr->M);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
      }
      break;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE_W(pEm, EM10_FP(pEm)->Next_r);
        pEm->Routine_2++;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_GET_UP;
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_DOWN;
        return;
      }
      break;
  }
}

void Em10_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Mot;
  uchar Em10_dm08_mot[8] = {0x1b, 0x1c, 0x1d, 0x1c, 0x1b, 0x1d, 0x1b, 0x1c};

  switch (pEm->Routine_2) {
    case 0:
      Mot = Em10_dm08_mot[Rnd() & 7];
      if (pEm->Move_no != Mot) {
        SET_MOTION_W(pEm, Mot + 0x60000);
      } else {
        SET_MOTION_W(pEm, (Mot - 0x1a + (Rnd() & 1)) % 3 + 0x6001b);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      Em10_sub01(pEm);
      if (!EM10_FP(pEm)->Dam_s) {
        Snd_se_enem(0xc, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Timer0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      pEm->Spd_x = (Rnd() & 0x1f) + 60;
      pEm->Spd_z = 64 - (Rnd() & 0x7f);
      Add_speedXZ(pEm, pEm->Timer0 - pEm->Cdir_y + ANG_180);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM10_MV_WALK, 0, 0);
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, EM10_MV_CHASE, 0, 0);
      }
      break;
  }
}

void Em10_dm0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-450, 250};
  PARTS_W *pP_ptr;
  ulong Clut;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, ((Rnd() & 7) << 8) + 0x30007);
      pEm->Routine_2 = 1;
      Clut = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        Clut = 5;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(6000, 0), &pP_ptr->Workm, 0, 0);
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, 0, 0);
      if (!EM10_FP(pEm)->Dam_s) {
        Snd_se_enem(0xc, pEm);
        EM10_FP(pEm)->Dam_s = 150;
      }
      pEm->Timer3 = 0;
      if ((!(pEm->Damage_flg & DMGF_RANGE_MASK) && (Rnd() & 3) == 1) || pEm->Damage_flg & DMGF_BOMB) {
        pEm->Timer3 = 1;
      }
      if (Blood_off_ck()) {
        pEm->Timer3 = 0;
      }
      if (pEm->Timer3) {
        pP_ptr = pEm->pSin_parts_ptr;
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_CUT_CK);
        pP_ptr->Be_flg2 |= (BE2_COLOR_CH | BE2_PART_LIGHT);
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_CUT_CK);
        pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
        pP_ptr = &pEm->pSin_parts_ptr[12];
        pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_CUT_CK);
        pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg |= PBE_CUT_CK;
        pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
        pP_ptr = &pEm->pSin_parts_ptr[13];
        pP_ptr->Be_flg |= PBE_CUT_CK;
        pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
        if (pEm->Parts_num == 0xf) {
          pP_ptr = &pEm->pSin_parts_ptr[11];
          pP_ptr->Be_flg |= PBE_CUT_CK;
          pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
          pP_ptr = &pEm->pSin_parts_ptr[14];
          pP_ptr->Be_flg |= PBE_CUT_CK;
          pP_ptr->Be_flg2 |= BE2_PART_LIGHT;
        }
      }
    case 1:
      if (pEm->Timer3 && pEm->Move_cnt & 1) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP_ptr->Workm, 0, 0);
      }
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      pEm->Type = EM10_TYPE_CRAWL;
      SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
      break;
  }
}

void Em10_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv06_mot[2] = {1, 3};
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer2 = Rnd() & 1;
      if (EM10_FP(pEm)->Etc_flg & EM10_ETC_DRAIN_DEATH) {
        pEm->Timer2 = 0;
      }
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      if (pEm->Timer2) {
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      }
      SET_MOTION_W(pEm, Em10_mv06_mot[pEm->Timer2] + ((pEm->Timer2 * 10 << 8) + 0xf0000));
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Timer3 = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        pEm->Timer3 = 5;
      }
      Em10_sub01(pEm);
      if (Rnd() & 1) {
        Snd_se_enem(0xf, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
      Em_dead_flg_on(pEm);
    case 1:
      if ((pEm->Damage_flg & DMGF_ZONE_MASK) != DMGF_ZONE_LOW) {
        if (pEm->Move_cnt >= pEm->Timer2 * 10 + 4 && pEm->Move_cnt <= pEm->Timer2 * 10 + 16) {
          if (pEm->Move_cnt & 1) {
            pP_ptr = &pEm->pSin_parts_ptr[1];
            Sv.vx = pP_ptr->Pos_x;
            Sv.vy = pP_ptr->Pos_y + 500;
            Sv.vz = pP_ptr->Pos_z;
            pP_ptr = pEm->pSin_parts_ptr;
            Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 8 + 4048, Rnd() * 16 * 1),
                        &pP_ptr->Workm, &Sv, 0);
          }
        }
      }
      Sway_set(pEm, 400, 80, pEm->Slope);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      if (!pEm->Hokan_flg) {
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      if (!(Rnd() & 3) && !(EM10_FP(pEm)->Etc_flg & EM10_ETC_FACE_UP) && !(pEm->Type & EM10_TYPE_NO_CRAWL) &&
          !(pEm->Status_flg & EM10_ACT_NO_DOWN) && !pEm->Water && !(G.Status_flg & STAT_SUB_PLAYER)) {
        pEm->Life = 1;
        pEm->Type = EM10_TYPE_CRAWL;
        pEm->Type |= TYPE_NO_TARGET;
        if (!(Rnd() & 7)) {
          SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM10_CRAWL_MOVE, 0, 0);
        }
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

void Em10_die01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv06_mot[2] = {1, 3};
  SVECTOR Sv;
  uchar Clut;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      SET_MOTION(pEm, 8, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Clut = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        Clut = 5;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = 300;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1fa0, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
      if (Rnd() & 1) {
        Snd_se_enem(0xf, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
      Em_dead_flg_on(pEm);
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em10_die02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd[2] = {-225, 125};
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  uchar Em10_die02_mot[2] = {3, 1};

  if (EM10_FP(pEm)->Die_r0 == 1) {
    Em10_die04(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 400, 80, pEm->Slope);
      pEm->Life = -1;
      pEm->Timer3 = (pEm->Damage_flg & DMGF_FROM_BEHIND) >> 4;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      if (!pEm->Timer3) {
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      }
      SET_MOTION_W(pEm, (5 - pEm->Timer3) + 0x30000);
      pEm->Routine_2 = 1;
      pEm->Timer1 = 10;
      pEm->Spd_x = Spd[pEm->Timer3];
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      pEm->Neck_flg = NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pP_ptr = &pEm->pSin_parts_ptr[1];
      pP_ptr->Poly_rgb = 0x303030;
      if (!Blood_off_ck() && Rnd() & 1) {
        pP_ptr->Be_flg2 |= BE2_BOMB;
        pP_ptr->Be_flg |= PBE_KEEP_WORKM;
        BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + ANG_180;
        BOMB_FP(pP_ptr)->Cnt0 = 0;
        BOMB_FP(pP_ptr)->V0_z = 400;
        BOMB_FP(pP_ptr)->V0_y = -100;
        BOMB_FP(pP_ptr)->G = 10;
        BOMB_FP(pP_ptr)->Gxz = -50;
        pP_ptr->Poly_rgb = 0x101030;
      }
      pEm->Timer2 = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        pEm->Timer2 = 5;
      }
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Sv.vx = pP_ptr->Pos_x;
      Sv.vy = pP_ptr->Pos_y + 300;
      Sv.vz = pP_ptr->Pos_z;
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT((uchar)(pEm->Timer2 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(3000, Rnd() << 4), &pP_ptr->Workm, &Sv, 0);
      if (!Blood_off_ck()) {
        Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR((Rnd() + 4000) * 4, Rnd() * 16 * 1), &pP_ptr->Workm, &Sv, 0);
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      if (!Blood_off_ck()) {
        if (!(EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_ARM_RIGHT)) {
          pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP_ptr->Old_x = pEm->Cdir_y + ANG_180;
          FLY_FP(pP_ptr)->Timer3 = 0;
          pP_ptr->Old_z = 100;
          pP_ptr->Old_y = 0;
          FLY_FP(pP_ptr)->Timer1 = 30;
          FLY_FP(pP_ptr)->Old_x2 = 0;
          FLY_FP(pP_ptr)->Old_y2 = pEm->Cdir_y;
          FLY_FP(pP_ptr)->Old_z2 = 0x400;
        } else {
          pP_ptr->Be_flg = 0;
          pP_ptr[1].Be_flg = 0;
        }
      }
      pP_ptr = &pEm->pSin_parts_ptr[5];
      if (!Blood_off_ck() && !(EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_ARM_LEFT) && !(Rnd() & 1)) {
        pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
        pP_ptr->Old_x = pEm->Cdir_y + ANG_180;
        FLY_FP(pP_ptr)->Timer3 = 0;
        pP_ptr->Old_z = 100;
        pP_ptr->Old_y = 0;
        FLY_FP(pP_ptr)->Timer1 = 30;
        FLY_FP(pP_ptr)->Old_x2 = 0;
        FLY_FP(pP_ptr)->Old_y2 = pEm->Cdir_y;
        FLY_FP(pP_ptr)->Old_z2 = 0x400;
        pP_ptr++;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr->Be_flg2 |= BE2_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -500;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(pEm->Timer2 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(8000, pEm->Cdir_y + (Rnd() << 4) - (Rnd() << 4)), &pP_ptr->Workm, &Sv, 0);
      if (!Blood_off_ck()) {
        Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR((Rnd() + 4000) * 4, Rnd() * 16 * 1), &pP_ptr->Workm, &Sv, 0);
      }
      Snd_se_enem(2, pEm);
      Em_dead_flg_on(pEm);
      pEm->Spd_x = 11;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer1) {
        if (!(pEm->Timer1 & 1)) {
          pP_ptr = pEm->pSin_parts_ptr;
          Esp_call(ESP_BIT((uchar)(pEm->Timer2 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(8000, pEm->Cdir_y + (Rnd() << 4) - (Rnd() << 4)), &pP_ptr->Workm,
                      (SVECTOR *)&pEm->Spd_x, 0);
          Esp_call(ESP_BIT((uchar)(pEm->Timer2 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(8000, pEm->Cdir_y + (Rnd() << 4) - (Rnd() << 4)), &pP_ptr->Workm,
                      (SVECTOR *)&pEm->Spd_x, 0);
        }
        pEm->Timer1--;
      }
      break;
    case 2:
      if (Rnd() & 1) {
        pEm->Routine_2 = 5;
        break;
      }
      SET_MOTION_W(pEm, Em10_die02_mot[pEm->Timer3] + (((pEm->Timer3 * 15 + 10) << 8) + 0x70000));
      pEm->Routine_2 = 3;
    case 3:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      if (!pEm->Hokan_flg) {
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      break;
    case 4:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
    case 5:
      SET_MOTION_W(pEm, EM10_FP(pEm)->Walk_no + 0xf0000);
      pEm->Routine_2 = 6;
      pEm->Timer0 = (Rnd() & 0x1f) + 15;
    case 6:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 1, 0, 7, 0);
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x100);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em10_die03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_mv06_mot[2] = {1, 3};
  SVECTOR Sv;
  PARTS_W *pP_ptr;
  short Dir;
  uchar Clut;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Life = -1;
      pEm->Timer2 = Rnd() & 1;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      if (pEm->Timer2) {
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      }
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Clut = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        Clut = 5;
      }
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Sv.vx = pP_ptr->Pos_x;
      Sv.vy = pP_ptr->Pos_y + 300;
      Sv.vz = pP_ptr->Pos_z;
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
      Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      if (!Blood_off_ck()) {
        Sv.vy -= 400;
        Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR(0x1000, Dir), &pP_ptr->Workm, &Sv, 0);
      }
      pEm->Neck_flg = NECK_OFF;
      if (Blood_off_ck()) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      } else if (G.Status_flg & STAT_NO_HEAD_BOMB) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      } else {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg2 |= BE2_BOMB;
        pP_ptr->Be_flg |= PBE_KEEP_WORKM;
        BOMB_FP(pP_ptr)->V0_x = Dir + ANG_180;
        BOMB_FP(pP_ptr)->Cnt0 = 0;
        BOMB_FP(pP_ptr)->V0_z = 400;
        BOMB_FP(pP_ptr)->V0_y = -100;
        BOMB_FP(pP_ptr)->G = 10;
        BOMB_FP(pP_ptr)->Gxz = -50;
        pP_ptr->Poly_rgb = 0x101040;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr->Be_flg2 |= BE2_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Be_flg2 |= BE2_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg2 |= BE2_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      Snd_se_enem(2, pEm);
      Em_dead_flg_on(pEm);
      if (Rnd() & 1) {
        pEm->Routine_2 = 3;
        break;
      }
      SET_MOTION_W(pEm, Em10_mv06_mot[pEm->Timer2] + ((pEm->Timer2 * 10 << 8) + 0xf0000));
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      if (!pEm->Hokan_flg) {
        Sway_set(pEm, 400, 40, pEm->Slope);
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
    case 3:
      if (pEm->Move_no <= 7) {
        pEm->Hokan_flg = 15;
      } else {
        SET_MOTION_W(pEm, EM10_FP(pEm)->Walk_no + 0xf0000);
      }
      pEm->Routine_2 = 4;
      pEm->Timer0 = (Rnd() & 0x3f) + 30;
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
    case 4:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 1;
        SET_MOTION(pEm, 1, 0, 0xF, 0);
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x100);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em10_die04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_die04_mot[2] = {1, 3};
  SVECTOR Sv;
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 400, 80, pEm->Slope);
      pEm->Life = -1;
      pEm->Neck_flg |= NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Timer0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      i = (Rnd() & 3) + 1;
      pEm->Timer3 = 0;
      if (pEm->Damage_flg & DMGF_FREEZE) {
        pEm->Timer3 = 5;
      }
      pP_ptr = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -300;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1fa0, pEm->Timer0), &pP_ptr->Workm, &Sv, 0);
      Sv.vx = 0;
      Sv.vy = -100;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17d0, pEm->Timer0), &pP_ptr->Workm, &Sv, 0);
      if (!(pEm->Damage_flg & (DMGF_FREEZE | DMGF_ACID))) {
        do {
          Sv.vx = 256 - Rnd() * 2;
          Sv.vy = 56 - Rnd() * 2;
          Sv.vz = 256 - Rnd() * 2;
          if (!Blood_off_ck()) {
            Esp_call(ESP_BIT(0, 0, 2, ESP_FLESH), ESP_MAG_DIR(Rnd() * 4 + 0x600, pEm->Timer0 + ANG_45 - Rnd() * 4), &pP_ptr->Workm, &Sv, 0);
          }
        } while (--i);
        pP_ptr = pEm->pSin_parts_ptr;
        pP_ptr->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
      }
      pEm->Timer2 = ~Cdir_ck(pEm, PL) & 1;
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      if (pEm->Timer2) {
        EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      }
      SET_MOTION_W(pEm, Em10_die04_mot[pEm->Timer2] + 0xf0f00);
      pEm->Routine_2 = 1;
      if (Rnd() & 1) {
        Snd_se_enem(0xf, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
      Em_dead_flg_on(pEm);
      pEm->Spd_x = 200;
      pEm->Spd_z = 0;
    case 1:
      if (pEm->Move_cnt >= pEm->Timer2 * 10 + 4 && pEm->Move_cnt <= pEm->Timer2 * 10 + 16) {
        if (pEm->Move_cnt & 1) {
          pP_ptr = &pEm->pSin_parts_ptr[1];
          Sv.vx = pP_ptr->Pos_x;
          Sv.vy = pP_ptr->Pos_y + 500;
          Sv.vz = pP_ptr->Pos_z;
          pP_ptr = pEm->pSin_parts_ptr;
          Esp_call(ESP_BIT((uchar)(pEm->Timer3 & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 8 + 0xfd0, Rnd() * 16), &pP_ptr->Workm, &Sv, 0);
        }
      }
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, pEm->Timer2 << 11);
      pEm->Spd_x -= 50;
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      if (!pEm->Spd_x) {
        if (EM10_FP(pEm)->Etc_flg & EM10_ETC_NO_FOOT_PARTS) {
          Em10_sub00(pEm, 0, 1);
        } else {
          Foot_set_pl(pEm, 0, 1);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em10_die05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Em10_die05_tbl[3][3] = {{55, 0x17, 1}, {40, 0x18, 1}, {0, 1, 1}};
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 400, 80, pEm->Slope);
      EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      if (EM10_FP(pEm)->Mot_dm == 1) {
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
      }
      if (pEm->Move_cnt < Em10_die05_tbl[EM10_FP(pEm)->Mot_dm][0]) {
        SET_MOTION_W(pEm, Em10_die05_tbl[EM10_FP(pEm)->Mot_dm][1] + 0x1f0000);
        pEm->Timer3 = 0;
      } else {
        EM10_FP(pEm)->Etc_flg &= ~EM10_ETC_FACE_UP;
        SET_MOTION_W(pEm, Em10_die05_tbl[EM10_FP(pEm)->Mot_dm][2] + 0x1f1e00);
        pEm->Timer3 = 1;
      }
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pP = pEm->pSin_parts_ptr + 1;
      Sv.vx = pP->Pos_x;
      Sv.vy = pP->Pos_y + 300;
      Sv.vz = pP->Pos_z;
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1fa0, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      if (Rnd() & 1) {
        Snd_se_enem(0xf, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
      Em_dead_flg_on(pEm);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        if (pEm->Timer3) {
          pEm->Routine_2 = 3;
        } else {
          pEm->Routine_2 = 2;
        }
      }
      break;
    case 2:
      Joint_move(pEm, Kan, Seq, 0x80);
      if (pEm->Hokan_flg == 0) {
        pEm->Routine_2 = 3;
      }
      break;
    case 3:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em10_die06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  uchar r;
  SVECTOR Sv;
  MATRIX M;

  if (EM10_FP(pEm)->Die_r0 == 1) {
    Em10_die02(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 400, 80, pEm->Slope);
      if (!(Rnd() & 1)) {
        EM10_FP(pEm)->Die_r0 = 1;
        Em10_die02(pEm, Kan, Seq);
        break;
      }
      pEm->Life = -1;
      pEm->Neck_flg |= NECK_OFF;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Em_dead_flg_on(pEm);
      SET_MOTION(pEm, 3, 0, 7, 0);
      r = Rnd();
      if (!Blood_off_ck()) {
        if (r & 1) {
          pP = &pEm->pSin_parts_ptr[1];
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = r << 4;
          FLY_FP(pP)->Timer3 = 0;
          pP->Old_z = 100;
          pP->Old_y = -300 - (r & 0x1f);
          FLY_FP(pP)->Timer1 = 25;
          FLY_FP(pP)->Old_x2 = 0xff;
          FLY_FP(pP)->Old_y2 = 0;
          FLY_FP(pP)->Old_z2 = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
          Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        }
        r = Rnd();
        if (!(r & 1)) {
          pP = &pEm->pSin_parts_ptr[5];
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = pEm->Cdir_y - 1152 + r;
          FLY_FP(pP)->Timer3 = 0;
          pP->Old_z = 130;
          pP->Old_y = -200 - (r & 0x1f);
          FLY_FP(pP)->Timer1 = 25;
          FLY_FP(pP)->Old_x2 = 0xff;
          FLY_FP(pP)->Old_y2 = 0;
          FLY_FP(pP)->Old_z2 = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
          Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        }
        pP = &pEm->pSin_parts_ptr[3];
        pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
        pP->Old_x = pEm->Cdir_y + 896 + r;
        FLY_FP(pP)->Timer3 = 0;
        pP->Old_z = 150;
        pP->Old_y = -350 - (r & 0x1f);
        FLY_FP(pP)->Timer1 = 30;
        FLY_FP(pP)->Old_x2 = 0xff;
        FLY_FP(pP)->Old_y2 = 0;
        FLY_FP(pP)->Old_z2 = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        r = Rnd();
        if (!(r & 1)) {
          pP = &pEm->pSin_parts_ptr[10];
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = pEm->Cdir_y + 896 + r;
          FLY_FP(pP)->Timer3 = 0;
          pP->Old_z = 150;
          pP->Old_y = -400 - (r & 0x1f);
          FLY_FP(pP)->Timer1 = 30;
          FLY_FP(pP)->Old_x2 = 0xff;
          FLY_FP(pP)->Old_y2 = 0;
          FLY_FP(pP)->Old_z2 = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
          Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        }
        pP = &pEm->pSin_parts_ptr[13];
        pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
        pP->Old_x = pEm->Cdir_y + 896 + r;
        FLY_FP(pP)->Timer3 = 0;
        pP->Old_z = 150;
        pP->Old_y = -400 - (r & 0x1f);
        FLY_FP(pP)->Timer1 = 30;
        FLY_FP(pP)->Old_x2 = 0xff;
        FLY_FP(pP)->Old_y2 = 0;
        FLY_FP(pP)->Old_z2 = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        r = Rnd();
        if (r & 3) {
          pP = &pEm->pSin_parts_ptr[8];
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = pEm->Cdir_y + ANG_135 + r * 4;
          FLY_FP(pP)->Timer3 = 0;
          pP->Old_z = 100;
          pP->Old_y = -400;
          FLY_FP(pP)->Timer1 = 30;
          FLY_FP(pP)->Old_x2 = 0xff;
          FLY_FP(pP)->Old_y2 = 0;
          FLY_FP(pP)->Old_z2 = 0;
          Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
          Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
        }
        Esp_call(ESP_BIT(0, 0, 0, ESP_GORE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      pEm->Routine_2 = 1;
      EM10_FP(pEm)->Etc_flg |= EM10_ETC_FACE_UP;
      Em10_Tudm(pEm);
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -200;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR(0x1A00, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(0, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 |= BE2_COLOR_CH;
      COLOR_CH_FP(pP)->Color1 = 0x40;
      COLOR_CH_FP(pP)->Color2 = 0x202030;
    case 1:
      pP = &pEm->pSin_parts_ptr[1];
      Sv.vx = 128;
      Sv.vy = 0;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pP = &pEm->pSin_parts_ptr[5];
      Sv.vx = 128;
      Sv.vy = 64;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pP = &pEm->pSin_parts_ptr[3];
      Sv.vx = 128;
      Sv.vy = 0;
      Sv.vz = 128;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pP = &pEm->pSin_parts_ptr[10];
      Sv.vx = 64;
      Sv.vy = 0;
      Sv.vz = 64;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pP = &pEm->pSin_parts_ptr[13];
      Sv.vx = -64;
      Sv.vy = 0;
      Sv.vz = 64;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pP = &pEm->pSin_parts_ptr[8];
      Sv.vx = 0;
      Sv.vy = 128;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      MulMatrix2(&M, &pP->Workm);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em10_die07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em10_sub00(ENEMY_WORK *pEm, ulong Mode, ulong Foot_no) {
  PARTS_W *pP_ptr;
  MATRIX M;
  SVECTOR Sv = {0, 500, 0, 0};
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Rot;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  if (pEm->Be_flg & (BE_SWAY_RETURN | BE_SWAY)) {
    Rot.vy = 0;
    Rot.vx = pEm->Sway_x;
    Rot.vz = pEm->Sway_z;
    RotMatrix(&Rot, &M);
    MulMatrix2(&M, (MATRIX *)pEm->M);
  }
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &M);
  CompM(&M, (MATRIX *)pP_ptr[6].M, &M);
  pP_ptr += Foot_no * 2 + 8;
  CompM(&M, (MATRIX *)pP_ptr[-1].M, &M);
  CompM(&M, (MATRIX *)pP_ptr->M, &M);
  ApplyMatrixSV(&M, &Sv, &Sv0);
  ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Sv1);
  pEm->Pos_x -= (M.t[0] + Sv0.vx) - (pP_ptr->Workm.t[0] + Sv1.vx);
  pEm->Pos_z -= (M.t[2] + Sv0.vz) - (pP_ptr->Workm.t[2] + Sv1.vz);
}

void Em10_sub01(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong Clut;
  SVECTOR Sv;

  Clut = 0;
  if (pEm->Damage_no != 0x1a) {
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Clut = 5;
    }
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = &pEm->pSin_parts_ptr[8];
      Sv.vx = 0;
      Sv.vy = 800;
      Sv.vz = 0;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17d0, pEm->Cdir_y), &pP->Workm, &Sv, 0);
    } else {
      pP = &pEm->pSin_parts_ptr[1];
      Sv.vx = pP->Pos_x + (0x40 - (Rnd() & 0x7f));
      Sv.vy = pP->Pos_y + 100 + (128 - Rnd());
      Sv.vz = pP->Pos_z + (0x40 - (Rnd() & 0x7f));
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT((uchar)(Clut & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 16 + 0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
    }
  }
}

void Em10_water(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  SVECTOR Ofs;
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
  Sv.vx = pP_ptr->Workm.t[0];
  Sv.vy = pEm->Water;
  Sv.vz = pP_ptr->Workm.t[2];
  Ofs.vx = 300;
  Ofs.vy = 0;
  Ofs.vz = 0;
  ApplyMatrixSV((MATRIX *)pEm->M, &Ofs, &Ofs);
  Ofs.vx += Sv.vx;
  Ofs.vy += Sv.vy;
  Ofs.vz += Sv.vz;
  if (pEm->Water == 1) {
    Ofs.vx = ANG_90;
    Ofs.vy = 0;
    Ofs.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Sv, &Ofs);
  } else {
    Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xc00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Ofs, 0);
    Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xc00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xc00, Rnd() * 16), &IDMATRIX, &Sv, 0);
    Ofs.vx = ANG_90;
    Ofs.vy = 0;
    Ofs.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Sv, &Ofs);
  }
}
