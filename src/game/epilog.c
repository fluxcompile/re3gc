#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "debug_print.h"
#include "game_work.h"
#include "pad_key.h"
#include "game_data.h"
#include "prim.h"
#include "libgte.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "pad.h"
#include "monitor.h"
#include "snd_sub.h"
#include "tmd.h"
#include "byteorder.h"
#include "SND.h"

/* Epilog: the overlay entry for epilog.bin. A 3x3 menu of epilogue pictures (one per clear,
 * up to eight, plus an exit slot); picking one shows its picture from ombg_u.dat. */

typedef struct EPILOG_WORK {
  uchar Rno0;             /* 0x000 */
  uchar Rno1;             /* 0x001 */
  uchar Rno2;             /* 0x002 */
  uchar Rno3;             /* 0x003 */
  uchar Flg;              /* 0x004 */
  char Cursor;            /* 0x005 */
  char Dir;               /* 0x006 */
  uchar pad7;
  short Blink;            /* 0x008 */
  uchar pada[2];
  SPRT Spr[9][2];         /* 0x00C */
  SPRT Cur_spr[2];        /* 0x174 */
  DR_TPAGE Tpage[2];      /* 0x19C */
  uchar pad1ac[4];
} EPILOG_WORK;

typedef struct EP_FILE {
  ulong Ofs;              /* in 0x800-byte sectors */
  ulong Size;
} EP_FILE;

typedef struct EP_POS {
  ushort X, Y;
} EP_POS;

void Epilog_wait(void);
void Epilog_select(void);
void Epilog_view(void);
void Epilog_exit(void);
void Epilog_draw(void);
void Epilog_pic_load(uchar *pDst, uchar No);

static EP_FILE Epilog_pic_tbl[10] = {
  { 0x000, 0x25814 }, { 0x04C, 0x25814 }, { 0x098, 0x25814 }, { 0x0E4, 0x25814 },
  { 0x130, 0x25814 }, { 0x17C, 0x25814 }, { 0x1C8, 0x25814 }, { 0x214, 0x25814 },
  { 0x260, 0x25814 }, { 0x2AC, 0x25814 },
};
uchar lbl_80202160[10] = { 0xEB, 0x5E, 0x28, 0x0E, 0x92, 0x34, 0x15, 0xFA, 0x53, 0x07 };
static EP_POS Epilog_pos_tbl[9] = {
  { 29, 51 }, { 125, 51 }, { 221, 51 },
  { 29, 111 }, { 125, 111 }, { 221, 111 },
  { 29, 171 }, { 125, 171 }, { 221, 171 },
};
static void (*Epilog_tbl[4])(void) = {
  Epilog_wait, Epilog_select, Epilog_view, Epilog_exit,
};
static EPILOG_WORK Epilog_work;

#define EPIS_ADR (Free_work_buf + 0xA4100)

void Epilog(void) {
  SPRT *p;
  EPILOG_WORK *w;
  ulong j;
  EP_POS *pPos;
  DR_TPAGE *pTp;
  ulong i;
  long size;

  w = &Epilog_work;
  Task_suspend(0);
  Pad_rep_set(PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x60A);
  Main.Vloop = 1;
  Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 30);
  Task_sleep(1);
  File_load("bio19/sound/bgm/main33.bgm", WORK_TOP - 0x2C00);
  Snd_seq_adrs_set(0, 0x33, WORK_TOP - 0x2C00);
  size = File_load("bio19/sound/bgm/main33.vb", Snd_vb_buf);
  Snd_vb_trans(5, size, Snd_vb_buf);
  SndAllPop();
  Misc_BgmFileRead("bio19/data/sound/main33.bgm", 0);
  SndSyncLoadBGM();
  Snd_se_stad(0x500, 0, 0, 0);
  File_load("bio19/data_u/etc2/epis_u.dat", EPIS_ADR);
  DrawSync(0);
  Mem_copy(BG_ADR + 0x9EC, EPIS_ADR, 0x26000);
  *(ushort *)&G.Ctpage = Swap16(0xD05);
  Tim_page_load(Free_work_buf + 0xCA100);
  Bg_set_mode(2, 0);
  Main.Scrl_type = 1;
  for (pTp = w->Tpage, j = 0; j < 2; j++, pTp++) {
    SetDrawTPage(pTp, 0, 0, GetTPage(1, 0, 0x140, 0));
  }
  p = w->Spr[0];
  pPos = Epilog_pos_tbl;
  for (i = 0; i < 8; i++, pPos++) {
    for (j = 0; j < 2; j++, p++) {
      SetSprt(p);
      setRGB0(p, 128, 128, 128);
      setXY0(p, pPos->X, pPos->Y);
      setUV0(p, 0, 0);
      setWH(p, 70, 54);
      p->clut = 0x7B40;
    }
  }
  p = w->Cur_spr;
  for (j = 0; j < 2; j++, p++) {
    SetSprt(p);
    setRGB0(p, 96, 96, 96);
    setUV0(p, 0, 64);
    setWH(p, 70, 54);
    p->clut = 0x7B40;
  }
  w->Rno0 = 0;
  w->Rno1 = 0;
  w->Rno2 = 0;
  w->Rno3 = 0;
  w->Dir = 0;
  w->Blink = 0;
  w->Cursor = 0;
  Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 30);
  Flg_on((ulong *)&w->Flg, 0);
  Flg_on((ulong *)&w->Flg, 1);
  while (Flg_ck((ulong *)&w->Flg, 0)) {
    Epilog_tbl[w->Rno0]();
    Epilog_draw();
    Task_sleep(1);
  }
  Main.Vloop = 2;
  Task_signal(0);
  Task_exit();
}

void Epilog_select(void) {
  EPILOG_WORK *w;
  uchar move;
  ushort max;

  w = &Epilog_work;
  max = G.Clear_cnt;
  if (max >= 8) {
    max = 8;
  }
  if (G.Key_trg & KEY_CANCEL) {
    w->Rno0 = 3;
    w->Rno1 = 0;
    w->Rno2 = 0;
    w->Rno3 = 0;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    if (w->Cursor == 8) {
      w->Rno0 = 3;
      w->Rno1 = 0;
      w->Rno2 = 0;
      w->Rno3 = 0;
      Snd_se_stad(5, 0, 0, 0);
    } else {
      if (w->Cursor < max) {
        w->Rno0 = 2;
        w->Rno1 = 0;
        w->Rno2 = 0;
        w->Rno3 = 0;
        Snd_se_stad(6, 0, 0, 0);
      } else {
        Snd_se_stad(7, 0, 0, 0);
      }
      DEBUG_NOP();
    }
  } else {
    move = 0;
    if (G.Padd_rep & PADD_UP) {
      if (w->Cursor / 3 >= 1) {
        w->Cursor -= 3;
        move = 1;
      }
    }
    if (G.Padd_rep & PADD_DOWN) {
      if (w->Cursor / 3 <= 1) {
        w->Cursor += 3;
        move = 1;
      }
    }
    if (G.Padd_rep & PADD_LEFT) {
      if (w->Cursor % 3 >= 1) {
        w->Cursor -= 1;
        move = 1;
      }
    }
    if (G.Padd_rep & PADD_RIGHT) {
      if (w->Cursor % 3 <= 1) {
        w->Cursor += 1;
        move = 1;
      }
    }
    if (move) {
      Snd_se_stad(4, 0, 0, 0);
    }
    if (w->Dir) {
      w->Blink -= 2;
    } else {
      w->Blink += 2;
    }
    if (w->Blink >= 0x3F) {
      w->Blink = 0x3F;
      w->Dir = 1;
    }
    if (w->Blink <= 0) {
      w->Blink = 0;
      w->Dir = 0;
    }
  }
}

void Epilog_view(void) {
  EPILOG_WORK *w;

  w = &Epilog_work;
  switch (w->Rno1) {
  case 0:
    Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 15);
    w->Rno1++;
    break;
  case 1:
    if (Fade_status(0) & 4) {
      DrawSync(0);
      Epilog_pic_load(BG_ADR + 0x9EC, w->Cursor);
      Bg_set_mode(2, 0);
      Flg_off((ulong *)&w->Flg, 1);
      Flg_off((ulong *)&w->Flg, 2);
      Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 15);
      w->Rno1++;
    }
    break;
  case 2:
    if (Fade_status(0) == 0) {
      w->Rno1++;
    }
    break;
  case 3:
    if ((G.Key_trg & KEY_CANCEL) || (G.Key_trg & KEY_CONFIRM)) {
      Snd_se_stad(5, 0, 0, 0);
      Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 15);
      w->Rno1++;
    }
    break;
  case 4:
    if (Fade_status(0) & 4) {
      DrawSync(0);
      Mem_copy(BG_ADR + 0x9EC, EPIS_ADR, 0x26000);
      Bg_set_mode(2, 0);
      Flg_on((ulong *)&w->Flg, 1);
      Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 15);
      w->Rno0 = 0;
      w->Rno1 = 0;
      w->Rno2 = 0;
      w->Rno3 = 0;
    }
    break;
  }
}

void Epilog_wait(void) {
  EPILOG_WORK *w;

  w = &Epilog_work;
  if (Fade_status(0) == 0) {
    w->Rno0 = 1;
    w->Rno1 = 0;
    w->Rno2 = 0;
    w->Rno3 = 0;
    w->Dir = 0;
    w->Blink = 0;
    Flg_on((ulong *)&w->Flg, 2);
    setRGB0(&w->Cur_spr[0], 96, 96, 96);
    setRGB0(&w->Cur_spr[1], 96, 96, 96);
  }
}

void Epilog_exit(void) {
  EPILOG_WORK *w;

  w = &Epilog_work;
  switch (w->Rno1) {
  case 0:
    Snd.Bgm[0].Fade = 2;
    Snd.Bgm[0].Vol = 15791;
    Snd.Bgm[0].Step = 592;
    Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 30);
    w->Rno1++;
    break;
  case 1:
    if ((Fade_status(0) & 4) && Snd.Bgm[0].Fade == 0) {
      Flg_off((ulong *)&w->Flg, 0);
    }
    break;
  }
}

void Epilog_draw(void) {
  SPRT *p;
  EPILOG_WORK *w;
  EP_POS *pPos;
  ulong i;
  ushort max;
  DR_TPAGE *pTp;

  w = &Epilog_work;
  max = G.Clear_cnt;
  if (max >= 8) {
    max = 8;
  }
  if (Flg_ck((ulong *)&w->Flg, 1)) {
    pTp = &w->Tpage[G.Cbuf_id];
    Tera_tpage_set(5, 11, pTp);
    if (Flg_ck((ulong *)&w->Flg, 2)) {
      p = &w->Cur_spr[G.Cbuf_id];
      pPos = &Epilog_pos_tbl[w->Cursor];
      setXY0(p, pPos->X, pPos->Y);
      setRGB0(p, w->Blink + 0x60, w->Blink + 0x60, w->Blink + 0x60);
      Tera_sprt_ft4_set(5, 10, p, 0xFFFF, 10.0f, p->clut);
    }
    p = &w->Spr[G.Clear_cnt][G.Cbuf_id];
    for (i = G.Clear_cnt; i < 8; i++, p += 2) {
      Tera_sprt_ft4_set(5, 10, p, 0xFFFF, 10.0f, p->clut);
    }
  }
}

void Epilog_pic_load(uchar *pDst, uchar No) {
  File_load_part("bio19/data_u/etc2/ombg_u.dat", pDst, Epilog_pic_tbl[No].Ofs << 11, Epilog_pic_tbl[No].Size);
}
