#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "em_func.h"
#include "angle.h"

/* em40 (ID_CODE): an invisible stub enemy. Init only sets up the work; Move does nothing. */

void Em140(ENEMY_WORK *pEm);
static void Em40_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em40_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void (*Em40_routine_0[6])() = {Em40_Init, Em40_Move, 0, 0, Em_Scenario, 0};

void Em140(ENEMY_WORK *pEm) {
  (*Em40_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

static void Em40_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  SET_MOTION(pEm, 0, 0, 7, 0);
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  pEm->Neck_flg = 0;
  pP = &pEm->pSin_parts_ptr[3];
  pEm->Neck_no = 3;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  pEm->Max_life = pEm->Life = -1;
  pEm->Damage_cnt = DAMAGE_LOCK;
}

static void Em40_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}
