#include "types.h"
#include "st_work.h"
#include "em_work.h"
#include "sub.h"
#include "byteorder.h"
#include "libgte.h"
#include "debug_print.h"
#include "prim.h"
#include "moji_work.h"
#include "game_data.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "pad_key.h"
#include "esp.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "tmd.h"
#include "st_item.h"
#include "moji.h"
#include "sys_flg.h"

/* Status screen modes 4-6: the map. */

/* Here, the map room the player is in, for game room no: ROOM_ID(0x20A) is 0x10A. */
#define ROOM_ID(no) ((no) - 0x100)

/* One stage/room to map/room entry of St_map_room_tbl, ended by 0xFF. */
typedef struct MAP_ROOM {
  uchar Stage;
  uchar Room;
  uchar Map;
  uchar Map_room;
} MAP_ROOM;

/* One part of a map: a texture rectangle and its place on the map. */
typedef struct MAP_PART {
  uchar U0, V0, U1, V1;     /* 0x0: texture rectangle, inclusive */
  short X, Y;               /* 0x4: byte-swapped position */
  uchar Clut;               /* 0x8 */
  uchar Tpage;              /* 0x9 */
} MAP_PART;

/* One entry of the map file's table at header word 2, ended by Room -1. */
typedef struct MAP_DOOR {
  char Room;
  char No;
  uchar Flg;                /* flag number */
  uchar Type;               /* flag word: 0 G+0x799C, 1 +0x7870, 2 +0x7898, 3 +0x78B8 */
} MAP_DOOR;

void fn_80138C24(void *pBuf);
void St_chenge_pl(long No);
void St_map_pl_room_set(ST_WORK *pSt);
void St_init_map(ST_WORK *pSt);
void St_main_map(ST_WORK *pSt);
void St_map_ctrl(ST_WORK *pSt);
void St_map_zoom(ST_WORK *pSt);
void St_map_select(ST_WORK *pSt);
void St_map_fade_in(ST_WORK *pSt);
void St_map_change(ST_WORK *pSt);
void St_exit_map(ST_WORK *pSt);
void St_map_part_set(ST_WORK *pSt, POLY_FT4 *p, MAP_PART *pPart, uchar Clut);
void St_map_load(ST_WORK *pSt, uchar Map);
void St_room_set(uchar Stage, uchar Room);
ulong St_map_flg_ck(uchar No, uchar Bit);
ulong St_map_room_ck(uchar Map, uchar Room);
ulong St_map_part_ck(uchar Map, uchar Room, uchar Part);
uchar St_map_part_col(uchar Map, uchar Room, uchar No);
long St_map_part_blink(uchar Map, uchar Room, uchar No);
ulong St_map_door_ck(uchar Map, uchar Room, uchar Part);
long St_map_door_lock_ck(uchar Map, uchar Room, uchar No);
long St_map_floor_get(ST_WORK *pSt, uchar Map, uchar Room);
void St_map_room_conv(uchar *pStage, uchar *pRoom);

/* Map screen area names. */
uchar St_map_mes_data[100] = {
    0x31, 0x2C, 0x30, 0x2B, 0x33, 0x2A, 0xFE, 0x00, 0x20, 0x2B, 0x33, 0x2A, 0x30, 0x2B, 0x33, 0x2A,
    0xFE, 0x00, 0x1F, 0x28, 0x2B, 0x1F, 0x27, 0x00, 0x30, 0x2B, 0x33, 0x21, 0x2E, 0xFE, 0x00, 0x2C,
    0x1D, 0x2E, 0x27, 0xFE, 0x00, 0x20, 0x21, 0x1D, 0x20, 0x00, 0x22, 0x1D, 0x1F, 0x30, 0x2B, 0x2E,
    0x35, 0xFE, 0x00, 0x2C, 0x2B, 0x28, 0x25, 0x1F, 0x21, 0x00, 0x2F, 0x30, 0x1D, 0x30, 0x25, 0x2B,
    0x2A, 0xFE, 0x00, 0x24, 0x2B, 0x2F, 0x2C, 0x25, 0x30, 0x1D, 0x28, 0xFE, 0x00, 0x29, 0x1D, 0x2C,
    0x00, 0x2F, 0x21, 0x28, 0x21, 0x1F, 0x30, 0xFE, 0x00, 0x02, 0xFE, 0x00, 0x4A, 0x4B, 0x00, 0x49,
    0x3D, 0x4C, 0xFE, 0x00
};

ushort St_map_mes_ofs[16] = {
    0x0000, 0x0008, 0x0012, 0x001F, 0x0025, 0x0033, 0x0043, 0x004D,
    0x0059, 0x005C, 0x5826, 0x5AEB, 0xD06C, 0x7772, 0xD600, 0x0000
};

/* Sizes of the maps in map_u.map, in file order. */
ulong St_map_file_size[] = {
    0x00012000, 0x00012800, 0x0000A000, 0x00012000, 0x00012000, 0x00012000, 0x00012000,
    0x00012000, 0x00012800
};

short St_map_arrow_tbl[2][4][6] = {
    {{0, 0, 13, 12, 161, 32}, {14, 0, 27, 12, 161, 208},
     {28, 0, 41, 12, 32, 121}, {42, 0, 55, 12, 288, 121}},
    {{0, 0, 13, 12, 161, 31}, {14, 0, 27, 12, 161, 209},
     {28, 0, 41, 12, 31, 121}, {42, 0, 55, 12, 289, 121}},
};

/* Rooms that are drawn on another map (stage, room -> map, room). */
MAP_ROOM St_map_room_tbl[] = {
    {0x00, 0x10, 0x05, 0x00},
    {0x00, 0x11, 0x05, 0x01},
    {0x00, 0x12, 0x05, 0x02},
    {0x00, 0x13, 0x05, 0x03},
    {0x00, 0x14, 0x05, 0x04},
    {0x00, 0x15, 0x05, 0x05},
    {0x00, 0x16, 0x05, 0x06},
    {0x00, 0x17, 0x05, 0x07},
    {0x00, 0x18, 0x05, 0x08},
    {0x00, 0x19, 0x05, 0x09},
    {0x00, 0x1A, 0x05, 0x0A},
    {0x00, 0x25, 0x05, 0x00},
    {0x00, 0x1D, 0x00, 0x02},
    {0x00, 0x1E, 0x00, 0x03},
    {0x00, 0x1F, 0x00, 0x04},
    {0x00, 0x20, 0x00, 0x05},
    {0x00, 0x21, 0x00, 0x06},
    {0x00, 0x22, 0x00, 0x08},
    {0x00, 0x23, 0x00, 0x09},
    {0x00, 0x24, 0x00, 0x0A},
    {0x01, 0x00, 0x00, 0x26},
    {0x01, 0x15, 0x01, 0x0C},
    {0x01, 0x17, 0x01, 0x0E},
    {0x01, 0x18, 0x00, 0x27},
    {0x01, 0x19, 0x01, 0x10},
    {0x01, 0x1A, 0x00, 0x28},
    {0x02, 0x0D, 0x02, 0x03},
    {0x02, 0x0E, 0x02, 0x04},
    {0x02, 0x0F, 0x02, 0x01},
    {0x02, 0x10, 0x02, 0x00},
    {0x02, 0x11, 0x02, 0x05},
    {0x02, 0x12, 0x02, 0x06},
    {0x02, 0x13, 0x02, 0x07},
    {0x02, 0x14, 0x02, 0x08},
    {0x02, 0x15, 0x02, 0x09},
    {0x02, 0x16, 0x02, 0x04},
    {0x02, 0x17, 0x02, 0x01},
    {0x03, 0x17, 0x03, 0x00},
    {0x03, 0x02, 0x06, 0x02},
    {0x03, 0x03, 0x06, 0x03},
    {0x03, 0x04, 0x06, 0x04},
    {0x03, 0x05, 0x06, 0x05},
    {0x03, 0x06, 0x06, 0x06},
    {0x03, 0x07, 0x06, 0x07},
    {0x03, 0x08, 0x06, 0x08},
    {0x03, 0x09, 0x06, 0x09},
    {0x03, 0x0A, 0x06, 0x0A},
    {0x03, 0x0B, 0x06, 0x0B},
    {0x04, 0x10, 0x03, 0x16},
    {0xFF, 0xFF, 0xFF, 0xFF},
};

void (*St_map_func[5])(ST_WORK *pSt) = {
    St_map_ctrl, St_map_zoom, St_map_select, St_map_fade_in, St_map_change,
};

unsigned char lbl_804ED6C0[0x18];

/* Map shown after a map change, by St.Map_sel. */
uchar St_map_sel_tbl[8] = {0, 5, 1, 2, 6, 3, 4, 0};

POLY_FT4 *St_map_prim[2];

#pragma dont_inline on
void fn_80138C24(void *pBuf) {
}
#pragma dont_inline reset

void St_chenge_pl(long No) {
  switch (No) {
  case 0:
  case 1:
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
  case 7:
    G.Item_list_no = 0;
    break;
  case 8:
    G.Item_list_no = 1;
    break;
  }
  G.pItem = (ITEM_LIST *)G.Item_list[G.Item_list_no];
  St.Flg |= 0x40000000;
}

void St_map_pl_room_set(ST_WORK *pSt) {
  uchar Room;

  pSt->Map_sel = 0;
  pSt->Map_chg_flg = 0;
  pSt->Map_no = G.Stage_no;
  pSt->Room_no = G.Room_no;
  St_map_room_conv(&pSt->Map_no, &pSt->Room_no);
  pSt->Now_map = G.Stage_no;
  Room = G.Room_no;
  St_map_room_conv(&pSt->Now_map, &Room);
}

#define ST_MBUF(o) ((uchar *)((ulong)WORK_TOP - 0x50000) + (o))

void St_init_map(ST_WORK *pSt) {
  SPRT *pSp;
  ulong j;
  TILE *pTile;
  POLY_FT4 *pFt4;
  ulong i;
  TILE *pTile2;
  uchar *pRoom;
  uchar *pData;
  DR_TPAGE *pTp;
  ushort Dir;
  long X;
  long Z;

  if (pSt->Map_chg_flg) {
    pSt->Mode++;
    pSt->Sub_rtn = 3;
    pSt->Sub_rtn2 = 0;
  } else {
    pSt->Mode++;
    pSt->Sub_rtn = 0;
    pSt->Sub_rtn2 = 0;
  }
  pSt->Map_chg_flg = 0;
  pSt->Disp_flg &= ~ST_DISP_NAME;
  pSt->Disp_flg &= ~ST_DISP_ITEM;
  pSt->Disp_flg &= ~0x80000000;
  pSt->Disp_flg |= ST_DISP_MAP;
  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    St_map_load(pSt, pSt->Map_no + 7);
  } else {
    St_map_load(pSt, pSt->Map_no);
  }
  pData = pSt->pMap;
  pData += Swap32(((ulong *)pSt->pMap)[1]);
  pSt->Floor_flg = pData[4];
  pSt->Floor_num = pData[5];
  pSt->Zoom_done = 1;
  pSt->Zoom_x1 = (short)Get_le16(pData);
  pSt->Zoom_y1 = (short)Get_le16(pData + 2);
  if (pSt->Map_no != pSt->Now_map) {
    pSt->Map_x = pSt->Zoom_x1;
    pSt->Map_y = pSt->Zoom_y1;
    pSt->Zoom_x0 = pSt->Map_x;
    pSt->Zoom_y0 = pSt->Map_y;
    if (pSt->Floor_flg) {
      pSt->Zoom_in = 0;
      pSt->Zoom = 100;
      switch (pSt->Map_no) {
      case 2:
        pSt->Floor = 0;
        break;
      case 4:
        pSt->Floor = 1;
        break;
      case 5:
        pSt->Floor = 0;
        break;
      case 6:
        pSt->Floor = 1;
        break;
      }
      pSt->Pl_floor = -1;
    } else {
      pSt->Zoom_in = 1;
      pSt->Zoom = 50;
      pSt->Zoom_done = 0;
    }
  } else {
    pSt->Zoom_in = 0;
    pSt->Zoom = 100;
    if (pSt->Floor_flg) {
      pSt->Map_x = pSt->Zoom_x1;
      pSt->Map_y = pSt->Zoom_y1;
      pSt->Floor = pSt->Pl_floor = St_map_floor_get(pSt, pSt->Map_no, pSt->Room_no);
      switch (St.Map_view_no) {
      case 2:
        pSt->Floor = 1;
        break;
      }
      if (G.Stage_no == 4 && pSt->Room_no == 3) {
        /* in 503's water section */
        if (Flg_ck(G.Scenario_flg, 0xF1)) {
          if (G.Room_no_old == 0x503) {
            pSt->Floor = pSt->Pl_floor = 1;
          } else {
            pSt->Floor = pSt->Pl_floor = 0;
          }
        } else {
          pSt->Floor = pSt->Pl_floor = 1;
        }
      }
    } else {
      pRoom = pSt->pMap;
      pRoom += Swap32(((ulong *)pSt->pMap)[0]);
      pRoom += pSt->Room_no * 8;
      X = PL->Pos_x;
      Z = PL->Pos_z;
      if (G.Stage_no == 1 && G.Room_no == 0xF && PL->Pos_x >= -8822) {
        X = PL->Pos_x + 9501;
        Z = PL->Pos_z;
      }
      if (G.Stage_no == 3 && G.Room_no == 0x15 && PL->Pos_x >= 800) {
        X = PL->Pos_x - 9000;
        Z = PL->Pos_z;
      }
      pSt->Map_x = -((short)Get_le16(pRoom) + (X - (short)Get_le16(pRoom + 4)) / 450);
      pSt->Map_y = -((short)Get_le16(pRoom + 2) - (Z - (short)Get_le16(pRoom + 6)) / 450);
      pSt->Floor = 0;
    }
  }
  i = 0;
  pFt4 = (POLY_FT4 *)((ulong)WORK_TOP - 0x50000);
  pFt4 = (POLY_FT4 *)((uchar *)pFt4 + 0x486C);
  for (; i < 2; i++, pFt4++) {
    memset(pFt4, 0, sizeof(POLY_FT4));
    Dir = PL->Cdir_y + 0x100;
    Dir = Dir % 4096 / 512;
    pFt4->u0 = Dir * 8;
    pFt4->v0 = 240;
    pFt4->u1 = Dir * 8 + 8;
    pFt4->v1 = 240;
    pFt4->u2 = Dir * 8;
    pFt4->v2 = 248;
    pFt4->u3 = Dir * 8 + 8;
    pFt4->v3 = 248;
    pFt4->tpage = GetTPage(0, 0, 0x1C0, 0x100);
    pFt4->clut = 0x7B53;
  }
  pTile = (TILE *)((ulong)WORK_TOP - 0x50000);
  pTile = (TILE *)((uchar *)pTile + 0x49FC);
  for (j = 0; j < 2; j++, pTile++) {
    memset(pTile, 0, sizeof(TILE));
    setXY0(pTile, 0, 120);
    setWH(pTile, 320, 120);
    SetSemiTrans(pTile, 1);
    pTile->tag &= ~3;
  }
  for (j = 0; j < 2; j++, pTile++) {
    memset(pTile, 0, sizeof(TILE));
    setXY0(pTile, 160, 0);
    setWH(pTile, 160, 240);
    SetSemiTrans(pTile, 1);
    pTile->tag &= ~3;
  }
  pFt4 = (POLY_FT4 *)((ulong)WORK_TOP - 0x50000);
  pFt4 = (POLY_FT4 *)((uchar *)pFt4 + 0x48BC);
  for (j = 0; j < 8; j++, pFt4++) {
    memset(pFt4, 0, sizeof(POLY_FT4));
    setRGB0(pFt4, 128, 128, 128);
    pFt4->tpage = GetTPage(0, 0, 0x280, 0x100);
    pFt4->clut = 0x7893;
  }
  pTile = (TILE *)((ulong)WORK_TOP - 0x50000);
  pTile = (TILE *)((uchar *)pTile + 0x4A3C);
  for (j = 0; j < 76; j++, pTile++) {
    memset(pTile, 0, sizeof(TILE));
    setRGB0(pTile, 32, 32, 32);
  }
  pSp = (SPRT *)((ulong)WORK_TOP - 0x50000);
  pSp = (SPRT *)((uchar *)pSp + 0x4EFC);
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 280, 16);
    setUV0(pSp, 0, 0);
    setWH(pSp, 26, 40);
    pSp->clut = 0x7E93;
  }
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 180, 208);
    setUV0(pSp, 32, 16);
    setWH(pSp, 72, 15);
    pSp->clut = 0x7E93;
  }
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 252, 214);
    setUV0(pSp, 32, 31);
    setWH(pSp, 72, 9);
    pSp->clut = 0x7E93;
  }
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 180, 208);
    setUV0(pSp, 104, 16);
    setWH(pSp, 72, 15);
    pSp->clut = 0x7E93;
  }
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 252, 214);
    setUV0(pSp, 104, 31);
    setWH(pSp, 72, 9);
    pSp->clut = 0x7E93;
  }
  for (j = 0; j < 2; j++, pSp++) {
    memset(pSp, 0, sizeof(SPRT));
    setRGB0(pSp, 128, 128, 128);
    setXY0(pSp, 16, 16);
    setUV0(pSp, 32, 0);
    setWH(pSp, 144, 16);
    pSp->clut = 0x7E93;
  }
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++, pSp++) {
      memset(pSp, 0, sizeof(SPRT));
      setRGB0(pSp, 128, 128, 128);
      setXY0(pSp, 176, 16);
      setUV0(pSp, (i & 1) * 40 + 176, (i >> 1) << 4);
      setWH(pSp, 38, 16);
      pSp->clut = 0x7E93;
    }
  }
  pTile2 = (TILE *)((ulong)WORK_TOP - 0x50000);
  pTile2 = (TILE *)((uchar *)pTile2 + 0x508C);
  for (j = 0; j < 2; j++, pTile2++) {
    memset(pTile2, 0, sizeof(TILE));
    setRGB0(pTile2, 16, 16, 16);
    SetSemiTrans(pTile2, 1);
    pTile2->tag &= ~3;
    pTile2->tag |= 2;
  }
  for (i = 0, pTp = &pSt->Map_tpage[0]; i < 4; i++, pTp++) {
    SetDrawTPage(pTp, 0, 0, GetTPage(0, 0, 0x200, 0x100));
  }
  for (i = 0, pTp = &pSt->Map_sel_tpage[0]; i < 2; i++, pTp++) {
    SetDrawTPage(pTp, 0, 0, GetTPage(0, 2, 0x200, 0x100));
  }
  pSt->Grid_x = pSt->Zoom_x1 + 320;
  pSt->Grid_y = pSt->Zoom_y1 + 224;
  pSt->Arrow_blink = 0;
  pSt->Blink = 0;
  pSt->Blink_dir = 0;
  pSt->Map_chg_flg = 0;
}

void St_main_map(ST_WORK *pSt) {
  St_map_func[pSt->Sub_rtn](pSt);
}

void St_map_ctrl(ST_WORK *pSt) {
  switch (St.Map_view_no) {
  case 1:
    if (pSt->Blink_dir == 0 && pSt->Blink == 30) {
      Snd_se_stad(0x201, 0, 0, 0);
    }
    break;
  case 2:
    if (pSt->Blink_dir == 0 && pSt->Blink == 30) {
      Snd_se_stad(0x22B, 0, 0, 0);
    }
    break;
  }
  if (G.Key_trg & (KEY_CANCEL | KEY_MAP)) {
    pSt->Mode++;
    pSt->Sub_rtn = 0;
    Snd_se_stad(5, 0, 0, 0);
    return;
  }
  if ((G.Padd_trg & PADD_START) || (G.Key_trg & KEY_AIM)) {
    pSt->Sub_rtn = 2;
    pSt->Sub_rtn2 = 0;
    pSt->Cnt = 0;
    Snd_se_stad(6, 0, 0, 0);
    return;
  }
  if (pSt->Floor_flg) {
    if (G.Key_trg & KEY_CONFIRM) {
      pSt->Floor++;
      if (pSt->Floor >= pSt->Floor_num) {
        pSt->Floor = 0;
      }
      Snd_se_stad(6, 0, 0, 0);
      return;
    }
    if (G.Padd_rep & PADD_DOWN) {
      pSt->Floor--;
      if (pSt->Floor < 0) {
        pSt->Floor = 0;
      } else {
        Snd_se_stad(6, 0, 0, 0);
      }
    }
    if (G.Padd_rep & PADD_UP) {
      pSt->Floor++;
      if (pSt->Floor >= pSt->Floor_num) {
        pSt->Floor = pSt->Floor_num - 1;
      } else {
        Snd_se_stad(6, 0, 0, 0);
      }
    }
  } else {
    if (G.Key_trg & KEY_CONFIRM) {
      pSt->Sub_rtn++;
      pSt->Zoom_in ^= 1;
      if (pSt->Zoom_in) {
        Snd_se_stad(6, 0, 0, 0);
        pSt->Zoom_x0 = pSt->Map_x;
        pSt->Zoom_y0 = pSt->Map_y;
        pSt->Zoom_dx = 0;
        pSt->Zoom_dy = 0;
        pSt->Zoom_done = 0;
      } else {
        Snd_se_stad(5, 0, 0, 0);
        pSt->Zoom_dx = 0;
        pSt->Zoom_dy = 0;
      }
      return;
    }
    if (!pSt->Zoom_in) {
      if (G.Padd & PADD_UP) {
        pSt->Map_y += 4;
      }
      if (G.Padd & PADD_DOWN) {
        pSt->Map_y -= 4;
      }
      if (G.Padd & PADD_LEFT) {
        pSt->Map_x += 4;
      }
      if (G.Padd & PADD_RIGHT) {
        pSt->Map_x -= 4;
      }
    }
    if (pSt->Map_y > pSt->Zoom_y1 + 224) {
      pSt->Map_y = pSt->Zoom_y1 + 224;
    }
    if (pSt->Map_y < pSt->Zoom_y1 - 224) {
      pSt->Map_y = pSt->Zoom_y1 - 224;
    }
    if (pSt->Map_x > pSt->Zoom_x1 + 320) {
      pSt->Map_x = pSt->Zoom_x1 + 320;
    }
    if (pSt->Map_x < pSt->Zoom_x1 - 320) {
      pSt->Map_x = pSt->Zoom_x1 - 320;
    }
  }
  pSt->Arrow_blink++;
  if (pSt->Arrow_blink > 20) {
    pSt->Arrow_blink = -20;
  }
}

void St_map_zoom(ST_WORK *pSt) {
  if (pSt->Zoom_in) {
    pSt->Zoom_dx = pSt->Zoom_dx + (pSt->Zoom_x0 - pSt->Zoom_x1);
    pSt->Zoom_dy = pSt->Zoom_dy + (pSt->Zoom_y0 - pSt->Zoom_y1);
    pSt->Map_x = pSt->Zoom_x0 - pSt->Zoom_dx / 10;
    pSt->Map_y = pSt->Zoom_y0 - pSt->Zoom_dy / 10;
    pSt->Zoom -= 5;
    if (pSt->Zoom <= 50) {
      pSt->Sub_rtn = 0;
      pSt->Zoom = 50;
      pSt->Map_x = pSt->Zoom_x1;
      pSt->Map_y = pSt->Zoom_y1;
    }
  } else {
    pSt->Zoom_dx = pSt->Zoom_dx + (pSt->Zoom_x1 - pSt->Zoom_x0);
    pSt->Zoom_dy = pSt->Zoom_dy + (pSt->Zoom_y1 - pSt->Zoom_y0);
    pSt->Map_x = pSt->Zoom_x1 - pSt->Zoom_dx / 10;
    pSt->Map_y = pSt->Zoom_y1 - pSt->Zoom_dy / 10;
    pSt->Zoom += 5;
    if (pSt->Zoom >= 100) {
      pSt->Sub_rtn = 0;
      pSt->Zoom = 100;
      pSt->Map_x = pSt->Zoom_x0;
      pSt->Map_y = pSt->Zoom_y0;
      pSt->Zoom_done = 1;
      pSt->Arrow_blink = 0;
    }
  }
}

void St_map_select(ST_WORK *pSt) {
  switch (pSt->Sub_rtn2) {
  case 0:
    pSt->Cnt++;
    if (pSt->Cnt >= 10) {
      pSt->Sub_rtn2++;
      pSt->Map_blink = 0;
    }
    break;
  case 1:
    pSt->Map_blink += 2;
    if (pSt->Map_blink >= 126) {
      pSt->Map_blink = 0;
    }
    if ((G.Padd_trg & PADD_START) || (G.Key_trg & (KEY_AIM | KEY_CANCEL | KEY_MAP))) {
      pSt->Sub_rtn2++;
      Snd_se_stad(5, 0, 0, 0);
      break;
    }
    if (G.Key_trg & KEY_CONFIRM) {
      if (Flg_ck(G.Map_o_flg, St_map_sel_tbl[pSt->Map_sel])) {
        pSt->Sub_rtn = 4;
        pSt->Sub_rtn2 = 0;
        Snd_se_stad(9, 0, 0, 0);
        break;
      }
      Snd_se_stad(7, 0, 0, 0);
    }
    if (G.Padd_rep & PADD_UP) {
      Snd_se_stad(4, 0, 0, 0);
      pSt->Map_blink = 0;
      pSt->Map_sel--;
      if (pSt->Map_sel < 0) {
        pSt->Map_sel = 6;
      }
    }
    if (G.Padd_rep & PADD_DOWN) {
      Snd_se_stad(4, 0, 0, 0);
      pSt->Map_blink = 0;
      pSt->Map_sel++;
      if (pSt->Map_sel >= 7) {
        pSt->Map_sel = 0;
      }
    }
    break;
  case 2:
    pSt->Cnt--;
    if (pSt->Cnt == 0) {
      pSt->Sub_rtn = 0;
      pSt->Sub_rtn2 = 0;
      pSt->Cnt = 0;
    }
    break;
  }
}

void St_map_fade_in(ST_WORK *pSt) {
  switch (pSt->Sub_rtn2) {
  case 0:
    Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 8);
    pSt->Sub_rtn2++;
    break;
  case 1:
    if (Fade_status(0) == 0) {
      pSt->Sub_rtn = 0;
      pSt->Sub_rtn2 = 0;
    }
    break;
  }
}

void St_map_change(ST_WORK *pSt) {
  switch (pSt->Sub_rtn2) {
  case 0:
    Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 8);
    pSt->Sub_rtn2++;
    break;
  case 1:
    if (Fade_status(0) & 4) {
      pSt->Disp_flg &= ~ST_DISP_MAP;
      pSt->Mode = 4;
      pSt->Sub_rtn = 0;
      pSt->Sub_rtn2 = 0;
      pSt->Cnt = 0;
      pSt->Map_no = St_map_sel_tbl[pSt->Map_sel];
      pSt->Map_chg_flg = 1;
    }
    break;
  }
}

void St_exit_map(ST_WORK *pSt) {
  uchar *p0;
  ushort *pData;
  uchar No;

  p0 = (uchar *)G.pAot_data;
  pData = (ushort *)G.pAot_dat2;
  switch (pSt->Sub_rtn) {
  case 0:
    pSt->Disp_flg &= ~ST_DISP_MAP;
    pSt->Sub_rtn++;
    break;
  case 1:
    Tera_tex_clr(0x16);
    Tera_tex_clr(0x17);
    switch (pSt->St_type) {
    case 0:
      pSt->Mode = 2;
      pSt->Sub_rtn = 4;
      pSt->Sub_rtn2 = 1;
      pSt->Cnt = 0;
      pSt->Disp_flg |= ST_DISP_NAME;
      pSt->Disp_flg |= ST_DISP_ITEM;
      pSt->Disp_flg |= 0x80000000;
      St_item_spr_init(pSt);
      break;
    case 4:
      pSt->Mode = 0xD;
      pSt->Sub_rtn = 0;
      break;
    case 5:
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
  case 2:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pSt->Mode = 0xD;
      pSt->Sub_rtn = 0;
      Snd_se_stad(5, 0, 0, 0);
    }
    break;
  }
}

/* The map part being built. */
#define MAP_PRIM (St_map_prim[0])

/* The map screen draws its lines at double size as LINE_G2s. */
#define ST_LINE_G2(l, p)               \
  memset(&(l), 0, sizeof(LINE_G2));    \
  (l).x0 = (p)->x0 * 2;                \
  (l).x1 = (p)->x1 * 2;                \
  (l).y0 = (p)->y0 * 2;                \
  (l).y1 = (p)->y1 * 2;                \
  (l).r0 = (l).r1 = (p)->r0;           \
  (l).g0 = (l).g1 = (p)->g0;           \
  (l).b0 = (l).b1 = (p)->b0;           \
  (l).p1 = (l).code = (p)->code;       \
  (l).tag = (p)->tag

void St_disp_map(ST_WORK *pSt) {
  LINE_F2 *pL;
  SPRT *pS;
  long i;
  long j;
  short *pR;
  long x;
  long y;
  TILE *pT;
  uchar Col;
  uchar *pEnt;
  uchar *pRoom;
  long Scale;
  uchar *pMes;
  ulong *pOfs;
  uchar *pPart;
  ulong Num;
  uchar *pHdr;
  DR_TPAGE *pTp0;
  DR_TPAGE *pTp1;
  DR_TPAGE *pTp2;
  long Ox;
  long Oy;
  ulong Here;
  long Px;
  long Pz;
  ushort Cy;
  uchar Mark;
  uchar Clut;
  uchar Lit;
  LINE_G2 Line0;
  LINE_G2 Line1;
  LINE_G2 Line2;
  LINE_G2 Line3;

  pOfs = (ulong *)(pSt->pFile + 4);
  pHdr = pSt->pFile + Swap32(*pOfs);
  Num = Get_le32(pHdr);
  pEnt = pHdr + 4;
  pEnt = pEnt = pEnt;
  Col = pSt->Blink + 0x40;
  MAP_PRIM = (POLY_FT4 *)ST_MBUF(0x9EC);
  pTp0 = &pSt->Map_tpage[0];
  pTp1 = &pSt->Map_tpage[2];
  pTp2 = &pSt->Map_sel_tpage[0];
  if (G.Cbuf_id) {
    MAP_PRIM++;
    pTp0++;
    pTp1++;
    pTp2++;
  }
  for (i = 0; i < Num; i++, pEnt += 8) {
    if (!Flg_ck(G.Map_i_flg, pSt->Map_no)) {
      if (i >= 0x30) {
        continue;
      }
      if (!St_map_flg_ck(pSt->Map_no, i)) {
        continue;
      }
    } else if (pSt->Map_no == 4 && i >= 0xB && i <= 0xF && !St_map_flg_ck(pSt->Map_no, i)) {
      continue;
    }
    if (!St_map_room_ck(pSt->Map_no, i)) {
      continue;
    }
    j = 0;
    pPart = pHdr + Swap32(*(ulong *)pEnt);
    for (; j < Swap16(*(ushort *)(pEnt + 4)); j++, pPart += 0xC) {
      if (St_map_part_ck(pSt->Map_no, i, j)) {
        Mark = St_map_part_col(pSt->Map_no, i, j);
        St_map_part_set(pSt, MAP_PRIM, (MAP_PART *)pPart, Mark);
        Lit = St_map_part_blink(pSt->Map_no, i, j);
        if (Lit) {
          setRGB0(MAP_PRIM, Col, Col, Col);
        }
        SetSemiTrans(MAP_PRIM, 1);
        Tera_ft4s_set(5, 0x1A, MAP_PRIM, Tera_tpage_tex_no(MAP_PRIM->tpage), 10.0f, MAP_PRIM->clut);
        SetSemiTrans(MAP_PRIM, 0);
        Cy = MAP_PRIM->clut >> 6;
        if (Cy < 498) {
          MAP_PRIM->tpage = (MAP_PRIM->tpage & ~0x1F) | ((MAP_PRIM->tpage & 0x1F) - 0x17);
        } else {
          MAP_PRIM->tpage = (MAP_PRIM->tpage & ~0x1F) | ((MAP_PRIM->tpage & 0x1F) - 0x15);
        }
        Tera_ft4s_set(5, 0x19, MAP_PRIM, Tera_tpage_tex_no(MAP_PRIM->tpage), 10.0f, MAP_PRIM->clut);
        MAP_PRIM += 2;
      }
    }
    for (j = 0; j < Swap16(*(ushort *)(pEnt + 6)); j++, pPart += 0xC) {
      if (St_map_door_ck(pSt->Map_no, i, j)) {
        Lit = St_map_door_lock_ck(pSt->Map_no, i, j);
        if (Lit) {
          Clut = 2;
        } else {
          Clut = 0;
        }
        St_map_part_set(pSt, MAP_PRIM, (MAP_PART *)pPart, Clut);
        if (Lit) {
          setRGB0(MAP_PRIM, Col, Col, Col);
        }
        Tera_ft4s_set(5, 0x18, MAP_PRIM, Tera_tpage_tex_no(MAP_PRIM->tpage), 10.0f, MAP_PRIM->clut);
        MAP_PRIM += 2;
      }
    }
  }
  Here = 1;
  if (pSt->Map_no != pSt->Now_map) {
    Here = 0;
  }
  if (pSt->Floor_flg && pSt->Pl_floor != pSt->Floor) {
    Here = 0;
  }
  if (Here) {
    pRoom = pSt->pMap;
    pRoom += Swap32(*(ulong *)pSt->pMap);
    pRoom += pSt->Room_no * 8;
    Px = PL->Pos_x;
    Pz = PL->Pos_z;
    if (G.Stage_no == 1 && G.Room_no == 0xF && PL->Pos_x >= -8822) {
      Px = PL->Pos_x + 9501;
      Pz = PL->Pos_z;
    }
    if (G.Stage_no == 3 && G.Room_no == 0x15 && PL->Pos_x >= 800) {
      Px = PL->Pos_x - 9000;
      Pz = PL->Pos_z;
    }
    x = (short)Get_le16(pRoom) + (Px - (short)Get_le16(pRoom + 4)) / 450;
    y = (short)Get_le16(pRoom + 2) - (Pz - (short)Get_le16(pRoom + 6)) / 450;
    x = pSt->Map_x + (pSt->Zoom * (x + pSt->Zoom_x1) / 100 - pSt->Zoom_x1) + 160;
    y = pSt->Map_y + (pSt->Zoom * (y + pSt->Zoom_y1) / 100 - pSt->Zoom_y1) + 120;
    MAP_PRIM = (POLY_FT4 *)ST_MBUF(0x486C);
    if (G.Cbuf_id) {
      MAP_PRIM++;
    }
    MAP_PRIM->x0 = x - 4;
    MAP_PRIM->y0 = y - 4;
    MAP_PRIM->x1 = x + 4;
    MAP_PRIM->y1 = y - 4;
    MAP_PRIM->x2 = x - 4;
    MAP_PRIM->y2 = y + 4;
    MAP_PRIM->x3 = x + 4;
    MAP_PRIM->y3 = y + 4;
    setRGB0(MAP_PRIM, Col, Col, Col);
    Tera_ft4s_set(5, 0xF, MAP_PRIM, Tera_tpage_tex_no(MAP_PRIM->tpage), 10.0f, MAP_PRIM->clut);
  }
  if (pSt->Zoom_done) {
    MAP_PRIM = (POLY_FT4 *)ST_MBUF(0x48BC);
    if (G.Cbuf_id) {
      MAP_PRIM++;
    }
    for (j = 0; j < 4; j++) {
      if (pSt->Floor_flg) {
        if (j == 2 || j == 3) {
          continue;
        }
        if (pSt->Floor == 0 && j == 1) {
          continue;
        }
        if (pSt->Floor == pSt->Floor_num - 1 && j == 0) {
          continue;
        }
      }
      i = 0;
      switch (j) {
      case 0:
        if (pSt->Map_y >= pSt->Zoom_y1 + 224) {
          i = 1;
        }
        break;
      case 1:
        if (pSt->Map_y <= pSt->Zoom_y1 - 224) {
          i = 1;
        }
        break;
      case 2:
        if (pSt->Map_x >= pSt->Zoom_x1 + 320) {
          i = 1;
        }
        break;
      case 3:
        if (pSt->Map_x <= pSt->Zoom_x1 - 320) {
          i = 1;
        }
        break;
      }
      if (i) {
        setRGB0(MAP_PRIM, 24, 24, 24);
      } else {
        i = pSt->Blink_dir;
        setRGB0(MAP_PRIM, 128, 128, 128);
      }
      pR = St_map_arrow_tbl[i][j];
      x = pR[4];
      y = pR[5];
      MAP_PRIM->x0 = x - 7;
      MAP_PRIM->y0 = y - 6;
      MAP_PRIM->x1 = x + 6;
      MAP_PRIM->y1 = y - 6;
      MAP_PRIM->x2 = x - 7;
      MAP_PRIM->y2 = y + 6;
      MAP_PRIM->x3 = x + 6;
      MAP_PRIM->y3 = y + 6;
      MAP_PRIM->u0 = pR[0];
      MAP_PRIM->v0 = pR[1];
      MAP_PRIM->u1 = pR[2];
      MAP_PRIM->v1 = pR[1];
      MAP_PRIM->u2 = pR[0];
      MAP_PRIM->v2 = pR[3];
      MAP_PRIM->u3 = pR[2];
      MAP_PRIM->v3 = pR[3];
      SetSemiTrans(MAP_PRIM, 1);
      MAP_PRIM->code = 0x2E;
      Tera_ft4s_set(5, 0x10, MAP_PRIM, 0x11, 10.0f, MAP_PRIM->clut);
      MAP_PRIM += 2;
    }
  }
  if (!pSt->Floor_flg) {
    pL = (LINE_F2 *)ST_MBUF(0);
    pL = (LINE_F2 *)((uchar *)pL + 0x49FC);
    if (G.Cbuf_id) {
      pL++;
    }
    setRGB0(pL, pSt->Blink + 0x50, pSt->Blink + 0x40, pSt->Blink & 0x1F);
    ST_LINE_G2(Line0, pL);
    Tera_line_set(&Line0, 0x11, 10.0f);
    pL += 2;
    setRGB0(pL, pSt->Blink + 0x50, pSt->Blink + 0x40, pSt->Blink & 0x1F);
    ST_LINE_G2(Line1, pL);
    Tera_line_set(&Line1, 0x11, 10.0f);
    pL += 2;
  }
  pL = (LINE_F2 *)ST_MBUF(0);
  pL = (LINE_F2 *)((uchar *)pL + 0x4A3C);
  if (G.Cbuf_id) {
    pL++;
  }
  x = pSt->Zoom_x1 - pSt->Grid_x;
  y = pSt->Zoom_y1 - pSt->Grid_y;
  Ox = -pSt->Zoom_x1 + pSt->Map_x + 160;
  Oy = -pSt->Zoom_y1 + pSt->Map_y + 120;
  Scale = pSt->Zoom;
  for (i = 1; i < 20; i++) {
    setXY0(pL, Ox + Scale * (x + i * 32) / 100, Oy + y * Scale / 100);
    pL->x1 = Ox + Scale * (x + i * 32) / 100;
    pL->y1 = Oy + (y + 448) * Scale / 100;
    ST_LINE_G2(Line2, pL);
    *(LINE_G2 *)lbl_804ED6C0 = Line2;
    Tera_line_set(&Line2, 0x2D, 9.0f);
    pL += 2;
  }
  for (i = 1; i < 14; i++) {
    setXY0(pL, Ox + x * Scale / 100, Oy + Scale * (y + i * 32) / 100);
    pL->x1 = Ox + (x + 640) * Scale / 100;
    pL->y1 = Oy + Scale * (y + i * 32) / 100;
    ST_LINE_G2(Line3, pL);
    Tera_line_set(&Line3, 0x2D, 9.0f);
    pL += 2;
  }
  pS = (SPRT *)ST_MBUF(0);
  pS = (SPRT *)((uchar *)pS + 0x4EFC);
  if (G.Cbuf_id) {
    pS++;
  }
  pS->code = 0xFF;
  Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
  pS += 2;
  if (pSt->Sub_rtn != 1) {
    if (pSt->Zoom_in == 0) {
      pS->code = 0xFF;
      Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
      pS += 2;
      pS->code = 0xFF;
      Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
      pS += 2;
      pS += 2;
      pS += 2;
    } else {
      pS += 2;
      pS += 2;
      pS->code = 0xFF;
      Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
      pS += 2;
      pS->code = 0xFF;
      Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
      pS += 2;
    }
  } else {
    pS += 8;
  }
  pS->code = 0xFF;
  Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
  pS += 2;
  for (i = 0; i < pSt->Floor; i++) {
    pS += 2;
  }
  pS->code = 0xFF;
  Tera_sprt_set(5, 5, pS, 10.0f, 0, 1.0f, 0x17, pS->clut);
  if (pSt->Sub_rtn == 2) {
    pT = (TILE *)ST_MBUF(0);
    pT = (TILE *)((uchar *)pT + 0x508C);
    if (G.Cbuf_id) {
      pT++;
    }
    setXY0(pT, 61, 120 - pSt->Cnt * 8);
    setWH(pT, 200, pSt->Cnt * 8 * 2);
    Tera_tile_set(5, 5, pT, 10.0f);
    Tera_tpage_set(5, 5, pTp2);
    if (pSt->Sub_rtn2 == 1) {
      pMes = (uchar *)St_map_mes_data + St_map_mes_ofs[7];
      Mess_print(104, 52, pMes, 0x501);
      if (pSt->Map_blink < 63) {
        pMes = (uchar *)St_map_mes_data + St_map_mes_ofs[8];
        Mess_print(71, (pSt->Map_sel << 4) + 76, pMes, 0x501);
      }
      for (i = 0; i < 7; i++) {
        if (Flg_ck(G.Map_o_flg, St_map_sel_tbl[i])) {
          pMes = (uchar *)St_map_mes_data + St_map_mes_ofs[St_map_sel_tbl[i]];
          Mess_print(85, (i << 4) + 76, pMes, 0x501);
        } else {
          pMes = (uchar *)St_map_mes_data + St_map_mes_ofs[9];
          Mess_print(85, (i << 4) + 76, pMes, 0x531);
        }
      }
    }
  }
}

#undef MAP_PRIM

void St_map_part_set(ST_WORK *pSt, POLY_FT4 *p, MAP_PART *pPart, uchar Clut) {
  short W;
  short H;
  long X;
  long Y;
  long Ox;
  long Oy;
  long Zoom;

  if (pPart->Clut == 7) {
    Clut = 0;
  }
  W = pPart->U1 - pPart->U0 + 1;
  H = pPart->V1 - pPart->V0 + 1;
  X = pSt->Zoom_x1 + Swap16(pPart->X);
  Y = pSt->Zoom_y1 + Swap16(pPart->Y);
  Ox = -pSt->Zoom_x1 + pSt->Map_x + 160;
  Oy = -pSt->Zoom_y1 + pSt->Map_y + 120;
  Zoom = pSt->Zoom;
  memset(p, 0, sizeof(POLY_FT4));
  p->x0 = Ox + X * Zoom / 100;
  p->y0 = Oy + Y * Zoom / 100;
  p->x1 = Ox + Zoom * (X + W) / 100;
  p->y1 = Oy + Y * Zoom / 100;
  p->x2 = Ox + X * Zoom / 100;
  p->y2 = Oy + Zoom * (Y + H) / 100;
  p->x3 = Ox + Zoom * (X + W) / 100;
  p->y3 = Oy + Zoom * (Y + H) / 100;
  p->u0 = pPart->U0;
  p->v0 = pPart->V0;
  p->u1 = pPart->U1 + 1;
  p->v1 = pPart->V0;
  p->u2 = pPart->U0;
  p->v2 = pPart->V1 + 1;
  p->u3 = pPart->U1 + 1;
  p->v3 = pPart->V1 + 1;
  p->tpage = GetTPage(0, 0, ((pPart->Tpage >> 1) + 7) << 6, 0x100);
  setRGB0(p, 128, 128, 128);
  p->clut = (0x1EA + pPart->Clut + (pPart->Tpage & 1) * 8 + Clut) << 6 | 0x13;
}

void St_map_load(ST_WORK *pSt, uchar Map) {
  ulong i;
  ulong Ofs;
  uchar *pTex;
  ulong *p;

  pSt->pFile = pSt->pBuf;
  for (i = 0, Ofs = 0; i < Map; i++) {
    Ofs += St_map_file_size[i];
  }
  File_load_part("bio19/data_u/etc2/map_u.map", pSt->pFile, Ofs, St_map_file_size[Map]);
  p = (ulong *)(pSt->pFile + 4);
  p += 2;
  pSt->pMap = pSt->pFile + Swap32(*p);
  p = (ulong *)(pSt->pFile + 4);
  p += 4;
  pTex = pSt->pFile + Swap32(*p);
  *(ushort *)&G.Ctpage = Swap16(0xA17);
  if (k_SprTimFileAdd(0x16, pTex, (G.Ctpage & 0xF) << 6, ((G.Ctpage & 0x10) >> 4) << 8, 1, 0x7A80) == 0) {
    DPRINTF("k_SprTimFileAdd failed.\n");
  }
  Mapping_tim(pTex);
  Gxt_pix_swap_add(1, 0);
  Gxt_pix_swap_add(2, 0);
  Gxt_pix_swap_add(4, 0);
  Gxt_pix_swap_add(5, 0);
  Gxt_pix_swap_add(6, 0);
  Gxt_pix_swap_add(8, 0);
  Gxt_pix_swap_add(9, 0);
  Gxt_pix_swap_add(10, 0);
  Gxt_pix_swap_add(12, 0);
  Gxt_pix_swap_add(13, 0);
  Gxt_pix_swap_add(14, 0);
  *(ushort *)&G.Ctpage = Swap16(0xA00);
  Tim_page_load(pTex);
  Gxt_pix_swap_add(1, 0);
  Gxt_pix_swap_add(2, 0);
  Gxt_pix_swap_add(3, 0);
  Gxt_pix_swap_add(4, 0);
  Gxt_pix_swap_add(5, 0);
  Gxt_pix_swap_add(6, 0);
  Gxt_pix_swap_add(7, 0);
  Gxt_pix_swap_add(8, 0);
  Gxt_pix_swap_add(9, 0);
  Gxt_pix_swap_add(10, 0);
  Gxt_pix_swap_add(11, 0);
  *(ushort *)&G.Ctpage = Swap16(0xA02);
  Tim_page_load(pTex);
  p = (ulong *)(pSt->pFile + 4);
  p += 6;
  pTex = pSt->pFile + Swap32(*p);
  *(ushort *)&G.Ctpage = Swap16(0x1A18);
  if (Tera_tex_load(0x17, pTex, 1, 0x7E80) == 0) {
    DPRINTF("k_SprTimFileLoad failed.\n");
  }
  fn_80138C24(pTex);
  p = (ulong *)(pSt->pFile + 4);
  p += 4;
  pTex = pSt->pFile + Swap32(*p);
}

#define MAP_FLG_SET(No, Bit)   pFlg = &G.Map_flg[((No) << 1) + ((Bit) >> 5)];   *pFlg |= 0x80000000 >> ((Bit) & 0x1F)

/* Sets the map flag of a stage/room (and of a few rooms seen with it), then marks its map. */
void St_room_set(uchar Stage, uchar Room) {
  ulong *pFlg;
  uchar Bit;
  uchar No;

  if (Stage == 0 && Room == 0x10) {
    MAP_FLG_SET(Stage, Room);
  }
  if (Stage == 1 && Room == 0) {
    MAP_FLG_SET(Stage, Room);
  }
  if (Stage == 1 && Room == 1) {
    No = 0;
    Bit = 0x2F;
    MAP_FLG_SET(No, Bit);
  }
  if (Stage == 3 && Room == 0x15) {
    MAP_FLG_SET(Stage, Room);
  }
  St_map_room_conv(&Stage, &Room);
  MAP_FLG_SET(Stage, Room);
  Flg_on(&G.Map_o_flg[0], Stage);
}

ulong St_map_flg_ck(uchar No, uchar Bit) {
  ulong *pFlg;
  ulong Ret;

  pFlg = &G.Map_flg[(No << 1) + (Bit >> 5)];
  Ret = *pFlg & (0x80000000 >> (Bit & 0x1F));
  return Ret;
}

ulong St_map_room_ck(uchar Map, uchar Room) {
  ST_WORK *pSt;
  ushort Here;

  pSt = &St;
  Here = (ushort)pSt->Now_map << 8 | St.Room_no;
  switch (Map) {
  case 0:
    if (Room >= 0x11 && Room <= 0x1A) {
      return 0;
    }
    break;
  case 1:
    /* the train cutscene in 20C played */
    if ((Here == ROOM_ID(0x20C) || Here == ROOM_ID(0x215)) && Flg_ck(G.Scenario_flg, 0x3A) && Room != 0xC) {
      return 0;
    }
    if (G.Stage_no >= 2 && G.Stage_no <= 4 && Room == 0xC) {
      return 0;
    }
    if (Here == ROOM_ID(0x20F)) {
      if (Room == 0x10) {
        return 0;
      }
    } else if (Room == 0xF) {
      return 0;
    }
    if (Here == ROOM_ID(0x212)) {
      if (Room == 0x11) {
        return 0;
      }
    } else if (Room == 0x12) {
      return 0;
    }
    break;
  case 3:
    /* 415's quake event started (415 is drawn, not 411) */
    if (Flg_ck(G.Scenario_flg, 0xC4)) {
      if (Room == 0x11) {
        return 0;
      }
    } else if (Room == 0x15) {
      return 0;
    }
    if (Here == ROOM_ID(0x410)) {
      if (Room == 0x11) {
        return 0;
      }
      if (Room == 0x15) {
        return 0;
      }
      if (Room == 0xD) {
        return 0;
      }
    } else if (Room == 0x10) {
      return 0;
    }
    break;
  }
  if (St.Floor_flg && St.Floor != (uchar)St_map_floor_get(pSt, Map, Room)) {
    return 0;
  }
  return 1;
}

ulong St_map_part_ck(uchar Map, uchar Room, uchar Part) {
  ST_WORK *pM;
  char Floor;
  ushort Here;
  ulong *pItem_flg;
  ulong *pItem_flg2;
  ulong *pScenario_flg;
  ulong *pKey_flg;
  ulong *pRoom_flg;
  uchar *p;

  pM = &St;
  Floor = PL->nFloor;
  Here = (ushort)pM->Now_map << 8 | St.Room_no;
  pItem_flg = G.Item_flg;
  pItem_flg2 = G.Item_flg2;
  pScenario_flg = G.Scenario_flg;
  pKey_flg = G.Key_flg;
  pRoom_flg = G.Room_flg;
  p = St.pMap;
  p += Swap32(((ulong *)St.pMap)[3]);
  if (!Flg_ck(G.Map_i_flg, Map)) {
    for (; (char)p[0] != -1; p += 4) {
      if (p[0] == Room && p[1] == Part) {
        if (p[3]) {
          if (!Flg_ck(G.Scenario_flg, p[2])) {
            return 0;
          }
        } else if (!Flg_ck(G.Key_flg, p[2])) {
          return 0;
        }
      }
    }
  }
  switch (St.Map_view_no) {
  case 1:
    if (Map == 0 && Room == 0 && Part == 0) {
      return 0;
    }
    if (Map == 4 && Room == 3 && Part == 2) {
      return 0;
    }
    if (Map == 4 && Room == 3 && Part == 3) {
      return 0;
    }
    break;
  case 2:
    if (Map == 0 && Room == 0 && Part == 1) {
      return 0;
    }
    if (Map == 4 && Room == 3 && Part == 0) {
      return 0;
    }
    break;
  default:
    if (Map == 0 && Room == 0 && Part == 1) {
      return 0;
    }
    if (Map == 4 && Room == 3 && Part == 2) {
      return 0;
    }
    if (Map == 4 && Room == 3 && Part == 3) {
      return 0;
    }
    break;
  }
  switch (Map) {
  case 0:
    if (Here == ROOM_ID(0x101) && Floor <= 2) {
      if (Room == 0 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 1) {
        return 0;
      }
      if (Room == 1 && Part == 2) {
        return 0;
      }
    } else {
      if (Room == 1 && Part == 0) {
        return 0;
      }
    }
    if (Here == ROOM_ID(0x10D) && Room == 0xD && Part == 1) {
      return 0;
    }
    if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
      return 1;
    }
    /* in 104, or its Lighter Oil taken */
    if (Here == ROOM_ID(0x104) || Flg_ck(pItem_flg, 0x3B)) {
      if (Room == 4 && Part == 2) {
        return 0;
      }
      if (Room == 4 && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 4 && Part == 1) {
        return 0;
      }
    }
    /* in 107, or its Empty Lighter taken */
    if (Here == ROOM_ID(0x107) || Flg_ck(pItem_flg, 0xC)) {
      if (Room == 7 && Part == 1) {
        return 0;
      }
      if (Room == 7 && Part == 2) {
        return 0;
      }
      if (Room == 7 && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 7 && Part == 0) {
        return 0;
      }
    }
    /* in 11B/11C, or 11C's Oil Additive taken */
    if (Here == ROOM_ID(0x11B) || Here == ROOM_ID(0x11C) || Flg_ck(pItem_flg, 0x23)) {
      if (Room == 0x1B && Part == 1) {
        return 0;
      }
      if (Room == 0x1B && Part == 2) {
        return 0;
      }
      if (Room == 0x1B && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 0x1C && Part == 0) {
        return 0;
      }
      if (Room == 0x1B && Part == 0) {
        return 0;
      }
    }
    /* 201's cutscene after the Oil Additive played */
    if (Flg_ck(pScenario_flg, 0x8D)) {
      if (Room == 0x2F && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 0x2F && Part == 1) {
        return 0;
      }
    }
    break;
  case 1:
    if (Here == ROOM_ID(0x201) && Floor <= 8) {
      if (Room == 0 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 1) {
        return 0;
      }
      if (Room == 1 && Part == 2) {
        return 0;
      }
      if (Room == 1 && Part == 3) {
        return 0;
      }
      if (Room == 1 && Part == 4) {
        return 0;
      }
      if (Room == 1 && Part == 5) {
        return 0;
      }
      if (Room == 1 && Part == 6) {
        return 0;
      }
      if (Room == 1 && Part == 0xB) {
        return 0;
      }
      if (Room == 1 && Part == 0xC) {
        return 0;
      }
      if (Room == 1 && Part == 0xD) {
        return 0;
      }
    } else {
      if (Room == 0 && Part == 4) {
        return 0;
      }
      if (Room == 1 && Part == 7) {
        return 0;
      }
      if (Room == 1 && Part == 8) {
        return 0;
      }
      if (Room == 1 && Part == 9) {
        return 0;
      }
      if (Room == 1 && Part == 0xA) {
        return 0;
      }
    }
    if (Here == ROOM_ID(0x204)) {
      if (Room == 3 && Part == 1) {
        return 0;
      }
    } else {
      if (Room == 4 && Part == 2) {
        return 0;
      }
    }
    if (Here == ROOM_ID(0x20A) && Floor <= 3) {
      if (Room == 0xA && Part == 0) {
        return 0;
      }
      if (Room == 0xA && Part == 2) {
        return 0;
      }
      if (Room == 0xA && Part == 3) {
        return 0;
      }
      if (Room == 0xB && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 0xA && Part == 1) {
        return 0;
      }
      /* 20A's ladder event played (route to 20B) */
      if (Flg_ck(pScenario_flg, 0xD6)) {
        if (Room == 0xA && Part == 2) {
          return 0;
        }
      } else {
        if (Room == 0xA && Part == 3) {
          return 0;
        }
      }
    }
    if (Here == ROOM_ID(0x210) && Floor >= 4) {
      if (Room == 0x10 && Part == 0) {
        return 0;
      }
      if (Room == 0x10 && Part == 1) {
        return 0;
      }
    } else {
      if (Room == 0x10 && Part == 2) {
        return 0;
      }
    }
    if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
      return 1;
    }
    /* in 201, or its Power Cable taken */
    if (Here == ROOM_ID(0x201) || Flg_ck(pItem_flg, 0x2F)) {
      if (Room == 1 && Part == 1) {
        return 0;
      }
      if (Room == 1 && Part == 2) {
        return 0;
      }
      if (Room == 1 && Part == 3) {
        return 0;
      }
      if (Room == 1 && Part == 4) {
        return 0;
      }
      if (Room == 1 && Part == 5) {
        return 0;
      }
      if (Room == 1 && Part == 6) {
        return 0;
      }
      if (Room == 1 && Part == 0xB) {
        return 0;
      }
    } else {
      if (Room == 1 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 0xC) {
        return 0;
      }
      if (Room == 1 && Part == 0xD) {
        return 0;
      }
    }
    /* in 20C, or its Wrench taken */
    if (Here == ROOM_ID(0x20C) || Flg_ck(pItem_flg, 0x21)) {
      if (Room == 0xC && Part == 3) {
        return 0;
      }
      if (Room == 0xC && Part == 4) {
        return 0;
      }
    } else {
      if (Room == 0xC && Part == 0) {
        return 0;
      }
      if (Room == 0xC && Part == 1) {
        return 0;
      }
      if (Room == 0xC && Part == 2) {
        return 0;
      }
    }
    /* in 20D, or its Machine Oil taken */
    if (Here == ROOM_ID(0x20D) || Flg_ck(pItem_flg, 0x22)) {
      if (Room == 0xD && Part == 2) {
        return 0;
      }
      if (Room == 0xD && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 0xD && Part == 0) {
        return 0;
      }
    }
    /* in 20F/210, the Nemesis chase in 20F played, or 20F's Green Gem taken */
    if (Here == ROOM_ID(0x210) || Here == ROOM_ID(0x20F) || Flg_ck(pScenario_flg, SCE_CHASE_20F) || Flg_ck(pItem_flg, 0x5F)) {
      if (Room == 0x10 && Part == 5) {
        return 0;
      }
      if (Room == 0x10 && Part == 6) {
        return 0;
      }
    } else {
      if (Room == 0x10 && Part == 0) {
        return 0;
      }
      if (Room == 0x10 && Part == 1) {
        return 0;
      }
      if (Room == 0x10 && Part == 2) {
        return 0;
      }
      if (Room == 0x10 && Part == 3) {
        return 0;
      }
    }
    /* in 211/212, the Nemesis chase in 211 played, or 212's Green Gem taken */
    if (Here == ROOM_ID(0x211) || Here == ROOM_ID(0x212) || Flg_ck(pScenario_flg, SCE_CHASE_211) || Flg_ck(pItem_flg, 0x40)) {
      if (Room == 0x11 && Part == 1) {
        return 0;
      }
      if (Room == 0x11 && Part == 2) {
        return 0;
      }
      if (Room == 0x11 && Part == 3) {
        return 0;
      }
    } else {
      if (Room == 0x11 && Part == 0) {
        return 0;
      }
    }
    /* in 213/214, or 214's Fuse taken */
    if (Here == ROOM_ID(0x213) || Here == ROOM_ID(0x214) || Flg_ck(pItem_flg, 0x24)) {
      if (Room == 0x14 && Part == 4) {
        return 0;
      }
      if (Room == 0x14 && Part == 5) {
        return 0;
      }
      if (Room == 0x14 && Part == 6) {
        return 0;
      }
    } else {
      if (Room == 0x13 && Part == 0) {
        return 0;
      }
      if (Room == 0x14 && Part == 0) {
        return 0;
      }
      if (Room == 0x14 && Part == 1) {
        return 0;
      }
      if (Room == 0x14 && Part == 2) {
        return 0;
      }
      if (Room == 0x14 && Part == 3) {
        return 0;
      }
    }
    /* 201's cutscene after the Oil Additive played */
    if (Flg_ck(pScenario_flg, 0x8D)) {
      if (Room == 1 && Part == 0xC) {
        return 0;
      }
    } else {
      if (Room == 1 && Part == 0xD) {
        return 0;
      }
    }
    /* the gas station event played (20E becomes 217) */
    if (Flg_ck(pScenario_flg, 0x9D)) {
      if (Room == 0xD && Part == 0) {
        return 0;
      }
      if (Room == 0xD && Part == 2) {
        return 0;
      }
      if (Room == 0xD && Part == 3) {
        return 0;
      }
      if (Room == 0xE && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 0xD && Part == 4) {
        return 0;
      }
      if (Room == 0xE && Part == 2) {
        return 0;
      }
    }
    break;
  case 2:
    /* 30F's cutscene played: its stairs are gone */
    if (Flg_ck(pScenario_flg, 0xC8)) {
      if (Room == 2 && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 1 && Part == 1) {
        return 0;
      }
    }
    /* 30D entered (Carlos lies there) */
    if (Flg_ck(pScenario_flg, 0x37)) {
      if (Room == 3 && Part == 0) {
        return 0;
      }
      if (Room == 4 && Part == 0) {
        return 0;
      }
      if (Room == 0xA && Part == 0) {
        return 0;
      }
      if (Room == 0xB && Part == 0) {
        return 0;
      }
      if (Room == 0xC && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 3 && Part == 1) {
        return 0;
      }
      if (Room == 4 && Part == 1) {
        return 0;
      }
      if (Room == 0xA && Part == 1) {
        return 0;
      }
      if (Room == 0xB && Part == 1) {
        return 0;
      }
      if (Room == 0xC && Part == 1) {
        return 0;
      }
    }
    break;
  case 3:
    if (Here == ROOM_ID(0x416) && Floor <= 9) {
      if (Room == 0x16 && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 0x16 && Part == 1) {
        return 0;
      }
      if (Room == 0x16 && Part == 2) {
        return 0;
      }
    }
    /* 400's door to 401 unlocked */
    if (Flg_ck(pKey_flg, 9)) {
      if (Room == 0 && Part == 8) {
        return 0;
      }
      if (Room == 0 && Part == 9) {
        return 0;
      }
      if (Room == 0 && Part == 0xA) {
        return 0;
      }
      if (Room == 0 && Part == 0xB) {
        return 0;
      }
      if (Room == 0 && Part == 0xC) {
        return 0;
      }
    } else {
      if (Room == 1) {
        return 0;
      }
      if (Room == 0xC) {
        return 0;
      }
      if (Room == 0xD) {
        return 0;
      }
      if (Room == 0xE) {
        return 0;
      }
      if (Room == 0xF) {
        return 0;
      }
      if (Room == 0x10) {
        return 0;
      }
      if (Room == 0x11) {
        return 0;
      }
      if (Room == 0x12) {
        return 0;
      }
      if (Room == 0x13) {
        return 0;
      }
      if (Room == 0x14) {
        return 0;
      }
      if (Room == 0x15) {
        return 0;
      }
    }
    /* Vaccine Medium (40B) and Vaccine Base (406) taken */
    if (Flg_ck(pItem_flg2, 0x27) && Flg_ck(pItem_flg2, 0x36)) {
      if (Room == 0 && Part == 0x10) {
        return 0;
      }
      if (Room == 0 && Part == 0x11) {
        return 0;
      }
    } else {
      if (Room == 0 && Part == 0x12) {
        return 0;
      }
    }
    /* the hospital is gone (417) */
    if (Flg_ck(pScenario_flg, 0xBB)) {
      if (Room == 0 && Part == 0) {
        return 0;
      }
      if (Room == 0 && Part == 0x10) {
        return 0;
      }
      if (Room == 0 && Part == 0x11) {
        return 0;
      }
      if (Room == 0 && Part == 0x12) {
        return 0;
      }
    } else {
      if (Room == 0 && Part == 0xD) {
        return 0;
      }
      if (Room == 0 && Part == 0xE) {
        return 0;
      }
      if (Room == 0 && Part == 0x13) {
        return 0;
      }
    }
    /* 415's quake event started */
    if (Flg_ck(G.Scenario_flg, 0xC4)) {
      if (Room == 0x10 && Part == 4) {
        return 0;
      }
    } else {
      if (Room == 0x10 && Part == 5) {
        return 0;
      }
    }
    break;
  case 4:
    /* in 50D after its cutscene, or in 50E/50F */
    if ((Here == ROOM_ID(0x50D) && Flg_ck(pRoom_flg, 0x1D)) || Here == ROOM_ID(0x50E) || Here == ROOM_ID(0x50F)) {
      if (Room == 0xD && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 0xD && Part == 1) {
        return 0;
      }
    }
    /* 503's water section not seen yet */
    if (!Flg_ck(G.Rnd_flg, 0x45)) {
      if (Room == 3 && Part == 1) {
        return 0;
      }
      if (Room == 7 && Part == 1) {
        return 0;
      }
    }
    break;
  }
  return 1;
}

uchar St_map_part_col(uchar Map, uchar Room, uchar No) {
  MAP_DOOR *p;
  ST_WORK *pSt;
  ushort Here;

  pSt = &St;
  Here = (ushort)pSt->Now_map << 8 | St.Room_no;
  p = (MAP_DOOR *)St.pMap;
  p = (MAP_DOOR *)((uchar *)p + Swap32(((ulong *)St.pMap)[3]));
  if (Room < 0x30 && !St_map_flg_ck(Map, Room)) {
    return 5;
  }
  switch (Map) {
  case 0:
    if (Room == 0x2F && !St_map_flg_ck(1, 1)) {
      return 5;
    }
    if (Room == 0x10 && !St_map_flg_ck(5, 0)) {
      return 5;
    }
    break;
  case 1:
    if (Room == 0 && !St_map_flg_ck(0, 0x26)) {
      return 5;
    }
    if (Room == 0xC && Room == pSt->Room_no) {
      if (PL->Pos_x < -11630) {
        if (No == 1) {
          return 0;
        }
      } else if (No == 0) {
        return 0;
      }
    }
    break;
  case 3:
    if (Room == 0 && (No == 8 || No == 9 || No == 0xA || No == 0xB || No == 0xC || No == 0xF ||
                      No == 0x10 || No == 0x11 || No == 0x12 || No == 0x13)) {
      return 0;
    }
    break;
  case 4:
    if (Here == ROOM_ID(0x503)) {
      /* in 503's water section */
      if (Flg_ck(G.Scenario_flg, 0xF1)) {
        if (G.Room_no_old == 0x503) {
          if (Room == 3 && No == 0) {
            return 0;
          }
          if (Room == 3 && No == 1) {
            return 2;
          }
        } else {
          if (Room == 3 && No == 0) {
            return 0;
          }
          if (Room == 3 && No == 1) {
            return 0;
          }
          if (Room == 7 && No == 1) {
            return 2;
          }
        }
      } else if (Room == 3 && No == 1) {
        return 0;
      }
    }
    if (Room == 7 && No == 1) {
      return 0;
    }
    break;
  }
  if (!Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    p = (MAP_DOOR *)St.pMap;
    p = (MAP_DOOR *)((uchar *)p + Swap32(((ulong *)St.pMap)[3]));
    for (; p->Room != -1; p++) {
      if ((uchar)p->Room == Room && (uchar)p->No == No) {
        if (p->Type) {
          if (!Flg_ck(G.Scenario_flg, p->Flg)) {
            return 5;
          }
        } else if (!Flg_ck(G.Key_flg, p->Flg)) {
          return 5;
        }
      }
    }
  }
  if (pSt->Map_no == pSt->Now_map && Room == pSt->Room_no) {
    return 2;
  }
  return 0;
}

long St_map_part_blink(uchar Map, uchar Room, uchar No) {
  switch (St.Map_view_no) {
  case 1:
    if (Map == 0 && Room == 0 && No == 1) {
      return 1;
    }
    break;
  case 2:
    if (Map == 4 && Room == 3 && No == 2) {
      return 1;
    }
    break;
  }
  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    return 0;
  }
  switch (Map) {
  case 0:
    if (Room == 4 && No == 3) {
      return 1;
    }
    if (Room == 7 && No == 3) {
      return 1;
    }
    if (Room == 0x1B && No == 3) {
      return 1;
    }
    break;
  case 1:
    if (Room == 1 && No == 4) {
      return 1;
    }
    if (Room == 1 && No == 5) {
      return 1;
    }
    if (Room == 1 && No == 6) {
      return 1;
    }
    if (Room == 1 && No == 0xB) {
      return 1;
    }
    if (Room == 0xC && No == 4) {
      return 1;
    }
    if (Room == 0xD && No == 3) {
      return 1;
    }
    if (Room == 0x10 && No == 6) {
      return 1;
    }
    if (Room == 0x11 && No == 3) {
      return 1;
    }
    if (Room == 0x14 && No == 6) {
      return 1;
    }
    break;
  case 3:
    if (Room == 0 && No == 9) {
      return 1;
    }
    if (Room == 0 && No == 0xA) {
      return 1;
    }
    if (Room == 0 && No == 0xB) {
      return 1;
    }
    if (Room == 0 && No == 0xC) {
      return 1;
    }
    if (Room == 0 && No == 0x11) {
      return 1;
    }
    break;
  }
  return 0;
}

ulong St_map_door_ck(uchar Map, uchar Room, uchar Part) {
  ST_WORK *pM;
  char Floor;
  ushort Here;
  uchar Got;
  ulong *pItem_flg;
  ulong *pItem_flg2;
  ulong *pScenario_flg;
  ulong *pKey_flg;
  ulong *pRoom_flg;
  ulong *pStatus_flg;
  uchar *p;

  pM = &St;
  Floor = PL->nFloor;
  Here = (ushort)pM->Now_map << 8 | St.Room_no;
  Got = Flg_ck(G.Map_i_flg, Map);
  pItem_flg = G.Item_flg;
  pItem_flg2 = G.Item_flg2;
  pScenario_flg = G.Scenario_flg;
  pKey_flg = G.Key_flg;
  pRoom_flg = G.Room_flg;
  pStatus_flg = &G.Status_flg;
  switch (Map) {
  case 0:
    if (Here == ROOM_ID(0x101) && Floor <= 2) {
      if (Room == 0 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 0) {
        return 0;
      }
    }
    if (Here != ROOM_ID(0x10D) && Room == 0xD) {
      return 0;
    }
    if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
      return 1;
    }
    /* not in 107, its Empty Lighter not taken */
    if (Here != ROOM_ID(0x107) && !Flg_ck(pItem_flg, 0xC) && Room == 7) {
      return 0;
    }
    /* not in 11B/11C, 11C's Oil Additive not taken */
    if (Here != ROOM_ID(0x11B) && Here != ROOM_ID(0x11C) && !Flg_ck(pItem_flg, 0x23)) {
      if (Room == 0x1B) {
        return 0;
      }
      if (Room == 0x1C) {
        return 0;
      }
    }
    /* 201's live selection: first choice or none */
    if (!Flg_ck(pScenario_flg, 0x56) && Room == 0x26 && Part == 2) {
      return 0;
    }
    break;
  case 1:
    if (Here == ROOM_ID(0x201) && Floor <= 8) {
      if (Room == 0 && Part == 0) {
        return 0;
      }
      if (Room == 0 && Part == 1) {
        return 0;
      }
      if (Room == 1 && Part == 0) {
        return 0;
      }
      if (Room == 1 && Part == 1) {
        return 0;
      }
    } else if (Room == 1 && Part == 2) {
      return 0;
    }
    if (Here == ROOM_ID(0x204)) {
      if (Room == 3 && Part == 1) {
        return 0;
      }
    } else if (Room == 4 && Part == 0) {
      return 0;
    }
    if (Here == ROOM_ID(0x20A) && Floor <= 3) {
      if (Room == 0xA && Part == 0) {
        return 0;
      }
      if (Room == 0xA && Part == 1) {
        return 0;
      }
      if (Room == 0xB && Part == 0) {
        return 0;
      }
      if (Room == 0xB && Part == 3) {
        return 0;
      }
    } else if (Room == 0xA && Part == 2) {
      return 0;
    }
    /* 20A's ladder event not played */
    if (!Flg_ck(pScenario_flg, 0xD6) && Room == 0xB && Part == 3) {
      return 0;
    }
    if (Here == ROOM_ID(0x210) && Floor >= 4) {
      if (Room == 0x10 && Part == 0) {
        return 0;
      }
      if (Room == 0x10 && Part == 1) {
        return 0;
      }
      if (Room == 0x10 && Part == 2) {
        return 0;
      }
    } else if (Room == 0x10 && Part == 3) {
      return 0;
    }
    if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
      if (Room == 0x10 && Part == 1) {
        return 0;
      }
      if (Room == 0x10 && Part == 2) {
        return 0;
      }
      return 1;
    }
    /* not in 201, its Power Cable not taken */
    if (Here != ROOM_ID(0x201) && !Flg_ck(pItem_flg, 0x2F) && Room == 1) {
      return 0;
    }
    /* not in 20C, its Wrench not taken */
    if (Here != ROOM_ID(0x20C) && !Flg_ck(pItem_flg, 0x21) && Room == 0xC) {
      return 0;
    }
    /* not in 20D, its Machine Oil not taken */
    if (Here != ROOM_ID(0x20D) && !Flg_ck(pItem_flg, 0x22) && Room == 0xD) {
      return 0;
    }
    /* not in 20F/210, no chase in 20F, 20F's Green Gem not taken */
    if (Here != ROOM_ID(0x210) && Here != ROOM_ID(0x20F) && !Flg_ck(pScenario_flg, SCE_CHASE_20F) && !Flg_ck(pItem_flg, 0x5F) && Room == 0x10) {
      return 0;
    }
    /* not in 211/212, no chase in 211, 212's Green Gem not taken */
    if (Here != ROOM_ID(0x211) && Here != ROOM_ID(0x212) && !Flg_ck(pScenario_flg, SCE_CHASE_211) && !Flg_ck(pItem_flg, 0x40) && Room == 0x11) {
      return 0;
    }
    /* not in 213/214, 214's Fuse not taken */
    if (Here != ROOM_ID(0x213) && Here != ROOM_ID(0x214) && !Flg_ck(pItem_flg, 0x24)) {
      if (Room == 0x13) {
        return 0;
      }
      if (Room == 0x14) {
        return 0;
      }
    }
    /* 201's live selection: first choice or none */
    if (!Flg_ck(pScenario_flg, 0x56) && Room == 0 && Part == 1) {
      return 0;
    }
    /* the gas station event played (20E becomes 217) */
    if (Flg_ck(pScenario_flg, 0x9D)) {
      if (Room == 0xD) {
        return 0;
      }
      if (Room == 0xE && Part == 1) {
        return 0;
      }
    }
    /* 214's emergency exit not unlocked */
    if (!Flg_ck(pScenario_flg, 0x60) && Room == 0x14 && Part == 8) {
      return 0;
    }
    if (G.Stage_no >= 2 && G.Stage_no <= 4) {
      if (Room == 0xB && Part == 1) {
        return 0;
      }
      if (Room == 0xB && Part == 2) {
        return 0;
      }
      if (Room == 0xC) {
        return 0;
      }
    }
    break;
  case 2:
    /* 30F's cutscene played: its stairs are gone */
    if (Flg_ck(pScenario_flg, 0xC8)) {
      if (Room == 1 && Part == 2) {
        return 0;
      }
      if (Room == 2 && Part == 0) {
        return 0;
      }
    }
    /* 30D entered (Carlos lies there) */
    if (Flg_ck(pScenario_flg, 0x37)) {
      if (Room == 1 && Part == 1) {
        return 0;
      }
      if (Room == 3) {
        return 0;
      }
      if (Room == 4 && Part == 1) {
        return 0;
      }
      if (Room == 0xA) {
        return 0;
      }
      if (Room == 0xB) {
        return 0;
      }
      if (Room == 0xC) {
        return 0;
      }
    }
    break;
  case 3:
    if ((Here != ROOM_ID(0x416) || Floor > 9) && Room == 0x16 && Part == 2) {
      return 0;
    }
    /* 400's door to 401 not unlocked */
    if (!Flg_ck(pKey_flg, 9)) {
      if (Room == 1) {
        return 0;
      }
      if (Room == 0xC) {
        return 0;
      }
      if (Room == 0xD) {
        return 0;
      }
      if (Room == 0xE) {
        return 0;
      }
      if (Room == 0xF) {
        return 0;
      }
      if (Room == 0x10) {
        return 0;
      }
      if (Room == 0x11) {
        return 0;
      }
      if (Room == 0x12) {
        return 0;
      }
      if (Room == 0x13) {
        return 0;
      }
      if (Room == 0x14) {
        return 0;
      }
      if (Room == 0x15) {
        return 0;
      }
    }
    /* Vaccine Medium (40B) or Vaccine Base (406) not taken */
    if ((!Flg_ck(pItem_flg2, 0x27) || !Flg_ck(pItem_flg2, 0x36)) && Room == 0 && Part == 4) {
      return 0;
    }
    /* the hospital is gone (417) */
    if (Flg_ck(pScenario_flg, 0xBB)) {
      if (Room == 0 && Part == 3) {
        return 0;
      }
      if (Room == 0 && Part == 4) {
        return 0;
      }
    }
    break;
  case 4:
    /* Card Key not used on 500's lock */
    if (!Flg_ck(pScenario_flg, 0xEA) && Room == 0 && Part == 6) {
      return 0;
    }
    /* countdown running (STAT_TIMER) */
    if (Flg_ck(pStatus_flg, STAT_TIMER_NO)) {
      if (Room == 0 && Part == 4) {
        return 0;
      }
      if (Room == 0 && Part == 5) {
        return 0;
      }
      if (Room == 0xA && Part == 1) {
        return 0;
      }
      if (Room == 0xB && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 0 && Part == 7) {
        return 0;
      }
      if (Room == 0 && Part == 8) {
        return 0;
      }
      if (Room == 0xA && Part == 2) {
        return 0;
      }
      if (Room == 0xB && Part == 1) {
        return 0;
      }
    }
    /* 503's system lock to 508 released */
    if (Flg_ck(pKey_flg, 0x23)) {
      if (Room == 3 && Part == 1) {
        return 0;
      }
      if (Room == 8 && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 3 && Part == 3) {
        return 0;
      }
      if (Room == 8 && Part == 2) {
        return 0;
      }
    }
    /* in 509, its Card Key door opened */
    if (Here == ROOM_ID(0x509) && Flg_ck(pRoom_flg, 0x1A)) {
      if (Room == 8 && Part == 1) {
        return 0;
      }
      if (Room == 9 && Part == 0) {
        return 0;
      }
    } else {
      if (Room == 8 && Part == 3) {
        return 0;
      }
      if (Room == 9 && Part == 1) {
        return 0;
      }
    }
    if (Here == ROOM_ID(0x50D)) {
      if (Room == 0xC && Part == 1) {
        return 0;
      }
      if (Room == 0xD && Part == 0) {
        return 0;
      }
      /* 50D's lock can be opened (after its cutscene) */
      if (Flg_ck(pRoom_flg, 4)) {
        if (Room == 0xD && Part == 1) {
          return 0;
        }
        if (Room == 0xF && Part == 0) {
          return 0;
        }
      } else {
        if (Room == 0xD && Part == 2) {
          return 0;
        }
        if (Room == 0xF && Part == 1) {
          return 0;
        }
      }
    }
    break;
  }
  p = St.pMap;
  for (p += Swap32(((ulong *)St.pMap)[4]); (char)p[0] != -1; p += 4) {
    if (p[0] == Room && p[1] == Part) {
      if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
        return 0;
      }
      if (Got) {
        if (p[3] & 1) {
          if (Flg_ck(G.Scenario_flg, p[2])) {
            DPRINTF("get map0\n");
            return 0;
          }
        } else if (Flg_ck(G.Key_flg, p[2])) {
          DPRINTF("get map1\n");
          return 0;
        }
      } else {
        if (p[3] & 0x10) {
          return 0;
        }
        if (p[3] & 1) {
          if (Flg_ck(G.Scenario_flg, p[2])) {
            DPRINTF("no map0\n");
            return 0;
          }
        } else if (Flg_ck(G.Key_flg, p[2])) {
          DPRINTF("no map1\n");
          return 0;
        }
      }
    }
  }
  return 1;
}

long St_map_door_lock_ck(uchar Map, uchar Room, uchar No) {
  MAP_DOOR *p;

  if (Flg_ck(&G.System_flg, SYS_MERCENARIES_NO)) {
    switch (Map) {
    case 0:
      if (Room == 9 && No == 3) {
        return 1;
      }
      if (Room == 0xC && No == 0) {
        return 1;
      }
      if (Room == 6 && No == 3) {
        return 1;
      }
      if (Room == 0xF && No == 0) {
        return 1;
      }
      if (Room == 0xA && No == 2) {
        return 1;
      }
      if (Room == 0x10 && No == 0) {
        return 1;
      }
      break;
    case 1:
      if (Room == 0xB && No == 2) {
        return 1;
      }
      if (Room == 0xC && No == 1) {
        return 1;
      }
      if (Room == 0xC && No == 2) {
        return 1;
      }
      if (Room == 0xC && No == 3) {
        return 1;
      }
      if (Room == 6 && No == 1) {
        return 1;
      }
      if (Room == 0x16 && No == 0) {
        return 1;
      }
      if (Room == 4 && No == 2) {
        return 1;
      }
      if (Room == 0x14 && No == 1) {
        return 1;
      }
      if (Room == 8 && No == 1) {
        return 1;
      }
      if (Room == 8 && No == 2) {
        return 1;
      }
      break;
    }
    return 0;
  }
  p = (MAP_DOOR *)St.pMap;
  p = (MAP_DOOR *)((uchar *)p + Swap32(((ulong *)St.pMap)[2]));
  for (; p->Room != -1; p++) {
    if ((uchar)p->Room == Room && (uchar)p->No == No) {
      switch (p->Type) {
      case 0:
        if (!Flg_ck(G.Key_flg, p->Flg)) {
          return 1;
        }
        break;
      case 1:
        if (!Flg_ck(G.Scenario_flg, p->Flg)) {
          return 1;
        }
        break;
      case 2:
        if (!Flg_ck(G.Enemy_flg, p->Flg)) {
          return 1;
        }
        break;
      case 3:
        if (!Flg_ck(G.Enemy_flg2, p->Flg)) {
          return 1;
        }
        break;
      }
    }
  }
  return 0;
}

long St_map_floor_get(ST_WORK *pSt, uchar Map, uchar Room) {
  uchar Stage;
  ushort Stage_room;

  Stage = *(uchar *)&PL->nFloor;
  Stage_room = ((ushort)pSt->Now_map << 8) | (&St)->Room_no;
  switch (Map) {
  case 2:
    if (Room == 12) {
      return 2;
    }
    if (Room >= 10) {
      return 1;
    }
    return 0;
  case 4:
    if (Room <= 3) {
      return 1;
    }
    if (Room >= 8 && Room <= 10) {
      return 1;
    }
    if (Room >= 11 && Room <= 17) {
      return 0;
    }
    if (Room == 6) {
      return 0;
    }
    if (Room >= 4 && Room <= 7) {
      return 0;
    }
    break;
  case 5:
    if (Room >= 8) {
      return 1;
    }
    return 0;
  case 6:
    if (Room >= 5 && Room <= 8) {
      return 2;
    }
    if (Room <= 4) {
      return 1;
    }
    if (Room >= 9) {
      return 0;
    }
    break;
  }
  return 0;
}

void St_map_room_conv(uchar *pStage, uchar *pRoom) {
  long i;

  if (*pStage == 1 && *pRoom == 15 && PL->Pos_x >= -8822) {
    *pRoom = 16;
    return;
  }
  if (*pStage == 3 && *pRoom == 21 && PL->Pos_x >= 800) {
    *pRoom = 17;
    return;
  }
  /* 502 reached by its elevator */
  if (*pStage == 4 && *pRoom == 2 && Flg_ck(&G.Room_flg[0], 0x1F)) {
    *pRoom = 17;
    return;
  }
  /* 30F's stairs still there */
  if (*pStage == 2 && *pRoom == 23 && PL->Pos_z > -11301 && !Flg_ck(&G.Scenario_flg[0], 200)) {
    *pRoom = 2;
  }
  if (*pStage >= 5) {
    *pStage -= 5;
  }
  for (i = 0; St_map_room_tbl[i].Stage != 0xFF; i++) {
    if (*pStage == St_map_room_tbl[i].Stage && *pRoom == St_map_room_tbl[i].Room) {
      *pStage = St_map_room_tbl[i].Map;
      *pRoom = St_map_room_tbl[i].Map_room;
    }
  }
}
