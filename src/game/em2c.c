#include "types.h"
#include "be_flg.h"
#include "byteorder.h"
#include "em_work.h"
#include "em_sub.h"
#include "misc_bgm.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"

/* em2c (ID_YOUHEI): dead mercenaries lying in the scene. The Type picks the pose and which
 * parts are hidden; Move only grows the pool of blood of EM2C_TYPE_BLEEDING. */

/* ENEMY_WORK.Type */
#define EM2C_TYPE_KIND_MASK 0xF
#define EM2C_TYPE_BLEEDING 0  /* the pool of blood grows */
#define EM2C_TYPE_PARTS_OFF 2 /* this kind and up: without the first Type - 2 groups of parts in Hide_tbl */

/* Shadow work (pEm->pKage_work). */
typedef struct EM2C_KAGE {
  uchar pad0[4];
  short W;               /* 0x4 */
  short D;               /* 0x6 */
} EM2C_KAGE;

#define TYPE_NO(pEm) ((pEm)->Type & EM2C_TYPE_KIND_MASK)

void Em12c(ENEMY_WORK *pEm);
static void Em2c_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2c_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void (*Em2c_routine_0[6])() = {Em2c_Init, Em2c_Move, 0, 0, Em_Scenario, 0};

void Em12c(ENEMY_WORK *pEm) {
  (*Em2c_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

static void Em2c_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2C_KAGE *pK = (EM2C_KAGE *)pEm->pKage_work;
  signed char Hide_tbl[23] = {1, -1, 4, -1, 3, 7, -1, 10, 11, -1, 9, 14, -1, 2, 6, 13, -1, 5, 12, -1, 0, 8, -1};
  PARTS_W *pP;
  signed char i;
  signed char k;

  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  if (TYPE_NO(pEm) < EM2C_TYPE_PARTS_OFF) {
    SET_MOTION(pEm, 1, 0x48, 0, 0);
  } else {
    SET_MOTION(pEm, 0, 0, 0, 0);
  }
  Joint_move(pEm, Kan, Seq, 0x100);
  if (Blood_off_ck() == 0) {
    if (TYPE_NO(pEm) == EM2C_TYPE_BLEEDING) {
      Kage_work_set(&pEm->pKage_work, 0, 0x2260226, RGB24(0x10, 0xBF, 0xBF), pEm->pSin_parts_ptr->Workm.t);
    } else {
      Kage_work_set(&pEm->pKage_work, 0, 0x44c044c, RGB24(0x10, 0xBF, 0xBF), pEm->pSin_parts_ptr->Workm.t);
    }
  } else {
    Kage_work_set(&pEm->pKage_work, 0, 0x2260226, 0, pEm->pSin_parts_ptr->Workm.t);
  }
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 1500;
  pEm->Hit_top = -1000;
  pEm->Hit_rate0 = 84;
  pEm->Hit_rate1 = 160;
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
  if (TYPE_NO(pEm) < EM2C_TYPE_PARTS_OFF) {
    pP->Cdir_z += 24;
  } else {
    k = TYPE_NO(pEm) - EM2C_TYPE_PARTS_OFF;
    i = 0;
    while (k--) {
      while (Hide_tbl[i] != -1) {
        pP = &pEm->pSin_parts_ptr[Hide_tbl[i]];
        pP->Be_flg2 &= ~BE2_DRAW;
        i++;
      }
      i++;
    }
  }
  if (TYPE_NO(pEm) > EM2C_TYPE_PARTS_OFF) {
    pEm->Cdir_y -= ANG_45;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    pP = pEm->pSin_parts_ptr;
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[5];
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[6];
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP->Be_flg |= PBE_KEEP_WORKM;
    pEm->Cdir_y += ANG_45;
  }
  if (TYPE_NO(pEm) > EM2C_TYPE_PARTS_OFF + 3) {
    pEm->Cdir_y += ANG_45;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    pP = pEm->pSin_parts_ptr;
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[8];
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[12];
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[13];
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP->Be_flg |= PBE_KEEP_WORKM;
    pEm->Cdir_y -= ANG_45;
  }
  if (TYPE_NO(pEm) > EM2C_TYPE_PARTS_OFF + 5) {
    pEm->Cdir_y -= ANG_45;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    pP = pEm->pSin_parts_ptr;
    CompM((MATRIX *)pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP = &pEm->pSin_parts_ptr[8];
    pP->Be_flg |= PBE_KEEP_WORKM;
    pEm->Cdir_y += ANG_45;
  }
  pEm->Max_life = pEm->Life = -1;
  pEm->Damage_cnt = DAMAGE_LOCK;
  pEm->Type |= TYPE_NO_MOVE;
}

static void Em2c_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2C_KAGE *pK;

  pK = (EM2C_KAGE *)pEm->pKage_work;
  if (pEm->Type == EM2C_TYPE_BLEEDING) {
    if (pK->W < 1100) {
      pK->W += 5;
      pK->D = pK->W;
    }
  }
}
