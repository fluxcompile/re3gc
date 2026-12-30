#include "types.h"
#include "main_work.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "byteorder.h"
#include "libgte.h"
#include "main.h"
#include "monitor.h"
#include "shi_tsk.h"
#include "sub.h"
#include "moji_work.h"
#include "game_data.h"
#include "tera.h"
#include "sound.h"
#include "mojidisp.h"
#include "tmd.h"
#include "be_flg.h"
#include "em_work.h"
#include "select.h"

/* Jill_sel: the overlay entry for jill_sel.bin, shown after a clear: it spends the clear count
 * on unlock flags and shows the matching sprites and message until a button is pressed. */

typedef struct JILL_SEL_WORK {
  uchar Rno;              /* 0x00 */
  uchar pad1[7];
  uchar *pFree;           /* 0x08, next free byte of the work buffer */
  uchar Cnt_c;            /* 0x0C */
  uchar Costume_num;      /* 0x0D, costumes given by this clear */
  uchar Key_flg;          /* 0x0E, 1: the Boutique Key is new */
  uchar Vloop_bak;        /* 0x0F, copied to Main.Vloop on exit */
} JILL_SEL_WORK;

void Jill_sel(void);
void Jill_sel_draw(JILL_SEL_WORK *w);
void Jill_sel_init(JILL_SEL_WORK *w);
void Jill_sel_main(JILL_SEL_WORK *w);
void Jill_sel_exit(JILL_SEL_WORK *w);
void Jill_sel_tex_load(void);
void Jill_spr_set(SEL_SP *obj, SEL_SP_TBL *tbl, ulong tex, ulong col);
void Jill_spr_move(SEL_SP *obj, long n);

static uchar Jill_sel_mes[0x64] = {
  0xFA, 0x00, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00, 0x00,
  0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE,
  0x00, 0xFA, 0x00, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00,
  0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00,
  0xFA, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00,
  0xFE, 0x00, 0xFA, 0x00, 0x00, 0xFC, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0xFC, 0x00,
  0x00, 0x00, 0xFE, 0x00,
};
static ushort Jill_sel_mes_ofs[10] = {0, 0xB, 0x16, 0x21, 0x2C, 0x37, 0x40, 0x49, 0x52, 0x5B};
char Jill_sel_file_name[6][0x28] = {
  "bio19/data/pld/pl00ch.pld",
  "bio19/data/pld/pl00w00.plw",
  "bio19/data/pld/pl00w00.plw",
  "bio19/data/pld/pl00w00.plw",
  "bio19/data/pld/pl00w00.plw",
  "bio19/data/pld/pl00w00.plw",
};
static long Jill_sel_view_p[4] = {6500, 0, 0, 0};
static long Jill_sel_view_r[4] = {0, 0, 0, 0};
long lbl_802033A8[4] = {-10000, 10000, 0, 0};
SEL_MODEL Jill_sel_model_tbl[5] = {
  {0x02, 0x01, 0, 1500, -2500, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
  {0x03, 0x03, 0, 1500, -1250, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
  {0x04, 0x04, 0, 1500, 0, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
  {0x05, 0x06, 0, 1500, 1250, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
  {0x02, 0x0D, 0, 1500, 2500, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
};
static SEL_SP_TBL Jill_spr_tbl[18] = {
  {94, 78, 128, 64, 0, 0, 0, 0, 0, 0},
  {32, 28, 128, 16, 0, 112, 0, 0, 0, 0},
  {134, 28, 128, 16, 0, 0, 0, 0, 0, 0},
  {134, 28, 128, 16, 0, 16, 0, 0, 0, 0},
  {134, 28, 128, 16, 0, 32, 0, 0, 0, 0},
  {262, 28, 16, 16, 0, 48, 0, 0, 0, 0},
  {134, 28, 128, 16, 0, 64, 0, 0, 0, 0},
  {262, 28, 16, 16, 0, 80, 0, 0, 0, 0},
  {134, 28, 128, 16, 0, 96, 0, 0, 0, 0},
  {32, 28, 128, 32, 0, 128, 0, 0, 0, 0},
  {160, 28, 128, 16, 0, 168, 0, 0, 0, 0},
  {69, 45, 128, 16, 0, 0, 0, 0, 0, 0},
  {69, 45, 128, 16, 0, 16, 0, 0, 0, 0},
  {69, 45, 128, 16, 0, 32, 0, 0, 0, 0},
  {197, 45, 16, 16, 0, 48, 0, 0, 0, 0},
  {69, 45, 128, 16, 0, 64, 0, 0, 0, 0},
  {197, 45, 16, 16, 0, 80, 0, 0, 0, 0},
  {69, 45, 128, 16, 0, 96, 0, 0, 0, 0},
};
void (*Jill_sel_func[3])(JILL_SEL_WORK *w) = {
  Jill_sel_init, Jill_sel_main, Jill_sel_exit,
};
JILL_SEL_WORK Jill_sel_work;
SEL_SP Jill_spr[30];

void Jill_sel(void) {
  JILL_SEL_WORK *w = &Jill_sel_work;

  w->Rno = 0;
  while (1) {
    Jill_sel_func[w->Rno](w);
    Jill_sel_draw(w);
    Task_sleep(1);
  }
}

void Jill_sel_draw(JILL_SEL_WORK *w) {
  GAME_WORK *g = &G;

  Print_mode_set(0xFF, 0, 0x103);
  Jill_spr_move(&Jill_spr[0], 3);
  Jill_spr_move(&Jill_spr[3], 3);
  Jill_spr_move(&Jill_spr[4], 3);
  Jill_spr_move(&Jill_spr[1], 3);
  Jill_spr_move(&Jill_spr[2], 3);
}

void Jill_sel_init(JILL_SEL_WORK *w) {
  ulong cnt;
  GAME_WORK *g;
  long i;
  uchar *adr;
  uchar *mess;
  long size;

  g = &G;
  Task_suspend(0);
  w->Vloop_bak = Main.Vloop;
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  Jill_sel_tex_load();
  Bg_set_mode(2, 0);
  Snd_se_stad(0x700, 0, 0, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  Set_view(Jill_sel_view_p, Jill_sel_view_r);
  Camera_pos_set(0, Jill_sel_view_p, Jill_sel_view_r);
  SetGeomOffset(160, 120);
  SetGeomScreen(300);
  Camera_fov_set(0, 43);
  w->pFree = &Free_work_buf[0xE0000];
  Jill_spr_set(&Jill_spr[0], &Jill_spr_tbl[0], 0x1EF0015, 0x808080);
  Jill_spr[0].Flg &= ~1;
  w->Cnt_c = 0;
  w->Costume_num = 0;
  cnt = G.Save_cnt;
  while (cnt != 0) {
    if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME1)) {
      Flg_on(&G.Bonus_flg, BONUS_COSTUME1);
      cnt--;
      w->Costume_num++;
    } else if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME2)) {
      Flg_on(&G.Bonus_flg, BONUS_COSTUME2);
      cnt--;
      w->Costume_num++;
    } else if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME3)) {
      Flg_on(&G.Bonus_flg, BONUS_COSTUME3);
      cnt--;
      w->Costume_num++;
    } else if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME4)) {
      Flg_on(&G.Bonus_flg, BONUS_COSTUME4);
      cnt--;
      w->Costume_num++;
    } else if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME5)) {
      Flg_on(&G.Bonus_flg, BONUS_COSTUME5);
      cnt--;
      w->Costume_num++;
    } else {
      cnt--;
    }
  }
  Moji.Mess_flg = 0;
  w->Rno = 1;
  w->Key_flg = 0;
  if (!Flg_ck(&G.Bonus_flg, BONUS_BOUTIQUE_KEY)) {
    w->Key_flg |= 1;
    Jill_spr[0].Flg |= 1;
    Jill_spr_set(&Jill_spr[1], Jill_spr_tbl + 9, 0x1F00016, 0x808080);
    Jill_spr_set(&Jill_spr[2], Jill_spr_tbl + 10, 0x1F00016, 0x808080);
    switch (w->Costume_num) {
    case 1:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 11, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 11, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    case 2:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 12, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 12, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    case 3:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 13, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 14, 0x1F00016, 0x808080);
      break;
    case 4:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 15, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 16, 0x1F00016, 0x808080);
      break;
    case 5:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 17, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 17, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    }
    mess = Jill_sel_mes + Jill_sel_mes_ofs[w->Costume_num - 1];
    Mess_set(0xB90000, MESA_SRC_PTR | 0x403, mess, 0);
  } else {
    Jill_spr_set(&Jill_spr[1], Jill_spr_tbl + 1, 0x1F00016, 0x808080);
    Jill_spr_set(&Jill_spr[2], Jill_spr_tbl + 1, 0x1F00016, 0x808080);
    Jill_spr[2].Flg &= ~1;
    switch (w->Costume_num) {
    case 1:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 2, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 2, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    case 2:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 3, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 3, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    case 3:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 4, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 5, 0x1F00016, 0x808080);
      break;
    case 4:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 6, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 7, 0x1F00016, 0x808080);
      break;
    case 5:
      Jill_spr_set(&Jill_spr[3], Jill_spr_tbl + 8, 0x1F00016, 0x808080);
      Jill_spr_set(&Jill_spr[4], Jill_spr_tbl + 8, 0x1F00016, 0x808080);
      Jill_spr[4].Flg &= ~1;
      break;
    }
    mess = Jill_sel_mes + Jill_sel_mes_ofs[w->Costume_num + 4];
    Mess_set(0xB90000, MESA_SRC_PTR | 0x403, mess, 0);
  }
  Flg_on(&G.Bonus_flg, BONUS_BOUTIQUE_KEY);
  adr = w->pFree;
  size = 0x1FC;
  w->pFree = w->pFree + size * 5;
  cnt = 5;
  i = 0;
  do {
    g->pEnemy[i] = (struct ENEMY_WORK *)adr;
    g->pEnemy[i]->Be_flg = BE_ACTIVE;
    g->pEnemy[i]->Id = 0;
    adr += size;
    i++;
  } while (--cnt != 0);
  w->pFree = adr;
}

void Jill_sel_main(JILL_SEL_WORK *w) {
  if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
    w->Rno = 2;
  }
  if (G.Padd_trg & PADD_START) {
    w->Rno = 2;
  }
}

void Jill_sel_exit(JILL_SEL_WORK *w) {
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Jill_sel_draw(w);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = w->Vloop_bak;
  Task_signal(0);
  Task_exit();
}

void Jill_sel_tex_load(void) {
  File_load("bio19/data_u/etc2/jill_bgU.tim", BG_ADR + 0x9EC);
  File_load("bio19/data_u/etc2/jill_obU.tim", &Free_work_buf[0xE0000]);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(&Free_work_buf[0xE0000]);
}

void Jill_spr_set(SEL_SP *obj, SEL_SP_TBL *tbl, ulong tex, ulong col) {
  SPRT *sp;
  DR_MODE *dm;
  ulong tx;
  long x;
  long y;

  obj->Flg = 1;
  obj->Timer = 0;
  obj->pParent = 0;
  obj->X = tbl->X;
  obj->Y = tbl->Y;
  obj->Ofs_x = tbl->Ofs_x;
  obj->Ofs_y = tbl->Ofs_y;
  obj->Mode = 0xFF;
  sp = &obj->Sp[0];
  dm = &obj->Dm[0];
  *(ulong *)&sp->r0 = Swap32(col);
  sp->x0 = tbl->X;
  sp->y0 = tbl->Y;
  sp->w = tbl->W;
  sp->h = tbl->H;
  sp->u0 = tbl->U;
  sp->v0 = tbl->V;
  sp->clut = ((tex & 0xFFFF0000) >> 16) << 6;
  SetSemiTrans(sp, tbl->Abe);
  tx = tex & 0xFFFF;
  x = (tx << 6) - (tx > 15 ? 0x400 : 0);
  y = tx > 15 ? 0x100 : 0;
  SetDrawMode(dm, 0, 0, GetTPage(1, tbl->Abr, x, y), 0);
  obj->Sp[1] = *sp;
  obj->Dm[1] = *dm;
}

void Jill_spr_move(SEL_SP *obj, long n) {
  SPRT *sp;
  SEL_SP *par;
  DR_MODE *dm;

  if (!(obj->Flg & 1)) {
    return;
  }
  if (obj->Flg & 8) {
    obj->Flg &= ~8;
    if (obj->Flg & 4) {
      obj->Mode = 0;
    }
    if (obj->Flg & 2) {
      obj->Mode = 2;
      obj->Timer = 10;
    }
  }
  switch (obj->Mode) {
  case 0:
    *(ulong *)&obj->Sp[0].r0 += Swap32(0x80808);
    *(ulong *)&obj->Sp[1].r0 += Swap32(0x80808);
    if (obj->Sp[1].r0 == 0xB0) {
      obj->Mode = 1;
    }
    break;
  case 1:
    *(ulong *)&obj->Sp[0].r0 -= Swap32(0x80808);
    *(ulong *)&obj->Sp[1].r0 -= Swap32(0x80808);
    if (obj->Sp[1].r0 == 0x50) {
      obj->Mode = 0;
    }
    break;
  case 2:
    if (obj->Timer-- == 0) {
      obj->Timer = 10;
      obj->Mode = 3;
    }
    break;
  case 3:
    if (obj->Timer-- == 0) {
      obj->Timer = 10;
      obj->Mode = 2;
    }
    return;
  }
  sp = &obj->Sp[G.Cbuf_id];
  dm = &obj->Dm[G.Cbuf_id];
  if (obj->pParent) {
    par = obj->pParent;
    obj->X = par->X + par->Sp[0].w + obj->Ofs_x;
    obj->Y = par->Y + obj->Ofs_y;
  }
  sp->x0 = obj->X;
  sp->y0 = obj->Y;
  Tera_sprt_ft4_set(5, 10, sp, 0xFFFF, 10.0f, sp->clut);
  Tera_tpage_set(5, 10, (DR_TPAGE *)dm);
}
