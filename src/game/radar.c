#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "gte_types.h"
#include "prim.h"
#include "game_work.h"
#include "sys_flg.h"
#include "sce.h"
#include "libgte.h"
#include "angle.h"
#include "game_data.h"
#include "sub.h"
#include "tera.h"
#include "joint.h"
#include "main.h"
#include "monitor.h"
#include "tmd.h"

/* The radar HUD: a seven-digit distance counts down from flag 0x44 on; at zero the game ends. */

typedef struct RADAR_WORK {
  uchar Rno0;               /* 0x000 */
  uchar Rno1;               /* 0x001 */
  uchar pad2[2];
  uchar Flg;                /* 0x004: 1 draw, 2 sweep and blip */
  uchar Anim;               /* 0x005: message frame, 0 = none */
  signed char Anim_add;     /* 0x006 */
  uchar Type;               /* 0x007: 0 far scale, 1 near scale */
  uchar Blip_bright;        /* 0x008 */
  signed char Blip_x;       /* 0x009 */
  signed char Blip_y;       /* 0x00A */
  uchar padb;
  short Rot;                /* 0x00C: sweep angle */
  ushort Anim_timer;        /* 0x00E */
  long Dist;                /* 0x010 */
  POLY_FT4 Ft4_14[2];       /* 0x014 */
  SPRT Back[2];             /* 0x064 */
  DR_TPAGE Back_tp[2];   /* 0x08C */
  SPRT Ring[2];             /* 0x09C */
  POLY_FT4 Arm[2];          /* 0x0C4 */
  DR_TPAGE Arm_tp[2];    /* 0x114 */
  SPRT Mess[2];             /* 0x124 */
  SPRT Digit[2][10];        /* 0x14C */
  POLY_G4 Sweep[2];        /* 0x2DC */
  DR_TPAGE Sweep_tp[2];  /* 0x324 */
  SPRT Blip[2];             /* 0x334 */
  DR_TPAGE Blip_tp[2];   /* 0x35C */
  GXT_RECT Clut_rect;     /* 0x36C */
  GXT_RECT Tex_rect;      /* 0x374 */
  uchar pad37c[4];
} RADAR_WORK;

void Radar_main(void);
void Radar_init(RADAR_WORK *pW);
void Radar_tex_load(RADAR_WORK *pW);
void Radar_prim_init(RADAR_WORK *pW);
void Radar_move(RADAR_WORK *pW);
void Radar_dist_dec(RADAR_WORK *pW);
void Radar_draw(RADAR_WORK *pW);
void Radar_digit_draw(RADAR_WORK *pW);

RADAR_WORK Radar;

void (*Radar_tbl[])(RADAR_WORK *) = { Radar_init, Radar_move };

void Radar_main(void) {
  Radar_tbl[Radar.Rno0](&Radar);
}

void Radar_init(RADAR_WORK *pW) {
  Radar_tex_load(pW);
  Radar_prim_init(pW);
  pW->Rno0++;
  pW->Rno1 = 0;
  pW->Rot = ANG_180;
  pW->Flg = 1;
  pW->Anim = 0;
  pW->Anim_add = 0;
  pW->Type = 0;
  pW->Anim_timer = 0;
  pW->Dist = 0;
}

void Radar_tex_load(RADAR_WORK *pW) {
  uchar *pBuf;

  pBuf = (uchar *)(WORK_TOP - 0x40000);
  pBuf += 0x6200;
  File_load("Bio19/Data/Etc/Radar.tim", pBuf);
  pBuf += 0x14;
  setRECT(&pW->Clut_rect, 0x130, 0x1FE, 0x10, 2);
  LoadImage(&pW->Clut_rect, (long)pBuf);
  pBuf += 0x4C;
  setRECT(&pW->Tex_rect, 0x294, 0x1C0, 0x2C, 0x40);
  LoadImage(&pW->Tex_rect, (long)pBuf);
  Gxt_pix_swap_add(9, 0);
  setRECT(&pW->Tex_rect, 0x294, 0x180, 0x2C, 0x40);
  LoadImage(&pW->Tex_rect, (long)pBuf);
  pW->Tex_rect.x = 0x294;
  pW->Tex_rect.y = 0x1C0;
}

void Radar_prim_init(RADAR_WORK *pW) {
  ulong i, j;
  SPRT *pS;
  DR_TPAGE *pT;
  POLY_G4 *pG;
  POLY_FT4 *pF;
  long Clut;
  long Tpage;

  Clut = 0x7F93;
  Tpage = GetTPage(0, 0, 0x280, 0x100);
  i = 0;
  do {
    pS = &pW->Blip[i];
    SetSprt(pS);
    setRGB0(pS, 64, 64, 64);
    SetSemiTrans(pS, 1);
    setXY0(pS, 283, 33);
    setUV0(pS, 210, 248);
    setWH(pS, 8, 8);
    pS->clut = Clut;
    pT = &pW->Blip_tp[i];
    SetDrawTPage(pT, 0, 0, GetTPage(0, 1, 0x280, 0x100));
    pG = &pW->Sweep[i];
    SetPolyG4(pG);
    setRGB0(pG, 0, 0, 0);
    setRGB1(pG, 0, 255, 0);
    setRGB2(pG, 0, 0, 0);
    setRGB3(pG, 0, 255, 0);
    SetSemiTrans(pG, 1);
    pT = &pW->Sweep_tp[i];
    SetDrawTPage(pT, 0, 0, GetTPage(0, 1, 0x280, 0x100));
    pF = &pW->Ft4_14[i];
    SetPolyFT4(pF);
    setRGB0(pF, 128, 128, 128);
    pS = &pW->Back[i];
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    SetSemiTrans(pS, 1);
    setXY0(pS, 200, 20);
    setUV0(pS, 80, 192);
    setWH(pS, 96, 64);
    pS->clut = Clut;
    pT = &pW->Back_tp[i];
    SetDrawTPage(pT, 0, 0, Tpage);
    pS = &pW->Ring[i];
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    SetSemiTrans(pS, 1);
    setXY0(pS, 233, 25);
    setUV0(pS, 176, 192);
    setWH(pS, 32, 32);
    pS->clut = Clut;
    pF = &pW->Arm[i];
    SetPolyFT4(pF);
    setRGB0(pF, 128, 128, 128);
    SetSemiTrans(pF, 1);
    pF->u0 = 176;
    pF->u1 = 208;
    pF->u2 = 176;
    pF->u3 = 208;
    pF->v0 = 191;
    pF->v1 = 191;
    pF->v2 = 222;
    pF->v3 = 222;
    pF->x0 = 293;
    pF->x1 = 260;
    pF->x2 = 293;
    pF->x3 = 260;
    pF->y0 = 81;
    pF->y1 = 81;
    pF->y2 = 50;
    pF->y3 = 50;
    pF->clut = Clut;
    pF->tpage = Tpage;
    pT = &pW->Arm_tp[i];
    SetDrawTPage(pT, 0, 0, Tpage);
    pS = &pW->Mess[i];
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    SetSemiTrans(pS, 0);
    setXY0(pS, 205, 24);
    setUV0(pS, 209, 216);
    setWH(pS, 26, 5);
    pS->clut = Clut;
    j = 0;
    do {
      pS = &pW->Digit[i][j];
      SetSprt(pS);
      setRGB0(pS, 128, 128, 128);
      SetSemiTrans(pS, 0);
      setXY0(pS, 204, 34);
      setUV0(pS, 209, 208);
      setWH(pS, 4, 5);
      pS->clut = Clut;
    } while (++j < 10);
  } while (++i < 2);
}

void Radar_move(RADAR_WORK *pW) {
  ulong i, j;
  SPRT *pS;
  POLY_FT4 *pF;
  POLY_G4 *pG;
  long Clut;

  switch (pW->Rno1) {
  case 0:
    if (Flg_ck((ulong *)G.Rnd_flg, 0x44)) {
      pW->Anim = 3;
      pW->Anim_add = -1;
      pW->Type = 0;
      pW->Anim_timer = 0;
      pW->Rno1++;
    }
    break;
  case 1:
    if (G.Status_flg & STAT_TIMER) {
      pW->Blip_x = pW->Dist * 20 / 4740000;
      pW->Blip_y = pW->Dist * -20 / 4740000;
      pW->Anim = 1;
      pW->Anim_add = -2;
      pW->Type = 0;
      pW->Anim_timer = 0;
      pW->Flg |= 2;
      pW->Blip_bright = 0x40;
      pW->Rno1++;
      pW->Dist = 4740000;
    }
    break;
  case 2:
    if (!(G.Status_flg & STAT_TIMER)) {
      pW->Flg = 0;
      break;
    }
    pW->Flg = 3;
    Radar_dist_dec(pW);
    if (pW->Dist < 474000) {
      pW->Blip_x = pW->Dist * 20 / 474000;
      pW->Blip_y = pW->Dist * -20 / 474000;
      pW->Anim = 2;
      pW->Anim_add = -4;
      pW->Type = 1;
      pW->Anim_timer = 0;
      pW->Flg |= 2;
      Clut = 0x7FD3;
      i = 0;
      do {
        pG = &pW->Sweep[i];
        setRGB0(pG, 0, 0, 0);
        setRGB1(pG, 255, 0, 0);
        setRGB2(pG, 0, 0, 0);
        setRGB3(pG, 255, 0, 0);
        pS = &pW->Back[i];
        pS->clut = Clut;
        pS = &pW->Ring[i];
        pS->v0 = 224;
        pS->clut = Clut;
        pF = &pW->Arm[i];
        pF->v0 = 223;
        pF->v1 = 223;
        pF->v2 = 254;
        pF->v3 = 254;
        pF->clut = Clut;
        j = 0;
        do {
          pS = &pW->Digit[i][j];
          pS->clut = Clut;
        } while (++j < 10);
      } while (++i < 2);
      pW->Rno1++;
    }
    break;
  case 3:
    if (!(G.Status_flg & STAT_TIMER)) {
      pW->Flg = 0;
      break;
    }
    pW->Flg = 3;
    Radar_dist_dec(pW);
    if (pW->Dist <= 0) {
      pW->Dist = 0;
      if (Game.Doordemo_flg == 0 && Game.Status_on == 0 && Fade_status(0) == 0 &&
          Task_status(1) == 0) {
        if (Cd.Rtn != 0) {
          Cd.Rtn = 3;
        }
        G.Status_flg &= ~STAT_TIMER;
        G.Status_flg &= ~STAT_RADAR;
        G.System_flg |= SYS_TIME_UP;
        Game_timer.Time_cnt = 0;
        Game_timer.Time2 = 0;
      }
    }
    break;
  case 9:
    if (G.Status_flg & STAT_TIMER) {
      pW->Rno1--;
    }
    break;
  }
  pW->Rot &= 0xFFF;
  if (pW->Flg & 1) {
    Radar_draw(pW);
  }
}

void Radar_dist_dec(RADAR_WORK *pW) {
  if (!(G.System_flg & SYS_LIVE_HOLD)) {
    if (G.Status_flg & STAT_LIVE_SELECT) {
      Main.Vloop = 2;
      if (Live_select[1] != 0 && G.Cbuf_id != 0) {
        return;
      }
    }
    pW->Rot -= 0x40;
    pW->Dist -= 0x107;
    if (pW->Blip_bright) {
      pW->Blip_bright -= 4;
    } else {
      pW->Blip_bright = 0;
    }
  }
}

void Radar_draw(RADAR_WORK *pW) {
  static SVECTOR Radar_vtx[4] = {
    { 0x12, 0, 0x1B, 0 },
    { 0, 0, 0x1F, 0 },
    { 2, 0, 0, 0 },
    { 0, 0, 0, 0 },
  };
  SPRT Spr;
  MATRIX M;
  SVECTOR V[4];
  DR_TPAGE Dt;
  ulong Tp;
  POLY_G4 *pG;
  SPRT *pS;
  ulong Buf;

  Buf = G.Cbuf_id;
  if (pW->Anim) {
    pW->Anim_timer += pW->Anim_add;
    if (pW->Anim_timer & 0x18) {
      pS = &pW->Mess[Buf];
      pS->v0 = (pW->Anim - 1) * 8 + 0xD8;
      pS->clut = GetClut(0x130, pW->Type + 0x1FE);
      Tera_sprt_ft4_set(3, 3, pS, 0xFFFF, 10.0f, pS->clut);
    }
  }
  Radar_digit_draw(pW);
  Spr = pW->Back[Buf];
  SetSemiTrans(&Spr, 0);
  Spr.v0 = 128;
  Tera_sprt_ft4_set(3, 3, &Spr, 0xFFFF, 10.0f, Spr.clut);
  Dt = pW->Back_tp[Buf];
  Tp = GetTPage(0, 0, 0x280, 0x100);
  Tera_tpage_set(3, 3, &Dt);
  Tera_sprt_ft4_set(3, 3, &pW->Ring[Buf], 0xFFFF, 10.0f, pW->Ring[Buf].clut);
  Tera_ft4s_set(3, 3, &pW->Arm[Buf], Tera_tpage_tex_no(pW->Arm[Buf].tpage), 10.0f, pW->Arm[Buf].clut);
  Tera_tpage_set(3, 3, &pW->Arm_tp[Buf]);
  Tera_sprt_ft4_set(3, 3, &pW->Back[Buf], 0xFFFF, 10.0f, pW->Back[Buf].clut);
  Tera_tpage_set(3, 3, &pW->Back_tp[Buf]);
  if (pW->Flg & 2) {
    M = IDMATRIX;
    RotMatrixY(pW->Rot, &M);
    ApplyMatrixSV(&M, &Radar_vtx[0], &V[0]);
    ApplyMatrixSV(&M, &Radar_vtx[1], &V[1]);
    ApplyMatrixSV(&M, &Radar_vtx[2], &V[2]);
    ApplyMatrixSV(&M, &Radar_vtx[3], &V[3]);
    pG = &pW->Sweep[Buf];
    pG->x0 = V[0].vx + 0x107;
    pG->y0 = V[0].vz + 0x35;
    pG->x1 = V[1].vx + 0x107;
    pG->y1 = V[1].vz + 0x35;
    pG->x2 = V[2].vx + 0x107;
    pG->y2 = V[2].vz + 0x35;
    pG->x3 = V[3].vx + 0x107;
    pG->y3 = V[3].vz + 0x35;
    Tera_g4_set(3, 3, pG, 10.0f);
    Tera_tpage_set(3, 3, &pW->Sweep_tp[Buf]);
    pS = &pW->Blip[Buf];
    if (pW->Rot == 0x5C0) {
      if (pW->Type == 0) {
        pW->Blip_x = pW->Dist * 20 / 4740000;
        pW->Blip_y = pW->Dist * -20 / 4740000;
      } else {
        pW->Blip_x = pW->Dist * 20 / 474000;
        pW->Blip_y = pW->Dist * -20 / 474000;
      }
    }
    if (pW->Rot == 0x580) {
      pW->Blip_bright = 0x80;
    }
    if (pW->Rot == 0x540) {
      pW->Blip_bright = 0xFF;
    }
    setRGB0(pS, pW->Blip_bright, pW->Blip_bright, pW->Blip_bright);
    if (pW->Type == 0) {
      setXY0(pS, pW->Blip_x + 259, pW->Blip_y + 49);
    } else {
      setXY0(pS, pW->Blip_x + 259, pW->Blip_y + 49);
    }
    Tera_sprt_ft4_set(3, 3, pS, 0xFFFF, 10.0f, pS->clut);
    Tera_tpage_set(3, 3, &pW->Blip_tp[Buf]);
  }
}

void Radar_digit_draw(RADAR_WORK *pW) {
  long X;
  ulong i;
  SPRT *pS;
  ulong Div;
  ulong d;
  ulong Val;

  i = i = i;
  Div = Div;
  Val = Val;
  pS = &pW->Digit[G.Cbuf_id][0];
  X = 204;
  Val = pW->Dist;
  Div = 1000000;
  i = 0;
  do {
    d = Val / Div;
    Val %= Div;
    Div /= 10;
    pS->x0 = X;
    pS->u0 = d * 4 + 0xD1;
    Tera_sprt_ft4_set(3, 3, pS, 0xFFFF, 10.0f, pS->clut);
    pS++;
    X += 4;
  } while (++i < 7);
}
