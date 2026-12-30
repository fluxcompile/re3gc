#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "byteorder.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "libgte.h"
#include "main.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "sub.h"
#include "moji_work.h"
#include "game_data.h"
#include "prim.h"
#include "tera.h"
#include "sound.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "tmd.h"

/* Opening: the logo/title sequence driven by a byte script loaded from Opening0/1.dat. */

typedef struct OPENING_WORK {
  uchar Rno0;             /* 0x00 */
  uchar Rno1;             /* 0x01 */
  uchar Rno2;             /* 0x02 */
  uchar Rno3;             /* 0x03 */
  uchar Mode;             /* 0x04 */
  uchar Semi;             /* 0x05 */
  uchar Bright;           /* 0x06 */
  uchar Ot0;              /* 0x07 */
  uchar Ot1;              /* 0x08 */
  uchar pad9;
  short Timer;            /* 0x0A */
  short padc;
  short Ofs0;             /* 0x0E */
  short Ofs1;             /* 0x10 */
  short pad12;
  SPRT Spr[2][10];        /* 0x14 */
  DR_TPAGE Tpage[2][10];  /* 0x1A4 */
  uchar *pScript;         /* 0x244 */
  ushort Wait;            /* 0x248 */
  uchar pad24a[0x250 - 0x24A];
} OPENING_WORK;

typedef struct OP_SPR_DEF {
  ushort W, H, U, V, Clut, Tpage;
} OP_SPR_DEF;

typedef struct OP_POS {
  short X, Y;
} OP_POS;

void Opening_init(void);
void Opening_file_load(void);
void Opening_sprt_init(void);
void Opening_exit(void);
void Opening_scroll_move(OPENING_WORK *w);
void Opening_scroll_draw(OPENING_WORK *w);
void Opening_fade_move(OPENING_WORK *w);
void Opening_fade_draw(OPENING_WORK *w);
ulong Op_cmd_next(OPENING_WORK *w);
ulong Op_cmd_wait_frame(OPENING_WORK *w);
ulong Op_cmd_end(OPENING_WORK *w);
ulong Op_cmd_wait_set(OPENING_WORK *w);
ulong Op_cmd_wait(OPENING_WORK *w);
ulong Op_cmd_wait_flag(OPENING_WORK *w);
ulong Op_cmd_bg_load(OPENING_WORK *w);
ulong Op_cmd_mode_set(OPENING_WORK *w);
ulong Op_cmd_fade_in(OPENING_WORK *w);
ulong Op_cmd_fade_out(OPENING_WORK *w);
ulong Op_cmd_se(OPENING_WORK *w);
ulong Op_cmd_mess(OPENING_WORK *w);
ulong Op_cmd_rate_set(OPENING_WORK *w);

OPENING_WORK Opening_work;

ulong Opening_file_tbl[10] = {
  0x80100000, 0x80110220, 0x80118440, 0x80128660, 0x80137880,
  0x80142EA0, 0x801520C0, 0x8015D6E0, 0x80166900, 0,
};
uchar Opening_mess[0x2C] = {
  0xFA, 0x00, 0xFC, 0xFD, 0x28, 0xFC, 0xFE, 0xFA, 0xFA, 0x00, 0xFC, 0xFD,
  0x36, 0xFC, 0xFE, 0xB7, 0xFA, 0x00, 0xFC, 0xFD, 0x4D, 0xFC, 0xFD, 0xFF,
  0xFC, 0xFD, 0x7A, 0xFC, 0xFD, 0x8A, 0xFC, 0xFE, 0x32, 0xFA, 0x00, 0xFC,
  0xFD, 0x42, 0xFC, 0xFE, 0xD7, 0x00, 0x00, 0x00,
};
ulong (*Opening_cmd_tbl[13])(OPENING_WORK *w) = {
  Op_cmd_next, Op_cmd_wait_frame, Op_cmd_end, Op_cmd_wait_set, Op_cmd_wait,
  Op_cmd_wait_flag, Op_cmd_bg_load, Op_cmd_mode_set, Op_cmd_fade_in, Op_cmd_fade_out,
  Op_cmd_se, Op_cmd_mess, Op_cmd_rate_set,
};
ulong Opening_bg_tbl[2] = {0x80100000, 0x80125814};
ushort Opening_mess_ofs[4] = {0x0000, 0x0008, 0x0010, 0x0021};

void Opening_main(void) {
  OPENING_WORK *w;
  ulong Ret;

  w = &Opening_work;
  Opening_init();
  Fade_set(0, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  while (1) {
    Ret = Opening_cmd_tbl[*w->pScript](w);
    if (Ret == 1) {
      continue;
    }
    if (Ret == 2) {
      break;
    }
    if (Main.Bg_mode != 2) {
      switch (w->Mode) {
      case 0:
        Opening_scroll_move(w);
        Opening_scroll_draw(w);
        break;
      case 1:
        Opening_fade_move(w);
        Opening_fade_draw(w);
        break;
      }
    }
    if (G.Padd_trg & PADD_START) {
      break;
    }
    Task_sleep(1);
  }
  Opening_exit();
}

void Opening_init(void) {
  G.Next_cut_no = G.Cut_no;
  Task_suspend(0);
  Main.Vloop = 2;
  Bg_set_mode(1, 0);
  Main.Scrl_type = 1;
  Opening_work.pScript = Free_work_buf + 0x14B02A;
  Opening_work.Rno3 = 3;
  Opening_work.Rno2 = 0;
  Opening_file_load();
  Opening_sprt_init();
}

void Opening_file_load(void) {
  ulong i;

  File_load("Bio19/Data/Etc/Opening0.dat", Free_work_buf + 0x100000);
  i = 0;
  *(ushort *)&G.Ctpage = Swap16((i << 8) + 5);
  do {
    Tim_page_load(Free_work_buf + (Opening_file_tbl[i] & 0x1FFFFF));
    i++;
  } while (i < 6);
  *(ushort *)&G.Ctpage = Swap16((i << 8) + 0x15);
  do {
    Tim_page_load(Free_work_buf + (Opening_file_tbl[i] & 0x1FFFFF));
    i++;
  } while (i < 9);
  File_load("Bio19/Data/Etc/Opening1.dat", Free_work_buf + 0x100000);
}

OP_SPR_DEF Opening_spr_tbl[10] = {
  {256, 256, 0, 0, 0, 5},
  {64, 256, 0, 0, 1, 7},
  {256, 224, 0, 0, 2, 8},
  {64, 256, 64, 0, 1, 7},
  {256, 240, 0, 0, 3, 0xA},
  {192, 240, 0, 0, 4, 0xC},
  {256, 240, 0, 0, 5, 0xE},
  {192, 240, 0, 0, 6, 0x15},
  {192, 192, 0, 0, 7, 0x17},
  {192, 192, 0, 0, 8, 0x19},
};
OP_POS Opening_pos_tbl[10] = {
  {0, 0}, {256, 0}, {0, 256}, {256, 256}, {0, 0},
  {256, 0}, {0, 0}, {256, 0}, {0, 24}, {0, 24},
};

void Opening_sprt_init(void) {
  SPRT *p;
  ulong j;
  DR_TPAGE *tp;
  ulong i;
  ulong Tpage;

  p = Opening_work.Spr[0];
  tp = Opening_work.Tpage[0];
  j = 0;
  do {
    i = 0;
    do {
      memset(p, 0, sizeof(SPRT));
      setRGB0(p, 128, 128, 128);
      setXY0(p, Opening_pos_tbl[i].X, Opening_pos_tbl[i].Y);
      setWH(p, Opening_spr_tbl[i].W, Opening_spr_tbl[i].H);
      setUV0(p, Opening_spr_tbl[i].U, Opening_spr_tbl[i].V);
      p->clut = GetClut(0, Opening_spr_tbl[i].Clut + 0x1E0);
      Tpage = Opening_spr_tbl[i].Tpage;
      SetDrawTPage(tp, 0, 0, GetTPage(1, 1, (Tpage & 0xF) << 6, (Tpage >> 4) << 8));
      p++;
      tp++;
      i++;
    } while (i < 10);
    j++;
  } while (j < 2);
}

void Opening_exit(void) {
  Main.Vloop = 1;
  Fade_set(0, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  Task_sleep(1);
  if (Cd.Rtn != 0) {
    Cd.Rtn = 3;
  }
  Moji.Mess_flg = 0;
  Task_sleep(10);
  Task_signal(0);
  Task_exit();
}

void Opening_scroll_move(OPENING_WORK *w) {
  switch (w->Rno0) {
  case 0:
    G.Status_flg |= STAT_EVENT;
    w->Timer = 0;
    w->Rno0++;
    break;
  case 1:
    w->Ofs0 = 0x18 - ((w->Timer - 30) * 0x120) / 520;
    w->Timer++;
    if (w->Ofs0 <= -0x108) {
      w->Rno0++;
    }
    break;
  case 2:
    break;
  }
}

void Opening_scroll_draw(OPENING_WORK *w) {
  SPRT *p;
  DR_TPAGE *tp;
  ulong i;

  p = w->Spr[G.Cbuf_id];
  tp = w->Tpage[G.Cbuf_id];
  i = 0;
  do {
    p->y0 = w->Ofs0 + Opening_pos_tbl[i].Y;
    Tera_sprt_ft4_set(5, 7, p, 0xFFFF, 0.0f, p->clut);
    Tera_tpage_set(5, 7, tp);
    p++;
    tp++;
    i++;
  } while (i < 4);
}

void Opening_fade_move(OPENING_WORK *w) {
  switch (w->Rno0) {
  case 0:
    w->Rno0++;
    w->Semi = 0;
    w->Bright = 0x80;
    w->Timer = 0;
    w->Ot0 = 5;
    w->Ot1 = 6;
    break;
  case 1:
    w->Ofs0 = -(w->Timer << 7) / 660;
    w->Ofs1 = -((w->Timer + 1) << 7) / 660;
    w->Timer++;
    break;
  }
  switch (w->Rno1) {
  case 0:
    if (w->Timer > 0xF8) {
      w->Rno1++;
      w->Semi = 1;
    }
    break;
  case 1:
    w->Bright -= 2;
    if (w->Timer > 0x118) {
      w->Ot0 = 6;
      w->Ot1 = 5;
      w->Semi = 2;
      w->Rno1++;
    }
    break;
  case 2:
    w->Bright -= 2;
    if (w->Timer > 0x138) {
      w->Semi = 0;
      w->Rno1++;
    }
    break;
  case 3:
    break;
  }
}

void Opening_fade_draw(OPENING_WORK *w) {
  SPRT *p;
  DR_TPAGE *tp;
  ulong i;

  p = &Opening_work.Spr[G.Cbuf_id][4];
  tp = &Opening_work.Tpage[G.Cbuf_id][4];
  i = 0;
  do {
    setRGB0(p, w->Bright, w->Bright, w->Bright);
    if (w->Semi == 1) {
      SetSemiTrans(p, 1);
    } else {
      SetSemiTrans(p, 0);
    }
    p->x0 = -0x80 - w->Ofs0 + Opening_pos_tbl[i + 4].X;
    Tera_sprt_ft4_set(5, w->Ot0, p, 0xFFFF, 0.0f, p->clut);
    Tera_tpage_set(5, w->Ot0, tp);
    p++;
    tp++;
    i++;
  } while (i < 2);
  i = 0;
  do {
    setRGB0(p, 0x80 - w->Bright, 0x80 - w->Bright, 0x80 - w->Bright);
    if (w->Semi == 2) {
      SetSemiTrans(p, 1);
    } else {
      SetSemiTrans(p, 0);
    }
    p->x0 = -0x80 - w->Ofs0 + Opening_pos_tbl[i + 6].X;
    Tera_sprt_ft4_set(5, w->Ot1, p, 0xFFFF, 0.0f, p->clut);
    Tera_tpage_set(5, w->Ot1, tp);
    p++;
    tp++;
    i++;
  } while (i < 2);
  setRGB0(p, w->Bright, w->Bright, w->Bright);
  if (w->Semi == 1) {
    SetSemiTrans(p, 1);
  } else {
    SetSemiTrans(p, 0);
  }
  p->x0 = w->Ofs1 + 0x80 + Opening_pos_tbl[8].X;
  Tera_sprt_ft4_set(5, w->Ot0 - 2, p, 0xFFFF, 0.0f, p->clut);
  Tera_tpage_set(5, w->Ot0 - 2, tp);
  p++;
  tp++;
  setRGB0(p, 0x80 - w->Bright, 0x80 - w->Bright, 0x80 - w->Bright);
  if (w->Semi == 2) {
    SetSemiTrans(p, 1);
  } else {
    SetSemiTrans(p, 0);
  }
  p->x0 = w->Ofs1 + 0x80 + Opening_pos_tbl[9].X;
  Tera_sprt_ft4_set(5, w->Ot1 - 2, p, 0xFFFF, 0.0f, p->clut);
  Tera_tpage_set(5, w->Ot1 - 2, tp);
  p++;
  tp++;
}

/* Script commands: each returns 1 to run the next command now, 0 to wait a frame, 2 to end. */

ulong Op_cmd_next(OPENING_WORK *w) {
  w->pScript++;
  return 1;
}

ulong Op_cmd_wait_frame(OPENING_WORK *w) {
  w->pScript++;
  return 0;
}

ulong Op_cmd_end(OPENING_WORK *w) {
  w->pScript++;
  return 2;
}

ulong Op_cmd_wait_set(OPENING_WORK *w) {
  if (Main.Vloop == 1) {
    w->Wait = Swap16(*(short *)(w->pScript + 2)) * 2;
  } else {
    w->Wait = Swap16(*(short *)(w->pScript + 2));
  }
  w->pScript++;
  return 1;
}

ulong Op_cmd_wait(OPENING_WORK *w) {
  if (w->Wait != 0) {
    w->Wait--;
    return 0;
  }
  w->pScript += 3;
  return 1;
}

ulong Op_cmd_wait_flag(OPENING_WORK *w) {
  if ((G.Status_flg & STAT_XA_PLAY) || (Moji.Mess_flg & MESSF_ACTIVE)) {
    return 0;
  }
  w->pScript++;
  return 1;
}

ulong Op_cmd_bg_load(OPENING_WORK *w) {
  Mem_copy(BG_ADR + 0x9EC, Free_work_buf + (Opening_bg_tbl[w->pScript[1]] & 0x1FFFFF), 0x25814);
  Bg_set_mode(2, 0);
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_mode_set(OPENING_WORK *w) {
  Bg_set_mode(1, 0);
  w->Mode = w->pScript[1];
  w->Rno0 = 0;
  w->Rno1 = 0;
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_fade_in(OPENING_WORK *w) {
  ulong n;

  n = w->pScript[1];
  if (Main.Vloop == 1) {
    n <<= 1;
  }
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, n);
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_fade_out(OPENING_WORK *w) {
  ulong n;

  n = w->pScript[1];
  if (Main.Vloop == 1) {
    n <<= 1;
  }
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, n);
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_se(OPENING_WORK *w) {
  Xa_play(3, w->pScript[1] + 0x13);
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_mess(OPENING_WORK *w) {
  uchar *pMess;

  pMess = Opening_mess + Opening_mess_ofs[w->pScript[1]];
  Mess_set(0xB90022, MESA_SRC_PTR, pMess, 0);
  w->pScript += 2;
  return 1;
}

ulong Op_cmd_rate_set(OPENING_WORK *w) {
  Main.Vloop = w->pScript[1];
  w->pScript += 2;
  return 1;
}
