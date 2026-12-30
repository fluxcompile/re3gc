#include "types.h"
#include "debug_print.h"
#include "snd_work.h"
#include "main_work.h"
#include "byteorder.h"
#include "diedemo.h"
#include "game_work.h"
#include "em_work.h"
#include "pad_key.h"
#include "be_flg.h"
#include "SND.h"
#include "libgte.h"
#include "monitor.h"
#include "shi_tsk.h"
#include "moji_work.h"
#include "game_data.h"
#include "room.h"
#include "sys_flg.h"
#include "em_func.h"
#include "sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "esp.h"
#include "pad.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "tmd.h"
#include "em_id.h"

/* Death scene: fade out, spin the camera around the body, then the death sheet (diespr.c). */

/* The camera cut entries (0x1C bytes). */
typedef struct CUTINFO {
  long Radius;            /* 0x00 */
  long P_radius;          /* 0x04 */
  short Addpos;           /* 0x08 */
  short Prad;             /* 0x0A */
  short P_theta;          /* 0x0C */
  short Mrad;             /* 0x0E */
  short M_theta;          /* 0x10 */
  short P_viewp;          /* 0x12 */
  ushort Wait_ctr;        /* 0x14 */
  short R_obj;            /* 0x16 */
  short R_ptr;            /* 0x18 */
  short Free;             /* 0x1A */
} CUTINFO;

/* The camera switch area the scene installs (G 0x2148), 0x18 with padding. */
typedef struct DIE_VCUT {
  uchar Be_flg;           /* 0x00 */
  uchar nFloor;           /* 0x01 */
  uchar Fcut;             /* 0x02 */
  uchar Tcut;             /* 0x03 */
  short Xz[4][2];         /* 0x04 */
  uchar pad14[4];         /* 0x14 */
} DIE_VCUT;

void Die_move_fade_out(void);
void Die_move_delay(void);
void Die_move_flash(void);
void Die_move_wait(void);
void Die_jill_se(void);
void Die_move_pause(void);
void Die_move_main(void);
void Die_move_out(void);
void Die_move_end(void);
void Die_demo_move(void);
void Die_move_set_cut(void);
void Die_move_set_cut_usual(void);
void Die_enemy_set(void);
void Die_killer_show(void);
void Die_jill_set(void);
void Die_pause_cut_pl(void);
void Die_pause_cut_jill(void);
void Die_enemy_fade(void);
void Spiral_move(void);
void Spiral_move2(void);
void Die_light_set(void);
extern void (*pDie_move_tbl[8])(void);

static short Critical_wait[11] = {36, 15, 20, 0, 30, 10, 0, 0, 0, 0, 0};

static short Die_rumble_tbl[107] = {
  6, 38, 136, 2, 6, 116, 0, 2, 14, 255, 6, 3, 41, 204, 20, 1,
  6, 0, -1, 2, 3, 76, 0, 2, 6, 108, 3, 2, 8, 255, 9, 2,
  6, 184, 16, 2, 11, 224, 22, 3, 58, 9372, 33, 2, 6, 164, 46, 2,
  6, 132, 63, 2, 6, 96, 79, 1, 3, 0, 1, 4, 8, 1, 5, 22,
  1, 3, 31, -1, 2, 9, 255, 4, 2, 4, 120, 13, 2, 6, 196, 17,
  2, 17, 160, 24, 3, 49, 208, 41, 1, 6, 0, 1, 2, 13, 1, 7,
  20, 1, 1, 32, 1, 1, 48, 1, 2, 53, -1,
};

static CUTINFO Cutinfo_init[11] = {
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {4000, 13, 13, 2, 600, -9, 800, 600, 76, 0, 0, 0},
  {4000, 13, 13, 2, 600, -9, 800, 600, 76, 0, 0, 0},
  {5100, 13, 13, 2, 600, -5, 1650, 1100, 140, 1, 0, 0},
  {5100, 13, 13, 2, 600, -5, 1650, 1100, 140, 1, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
};

static CUTINFO Cutinfo[11] = {
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
  {4000, 13, 13, 2, 600, -9, 800, 600, 76, 0, 0, 0},
  {4000, 13, 13, 2, 600, -9, 800, 600, 76, 0, 0, 0},
  {5100, 13, 13, 2, 600, -5, 1650, 1100, 140, 1, 0, 0},
  {5100, 13, 13, 2, 600, -5, 1650, 1100, 140, 1, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0},
};

static CUTINFO Cutinfo_jill = {6100, 8, 13, 2, 600, -5, 1650, 1100, 185, 1, 0, 0};

typedef struct DIE_WAIT {
  ushort Wait;            /* 0x00 */
  ushort Slow_flg;        /* 0x02: moves one frame in three */
} DIE_WAIT;

static DIE_WAIT Die_wait_tbl[11] = {
  {0x28, 0}, {0x28, 0}, {0x3C, 0}, {0x28, 0}, {0x28, 0}, {0x28, 0},
  {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 0},
};

static uchar Critical_id[11] = {0x00, 0x10, 0x20, 0x22, 0x24, 0x23, 0x34, 0x35, 0x36, 0x00, 0x00};

void (*pDie_move_tbl[8])(void) = {
  Die_move_fade_out, Die_move_delay, Die_move_flash, Die_move_wait, Die_move_pause, Die_move_main, Die_move_out, Die_move_end,
};

const CUTINFO Cutinfo_9_init = {3000, 8, -5, 2, 600, 2, 1500, -1000, 0, 0, 0, 0};

DIEDEMO Diedemo;
DIE_VCUT Dievcut;
ulong Die_skip_ok;

void (*Die_jill_se_tbl[2])(void) = {Die_jill_se, 0};

void Die_demo_init(void) {
  Cutinfo[9] = Cutinfo_9_init;
  memset(&Diedemo, 0, sizeof(DIEDEMO));
  Die_skip_ok = 0;
  memset(&Dievcut, 0, 0x14);
}

void Die_demo(void) {
  Diedemo.Rno = 0;
  Diedemo.Ctr = 0;
  while (1) {
    if (Die_skip_ok) {
      if (G.Padd_trg & PADD_START) {
        Fade_set(0, 0, 2, 2, 0, -1, 32);
        Die_skip_ok = 0;
        if ((G.System_flg & SYS_TIME_UP) && (G.Status_flg & STAT_XA_PLAY)) {
          Xa_stop();
        }
        G.Stop_flg |= STOP_PAD;
      }
    } else if (Fade_status(0) & 4) {
      Diedemo.Rno = 7;
    }
    Die_demo_move();
    Task_sleep(1);
  }
}

void Die_demo_move(void) {
  pDie_move_tbl[Diedemo.Rno]();
}

void Die_move_fade_out(void) {
  GAME_WORK *pG;
  long i;
  uchar enem;

  DPRINTF("set die demo bgm fade out\n");
  pG = &G;
  Diedemo.Free = 0x400;
  Diedemo.Addpos = 0;
  Diedemo.Ctr = 0;
  Diedemo.Slow_ctr = 0;
  Diedemo.Daddpos = 0;
  Diedemo.S_trans_flg = 0;
  Diedemo.Id_ctr = 10;
  if (G.System_flg & SYS_EM_KILL) {
    enem = PL->pEnemy_ptr->Id;
    if (enem < 0x20) {
      Diedemo.Id_ctr = 1;
    } else {
      while (Critical_id[Diedemo.Id_ctr] != enem && Diedemo.Id_ctr) {
        Diedemo.Id_ctr--;
      }
    }
    Diedemo.Wait_ctr = Critical_wait[Diedemo.Id_ctr];
  } else {
    Diedemo.Id_ctr = 0;
    Diedemo.Wait_ctr = Critical_wait[0];
  }
  G.Stop_flg |= STOP_SCE;
  G.Stop_flg |= STOP_PAD;
  G.Status_flg |= STAT_CUT_LOCK;
  G.Status_flg |= STAT_STATUS_LOCK;
  G.Status_flg &= ~STAT_RAIN;
  G.Status_flg &= ~STAT_QUAKE1;
  G.Status_flg &= ~STAT_QUAKE2;
  pl_bow_clr(PL);
  Bow_lamp_init();
  if (G.Status_flg & STAT_XA_PLAY) {
    Xa_stop();
  }
  if (G.Stage_no == 0 && G.Room_no == 0x1C) {
    SndAllKeyOffSE();
  }
  Moji.Mess_flg = 0;
  G.Next_cut_no = G.Cut_no;
  PL->Damage_cnt = DAMAGE_LOCK;
  G.pEnemy[1]->Damage_cnt = DAMAGE_LOCK;
  if (G.System_flg & SYS_TIME_UP) {
    if (G.System_flg & SYS_MERCENARIES) {
      Xa_play(3, 0x18);
      G.Status_flg |= STAT_XA_PLAY;
      Rumble_play((ushort *)Die_rumble_tbl, 0);
    } else {
      switch (G.Stage_no + 1) {
      case 4:
        Snd_se_stad(0x208, 0, 0, 0);
        Task_sleep(0x25);
        Xa_play(3, 0x19);
        G.Status_flg |= STAT_XA_PLAY;
        Rumble_play((ushort *)Die_rumble_tbl, 1);
        break;
      case 5:
        if (G.Room_no == 9) {
          Xa_play(3, 0x1F);
          G.Status_flg |= STAT_XA_PLAY;
        } else {
          Xa_play(3, 0x1A);
          G.Status_flg |= STAT_XA_PLAY;
          Rumble_play((ushort *)Die_rumble_tbl, 2);
        }
        break;
      }
    }
    Diedemo.Id_ctr = 10;
    Diedemo.Wait_ctr = Critical_wait[10];
  } else {
    G.Status_flg &= ~STAT_TIMER;
    G.Status_flg &= ~STAT_RADAR;
  }
  if (Flg_ck(G.Scenario_flg, 0xC2)) {
    Diedemo.Jill_flg = 1;
    Diedemo.Id_ctr = 9;
    Cutinfo[9] = Cutinfo_jill;
    Diedemo.Wait_ctr = 20;
    PL->pEnemy_ptr = G.pEnemy[2];
    Diedemo.Free2 = 1;
    G.System_flg |= SYS_EM_KILL;
  }
  Main.Vloop = 3;
  Diedemo.Rno++;
  for (i = 0; i < 11; i++) {
    Cutinfo[i] = Cutinfo_init[i];
  }
}

void Die_move_delay(void) {
  if (--Diedemo.Wait_ctr < 0) {
    Diedemo.Rno++;
  }
}

void Die_move_flash(void) {
  if (Flg_ck(G.Scenario_flg, 0xC2)) {
    Snd_se_stad(0x20A, 0, 0, 0);
  }
  Fade_set(1, 1, 2, 1, 0, -1, 30);
  Diedemo.Rno++;
}

void Die_move_wait(void) {
  SND_WORK *pS;
  ulong i;
  ulong j;
  long add;
  ulong n;

  pS = &Snd;
  if (Fade_status(1)) {
    Main.Vloop = 2;
  }
  if ((ushort)Diedemo.Free < 0x7FFF) {
    Diedemo.Ctr += Diedemo.Addpos;
    Diedemo.Addpos += 2;
    Diedemo.Slow_ctr++;
    if (Diedemo.Slow_ctr < 3) {
      if (Die_wait_tbl[Diedemo.Id_ctr].Slow_flg & 1) {
        G.Stop_flg |= STOP_ALL;
      }
    } else {
      if (Die_wait_tbl[Diedemo.Id_ctr].Slow_flg & 1) {
        G.Stop_flg ^= STOP_MOVE;
      }
      Diedemo.Slow_ctr = 0;
      SndAllFadeOutSE();
      pS->Bgm[0].Fade = 2;
      pS->Bgm[0].Vol = 16128;
      pS->Bgm[0].Step = 256;
      pS->Bgm[1].Fade = 2;
      pS->Bgm[1].Vol = 16128;
      pS->Bgm[1].Step = 256;
      pS->Bgm[2].Fade = 2;
      pS->Bgm[2].Vol = 16128;
      pS->Bgm[2].Step = 256;
      pS->Fade_mask = 0x80;
      pS->Fade_vol = 16383;
      pS->Fade_step = 0x100;
    }
    Diedemo.Free += Diedemo.Ctr;
    if ((ushort)Diedemo.Free >= 0x7FFF) {
      Diedemo.Free = 0x7FFF;
      if (G.System_flg & SYS_TIME_UP) {
        if (G.Status_flg & STAT_XA_PLAY) {
          Rumble_set(1, 0xFA, 0);
          Diedemo.Ctr = 1;
          Diedemo.Addpos = 0;
          Diedemo.Free = 0x7FFE;
        } else {
          Rumble_ramp(0x3C, 0xFA, 0x78, 0);
        }
      }
    }
  } else {
    Die_skip_ok = 1;
    PL->Be_flg = PL->Be_flg & ~BE_NO_SHADOW;
    Diedemo.Ctr = Die_wait_tbl[Diedemo.Id_ctr].Wait;
    while (Diedemo.Ctr--) {
      Task_sleep(1);
    }
    G.pEnemy[0]->Be_flg |= BE_SWAY_RETURN;
    G.pEnemy[0]->Sway_x = 0;
    G.pEnemy[0]->Sway_z = 0;
    G.pEnemy[1]->Be_flg |= BE_SWAY_RETURN;
    G.pEnemy[1]->Sway_x = 0;
    G.pEnemy[1]->Sway_z = 0;
    if (Die_wait_tbl[Diedemo.Id_ctr].Slow_flg & 1) {
      G.Stop_flg |= STOP_ENEMY;
    }
    Diedemo.Slow_ctr = 0;
    Die_spr_load();
    if (!(Diedemo.Free2 & 1)) {
      G.Stop_flg |= STOP_PARTNER;
    } else {
      G.Stop_flg |= STOP_PLAYER;
    }
    G.System_flg |= SYS_DIE_SPR;
    G.pObj_work_end = G.Ob_model;
    for (j = 0; j < 32; j++) {
      G.Ob_model[j].Be_flg = 0;
    }
    Bg_set_mode(1, Swap32(0));
    Esp_kill(0x2000000, 0);
    PL->Be_flg |= BE_NO_SCA;
    n = G.pRoom->nOmodel;
    for (i = 0; i < n; i++) {
      G.Ob_model[i].Be_flg |= BE_NO_DRAW;
    }
    if (G.System_flg & SYS_EM_KILL) {
      Die_move_set_cut();
    } else {
      Die_move_set_cut_usual();
    }
    Task_sleep(1);
    Diedemo.Ctr = 0;
    if (G.System_flg & SYS_EM_KILL) {
      add = 1;
    } else {
      add = 2;
    }
    Diedemo.Rno += add;
    pS = (SND_WORK *)&Diedemo;
    if (Die_wait_tbl[((DIEDEMO *)pS)->Id_ctr].Slow_flg & 1) {
      G.Stop_flg &= ~STOP_MOVE;
    }
    G.Stop_flg &= ~STOP_PAD;
    Fade_set(1, 1, 0, 1, -1, 0, 30);
    Die_spr_init();
  }
}

void Die_move_set_cut(void) {
  CUTINFO *pCutinfo;
  MATRIX *pMx;
  ROOM_CUT *pRcut;

  pCutinfo = &Cutinfo[Diedemo.Id_ctr];
  Diedemo.pCutinfo = pCutinfo;
  Diedemo.Radius = pCutinfo->Radius;
  Diedemo.P_radius = pCutinfo->P_radius;
  if (!(Diedemo.Free2 & 1)) {
    Diedemo.Theta = PL->Cdir_y;
  } else {
    Diedemo.Theta = G.pEnemy[1]->Cdir_y;
  }
  Diedemo.Theta &= 0xFFF;
  if (!(Diedemo.Free2 & 1)) {
    if (Cdir_ck(PL, PL->pEnemy_ptr)) {
      Diedemo.Theta += pCutinfo->P_theta;
      Diedemo.Prad = pCutinfo->Prad;
    } else {
      Diedemo.Theta += pCutinfo->M_theta;
      Diedemo.Prad = pCutinfo->Mrad;
    }
  } else {
    if (Cdir_ck(G.pEnemy[1], PL->pEnemy_ptr)) {
      Diedemo.Theta += pCutinfo->P_theta;
      Diedemo.Prad = pCutinfo->Prad;
    } else {
      Diedemo.Theta += pCutinfo->M_theta;
      Diedemo.Prad = pCutinfo->Mrad;
    }
  }
  switch (pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      pMx = &PL->pSin_parts_ptr[pCutinfo->R_ptr].Workm;
    } else {
      pMx = &G.pEnemy[1]->pSin_parts_ptr[pCutinfo->R_ptr].Workm;
    }
    break;
  case 1:
    pMx = &PL->pEnemy_ptr->pSin_parts_ptr[pCutinfo->R_ptr].Workm;
    break;
  }
  pRcut = &Diedemo.Rcut;
  pRcut->View_p[1] = pMx->t[1] + pCutinfo->P_viewp;
  Diedemo.Addpos = pCutinfo->Addpos;
  Diedemo.Daddpos = 0;
  pRcut->View_r[0] = pMx->t[0];
  pRcut->View_r[2] = pMx->t[2];
  pRcut->View_r[1] = pMx->t[1] - 300;
  Die_enemy_set();
  Die_light_set();
  Spiral_move();
  Spiral_move2();
}

void Die_move_set_cut_usual(void) {
  MATRIX *pM;
  ROOM_CUT *pRcut;

  Diedemo.Ctr = 0;
  Diedemo.Radius = 3000;
  Diedemo.P_radius = 0;
  Diedemo.Addpos = 8;
  Diedemo.Daddpos = 1;
  Diedemo.Prad = 16;
  if (!(Diedemo.Free2 & 1)) {
    Diedemo.Theta = PL->Cdir_y;
  } else {
    Diedemo.Theta = G.pEnemy[1]->Cdir_y;
  }
  Diedemo.pCutinfo = Cutinfo;
  if (!(Diedemo.Free2 & 1)) {
    pM = &PL->pSin_parts_ptr->Workm;
  } else {
    pM = &G.pEnemy[1]->pSin_parts_ptr->Workm;
  }
  pRcut = &Diedemo.Rcut;
  pRcut->View_p[1] = pM->t[1] - 1000;
  pRcut->View_r[0] = pM->t[0];
  pRcut->View_r[2] = pM->t[2];
  pRcut->View_r[1] = pM->t[1] - 300;
  Die_enemy_set();
  Die_light_set();
  Spiral_move();
  Spiral_move2();
}

void Die_enemy_set(void) {
  GAME_WORK *pG;
  ENEMY_WORK *pEm;
  DIE_VCUT *pVcut;
  ulong i;
  ENEMY_WORK **ppEm;

  pVcut = &Dievcut;
  pG = &G;
  for (i = 0; i <= 3; i++) {
    pVcut->Xz[i][0] = 0;
    pVcut->Xz[i][1] = 0;
  }
  G.Cccut = pVcut;
  if (Diedemo.Free2 & 1) {
    pG->pEnemy[0]->Be_flg |= BE_NO_DRAW;
    pG->pEnemy[0]->Type |= TYPE_NO_MOVE;
  } else {
    pG->pEnemy[1]->Be_flg |= BE_NO_DRAW;
    pG->pEnemy[1]->Type |= TYPE_NO_MOVE;
  }
  pG->pEnemy[0]->Water = 0;
  pG->pEnemy[1]->Water = 0;
  for (ppEm = &pG->pEnemy[2]; ppEm != pG->pEnemy_end; ppEm++) {
    pEm = *ppEm;
    pG->pEm = pEm;
    if (pEm->Be_flg & BE_ACTIVE) {
      pEm->Be_flg |= BE_NO_DRAW;
      pEm->Type |= TYPE_NO_MOVE;
      pEm->Water = 0;
    }
  }
  if (G.System_flg & SYS_EM_KILL) {
    if (!(Diedemo.Jill_flg & 1)) {
      Die_killer_show();
    } else {
      Die_jill_set();
    }
  }
  if (G.System_flg & SYS_TIME_UP) {
    pG->pEnemy[0]->Be_flg |= BE_NO_DRAW;
    pG->pEnemy[1]->Be_flg |= BE_NO_DRAW;
  }
  switch (((ENEMY_WORK *)pG->Player)->pEnemy_ptr->Id) {
  case EM_TUISEKI:
  case EM_TUISEKI12:
    Diedemo.pEm = ((ENEMY_WORK *)pG->Player)->pEnemy_ptr;
    Diedemo.Fade_parts = 0x11;
    Diedemo.Fade_rgb = 0x80;
    break;
  case EM_TUISEKI2:
    Diedemo.pEm = ((ENEMY_WORK *)pG->Player)->pEnemy_ptr;
    Diedemo.Fade_parts = 0x17;
    Diedemo.Fade_rgb = 0x80;
    break;
  case EM_TUISEKI3:
    Diedemo.pEm = ((ENEMY_WORK *)pG->Player)->pEnemy_ptr;
    Diedemo.Fade_parts = 0x1E;
    Diedemo.Fade_rgb = 0x80;
    break;
  default:
    Diedemo.Fade_parts = 0;
    break;
  }
}

void Die_killer_show(void) {
  GAME_WORK *pG;
  ENEMY_WORK *pTarget;
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  long Id;

  pG = &G;
  pTarget = ((ENEMY_WORK *)pG->Player)->pEnemy_ptr;
  Id = pTarget->Id;
  switch (Id) {
  case EM_TUISEKI2:
    ((ENEMY_WORK *)pG->Player)->Be_flg |= BE_NO_SCA;
    pTarget->Pos_x += ((ENEMY_WORK *)pG->Player)->Pos_x;
    pTarget->Pos_z += ((ENEMY_WORK *)pG->Player)->Pos_z;
    ((ENEMY_WORK *)pG->Player)->Pos_x = ((ENEMY_WORK *)pG->Player)->Pos_z = 0;
  case EM_TUISEKI:
  case EM_TUISEKI12:
    pTarget->Be_flg ^= BE_NO_DRAW;
    pTarget->Type ^= TYPE_NO_MOVE;
    pTarget->Be_flg |= BE_NO_SCA;
    for (ppEm = &pG->pEnemy[2]; ppEm != pG->pEnemy_end; ppEm++) {
      pEm = *ppEm;
      pG->pEm = pEm;
      if (pEm->Id == EM_TUISEKI_SYO) {
        pEm->Be_flg ^= BE_NO_DRAW;
        pEm->Type ^= TYPE_NO_MOVE;
      }
    }
    break;
  case EM_HUNTER_S:
    pG->pEnemy[0]->Be_flg |= BE_NO_DRAW;
    pG->pEnemy[1]->Be_flg |= BE_NO_DRAW;
    break;
  }
}

void Die_jill_set(void) {
  GAME_WORK *pG;

  pG = &G;
  if (Flg_ck(G.Scenario_flg, 0xC2)) {
    pG->pEnemy[1]->Be_flg &= (ushort)~BE_NO_DRAW;
    pG->pEnemy[1]->Be_flg |= BE_NO_SCA;
    pG->pEnemy[1]->Type = pG->pEnemy[1]->Type & (ushort)~TYPE_NO_MOVE;
    pG->pEnemy[2]->Be_flg &= (ushort)~BE_NO_DRAW;
    pG->pEnemy[2]->Type = pG->pEnemy[2]->Type & (ushort)~TYPE_NO_MOVE;
    pG->pEnemy[3]->Be_flg &= (ushort)~BE_NO_DRAW;
    pG->pEnemy[3]->Type = pG->pEnemy[3]->Type & (ushort)~TYPE_NO_MOVE;
    pG->pEnemy[1]->Routine_0 = RT_EM_DIE;
    pG->pEnemy[1]->Routine_1 = 0;
    pG->pEnemy[1]->Routine_2 = 0;
    pG->pEnemy[1]->Routine_3 = 0;
    pG->pEnemy[1]->Pos_x = 0;
    pG->pEnemy[1]->Pos_z = 0;
    pG->pEnemy[1]->Old_x = 0;
    pG->pEnemy[1]->Old_z = 0;
    pG->pEnemy[2]->Pos_x = 0;
    pG->pEnemy[2]->Pos_z = 0;
    pG->pEnemy[2]->Old_x = 0;
    pG->pEnemy[2]->Old_z = 0;
    pG->pEnemy[2]->Routine_0 = RT_SCE;
    pG->pEnemy[2]->Routine_1 = 11;
    pG->pEnemy[2]->Routine_2 = 0;
    pG->pEnemy[2]->Routine_3 = 0;
    pG->pEnemy[2]->Type = pG->pEnemy[2]->Type ^ TYPE_PLC;
    G.Stop_flg &= ~STOP_PARTNER;
    G.Stop_flg |= STOP_PLAYER;
    Flg_off(G.Scenario_flg, 0xC2);
    Diedemo.Jill_se_no = 0;
  }
  Die_jill_se_tbl[Diedemo.Jill_se_no]();
}

void Die_jill_se(void) {
  Snd_se_stad(0x20B, 0, 0, 0);
  Task_sleep(50);
  Snd_se_stad(0x20C, 0, 0, 0);
}

void Die_move_pause(void) {
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  GAME_WORK *pG;

  pG = &G;
  if (Diedemo.Jill_flg & 1) {
    Die_pause_cut_jill();
  } else {
    Die_pause_cut_pl();
  }
  Spiral_move();
  Spiral_move2();
  if (++Diedemo.Ctr > Diedemo.pCutinfo->Wait_ctr) {
    Diedemo.P_radius = 0;
    Diedemo.Addpos = 1;
    Diedemo.Daddpos = 1;
    Diedemo.Prad = 16;
    Diedemo.Ctr = 0;
    Diedemo.pCutinfo->Wait_ctr = 0;
    for (ppEm = &pG->pEnemy[2]; ppEm != pG->pEnemy_end; ppEm++) {
      pEm = *ppEm;
      pG->pEm = pEm;
      if ((pEm->Be_flg & BE_ACTIVE) && (pEm->Id == EM_TUISEKI_SYO || pEm->Id == EM_TUISEKI3_SYO)) {
        pEm->Be_flg |= BE_NO_DRAW;
        pEm->Type |= TYPE_NO_MOVE;
      }
    }
    Diedemo.Rno++;
  }
}

void Die_pause_cut_pl(void) {
  MATRIX *pM;
  ROOM_CUT *pRcut;
  GAME_WORK *pG;

  pG = &G;
  switch (((ENEMY_WORK *)pG->Player)->pEnemy_ptr->Id) {
  case EM_TUISEKI2:
    if (Diedemo.Ctr == 0x73) {
      Diedemo.Radius = 3000;
      Diedemo.P_radius = 0;
      Diedemo.Addpos = 8;
      Diedemo.Daddpos = 1;
      Diedemo.Prad = 16;
      if (!(Diedemo.Free2 & 1)) {
        Diedemo.Theta = PL->Cdir_y;
      } else {
        Diedemo.Theta = G.pEnemy[1]->Cdir_y;
      }
      Diedemo.pCutinfo = Cutinfo;
      Diedemo.pCutinfo->Wait_ctr = Cutinfo[Diedemo.Id_ctr].Wait_ctr ;
      if (!(Diedemo.Free2 & 1)) {
        pM = &PL->pSin_parts_ptr->Workm;
      } else {
        pM = &G.pEnemy[1]->pSin_parts_ptr->Workm;
      }
      pRcut = &Diedemo.Rcut;
      pRcut->View_p[1] = pM->t[1] - 1000;
      pRcut->View_r[0] = pM->t[0];
      pRcut->View_r[2] = pM->t[2];
      pRcut->View_r[1] = pM->t[1] - 300;
      Die_light_set();
      Main.Vloop = 3;
    }
    if (Diedemo.Ctr == 0x78) {
      Main.Vloop = 2;
    }
    break;
  }
}

void Die_pause_cut_jill(void) {
  MATRIX *pM;
  ROOM_CUT *pRcut;
  GAME_WORK *pG;

  pG = &G;
  switch (((ENEMY_WORK *)pG->Player)->pEnemy_ptr->Id) {
  case EM_TUISEKI2:
    if (Diedemo.Ctr == 0xA0) {
      Diedemo.Radius = 3000;
      Diedemo.P_radius = 0;
      Diedemo.Addpos = 8;
      Diedemo.Daddpos = 1;
      Diedemo.Prad = 16;
      if (!(Diedemo.Free2 & 1)) {
        Diedemo.Theta = PL->Cdir_y;
      } else {
        Diedemo.Theta = G.pEnemy[1]->Cdir_y;
      }
      Diedemo.pCutinfo = Cutinfo;
      Diedemo.pCutinfo->Wait_ctr = Cutinfo[Diedemo.Id_ctr].Wait_ctr+ 20;
      if (!(Diedemo.Free2 & 1)) {
        pM = &PL->pSin_parts_ptr->Workm;
      } else {
        pM = &G.pEnemy[1]->pSin_parts_ptr->Workm;
      }
      pRcut = &Diedemo.Rcut;
      pRcut->View_p[1] = pM->t[1] - 1000;
      pRcut->View_r[0] = pM->t[0];
      pRcut->View_r[2] = pM->t[2];
      pRcut->View_r[1] = pM->t[1] - 300;
      Die_light_set();
      Main.Vloop = 3;
    }
    if (Diedemo.Ctr == 0xA5) {
      Main.Vloop = 2;
    }
    break;
  }
}

void Die_move_main(void) {
  DPRINTF(&Diedemo.Ctr);
  if (Main.Fade[1].Timer > 15 || Fade_status(1)) {
    Die_spr_move();
    if (G.System_flg & SYS_EM_KILL) {
    }
  }
  if (Diedemo.Ctr < 32) {
    Die_enemy_fade();
  }
  if (Diedemo.Ctr < 80) {
    Spiral_move();
  } else {
    Spiral_move2();
  }
  if (++Diedemo.Ctr == 170) {
    Diedemo.Addpos = 10;
    Diedemo.Daddpos = 1;
    Diedemo.Prad = 16;
    Diedemo.Ctr = 0;
    Diedemo.Rno++;
  }
}

void Die_move_out(void) {
  LIGHT_DATA *pLc;

  pLc = Light_data_get(&PL->Pos_x);
  Die_spr_move();
  Spiral_move();
  Spiral_move2();
  if (Diedemo.Ctr == 0) {
    Snd_se_stad(0xE, 0, 0, 0);
  }
  if (++Diedemo.Ctr == 90) {
    Fade_set(1, 1, 2, 0, 0x10101010, 0, 30);
  }
  if (Diedemo.Ctr > 162) {
    Diedemo.Rno++;
  }
  if (Diedemo.Ctr > 50) {
    pLc->Col[0][0] -= pLc->Col[0][0] != 0 ? 1 : 0;
    pLc->Col[0][1] -= pLc->Col[0][1] != 0 ? 1 : 0;
    pLc->Col[0][2] -= pLc->Col[0][2] != 0 ? 1 : 0;
    pLc->Col[1][0] -= pLc->Col[1][0] != 0 ? 1 : 0;
    pLc->Col[1][1] -= pLc->Col[1][1] != 0 ? 1 : 0;
    pLc->Col[1][2] -= pLc->Col[1][2] != 0 ? 1 : 0;
    pLc->Col[2][0] -= pLc->Col[2][0] != 0 ? 1 : 0;
    pLc->Col[2][1] -= pLc->Col[2][1] != 0 ? 1 : 0;
    pLc->Col[2][2] -= pLc->Col[2][2] != 0 ? 1 : 0;
    pLc->Amb[0] -= pLc->Amb[0] != 0 ? 1 : 0;
    pLc->Amb[1] -= pLc->Amb[1] != 0 ? 1 : 0;
    pLc->Amb[2] -= pLc->Amb[2] != 0 ? 1 : 0;
    pLc->L[0] -= pLc->L[0] > 100 ? 100 : 0;
  }
  Light_set(pLc, &G.pEnemy[0]->Pos_x);
}

void Die_move_end(void) {
  Bg_set_mode(1, Swap32(0));
  G.System_flg &= ~SYS_EM_KILL;
  G.System_flg &= ~SYS_DIE_SPR;
  G.System_flg &= ~SYS_GAME;
  G.System_flg &= ~SYS_TIME_UP;
  Diedemo.Rno = 0;
  Snd_sys_init2();
  Task_exit();
}

void Die_enemy_fade(void) {
  ulong i;
  PARTS_W *pParts;

  if (Diedemo.Fade_parts) {
    for (i = 0; i <= Diedemo.Fade_parts; i++) {
      pParts = &Diedemo.pEm->pSin_parts_ptr[i];
      pParts->Poly_rgb = Swap32(Swap32((uchar)Diedemo.Fade_rgb + ((uchar)Diedemo.Fade_rgb << 8) + ((uchar)Diedemo.Fade_rgb << 16)));
    }
    Diedemo.Fade_rgb -= 4;
    if (Diedemo.Fade_rgb <= 0x40) {
      Diedemo.pEm->Type = Diedemo.pEm->Type | TYPE_NO_MOVE;
    }
    if (Diedemo.Fade_rgb == 0) {
      Diedemo.pEm->Be_flg = Diedemo.pEm->Be_flg | BE_NO_DRAW;
    }
  }
}

void Spiral_move(void) {
  DIEDEMO *pDiedemo;
  ROOM_CUT *pRcut;
  MATRIX *pMx;

  pDiedemo = &Diedemo;
  pRcut = &pDiedemo->Rcut;
  pDiedemo->Radius -= pDiedemo->P_radius;
  switch (Diedemo.pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      pMx = &PL->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    } else {
      pMx = &G.pEnemy[1]->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    }
    break;
  case 1:
    pMx = &PL->pEnemy_ptr->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    break;
  }
  pRcut->View_p[1] -= pDiedemo->Addpos;
  pDiedemo->Addpos += pDiedemo->Daddpos;
  pRcut->View_p[0] = pMx->t[0] + (pDiedemo->Radius * rcos(pDiedemo->Theta) >> 12);
  pRcut->View_p[2] = pMx->t[2] - (pDiedemo->Radius * rsin(pDiedemo->Theta) >> 12);
  pDiedemo->Theta -= pDiedemo->Prad;
  pDiedemo->Theta &= 0xFFF;
  pRcut->View_r[0] += (pMx->t[0] - pRcut->View_r[0]) / 30;
  pRcut->View_r[2] += (pMx->t[2] - pRcut->View_r[2]) / 30;
  pRcut->View_r[1] += (pMx->t[1] - 300 - pRcut->View_r[1]) / 5;
  Set_view(pRcut->View_p, pRcut->View_r);
  Camera_pos_set(0, pRcut->View_p, pRcut->View_r);
  SetGeomScreen(208);
  Camera_fov_set(0, 0x3C);
  gte_SetRotMatrix(&GsWSMATRIX);
  gte_SetTransMatrix(&GsWSMATRIX);
}

void Spiral_move2(void) {
  DIEDEMO *pDiedemo;
  ROOM_CUT *pRcut;
  MATRIX *pMx;

  pDiedemo = &Diedemo;
  pRcut = &pDiedemo->Rcut;
  pDiedemo->Radius -= pDiedemo->P_radius;
  switch (Diedemo.pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      pMx = &PL->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    } else {
      pMx = &G.pEnemy[1]->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    }
    break;
  case 1:
    pMx = &PL->pEnemy_ptr->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    break;
  }
  pRcut->View_p[1] -= pDiedemo->Addpos;
  pDiedemo->Addpos += pDiedemo->Daddpos;
  pRcut->View_p[0] = pMx->t[0] + (pDiedemo->Radius * rcos(pDiedemo->Theta) >> 12);
  pRcut->View_p[2] = pMx->t[2] - (pDiedemo->Radius * rsin(pDiedemo->Theta) >> 12);
  pDiedemo->Theta -= pDiedemo->Prad;
  pDiedemo->Theta &= 0xFFF;
  pRcut->View_r[0] += (pMx->t[0] - pRcut->View_r[0]) / 30;
  pRcut->View_r[2] += (pMx->t[2] - pRcut->View_r[2]) / 30;
  pRcut->View_r[1] += (pMx->t[1] - 300 - pRcut->View_r[1]) / 5;
  Set_view(pRcut->View_p, pRcut->View_r);
  Camera_pos_set(0, pRcut->View_p, pRcut->View_r);
  SetGeomScreen(208);
  Camera_fov_set(0, 0x3C);
  gte_SetRotMatrix(&GsWSMATRIX);
  gte_SetTransMatrix(&GsWSMATRIX);
}

void Die_light_set(void) {
  LIGHT_DATA *pLc;
  MATRIX *pM;
  ROOM_CUT *pRcut;

  switch (Diedemo.pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      pLc = Light_data_get(&PL->Pos_x);
    } else {
      pLc = Light_data_get(&G.pEnemy[1]->Pos_x);
    }
    break;
  case 1:
    pLc = Light_data_get((long *)&PL->pEnemy_ptr->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm);
    break;
  }
  pRcut = &Diedemo.Rcut;
  switch (Diedemo.pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      pM = &PL->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    } else {
      pM = &G.pEnemy[1]->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    }
    break;
  case 1:
    pM = &PL->pEnemy_ptr->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
    break;
  }
  pLc->Mode[2] = 0;
  pLc->Pos[2][0] = pRcut->View_r[0] + 500;
  pLc->Pos[2][1] = pRcut->View_r[1] + 3000;
  pLc->Pos[2][2] = pRcut->View_r[2] + 500;
  pLc->Col[2][0] = 132;
  pLc->Col[2][1] = 132;
  pLc->Col[2][2] = 132;
  pLc->L[2] = 8000;
  pLc->Mode[0] = 0;
  pLc->Pos[0][0] = pM->t[0];
  pLc->Pos[0][1] = pM->t[1] - 300;
  pLc->Pos[0][2] = pM->t[2];
  pLc->Col[0][0] = 120;
  pLc->Col[0][1] = 120;
  pLc->Col[0][2] = 120;
  pLc->L[0] = 4000;
  pLc->Mode[0] = 0;
  pLc->Col[1][0] = 0;
  pLc->Col[1][1] = 0;
  pLc->Col[1][2] = 0;
  switch (Diedemo.pCutinfo->R_obj) {
  case 0:
    if (!(Diedemo.Free2 & 1)) {
      Light_set(pLc, &PL->Pos_x);
    } else {
      Light_set(pLc, &G.pEnemy[1]->Pos_x);
    }
    break;
  case 1:
    Light_set(pLc, &PL->pEnemy_ptr->Pos_x);
    break;
  }
}
