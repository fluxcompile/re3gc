#include "types.h"
#include "st_work.h"
#include "prim.h"
#include "byteorder.h"
#include "libgte.h"
#include "misc_bgm.h"
#include "sub.h"
#include "moji_work.h"
#include "game_data.h"
#include "debug_print.h"
#include "snd_work.h"
#include "tera.h"
#include "sound.h"
#include "esp.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "status.h"
#include "st_map.h"
#include "pad_key.h"

/* Status screen modes 7-9: the files. */

/* The status draw buffer. */
#define ST_SPR_BUF (WORK_TOP - 0x50000)
#define G_CBUF_ID (G.Cbuf_id)

uchar lbl_802175E8[0xB8] = {
  0x38, 0x78, 0xD8, 0x50, 0xC8, 0xE0, 0x10, 0xC8, 0x2B, 0xD8, 0x19, 0x10,
  0xC3, 0xC8, 0xA8, 0xC8, 0x94, 0x10, 0x70, 0x50, 0x28, 0xEA, 0x10, 0x60,
  0x5F, 0x10, 0x40, 0xD5, 0x10, 0x28, 0x60, 0xC8, 0x28, 0x95, 0x10, 0xC8,
  0x40, 0xA8, 0x80, 0x6D, 0x10, 0x33, 0x48, 0x53, 0x10, 0xE6, 0x10, 0x3B,
  0x48, 0xF0, 0xC8, 0xC8, 0xC2, 0xD0, 0x38, 0x60, 0x08, 0x10, 0x11, 0xD0,
  0x28, 0x60, 0xD8, 0xD3, 0x90, 0xFF, 0xC0, 0x90, 0x48, 0x03, 0xA2, 0xF0,
  0x23, 0x30, 0x10, 0x58, 0x4F, 0xC0, 0xE8, 0xF0, 0x4D, 0x10, 0xA8, 0xC8,
  0xD0, 0x90, 0xE0, 0x95, 0x10, 0xF8, 0x70, 0x88, 0xC8, 0xF0, 0xF0, 0xE0,
  0x1E, 0x10, 0xA3, 0x58, 0xD2, 0x6C, 0x10, 0xB8, 0x78, 0xA0, 0xB0, 0x66,
  0xC0, 0x95, 0x10, 0x10, 0x78, 0x10, 0xC2, 0x10, 0xEB, 0xD2, 0xF0, 0x48,
  0xD8, 0x03, 0x78, 0x90, 0x48, 0xD8, 0xC2, 0x10, 0x80, 0x1E, 0xC0, 0x40,
  0x10, 0x10, 0xFF, 0x10, 0x10, 0x10, 0x80, 0xA4, 0x10, 0x98, 0x10, 0x10,
  0x17, 0x10, 0x10, 0x1C, 0x10, 0x48, 0x10, 0xDC, 0x10, 0x10, 0x10, 0x18,
  0x91, 0xC0, 0x10, 0x10, 0xC8, 0x5C, 0xC0, 0xC8, 0x80, 0x28, 0x90, 0xB0,
  0xC8, 0xE8, 0x15, 0xC0, 0x60, 0x60, 0x36, 0x10, 0x10, 0x48, 0xE0, 0xA8,
  0xF3, 0x08, 0x90, 0x00
};

/* Size of each page in the archive. */
static ulong St_file_page_size[0xB7] = {
  0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800,
  0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000,
  0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000,
  0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00008800,
  0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00008800, 0x00006000, 0x00006000, 0x00006000,
  0x00008800, 0x00006000, 0x00006000, 0x00006000, 0x00006000, 0x00006000,
  0x00006000, 0x00006000, 0x00006000
};

/* First page of each file. */
static ushort St_file_page_top[0x1F] = {
  1, 11, 17, 25, 28, 34, 40, 46,
  53, 59, 66, 70, 77, 81, 88, 97,
  102, 108, 115, 122, 127, 130, 135, 140,
  145, 148, 152, 157, 162, 171, 175
};

/* Pages per file. */
ushort St_file_page_max[0x1F] = {
  9, 5, 7, 2, 5, 5, 5, 6,
  5, 6, 3, 6, 3, 6, 8, 4,
  5, 6, 6, 4, 2, 4, 4, 4,
  2, 3, 4, 4, 8, 3, 8
};

static ST_SPRT_POS2 St_file_cover_tbl = {0, 0, 128, 168, 96, 72};
static ST_SPRT_POS2 St_file_text_tbl = {0, 0, 256, 176, 32, 32};
static ST_SPRT_POS2 St_file_prev_tbl = {28, 0, 12, 12, 15, 114};
static ST_SPRT_POS2 St_file_next_tbl = {42, 0, 12, 12, 290, 114};
static ST_SPRT_POS2 St_file_exit_tbl = {56, 0, 32, 10, 290, 114};

void St_file_page_load(ST_WORK *pSt, uchar Book, uchar Page);
void St_file_spr_init(ST_WORK *pSt);
void St_file_spr_set(ST_WORK *pSt, SPRT *pSpr, ST_SPRT_POS2 *pTbl, ulong Attr);

void St_init_file(ST_WORK *pSt) {
  ulong i;
  ulong Ofs;
  ulong Num;
  ulong Book;

  Book = pSt->F_book;
  Num = St_file_page_top[Book];
  pSt->F_page = 0;
  for (i = 0, Ofs = 0; i < Num - 1; i++) {
    Ofs += St_file_page_size[i];
  }
  File_load_part("bio19/data_u/etc2/filegu.pix", pSt->pBuf, Ofs, St_file_page_size[Num - 1]);
  *(ushort *)&G.Ctpage = Swap16(0xA17);
  if (Tera_tex_load(0x14, pSt->pBuf, 1, G.Cclut << 6) == 0) {
    DPRINTF("k_SprTimFileLoad failed.\n");
  }
  fn_80138C24(pSt->pBuf);
  St_file_page_load(pSt, pSt->F_book, pSt->F_page);
  pSt->Mode++;
  pSt->Sub_rtn = 0;
  pSt->Disp_flg &= ~ST_DISP_ITEM;
  pSt->Disp_flg &= ~0x80000000;
  pSt->Disp_flg |= ST_DISP_FILE;
  pSt->Disp_flg |= ST_DISP_PAGE_NEXT;
  pSt->Disp_flg &= ~ST_DISP_PAGE_PREV;
  pSt->Disp_flg &= ~ST_DISP_PAGE_EXIT;
  pSt->Arrow_blink = 0;
  pSt->Exit_sel = 0;
  St_file_spr_init(pSt);
}

void St_main_file(ST_WORK *pSt) {
  switch (pSt->Sub_rtn) {
  case 0:
    if (G.Key_trg & KEY_CANCEL) {
      pSt->Mode++;
      pSt->Sub_rtn = 0;
      Snd_se_stad(5, 0, 0, 0);
      break;
    }
    if (G.Padd_rep & PADD_RIGHT) {
      if (pSt->F_page >= St_file_page_max[pSt->F_book] - 1) {
        Snd_se_stad(4, 0, 0, 0);
        pSt->Exit_sel = 1;
        pSt->Sub_rtn = 4;
      }
    }
    if ((G.Padd & PADD_LEFT) && pSt->Sub_rtn == 0 && pSt->F_page != 0) {
      pSt->F_page--;
      pSt->Page_cnt = 0;
      pSt->Page_spd = 0;
      pSt->Page_acc = 2;
      pSt->Arrow_blink = 0;
      pSt->Disp_flg &= ~ST_DISP_PAGE_NEXT;
      pSt->Disp_flg &= ~ST_DISP_PAGE_PREV;
      pSt->Disp_flg &= ~ST_DISP_PAGE_EXIT;
      Snd_se_stad(8, 0, 0, 0);
      pSt->Sub_rtn++;
    }
    if ((G.Padd & PADD_RIGHT) && pSt->Sub_rtn == 0 && pSt->F_page < St_file_page_max[pSt->F_book] - 1) {
      pSt->F_page++;
      pSt->Page_cnt = 0;
      pSt->Page_spd = 0;
      pSt->Page_acc = -2;
      pSt->Arrow_blink = 0;
      pSt->Disp_flg &= ~ST_DISP_PAGE_NEXT;
      pSt->Disp_flg &= ~ST_DISP_PAGE_PREV;
      pSt->Disp_flg &= ~ST_DISP_PAGE_EXIT;
      Snd_se_stad(8, 0, 0, 0);
      pSt->Sub_rtn++;
    }
    pSt->Arrow_blink++;
    if (pSt->Arrow_blink > 20) {
      pSt->Arrow_blink = -20;
    }
    if (pSt->Arrow_blink >= 0) {
      pSt->Pos[20].X = -1;
      pSt->Pos[19].X = 1;
    } else {
      pSt->Pos[20].X = 0;
      pSt->Pos[19].X = 0;
    }
    break;
  case 1:
    pSt->Page_spd += pSt->Page_acc;
    pSt->Pos[18].X += pSt->Page_spd;
    pSt->Page_cnt++;
    if (pSt->Page_cnt > 17) {
      pSt->Sub_rtn++;
      pSt->Page_cnt = 0;
      pSt->Pos[18].X = -pSt->Pos[18].X;
      pSt->Page_spd += pSt->Page_acc;
      pSt->Page_acc = -pSt->Page_acc;
    }
    break;
  case 2:
    St_file_page_load(pSt, pSt->F_book, pSt->F_page);
    pSt->Sub_rtn++;
    break;
  case 3:
    pSt->Page_spd += pSt->Page_acc;
    pSt->Pos[18].X += pSt->Page_spd;
    pSt->Page_cnt++;
    if (pSt->Page_cnt > 18) {
      pSt->Sub_rtn = 0;
      pSt->Pos[18].X = 0;
      if (pSt->F_page != 0) {
        pSt->Disp_flg |= ST_DISP_PAGE_PREV;
      }
      if (pSt->F_page < St_file_page_max[pSt->F_book] - 1) {
        pSt->Disp_flg |= ST_DISP_PAGE_NEXT;
      }
      if (pSt->F_page >= St_file_page_max[pSt->F_book] - 1) {
        pSt->Disp_flg |= ST_DISP_PAGE_EXIT;
      }
    }
    break;
  case 4:
    if (G.Key_trg & KEY_CANCEL) {
      pSt->Mode++;
      pSt->Sub_rtn = 0;
      Snd_se_stad(5, 0, 0, 0);
      break;
    }
    if (G.Key_trg & KEY_CONFIRM) {
      pSt->Mode++;
      pSt->Sub_rtn = 0;
      Snd_se_stad(5, 0, 0, 0);
      break;
    }
    if (G.Padd_rep & PADD_LEFT) {
      pSt->Exit_sel = 0;
      pSt->Sub_rtn = 0;
    }
    pSt->Arrow_blink++;
    if (pSt->Arrow_blink > 20) {
      pSt->Arrow_blink = -20;
    }
    if (pSt->Arrow_blink >= 0) {
      pSt->Pos[20].X = -1;
      pSt->Pos[19].X = 1;
    } else {
      pSt->Pos[20].X = 0;
      pSt->Pos[19].X = 0;
    }
    break;
  }
}

char St_file_ts_name[] = "bio19/data_u/etc2/fileiu.tim";

void St_file_view(ST_WORK *pSt) {
  uchar *p0;
  ushort *pData;
  uchar No;

  p0 = (uchar *)G.pAot_data;
  pData = (ushort *)G.pAot_dat2;
  switch (pSt->Sub_rtn) {
  case 0:
    switch (pSt->St_type) {
    case 0:
      pSt->Disp_flg |= ST_DISP_ITEM;
      pSt->Disp_flg |= 0x80000000;
      pSt->Disp_flg &= ~ST_DISP_FILE;
      Tera_tex_clr(0x14);
      Tera_tex_clr(0x15);
      pSt->Mode = 2;
      pSt->Sub_rtn = 5;
      pSt->Sub_rtn2 = 5;
      pSt->Cnt = 0;
      File_load(St_file_ts_name, pSt->pBuf);
      *(ushort *)&G.Ctpage = Swap16(0x917);
      if (Tera_tex_load(0x13, pSt->pBuf, 1, G.Cclut << 6) == 0) {
        DPRINTF("k_SprTimFileLoad failed.\n");
      }
      Mapping_tim(pSt->pBuf);
      break;
    case 3:
      pSt->Disp_flg &= ~ST_DISP_FILE;
      *p0 = 0;
      No = Swap16(pData[3]);
      if (G.Stage_no < 2) {
        Flg_on(G.Item_flg, Swap16(pData[2]));
      } else {
        Flg_on(G.Item_flg2, Swap16(pData[2]));
      }
      Esp_kill(0x705, (MATRIX *)G.Ob_model[No].M);
      Esp_kill(0x905, 0);
      if (!(No & 0x80)) {
        G.Ob_model[No].Be_flg = 0;
      }
      Moji.Mess_item = Swap16(pData[0]);
      Mess_set(0, MESA_SRC_SUB, (uchar *)(6), 0);
      pSt->Sub_rtn++;
      break;
    }
    break;
  case 1:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pSt->Mode = 0xD;
      pSt->Sub_rtn = 0;
      Snd_se_stad(5, 0, 0, 0);
    }
    break;
  }
}

void St_file_spr_init(ST_WORK *pSt) {
  ulong t;
  ulong n;

  t = 0x17;
  SetDrawTPage((DR_TPAGE *)pSt->Tpage[0][0], 0, 0, GetTPage(1, 0, ((uchar)t & 0xF) << 6, ((uchar)t & 0x10) << 4));
  SetDrawTPage((DR_TPAGE *)pSt->Tpage[1][0], 0, 0, GetTPage(1, 0, ((uchar)t & 0xF) << 6, ((uchar)t & 0x10) << 4));
  t = 0x18;
  SetDrawTPage((DR_TPAGE *)pSt->Tpage[0][1], 0, 0, GetTPage(0, 0, ((uchar)t & 0xF) << 6, ((uchar)t & 0x10) << 4));
  SetDrawTPage((DR_TPAGE *)pSt->Tpage[1][1], 0, 0, GetTPage(0, 0, ((uchar)t & 0xF) << 6, ((uchar)t & 0x10) << 4));
  n = pSt->File_clut;
  St_init_sprt(pSt, (SPRT *)(ST_SPR_BUF + 0x247C), &St_file_cover_tbl, (uchar)n << 8 | 1);
  n = (uchar)(pSt->File_clut + 1);
  St_init_sprt(pSt, (SPRT *)(ST_SPR_BUF + 0x24A4), &St_file_text_tbl, (uchar)n << 8 | 1);
  n = (uchar)(pSt->Num_clut + 2);
  St_init_sprt(pSt, (SPRT *)(ST_SPR_BUF + 0x24CC), &St_file_next_tbl, (uchar)n << 8 | 1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)(ST_SPR_BUF + 0x24F4), &St_file_prev_tbl, (uchar)n << 8 | 1 | 0x10000);
  n = pSt->Num_clut;
  St_init_sprt(pSt, (SPRT *)(ST_SPR_BUF + 0x256C), &St_file_exit_tbl, (uchar)n << 8 | 1 | 0x10000);
}

void St_disp_file(ST_WORK *pSt) {
  SPRT *pSpr;
  ulong n;

  St_file_spr_set(pSt, (SPRT *)(ST_SPR_BUF + 0x247C), &St_file_cover_tbl, 0x1101);
  if (pSt->F_book == 0x1B) {
    pSpr = (SPRT *)ST_SPR_BUF;
    pSpr += 467;
    if (G_CBUF_ID) {
      pSpr++;
    }
    pSpr->y0 = pSt->Pos[17].Y + 0x24;
  }
  St_file_spr_set(pSt, (SPRT *)(ST_SPR_BUF + 0x24A4), &St_file_text_tbl, 0x11201);
  if (pSt->Disp_flg & ST_DISP_PAGE_NEXT) {
    St_sprt_set(pSt, (SPRT *)(ST_SPR_BUF + 0x24CC), &St_file_next_tbl, 0x101301);
  }
  if (pSt->Disp_flg & ST_DISP_PAGE_PREV) {
    St_sprt_set(pSt, (SPRT *)(ST_SPR_BUF + 0x24F4), &St_file_prev_tbl, 0x101401);
  }
  if (pSt->Disp_flg & ST_DISP_PAGE_EXIT) {
    pSpr = (SPRT *)ST_SPR_BUF;
    pSpr += 479;
    if (G_CBUF_ID) {
      pSpr++;
    }
    if (pSt->Exit_sel == 0) {
      n = (uchar)(pSt->Num_clut + 7);
    } else {
      n = pSt->Num_clut;
    }
    pSpr->clut = ((uchar)n + 0x1E0) << 6 | 0x13;
    St_sprt_set(pSt, (SPRT *)(ST_SPR_BUF + 0x256C), &St_file_exit_tbl, 0x101501);
  }
}

/* Load page Page of file Book: from bio19/data_aX/etc2/ for the pages listed here, else from filegu.pix. */
void St_file_page_load(ST_WORK *pSt, uchar Book, uchar Page) {
  char *Tbl0[9] = {
    "filegu002.tim", "filegu003.tim", "filegu004.tim", "filegu005.tim", "filegu006.tim",
    "filegu007.tim", "filegu008.tim", "filegu009.tim", "filegu010.tim"
  };
  char *Tbl1[8] = {
    "filegu163.tim", "filegu164.tim", "filegu165.tim", "filegu166.tim", "filegu167.tim",
    "filegu168.tim", "filegu169.tim", "filegu170.tim"
  };
  ulong Ofs;
  ulong Lo0;
  ulong Hi0;
  ulong Lo1;
  ulong Hi1;
  ulong No;
  ulong i;

  No = Page + St_file_page_top[Book];
  Lo0 = 1;
  Hi0 = Lo0 + 9;
  Lo1 = 0xA2;
  Hi1 = Lo1 + 8;
  for (i = 0, Ofs = 0; i < No; i++) {
    Ofs += St_file_page_size[i];
  }
  if (Book == 0 && No >= Lo0 && No <= Hi0) {
    char Path[0x52] = {0};

    strcpy(Path, "bio19/data_aX/etc2/");
    strcat(Path, Tbl0[No - Lo0]);
    Path[0xC] = Lang_get();
    File_load_part(Path, pSt->pBuf, 0, 0x5840);
  } else if (Book == 0x1C && No >= Lo1 && No <= Hi1) {
    char Path[0x52] = {0};

    strcpy(Path, "bio19/data_aX/etc2/");
    strcat(Path, Tbl1[No - Lo1]);
    Path[0xC] = Lang_get();
    File_load_part(Path, pSt->pBuf, 0, 0x5840);
  } else {
    File_load_part("bio19/data_u/etc2/filegu.pix", pSt->pBuf, Ofs, St_file_page_size[No]);
  }
  *(ushort *)&G.Ctpage = Swap16(0xB18);
  if (Tera_tex_load(0x15, pSt->pBuf, 1, G.Cclut << 6) == 0) {
    DPRINTF("k_SprTimFileLoad failed.\n");
  }
  Mapping_tim(pSt->pBuf);
}

/* Set Attr & 0xFF sprites from pTbl at offset Pos[Attr >> 8 & 0xFF], with draw mode Attr >> 16. */
void St_file_spr_set(ST_WORK *pSt, SPRT *pSpr, ST_SPRT_POS2 *pTbl, ulong Attr) {
  uchar Num;
  uchar Pos;
  uchar Abr;
  ulong i;
  ulong Z;
  short x;
  short y;

  Num = Attr;
  Pos = (Attr >> 8) & 0xFF;
  Abr = (Attr >> 16) & 0xFF;
  if (G_CBUF_ID) {
    pSpr++;
  }
  x = pSt->Pos[Pos].X;
  y = pSt->Pos[Pos].Y;
  DPRINTF("", pTbl->Y);
  for (i = 0; i < Num; i++) {
    setXY0(pSpr, pTbl->X + x, pTbl->Y + y);
    if (pSt->F_book == 0x1B) {
      SPRT *pTop;

      pTop = (SPRT *)ST_SPR_BUF;
      pTop += 467;
      if (G_CBUF_ID) {
        pTop++;
      }
      if (pTop == pSpr) {
        pSpr->y0 -= 36;
      }
    }
    Z = Abr;
    pSpr->code = 0xFF;
    if ((pSt->Tpage[G_CBUF_ID][Abr][1] & 0x1F) == 0x17) {
      Tera_sprt_set(5, 5, pSpr, Z, 0, 1.0f, 0x14, pSpr->clut);
    } else {
      Tera_sprt_set(5, 5, pSpr, Z, 0, 1.0f, 0x15, pSpr->clut);
    }
    pSpr += 2;
    pTbl++;
  }
}
