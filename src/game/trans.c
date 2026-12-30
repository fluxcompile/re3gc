#include "types.h"
#include "main_work.h"
#include "system.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "moji_sub.h"
#include "monitor.h"
#include "psp.h"
#include "byteorder.h"
#include "libgte.h"
#include "sub.h"
#include "prim.h"
#include "esp.h"
#include "debug_print.h"
#include "esp_work.h"
#include "snd_work.h"
#include "tera.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "pad.h"
#include "d_put.h"
#include "msl_func.h"
#include "moji.h"

/* Screen shake and the transfer work, the push-button code lock (ltsout.bin's task with its
 * check and draw functions), and the draw-wait counter. */

typedef struct TRANS_WORK {
  uchar Rno;              /* 0x0000 */
  uchar pad1[2];
  uchar Shake_ct;         /* 0x0003 */
  ulong Ot_tag;           /* 0x0004 */
  ulong *pOt;             /* 0x0008 */
  ulong *pPkt;            /* 0x000C */
  uchar Buf[0x2D00];      /* 0x0010 */
  ulong Ot[2];            /* 0x2D10 */
  short Clip[4];          /* 0x2D18 */
  uchar unk2D20[6];       /* 0x2D20 */
  uchar pad2D26[2];
} TRANS_WORK;

/* The code lock's work (ltsout.bin task, 0x58 bytes). */
typedef struct CODE_LOCK {
  uchar Routine;          /* 0x00 */
  uchar Cnt;              /* 0x01 */
  uchar Timer;            /* 0x02 */
  uchar Esp_skip;         /* 0x03 */
  uchar Run;              /* 0x04, the task runs while set */
  uchar Cut_bak;          /* 0x05, G.Cut_no to go back to */
  char Cursor;            /* 0x06 */
  uchar Lamp_mode;        /* 0x07 */
  uchar Pattern[4];       /* 0x08 */
  uchar Flg_no;           /* 0x0C */
  uchar Mess_no;          /* 0x0D */
  uchar Stage;            /* 0x0E */
  uchar Answer;           /* 0x0F */
  TILE Tile[2];           /* 0x10 */
  DR_MODE Mode[2];        /* 0x30 */
  uchar Lamp[5];          /* 0x48, [1]-[4] used */
  uchar pad4D[0xB];
} CODE_LOCK;

/* The Psp_flg word of the current cut, which the code lock draw sets bit by bit. */
#define LOCK_FLG ((ulong *)&G.Psp_flg[G.Cut_no])

void Trans_ot_end(void);
void Trans_ot_start(long Type, long No);
void Shake_set(ulong Type);
void Ltsout_move(void);
void Ltsout_draw(void);

uchar Shake_tbl0[16][2] = {
  {0, 1}, {0, 0}, {0, 0}, {0, 1}, {1, 1}, {0, 0}, {0, 1}, {0, 0},
  {0, 0}, {0, 0}, {0, 1}, {0, 1}, {0, 0}, {0, 0}, {1, 1}, {0, 0},
};
uchar Shake_tbl1[16][2] = {
  {0, 2}, {0, 0}, {0, 2}, {0, 3}, {1, 0}, {0, 1}, {0, 2}, {0, 0},
  {0, 2}, {0, 0}, {2, 1}, {0, 2}, {0, 2}, {0, 0}, {1, 1}, {0, 2},
};
/* The code lock's five button labels (message codes), and where each starts. */
uchar Ltsout_mess[0x12] = {
  0x1D, 0xFE, 0x00, 0x1E, 0xFE, 0x00, 0x1F, 0xFE, 0x00, 0x20, 0xFE, 0x00,
  0x2D, 0x51, 0x45, 0x50, 0xFE, 0x00,
};
ushort Ltsout_mess_ofs[5] = {0, 3, 6, 9, 12};
/* The code lock's ten patterns: four lamp states and the button that solves it. */
uchar Ltsout_pattern_tbl[10][8] = {
  {0, 0, 1, 1, 1, 0, 0, 0},
  {0, 1, 0, 1, 2, 0, 0, 0},
  {0, 1, 1, 0, 3, 0, 0, 0},
  {0, 1, 1, 1, 4, 0, 0, 0},
  {1, 0, 0, 1, 1, 0, 0, 0},
  {1, 0, 1, 0, 1, 0, 0, 0},
  {1, 0, 1, 1, 3, 0, 0, 0},
  {1, 1, 0, 0, 4, 0, 0, 0},
  {1, 1, 0, 1, 1, 0, 0, 0},
  {1, 1, 1, 0, 2, 0, 0, 0},
};

TRANS_WORK Trans_work;
CODE_LOCK Ltsout_work;

void Shake_ck(void) {
  TRANS_WORK *tw = &Trans_work;

  if (((G.Status_flg & 1) | ((G.Status_flg & STAT_QUAKE1) | (G.Status_flg & STAT_QUAKE2))) == 0) {
    tw->Rno = 0;
  } else {
    if (Trans_work.Rno == 0) {
      tw->Clip[0] = 0;
      tw->Clip[1] = 0;
      tw->Clip[2] = 320;
      tw->Clip[3] = 240;
      tw->unk2D20[0] = 0;
      tw->unk2D20[1] = 0;
      tw->unk2D20[2] = 0;
      tw->unk2D20[3] = 2;
      tw->unk2D20[4] = 0x40;
      tw->unk2D20[5] = 2;
      tw->Rno++;
    }
    if (G.Status_flg & STAT_QUAKE1) {
      Trans_ot_start(0, 7);
      Shake_set(1);
      Trans_ot_end();
    } else if (G.Status_flg & STAT_QUAKE2) {
      Trans_ot_start(0, 7);
      Shake_set(2);
      Trans_ot_end();
      return;
    }
  }
}

void Shake_set(ulong Type) {
  ulong i;
  TRANS_WORK *tw;
  long X;
  long Y;

  tw = &Trans_work;
  i = tw->Shake_ct = (tw->Shake_ct + 1) & 0xF;
  i *= 2;
  if (Type == 1) {
    X = ((uchar *)Shake_tbl0)[i];
    Y = ((uchar *)Shake_tbl0)[i + 1];
  } else {
    X = ((uchar *)Shake_tbl1)[i];
    Y = ((uchar *)Shake_tbl1)[i + 1];
  }
  Disp_work.Ofs_x = X + 7;
  Disp_work.Ofs_y = Y - 2;
  D_put_cam_ofs_all(Disp_work.Ofs_x - 2, Disp_work.Ofs_y - 2, Disp_work.Ofs_x, Disp_work.Ofs_y);
  Sys_work.Shake_flg = 1;
}

void Trans_ot_end(void) {
  *Trans_work.pOt = (*Trans_work.pOt & 3) | (Trans_work.Ot_tag & ~3);
}

void Trans_ot_start(long Type, long No) {
  GAME_WORK *g;
  TRANS_WORK *tw;
  ulong *pPkt;
  ulong *pOt;
  ulong Buf;

  g = &G;
  tw = &Trans_work;
  Buf = g->Cbuf_id;
  switch (Type) {
  case 0:
    pPkt = g->pOt0 + No;
    break;
  case 1:
    pPkt = g->pOt + No;
    break;
  case 2:
    pPkt = g->pOt2 + No;
    break;
  }
  pOt = &tw->Ot[Buf];
  tw->Ot_tag = *pOt;
  tw->pOt = pOt;
  tw->pPkt = pPkt;
}

void Trans_work_clr(void) {
  uchar *p = Trans_work.unk2D20;

  Trans_work.Ot[0] = 0;
  Trans_work.Ot[1] = 0;
  p[0] = 2;
  p[1] = 0x40;
  p[2] = 2;
  p[3] = 2;
  p[4] = 0x40;
  p[5] = 2;
}

void Ltsout_main(void) {
  CODE_LOCK *p;
  TILE *pTile;
  ulong i;
  DR_MODE *pMode;
  uchar *pAot;
  SVECTOR Pos;
  SVECTOR Rot;

  pAot = G.pAot_dat2;
  p = &Ltsout_work;
  Task_suspend(0);
  G.Status_flg |= STAT_CUT_LOCK;
  p->Cut_bak = G.Cut_no;
  G.Cut_no = Get_le16(pAot + 4);
  Main.Bg_chg_flg = 1;
  Cut_change(Get_le16(pAot + 4));
  G.Status_flg |= STAT_CUT_CHANGED;
  p->Run = 1;
  p->Lamp_mode = 1;
  p->Routine = 0;
  p->Cnt = 0;
  p->Timer = 0;
  p->Esp_skip = 0;
  p->Lamp[1] = 0;
  p->Lamp[2] = 0;
  p->Lamp[3] = 0;
  p->Lamp[4] = 0;
  p->Answer = 0;
  p->Cursor = 1;
  p->Mess_no = 0;
  p->Flg_no = Get_le16(pAot + 2);
  p->Stage = 0;
  if (Flg_ck(G.Room_flg, 8)) {
    p->Stage = 1;
  }
  if (Flg_ck(G.Room_flg, 9)) {
    p->Stage = 2;
  }
  Pos.vy = -1977;
  Pos.vz = -15500;
  Rot.vx = -640;
  Rot.vy = 0;
  Rot.vz = 0;
  switch (p->Stage) {
  case 1:
    Pos.vx = -26070;
    Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
    p->Esp_skip = 1;
    break;
  case 2:
    Pos.vx = -26070;
    Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
    Pos.vx = -26027;
    Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
    p->Esp_skip = 1;
    break;
  }
  for (i = 0; i < 4; i++) {
    p->Pattern[i] = 0;
  }
  pMode = &p->Mode[0];
  SetDrawMode(pMode, 0, 0, GetTPage(0, 0, 0, 0), 0);
  pMode++;
  SetDrawMode(pMode, 0, 0, GetTPage(0, 0, 0, 0), 0);
  pTile = p->Tile;
  memset(pTile, 0, sizeof(TILE));
  setRGB0(pTile, 16, 16, 16);
  setWH(pTile, 168, 28);
  setXY0(pTile, 76, 166);
  pTile->code = 2;
  pTile++;
  memset(pTile, 0, sizeof(TILE));
  setRGB0(pTile, 16, 16, 16);
  setWH(pTile, 168, 28);
  setXY0(pTile, 76, 166);
  pTile->code = 2;
  Pad_rep_set(PADD_L | PADD_R | PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x60A);
  while (p->Run) {
    Ltsout_move();
    Esp_move();
    Ltsout_draw();
    Eff_sprt_trans();
    if (!(G.System_flg & SYS_DIE_SPR)) {
      Psp_trans();
    }
    Task_sleep(1);
  }
  G.Cut_no = p->Cut_bak;
  Main.Bg_chg_flg = 1;
  Cut_change(p->Cut_bak);
  Esp_kill(0x215, 0);
  G.Status_flg |= STAT_CUT_CHANGED;
  G.Status_flg &= ~STAT_CUT_LOCK;
  Task_signal(0);
  Task_exit();
}

void Ltsout_move(void) {
  CODE_LOCK *p;
  ulong i;
  ulong r;
  uchar ok;
  uchar moved;
  SVECTOR Pos;
  SVECTOR Rot;
  ulong w;

  p = &Ltsout_work;
  w = 0x80000000;
  switch (p->Routine) {
  case 0:
    p->Cnt++;
    if (p->Cnt > 10) {
      p->Routine++;
      p->Cnt = 0;
    }
    break;
  case 1:
    for (i = 0; i < 8; i++) {
      r = Rnd() % 10;
      if (r != p->Pattern[p->Stage]) {
        break;
      }
    }
    p->Pattern[p->Stage + 1] = r;
    p->Lamp[1] = Ltsout_pattern_tbl[r][0];
    p->Lamp[2] = Ltsout_pattern_tbl[r][1];
    p->Lamp[3] = Ltsout_pattern_tbl[r][2];
    p->Lamp[4] = Ltsout_pattern_tbl[r][3];
    p->Answer = Ltsout_pattern_tbl[r][4];
    p->Routine++;
    p->Cnt = 0;
    p->Timer = 0;
    Snd_se_stad(0x20A, 0, 0, 0);
    if (!p->Esp_skip) {
      Pos.vy = -1977;
      Pos.vz = -15500;
      Rot.vx = -0x280;
      Rot.vy = 0;
      Rot.vz = 0;
      switch (p->Stage) {
      case 1:
        Pos.vx = -26070;
        Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
        break;
      case 2:
        Pos.vx = -26027;
        Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
        break;
      }
    }
    p->Esp_skip = 0;
    break;
  case 2:
    if (G.Key_trg & KEY_CONFIRM) {
      if (p->Cursor <= 4) {
        Snd_se_stad(0x202, 0, 0, 0);
        p->Lamp[p->Cursor - 1] ^= 1;
        p->Lamp[p->Cursor] ^= 1;
        p->Lamp[p->Cursor + 1] ^= 1;
      } else {
        Snd_se_stad(5, 0, 0, 0);
        p->Run = 0;
      }
      DEBUG_NOP();
    } else {
      if ((G.Padd_rep & PADD_LEFT) && p->Cursor > 1) {
        p->Cursor--;
        moved = 1;
      }
      if ((G.Padd_rep & PADD_RIGHT) && p->Cursor < 5) {
        p->Cursor++;
        moved = 1;
      }
      if (moved == 1) {
        Snd_se_stad(4, 0, 0, 0);
      }
      ok = 1;
      for (i = 1; i <= 4; i++) {
        if (i == p->Answer) {
          if (p->Lamp[i] != 1) {
            ok = 0;
          }
        } else if (p->Lamp[i]) {
          ok = 0;
        }
      }
      if (ok) {
        p->Routine++;
        p->Cnt = 0;
        p->Timer = 0;
        p->Esp_skip = 0;
      }
    }
    break;
  case 3:
    p->Timer++;
    if (p->Timer > 6) {
      p->Cnt++;
      p->Timer = 0;
      p->Lamp_mode ^= 1;
      if (p->Lamp_mode) {
        Snd_se_stad(0x209, 0, 0, 0);
      }
    }
    if (p->Cnt > 6) {
      Flg_on(G.Room_flg, p->Stage + 8);
      p->Stage++;
      if (p->Stage == 3) {
        p->Routine++;
        p->Cnt = 0;
        p->Timer = 0;
        p->Esp_skip = 0;
        p->Lamp_mode = 0;
        p->Lamp[1] = 1;
        p->Lamp[2] = 1;
        p->Lamp[3] = 1;
        p->Lamp[4] = 1;
        p->Answer = 0;
      } else {
        p->Routine = 0;
        p->Lamp_mode = 1;
      }
    }
    break;
  case 4:
    p->Timer++;
    if (p->Timer > 6) {
      p->Cnt++;
      p->Timer = 0;
      p->Lamp_mode ^= 2;
      if (p->Lamp_mode) {
        Snd_se_stad(0x20A, 0, 0, 0);
        if (p->Cnt == 1) {
          Pos.vy = -1977;
          Pos.vz = -15500;
          Rot.vx = -0x280;
          Rot.vy = 0;
          Rot.vz = 0;
          Pos.vx = -25986;
          Esp_call(ESP_BIT(0, 0, 2, 0x15), ESP_MAG_DIR(0x1C0, 0), &IDMATRIX, &Pos, &Rot);
        }
      }
    }
    if (p->Cnt > 8) {
      p->Run = 0;
      Flg_on(G.Scenario_flg, p->Flg_no);
    }
    break;
  }
}

void Ltsout_draw(void) {
  TILE *pTile;
  CODE_LOCK *p;
  ulong j;
  ulong i;
  ulong a;
  ulong n;
  uchar col;
  DR_MODE *pMode;
  uchar *pStr;

  p = &Ltsout_work;
  pMode = &p->Mode[0];
  if (G.Cbuf_id) {
    pMode++;
  }
  pTile = p->Tile;
  if (G.Cbuf_id) {
    pTile++;
  }
  a = 0xFF;
  if (pTile->code & 2) {
    a = 0x80;
    if ((pTile->tag & 0xF) == 2) {
      if (pTile->r0 == 0xFF) {
        a = 0xFF;
        pTile->r0 = pTile->g0 = pTile->b0 = 0;
      } else {
        a = pTile->r0;
        pTile->r0 = pTile->g0 = pTile->b0 = 0;
      }
    }
  }
  Tera_fill_set(5, 0xF, pTile->w + pTile->x0 * 2, pTile->h + pTile->y0 * 2, 10.0f, pTile->w * 2, pTile->h * 2, 0, 1.0f,
                pTile->r0, pTile->g0, pTile->b0, a);
  for (n = p->Mess_no, j = 0, i = 1; i <= 5; n++, j++, i++) {
    pStr = Ltsout_mess + Ltsout_mess_ofs[n];
    if (p->Cursor == i) {
      col = 2;
    } else {
      col = 0;
    }
    Mess_print((i - 1) * 28 + 83, 173, pStr, (col << 3) | 0x100);
    if (i <= 4) {
      switch (p->Lamp_mode) {
      case 0:
        Flg_off(LOCK_FLG, j);
        Flg_off(LOCK_FLG, j + 4);
        break;
      case 1:
        if (p->Lamp[i]) {
          Flg_on(LOCK_FLG, j);
        } else {
          Flg_off(LOCK_FLG, j);
        }
        if (i == p->Answer) {
          Flg_on(LOCK_FLG, j + 4);
        } else {
          Flg_off(LOCK_FLG, j + 4);
        }
        break;
      case 2:
        Flg_on(LOCK_FLG, j);
        Flg_on(LOCK_FLG, j + 4);
        break;
      }
    }
  }
}

void Draw_wait_add(long a) {
  Trans_sleep_counter += a;
}

void Draw_wait_set(long a) {
  Trans_sleep_counter = a;
}
