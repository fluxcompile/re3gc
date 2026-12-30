#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "game_work.h"
#include "libgte.h"
#include "sub.h"
#include "em_func.h"
#include "em_sub.h"
#include "root_ck.h"
#include "spl_sce.h"

/* Scenario moves of enemies (Routine_0 RT_SCE, move picked by Routine_1), the counterpart of spl_sce.c. */

#define EM_SCE_IDLE 6

void Em_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce15(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
uchar Em_sce_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
uchar Em_sce_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
uchar Em_sce_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_sce_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em_sce_se(ENEMY_WORK *pEm);

/* Idle motion (low 6 bits); 0x80 takes it from the sub0 animation set. */
uchar Em_sce_stand_mot[39] = {
  0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
  0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
/* Walk motion. */
uchar Em_sce_walk_mot[39] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01,
};
/* Run motion. */
uchar Em_sce_run_mot[39] = {
  0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
  0x03, 0x03, 0x03, 0x02, 0x00, 0x05, 0x02, 0x05, 0x01, 0x00, 0x00, 0x02, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06, 0x03,
};
/* Motion of moves 07/08 (low 6 bits); 0x40 plays it backward in move 07. */
uchar Em_sce_alt_mot[39] = {
  0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
  0x40, 0x40, 0x40, 0x41, 0x00, 0x1D, 0x40, 0x1D, 0x40, 0x00, 0x00, 0x40, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00, 0x00, 0x05, 0x05, 0x04,
};
void (*Em_sce[25])() = {
  Em_sce00,  Em_sce01,  Em_sce02,  Em_sce03,  Em_sce04,  Em_sce05,  Em_sce06,
  Em_sce07,  Em_sce08,  Em_sce09,  Spl_sce00, Spl_sce00, Spl_sce00, Spl_sce00,
  Spl_sce00, Spl_sce00, Spl_sce00, Spl_sce00, Spl_sce00, Spl_sce00, Spl_sce14,
  Em_sce15,  Spl_sce00, Spl_sce00, 0,
};

void Em_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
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
    (*Em_sce[pEm->Routine_1])(pEm, Kan, Seq);
    pEm->Sce_flg &= ~SCEF_ODD_FRAME;
  } else if (pEm->Routine_1 != 0x14) {
    if (!(pEm->Sce_flg & SCEF_ODD_FRAME)) {
      (*Em_sce[pEm->Routine_1])(pEm, Kan, Seq);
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
  if (pEm->Neck_flg & NECK_SCE) {
    Rot_neck(pEm, pEm->Cdir_y);
  }
}

void Em_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em_sce_mv00(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr);
  Em_sce_se(pEm);
}

void Em_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em_sce_mv00(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Em_sce_se(pEm);
}

void Em_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em_sce_mv00(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr);
  Em_sce_se(pEm);
}

void Em_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em_sce_mv00(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr);
  Em_sce_se(pEm);
}

/* Walk to Dest_x/Dest_z. */
void Em_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = Em_sce_walk_mot[pEm->Id - 0x10];
  Kan = (ulong)pEm->pKan_t_ptr;
  Seq = (ulong)pEm->pSeq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7F) {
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
      if (Em_sce_mv01(pEm, Kan, Seq)) {
        Spd_get_hokan(pEm, Kan, Seq, 0);
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Em_sce_mv02(pEm, Kan, Seq, 0)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 4;
          pEm->Routine_2 = 2;
        }
      }
      break;
  }
  Em_sce_se(pEm);
}

/* Run to Dest_x/Dest_z. */
void Em_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Mot;

  Mot = Em_sce_run_mot[pEm->Id - 0x10];
  Kan = (ulong)pEm->pKan_t_ptr;
  Seq = (ulong)pEm->pSeq_t_ptr;
  if (pEm->Sce_kan_sel & 0x80) {
    switch (pEm->Sce_kan_sel & 0x7F) {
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
      if (Em_sce_mv01(pEm, Kan, Seq)) {
        Spd_get_hokan(pEm, Kan, Seq, 0);
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Em_sce_mv02(pEm, Kan, Seq, 0)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 5;
          pEm->Routine_2 = 2;
        }
      }
      break;
  }
  Em_sce_se(pEm);
}

/* Idle. */
void Em_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Em_sce_stand_mot[pEm->Id - 0x10] & 0x3F) + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      if (Em_sce_stand_mot[pEm->Id - 0x10] & 0x80) {
        Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      } else {
        Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
      }
  }
}

void Em_sce07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Em_sce_alt_mot[pEm->Id - 0x10] & 0x3F) + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, Em_sce_alt_mot[pEm->Id - 0x10] & 0x40);
      if (Em_sce_mv02(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, Em_sce_alt_mot[pEm->Id - 0x10] & 0x40)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 7;
          pEm->Routine_2 = 2;
        }
      }
  }
  Em_sce_se(pEm);
}

void Em_sce08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Spd_z = 0;
      SET_MOTION_W(pEm, (Em_sce_alt_mot[pEm->Id - 0x10] & 0x3F) + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
      if (Em_sce_mv02(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 8;
          pEm->Routine_2 = 2;
        }
      }
  }
  Em_sce_se(pEm);
}

/* Turn on the spot to face Dest_x/Dest_z. */
void Em_sce09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Em_sce_walk_mot[pEm->Id - 0x10] & 0x3F) + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      if (Em_sce_mv01(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 9;
          pEm->Routine_2 = 2;
        }
      }
  }
  Em_sce_se(pEm);
}

/* Turn on the spot to the direction in Dest_x. */
void Em_sce15(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Em_sce_walk_mot[pEm->Id - 0x10] & 0x3F) + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      if (Em_sce_mv03(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr)) {
        Flg_on(G.Room_flg, pEm->Sce_set_flg);
        pEm->Routine_1 = EM_SCE_IDLE;
        pEm->Routine_2 = 0;
        if (pEm->Sce_flg & SCEF_LOOP) {
          pEm->Routine_1 = 0x15;
          pEm->Routine_2 = 2;
        }
      }
  }
  Em_sce_se(pEm);
}

/* Turn toward Dest_x/Dest_z; 1 once facing it. */
uchar Em_sce_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 350)) {
    Joint_move(pEm, Kan, Seq, 0x200);
    return 1;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Sce_free0);
  Joint_move(pEm, Kan, Seq, 0x200);
  return 0;
}

/* Move toward Dest_x/Dest_z; 1 once within 100 of it. */
uchar Em_sce_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Sce_free0 * (1 - (((ushort)pEm->Spd_x >> 15) << 1)));
  Joint_move(pEm, Kan, Seq, (R_flg << 16) | 0x200);
  Add_speedXZ(pEm, 0);
  if (SquareRoot0((pEm->Pos_x - pEm->Dest_x) * (pEm->Pos_x - pEm->Dest_x) +
                  (pEm->Pos_z - pEm->Dest_z) * (pEm->Pos_z - pEm->Dest_z)) < 100) {
    return 1;
  }
  return 0;
}

/* Turn to the direction in Dest_x; 1 once there. */
uchar Em_sce_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Goto01(pEm, pEm->Dest_x, pEm->Dest_z);
  Joint_move(pEm, Kan, Seq, 0x200);
  return pEm->Cdir_y == pEm->Dest_x;
}

/* Play a motion of the animation set Kan/Seq. */
void Em_sce_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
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
      if (Joint_move(pEm, Kan, Seq, (((pEm->Sce_flg & SCEF_REVERSE) >> 7) << 16) | 0x200)) {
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
        if (Joint_move(pEm, Kan, Seq, (((pEm->Sce_flg & SCEF_REVERSE) >> 7) << 16) | 0x200)) {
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

static void Em_sce_se(ENEMY_WORK *pEm) {
  if (!(pEm->Sce_flg & SCEF_NO_SE)) {
    Em_seq_sound(pEm);
  }
}
