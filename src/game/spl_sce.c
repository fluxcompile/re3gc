#include "types.h"
#include "game_work.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_data.h"
#include "esp.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "root_ck.h"
#include "md_sub.h"
#include "sub_limb.h"
#include "spl_auto.h"
#include "item_id.h"

/* Scenario-driven moves of the sub player (Routine_0 RT_SCE). */

void Spl_Scenario(ENEMY_WORK *, ulong, ulong);
uchar Spl_sce_hokan_move(ENEMY_WORK *, ulong, ulong, ulong);
void Spl_sce_hokan_set(ENEMY_WORK *, ulong, ulong);
void Spl_sce00(ENEMY_WORK *, ulong, ulong);
void Spl_sce01(ENEMY_WORK *, ulong, ulong);
void Spl_sce02(ENEMY_WORK *, ulong, ulong);
void Spl_sce03(ENEMY_WORK *, ulong, ulong);
void Spl_sce04(ENEMY_WORK *, ulong, ulong);
void Spl_sce0c(ENEMY_WORK *, ulong, ulong);
void Spl_sce05(ENEMY_WORK *, ulong, ulong);
void Spl_sce0d(ENEMY_WORK *, ulong, ulong);
void Spl_sce06(ENEMY_WORK *, ulong, ulong);
void Spl_sce07(ENEMY_WORK *, ulong, ulong);
void Spl_sce0e(ENEMY_WORK *, ulong, ulong);
void Spl_sce08(ENEMY_WORK *, ulong, ulong);
void Spl_sce09(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_00(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_01(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_02(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_07(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_03(ENEMY_WORK *, ulong, ulong);
void Spl_sce0a_04(ENEMY_WORK *, ulong, ulong);
void Spl_sce0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sce_grab(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sce14(ENEMY_WORK *, ulong, ulong);
void Spl_sce15(ENEMY_WORK *, ulong, ulong);
uchar Spl_sce_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
uchar Spl_sce_mv02();
uchar Spl_sce_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sce_mv00(ENEMY_WORK *, ulong, ulong);
uchar Spl_stairs_move(ENEMY_WORK *, ulong, ulong, long);
long Spl_stairs_walk_dir(ENEMY_WORK *, long);
long Spl_stairs_run_dir(ENEMY_WORK *, long);
long Spl_stairs_type(ENEMY_WORK *);

uchar Spl_stairs_mot_tbl[26] = {0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x2, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
static short Jill_sce_run_x[20] = {202, 203, 219, 229, 221, 250, 238, 237, 234, 234, 226, 220, 221, 219, 236, 237, 241, 248, 269, 255};
static short Jill_sce_run_z[20] = {0, -11, -11, -12, -15, -19, -7, 3, 8, 14, 15, 14, 14, 14, 18, 13, 8, -5, -20, -16};
static short Carlos_sce_run_x[20] = {218, 190, 205, 214, 206, 233, 223, 222, 218, 219, 211, 206, 206, 204, 222, 221, 225, 232, 251, 239};
static short Carlos_sce_run_z[20] = {0, -10, -11, -11, -14, -17, -8, 3, 9, 12, 14, 13, 13, 15, 17, 11, 8, -4, -20, -15};
void *Spl_sce[24] = {(void *)Spl_sce00, (void *)Spl_sce01, (void *)Spl_sce02, (void *)Spl_sce03, (void *)Spl_sce04, (void *)Spl_sce05, (void *)Spl_sce06, (void *)Spl_sce07, (void *)Spl_sce08, (void *)Spl_sce09, (void *)Spl_sce0a, (void *)Spl_sce0b, (void *)Spl_sce0c, (void *)Spl_sce0d, (void *)Spl_sce0e, (void *)Spl_sce00, (void *)Spl_sce00, (void *)Spl_sce00, (void *)Spl_sce00, (void *)Spl_sce00, (void *)Spl_sce14, (void *)Spl_sce15, (void *)Spl_sce00, (void *)Spl_sce00};
void (*Spl_sce0a_tbl[9])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {(void *)Spl_sce0a_00, (void *)Spl_sce0a_01, (void *)Spl_sce0a_02, (void *)Spl_sce0a_03, (void *)Spl_sce0a_04, (void *)Spl_sce0a_00, (void *)Spl_sce0a_01, (void *)Spl_sce0a_07, (void *)Spl_sce0a_03};

void Spl_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR Tv0;

  if (!(pEm->Type & TYPE_SCE)) {
    pEm->Type |= TYPE_DIRECT;
    pEm->Type |= TYPE_SCE;
  }
  if (!(pEm->Type & TYPE_DIRECT)) {
    Tv0.vx = pEm->Sce_free2;
    Tv0.vz = pEm->Sce_free3;
    Tv0.vy = 0;
    Root_ck(pEm, &Tv0, 0, 0);
  }
  if (!(pEm->Sce_flg & SCEF_HALF_SPEED)) {
    (*(void (**)(ENEMY_WORK *, ulong, ulong))&Spl_sce[pEm->Routine_1])(pEm, Kan, Seq);
    pEm->Sce_flg &= ~SCEF_ODD_FRAME;
  } else if (pEm->Routine_1 != 0x14) {
    if (!(pEm->Sce_flg & SCEF_ODD_FRAME)) {
      (*(void (**)(ENEMY_WORK *, ulong, ulong))&Spl_sce[pEm->Routine_1])(pEm, Kan, Seq);
      Spl_sce_hokan_set(pEm, Kan, Seq);
    } else {
      Spl_sce_hokan_move(pEm, Kan, Seq, (((pEm->Sce_flg & SCEF_REVERSE) >> 7) << 16) + 0x200);
    }
  }
  if (pEm->Sce_flg & SCEF_PIN_FOOT0) {
    Foot_set_pl(pEm, 0, 0);
  }
  if (pEm->Sce_flg & SCEF_PIN_FOOT1) {
    Foot_set_pl(pEm, 0, 1);
  }
}

uchar Spl_sce_hokan_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Flg) {
  if (pEm->Routine_2 == 2) {
    return 0;
  }
  switch (pEm->Routine_1) {
  case 0:
    Kan = (ulong)pEm->pRoom_kan_t_ptr;
    Seq = (ulong)pEm->pRoom_seq_t_ptr;
    break;
  case 1:
    Kan = (ulong)pEm->pKan_t_ptr;
    Seq = (ulong)pEm->pSeq_t_ptr;
    break;
  case 2:
    Kan = (ulong)pEm->pSub0_kan_t_ptr;
    Seq = (ulong)pEm->pSub0_seq_t_ptr;
    break;
  case 3:
    Kan = (ulong)pEm->pSub1_kan_t_ptr;
    Seq = (ulong)pEm->pSub1_seq_t_ptr;
    break;
  }
  J_seq_hokan(Kan, Seq, 0x80, Flg);
  if (!(pEm->Sce_flg & SCEF_NO_SPEED)) {
    Add_speedXZ(pEm, 0);
  }
  pEm->Sce_flg &= ~SCEF_ODD_FRAME;
  return 0;
}

void Spl_sce_hokan_set(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Num;

  switch (pEm->Routine_1) {
  case 0:
    Kan = (ulong)pEm->pRoom_kan_t_ptr;
    Seq = (ulong)pEm->pRoom_seq_t_ptr;
    break;
  case 1:
    Kan = (ulong)pEm->pKan_t_ptr;
    Seq = (ulong)pEm->pSeq_t_ptr;
    break;
  case 2:
    Kan = (ulong)pEm->pSub0_kan_t_ptr;
    Seq = (ulong)pEm->pSub0_seq_t_ptr;
    break;
  case 3:
    Kan = (ulong)pEm->pSub1_kan_t_ptr;
    Seq = (ulong)pEm->pSub1_seq_t_ptr;
    break;
  }
  Num = Get_le16(&((ulong *)Seq)[pEm->Move_no * 2]);
  if (!(pEm->Sce_flg & SCEF_ODD_FRAME)) {
    if (pEm->Move_cnt == 0) {
      pEm->Move_cnt = Num - 1;
    } else {
      pEm->Move_cnt--;
    }
    J_hokan_set(Kan, Seq, (ushort *)pEm->pNow_seq, (pEm->Sce_flg & SCEF_REVERSE) >> 7);
  }
  pEm->Sce_flg ^= SCEF_ODD_FRAME;
}

void Spl_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spl_sce_mv00(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr);
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
  }
}

void Spl_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spl_sce_mv00(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
  }
}

void Spl_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spl_sce_mv00(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr);
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
  }
}

void Spl_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spl_sce_mv00(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr);
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
  }
}

void Spl_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 0;
  Kan = (ulong)pEm->pSub0_kan_t_ptr;
  Seq = (ulong)pEm->pSub0_seq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
  case 1:
    if (Spl_sce_mv01(pEm, Kan, Seq)) {
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Sca_info & SCAF_STAIRS) {
        if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
          SET_ROUTINE(pEm, RT_SCE, 0xC, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_SCE, 0xC, 2, 0);
        }
        Spl_sce0c(pEm, Kan, Seq);
        return;
      }
      pEm->Routine_2 = 2;
    }
    break;
  case 2:
    if (pEm->Sca_info & SCAF_STAIRS) {
      if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
        SET_ROUTINE(pEm, RT_SCE, 0xC, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_SCE, 0xC, 2, 0);
      }
      Spl_sce0c(pEm, Kan, Seq);
      return;
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (Spl_sce_mv02(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 4;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

void Spl_sce0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_SCE, 4, 2, 0);
    SET_MOTION(pEm, 0, 0, 7, 0);
    Spl_sce04(pEm, Kan, Seq);
    return;
  }
  if (!(Spl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  switch (pEm->Routine_2) {
  case 0:
    Spl_stairs_walk_dir(pEm, 1);
    pEm->Routine_2 = 1;
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 0);
  case 1:
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 0);
    if (Spl_stairs_move(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xc;
        pEm->Routine_2 = 1;
      }
    }
    break;
  case 2:
    SET_MOTION(pEm, 0, 0, 7, 0);
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Spl_sce_mv02(pEm, pEm->pSub0_kan_t_ptr, pEm->pSub0_seq_t_ptr, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xc;
        pEm->Routine_2 = 3;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Spl_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 1;
  Kan = (ulong)pEm->pSub0_kan_t_ptr;
  Seq = (ulong)pEm->pSub0_seq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
    pEm->Routine_3 = 0;
  case 1:
    if (Spl_sce_mv01(pEm, Kan, Seq)) {
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 2;
      pEm->Routine_3 = 1;
    }
    break;
  case 2:
    if (pEm->Sca_info & SCAF_STAIRS) {
      if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
        SET_ROUTINE(pEm, RT_SCE, 0xD, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_SCE, 0xD, 2, 0);
      }
      Spl_sce0d(pEm, Kan, Seq);
      return;
    }
    if (pEm->Id < 0x10) {
      if (pEm->Id < 8) {
        pEm->Spd_x = Jill_sce_run_x[pEm->Move_cnt];
        pEm->Spd_z = Jill_sce_run_z[pEm->Move_cnt];
      } else {
        pEm->Spd_x = Carlos_sce_run_x[pEm->Move_cnt];
        pEm->Spd_z = Carlos_sce_run_z[pEm->Move_cnt];
      }
      if (pEm->Routine_3 != 0) {
        pEm->Routine_3 = 0;
        pEm->Spd_x = pEm->Spd_z = 0;
      }
    } else {
      Spd_get(pEm, Kan, Seq, 0);
    }
    if (Spl_sce_mv02(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 5;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

void Spl_sce0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_SCE, 5, 2, 0);
    SET_MOTION(pEm, 1, 0, 7, 0);
    Spl_sce05(pEm, Kan, Seq);
    return;
  }
  if (!(Spl_stairs_run_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  switch (pEm->Routine_2) {
  case 0:
    Spl_stairs_run_dir(pEm, 1);
    pEm->Routine_2 = 1;
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 0);
  case 1:
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 0);
    if (Spl_stairs_move(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xd;
        pEm->Routine_2 = 1;
      }
    }
    break;
  case 2:
    SET_MOTION(pEm, 1, 0, 7, 0);
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Spl_sce_mv02(pEm, pEm->pSub0_kan_t_ptr, pEm->pSub0_seq_t_ptr, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xd;
        pEm->Routine_2 = 3;
      }
    }
    break;
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_run_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_run_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Spl_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 2;
  Kan = (ulong)pEm->pSub0_kan_t_ptr;
  Seq = (ulong)pEm->pSub0_seq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
  case 1:
    Joint_move2(pEm, Kan, Seq, 0x200);
    break;
  }
}

void Spl_sce07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 9;
  Kan = (ulong)pEm->pSub0_kan_t_ptr;
  Seq = (ulong)pEm->pSub0_seq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_SCE, 0xE, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_SCE, 0xE, 2, 0);
    }
    Spl_sce0e(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Spl_sce_mv02(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 7;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

void Spl_sce0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(Spl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_SCE, 7, 0, 0);
    Spl_sce07(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
  case 0:
    Spl_stairs_walk_dir(pEm, 1);
    pEm->Routine_2 = 1;
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 1);
  case 1:
    Spd_get(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, 1);
    if (Spl_stairs_move(pEm, Kan, Seq, 1)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xe;
        pEm->Routine_2 = 1;
      }
    }
    break;
  case 2:
    SET_MOTION(pEm, 9, 0, 7, 0);
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Spl_sce_mv02(pEm, pEm->pSub0_kan_t_ptr, pEm->pSub0_seq_t_ptr, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0xe;
        pEm->Routine_2 = 3;
      }
    }
    break;
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Spl_sce08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 0;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  switch (pEm->Routine_2) {
  case 0:
    pEm->Spd_z = 0;
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Spl_sce_mv02(pEm, Kan, Seq, 0)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 8;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

void Spl_sce09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = 0;
  Kan = (ulong)pEm->pSub0_kan_t_ptr;
  Seq = (ulong)pEm->pSub0_seq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7f) {
    case 0:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      break;
    case 1:
      Kan = (ulong)pEm->pKan_t_ptr;
      Seq = (ulong)pEm->pSeq_t_ptr;
      break;
    case 2:
      Kan = (ulong)pEm->pSub0_kan_t_ptr;
      Seq = (ulong)pEm->pSub0_seq_t_ptr;
      break;
    case 3:
      Kan = (ulong)pEm->pSub1_kan_t_ptr;
      Seq = (ulong)pEm->pSub1_seq_t_ptr;
      break;
    }
    Mot = pEm->Sce_mot;
  }
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mot + 0x70000);
    pEm->Routine_2 = 1;
  case 1:
    if (Spl_sce_mv01(pEm, Kan, Seq)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 9;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

void Spl_sce0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if ((pEm->Routine_2 | pEm->Routine_3) == 0) {
    pEm->Routine_2 = pEm->Dest_x;
  }
  (*Spl_sce0a_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Spl_sce0a_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (pEm->Routine_2 != 0 ? 7 : 0) + 0x70000);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Routine_2 != 0 ? 7 : 0) + 0x70000);
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3_W(pEm, pEm->Routine_2 != 0 ? 6 : 1);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  }
}

void Spl_sce0a_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (pEm->Routine_2 != 1 ? 8 : 0) + 0x70000 + (pEm->Dest_z << 1) + 2);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Routine_2 != 1 ? 8 : 0) + 0x70000 + (pEm->Dest_z << 1) + 2);
  case 1:
    Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200);
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    Flg_on(G.Room_flg, pEm->Sce_set_flg);
    break;
  }
}

void Spl_sce0a_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Flg;
  uchar Ret;
  ulong Hit;
  PARTS_W *pP_ptr;
  ENEMY_WORK *pTg;
  short N;
  SVECTOR Sv;

  Flg = 0;
  Ret = 1;
  N = pEm->Dest_z & 0xf;
  if (pEm->Dest_z & 0xf0) {
    pTg = G.pEnemy[(pEm->Dest_z >> 4) & 0xf];
    if (pTg != pEm) {
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 216);
    }
    if (!Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 80)) {
      pEm->Dest_z &= 0xf;
    } else {
      return;
    }
  }
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (N << 1) + 0x30001);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((N << 1) + 0x30001);
    pP_ptr = &pEm->pSin_parts_ptr[4];
    Snd_se_enem(0xf, pEm);
    Sv.vx = 100;
    Sv.vy = 150;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP_ptr->Workm, &Sv, 0);
    Sv.vx = 100;
    Sv.vy = 450;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
    Sv.vx = 100;
    Sv.vy = 350;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP_ptr->Workm, &Sv, 0);
    *(ushort *)((uchar *)pEm + 0x1D0) &= ~0x4000;
    if (pEm->Water) {
      pEm->Water < pEm->Ground;
    }
    pP_ptr = &pEm->pSin_parts_ptr[4];
    Hit = Weapon_at_ck(&pP_ptr->Workm, Aim_dat_tbl[8], ITEM_HANDGUN);
    if (Hit != 0 && Hit != 0xff) {
      *(ushort *)((uchar *)pEm + 0x1D0) |= 0x4000;
    }
  case 1:
    if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
      SET_ROUTINE_2_3(pEm, 1, 0);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x400);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  }
}

void Spl_sce0a_07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Flg;
  uchar Ret;
  uchar *pEsp;
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  SVECTOR Rot;

  Flg = 0;
  Ret = 1;
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, 8, 0, 3, 0);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32(0x30008);
  case 1:
    pP_ptr = &pEm->pSin_parts_ptr[4];
    if (pEm->Move_cnt % 3 == 0) {
      Snd_se_enem(0xf, pEm);
      Sv.vx = 190;
      Sv.vy = 1300;
      Sv.vz = 20;
      Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP_ptr->Workm, &Sv, 0);
      Sv.vx = 190;
      Sv.vy = 1600;
      Sv.vz = 20;
      Rot.vx = 0;
      Rot.vy = 0;
      Rot.vz = -ANG_90;
      Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP_ptr->Workm, &Sv, &Rot);
      Sv.vx = 390;
      Sv.vy = 1420;
      Sv.vz = 20;
      Rot.vx = -ANG_90;
      Rot.vy = ANG_135;
      Rot.vz = 0;
      Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP_ptr->Workm, &Sv, &Rot);
      Sv.vx = 100;
      Sv.vy = 1420;
      Sv.vz = -100;
      Rot.vx = -ANG_45;
      Rot.vy = ANG_45;
      Rot.vz = -0x300;
      Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP_ptr->Workm, &Sv, &Rot);
      Sv.vx = 100;
      Sv.vy = 1420;
      Sv.vz = 140;
      Rot.vx = ANG_45;
      Rot.vy = -ANG_45;
      Rot.vz = -0x300;
      Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP_ptr->Workm, &Sv, &Rot);
      Sv.vx = 218;
      Sv.vy = 389;
      Sv.vz = -38;
      Esp_call(ESP_BIT(0, 0, 1, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP_ptr->Workm, &Sv, 0);
    }
    if (pEm->Move_cnt % 6 == 0) {
      Sv.vx = 190;
      Sv.vy = 1300;
      Sv.vz = 20;
      Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP_ptr->Workm, &Sv, 0);
      Sv.vx = 218;
      Sv.vy = 389;
      Sv.vz = -38;
      pEsp = (unsigned char *)Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP_ptr->Workm, &Sv, 0);
      if (pEsp != (uchar *)-1) {
        *(short *)(pEsp + 0x10) = 20;
        *(short *)(pEsp + 0x12) = -40;
      }
    }
    if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
      if (--pEm->Dest_z == 0) {
        pEm->Routine_3++;
      }
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x400);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  case 2:
    SET_MOTION(pEm, 9, 0, 3, 0);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32(0x30009);
    pEm->Routine_3++;
  case 3:
    pEm->Routine_3 += Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200);
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x400);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  case 4:
    SET_ROUTINE_2_3(pEm, 6, 0);
    break;
  }
}

void Spl_sce0a_03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, (pEm->Routine_2 != 3 ? 7 : 0) + 0x70000);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Routine_2 != 3 ? 7 : 0) + 0x70000);
  case 1:
    if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x10200)) {
      SET_ROUTINE(pEm, RT_SCE, 6, 0, 0);
      pEm->Neck_flg &= ~NECK_FORWARD;
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
    }
    pEm->Be_flg |= BE_LIMB;
    Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x10200);
    Limb_move((struct LIMB_WORK *)pEm, 0x200);
    break;
  }
}

void Spl_sce0a_04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, 7, 0, 7, 0);
    *(ulong *)((uchar *)pEm + 0x1A0) = Swap32(0x70007);
  }
  if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, pEm->pWep_limb_kan_t_ptr, pEm->pWep_limb_seq_t_ptr, 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  Get_le16(pEm->pNow_seq) & 0x200;
}

void Spl_sce0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->pEnemy_ptr = G.pEnemy[pEm->Dest_z + 2];
  pEm->pSub1_kan_t_ptr = pEm->pEnemy_ptr->pSub1_kan_t_ptr;
  pEm->pSub1_seq_t_ptr = pEm->pEnemy_ptr->pSub1_seq_t_ptr;
  Spl_sce_grab(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr);
}

void Spl_sce_grab(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mv[2] = {0, 3};
  SVECTOR Sv;
  short Ofs[2][3] = {{0, 200, 100}, {-100, 100, -200}};
  ENEMY_WORK *pTg;
  PARTS_W *pP_ptr;
  short X;
  short Z;

  pTg = pEm->pEnemy_ptr;
  pEm->Sce_free0 = Cdir_ck(pTg, pEm);
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Mv[pEm->Sce_free0] + 0x30000);
    pEm->Routine_2 = 1;
    pEm->Timer0 = ANG_180;
    pEm->Timer2 = 0;
    if (pEm->Sce_free0 & 1) {
      pEm->Timer0 = 0;
    }
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Timer1 = 0;
    Set_base_pos(pEm, Kan, Seq, 0);
    pEm->Be_flg |= (BE_GRAB | BE_NO_PUSH);
    pTg->Be_flg |= BE_GRAB;
  case 1:
    Goto01(pEm, pTg->Cdir_y + pEm->Timer0, 208);
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    pEm->Cdir_y += pEm->Timer0;
    Null_pos_set_hokan(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= pEm->Timer0;
    pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - X)) >> 2;
    pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Z)) >> 2;
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      if (pEm->Dest_x == 0) {
        pEm->Routine_2 = 4;
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
      } else {
        pEm->Routine_2++;
      }
    }
    break;
  case 2:
    SET_MOTION_W(pEm, Mv[pEm->Sce_free0] + 1);
    pEm->Routine_2 = 3;
  case 3:
    if (!Blood_off_ck() && pEm->Move_cnt == 15) {
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Sv.vx = Ofs[pEm->Sce_free0 & 1][0];
      Sv.vy = Ofs[pEm->Sce_free0 & 1][1];
      Sv.vz = Ofs[pEm->Sce_free0 & 1][2];
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, pEm->Cdir_y + Rnd() * 2 - 0x100 + ((pEm->Sce_free0 & 1) << 11)),
                  &pP_ptr->Workm, &Sv, 0);
      pEm->Timer2 = 0;
    }
    pEm->Cdir_y += pEm->Timer0;
    Null_pos_set(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= pEm->Timer0;
    if (Joint_move2(pEm, Kan, Seq, 0x100)) {
      if (--pEm->Dest_x == 0) {
        pEm->Routine_2++;
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
      }
    }
    break;
  case 4:
    SET_MOTION_W(pEm, Mv[pEm->Sce_free0] + 0x70002);
    pEm->Routine_2 = 5;
    if (!Blood_off_ck() && pEm->Timer2) {
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Sv.vx = Ofs[pEm->Sce_free0 & 1][0];
      Sv.vy = Ofs[pEm->Sce_free0 & 1][1];
      Sv.vz = Ofs[pEm->Sce_free0 & 1][2];
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x17D0, pEm->Cdir_y + Rnd() * 2 - 0x100 + ((pEm->Sce_free0 & 1) << 11)),
                  &pP_ptr->Workm, &Sv, 0);
    }
  case 5:
    X = pEm->Pos_x;
    Z = pEm->Pos_z;
    pEm->Cdir_y += pEm->Timer0;
    Null_pos_set_hokan(pEm, Kan, Seq, 0);
    pEm->Cdir_y -= pEm->Timer0;
    pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - X)) >> 3;
    pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Z)) >> 3;
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
    if (pEm->Move_cnt == 8) {
      pEm->Be_flg &= ~BE_GRAB;
      pTg->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    }
    break;
  case 6:
    pEm->Routine_1 = 6;
    pEm->Routine_2 = 0;
    pEm->Sce_kan_sel = pEm->Sce_mot = 0;
    pEm->Neck_flg &= ~NECK_FORWARD;
    break;
  }
}

short Spl_stairs_dir_tbl[10] = {0x0, 0x800, 0xC00, 0x400, 0x200, 0xA00, 0xE00, 0x600, 0x0, 0x0};

void Spl_sce14(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Spl_sce15(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 7, 0);
    pEm->Routine_2 = 1;
  case 1:
    if (Spl_sce_mv03(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr)) {
      Flg_on(G.Room_flg, pEm->Sce_set_flg);
      pEm->Routine_1 = 6;
      pEm->Routine_2 = 0;
      pEm->Sce_kan_sel = pEm->Sce_mot = 0;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_1 = 0x15;
        pEm->Routine_2 = 2;
      }
    }
    break;
  }
  if (!(pEm->Sce_flg & SCEF_NO_SE) && (Get_le16(pEm->pNow_seq) & 0x200)) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xb, pEm);
  }
}

uchar Spl_sce_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 350) == 0) {
    Joint_move2(pEm, Kan, Seq, 0x200);
    return 1;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Sce_free0);
  Joint_move2(pEm, Kan, Seq, 0x200);
  return 0;
}

uchar Spl_sce_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Rev) {
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (1 - ((ushort)pEm->Spd_x >> 15) * 2) * pEm->Sce_free0);
  Joint_move2(pEm, Kan, Seq, Rev << 16 | 0x200);
  Add_speedXZ(pEm, Rev);
  if (SquareRoot0((pEm->Pos_x - pEm->Dest_x) * (pEm->Pos_x - pEm->Dest_x) +
                  (pEm->Pos_z - pEm->Dest_z) * (pEm->Pos_z - pEm->Dest_z)) < 105) {
    return 1;
  }
  return 0;
}

uchar Spl_sce_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Goto01(pEm, pEm->Dest_x, pEm->Dest_z);
  Joint_move2(pEm, Kan, Seq, 0x200);
  return pEm->Cdir_y == pEm->Dest_x;
}

void Spl_sce_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    pEm->Hokan_flg = 7;
    if (pEm->Sce_flg & SCEF_NO_BLEND) {
      pEm->Hokan_flg = 0;
    }
    Spd_get_hokan(pEm, Kan, Seq, (pEm->Sce_flg & SCEF_REVERSE) >> 7);
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, (pEm->Sce_flg & SCEF_REVERSE) >> 7);
    if (pEm->Sce_flg & SCEF_HALF_SPEED) {
      pEm->Spd_x >>= 1;
      pEm->Spd_y >>= 1;
      pEm->Spd_z >>= 1;
    }
    if (Joint_move2(pEm, Kan, Seq, ((pEm->Sce_flg & SCEF_REVERSE) >> 7) << 16 | 0x200)) {
      pEm->Routine_2 = 2;
      if (pEm->Sce_flg & SCEF_LOOP) {
        pEm->Routine_2 = 1;
        if (pEm->Sce_flg & SCEF_HALF_SPEED) {
          pEm->Sce_flg |= SCEF_ODD_FRAME;
        }
      }
      pEm->Cdir_y += pEm->Sce_free1;
      if (!(pEm->Sce_flg & SCEF_NO_SPEED)) {
        Add_speedXZ(pEm, 0);
      }
      return;
    }
      if (!(pEm->Sce_flg & SCEF_NO_SPEED)) {
        Add_speedXZ(pEm, 0);
      }
      if (pEm->Sce_flg & SCEF_DOUBLE_SPEED) {
        if (Joint_move2(pEm, Kan, Seq, ((pEm->Sce_flg & SCEF_REVERSE) >> 7) << 16 | 0x200)) {
          pEm->Routine_2 = 2;
          if (pEm->Sce_flg & SCEF_LOOP) {
            pEm->Routine_2 = 1;
          }
          pEm->Cdir_y += pEm->Sce_free1;
        }
        if (!(pEm->Sce_flg & SCEF_NO_SPEED)) {
          Add_speedXZ(pEm, 0);
        }
      }
      pEm->Cdir_y += pEm->Sce_free0;
    break;
  case 2:
    break;
  }
}

uchar Spl_stairs_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq, long Rev) {
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (1 - ((ushort)pEm->Spd_x >> 15) * 2) * pEm->Sce_free0);
  Joint_move(pEm, (ulong)pEm->pStairs_kan_t_ptr, (ulong)pEm->pStairs_seq_t_ptr, Rev << 16 | 0x200);
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, pEm->pStairs_limb_kan_t_ptr, pEm->pStairs_limb_seq_t_ptr,
              (Rev ? 0x10000 : 0) + 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  pEm->Spd_x *= 4;
  pEm->Spd_x /= 3;
  Add_speedXZ(pEm, 0);
  if (SquareRoot0((pEm->Pos_x - pEm->Dest_x) * (pEm->Pos_x - pEm->Dest_x) +
                  (pEm->Pos_z - pEm->Dest_z) * (pEm->Pos_z - pEm->Dest_z)) < 100) {
    return 1;
  }
  return 0;
}

long Spl_stairs_walk_dir(ENEMY_WORK *pEm, long Flg) {
  long Ofs;
  long Mot;
  long Dir;
  short Type;

  Ofs = 0;
  Type = Spl_stairs_type(pEm);
  Ofs = Spl_stairs_dir_tbl[pEm->Slope & 7];
  Dir = Ofs;
  Ofs -= pEm->Cdir_y;
  Ofs &= 0xfff;
  if (Ofs < ANG_90 || Ofs > ANG_270) {
    if (Ofs < 600 || Ofs > 3496) {
      if (Flg) {
        pEm->Move_cnt *= 34;
        pEm->Move_cnt /= 30;
        if (pEm->Move_cnt > 2) {
          pEm->Move_cnt -= 3;
        } else {
          pEm->Move_cnt += 31;
        }
        Mot = Spl_stairs_mot_tbl[Type] << 2;
        if (pEm->Routine_0 == RT_MOVE && Spl_life_lv) {
          Mot = 12;
        }
        SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
        *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Move_cnt << 8) + 0x70000);
      }
      return Dir + 0x1000;
    }
    return Dir;
  }
  if (Ofs < 2648 && Ofs > 1448) {
    if (Flg) {
      pEm->Move_cnt *= 34;
      pEm->Move_cnt /= 30;
      if (pEm->Move_cnt > 3) {
        pEm->Move_cnt -= 2;
      } else {
        pEm->Move_cnt += 30;
      }
      Mot = (Spl_stairs_mot_tbl[Type] << 2) + 1;
      if (pEm->Routine_0 == RT_MOVE && Spl_life_lv) {
        Mot = 13;
      }
      SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
      *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Move_cnt << 8) + 0x70001);
    }
    return ((Dir + ANG_180) & 0xfff) + 0x1000;
  }
  return (Dir + ANG_180) & 0xfff;
}

long Spl_stairs_run_dir(ENEMY_WORK *pEm, long Flg) {
  long D;
  long Mot;
  long Dir;
  short Id;

  D = 0;
  Id = Spl_stairs_type(pEm);
  D = Spl_stairs_dir_tbl[pEm->Slope & 7];
  Dir = D;
  D -= pEm->Cdir_y;
  D &= 0xfff;
  if (D < ANG_90 || D > ANG_270) {
    if (D < 600 || D > 3496) {
      if (Flg) {
        Mot = Spl_stairs_mot_tbl[Id] * 4 + 2;
        if (pEm->Routine_0 == RT_MOVE && Spl_life_lv) {
          Mot = 0xe;
        }
        SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
        *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Move_cnt << 8) + 0x70000 + 2);
      }
      return Dir + 0x1000;
    }
    return Dir;
  }
  if (D < 2648 && D > 1448) {
    if (Flg) {
      Mot = Spl_stairs_mot_tbl[Id] * 4 + 3;
      if (pEm->Routine_0 == RT_MOVE && Spl_life_lv) {
        Mot = 0xf;
      }
      SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
      *(ulong *)((uchar *)pEm + 0x1A0) = Swap32((pEm->Move_cnt << 8) + 0x70000 + 3);
    }
    return ((Dir + ANG_180) & 0xfff) + 0x1000;
  }
  return (Dir + ANG_180) & 0xfff;
}

long Spl_stairs_type(ENEMY_WORK *pEm) {
  long Id;

  if (pEm->Model_type == 0) {
    return 0;
  }
  Id = pEm->Id;
  if (Id < 8) {
    return 0;
  }
  if (Id < 16) {
    return 1;
  }
  return Id - 0x4E;
}
