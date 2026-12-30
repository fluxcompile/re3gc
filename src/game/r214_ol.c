#include "types.h"
#include "main_work.h"
#include "gte_types.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "room.h"
#include "byteorder.h"
#include "libgte.h"
#include "angle.h"
#include "moji_sub.h"
#include "monitor.h"
#include "psp.h"
#include "sub.h"
#include "moji_work.h"
#include "prim.h"
#include "esp.h"
#include "tera.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "pad.h"
#include "msl_func.h"
#include "mojidisp.h"

typedef struct R214_WORK {
  uchar Rno0;             /* 0x000 */
  uchar Rno1;             /* 0x001 */
  uchar Rno2;             /* 0x002: turn number, 1-5 */
  uchar Rno3;             /* 0x003 */
  uchar Flg;              /* 0x004: the overlay runs while set */
  uchar Cut;              /* 0x005: camera cut to restore */
  short Timer;            /* 0x006 */
  uchar pad8[2];
  short Val[5];           /* 0x00A: dial value after each turn */
  uchar pad14[2];
  uchar Dir[4];           /* 0x016: direction of each turn */
  uchar pad1a[2];
  SPRT Spr[20][2];        /* 0x01C */
  DR_TPAGE Tpage[2];    /* 0x33C */
  uchar pad34c[4];
} R214_WORK;

typedef struct R214_MESS {
  uchar Data[0xAA];
} R214_MESS;

void R214_move(void);
void R214_draw(void);
void R214_digit_set(DR_TPAGE *pTp, SPRT **ppSpr, ushort X, short No);

static uchar R214_data[0xAA] = {
    0xFA, 0x02, 0x22, 0x45, 0x4E, 0x4F, 0x50, 0x00, 0x4F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x01,
    0xFC, 0xFB, 0x40, 0x2E, 0x41, 0x40, 0xFE, 0x1E, 0x48, 0x51, 0x41, 0xFE, 0x2E, 0x41, 0x4F,
    0x41, 0x50, 0xFE, 0x1F, 0x3D, 0x4A, 0x3F, 0x41, 0x48, 0xFE, 0xFE, 0x00,
    0xFA, 0x02, 0x2F, 0x41, 0x3F, 0x4B, 0x4A, 0x40, 0x00, 0x4F, 0x53, 0x45, 0x50, 0x3F, 0x44,
    0x01, 0xFC, 0xFB, 0x40, 0x2E, 0x41, 0x40, 0xFE, 0x1E, 0x48, 0x51, 0x41, 0xFE, 0x2E, 0x41,
    0x4F, 0x41, 0x50, 0xFE, 0x1F, 0x3D, 0x4A, 0x3F, 0x41, 0x48, 0xFE, 0xFE, 0x00,
    0xFA, 0x02, 0x30, 0x44, 0x45, 0x4E, 0x40, 0x00, 0x4F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x01,
    0xFC, 0xFB, 0x40, 0x2E, 0x41, 0x40, 0xFE, 0x1E, 0x48, 0x51, 0x41, 0xFE, 0x2E, 0x41, 0x4F,
    0x41, 0x50, 0xFE, 0x1F, 0x3D, 0x4A, 0x3F, 0x41, 0x48, 0xFE, 0xFE, 0x00,
    0xFA, 0x02, 0x22, 0x4B, 0x51, 0x4E, 0x50, 0x44, 0x00, 0x4F, 0x53, 0x45, 0x50, 0x3F, 0x44,
    0x01, 0xFC, 0xFB, 0x40, 0x2E, 0x41, 0x40, 0xFE, 0x1E, 0x48, 0x51, 0x41, 0xFE, 0x2E, 0x41,
    0x4F, 0x41, 0x50, 0xFE, 0x1F, 0x3D, 0x4A, 0x3F, 0x41, 0x48, 0xFE, 0xFE, 0x00,
};
static SVECTOR lbl_8020C89A[2][2] = {
    { { -12760, -2259, -25026, 0 }, { -12714, -2159, -25025, 0 } },
    { { -12760, -2259, -25142, 0 }, { -12714, -2159, -25146, 0 } },
};
static SVECTOR R214_switch_pos[4][2] = {
    { { -12529, -1917, -26340, 0 }, { -12497, -1833, -26340, 0 } },
    { { -12529, -1917, -26040, 0 }, { -12497, -1833, -26036, 0 } },
    { { -12529, -1917, -25739, 0 }, { -12497, -1833, -25735, 0 } },
    { { -12529, -1917, -25347, 0 }, { -12497, -1833, -25344, 0 } },
};
R214_WORK R214_work;
ushort R214_mess_ofs[4] = { 0x00, 0x2A, 0x55, 0x7F };

void R214_ol_main(void) {
  uchar Free;
  ulong i;
  uchar *pRoom;
  R214_WORK *w;

  pRoom = G.pAot_dat2;
  w = &R214_work;
  Task_suspend(0);
  G.Status_flg |= STAT_CUT_LOCK;
  w->Cut = G.Cut_no;
  G.Cut_no = Swap16(*(ushort *)(pRoom + 4));
  Main.Bg_chg_flg = 1;
  Cut_change(Swap16(*(ushort *)(pRoom + 4)));
  G.Status_flg |= STAT_CUT_CHANGED;
  w->Rno0 = 0;
  w->Rno1 = 0;
  w->Rno2 = 0;
  w->Rno3 = 0;
  w->Rno2++;
  w->Timer = 0;
  for (i = 0; i < 5; i++) {
    w->Val[i] = 0;
  }
  w->Val[0] = 50;
  for (i = 0; i < 4; i++) {
    w->Dir[i] = 0;
  }
  w->Flg = 1;
  Pad_rep_set(PADD_L | PADD_R | PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x60A);
  Free = 5;
  while (w->Flg) {
    R214_move();
    Esp_move();
    R214_draw();
    Eff_sprt_trans();
    if (!(G.System_flg & SYS_DIE_SPR)) {
      Psp_trans();
    }
    Task_sleep(1);
  }
  G.Cut_no = w->Cut;
  Main.Bg_chg_flg = 1;
  Cut_change(w->Cut);
  G.Status_flg |= STAT_CUT_CHANGED;
  G.Status_flg &= ~STAT_CUT_LOCK;
  Esp_kill(0x1030000, 0);
  Task_signal(0);
  Task_exit();
}

void R214_move(void) {
  SVECTOR Sv;
  SVECTOR Dsv;
  uchar *pMess;
  char Add_l;
  char Add_r;
  short Val;
  uchar Res;
  uchar i;
  SVECTOR *pPos;
  R214_WORK *w;

  w = &R214_work;
  switch (w->Rno1) {
  case 0:
    pMess = R214_data + R214_mess_ofs[w->Rno2 - 1];
    Mess_set(0xB90022, MESA_SRC_PTR | 0x400, pMess, 0);
    w->Rno1++;
    break;
  case 1:
    if (Moji.Mess_flg & MESSF_ACTIVE) {
      break;
    }
    if (Flg_ck(G.Scenario_flg, 0x33)) {
      Add_l = 15;
      Add_r = 10;
    } else {
      Add_l = 15;
      Add_r = 5;
    }
    switch (G.Select) {
    case 0:
      Snd_se_stad(0x207, 0, 0, 0);
      w->Val[w->Rno2] = w->Val[w->Rno2 - 1];
      w->Val[w->Rno2] += Add_l * w->Rno2;
      w->Dir[w->Rno2 - 1] = 0;
      w->Rno2++;
      break;
    case 1:
      Snd_se_stad(0x207, 0, 0, 0);
      w->Val[w->Rno2] = w->Val[w->Rno2 - 1];
      w->Val[w->Rno2] -= Add_r * w->Rno2;
      w->Dir[w->Rno2 - 1] = 1;
      w->Rno2++;
      break;
    case 2:
      Snd_se_stad(0x206, 0, 0, 0);
      w->Rno0 = 0;
      w->Rno1 = 0;
      w->Rno2 = 0;
      w->Rno3 = 0;
      w->Rno2++;
      w->Timer = 0;
      for (i = 0; i < 5; i++) {
        w->Val[i] = 0;
      }
      w->Val[0] = 50;
      for (i = 0; i < 4; i++) {
        w->Dir[i] = 0;
      }
      Esp_kill(0x1030000, 0);
      return;
    case 3:
      Snd_se_stad(5, 0, 0, 0);
      Flg_on(G.Room_flg, 4);
      w->Flg = 0;
      return;
    }
    if (w->Rno2 >= 5) {
      Val = w->Val[w->Rno2 - 1];
      w->Rno1 = 4;
      if (Val >= 115 && Val <= 125) {
        w->Rno1 = 2;
      }
      if (Val >= 15 && Val <= 25) {
        w->Rno1 = 3;
      }
      if (Val <= 0 || Val >= 130) {
        w->Rno1 = 5;
      }
    } else {
      w->Rno1 = 0;
    }
    Dsv.vx = ANG_90;
    Dsv.vy = 0x300;
    Dsv.vz = ANG_90;
    i = w->Rno2 - 2;
    pPos = R214_switch_pos[0] + i * 2;
    Res = 0;
    if (w->Dir[i]) {
      pPos++;
      Res = 1;
    }
    Sv.vx = pPos->vx;
    Sv.vy = pPos->vy;
    Sv.vz = pPos->vz;
    Esp_call(ESP_BIT((uchar)(Res & 0xF), 3, 2, 0x15), ESP_MAG_DIR(0x300, 0), &IDMATRIX, &Sv, &Dsv);
    break;
  case 2:
    Snd_se_stad(0x204, 0, 0, 0);
    Flg_on(G.Room_flg, 0);
    w->Rno1 = 6;
    Esp_kill(0x1010000, 0);
    Dsv.vx = ANG_90;
    Dsv.vy = 0x300;
    Dsv.vz = ANG_90;
    pPos = lbl_8020C89A[0];
    Res = 2;
    Sv.vx = pPos->vx;
    Sv.vy = pPos->vy;
    Sv.vz = pPos->vz;
    Esp_call(ESP_BIT((uchar)(Res & 0xF), 1, 2, 0x15), ESP_MAG_DIR(0x240, 0), &IDMATRIX, &Sv, &Dsv);
    break;
  case 3:
    Snd_se_stad(0x204, 0, 0, 0);
    Flg_on(G.Room_flg, 1);
    w->Rno1 = 6;
    Esp_kill(0x1020000, 0);
    Dsv.vx = ANG_90;
    Dsv.vy = 0x300;
    Dsv.vz = ANG_90;
    pPos = lbl_8020C89A[0];
    pPos += 2;
    Res = 2;
    Sv.vx = pPos->vx;
    Sv.vy = pPos->vy;
    Sv.vz = pPos->vz;
    Esp_call(ESP_BIT((uchar)(Res & 0xF), 2, 2, 0x15), ESP_MAG_DIR(0x240, 0), &IDMATRIX, &Sv, &Dsv);
    break;
  case 4:
    Snd_se_stad(0x205, 0, 0, 0);
    Flg_on(G.Room_flg, 2);
    w->Rno1 = 6;
    break;
  case 5:
    Snd_se_stad(0x205, 0, 0, 0);
    Flg_on(G.Room_flg, 3);
    w->Rno1 = 6;
    break;
  case 6:
    if (w->Timer >= 30) {
      w->Flg = 0;
    } else {
      w->Timer++;
    }
    break;
  }
}

ushort R214_digit_x[8] = { 36, 83, 131, 178, 242 };

void R214_draw(void) {
  SPRT *pSpr;
  uchar Minus;
  uchar i;
  R214_WORK *w;
  DR_TPAGE *pTp;
  short Val;

  w = &R214_work;
  pSpr = w->Spr[0];
  pTp = w->Tpage;
  if (G.Cbuf_id) {
    pSpr++;
    pTp++;
  }
  Minus = 0;
  for (i = 0; i < w->Rno2 && i < 3; i++) {
    Val = w->Val[i];
    if (Val / 10) {
      R214_digit_set(pTp, &pSpr, R214_digit_x[i], Val / 10);
    }
    Val = Val % 10;
    R214_digit_set(pTp, &pSpr, R214_digit_x[i] + 14, Val);
  }
  for (i = 3; i < w->Rno2; i++) {
    Val = w->Val[i];
    if (Val < 0) {
      Val = -Val;
      R214_digit_set(pTp, &pSpr, R214_digit_x[i], 10);
    }
    if (Val / 100) {
      R214_digit_set(pTp, &pSpr, R214_digit_x[i], Val / 100);
      Minus = 1;
    }
    Val = Val % 100;
    if (Val / 10 || Minus) {
      R214_digit_set(pTp, &pSpr, R214_digit_x[i] + 14, Val / 10);
    }
    Val = Val % 10;
    R214_digit_set(pTp, &pSpr, R214_digit_x[i] + 28, Val);
  }
}

void R214_digit_set(DR_TPAGE *pTp, SPRT **ppSpr, ushort X, short No) {
  R214_WORK *w;

  w = &R214_work;
  memset(*ppSpr, 0, sizeof(SPRT));
  setRGB0((*ppSpr), 128, 128, 128);
  setXY0((*ppSpr), X, 108);
  if (No >= 5) {
    setUV0((*ppSpr), (No - 5) * 14, 16);
  } else {
    setUV0((*ppSpr), No * 14, 0);
  }
  setWH((*ppSpr), 14, 14);
  (*ppSpr)->clut = 0x7B40;
  Tera_sprt_ft4_set(5, 10, *ppSpr, GetTPage(1, 0, 0x140, 0), 10.0f, (*ppSpr)->clut);
  *ppSpr += 2;
}
