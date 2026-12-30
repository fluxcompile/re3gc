#include "types.h"
#include "em_work.h"
#include "debug_print.h"
#include "snd_work.h"
#include "main_work.h"
#include "st_work.h"
#include "prim.h"
#include "monitor.h"
#include "game_data.h"
#include "sys_flg.h"
#include "libgte.h"
#include "sub.h"
#include "tera.h"
#include "pl_wep.h"
#include "sound.h"
#include "main.h"
#include "pad.h"
#include "pad_key.h"
#include "pl_mv05.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "byteorder.h"
#include "st_item.h"
#include "gearbox.h"
#include "st_map.h"
#include "st_box.h"
#include "st_file.h"
#include "item_id.h"

/* Status screen main loop, item list helpers and shared draw helpers. */

extern void (*St_mode_func[14])(ST_WORK *pSt);
void St_fade_in(ST_WORK *pSt);
void St_fade_out(ST_WORK *pSt);

void Status_init_m(ST_WORK *pSt);
void St_exit(ST_WORK *pSt);
void St_disp(ST_WORK *pSt);
void St_frame_move(ST_WORK *pSt);
long St_pl_condition(ST_WORK *pSt);

typedef struct ST_SPRT {
  uchar pad0[4];
  uchar R;                  /* 0x4 */
  uchar G;                  /* 0x5 */
  uchar B;                  /* 0x6 */
  uchar pad7[5];
  short X;                  /* 0xC */
  short Y;                  /* 0xE */
} ST_SPRT;

typedef struct ST_SPRT_POS {
  uchar pad0[4];
  ushort X;                 /* 0x4 */
  ushort Y;                 /* 0x6 */
  uchar pad8[4];
} ST_SPRT_POS;

/* The player work at G+0x2494, as far as St_exit uses it. */
typedef struct ST_PL_WORK {
  uchar pad0[0x46];
  ushort Type;              /* 0x46: low byte = the equipped item */
} ST_PL_WORK;

char Tama_decrease_i(uchar Flg);
void Init_item_set(void);
void St_tim_load(void);

ITEM_SLOT Init_item_tbl[2][5] = {
    {{ITEM_HANDGUN, 15, 0x0001}, {ITEM_RELOADING_TOOL, 250, 0x0000}, {ITEM_GAME_INST_A, 1, 0x0000},
     {ITEM_GAME_INST_B, 1, 0x0000}, {0xFF, 0xFF, 0xFFFF}},
    {{ITEM_ASSAULT_RIFLE_AUTO, 100, 0x0016}, {ITEM_MERCS_HANDGUN, 15, 0x0001}, {ITEM_INK_RIBBON, 3, 0x000D},
     {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000}}
};
ITEM_SLOT Init_item_easy_tbl[2][6] = {
    {{ITEM_ASSAULT_RIFLE_AUTO, 100, 0x0016}, {ITEM_RELOADING_TOOL, 250, 0x0000}, {ITEM_GAME_INST_A, 1, 0x0000},
     {ITEM_GAME_INST_B, 1, 0x0000}, {ITEM_FIRST_AID_BOX, 3, 0x0001}, {0xFF, 0xFF, 0xFFFF}},
    {{ITEM_ASSAULT_RIFLE_AUTO, 100, 0x0016}, {ITEM_MERCS_HANDGUN, 15, 0x0001}, {ITEM_FIRST_AID_BOX, 3, 0x0001},
     {ITEM_INK_RIBBON, 250, 0x000F}, {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000}}
};
ITEM_SLOT Init_item_carlos_tbl[7] = {
    {ITEM_ASSAULT_RIFLE_AUTO, 100, 0x0016}, {ITEM_EAGLE_6_0, 15, 0x0001}, {ITEM_HANDGUN_BULLETS, 90, 0x000D},
    {ITEM_MIXED_HERB_GRB, 1, 0x0000}, {ITEM_MIXED_HERB_GRB, 1, 0x0000}, {ITEM_MIXED_HERB_GRB, 1, 0x0000},
    {0xFF, 0xFF, 0xFFFF}
};
ITEM_SLOT Init_item_nicholai_tbl[7] = {
    {ITEM_MERCS_HANDGUN, 15, 0x0001}, {ITEM_KNIFE, 1, 0x0000}, {ITEM_BLUE_HERB, 1, 0x0000},
    {ITEM_FIRST_AID_SPRAY, 1, 0x0000}, {ITEM_FIRST_AID_SPRAY, 1, 0x0000}, {ITEM_FIRST_AID_SPRAY, 1, 0x0000},
    {0xFF, 0xFF, 0xFFFF}
};
ITEM_SLOT Init_item_mikhail_tbl[7] = {
    {ITEM_SHOTGUN, 7, 0x0001}, {ITEM_MAGNUM, 6, 0x0001}, {ITEM_ROCKET_LAUNCHER, 8, 0x0001},
    {ITEM_SHOTGUN_SHELLS, 21, 0x000D}, {ITEM_MAGNUM_BULLETS, 18, 0x000D}, {ITEM_MIXED_HERB_GRB, 1, 0x0000},
    {0xFF, 0xFF, 0xFFFF}
};
ITEM_SLOT Init_item_ex_tbl[2][8] = {
    {{ITEM_EAGLE_6_0, 15, 0x0001}, {ITEM_HANDGUN_BULLETS, 60, 0x000D}, {ITEM_SHOTGUN, 7, 0x0001},
     {ITEM_SHOTGUN_SHELLS, 30, 0x000D}, {ITEM_BLUE_GEM, 1, 0x0000}, {ITEM_RELOADING_TOOL, 250, 0x0000},
     {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000}},
    {{ITEM_HANDGUN, 15, 0x0001}, {ITEM_HANDGUN_BULLETS, 60, 0x000D}, {ITEM_G_LAUNCHER_GRENADE, 18, 0x0001},
     {ITEM_FLAME_ROUNDS, 18, 0x0005}, {ITEM_ACID_ROUNDS, 18, 0x0009}, {ITEM_FREEZE_ROUNDS, 18, 0x000D},
     {ITEM_RELOADING_TOOL, 250, 0x0000}, {0xFF, 0xFF, 0xFFFF}}
};
ITEM_SLOT Init_box_tbl[2][4] = {
    {{ITEM_KNIFE, 1, 0x0000}, {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000}},
    {{ITEM_KNIFE, 1, 0x0000}, {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000}}
};
ITEM_SLOT Init_box_easy_tbl[2][11] = {
    {{ITEM_INK_RIBBON, 250, 0x000F}, {ITEM_MAGNUM, 6, 0x0001}, {ITEM_MAGNUM_BULLETS, 24, 0x000D},
     {ITEM_SHOTGUN, 7, 0x0001}, {ITEM_SHOTGUN_SHELLS, 56, 0x000D}, {ITEM_HANDGUN, 15, 0x0001},
     {ITEM_HANDGUN_BULLETS, 250, 0x000D}, {ITEM_ASSAULT_RIFLE_BULLETS, 100, 0x000E},
     {ITEM_ASSAULT_RIFLE_BULLETS, 100, 0x000E}, {ITEM_KNIFE, 1, 0x0000}, {0xFF, 0xFF, 0xFFFF}},
    {{ITEM_KNIFE, 1, 0x0000}, {ITEM_ASSAULT_RIFLE_BULLETS, 100, 0x000E}, {0xFF, 0xFF, 0xFFFF}, {0x00, 0, 0x0000},
     {0x00, 0, 0x0000}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000}, {0x00, 0, 0x0000},
     {0x00, 0, 0x0000}}
};
void (*St_mode_func[14])(ST_WORK *pSt) = {St_fade_in, St_init_item, St_main_item, St_item_exit, St_init_map, St_main_map, St_exit_map, St_init_file, St_main_file, St_file_view, St_init_box, St_main_box, St_exit_box, St_fade_out};
ST_WORK St;

/* One entry of Tama_id_tbl: a weapon and the item id of its ammo. */
typedef struct ST_TAMA_TBL {
  uchar Id;                 /* 0x0: 0xFF ends the table */
  uchar Tama_id;            /* 0x1 */
  uchar pad2[2];
} ST_TAMA_TBL;

/* The first slot from Start on holding item Id, or -1. */
char Search_item_id(uchar Id, uchar Start) {
  ST_WORK *pSt = &St;
  uchar i;

  for (i = Start; i < G.pItem->Num; i++) {
    if (Id == G.pItem->Slot[i].Id) {
      return i;
    }
  }
  return -1;
}

/* Use up Num of slot No; an emptied slot is removed unless Keep. */
char Item_decrease(uchar No, char Num, uchar Keep) {
  ST_WORK *pSt = &St;
  ITEM_SLOT *pSlot = &G.pItem->Slot[No];

  if ((pSlot->Attr & 3) != 3 && pSlot->Num != 0) {
    pSlot->Num -= Num;
  }
  if (pSlot->Num == 0 && Keep == 0) {
    Sort_item(No);
  }
  return pSlot->Num;
}

void Sort_item(uchar No) {
  GAME_WORK *pG;
  uchar i;
  ST_WORK *pSt;

  pSt = &St;
  pG = &G;
  for (i = No; i < pG->pItem->Num - 1; i++) {
    pG->pItem->Slot[i].Id = pG->pItem->Slot[i + 1].Id;
    pG->pItem->Slot[i].Num = pG->pItem->Slot[i + 1].Num;
    pG->pItem->Slot[i].Attr = pG->pItem->Slot[i + 1].Attr;
  }
  pG->pItem->Slot[i].Id = 0;
  pG->pItem->Slot[i].Num = 0;
  pG->pItem->Slot[i].Attr = 0;
  if (pSt->Box_flg) {
    if (pSt->Box_equip_no >= No && pSt->Box_equip_no != 0xFF) {
      pSt->Box_equip_no--;
    }
  } else {
    if (pG->pItem->Equip_no >= No && pG->pItem->Equip_no != 0xFF) {
      pG->pItem->Equip_no--;
    }
  }
  pSt->Flg |= 0x40000000;
}

static inline ST_TAMA_TBL *St_tama_tbl(uchar Id) {
  ST_TAMA_TBL *pTbl;

  for (pTbl = (ST_TAMA_TBL *)Tama_id_tbl; pTbl->Id != 0xFF; pTbl++) {
    if (pTbl->Id == Id) {
      return pTbl;
    }
  }
  return (ST_TAMA_TBL *)-1;
}

char Tama_decrease_i(uchar Flg) {
  ST_WORK *pSt = &St;
  GAME_WORK *pG = &G;
  ST_TAMA_TBL *pTbl;
  ITEM_SLOT *pEquip;
  ITEM_SLOT *pTama;
  char No;
  uchar *pEquip_tbl;
  uchar *pTama_tbl;
  uchar n;

  if (pG->pItem->Equip_no == 0xFF) {
    return -1;
  }
  pTbl = St_tama_tbl(pG->pItem->Equip_id);
  if (pTbl == (ST_TAMA_TBL *)-1) {
    return -1;
  }
  No = Search_item_id(pTbl->Tama_id, 0);
  if (No == -1) {
    return -1;
  }
  if (Flg) {
    pEquip = &pG->pItem->Slot[pG->pItem->Equip_no];
    pEquip_tbl = &Item_data_tbl[pEquip->Id * 4];
    pTama = &pG->pItem->Slot[No];
    pTama_tbl = &Item_data_tbl[pTama->Id * 4];
    n = pEquip_tbl[1] - pEquip->Num;
    if (n >= pTama->Num) {
      n = pTama->Num;
    }
    pEquip->Num += n;
    Item_decrease(No, n, 0);
    PL->Status_flg |= ACT_MAG_LOADED;
  }
  return 0;
}

short Tama_ck_i(uchar Flg) {
  ST_WORK *pSt = &St;
  GAME_WORK *pG = &G;
  ITEM_SLOT *pSlot;

  if (pG->pItem->Equip_no == 0xFF) {
    return -1;
  }
  pSlot = &pG->pItem->Slot[pG->pItem->Equip_no];
  if ((pSlot->Attr & 3) == 3) {
    return 0xFF;
  }
  if (pSlot->Num == 0) {
    return -1;
  }
  if (Flg) {
    if ((pSlot->Attr & 3) == 2) {
      pSlot->Attr -= 0x4000;
      if ((pSlot->Attr & 0xC000) == 0) {
        pSlot->Num--;
        pSlot->Attr |= 0xC000;
      }
    } else {
      pSlot->Num--;
    }
  }
  return pSlot->Num;
}

#define ST_ITEMS(i) ((ITEM_LIST *)G.Item_list[i])
#define ST_BOX(i) (&ST_ITEMS(i)->Slot[10])

void Init_item_set(void) {
  ST_WORK *pSt = &St;
  uchar Type;
  ulong j;
  ulong i;
  ITEM_SLOT *pTbl;
  ITEM_SLOT *pSlot;

  G.Item_list_no = 0;
  G.pItem = ST_ITEMS(G.Item_list_no);
  Type = 0;
  if (Flg_ck(&G.System_flg, SYS_EASY_NO)) {
    Type = 1;
  }
  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    Type = 2;
  }
  if ((ulong)Title_ex_cur == 1) {
    Type = 3;
  }
  if ((ulong)Title_ex_cur == 2) {
    Type = 4;
  }
  if ((ulong)Title_ex_cur == 3) {
    Type = 2;
  }
  for (i = 0; i < 2; i++) {
    switch (Type) {
    case 1:
    case 4:
      ST_ITEMS(i)->Num = 10;
      break;
    default:
      ST_ITEMS(i)->Num = 8;
      break;
    }
    pSlot = ST_ITEMS(i)->Slot;
    for (j = 0; j < 10; j++) {
      pSlot->Id = 0;
      pSlot->Num = 0;
      pSlot->Attr = 0;
      pSlot++;
    }
    pSlot = ST_BOX(i);
    for (j = 0; j < 0x40; j++) {
      pSlot->Id = 0;
      pSlot->Num = 0;
      pSlot->Attr = 0;
      pSlot++;
    }
    switch (Type) {
    case 0:
      pTbl = Init_item_tbl[i];
      break;
    case 1:
      pTbl = Init_item_easy_tbl[i];
      break;
    case 2:
      switch (PL->Id) {
      case PL_CARLOS:
        pTbl = Init_item_carlos_tbl;
        break;
      case PL_MIKHAIL:
        pTbl = Init_item_mikhail_tbl;
        break;
      case PL_NICHOLAI:
        pTbl = Init_item_nicholai_tbl;
        break;
      }
      break;
    case 3:
      pTbl = Init_item_ex_tbl[0];
      break;
    case 4:
      pTbl = Init_item_ex_tbl[0];
      pTbl += 8;
      break;
    }
    pSlot = ST_ITEMS(i)->Slot;
    for (j = 0; (char)pTbl->Id != -1; pTbl++, j++) {
      if (G.Clear_cnt < 1 || (pTbl->Id != ITEM_GAME_INST_A && pTbl->Id != ITEM_GAME_INST_B)) {
        pSlot->Id = pTbl->Id;
        pSlot->Num = pTbl->Num;
        pSlot->Attr = pTbl->Attr;
        if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO) && Type != 2 && pSlot->Id >= ITEM_MERCS_HANDGUN &&
            pSlot->Id < ITEM_HANDGUN_BULLETS) {
          pSlot->Attr |= 3;
        }
        pSlot++;
      }
    }
    switch (Type) {
    case 1:
      pTbl = Init_box_easy_tbl[i];
      break;
    default:
      pTbl = Init_box_tbl[i];
      break;
    }
    pSlot = &ST_BOX(i)[32];
    for (j = 0; (char)pTbl->Id != -1; pSlot++, pTbl++, j++) {
      pSlot->Id = pTbl->Id;
      pSlot->Num = pTbl->Num;
      pSlot->Attr = pTbl->Attr;
      if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO) && pSlot->Id >= ITEM_MERCS_HANDGUN && pSlot->Id < ITEM_HANDGUN_BULLETS) {
        pSlot->Attr |= 3;
      }
    }
    switch (Type) {
    case 0:
    case 1:
      if (Flg_ck(&G.Bonus_flg, BONUS_ROCKET_LAUNCHER)) {
        pSlot = &ST_BOX(i)[i + 0x1C];
        pSlot->Id = ITEM_ROCKET_LAUNCHER;
        pSlot->Num = 0xFF;
        pSlot->Attr = 3;
      }
      if (Flg_ck(&G.Bonus_flg, BONUS_GATLING_GUN)) {
        pSlot = &ST_BOX(i)[i + 0x1D];
        pSlot->Id = ITEM_GATLING_GUN;
        pSlot->Num = 0xFF;
        pSlot->Attr = 3;
      }
      if (Flg_ck(&G.Bonus_flg, BONUS_ASSAULT_RIFLE)) {
        pSlot = &ST_BOX(i)[i + 0x1E];
        pSlot->Id = ITEM_ASSAULT_RIFLE_AUTO;
        pSlot->Num = 0xFF;
        pSlot->Attr = 0x17;
      }
      if (i == 0 && Flg_ck(&G.Bonus_flg, BONUS_BOUTIQUE_KEY)) {
        pSlot = &ST_BOX(i)[i + 0x1F];
        pSlot->Id = ITEM_BOUTIQUE_KEY;
        pSlot->Num = 1;
        pSlot->Attr = 0;
      }
      break;
    }
    pSlot = ST_ITEMS(i)->Slot;
    ST_ITEMS(i)->Equip_id = pSlot->Id;
    ST_ITEMS(i)->Equip_no = 0;
    for (j = 0; j < 4; j++) {
      ST_ITEMS(i)->Mix_cnt[j] = 0;
    }
    if (Type == 2) {
      break;
    }
  }
  G.File_flg[0] = 0;
  G.File_cnt = 0;
  Flg_on(G.File_flg, 0x1E);
  if (!Flg_ck(&G.System_flg, SYS_MERCENARIES_NO) && G.Clear_cnt >= 1) {
    Flg_on(G.File_flg, 0);
    Flg_on(G.File_flg, 0x1C);
    G.File_cnt = 2;
  }
  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    for (j = 0; j < 14; j++) {
      G.Map_flg[j] = -1;
    }
    Flg_on(G.Map_o_flg, 0);
    Flg_on(G.Map_o_flg, 1);
    Flg_on(G.Map_i_flg, 0);
    Flg_on(G.Map_i_flg, 1);
  }
}

#define ST_TIM_BUF ((uchar *)((ulong)WORK_TOP - 0x50000) + 0x5EEC)

void St_tim_load(void) {
  ST_WORK *pSt;
  ITEM_SLOT *pSlot;
  ulong i;

  pSt = &St;
  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    switch (PL->Id) {
    case PL_CARLOS:
      File_load("bio19/data_u/etc2/stmain1u.tim", ST_TIM_BUF);
      break;
    case PL_MIKHAIL:
      File_load("bio19/data_u/etc2/stmain2u.tim", ST_TIM_BUF);
      break;
    case PL_NICHOLAI:
      File_load("bio19/data_u/etc2/stmain3u.tim", ST_TIM_BUF);
      break;
    }
  } else {
    File_load("bio19/data_u/etc2/stmain0u.tim", ST_TIM_BUF);
  }
  *(ushort *)&G.Ctpage = Swap16(0x41A);
  if (k_SprTimFileAdd(0x10, ST_TIM_BUF, (G.Ctpage & 0xF) << 6, ((G.Ctpage & 0x10) >> 4) << 8, 1,
                  (G.Cclut << 6)) == 0) {
    DPRINTF("k_SprTimFileAdd failed.\n");
  }
  Mapping_tim(ST_TIM_BUF);
  File_load("bio19/data_u/etc2/stmojiu.tim", ST_TIM_BUF);
  *(ushort *)&G.Ctpage = Swap16(0x1A);
  if (Tera_tex_load(0x11, ST_TIM_BUF, 1, G.Cclut << 6) == 0) {
    DPRINTF("k_SprTimFileLoad failed.\n");
  }
  Mapping_tim(ST_TIM_BUF);
  File_load("bio19/data/etc/itema.sld", ST_TIM_BUF);
  pSlot = G.pItem->Slot;
  for (i = 0; i < 10; i++, pSlot++) {
    St_item_sld_set((uchar)i, pSlot->Id, (long)ST_TIM_BUF, (uchar *)(WORK_TOP - 0x50000) + 0x59EC);
    DrawSync(0);
  }
  if (G.pItem->Equip_no != 0xFF) {
    St_item_tim_copy(10, G.pItem->Equip_no);
  }
  pSt->Equip_item_id_old = G.pItem->Equip_id;
  pSt->Frame_clut = 4;
  pSt->Item_clut = 5;
  pSt->Face_clut = 6;
  pSt->Num_clut = 0;
  pSt->Pic_clut = 8;
  pSt->Box_clut = 0xE;
  pSt->File_clut = 0xA;
  pSt->File_icon_clut = 9;
  pSt->unkD6 = 0;
  pSt->St_type = 0;
  pSt->Cut_chg_flg = 0;
  pSt->Box_flg = 0;
  pSt->Map_view_no = 0;
}

#define ST_TIM_BUF6 (BG_ADR + 0x5EEC)

void Status_init_m(ST_WORK *pSt) {
  void St_box_sld_set();
  void DrawSync();
  GAME_WORK *pG;
  void *pAot;
  uchar *pData;
  ST_PL_WORK *pPl;
  SND_WORK *pFade;
  ITEM_SLOT *pSlot;
  ulong i;
  ST_RECT Rect;

  pG = &G;
  pAot = G.pAot_data;
  pData = G.pAot_dat2;
  pFade = &Snd;
  DPRINTF("--- St_main_init - %x %x ---\n", pAot, pData);
  DEBUG_PRINT("", G.pItem);
  SndAllKeyOffSE();
  Task_suspend(0);
  Bg_set_mode(1, Swap32(0x80808));
  Pad_rep_set(PADD_L | PADD_R | PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x60A);
  Main.Vloop = 1;
  if (pSt->Box_flg) {
    pSt->Box_flg = 0;
    G.pItem->Equip_no = pSt->Box_equip_no;
    G.pItem->Equip_id = pSt->Box_equip_id;
    pPl = (ST_PL_WORK *)G.Player;
    pPl->Type &= ~PL_TYPE_WEAPON_MASK;
    pPl->Type |= pG->pItem->Equip_id;
    Weapon_cls((struct ENEMY_WORK *)pPl);
    Plw_load((struct ENEMY_WORK *)pPl);
  }
  pFade->Fade_mask = 0x80;
  pFade->Fade_vol = 0x3FFF;
  pFade->Fade_step = 0xB00;
  if (pSt->Flg & 0x40000000) {
    File_load("bio19/data/etc/itema.sld", ST_TIM_BUF);
    pSlot = G.pItem->Slot;
    for (i = 0; i < 10; i++, pSlot++) {
      St_item_sld_set((uchar)i, pSlot->Id, (long)ST_TIM_BUF, (uchar *)(WORK_TOP - 0x50000) + 0x59EC);
      DrawSync(0);
    }
    if (G.pItem->Equip_no != 0xFF) {
      St_item_tim_copy(10, pG->pItem->Equip_no);
    } else {
      St_item_tim_copy(10, 11);
    }
    pSt->Flg &= ~0x40000000;
  }
  pSt->Mode = 0;
  pSt->Sub_rtn = 0;
  pSt->Sub_rtn2 = 0;
  pSt->Cnt = 0;
  for (i = 0; i < 6; i++) {
    (&pSt->Cursor)[i] = 0;
  }
  pSt->Loop = 1;
  pSt->Disp_flg = 0;
  for (i = 0; i < 0x20; i++) {
    pSt->Pos[i].X = 0;
    pSt->Pos[i].Y = 0;
  }
  pSt->Com_tex_step = 0;
  pSt->Com_slide_step = 0;
  pSt->Com_tex_cnt = 0;
  pSt->Com_slide_cnt = 0;
  pSt->Equip_item_id_old = pG->pItem->Equip_id;
  pSt->unk29 = ((ENEMY_WORK *)pG->Player)->Id;
  pSt->Scroll = 0;
  pSt->Blink = 0;
  pSt->Blink_dir = 0;
  St_map_pl_room_set(pSt);
  switch (pSt->Map_view_no) {
  case 1:
    pSt->Map_no = 0;
    break;
  case 2:
    pSt->Map_no = 4;
    break;
  }
  if (pSt->St_type == 1) {
    if (Get_le16(pData) >= 0x85 && Get_le16(pData) < 0xA4) {
      pSt->St_type = 3;
      pSt->F_book = Get_le16(pData) - 0x85;
      pSt->F_page = 0;
      Flg_on(G.File_flg, pSt->F_book);
      for (i = 0; i < 30; i++) {
        if (pSt->F_book == St_file_id_tbl[i]) {
          break;
        }
      }
      if (G.File_cnt == i) {
        G.File_cnt++;
      }
    }
    if (Get_le16(pData) >= 0xA4) {
      pSt->St_type = 5;
      Flg_on(G.Map_i_flg, Get_le16(pData) - 0xA4);
    }
  }
  switch (pSt->St_type) {
  case 4:
    pSt->pBuf = ST_TIM_BUF;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    DrawSync(0);
    break;
  case 5:
    pSt->pBuf = ST_TIM_BUF;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    DrawSync(0);
    Snd_se_stad(9, 0, 0, 0);
    break;
  case 3:
    pSt->pBuf = ST_TIM_BUF;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    DrawSync(0);
    St_item_spr_init(pSt);
    break;
  case 2:
    pSt->pBuf = ST_TIM_BUF6;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x40;
    Rect.H = 0x100;
    DrawSync(0);
    St_box_spr_init(pSt);
    pSt->pBuf += File_load("bio19/data/etc/itema.sld", ST_TIM_BUF6);
    pSt->Ibox_sel = 0x20;
    pSlot = &G.pItem->Slot[40];
    for (i = 0x1E; i < 0x23; i++, pSlot++) {
      St_box_sld_set((uchar)i, pSlot->Id, ST_TIM_BUF6, BG_ADR + 0x59EC);
      DrawSync(0);
    }
    break;
  case 1:
    pSt->pBuf = ST_TIM_BUF;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    St_icon_load(Get_le16(pData));
    St_item_tim_load(0xC, Get_le16(pData));
    pSt->Pos[3].X = 72;
    pSt->Pos[4].X = 72;
    pSt->Pos[5].X = 72;
    pSt->Pos[6].X = 72;
    pSt->Pos[7].X = 72;
    pSt->Pos[8].X = 0;
    pSt->Pos[9].X = -216;
    pSt->Pos[14].X = -216;
    pSt->Pos[10].Y = 48;
    St_item_spr_init(pSt);
    pSt->Disp_flg |= ST_DISP_ITEM;
    break;
  case 0:
    DPRINTF("ST_TYPE_MAIN\n");
    pSt->pBuf = ST_TIM_BUF;
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    DrawSync(0);
    pSt->Pos[3].X = 72;
    pSt->Pos[4].X = 72;
    pSt->Pos[5].X = 72;
    pSt->Pos[6].X = 72;
    pSt->Pos[7].X = 72;
    pSt->Pos[8].X = -216;
    pSt->Pos[9].X = -216;
    pSt->Pos[14].X = -216;
    pSt->Pos[10].Y = 48;
    St_item_spr_init(pSt);
    pSt->Disp_flg |= ST_DISP_ITEM;
    pSt->Disp_flg |= ST_DISP_CURSOR;
    break;
  }
  Fade_set(1, 7, 0, 2, 0xFFFFFF, 0, 6);
  Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 6);
}

void Status(void) {
  void Vram_clr();
  ST_WORK *pSt;
  long No_disp;

  No_disp = 0;
  pSt = &St;
  DPRINTF("--- St_main ---\n");
  Status_init_m(pSt);
  while (pSt->Loop) {
    if (Main.Padoff_stop_flg != 1) {
      St_mode_func[pSt->Mode](pSt);
      if (pSt->Mode == 9 && pSt->Sub_rtn == 0) {
        No_disp = 1;
      } else {
        No_disp = 0;
      }
      St_frame_move(pSt);
    }
    if (No_disp == 0) {
      St_disp(pSt);
    }
    Vram_clr(pSt);
    Task_sleep(1);
  }
  St_exit(pSt);
  Task_exit();
}

void St_exit(ST_WORK *pSt) {
  GAME_WORK *pG = &G;
  ST_PL_WORK *pPl;
  ST_RECT Rect;

  switch (pSt->St_type) {
  case 2:
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x40;
    Rect.H = 0x100;
    DrawSync(0);
    Main.Bg_chg_flg = 1;
    Main.Bg_mode = 2;
    break;
  case 0:
  case 1:
  case 3:
  case 4:
  case 5:
    Tera_tex_clr(0x12);
    Rect.X = 0x1C0;
    Rect.Y = 0x100;
    Rect.W = 0x80;
    Rect.H = 0x100;
    DrawSync(0);
    if (pSt->Cut_chg_flg) {
      Main.Bg_chg_flg = 1;
    } else {
      Main.Bg_chg_flg = 2;
    }
    pSt->Cut_chg_flg = 0;
    Main.Bg_mode = 2;
    break;
  }
  pSt->St_type = 0;
  pSt->Map_view_no = 0;
  pPl = (ST_PL_WORK *)((uchar *)pG + 0x2494);
  if (pSt->Equip_item_id_old != pG->pItem->Equip_id) {
    pSt->Equip_item_id_old = pG->pItem->Equip_id;
    pPl->Type &= ~PL_TYPE_WEAPON_MASK;
    pPl->Type |= pG->pItem->Equip_id;
    Weapon_cls((struct ENEMY_WORK *)pPl);
    Plw_load((struct ENEMY_WORK *)pPl);
  }
  Main.Vloop = 2;
  Task_signal(0);
}

/* Per-frame counters: condition, cursor blink and the scroll. */
void St_frame_move(ST_WORK *pSt) {
  GAME_WORK *pG = &G;

  pSt->Condition = St_pl_condition(pSt);
  if (pSt->Mode == 5 && pSt->Sub_rtn == 2) {
    return;
  }
  if (pSt->Blink_dir) {
    pSt->Blink -= 2;
  } else {
    pSt->Blink += 2;
  }
  if (pSt->Blink >= 0x3F) {
    pSt->Blink = 0x3F;
    pSt->Blink_dir = 1;
  }
  if (pSt->Blink <= 0) {
    pSt->Blink = 0;
    pSt->Blink_dir = 0;
  }
  if (pSt->Disp_flg & ST_DISP_ECG_SWEEP) {
    pSt->Scroll += 3;
  } else {
    pSt->Scroll += 1;
    if (pSt->Scroll > 0x50) {
      pSt->Scroll = -0x20;
    }
  }
}

void St_disp(ST_WORK *pSt) {
  GAME_WORK *pG = &G;

  switch (pSt->St_type) {
  case 4:
    if (pSt->Disp_flg & ST_DISP_MAP) {
      St_disp_map(pSt);
    }
    break;
  case 5:
    if (pSt->Disp_flg & ST_DISP_MAP) {
      St_disp_map(pSt);
    }
    break;
  case 3:
    if (pSt->Disp_flg & ST_DISP_FILE) {
      St_disp_file(pSt);
    }
    break;
  case 2:
    St_disp_box(pSt);
    break;
  case 0:
  case 1:
    if (pSt->Disp_flg & ST_DISP_ITEM) {
      St_disp_item(pSt);
    }
    if (pSt->Disp_flg & ST_DISP_MAP) {
      St_disp_map(pSt);
    }
    if (pSt->Disp_flg & ST_DISP_FILE) {
      St_disp_file(pSt);
    }
    break;
  }
}

/* Mode 0: wait for the fade-in, then go to the opening screen's mode. */
void St_fade_in(ST_WORK *pSt) {
  SND_WORK *pFade = &Snd;

  if (Fade_status(0) == 0 && pFade->Fade_mask == 0) {
    switch (pSt->St_type) {
    case 4:
      pSt->Mode = 4;
      break;
    case 5:
      pSt->Mode = 4;
      break;
    case 3:
      pSt->Mode = 7;
      break;
    case 2:
      pSt->Mode = 10;
      break;
    case 0:
    case 1:
      pSt->Mode = 1;
      break;
    }
  }
}

/* Mode 13: fade out and end the loop. */
void St_fade_out(ST_WORK *pSt) {
  SND_WORK *pFade = &Snd;

  switch (pSt->Sub_rtn) {
  case 0:
    Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 6);
    pFade->Fade_mask = 0;
    pFade->Fade_vol = 0;
    pFade->Fade_step = -0xB00;
    pSt->Sub_rtn++;
    break;
  case 1:
    if ((Fade_status(0) & 4) && pFade->Fade_mask == 0) {
      pSt->Loop = 0;
    }
    break;
  }
}

/* The player's condition for the ECG: 5 virus, 4 poison, else 0-3 by life. */
long St_pl_condition(ST_WORK *pSt) {
  long Life = PL->Life;

  if (PL->Status_flg & ACT_VIRUS) {
    return 5;
  }
  if (PL->Status_flg & ACT_POISON) {
    return 4;
  }
  if (Life > 100) {
    return 0;
  }
  if (Life > 40) {
    return 1;
  }
  if (Life > 20) {
    return 2;
  }
  return 3;
}

/* n packs the count (bits 0-7), the clut row (8-15) and a flag (16-23). */
void St_init_sprt(ST_WORK *pSt, SPRT *pSp, ST_SPRT_POS2 *pPos, ulong n) {
  ulong i;
  ulong j;
  struct {
    uchar Flg;
    uchar Clut;
    uchar Num;
  } p;

  p.Num = n & 0xFF;
  p.Clut = (n >> 8) & 0xFF;
  p.Flg = (n >> 16) & 0xFF;
  DPRINTF("-- St_init_sprt -- n %d clut %d flg %d\n", p.Num, p.Clut, p.Flg);
  for (i = 0; i < p.Num; i++) {
    for (j = 0; j < 2; j++) {
      memset(pSp, 0, 0x14);
      setRGB0(pSp, 128, 128, 128);
      setUV0(pSp, pPos->U, pPos->V);
      setWH(pSp, pPos->W, pPos->H);
      if (p.Flg == 0) {
        pSp->clut = (p.Clut + 0x1E0) << 6;
      } else {
        pSp->clut = ((p.Clut + 0x1E0) << 6) | 0x13;
        SetSemiTrans(pSp, 0);
      }
      pSp++;
    }
    pPos++;
  }
}

/* n packs the count (bits 0-7), the clut row (8-15), a flag (16-23) and the size (24-31). */
void St_init_ft4(ST_WORK *pSt, POLY_FT4 *pFt, ST_SPRT_POS2 *pPos, ulong n) {
  ulong i;
  ushort U;
  ushort V;
  ulong Tp;
  ulong j;
  struct {
    uchar S;
    uchar Flg;
    uchar Clut;
    uchar Num;
  } p;

  p.Num = n & 0xFF;
  p.Clut = (n >> 8) & 0xFF;
  p.Flg = (n >> 16) & 0xFF;
  p.S = (n >> 24) & 0xFF;
  DPRINTF("-- St_init_ft4 -- n %d Clut %d Flg %d s %d\n", p.Num, p.Clut, p.Flg, p.S);
  for (i = 0; i < p.Num; i++) {
    U = pPos->U;
    V = pPos->V;
    Tp = 0x1B;
    for (j = 0; j < 2; j++) {
      memset(pFt, 0, 0x28);
      pFt->r0 = 0x80;
      pFt->g0 = 0x80;
      pFt->b0 = 0x80;
      pFt->u0 = U;
      pFt->v0 = V;
      pFt->u1 = U + p.S;
      pFt->v1 = V;
      pFt->u2 = U;
      pFt->v2 = V + p.S;
      pFt->u3 = U + p.S;
      pFt->v3 = V + p.S;
      if (p.Flg == 0) {
        Tp = 0x1B;
      } else {
        Tp = 6;
      }
      pFt->tpage = GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4);
      pFt->tpage += 0x20;
      pFt->clut = (p.Clut + 0x1E0) << 6;
      pFt++;
    }
    pPos++;
  }
}

/* Init n pairs of sprites at the positions in pPos. */
void St_init_tile(ST_WORK *pSt, ST_SPRT *pSp, ST_SPRT_POS *pPos, ulong n) {
  ulong i;
  ulong j;
  uchar Num;

  Num = n;
  for (i = 0; i < Num; i++) {
    for (j = 0; j < 2; j++) {
      SetTile((TILE *)pSp);
      pSp->R = 8;
      pSp->G = 8;
      pSp->B = 8;
      pSp->X = pPos->X;
      pSp->Y = pPos->Y;
      pSp++;
    }
    pPos++;
  }
}

/* Clear the 0x20 sprite pairs of the status buffer. */
void St_init_disp_ECG(struct ST_WORK *pSt) {
  ST_SPRT *pSp;
  ulong i;
  ulong j;
  uchar Num;

  Num = 0x20;
  pSp = (ST_SPRT *)(WORK_TOP - 0x50000);
  pSp = (ST_SPRT *)((uchar *)pSp + 0x3AD4);
  for (i = 0; i < Num; i++) {
    for (j = 0; j < 2; j++) {
      memset(pSp, 0, 0x10);
      pSp->R = 0x80;
      pSp->G = 0x80;
      pSp->B = 0x80;
      SetSemiTrans(pSp, 1);
      pSp++;
    }
  }
}

/* Draw n pairs of sprites at the positions in pPos, offset by sprite group (n >> 8) & 0xFF. */
void St_sprt_set(ST_WORK *pSt, SPRT *pSp, ST_SPRT_POS2 *pPos, ulong n) {
  uchar Ot;
  long Pri;
  ulong i;
  uchar Grp;
  uchar Num;
  short Ox;
  short Oy;
  long Tx;
  long Ty;
  SPRT Sp;

  Num = n & 0xFF;
  Grp = (n >> 8) & 0xFF;
  Ot = (n >> 16) & 0xFF;
  if (G.Cbuf_id) {
    pSp++;
  }
  Ox = pSt->Pos[Grp].X;
  Oy = pSt->Pos[Grp].Y;
  Tx = (pSt->Dm[G.Cbuf_id][Ot][1] & 0xF) << 6;
  Ty = (pSt->Dm[G.Cbuf_id][Ot][1] & 1) << 8;
  for (i = 0; i < Num; i++) {
    setXY0(pSp, pPos->X + Ox, pPos->Y + Oy);
    memcpy(&Sp, pSp, 0x14);
    if (pSp->clut & 0x3F) {
      Sp.code = 0xFF;
      setUV0(&Sp, Tx - 0x280 + pSp->u0, Ty - 0x100 + pSp->v0);
      Pri = Ot / 8 + (0x23 - (Ot % 8) * 5);
      Tera_sprt_set(5, 0x41 - Pri, &Sp, 10.0f, 0, 1.0f, 0x11, pSp->clut);
    } else {
      Pri = Ot / 8 + (0x23 - (Ot % 8) * 5);
      if ((pSt->Dm[G.Cbuf_id][Ot][1] & 0x1F) == 0x17) {
        Sp.code = 0xFF;
        setUV0(&Sp, 0, 0);
        Tera_sprt_set(5, 0x41 - Pri, &Sp, 10.0f, 0, 1.0f, 0x12, pSp->clut);
      } else {
        Tera_sprt_ft4_set(5, 0x41 - Pri, &Sp, pSt->Dm[G.Cbuf_id][Ot][1], 10.0f, pSp->clut);
      }
    }
    pSp += 2;
    pPos++;
  }
}

/* Place n pairs of FT4s at the positions in pPos, offset by sprite group (n >> 8) & 0xFF. */
void St_ft4_set(ST_WORK *pSt, POLY_FT4 *pFt, ST_SPRT_POS2 *pPos, ulong n) {
  long Tera_ft4_abr_set(long a, short Pri, void *p, float z, ushort Clut);
  ulong i;
  long X;
  long Y;
  uchar Grp;
  uchar Ot;
  ulong W;
  ulong H;
  uchar Num;
  long Pri;

  Num = n & 0xFF;
  Grp = (n >> 8) & 0xFF;
  Ot = (n >> 16) & 0xFF;
  if (G.Cbuf_id) {
    pFt++;
  }
  for (i = 0; i < Num; i++) {
    X = pSt->Pos[Grp].X + pPos->X;
    Y = pSt->Pos[Grp].Y + pPos->Y;
    W = pPos->W;
    H = pPos->H;
    pFt->x0 = X;
    pFt->y0 = Y;
    pFt->x1 = X + W;
    pFt->y1 = Y;
    pFt->x2 = X;
    pFt->y2 = Y + H;
    pFt->x3 = X + W;
    pFt->y3 = Y + H;
    Pri = Ot / 8 + (0x23 - (Ot % 8) * 5);
    Tera_ft4_abr_set(5, 0x41 - Pri, pFt, 10.0f, pFt->clut);
    pFt += 2;
    pPos++;
  }
}

/* Place and draw n pairs of tiles at the positions in pPos, offset by sprite group (n >> 8) & 0xFF. */
void St_tile_set(ST_WORK *pSt, TILE *pTl, ST_SPRT_POS2 *pPos, ulong n) {
  long Tera_fill_set(long a, short Pri, float x, float y, float z, short w, short h, long b, float s, uchar r, uchar g, uchar bl, ulong a2);
  uchar A;
  ulong i;
  uchar Grp;
  uchar Ot;
  uchar Num;
  long Pri;
  short Ox;
  short Oy;

  Num = n & 0xFF;
  Grp = (n >> 8) & 0xFF;
  Ot = (n >> 16) & 0xFF;
  if (G.Cbuf_id) {
    pTl++;
  }
  Ox = pSt->Pos[Grp].X;
  Oy = pSt->Pos[Grp].Y;
  for (i = 0; i < Num; i++) {
    pTl->x0 = pPos->X + Ox;
    pTl->y0 = pPos->Y + Oy;
    A = 0xFF;
    if (pTl->code & 2) {
      A = 0x80;
      if ((pTl->tag & 0xF) == 2) {
        if (pTl->r0 == 0xFF) {
          A = 0xFF;
          pTl->r0 = pTl->g0 = pTl->b0 = 0;
        } else {
          A = pTl->r0;
          pTl->r0 = pTl->g0 = pTl->b0 = 0;
        }
      }
    }
    Pri = Ot / 8 + (0x23 - (Ot % 8) * 5);
    Tera_fill_set(5, 0x41 - Pri, pTl->w + pTl->x0 * 2, pTl->h + pTl->y0 * 2, 10.0f,
                  pTl->w * 2, pTl->h * 2, 0, 1.0f, pTl->r0, pTl->g0, pTl->b0, A);
    pTl += 2;
    pPos++;
  }
}
