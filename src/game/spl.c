#include "types.h"
#include "game_work.h"
#include "em_work.h"
#include "be_flg.h"
#include "byteorder.h"
#include "pad.h"
#include "sub.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "em_func.h"
#include "em_sub.h"
#include "joint.h"
#include "spl_auto.h"
#include "spl_sce.h"
#include "angle.h"
#include "em_id.h"

typedef struct SPL_AT_SIZE {
  short Ofs_y;
  ushort Size;
  ulong pad;
} SPL_AT_SIZE;

/* The collision block at ENEMY_WORK+0x80 (EM_ATD), with the sizes unsigned. */
typedef struct SPL_ATD {
  uchar No;              /* 0x00 */
  uchar At_flg;          /* 0x01 */
  uchar At_type;         /* 0x02 */
  uchar At_em_no;        /* 0x03 */
  struct ENEMY_WORK *pEm; /* 0x04 */
  uchar pad8[0x12];
  ushort At_w;           /* 0x1A */
  ushort At_d;           /* 0x1C */
  ushort At_h;           /* 0x1E */
  uchar pad20[0x4];
  short Ofs_x;           /* 0x24 */
  short Ofs_y;           /* 0x26 */
  short Ofs_z;           /* 0x28 */
  uchar pad2A[0x2];
} SPL_ATD;

void Spl(ENEMY_WORK *);
void Spl_Init(ENEMY_WORK *, ulong, ulong);
void Spl_wep_copy(ENEMY_WORK *);
void Spl_set(void);
void Spl_routine_6(ENEMY_WORK *, ulong, ulong);

SPL_AT_SIZE Sub_at_size[25] = {{0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 450, 0}, {0, 450, 0}, {0, 500, 0}, {0, 500, 0}, {0, 500, 0}, {0, 450, 0}, {0, 500, 0}, {0, 450, 0}, {0, 450, 0}, {0, 450, 0}, {0, 450, 0}, {0, 450, 0}, {0, 450, 0}, {0, 450, 0}, {0, 500, 0}};
/* Per weapon: 8 = it has a second part, placed at Spl_wep_parts_x/y/z[low bits] */
uchar Spl_wep_parts_tbl[24] = {0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x08, 0x08, 0x08, 0x08, 0x01, 0x09, 0x0A, 0x01, 0x01, 0x01, 0x0B, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00};
void *Spl_routine_0[8] = {(void *)Spl_Init, (void *)Spl_Auto, (void *)Spl_Damage, (void *)Spl_Die, (void *)Spl_Scenario, (void *)0x0, (void *)Spl_routine_6, (void *)Spl_Dead};
uchar Spl_fire_no[16] = {0x2, 0xE, 0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0x2, 0xE, 0xA, 0xE, 0x2};
void *Spl_fire_tbl[20] = {(void *)Spl_fire_handgun, (void *)Spl_fire_rifle, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_rifle, (void *)Spl_fire_handgun, (void *)Spl_fire_rifle, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun, (void *)Spl_fire_handgun};
short Spl_wep_parts_x[4] = {81, -196, 94, -29};
short Spl_wep_parts_y[4] = {644, 395, 428, 126};
short Spl_wep_parts_z[4] = {55, 0, 0, 13};

void Spl(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short Pos[4];
  short Spd[4];

  if (!(G.Stop_flg & STOP_PARTNER)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if ((pEm->Id == EM_JILL || pEm->Id == EM_JILL2 || pEm->Id >= 0x62) && PL->Id < 8) {
      Spl_wep_copy(pEm);
    }
    Spl_Root_ck_sys(pEm);
    ((void (*)(ENEMY_WORK *, ulong, ulong))Spl_routine_0[pEm->Routine_0])(pEm, (ulong)pEm->pKan_t_ptr,
                                                                          (ulong)pEm->pSeq_t_ptr);
    if (pEm->Water && pEm->Water < pEm->Ground - 500) {
      pP = pEm->pSin_parts_ptr;
      Pos[0] = pP->Workm.t[0];
      Pos[1] = pEm->Water;
      Pos[2] = pP->Workm.t[2];
      Spd[0] = 0x400;
      Spd[1] = 0;
      Spd[2] = 0;
      if ((pEm->Move_cnt & 3) == 2 && (pEm->Spd_x > 20 || pEm->Spd_x < -20)) {
        Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(Rnd() * 8 + 0x2000, pEm->Cdir_y), &IDMATRIX, (SVECTOR *)Pos, Spd);
      }
    }
    Rot_neck(pEm, pEm->Cdir_y);
  }
}

void Spl_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort Sub_waist_pos[26] = {0x1000, 0x1000, 0x1052, 0x1000, 0x1000, 0x1141, 0x1052, 0x1117, 0x1000,
                              0x1000, 0x107B, 0x1000, 0x1000, 0x1000, 0x1052, 0x1000, 0x1052, 0x107B,
                              0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000};
  SPL_ATD *pAtd;
  PARTS_W *pP;
  PARTS_W *pP2;
  SPL_AT_SIZE *pSize;
  long i;
  ulong Tmd;

  SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  pEm->Parts0_pos_y = Sub_waist_pos[pEm->Id - 0x50];
  pEm->pEnemy_ptr = pEm;
  pEm->pEnemy_neck = pEm;
  SET_MOTION(pEm, 2, 0, 0, 0);
  Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
  Kage_work_set9(&pEm->pKage_work, 0, 450 | 550 << 16, 0, (long *)&pEm->pSin_parts_ptr->Workm.t);
  pAtd = (SPL_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pSize = &Sub_at_size[pEm->Id - 0x50];
  pAtd->At_w = pAtd->At_d = pSize->Size;
  pAtd->At_h = 3000;
  pAtd->Ofs_x = pAtd->Ofs_z = 0;
  pAtd->Ofs_y = pSize->Ofs_y;
  pAtd->At_flg = 0;
  if (pEm == G.pEnemy[1]) {
    pAtd->At_type = 1;
  } else {
    pAtd->At_type = 2;
  }
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 1500;
  pEm->Hit_top = -1000;
  pEm->Hit_rate0 = 0x54;
  pEm->Hit_rate1 = 0xA0;
  pEm->Hit_r = 450;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = &pEm->pSin_parts_ptr[1];
  pEm->Neck_no = 1;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    pEm->Life = G.Partner_life + 50;
    if (pEm->Life > 200) {
      pEm->Life = 200;
    }
    pEm->Status_flg = G.Partner_status_flg;
  } else {
    pEm->Life = G.Partner_life = 200;
    pEm->Status_flg = G.Partner_status_flg = 0;
  }
  if (pEm->Type & TYPE_PARTNER) {
    pEm->Type &= ~TYPE_DIRECT;
    G.Status_flg |= STAT_SUB_PLAYER;
    pEm->Max_life = 200;
    pEm->pEnemy_neck = PL;
    pEm->Neck_flg = 0;
    pEm->Neck_flg &= ~NECK_SCE;
    pEm->Routine_0 = RT_MOVE;
    pEm->Routine_1 = AIDA_MV_IDLE;
  } else {
    pEm->Type |= TYPE_SCE;
    pEm->Type |= TYPE_DIRECT;
    pEm->Life = pEm->Max_life = -1;
    pEm->Spd_x = pEm->Spd_x = pEm->Spd_x = 0;
    pEm->Routine_0 = RT_SCE;
    pEm->Routine_1 = 6;
  }
  SPL_FP(pEm)->Move_flg = 0;
  SPL_FP(pEm)->Sake_timer = 0;
  SPL_FP(pEm)->Sake_dir = 0;
  SPL_FP(pEm)->Em_pos_flg = 0;
  SPL_FP(pEm)->Wait_timer = 0;
  Spl_life_lv = 0;
  i = pEm->Parts_num;
  while (i > 15) {
    i--;
    pP = &pEm->pSin_parts_ptr[i];
    pP->Be_flg2 = 0;
  }
  if ((pEm->Model_type & 1) && pEm->Id != EM_JILL && pEm->Id != EM_JILL2 && pEm->Id < 0x62) {
    pP2 = &pEm->pSin_parts_ptr[4];
    pP = &pEm->pSin_parts_ptr[15];
    Tmd = pP2->pTmd;
    pP2->pTmd = pP->pTmd;
    pP->pTmd = Tmd;
  }
}

void Spl_wep_copy(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ENEMY_WORK *pPl;
  PARTS_W *pP2;
  ulong No;

  pPl = PL;
  if (pEm->Model_type & 1) {
    if (!(pEm->Type & (pPl->Type == 0xFF) & 0xFF)) {
      pP = &pEm->pSin_parts_ptr[4];
      pP2 = &pPl->pSin_parts_ptr[4];
      pP->pTmd = pP2->pTmd;
      pEm->Parts_num = 16;
      if (Spl_wep_parts_tbl[(uchar)pPl->Type] & 8) {
        No = Spl_wep_parts_tbl[(uchar)pPl->Type] & 7;
        pP2 = pP;
        pP = &pEm->pSin_parts_ptr[15];
        pP->Be_flg = PBE_ACTIVE;
        pP->Be_flg2 |= 0xB;
        pP->pSuper = &pP2->Workm;
        pP->pOya_parts = (ulong *)pP2;
        pP->Pos_x = Spl_wep_parts_x[No];
        pP->Pos_y = Spl_wep_parts_y[No];
        pP->Pos_z = Spl_wep_parts_z[No];
        pP2 = &pPl->pSin_parts_ptr[22];
        pP->pTmd = pP2->pTmd;
        pEm->Parts_num++;
      } else {
        pP = &pEm->pSin_parts_ptr[15];
        pP->Be_flg = 0;
      }
      pEm->Type &= 0xFFF0;
      pEm->Type |= pPl->Type & PL_TYPE_WEAPON_MASK;
    }
  }
}

void Spl_set(void) {
  GAME_WORK *pG = &G;

  pG->Em_move_tbl[0x40] = Spl;
  pG->Em_move_tbl[0x41] = Spl;
  pG->Em_move_tbl[0x42] = Spl;
  pG->Em_move_tbl[0x43] = Spl;
  pG->Em_move_tbl[0x44] = Spl;
  pG->Em_move_tbl[0x45] = Spl;
  pG->Em_move_tbl[0x46] = Spl;
  pG->Em_move_tbl[0x47] = Spl;
  pG->Em_move_tbl[0x48] = Spl;
  pG->Em_move_tbl[0x49] = Spl;
  pG->Em_move_tbl[0x4A] = Spl;
  pG->Em_move_tbl[0x4B] = Spl;
  pG->Em_move_tbl[0x4C] = Spl;
  pG->Em_move_tbl[0x4D] = Spl;
  pG->Em_move_tbl[0x4E] = Spl;
  pG->Em_move_tbl[0x4F] = Spl;
  pG->Em_move_tbl[0x50] = Spl;
  pG->Em_move_tbl[0x51] = Spl;
  pG->Em_move_tbl[0x52] = Spl;
  pG->Em_move_tbl[0x53] = Spl;
  pG->Em_move_tbl[0x54] = Spl;
  pG->Em_move_tbl[0x55] = Spl;
  pG->Em_move_tbl[0x56] = Spl;
  pG->Em_move_tbl[0x57] = Spl;
}

void Spl_routine_6(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  short Spd_x;
  short Spd_z;
  short Dir;

  Kan = (ulong)pEm->pRoom_kan_t_ptr;
  Seq = (ulong)pEm->pRoom_seq_t_ptr;
  G.Status_flg |= STAT_STATUS_LOCK;
  pPl = G.pEnemy[pEm->Sce_free1];
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, pEm->Sce_free0 + 0x70000);
    pEm->Routine_2 = 1;
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Damage_no = 0;
    pEm->Be_flg |= BE_NO_SCA;
  case 1:
    Goto01(pEm, pPl->Cdir_y + ANG_180, ANG_180);
    Dir = pEm->Cdir_y;
    pEm->Cdir_y += ANG_180;
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y = Dir;
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2 = 2;
      pEm->Move_no++;
      pEm->Be_flg |= BE_NO_SCA;
      pEm->Timer3 = 4;
    }
    break;
  case 2:
    pEm->Cdir_y += ANG_180;
    Spd_get(pEm, Kan, Seq, 0);
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= ANG_180;
    if (Joint_move2(pEm, Kan, Seq, 0x200) && --pEm->Timer3 == 0) {
      pEm->Routine_2 = 3;
      pEm->Move_no++;
      Rumble_pulse(2, 0);
      Rumble_ramp(45, 150, 0, 0);
    }
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Rumble_pulse(4, 0);
      Rumble_set(6, 250, 0);
      Rumble_ramp(25, 150, 40, 6);
    }
    break;
  case 3:
    if (pEm->Move_cnt == 0) {
      Spd_x = pEm->Spd_base_x;
      Spd_z = pEm->Spd_base_z;
    }
    pEm->Cdir_y += ANG_180;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= ANG_180;
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x -= Spd_x;
      pEm->Spd_z -= Spd_z;
    }
    if (Joint_move2(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2 = 4;
    }
    Add_speedXZ(pEm, ANG_180);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Rumble_pulse(3, 0);
      Rumble_set(6, 200, 0);
      Rumble_pulse(2, 8);
      Rumble_set(4, 200, 8);
    }
    break;
  case 4:
    break;
  }
}
