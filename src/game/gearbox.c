#include "types.h"
#include "main_work.h"
#include "prim.h"
#include "game_work.h"
#include "em_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "be_flg.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "monitor.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "om.h"
#include "moji.h"
#include "light.h"
#include "pad.h"

/* Gearbox (gearbox.bin), the gear puzzle: gears move between five linked slots, six moves, five answers. */

typedef struct GEARBOX_WORK {
  uchar End;                      /* 0x00 */
  uchar Cur;                      /* 0x01 cursor slot, 5 = exit */
  uchar Cnt;                      /* 0x02 moves left */
  uchar Timer;                    /* 0x03 cursor blink */
  uchar Slot[5];                  /* 0x04 0 = empty, 1/2 = gear size */
  uchar Mdl_1[2];                 /* 0x09 models placed for size 1 */
  uchar Mdl_2[2];                 /* 0x0B models placed for size 2 */
  uchar Rot_1[2];                 /* 0x0D models turned for size 1 */
  uchar Rot_2[2];                 /* 0x0F models turned for size 2 */
  POLY_F4 Cursor[2][2];           /* 0x14 */
} GEARBOX_WORK;

void Gearbox(void);
void Gearbox_init(void);
void Gearbox_exit(void);
void Gearbox_main(void);
void Gearbox_cursor(void);
void Gearbox_set(void);
void Gearbox_cursor_draw(void);
void Gearbox_cnt_draw(void);
void Gearbox_check(void);
void Gearbox_turn(void);

/* Cursor moves: next slot for up, left, right, down (-1: none). */
signed char Gearbox_move[6][4] = {
  { -1, 5, 1, -1 },
  { -1, 3, 2, 0 },
  { -1, 4, -1, 1 },
  { 1, -1, 4, 5 },
  { 2, -1, -1, 3 },
  { 0, -1, 3, -1 },
};

/* Cursor center x, y and half size per slot. */
uchar Gearbox_cur_pos[6][3] = {
  { 125, 122, 23 },
  { 174, 122, 23 },
  { 224, 122, 23 },
  { 150, 155, 24 },
  { 202, 154, 24 },
  { 88, 166, 18 },
};

/* Slots a gear can move to (-1 ends the list). */
signed char Gearbox_link[5][5] = {
  { 1, 3, -1, -1, -1 },
  { 0, 2, 3, 4, -1 },
  { 1, 4, -1, -1, -1 },
  { 0, 1, 4, -1, -1 },
  { 1, 2, 3, -1, -1 },
};

/* Model position of each slot. */
short Gearbox_pos[5][3] = {
  { -4914, -5184, 5904 },
  { -4608, -5184, 5616 },
  { -4320, -5184, 5310 },
  { -4860, -4932, 5670 },
  { -4554, -4932, 5364 },
};

/* The layouts that solve the puzzle; the answer number goes to G.Sce_work[0]. */
uchar Gearbox_ans[5][5] = {
  { 0, 2, 2, 1, 1 },
  { 2, 2, 0, 1, 1 },
  { 0, 2, 1, 1, 2 },
  { 0, 1, 2, 2, 1 },
  { 0, 1, 1, 2, 2 },
};

uchar Drive_path[0x40] __attribute__((aligned(8))) = "?:/";
uchar ascii_tbl[2][17] = {"0123456789ABCDEF", "0123456789abcdef"};
uchar Rnd_tbl[0x100] = {
    0x15, 0x67, 0x2C, 0xC0, 0x13, 0xAF, 0x09, 0xF9, 0x63, 0xBD, 0x0C, 0x80, 0x17, 0x45, 0x5C, 0x70,
    0xC4, 0x56, 0x16, 0x0B, 0x03, 0xDA, 0xA6, 0x2E, 0x42, 0x8C, 0xCE, 0x1E, 0x6E, 0x74, 0xFF, 0x59,
    0x22, 0xD0, 0x0E, 0xB4, 0x68, 0x23, 0xAC, 0xEE, 0xD2, 0x41, 0x21, 0xDE, 0xEC, 0xC2, 0xA1, 0x1D,
    0x6D, 0x24, 0xBC, 0x7E, 0xFA, 0x93, 0xEA, 0x10, 0x2B, 0x40, 0x54, 0x26, 0xF4, 0x85, 0x36, 0x60,
    0x50, 0xF6, 0x2D, 0x90, 0x92, 0xA2, 0x12, 0x1C, 0xF1, 0x83, 0x06, 0x44, 0xEF, 0x8E, 0x72, 0x5B,
    0x35, 0xC7, 0x31, 0xBF, 0xA8, 0x86, 0x2A, 0x11, 0xC3, 0x05, 0xB0, 0x27, 0x98, 0x47, 0xA7, 0x97,
    0x81, 0x62, 0xA0, 0x3D, 0x1B, 0x19, 0x57, 0x9A, 0x7A, 0xDD, 0x73, 0x0F, 0x01, 0x75, 0xB6, 0x1F,
    0x79, 0x8A, 0x91, 0xA9, 0x0A, 0xBA, 0x30, 0x95, 0xE9, 0xCB, 0x9B, 0x66, 0x7D, 0x2F, 0x1A, 0x4E,
    0x02, 0xEB, 0xD9, 0x87, 0xA3, 0x3E, 0xD7, 0xE5, 0x82, 0xAB, 0x71, 0xAA, 0xD5, 0x9C, 0x07, 0x89,
    0xDB, 0x51, 0x6A, 0xB5, 0x18, 0x39, 0xE1, 0xAD, 0x32, 0xD6, 0x4C, 0x96, 0xC9, 0x5A, 0x88, 0xF7,
    0xA4, 0x29, 0xCF, 0x37, 0xBE, 0x9F, 0x8D, 0x7B, 0xD8, 0xE8, 0x34, 0x9E, 0xB7, 0xB1, 0x76, 0x28,
    0xE3, 0xE6, 0x84, 0xC6, 0x43, 0x52, 0x6B, 0x5F, 0x65, 0xFC, 0xCC, 0x38, 0x69, 0x04, 0xB2, 0x8B,
    0xC5, 0x78, 0x3C, 0xDF, 0x48, 0xD4, 0xA5, 0xE4, 0xBB, 0xC1, 0xDC, 0x4A, 0x6C, 0xFB, 0x46, 0xB3,
    0x99, 0x8F, 0x4B, 0xCD, 0x5D, 0x6F, 0xED, 0x3B, 0xF8, 0xE2, 0xD1, 0xE0, 0xFE, 0xC8, 0x3F, 0x7C,
    0xAE, 0x3A, 0x20, 0xD3, 0x14, 0x25, 0x33, 0x64, 0xE7, 0xF5, 0x77, 0xB9, 0xF0, 0x61, 0xF2, 0x00,
    0xFD, 0xF3, 0x5E, 0x7F, 0x49, 0xB8, 0x94, 0x4F, 0x0D, 0x4D, 0x53, 0x55, 0x58, 0x08, 0x9D, 0xCA,
};
signed char Sin8_tbl[0x106] = {
    3, 6, 9, 12, 15, 18, 21, 24, 28, 31, 34, 37, 40, 43, 46, 48,
    51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88, 90,
    92, 94, 96, 98, 100, 102, 104, 106, 108, 109, 111, 112, 114, 115, 117, 118,
    119, 120, 121, 122, 123, 124, 124, 125, 126, 126, 127, 127, 127, 127, 127, 127,
    127, 127, 127, 127, 127, 126, 126, 125, 124, 124, 123, 122, 121, 120, 119, 118,
    117, 115, 114, 112, 111, 109, 108, 106, 104, 102, 100, 98, 96, 94, 92, 90,
    88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51, 48,
    46, 43, 40, 37, 34, 31, 28, 24, 21, 18, 15, 12, 9, 6, 3, 0,
    -3, -6, -9, -12, -15, -18, -21, -24, -28, -31, -34, -37, -40, -43, -46, -48,
    -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88, -90,
    -92, -94, -96, -98, -100, -102, -104, -106, -108, -109, -111, -112, -114, -115, -117, -118,
    -119, -120, -121, -122, -123, -124, -124, -125, -126, -126, -127, -127, -127, -127, -127, -127,
    -127, -127, -127, -127, -127, -126, -126, -125, -124, -124, -123, -122, -121, -120, -119, -118,
    -117, -115, -114, -112, -111, -109, -108, -106, -104, -102, -100, -98, -96, -94, -92, -90,
    -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51, -48,
    -46, -43, -40, -37, -34, -31, -28, -24, -21, -18, -15, -12, -9, -6, -3, 0,
    0, 0, 0, 0, 0, 0,
};

long Title_ex_cur;
RUMBLE_MOTOR Rumble_motor;

GEARBOX_WORK Gearbox_work;

char Gearbox_cnt_fmt[] = "%d";

void Gearbox(void) {
  GAME_WORK *g = &G;

  Gearbox_init();
  while (1) {
    Gearbox_main();
    Gearbox_set();
    if (Gearbox_work.End) {
      break;
    }
    Light_zone_set();
    g->pLz = &((LZ_BLOCK *)g->pFree_work)[g->Cbuf_id];
    Om_trans();
    Task_sleep(1);
  }
  Gearbox_check();
  Gearbox_turn();
  Gearbox_exit();
}

void Gearbox_init(void) {
  Task_suspend(0);
  G.Status_flg |= STAT_CUT_LOCK;
  Gearbox_work.End = 0;
  Gearbox_work.Cur = 1;
  Gearbox_work.Cnt = 6;
  Gearbox_work.Timer = 0;
  Gearbox_work.Slot[0] = 0;
  Gearbox_work.Slot[1] = 2;
  Gearbox_work.Slot[2] = 2;
  Gearbox_work.Slot[3] = 1;
  Gearbox_work.Slot[4] = 1;
  Gearbox_work.Mdl_1[0] = 6;
  Gearbox_work.Mdl_1[1] = 7;
  Gearbox_work.Mdl_2[0] = 8;
  Gearbox_work.Mdl_2[1] = 9;
  Gearbox_work.Rot_1[0] = 10;
  Gearbox_work.Rot_1[1] = 11;
  Gearbox_work.Rot_2[0] = 12;
  Gearbox_work.Rot_2[1] = 13;
  G.Ob_model[14].Be_flg |= BE_NO_DRAW;
  PL->Be_flg |= BE_NO_DRAW;
  G.Cut_no = 8;
  Main.Bg_chg_flg = 1;
  Cut_change(G.Cut_no);
  G.Status_flg |= STAT_CUT_CHANGED;
}

void Gearbox_exit(void) {
  G.Ob_model[14].Be_flg &= ~BE_NO_DRAW;
  PL->Be_flg &= ~BE_NO_DRAW;
  G.Cut_no = 2;
  Main.Bg_chg_flg = 1;
  Cut_change(G.Cut_no);
  G.Status_flg |= STAT_CUT_CHANGED;
  Flg_on(G.Room_flg, 0x1F);
  Task_signal(0);
  Task_exit();
}

void Gearbox_main(void) {
  ulong i;
  long pos[3];

  pos[0] = Gearbox_pos[2][0];
  pos[1] = Gearbox_pos[2][1];
  pos[2] = Gearbox_pos[2][2];
  Gearbox_cursor();
  if (G.Key_trg & KEY_CONFIRM) {
    if (Gearbox_work.Cur == 5) {
      Snd_se_stad(0x10208, (struct SND_POS *)pos, 0, 0);
      Gearbox_work.End = 1;
      return;
    }
    if (Gearbox_work.Slot[Gearbox_work.Cur] == 0) {
      return;
    }
    for (i = 0;; i++) {
      if (Gearbox_link[Gearbox_work.Cur][i] == -1) {
        break;
      }
      if (Gearbox_work.Slot[Gearbox_link[Gearbox_work.Cur][i]] == 0) {
        Snd_se_stad(0x10207, (struct SND_POS *)pos, 0, 0);
        Gearbox_work.Slot[Gearbox_link[Gearbox_work.Cur][i]] = Gearbox_work.Slot[Gearbox_work.Cur];
        Gearbox_work.Slot[Gearbox_work.Cur] = 0;
        Gearbox_work.Cnt--;
        break;
      }
    }
    if (Gearbox_work.Cnt == 0) {
      Gearbox_work.Cur = 5;
    }
  }
  if (G.Key_trg & KEY_CANCEL) {
    Gearbox_work.Cur = 5;
    return;
  }
}

void Gearbox_cursor(void) {
  ulong dir;

  if (Gearbox_work.Cnt == 0) {
    return;
  }
  dir = 0x80;
  if (G.Padd_trg & PADD_UP) {
    dir = 0;
  }
  if (G.Padd_trg & PADD_DOWN) {
    dir = 1;
  }
  if (G.Padd_trg & PADD_RIGHT) {
    dir = 2;
  }
  if (G.Padd_trg & PADD_LEFT) {
    dir = 3;
  }
  if (dir == 0x80) {
    return;
  }
  if (Gearbox_move[Gearbox_work.Cur][dir] == -1) {
    return;
  }
  Snd_se_stad(4, 0, 0, 0);
  Gearbox_work.Cur = Gearbox_move[Gearbox_work.Cur][dir];
  Gearbox_work.Timer = 0;
}

void Gearbox_set(void) {
  OM_WORK *m;
  ulong i;
  ulong n1;
  ulong n2;

  n1 = 0;
  n2 = 0;
  i = 0;
  do {
    switch (Gearbox_work.Slot[i]) {
    case 0:
      break;
    case 1:
      m = &G.Ob_model[Gearbox_work.Mdl_1[n1]];
      n1++;
      m->Pos_x = Gearbox_pos[i][0];
      m->Pos_y = Gearbox_pos[i][1];
      m->Pos_z = Gearbox_pos[i][2];
      break;
    case 2:
      m = &G.Ob_model[Gearbox_work.Mdl_2[n2]];
      n2++;
      m->Pos_x = Gearbox_pos[i][0];
      m->Pos_y = Gearbox_pos[i][1];
      m->Pos_z = Gearbox_pos[i][2];
    }
    i++;
  } while (i < 5);
  Gearbox_cursor_draw();
  Gearbox_cnt_draw();
}

void Gearbox_cursor_draw(void) {
  POLY_F4 *p0;
  POLY_F4 *p1;
  long w;
  long x;
  long y;
  long h;
  LINE_G2 l;

  Gearbox_work.Timer--;
  if (!(Gearbox_work.Timer & 0x18)) {
    return;
  }
  p0 = &Gearbox_work.Cursor[G.Cbuf_id][0];
  p1 = &Gearbox_work.Cursor[G.Cbuf_id][1];
  w = Gearbox_cur_pos[Gearbox_work.Cur][2];
  x = Gearbox_cur_pos[Gearbox_work.Cur][0] - w;
  y = Gearbox_cur_pos[Gearbox_work.Cur][1] - w;
  w <<= 1;
  h = w;
  setRGB0(p0, 255, 255, 255);
  p0->x0 = x;
  p0->x1 = x + w;
  p0->x2 = x + w;
  p1->x0 = x + w;
  p1->x1 = x;
  p1->x2 = x;
  setRGB0(p1, 255, 255, 255);
  p0->y0 = y;
  p0->y1 = y;
  p0->y2 = y + h;
  p1->y0 = y + h;
  p1->y1 = y + h;
  p1->y2 = y;

  memset(&l, 0, sizeof(l));
  l.x0 = p0->x0 * 2;
  l.x1 = p0->x1 * 2;
  l.y0 = p0->y0 * 2;
  l.y1 = p0->y1 * 2;
  l.r0 = l.r1 = p0->r0;
  l.g0 = l.g1 = p0->g0;
  l.b0 = l.b1 = p0->b0;
  l.code = l.p1 = 0xFF;
  Tera_line_set(&l, 0, 10.0f);

  memset(&l, 0, sizeof(l));
  l.x0 = p0->x1 * 2;
  l.x1 = p0->x2 * 2;
  l.y0 = p0->y1 * 2;
  l.y1 = p0->y2 * 2;
  l.r0 = l.r1 = p0->r0;
  l.g0 = l.g1 = p0->g0;
  l.b0 = l.b1 = p0->b0;
  l.code = l.p1 = 0xFF;
  Tera_line_set(&l, 0, 10.0f);

  memset(&l, 0, sizeof(l));
  l.x0 = p1->x0 * 2;
  l.x1 = p1->x1 * 2;
  l.y0 = p1->y0 * 2;
  l.y1 = p1->y1 * 2;
  l.r0 = l.r1 = p1->r0;
  l.g0 = l.g1 = p1->g0;
  l.b0 = l.b1 = p1->b0;
  l.code = l.p1 = 0xFF;
  Tera_line_set(&l, 0, 10.0f);

  memset(&l, 0, sizeof(l));
  l.x0 = p1->x1 * 2;
  l.x1 = p1->x2 * 2;
  l.y0 = p1->y1 * 2;
  l.y1 = p1->y2 * 2;
  l.r0 = l.r1 = p1->r0;
  l.g0 = l.g1 = p1->g0;
  l.b0 = l.b1 = p1->b0;
  l.code = l.p1 = 0xFF;
  Tera_line_set(&l, 0, 10.0f);
}

void Gearbox_cnt_draw(void) {
  Print_mode_set(0xFF, 6, 0);
  Print14(79, 106, Gearbox_cnt_fmt, Gearbox_work.Cnt);
}

void Gearbox_check(void) {
  ulong i;

  i = 0;
  do {
    if (Gearbox_work.Slot[0] == Gearbox_ans[i][0] && Gearbox_work.Slot[1] == Gearbox_ans[i][1] &&
        Gearbox_work.Slot[2] == Gearbox_ans[i][2] && Gearbox_work.Slot[3] == Gearbox_ans[i][3] &&
        Gearbox_work.Slot[4] == Gearbox_ans[i][4]) {
      G.Sce_work[0] = i + 1;
      return;
    }
    i++;
  } while (i < 5);
  G.Sce_work[0] = 0;
}

void Gearbox_turn(void) {
  ulong i;
  long d;
  ulong j;
  OM_WORK *m;
  ulong n1;
  ulong n2;
  long pos[3];

  i = 0;
  do {
    Light_zone_set();
    G.pLz = &((LZ_BLOCK *)G.pFree_work)[G.Cbuf_id];
    Om_trans();
    Task_sleep(1);
    i++;
  } while (i < 10);
  pos[0] = Gearbox_pos[2][0];
  pos[1] = Gearbox_pos[2][1];
  pos[2] = Gearbox_pos[2][2];
  if (G.Sce_work[0] != 0) {
    Snd_se_stad(0x10203, (struct SND_POS *)pos, 0, 0);
    d = 0x20;
  } else {
    Snd_se_stad(0x10202, (struct SND_POS *)pos, 0, 0);
    d = 0;
  }
  i = 0;
  do {
    d *= -1;
    n1 = 0;
    n2 = 0;
    j = 0;
    do {
      switch (Gearbox_work.Slot[j]) {
      case 0:
        break;
      case 1:
        m = &G.Ob_model[Gearbox_work.Rot_1[n1]];
        n1++;
        m->Cdir_x += d;
        break;
      case 2:
        m = &G.Ob_model[Gearbox_work.Rot_2[n2]];
        n2++;
        m->Cdir_x += d;
      }
      if (j == 2) {
        d *= -1;
      }
      j++;
    } while (j < 5);
    Light_zone_set();
    G.pLz = &((LZ_BLOCK *)G.pFree_work)[G.Cbuf_id];
    Om_trans();
    Task_sleep(1);
    i++;
  } while (i < 60);
}
