#include "types.h"
#include "st_work.h"
#include "libgte.h"
#include "prim.h"
#include "game_data.h"
#include "moji_work.h"
#include "debug_print.h"
#include "sound.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "gxt.h"
#include "status.h"
#include "st_item.h"
#include "moji.h"
#include "tera.h"
#include "pad_key.h"
#include "item_id.h"

/* Status screen modes 10-12: the item box. */

/* The status primitives, 0x180000 into Free_work_buf. */
#define ST_PRIM_TOP ((ulong *)WORK_TOP - 0x18000)
#define ST_PRIM(ofs) (WORK_TOP - 0x60000 + (ofs))

/* The item list with the box after the 10 carried items. */
typedef struct ST_BOX_LIST {
  ITEM_SLOT Item[10];       /* 0x000 */
  ITEM_SLOT Box[64];        /* 0x028 */
} ST_BOX_LIST;

void St_box_select(ST_WORK *pSt);
void St_box_exchange(ST_WORK *pSt);
void St_box_item_pack(ST_WORK *pSt);
void St_box_slide(ST_WORK *pSt);
void St_box_mess_wait(ST_WORK *pSt);
void St_box_spr_init(ST_WORK *pSt);
void St_box_item_chng(uchar No, uchar Slot);
void St_box_item_tim(uchar Slot, uchar No);
void St_disp_box_icon(ST_WORK *pSt, long No, short Y);
void St_box_list_init(ST_WORK *pSt);
void St_disp_box_list(ST_WORK *pSt);

static ST_SPRT_POS2 St_box_rect_tbl[3] = {
  {96, 72, 8, 136, 216, 80},
  {104, 64, 8, 144, 304, 72},
  {0, 176, 96, 8, 216, 216},
};
static ST_SPRT_POS2 St_box_frame_tbl[5] = {
  {32, 64, 96, 32, 24, 16},
  {32, 96, 88, 32, 112, 16},
  {0, 0, 16, 152, 8, 16},
  {16, 0, 16, 152, 200, 16},
  {32, 0, 96, 64, 216, 16},
};
static ST_SPRT_POS2 St_box_mess_frame_tbl[8] = {
  {0, 184, 8, 8, 8, 168},
  {16, 184, 8, 8, 208, 168},
  {0, 200, 8, 8, 8, 216},
  {16, 200, 8, 8, 208, 216},
  {8, 184, 192, 8, 16, 168},
  {0, 192, 8, 40, 8, 176},
  {16, 192, 8, 40, 208, 176},
  {8, 200, 192, 8, 16, 216},
};
static ST_SPRT_POS2 St_box_mess_bg_tbl[1] = {
  {8, 192, 200, 48, 12, 172},
};
static ST_SPRT_POS2 St_box_item_list_tbl[3] = {
  {0, 72, 80, 120, 224, 66},
  {80, 72, 40, 30, 224, 186},
  {80, 102, 40, 30, 264, 186},
};
static ST_SPRT_POS2 St_box_equip_frame_tbl[1] = {
  {80, 132, 40, 30, 221, 24},
};
static ST_SPRT_POS2 St_box_bar_tbl[3] = {
  {92, 120, 4, 4, 216, 80},
  {92, 124, 4, 76, 216, 84},
  {92, 128, 4, 4, 216, 160},
};
static ST_SPRT_POS2 St_box_plate_tbl[7] = {
  {112, 64, 16, 16, 216, 184},
  {112, 160, 16, 16, 232, 184},
  {112, 160, 16, 16, 280, 184},
  {112, 80, 16, 16, 296, 184},
  {112, 96, 16, 16, 248, 184},
  {112, 112, 16, 16, 264, 184},
  {0, 176, 96, 8, 216, 200},
};
static ST_SPRT_POS2 St_box_plate_fill_tbl[1] = {
  {0, 0, 96, 24, 216, 200},
};
static ST_SPRT_POS2 St_box_item_cursor_tbl[1] = {
  {120, 0, 40, 30, 224, 66},
};
static ST_SPRT_POS2 St_box_exit_btn_tbl[1] = {
  {56, 192, 38, 16, 269, 44},
};
static ST_SPRT_POS2 St_box_top_tile_tbl[1] = {
  {0, 0, 200, 24, 16, 0},
};
static ST_SPRT_POS2 St_box_arrow_u_tbl[1] = {
  {56, 152, 16, 24, 200, 48},
};
static ST_SPRT_POS2 St_box_arrow_d_tbl[1] = {
  {72, 152, 16, 24, 200, 144},
};

void (*St_box_func[5])(ST_WORK *pSt) = {
  St_box_select, St_box_exchange, St_box_item_pack, St_box_slide, St_box_mess_wait,
};

/* VRAM position of each box sprite slot. */
ushort St_box_pic_pos_tbl[8][2] = {
  {0x0, 0x100}, {0x0, 0x120}, {0x0, 0x140}, {0x0, 0x160}, {0x0, 0x180}, {0x0, 0x1A0},
  {0x0, 0x1C0}, {0x0, 0x1E0},
};

ushort St_box_slot_pos_tbl[12][2] = {
  {226, 84}, {266, 84}, {226, 114}, {266, 114}, {226, 144}, {266, 144},
  {226, 174}, {266, 174}, {226, 204}, {266, 204}, {223, 42}, {0, 0},
};

/* Screen position of the item count in each box row. */
ushort St_box_num_pos_tbl[7][2] = {
  {23, 38}, {23, 62}, {23, 86}, {23, 110}, {23, 134}, {23, 158},
  {23, 182},
};

/* Items that cannot be put in the box. */
uchar St_box_ng_item[2] = {0x76};

void St_init_box(ST_WORK *pSt) {
  pSt->Mode++;
  pSt->Sub_rtn = 0;
  pSt->Disp_flg |= ST_DISP_CURSOR;
  pSt->Disp_flg |= ST_DISP_NAME;
  pSt->Blink = 0;
  pSt->Blink_dir = 0;
  pSt->Lr_dir = 0;
}

void St_main_box(ST_WORK *pSt) {
  St_box_func[pSt->Sub_rtn](pSt);
}

void St_exit_box(ST_WORK *pSt) {
  pSt->Mode = 13;
}

/* Step 0: pick an item of the item list. */
void St_box_select(ST_WORK *pSt) {
  uchar Moved;
  ITEM_SLOT *pSlot;
  ulong i;

  if ((G.Key_trg & KEY_STATUS) | (G.Key_trg & KEY_CANCEL)) {
    pSt->Mode++;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    if (pSt->Cursor >= 0) {
      for (i = 0; i < 1; i++) {
        pSlot = &G.pItem->Slot[pSt->Cursor];
        if (pSlot->Id == St_box_ng_item[i]) {
          Mess_set(0, MESA_SRC_SUB, (uchar *)11, 0);
          pSt->Sub_rtn = 4;
          pSt->Disp_flg &= ~ST_DISP_NAME;
          return;
        }
      }
      pSt->Sub_rtn = 1;
      Snd_se_stad(6, 0, 0, 0);
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    if (pSt->Cursor <= -1) {
      pSt->Mode++;
      Snd_se_stad(5, 0, 0, 0);
    }
    return;
  } else {
    Moved = 0;
    if ((G.Padd_rep & PADD_UP) && pSt->Cursor > -1) {
      pSt->Cursor -= 2;
      Moved = 1;
    }
    if ((G.Padd_rep & PADD_DOWN) && pSt->Cursor < G.pItem->Num - 2) {
      pSt->Cursor += 2;
      Moved = 1;
    }
    if ((G.Padd_rep & PADD_LEFT) && (pSt->Cursor & 1)) {
      pSt->Cursor--;
      if (pSt->Cursor >= 0) {
        Moved = 1;
      }
    }
    if ((G.Padd_rep & PADD_RIGHT) && !(pSt->Cursor & 1)) {
      pSt->Cursor++;
      if (pSt->Cursor >= 0) {
        Moved = 1;
      }
    }
    if (Moved == 1) {
      Snd_se_stad(4, 0, 0, 0);
    }
    if (pSt->Cursor >= 0) {
      pSt->Pos[12].X = (pSt->Cursor & 1) * 40;
      pSt->Pos[12].Y = (pSt->Cursor >> 1) * 30;
    }
    if (pSt->Cursor <= -1) {
      pSt->Pos[12].X = 0;
      pSt->Pos[12].Y = 0;
    }
  }
}

void St_box_exchange(ST_WORK *pSt) {
  ITEM_SLOT *pSlot;
  ITEM_SLOT *pBox;
  char n;
  uchar *pName;
  uchar Stack;
  uchar Mode;
  char k;
  char i;
  ST_RECT Rect;
  ITEM_SLOT Tmp;
  GAME_WORK *pG;

  pG = &G;
  if (G.Key_trg & KEY_CANCEL) {
    pSt->Sub_rtn = 0;
    pSt->Blink = 0;
    pSt->Blink_dir = 0;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    n = pSt->Cursor;
    pSlot = &G.pItem->Slot[n];
    if (pSlot->Id == 0) {
      n = Search_item_id(0, 0);
    }
    if (pG->pItem->Equip_no == n) {
      pG->pItem->Equip_id = 0;
      pG->pItem->Equip_no = 0xFF;
      St_item_tim_copy(10, 11);
    }
    pName = &Item_data_tbl[pSlot->Id * 4];
    switch (pName[0]) {
    case ITEM_TYPE_AMMO:
    case ITEM_TYPE_KEY:
    case ITEM_TYPE_TOOL:
      Stack = 1;
      break;
    default:
      Stack = 0;
      break;
    }
    pSlot = &G.pItem->Slot[n];
    pBox = &((ST_BOX_LIST *)G.pItem)->Box[pSt->Ibox_sel];
    Mode = 0;
    if (pSlot->Id == pBox->Id && Stack == 1 && pName[1] >= pSlot->Num + pBox->Num) {
      Mode = 1;
    }
    if (pSlot->Id == ITEM_FIRST_AID_SPRAY && pBox->Id == ITEM_FIRST_AID_BOX && pSlot->Num + pBox->Num <= 3) {
      Mode = 2;
    }
    if (pSlot->Id == ITEM_FIRST_AID_BOX && pBox->Id == ITEM_FIRST_AID_SPRAY && pSlot->Num + pBox->Num <= 3) {
      Mode = 3;
    }
    switch (Mode) {
    case 0:
      St_box_item_chng(n, pSt->Ibox_sel % 8);
      Tmp.Id = pBox->Id;
      Tmp.Num = pBox->Num;
      Tmp.Attr = pBox->Attr;
      pBox->Id = pSlot->Id;
      pBox->Num = pSlot->Num;
      pBox->Attr = pSlot->Attr;
      pSlot->Id = Tmp.Id;
      pSlot->Num = Tmp.Num;
      pSlot->Attr = Tmp.Attr;
      break;
    case 1:
      pSlot->Num += pBox->Num;
      St_box_item_tim(pSt->Ibox_sel % 8, 11);
      pBox->Id = 0;
      pBox->Num = 0;
      pBox->Attr = 0;
      break;
    case 2:
      pSlot->Id = pBox->Id;
      pSlot->Num += pBox->Num;
      pSlot->Attr = pBox->Attr;
      St_box_item_chng(n, pSt->Ibox_sel % 8);
      St_box_item_tim(pSt->Ibox_sel % 8, 11);
      pBox->Id = 0;
      pBox->Num = 0;
      pBox->Attr = 0;
      break;
    case 3:
      pSlot->Num += pBox->Num;
      St_box_item_tim(pSt->Ibox_sel % 8, 11);
      pBox->Id = 0;
      pBox->Num = 0;
      pBox->Attr = 0;
      break;
    }
    if (pSlot->Id) {
      pSt->Sub_rtn = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    } else if (pBox->Id) {
      pSt->Sub_rtn = 2;
      pSt->Sub_rtn2 = n;
      pSt->Cnt = 2;
    } else {
      pSt->Sub_rtn = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    Snd_se_stad(6, 0, 0, 0);
  } else {
    pSt->Disp_flg &= ~ST_DISP_BOX_UP;
    pSt->Disp_flg &= ~ST_DISP_BOX_DOWN;
    if (G.Padd & PADD_UP) {
      pSt->Ibox_sel--;
      if (pSt->Ibox_sel < 0) {
        pSt->Ibox_sel = 0x3F;
      }
      k = pSt->Ibox_sel - 2;
      if (k < 0) {
        k += 0x40;
      }
      Snd_se_stad(0x215, 0, 0, 0);
      pSt->Disp_flg |= ST_DISP_BOX_UP;
      pSt->Slide_dir = 0;
      pSt->Slide = -0x14;
      pSt->Sub_rtn = 3;
    }
    if (G.Padd & PADD_DOWN) {
      pSt->Ibox_sel++;
      if (pSt->Ibox_sel >= 0x40) {
        pSt->Ibox_sel = 0;
      }
      k = pSt->Ibox_sel + 2;
      if (k >= 0x40) {
        k -= 0x40;
      }
      Snd_se_stad(0x215, 0, 0, 0);
      pSt->Disp_flg |= ST_DISP_BOX_DOWN;
      pSt->Slide_dir = 1;
      pSt->Slide = 0x14;
      pSt->Sub_rtn = 3;
    }
    if ((G.Padd & PADD_UP) || (G.Padd & PADD_DOWN)) {
      pSlot = &((ST_BOX_LIST *)G.pItem)->Box[k];
      St_box_sld_set(k, pSlot->Id, (long)ST_PRIM(0x5EEC), ST_PRIM(0x59EC));
      DrawSync(0);
    }
    if (pSt->Sub_rtn == 3) {
      return;
    }
    if (!(G.Padd & PADD_L) && !(G.Padd & PADD_R)) {
      pSt->Lr_dir = 0;
    } else if ((G.Padd & PADD_L) && (G.Padd & PADD_R)) {
      if (G.Padd_trg & PADD_L) {
        pSt->Lr_dir = 1;
      }
      if (G.Padd_trg & PADD_R) {
        pSt->Lr_dir = 2;
      }
    } else {
      if (G.Padd & PADD_L) {
        pSt->Lr_dir = 1;
      }
      if (G.Padd & PADD_R) {
        pSt->Lr_dir = 2;
      }
    }
    if ((G.Padd_rep & PADD_L) && pSt->Lr_dir == 1) {
      pSt->Ibox_sel -= 5;
      if (pSt->Ibox_sel < 0) {
        pSt->Ibox_sel += 0x40;
      }
      Snd_se_stad(0x215, 0, 0, 0);
      pSt->Disp_flg |= ST_DISP_BOX_UP;
    } else if ((G.Padd_rep & PADD_R) && pSt->Lr_dir == 2) {
      pSt->Ibox_sel += 5;
      if (pSt->Ibox_sel >= 0x40) {
        pSt->Ibox_sel -= 0x40;
      }
      Snd_se_stad(0x215, 0, 0, 0);
      pSt->Disp_flg |= ST_DISP_BOX_DOWN;
      pSt->Lr_dir = 2;
    }
    if ((G.Padd_rep & PADD_L) || (G.Padd_rep & PADD_R)) {
      Rect.W = 0x14;
      Rect.H = 0x1E;
      k = pSt->Ibox_sel - 2;
      if (k < 0) {
        k += 0x40;
      }
      for (i = 0; i < 5; i++, pSlot++) {
        pSlot = &((ST_BOX_LIST *)G.pItem)->Box[k];
        St_box_sld_set(k, pSlot->Id, (long)ST_PRIM(0x5EEC), ST_PRIM(0x59EC));
        DrawSync(0);
        k++;
        if ((char)k >= 0x40) {
          k = 0;
        }
      }
    }
  }
}

void St_box_item_pack(ST_WORK *pSt) {
  uchar n;

  if (pSt->Cnt == 0) {
    n = pSt->Sub_rtn2;
    if (pSt->Sub_rtn2 >= G.pItem->Num - 1) {
      pSt->Sub_rtn = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
      return;
    }
    G.pItem->Slot[n].Id = G.pItem->Slot[n + 1].Id;
    G.pItem->Slot[n].Num = G.pItem->Slot[n + 1].Num;
    G.pItem->Slot[n].Attr = G.pItem->Slot[n + 1].Attr;
    G.pItem->Slot[n + 1].Id = 0;
    G.pItem->Slot[n + 1].Num = 0;
    G.pItem->Slot[n + 1].Attr = 0;
    St_item_chng(n, (uchar)(n + 1));
    if (G.pItem->Equip_no == n + 1) {
      G.pItem->Equip_no--;
      G.pItem->Equip_id = G.pItem->Slot[G.pItem->Equip_no].Id;
    }
    if (pSt->Cursor == n + 1) {
      pSt->Cursor--;
      pSt->Pos[12].X = (pSt->Cursor & 1) * 40;
      pSt->Pos[12].Y = (pSt->Cursor >> 1) * 30;
    }
    pSt->Sub_rtn2++;
    if (G.pItem->Slot[n + 2].Id == 0) {
      pSt->Sub_rtn = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    pSt->Cnt = 2;
  }
  pSt->Cnt--;
}

/* Step 3: slide the box in or out by 4 a frame. */
void St_box_slide(ST_WORK *pSt) {
  if (pSt->Slide_dir == 0) {
    if (pSt->Slide >= -4) {
      pSt->Sub_rtn = 1;
    }
    pSt->Slide += 4;
  } else {
    if (pSt->Slide <= 4) {
      pSt->Sub_rtn = 1;
    }
    pSt->Slide -= 4;
  }
}

/* Step 4: wait for the message to close. */
void St_box_mess_wait(ST_WORK *pSt) {
  if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
    pSt->Sub_rtn = 0;
    pSt->Blink = 0;
    pSt->Blink_dir = 0;
    Snd_se_stad(5, 0, 0, 0);
    pSt->Disp_flg |= ST_DISP_NAME;
  }
}

void St_box_spr_init(ST_WORK *pSt) {
  ulong i;
  uchar tp;
  uchar c;

  for (i = 0; i < 8; i++) {
    tp = 0x1B;
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
  }
  for (i = 8; i < 16; i++) {
    tp = 0x1A;
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
  }
  for (i = 16; i < 24; i++) {
    tp = 0x1A;
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[0][i], 0, 0, GetTPage(0, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[1][i], 0, 0, GetTPage(0, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
  }
  for (i = 24; i < 32; i++) {
    tp = 6;
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
  }
  for (i = 32; i < 40; i++) {
    tp = 0x17;
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[0][i], 0, 0, GetTPage(0, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)&pSt->Dm[1][i], 0, 0, GetTPage(0, 0, (tp & 0xF) << 6, (tp & 0x10) << 4));
  }
  c = pSt->Frame_clut;
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0x9EC), (ST_SPRT_POS2 *)St_box_rect_tbl, c << 8 | 3);
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xBCC), (ST_SPRT_POS2 *)St_box_plate_tbl, c << 8 | 7);
  St_init_tile(pSt, (struct ST_SPRT *)ST_PRIM(0x1E64), (struct ST_SPRT_POS *)St_box_plate_fill_tbl, 1);
  c = pSt->Item_clut;
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xB2C), (ST_SPRT_POS2 *)St_box_item_list_tbl, c << 8 | 3);
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xBA4), (ST_SPRT_POS2 *)St_box_equip_frame_tbl, c << 8 | 1);
  c = pSt->Num_clut + 3;
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xCE4), (ST_SPRT_POS2 *)St_box_item_cursor_tbl, c << 8 | 1 | 0x10000);
  c = pSt->Box_clut;
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xD0C), (ST_SPRT_POS2 *)St_box_exit_btn_tbl, c << 8 | 1);
  c = pSt->Box_clut;
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0xA64), (ST_SPRT_POS2 *)St_box_frame_tbl, c << 8 | 5);
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0x1A54), (ST_SPRT_POS2 *)St_box_arrow_u_tbl, c << 8 | 1);
  St_init_sprt(pSt, (SPRT *)ST_PRIM(0x1A7C), (ST_SPRT_POS2 *)St_box_arrow_d_tbl, c << 8 | 1);
  c = pSt->Frame_clut;
  St_init_ft4(pSt, (POLY_FT4 *)ST_PRIM(0x1AA4), (ST_SPRT_POS2 *)St_box_mess_frame_tbl, c << 8 | 8 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_PRIM(0x1D24), (ST_SPRT_POS2 *)St_box_mess_bg_tbl, c << 8 | 1 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_PRIM(0x1D74), (ST_SPRT_POS2 *)St_box_bar_tbl, c << 8 | 3 | 0x4000000);
  St_init_tile(pSt, (struct ST_SPRT *)ST_PRIM(0x2134), (struct ST_SPRT_POS *)St_box_top_tile_tbl, 1);
  St_box_list_init(pSt);
}

void St_disp_box(ST_WORK *pSt) {
  ulong i;
  GAME_WORK *pG;
  ITEM_SLOT *pSlot;
  SPRT *pP;
  ulong k;
  char n;
  short x;
  short y;
  uchar a;
  uchar b;
  short nx;
  uchar *pName;

  pG = &G;
  k = 8;
  pP = (SPRT *)ST_PRIM(0xCE4);
  if (G.Cbuf_id) {
    pP++;
  }
  if (pSt->Sub_rtn == 0) {
    setRGB0(pP, pSt->Blink + 0x40, pSt->Blink + 0x40, pSt->Blink + 0x40);
  } else {
    setRGB0(pP, 128, 128, 128);
    setRGB0(&pP[1], 128, 128, 128);
  }
  for (i = 0; i < 8; i++) {
  }
  pP = (SPRT *)ST_PRIM(0xD34);
  if (G.Cbuf_id) {
    pP++;
  }
  for (i = 0; i < G.Item_list[0][0x12A]; i++) {
    pSlot = pSlot = &pG->pItem->Slot[i];
    a = pSlot->Attr & 3;
    b = pSt->Num_clut + ((pSlot->Attr & 0xC) >> 2) + 2;
    x = St_box_slot_pos_tbl[i][0];
    y = St_box_slot_pos_tbl[i][1];
    pP = St_num_set(pP, pSlot->Num, (ushort)x | (ushort)y << 16, b | a << 8 | (uchar)(k * 2 + 2) << 16);
  }
  i = pG->pItem->Equip_no;
  if (i != 0xFF) {
    pSlot = pSlot = &pG->pItem->Slot[i];
    a = pSlot->Attr & 3;
    b = pSt->Num_clut + ((pSlot->Attr & 0xC) >> 2) + 2;
    x = St_box_slot_pos_tbl[10][0];
    y = St_box_slot_pos_tbl[10][1];
    pP = St_num_set(pP, pSlot->Num, (ushort)x | (ushort)y << 16, b | a << 8 | (uchar)(k * 2 + 2) << 16);
  }
  pSlot = &G.pItem->Slot[pSt->Cursor];
  pName = &Item_data_tbl[pSlot->Id * 4];
  St_sprt_set(pSt, (SPRT *)ST_PRIM(0x9EC), (ST_SPRT_POS2 *)St_box_rect_tbl, 0x31003);
  St_sprt_set(pSt, (SPRT *)ST_PRIM(0xB2C), (ST_SPRT_POS2 *)St_box_item_list_tbl, (uchar)(k + 2) << 16 | 0x1003);
  St_sprt_set(pSt, (SPRT *)ST_PRIM(0xBA4), (ST_SPRT_POS2 *)St_box_equip_frame_tbl, (uchar)(k + 2) << 16 | 0x1001);
  St_ft4_set(pSt, (POLY_FT4 *)ST_PRIM(0x1D74), (ST_SPRT_POS2 *)St_box_bar_tbl, 0x71003);
  St_sprt_set(pSt, (SPRT *)ST_PRIM(0xA64), (ST_SPRT_POS2 *)St_box_frame_tbl, (uchar)(k * 3 + 3) << 16 | 0x1005);
  St_tile_set(pSt, (TILE *)ST_PRIM(0x2134), (ST_SPRT_POS2 *)St_box_top_tile_tbl, 0x41001);
  if (pSt->Disp_flg & ST_DISP_BOX_UP) {
    St_sprt_set(pSt, (SPRT *)ST_PRIM(0x1A54), (ST_SPRT_POS2 *)St_box_arrow_u_tbl, (uchar)(k * 3 + 2) << 16 | 0x1001);
  }
  if (pSt->Disp_flg & ST_DISP_BOX_DOWN) {
    St_sprt_set(pSt, (SPRT *)ST_PRIM(0x1A7C), (ST_SPRT_POS2 *)St_box_arrow_d_tbl, (uchar)(k * 3 + 2) << 16 | 0x1001);
  }
  if (G.pItem->Num == 8) {
    St_sprt_set(pSt, (SPRT *)ST_PRIM(0xBCC), (ST_SPRT_POS2 *)St_box_plate_tbl, 0x11007);
    St_tile_set(pSt, (TILE *)ST_PRIM(0x1E64), (ST_SPRT_POS2 *)St_box_plate_fill_tbl, 0x11001);
  }
  if (pSt->Disp_flg & ST_DISP_CURSOR) {
    switch (pSt->Cursor) {
    case -2:
    case -1:
      St_sprt_set(pSt, (SPRT *)ST_PRIM(0xD0C), (ST_SPRT_POS2 *)St_box_exit_btn_tbl, (uchar)(k * 3 + 1) << 16 | 0xC01);
      break;
    default:
      St_sprt_set(pSt, (SPRT *)ST_PRIM(0xCE4), (ST_SPRT_POS2 *)St_box_item_cursor_tbl, (uchar)(k * 2 + 1) << 16 | 0xC01);
      break;
    }
  }
  St_ft4_set(pSt, (POLY_FT4 *)ST_PRIM(0x1AA4), (ST_SPRT_POS2 *)St_box_mess_frame_tbl, 0x41008);
  St_ft4_set(pSt, (POLY_FT4 *)ST_PRIM(0x1D24), (ST_SPRT_POS2 *)St_box_mess_bg_tbl, 0x41001);
  if ((pSt->Disp_flg & ST_DISP_NAME) && pSt->Cursor >= 0) {
    pSlot = &G.pItem->Slot[pSt->Cursor];
    pName = &Item_data_tbl[pSlot->Id * 4];
    Name_disp(14, 173, 0x501, pSlot->Id);
  }
  nx = 20;
  St_disp_box_icon(pSt, *(uchar *)&pSt->Ibox_sel, pSt->Slide);
  n = pSt->Ibox_sel - 3;
  if (n < 0) {
    n += 0x40;
  }
  for (i = 0; i < 7; i++) {
    pSlot = &((ST_BOX_LIST *)G.pItem)->Box[n];
    if (pSlot->Id == 0) {
      Name_disp(nx, 29 + pSt->Slide + i * 24, 0x535, ITEM_NO_ITEM);
    } else {
      Name_disp(nx, 29 + pSt->Slide + i * 24, 0x505, pSlot->Id);
      a = pSlot->Attr & 3;
      b = pSt->Num_clut + ((pSlot->Attr & 0xC) >> 2) + 2;
      x = St_box_num_pos_tbl[i][0] + 143;
      y = pSt->Slide + St_box_num_pos_tbl[i][1];
      pP = St_num_set(pP, pSlot->Num, (ushort)x | (ushort)y << 16, b | a << 8 | (uchar)(k * 2 + 5) << 16);
    }
    n++;
    if (n >= 0x40) {
      n = 0;
    }
  }
  St_disp_box_list(pSt);
}

void St_box_item_chng(uchar No, uchar Slot) {
  ST_WORK *pSt;
  ST_RECT Rect;
  ST_RECT Rect2;

  pSt = &St;
  DPRINTF("Item box chng\n");
  Rect.X = St_item_pic_pos_tbl[No][0];
  Rect.Y = St_item_pic_pos_tbl[No][1];
  Rect.W = 0x14;
  Rect.H = 0x1E;
  Gxt_vram_copy2((GXT_RECT *)&Rect, 0, 0);
  DrawSync(0);
  DPRINTF("store : %d %d\n", Rect.X, Rect.Y);
  Rect.X = St_box_pic_pos_tbl[Slot][0];
  Rect.Y = St_box_pic_pos_tbl[Slot][1];
  DPRINTF("Move %d %d -> %d %d\n", Rect.X, Rect.Y, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
  DrawSync(0);
  Rect.X = St_box_pic_pos_tbl[Slot][0];
  Rect.Y = St_box_pic_pos_tbl[Slot][1];
  Rect2.X = 0;
  Rect2.Y = 0;
  Rect2.W = 0x14;
  Rect2.H = 0x1E;
  DPRINTF("load : %d %d\n", Rect.X, Rect.Y);
  Gxt_vram_copy2((GXT_RECT *)&Rect2, Rect.X, Rect.Y);
  DrawSync(0);
}

/* Copy the item tim of item No to box sprite slot Slot. */
void St_box_item_tim(uchar Slot, uchar No) {
  ST_RECT Rect;

  Rect.X = St_item_pic_pos_tbl[No][0];
  Rect.Y = St_item_pic_pos_tbl[No][1];
  Rect.W = 0x14;
  Rect.H = 0x1E;
  St_box_pic_pos_tbl[Slot];
  St_box_pic_pos_tbl[Slot];
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_box_pic_pos_tbl[Slot][0], St_box_pic_pos_tbl[Slot][1]);
  DrawSync(0);
}

void St_disp_box_icon(ST_WORK *pSt, long No, short Y) {
  POLY_FT4 *pP;
  ulong i;
  short x;
  short y;
  uchar a;
  short w;
  short h;
  ushort tp;
  uchar cnt;
  uchar clut;
  long z;

  pP = (POLY_FT4 *)ST_PRIM_TOP;
  pP = (POLY_FT4 *)((uchar *)pP + 0x1EB4);
  clut = pSt->Item_clut;
  cnt = 7;
  tp = 0x10;
  a = 5;
  x = 165;
  y = Y + 25;
  w = 0x1D;
  h = 0x16;
  No -= 3;
  if ((char)No < 0) {
    No += 0x40;
  }
  No = (char)((char)No % 8);
  if (G.Cbuf_id) {
    pP++;
  }
  for (i = 0; i < cnt; i++) {
    memset(pP, 0, sizeof(POLY_FT4));
    setRGB0(pP, 128, 128, 128);
    pP->u0 = 0;
    pP->v0 = No << 5;
    pP->u1 = 40;
    pP->v1 = No << 5;
    pP->u2 = 0;
    pP->v2 = (No << 5) + 0x1E;
    pP->u3 = 40;
    pP->v3 = (No << 5) + 0x1E;
    pP->tpage = GetTPage(1, 0, (tp & 0xF) << 6, (tp & 0x10) << 4);
    pP->clut = (clut + 0x1E0) << 6;
    pP->x0 = x;
    pP->y0 = y + i * 0x18;
    pP->x1 = x + w;
    pP->y1 = y + i * 0x18;
    pP->x2 = x;
    pP->y2 = y + h + i * 0x18;
    pP->x3 = x + w;
    pP->y3 = y + h + i * 0x18;
    z = a / 8 + (0x23 - (a % 8) * 5);
    pP->tpage += 0x20;
    Tera_ft4_abr_set(5, (short)(0x41 - z), pP, 10.0f, pP->clut);
    pP += 2;
    No++;
    if ((char)No >= 8) {
      No = 0;
    }
  }
}

void St_box_list_init(ST_WORK *pSt) {
  SPRT *pS;
  LINE_F2 *pL2;
  LINE_F2 *pL;
  ulong i;
  ulong j;

  pL = (LINE_F2 *)ST_PRIM_TOP;
  pL = (LINE_F2 *)((uchar *)pL + 0x2BA4);
  for (i = 0; i < 2; i++) {
    memset(pL, 0, sizeof(LINE_F2));
    pL->code |= 2;
    setRGB0(pL, 32, 32, 64);
    SetSemiTrans(pL, 1);
    setXY0(pL, 16, 48);
    pL->x1 = 184;
    pL->y1 = 48;
    pL++;
  }
  for (i = 0; i < 2; i++) {
    memset(pL, 0, sizeof(LINE_F2));
    pL->code |= 2;
    setRGB0(pL, 32, 32, 64);
    SetSemiTrans(pL, 1);
    setXY0(pL, 16, 120);
    pL->x1 = 184;
    pL->y1 = 48;
    pL++;
  }
  pL2 = (LINE_F2 *)ST_PRIM_TOP;
  pL2 = (LINE_F2 *)((uchar *)pL2 + 0x2BE4);
  for (i = 0; i < 2; i++) {
    memset(pL2, 0, sizeof(LINE_F2));
    pL2->code |= 2;
    SetSemiTrans(pL2, 1);
    setXY0(pL2, 16, 95);
    pL2->x1 = 200;
    pL2->y1 = 95;
    pL2++;
  }
  for (i = 0; i < 2; i++) {
    memset(pL2, 0, sizeof(LINE_F2));
    pL2->code |= 2;
    SetSemiTrans(pL2, 1);
    setXY0(pL2, 16, 120);
    pL2->x1 = 200;
    pL2->y1 = 120;
    pL2++;
  }
  pL2 = (LINE_F2 *)ST_PRIM_TOP;
  pL2 = (LINE_F2 *)((uchar *)pL2 + 0x2C24);
  for (i = 0; i < 2; i++) {
    memset(pL2, 0, sizeof(LINE_F2));
    pL2->code |= 2;
    SetSemiTrans(pL2, 1);
    setRGB0(pL2, 128, 32, 32);
    pL2++;
  }
  pS = (SPRT *)ST_PRIM_TOP;
  pS = (SPRT *)((uchar *)pS + 0x2B54);
  for (j = 0; j < 2; j++) {
    for (i = 0; i < 2; i++) {
      memset(pS, 0, sizeof(SPRT));
      pS->code |= 2;
      setRGB0(pS, 128, 128, 128);
      pS->clut = (pSt->Box_clut + 0x1E0) << 6;
      SetSemiTrans(pS, 1);
      setXY0(pS, 200, 1);
      setUV0(pS, 32, 136);
      setWH(pS, 16, 5);
      pS++;
    }
  }
  pS = (SPRT *)ST_PRIM_TOP;
  pS = (SPRT *)((uchar *)pS + 0x2154);
  for (j = 0; j < 0x40; j++) {
    for (i = 0; i < 2; i++) {
      memset(pS, 0, sizeof(SPRT));
      setRGB0(pS, 128, 128, 128);
      setXY0(pS, 204, j + 76);
      setWH(pS, 8, 1);
      pS->clut = (pSt->Box_clut + 0x1E0) << 6;
      pS++;
    }
  }
}

#define ST_BOX_Z(n) ((n) / 8 + (0x23 - (n) % 8 * 5))

void St_disp_box_list(ST_WORK *pSt) {
  long Tera_fill_set(long Key, long Sub, float x, float y, float z, long w, long h, long d, float s, long r, long g, long b, long a);
  long Tera_sprt_abr_set(long Key, short Sub, SPRT *pS, short Tpage, float z, long Clut);
  TILE *pT;
  LINE_F2 *pL;
  SPRT *pS;
  ITEM_SLOT *pSlot;
  uchar *pAttr;
  uchar a;
  uchar i;
  uchar z;
  char Row;
  uchar Alpha;
  short y;
  LINE_G2 l;
  LINE_G2 l2;

  a = 4;
  pT = (TILE *)ST_PRIM_TOP;
  pT = (TILE *)((uchar *)pT + 0x2BA4);
  if (G.Cbuf_id) {
    pT++;
  }
  for (i = 0; i < 2; i++) {
    Alpha = 0xFF;
    if (pT->code & 2) {
      Alpha = 0x80;
      if ((pT->tag & 0xF) == 2) {
        if (pT->r0 == 0xFF) {
          Alpha = 0xFF;
          pT->r0 = pT->g0 = pT->b0 = 0;
        } else {
          Alpha = pT->r0;
          pT->r0 = pT->g0 = pT->b0 = 0;
        }
      }
    }
    Tera_fill_set(5, (short)(a + 5), (float)(pT->w + pT->x0 * 2), (float)(pT->h + pT->y0 * 2), 10.0f,
                  (short)(pT->w * 2), (short)(pT->h * 2), 0, 1.0f, pT->r0, pT->g0, pT->b0, Alpha);
    pT += 2;
  }
  a = 4;
  pL = (LINE_F2 *)ST_PRIM_TOP;
  pL = (LINE_F2 *)((uchar *)pL + 0x2BE4);
  if (G.Cbuf_id) {
    pL++;
  }
  for (i = 0; i < 2; i++) {
    if (pSt->Sub_rtn != 0 && pSt->Sub_rtn != 4) {
      setRGB0(pL, pSt->Blink + 0x50, pSt->Blink + 0x40, pSt->Blink & 0x1F);
    } else {
      setRGB0(pL, 48, 32, 8);
    }
    memset(&l, 0, sizeof(l));
    l.x0 = pL->x0 * 2;
    l.y0 = pL->y0 * 2;
    l.x1 = pL->x1 * 2;
    l.y1 = pL->y1 * 2;
    l.r0 = l.r1 = pL->r0;
    l.g0 = l.g1 = pL->g0;
    l.b0 = l.b1 = pL->b0;
    l.code = l.p1 = 0x80;
    Tera_line_set(&l, 0, 10.0f);
    pL += 2;
  }
  if (pSt->Ibox_sel > 0x1C && pSt->Ibox_sel < 0x23) {
    a = 0x64;
    pL = (LINE_F2 *)ST_PRIM_TOP;
    pL = (LINE_F2 *)((uchar *)pL + 0x2C24);
    if (G.Cbuf_id) {
      pL++;
    }
    y = pSt->Slide + 96 + (32 - pSt->Ibox_sel) * 24;
    setXY0(pL, 16, y);
    pL->x1 = 200;
    pL->y1 = y;
    memset(&l2, 0, sizeof(l2));
    l2.x0 = pL->x0 * 2;
    l2.y0 = pL->y0 * 2;
    l2.x1 = pL->x1 * 2;
    l2.y1 = pL->y1 * 2;
    l2.r0 = l2.r1 = pL->r0;
    l2.g0 = l2.g1 = pL->g0;
    l2.b0 = l2.b1 = pL->b0;
    l2.code = l2.p1 = 0x80;
    Tera_line_set(&l2, (ushort)(a + 5), 10.0f);
  }
  a = 1;
  pS = (SPRT *)ST_PRIM_TOP;
  pS = (SPRT *)((uchar *)pS + 0x2B54);
  if (G.Cbuf_id) {
    pS++;
  }
  Row = pSt->Ibox_sel - 2;
  if (Row >= 0x3E) {
    Row -= 0x40;
  }
  pS->y0 = Row + 0x4C;
  z = ST_BOX_Z(0x1A);
  Tera_sprt_abr_set(5, 0x41 - z, pS, pSt->Dm[G.Cbuf_id][0x1A][1] + 0x20, 10.0f, pS->clut);
  pS += 2;
  a = 2;
  pS = (SPRT *)ST_PRIM_TOP;
  pS = (SPRT *)((uchar *)pS + 0x2154);
  if (G.Cbuf_id) {
    pS++;
  }
  for (i = 0; i < 0x40; i++) {
    pSlot = &((ST_BOX_LIST *)G.pItem)->Box[i];
    if (pSlot->Id != 0) {
      pAttr = &Item_data_tbl[pSlot->Id * 4];
      switch (pAttr[0]) {
      case ITEM_TYPE_WEAPON:
      case ITEM_TYPE_AMMO:
        setUV0(pS, 32, 129);
        z = ST_BOX_Z(a + 0x18);
        Tera_sprt_abr_set(5, 0x41 - z, pS, pSt->Dm[G.Cbuf_id][a + 0x18][1] + 0x20, 10.0f,
                    pS->clut);
        break;
      case ITEM_TYPE_HEAL:
        setUV0(pS, 32, 130);
        z = ST_BOX_Z(a + 0x18);
        Tera_sprt_abr_set(5, 0x41 - z, pS, pSt->Dm[G.Cbuf_id][a + 0x18][1] + 0x20, 10.0f,
                    pS->clut);
        break;
      default:
        setUV0(pS, 32, 131);
        z = ST_BOX_Z(a + 0x18);
        Tera_sprt_abr_set(5, 0x41 - z, pS, pSt->Dm[G.Cbuf_id][a + 0x18][1] + 0x20, 10.0f,
                    pS->clut);
        break;
      }
    }
    pS += 2;
  }
}
