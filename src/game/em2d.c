#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "em_sub.h"
#include "pad.h"
#include "sub.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sound.h"

/* Wall hands (em2d, ID_ZON_HAND): hands that reach out of the wall and grab the player. */

/* ENEMY_WORK.Type, bits */
#define EM2D_TYPE_LEFT 1     /* a left hand; else a right one */
#define EM2D_TYPE_TIMER 0x10 /* counts down the timers all the hands share */
#define EM2D_TYPE_FLOOR 0x20 /* comes up out of the floor; no room has one */
#define EM2D_TYPE_ONCE 0x40  /* once hit, it does not come out again */

#define ROOM_EM2D_WAIT 0x7F     /* frames until the hands can catch again */
#define ROOM_EM2D_CATCH 0x80    /* the hands hold the player */

/* ENEMY_WORK.Free as this enemy uses it. */
typedef struct EM2D_FREE {
  short Dir_y;    /* 0x1CC */
  short Se_first; /* 0x1CE */
  short Pos_x;    /* 0x1D0 */
  short Pos_z;    /* 0x1D2 */
  short Pos_y;    /* 0x1D4 */
  short pad1D6;   /* 0x1D6 */
  ulong Rgb;      /* 0x1D8: hand color, faded in and out */
} EM2D_FREE;

#define EM2D_FP(pEm) ((EM2D_FREE *)(pEm)->Free)

void Em12d(ENEMY_WORK *pEm);
static void Em2d_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv00_br(ENEMY_WORK *pEm);
static void Em2d_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv01_br(ENEMY_WORK *pEm);
static void Em2d_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv02_br(void);
static void Em2d_mv02(void);
static void Em2d_mv03_br(ENEMY_WORK *pEm);
static void Em2d_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv04_br(void);
static void Em2d_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv05_br(void);
static void Em2d_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv06_br(void);
static void Em2d_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv07_br(void);
static void Em2d_mv07(void);
static void Em2d_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Dead(void);
static void Hand_display(ENEMY_WORK *pEm, uchar L_r, uchar On_off);
static void Hand_color(ENEMY_WORK *pEm, uchar L_r, ulong Rgb);
static void Pldamege_Em12d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_rot_spd(ENEMY_WORK *pEm, long Add_y, long Add_z);

static uchar P_hand[2][7] = {
  {1, 2, 3, 4, 5, 6, 7},
  {8, 9, 10, 11, 12, 13, 14},
};

static void (*Em2d_routine_0[8])() = {
  Em2d_Init, Em2d_Move, Em2d_Damage, Em2d_Die, Em2d_Scenario, 0, 0, Em2d_Dead,
};

static void (*Em2d_mv_br_type00[8])() = {
  Em2d_mv00_br, Em2d_mv01_br, Em2d_mv02_br, Em2d_mv03_br, Em2d_mv04_br, Em2d_mv05_br, Em2d_mv06_br,
  Em2d_mv07_br,
};

static void (*Em2d_mv_type00[8])() = {
  Em2d_mv00, Em2d_mv01, Em2d_mv02, Em2d_mv03, Em2d_mv04, Em2d_mv05, Em2d_mv06, Em2d_mv07,
};

static void (*Em2d_mv_br_type01[8])() = {
  Em2d_mv00_br, Em2d_mv01_br, Em2d_mv02_br, Em2d_mv03_br, Em2d_mv04_br, Em2d_mv05_br, Em2d_mv06_br,
  Em2d_mv07_br,
};

static void (*Em2d_mv_type01[8])() = {
  Em2d_mv00, Em2d_mv01, Em2d_mv02, Em2d_mv03, Em2d_mv04, Em2d_mv05, Em2d_mv06, Em2d_mv07,
};

static void (*Pldamage_Em2d_tbl[4])() = {
  Em2d_pldm00, Em2d_pldm00, Em2d_pldm00, Em2d_pldm00,
};

static void (*Em2d_Move_type[2])() = {
  Em2d_Move_type00, Em2d_Move_type01,
};

static void (*Em2d_sce[2])() = {
  0, 0,
};

static uchar Se_call;

void Em12d(ENEMY_WORK *pEm) {
  if ((G.Room_enemy_flg & ROOM_EM2D_WAIT) && (pEm->Type & EM2D_TYPE_TIMER)) {
    G.Room_enemy_flg--;
  }
  if (Se_call && (pEm->Type & EM2D_TYPE_TIMER)) {
    Se_call--;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  (*Em2d_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

static void Em2d_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  uchar i;
  GAME_WORK *pG;

  pG = &G;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Sce_flg = 0;
  pEm->Spd_x = 0;
  pEm->Spd_z = 0;
  pEm->Spd_y = 0;
  if (pEm->Type & EM2D_TYPE_FLOOR) {
    pEm->Cdir_z = -ANG_90;
  }
  pG->pPldamage_Em[0x1d] = Pldamege_Em12d;
  pEm->Timer0 = Rnd() & 0xf;
  EM2D_FP(pEm)->Dir_y = pEm->Cdir_y;
  EM2D_FP(pEm)->Pos_x = pEm->Pos_x;
  EM2D_FP(pEm)->Pos_z = pEm->Pos_z;
  EM2D_FP(pEm)->Pos_y = pEm->Pos_y;
  EM2D_FP(pEm)->Se_first = 0;
  pEm->Life = 250;
  if (pEm->Type & EM2D_TYPE_LEFT) {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[1][0]];
    pEm->Neck_flg = 0;
    pEm->Neck_no = P_hand[1][0];
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 96;
    NECK_FP(pP_ptr)->Add_dir_z = 96;
    NECK_FP(pP_ptr)->L_rot_y = ANG_45;
    NECK_FP(pP_ptr)->L_rot_z = 312;
    i = 7;
    do {
      pP_ptr = &pEm->pSin_parts_ptr[P_hand[0][i - 1]];
      pP_ptr->Be_flg = 0;
    } while (--i);
    Hand_display(pEm, 1, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[0][0]];
    pEm->Neck_flg = 0;
    pEm->Neck_no = P_hand[0][0];
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 96;
    NECK_FP(pP_ptr)->Add_dir_z = 96;
    NECK_FP(pP_ptr)->L_rot_y = ANG_45;
    NECK_FP(pP_ptr)->L_rot_z = 312;
    i = 7;
    do {
      pP_ptr = &pEm->pSin_parts_ptr[P_hand[1][i - 1]];
      pP_ptr->Be_flg = 0;
    } while (--i);
    Hand_display(pEm, 0, 0);
  }
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 0;
  pEm->Hit_top = 0;
  pEm->Hit_rate0 = 0;
  pEm->Hit_rate1 = 0;
  pEm->Hit_r = 0;
  pEm->unk140 = 0;
  G.Room_enemy_flg = 0;
  Se_call = 0;
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
}

static void Em2d_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_Move_type[pEm->Type & EM2D_TYPE_LEFT])(pEm, Kan, Seq);
}

static void Em2d_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_mv_br_type00[pEm->Routine_1])(pEm);
  (*Em2d_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_mv_br_type01[pEm->Routine_1])(pEm);
  (*Em2d_mv_type01[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_mv00_br(ENEMY_WORK *pEm) {
  short Dir0;
  short Dir1;
  ulong LL;

  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 760);
  if (LL < 3000 && !Dir1 && pEm->Routine_2 == 2) {
    pEm->Routine_2 = 3;
    Hand_display(pEm, pEm->Type & EM2D_TYPE_LEFT, 1);
    pEm->Damage_cnt = 0;
    if (EM2D_FP(pEm)->Se_first == 1) {
      if (!Se_call) {
        Snd_se_enem(4, pEm);
        Se_call = 60;
      }
    } else {
      EM2D_FP(pEm)->Se_first = 1;
    }
    return;
  }
}

static void Em2d_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Routine_2 = 1;
      pEm->Cdir_y = EM2D_FP(pEm)->Dir_y;
      pEm->Pos_x = EM2D_FP(pEm)->Pos_x;
      pEm->Pos_y = EM2D_FP(pEm)->Pos_y;
      pEm->Pos_z = EM2D_FP(pEm)->Pos_z;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Spd_x = 1000;
      pEm->Spd_z = 0;
      pEm->Spd_y = 0;
      if (!(pEm->Type & EM2D_TYPE_FLOOR)) {
        Add_speedXZ(pEm, ANG_180);
      } else {
        Em2d_rot_spd(pEm, 0, 0);
        pEm->Pos_x -= pEm->Spd_x;
        pEm->Pos_y -= pEm->Spd_y;
        pEm->Pos_z -= pEm->Spd_z;
      }
      pEm->Timer0 = Rnd() & 0xf;
      EM2D_FP(pEm)->Rgb = 0;
      Hand_color(pEm, pEm->Type & EM2D_TYPE_LEFT, 0);
    case 1:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      break;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      } else if (pEm->Move_cnt < 11) {
        pEm->Spd_x = 100;
        pEm->Spd_z = 0;
        pEm->Spd_y = 0;
        if (!(pEm->Type & EM2D_TYPE_FLOOR)) {
          Add_speedXZ(pEm, 0);
        } else {
          Em2d_rot_spd(pEm, 0, 0);
          pEm->Pos_x += pEm->Spd_x;
          pEm->Pos_y += pEm->Spd_y;
          pEm->Pos_z += pEm->Spd_z;
        }
        Hand_color(pEm, pEm->Type & EM2D_TYPE_LEFT, EM2D_FP(pEm)->Rgb);
        EM2D_FP(pEm)->Rgb += 0xc0c0c;
      }
      break;
  }
}

static void Em2d_mv01_br(ENEMY_WORK *pEm) {
  short Ck;
  PARTS_W *pPt;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & EM2D_TYPE_LEFT][2]];
  Ck = L_pos_ckXZ((VECTOR *)&PL->Pos_x, (VECTOR *)pPt->Workm.t, 1000);
  if (Ck) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
}

static void Em2d_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mot_tbl[4] = {1, 2, 3, 5};

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, Mot_tbl[Rnd() & 3], 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0x1f) + 60;
      if (Rnd() & 1) {
        if (Rnd() & 1) {
          Snd_se_enem(0, pEm);
        } else {
          Snd_se_enem(1, pEm);
        }
      }
      pEm->Timer1 = (Rnd() & 0x1f) + 10;
    case 1:
      pEm->Cdir_y += Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 96);
      if (pEm->Cdir_y > EM2D_FP(pEm)->Dir_y + 384) {
        pEm->Cdir_y = EM2D_FP(pEm)->Dir_y + 384;
      }
      if (pEm->Cdir_y < EM2D_FP(pEm)->Dir_y - 384) {
        pEm->Cdir_y = EM2D_FP(pEm)->Dir_y - 384;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Hokan_flg = 15;
      }
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      }
      if (pEm->Timer1-- == 0) {
        SET_MOTION(pEm, Mot_tbl[Rnd() & 3], 0, 15, 0);
        pEm->Timer1 = (Rnd() & 0x1f) + 10;
      }
      break;
  }
}

static void Em2d_mv02_br(void) {
}

static void Em2d_mv02(void) {
}

static void Em2d_mv03_br(ENEMY_WORK *pEm) {
  short Ck;
  PARTS_W *pPt;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & EM2D_TYPE_LEFT][2]];
  Ck = L_pos_ckXZ((VECTOR *)&PL->Pos_x, (VECTOR *)pPt->Workm.t, 900);
  if (Ck && pEm->Move_cnt > 4 && !G.Room_enemy_flg) {
    if (!PL->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      G.Room_enemy_flg |= ROOM_EM2D_CATCH;
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
    }
  }
}

static void Em2d_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 15, 0);
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 48);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      break;
  }
}

static void Em2d_mv04_br(void) {
}

static void Em2d_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pPt;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 1;
      pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & EM2D_TYPE_LEFT][2]];
      pEm->Spd_x = (pPt->Workm.t[0] - PL->Pos_x) >> 2;
      pEm->Spd_z = (pPt->Workm.t[2] - PL->Pos_z) >> 2;
      pEm->Timer2 = 4;
      PL->pEnemy_ptr = pEm;
      SET_ROUTINE(PL, RT_EM_DAMAGE, 0, 0, 0);
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      Rumble_pulse(4, 0);
      Rumble_set(4, 250, 0);
      pEm->Timer1 = 150;
      if (PL->Life > 100) {
        pEm->Timer1 = 150;
      }
      pEm->Timer3 = 0;
      break;
    case 1:
      if (PL->Damage_cnt) {
        pEm->Timer3 = 1;
        G.Room_enemy_flg |= ~ROOM_EM2D_CATCH;
      }
      if (!pEm->Move_cnt && !pEm->Timer3) {
        Rumble_pulse(2, 0);
        Rumble_set(1, 180, 0);
        Rumble_set(2, 250, 1);
        if (Rnd() & 1) {
          Snd_se_enem(5, pEm);
        } else {
          Snd_se_enem(7, pEm);
        }
      }
      Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer1 = pEm->Timer1 - (Gacha_ch() * 2 + 1);
      if (pEm->Timer1 < 0) {
        pEm->Routine_2 = 2;
        if (!pEm->Timer3) {
          PL->Routine_2 = 2;
          Rumble_pulse(2, 0);
          Rumble_set(4, 100, 0);
        }
      }
      if (pEm->Timer2 && !pEm->Timer3) {
        PL->Pos_x += pEm->Spd_x;
        PL->Pos_z += pEm->Spd_z;
        pEm->Timer2--;
      }
      break;
    case 2:
      G.Room_enemy_flg = 60;
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      break;
  }
}

static void Em2d_mv05_br(void) {
}

static void Em2d_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(6, pEm);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Timer0 = (Rnd() & 0x1f) + 30;
        Hand_display(pEm, pEm->Type & EM2D_TYPE_LEFT, 0);
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        if (pEm->Type & EM2D_TYPE_ONCE) {
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
          pEm->Life = -1;
          pEm->Damage_cnt |= DAMAGE_LOCK;
        }
      }
      pEm->Spd_x = 100;
      pEm->Spd_z = 0;
      pEm->Spd_y = 0;
      if (!(pEm->Type & EM2D_TYPE_FLOOR)) {
        Add_speedXZ(pEm, ANG_180);
      } else {
        Em2d_rot_spd(pEm, 0, 0);
        pEm->Pos_x -= pEm->Spd_x;
        pEm->Pos_y -= pEm->Spd_y;
        pEm->Pos_z -= pEm->Spd_z;
      }
      Hand_color(pEm, pEm->Type & EM2D_TYPE_LEFT, EM2D_FP(pEm)->Rgb);
      EM2D_FP(pEm)->Rgb -= 0xc0c0c;
      break;
  }
}

static void Em2d_mv06_br(void) {
}

static void Em2d_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 1;
      break;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x100);
      if (!(PL->Damage_cnt & DAMAGE_LOCK)) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      break;
  }
}

static void Em2d_mv07_br(void) {
}

static void Em2d_mv07(void) {
}

static void Em2d_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2d_dm00(pEm, Kan, Seq);
}

static void Em2d_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong L;

  L = pEm->L_pl;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  if (Rnd() & 1) {
    Snd_se_enem(2, pEm);
  } else {
    Snd_se_enem(3, pEm);
  }
}

static void Em2d_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2d_die00(pEm, Kan, Seq);
}

static void Em2d_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pPt;
  SVECTOR Sv;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & EM2D_TYPE_LEFT][0]];
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  pEm->Life = 250;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  if (Rnd() & 1) {
    Snd_se_enem(2, pEm);
  } else {
    Snd_se_enem(3, pEm);
  }
}

static void Em2d_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_sce[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_Dead(void) {
}

static void Hand_display(ENEMY_WORK *pEm, uchar L_r, uchar On_off) {
  PARTS_W *pP_ptr;
  uchar i;

  i = 7;
  do {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[L_r][i - 1]];
    if (On_off) {
      pP_ptr->Be_flg2 |= BE2_DRAW;
    } else {
      pP_ptr->Be_flg2 &= ~BE2_DRAW;
    }
  } while (--i);
  if (On_off) {
    pEm->Be_flg &= ~BE_NO_OBA;
  } else {
    pEm->Be_flg |= BE_NO_OBA;
  }
}

static void Hand_color(ENEMY_WORK *pEm, uchar L_r, ulong Rgb) {
  PARTS_W *pP_ptr;
  uchar i;

  i = 7;
  pP_ptr = &pEm->pSin_parts_ptr[P_hand[L_r][0]];
  do {
    pP_ptr->Poly_rgb = Rgb;
    pP_ptr++;
  } while (--i);
}

static void Pldamege_Em12d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em2d_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pAi;

  pAi = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      pEm->Routine_2 = 1;
      Snd_se_stad(((Rnd() & 1) + 1) | 0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Damage_no = 0;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 3;
    case 3:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 4:
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      PL->Damage_cnt &= ~DAMAGE_LOCK;
      G.Room_enemy_flg &= ~ROOM_EM2D_CATCH;
      break;
  }
}

static void Em2d_rot_spd(ENEMY_WORK *pEm, long Add_y, long Add_z) {
  SVECTOR Rot;
  MATRIX M;

  Rot.vx = 0;
  Rot.vy = pEm->Cdir_y + Add_y;
  Rot.vz = pEm->Cdir_z + Add_z;
  RotMatrix(&Rot, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, (SVECTOR *)&pEm->Spd_x);
}
