#ifndef ST_WORK_H
#define ST_WORK_H

#include "types.h"
#include "prim.h"
#include "game_work.h"

/* Status screen work (St) and the item list G.pItem points to. */

/* A screen rectangle of the status screens. */
typedef struct ST_RECT {
  short X;                  /* 0x0 */
  short Y;                  /* 0x2 */
  short W;                  /* 0x4 */
  short H;                  /* 0x6 */
} ST_RECT;

/* One item slot of the item list. */
typedef struct ITEM_SLOT {
  uchar Id;                 /* 0x0 */
  uchar Num;                /* 0x1 */
  ushort Attr;              /* 0x2: low two bits 3 = infinite */
} ITEM_SLOT;

/* The item list (G.pItem). */
typedef struct ITEM_LIST {
  ITEM_SLOT Slot[74];       /* 0x000 */
  uchar Equip_no;           /* 0x128 */
  uchar Equip_id;           /* 0x129: the id of the equipped item */
  uchar Num;                /* 0x12A: how many slots the inventory has */
  uchar pad12B;
  ushort Mix_cnt[10];       /* 0x12C: Reloading Tool mixes made, per St_mix_kind_tbl kind */
} ITEM_LIST;

/* A sprite group offset of the status screens. */
typedef struct ST_POS {
  short X;                  /* 0x0 */
  short Y;                  /* 0x2 */
} ST_POS;

/* A sprite of the status screens, 0xC bytes: the texture rectangle, then the screen position. */
typedef struct ST_SPRT_POS2 {
  ushort U;                 /* 0x0 */
  ushort V;                 /* 0x2 */
  ushort W;                 /* 0x4 */
  ushort H;                 /* 0x6 */
  ushort X;                 /* 0x8 */
  ushort Y;                 /* 0xA */
} ST_SPRT_POS2;

struct ST_ITEM_TBL;

/* The status screen work, 0x448 bytes, shared by the item, map, file and box screens. */
typedef struct ST_WORK {
  uchar pad0[4];
  uchar St_type;            /* 0x04: which screen the status opens on */
  uchar pad5;
  uchar Cut_chg_flg;        /* 0x06: a cut change kept the background (sce1.c, sce_at.c) */
  uchar pad7;
  uchar *pBuf;              /* 0x08: file load buffer */
  uchar padC[4];
  uchar Mode;               /* 0x10: index into St_mode_func */
  uchar Sub_rtn;            /* 0x11: index into the screen's function table */
  uchar Sub_rtn2;           /* 0x12: step of a command; the box's scroll target slot */
  uchar Cnt;                /* 0x13: frame count of a slide or zoom */
  ulong Flg;                /* 0x14 */
  ulong Disp_flg;           /* 0x18 */
  char Cursor;              /* 0x1C: item list slot, -1 and below = none */
  char Cursor_old;          /* 0x1D */
  char Mcursol1;            /* 0x1E: item command menu cursor */
  char Ibox_sel;            /* 0x1F: selected box slot (0-0x3F), the middle row */
  char F_sel_book;          /* 0x20: file list cursor (0-29) */
  uchar pad21;
  short Blink;              /* 0x22 */
  short Blink_dir;          /* 0x24 */
  uchar pad26;
  uchar Loop;               /* 0x27: the status loop runs while set */
  uchar Equip_item_id_old;  /* 0x28: the equipped item id on entry */
  uchar unk29;              /* 0x29: PL->Id on entry */
  ushort unk2A;             /* 0x2A: Attr of the selected slot */
  uchar pad2C[2];
  uchar Box_flg;            /* 0x2E: the item box was opened from the item screen */
  uchar Box_equip_no;       /* 0x2F: G.pItem->Equip_no when the box was opened */
  uchar Box_equip_id;       /* 0x30: G.pItem->Equip_id when the box was opened */
  uchar pad31;
  short Scroll;             /* 0x32: condition line scroll */
  uchar Condition;          /* 0x34 */
  uchar Add_life;           /* 0x35: life a heal item adds */
  uchar Cure_flg;           /* 0x36: the heal item also cures (clears Status_flg 0x200) */
  uchar pad37[0x3A - 0x37];
  uchar Com_tex_step;       /* 0x3A */
  uchar Com_slide_step;     /* 0x3B */
  char Com_tex_cnt;         /* 0x3C */
  char Com_slide_cnt;       /* 0x3D */
  uchar Com_closed;         /* 0x3E */
  uchar pad3F[0x42 - 0x3F];
  ITEM_SLOT Slot;           /* 0x42 */
  uchar pad46[0x48 - 0x46];
  ITEM_SLOT *pSlot0;        /* 0x48: the two slots being combined */
  ITEM_SLOT *pSlot1;        /* 0x4C */
  uchar *pTbl0;             /* 0x50: Item_data_tbl entries of pSlot0 and pSlot1 */
  uchar *pTbl1;             /* 0x54 */
  uchar *pMix;              /* 0x58: the combine table entry */
  char *pNo;                /* 0x5C: Cursor or Cursor_old */
  char *pNo_old;            /* 0x60 */
  uchar Mix_type;           /* 0x64: combine result case */
  uchar Mix_num;            /* 0x65: combined item count */
  short Add_cp_x;           /* 0x66: cursor step of the combine slide */
  short Add_cp_y;           /* 0x68 */
  uchar Mix_kind;           /* 0x6A */
  uchar pad6B[0x6E - 0x6B];
  char Same_id_work_no;     /* 0x6E: slot the picked-up item goes to */
  char Pix_w;               /* 0x6F: half size of the item picture */
  char Pix_h;               /* 0x70 */
  char Pix_dx;              /* 0x71: picture step toward its slot */
  char Pix_dy;              /* 0x72 */
  uchar Same_id_flg;        /* 0x73: stack onto Same_id_work_no */
  uchar pad74[0x76 - 0x74];
  uchar Chg_item_id;        /* 0x76: id an examined item changes into */
  char Chg_item_no;         /* 0x77: slot of the examined item */
  uchar pad78[0x7C - 0x78];
  long Map_x;               /* 0x7C: map scroll */
  long Map_y;               /* 0x80 */
  long Zoom_x0;             /* 0x84 */
  long Zoom_y0;             /* 0x88 */
  long Zoom_dx;             /* 0x8C */
  long Zoom_dy;             /* 0x90 */
  long Zoom_x1;             /* 0x94 */
  long Zoom_y1;             /* 0x98 */
  long Grid_x;              /* 0x9C: grid origin, Zoom_x1 + 0x140 */
  long Grid_y;              /* 0xA0: Zoom_y1 + 0xE0 */
  long Zoom;                /* 0xA4: 50-100 */
  uchar Zoom_in;            /* 0xA8 */
  uchar Zoom_done;          /* 0xA9 */
  uchar Now_map;            /* 0xAA: map of the room the player is in */
  uchar Map_no;             /* 0xAB: map shown */
  uchar Room_no;            /* 0xAC */
  uchar Floor_flg;          /* 0xAD: the map has floors (map data byte 4) */
  char Floor;               /* 0xAE: floor shown */
  char Pl_floor;            /* 0xAF: the player's floor, -1 on another map */
  uchar Floor_num;          /* 0xB0: map data byte 5 */
  uchar Map_blink;          /* 0xB1 */
  uchar padB2[2];
  uchar *pMap;              /* 0xB4 */
  ushort Map_view_no;       /* 0xB8 */
  uchar Map_chg_flg;        /* 0xBA: a map was picked from the list */
  char Map_sel;             /* 0xBB: map list cursor (0-6) */
  uchar F_book;             /* 0xBC */
  uchar F_page;             /* 0xBD */
  char Arrow_blink;         /* 0xBE: -20..20, page arrows nudge while >= 0 */
  uchar Exit_sel;           /* 0xBF: the file screen's exit icon is selected */
  uchar Page_cnt;           /* 0xC0: page turn frame */
  uchar F_sel_page;         /* 0xC1: page of the file list (0/1) */
  uchar padC2[2];
  short Page_spd;           /* 0xC4: page turn speed */
  short Page_acc;           /* 0xC6: page turn acceleration */
  short Slide;              /* 0xC8: box slide offset */
  uchar Slide_dir;          /* 0xCA */
  uchar Lr_dir;             /* 0xCB */
  uchar *pFile;             /* 0xCC: the map file */
  uchar Frame_clut;         /* 0xD0: 4 */
  uchar Item_clut;          /* 0xD1: 5 */
  uchar Face_clut;          /* 0xD2: 6 */
  uchar Num_clut;           /* 0xD3: 0 */
  uchar Pic_clut;           /* 0xD4: 8 */
  uchar Box_clut;           /* 0xD5: 0xE */
  uchar unkD6;              /* 0xD6: 0 */
  uchar File_clut;          /* 0xD7: 0xA */
  uchar File_icon_clut;     /* 0xD8: 9 */
  uchar padD9[0xE0 - 0xD9];
  struct ST_ITEM_TBL *pIt;  /* 0xE0: from St_inspect_search */
  ST_POS Pos[0x20];         /* 0x0E4: sprite group offsets; 12 is the item/box cursor */
  ulong Dm[2][0x28][2];     /* 0x164: draw-mode packets (tag, code) [frame buffer] */
  ulong Tpage[2][2][2];     /* 0x3E4: draw-mode packets [frame buffer][abr] */
  DR_TPAGE Map_tpage[4];    /* 0x404 */
  DR_TPAGE Map_sel_tpage[2]; /* 0x424 */
  DR_TPAGE File_icon_tpage[2]; /* 0x434 */
  uchar pad444[0x448 - 0x444];
} ST_WORK;

/* ST_WORK.Disp_flg: what the screens draw */
#define ST_DISP_BOOKS 0x1000           /* the file book row (FILE) */
#define ST_DISP_BOOK_PREV 0x2000       /* file book row: left arrow */
#define ST_DISP_BOOK_NEXT 0x4000       /* file book row: right arrow */
#define ST_DISP_BOX_DOWN 0x8000        /* item box list: the down arrow lit (scrolling down) */
#define ST_DISP_BOX_UP 0x10000         /* item box list: the up arrow lit (scrolling up) */
#define ST_DISP_PAGE_EXIT 0x20000      /* file page: EXIT on the last page */
#define ST_DISP_PAGE_PREV 0x40000      /* file page: left arrow */
#define ST_DISP_PAGE_NEXT 0x80000      /* file page: right arrow */
#define ST_DISP_FILE 0x100000
#define ST_DISP_MAP 0x200000
#define ST_DISP_PICK_FLY 0x400000      /* a picked-up item's picture flies into its slot */
#define ST_DISP_ECG_SWEEP 0x800000     /* the condition ECG sweeps a full green bar */
#define ST_DISP_BOOK_CURSOR 0x1000000  /* the book cursor and its name */
#define ST_DISP_MIX_CURSOR 0x2000000   /* second cursor on the item picked first for COMBINE */
#define ST_DISP_CURSOR 0x4000000       /* the slot cursor (items, box) */
#define ST_DISP_NAME 0x20000000        /* the name line of the cursor's item */
#define ST_DISP_ITEM 0x40000000

extern ST_WORK St;

/* status.c */
char Search_item_id(uchar Id, uchar Start);
char Item_decrease(uchar No, char Num, uchar Keep);
void Sort_item(uchar No);

/* draw functions of the screens */
void St_disp_item(ST_WORK *pSt);
void St_disp_map(ST_WORK *pSt);
void St_disp_file(ST_WORK *pSt);
void St_disp_box(ST_WORK *pSt);

#endif
