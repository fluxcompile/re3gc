#include "types.h"
#include "game_work.h"
#include "sub.h"
#include "os_func.h"

/* Tiled object models (type 1): each tile is shown only while its center is inside the current cut. */

/* One tile polygon (0x10 bytes); bit 15 of Flg hides it. */
typedef struct {
  uchar pad0[6];
  ushort Flg; /* 0x06 */
  uchar pad8[8];
} OM_TILE;

typedef struct OM_TILE_MODEL {
  uchar pad0[0x10];
  OM_TILE *pTile; /* 0x10 */
  uchar pad14[2];
  ushort nTile;   /* 0x16 */
} OM_TILE_MODEL;

/* Width and depth of each tiled model, in tiles. */
static uchar Om_tile_size[25][2] = {
  { 3, 11 }, { 2, 12 }, { 1, 8 }, { 2, 5 }, { 2, 14 }, { 3, 12 },
  { 3, 12 }, { 3, 12 }, { 1, 12 }, { 2, 13 }, { 2, 13 }, { 2, 13 },
  { 2, 13 }, { 2, 15 }, { 2, 15 }, { 2, 3 }, { 1, 1 }, { 2, 7 },
  { 3, 5 }, { 6, 4 }, { 2, 4 }, { 6, 4 }, { 2, 1 }, { 2, 15 },
  { 0, 0 },
};
/* First row of each model in Om_tile_mask. */
static uchar Om_tile_ofs[25] = {
  0x00, 0x0B, 0x17, 0x1F, 0x24, 0x32, 0x3E, 0x4A, 0x56, 0x62, 0x6F, 0x7C,
  0x89, 0x96, 0xA5, 0xB4, 0xB7, 0xB8, 0xBF, 0xC4, 0xC8, 0xCC, 0xD0, 0xD1,
  0xE0,
};
/* One bit mask per row: bit 15 is the first tile. */
static ushort Om_tile_mask[0xE0] = {
  0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xF000,
  0xF000, 0xF000, 0xF000, 0xF000, 0xF000, 0xF000, 0xF000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0xE000, 0x8000, 0x8000,
  0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000,
  0x8000, 0x8000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0x8000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xE000,
  0xE000, 0xE000, 0xE000, 0xE000, 0xFC00, 0xFC00, 0xFC00, 0xFC00,
  0xC000, 0xC000, 0x4000, 0x4000, 0x4C00, 0xCC00, 0xFC00, 0xFC00,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
  0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
};
static uchar Om_tile_tbl[27][4] = {
  { 3, 6, 3, 12 }, { 0, 0, 0, 18 }, { 12, 15, 18, 18 }, { 6, 15, 0, 18 }, { 18, 0, 18, 18 }, { 15, 6, 15, 12 },
  { 18, 0, 12, 3 }, { 0, 0, 6, 3 }, { 6, 12, 6, 15 }, { 3, 12, 0, 18 }, { 15, 12, 18, 18 }, { 12, 12, 12, 15 },
  { 18, 0, 15, 6 }, { 12, 3, 12, 6 }, { 6, 3, 6, 6 }, { 0, 0, 3, 6 }, { 6, 6, 6, 12 }, { 3, 6, 3, 12 },
  { 12, 12, 12, 15 }, { 6, 12, 6, 15 }, { 15, 6, 15, 12 }, { 12, 6, 12, 12 }, { 12, 3, 12, 6 }, { 6, 3, 6, 6 },
  { 12, 6, 12, 12 }, { 6, 6, 6, 12 }, { 0, 0, 0, 0 },
};

uchar *Om_tile_init(OM_WORK *pOm, uchar *pFree) {
  return pFree;
}

void Om_tile_trans(OM_WORK *pOm, ulong Mode) {
  ulong i;
  ulong k;
  long Dir;
  long Dx;
  long Dz;
  OM_TILE *pTile;
  ulong w;
  ulong h;
  ushort *pMask;
  ulong *pBase;
  ulong Tmp[3]; /* set, never read */
  VECTOR Pos;

  pBase = &pOm->Attr;
  Dir = pOm->Cdir_y;
  Tmp[0] = pBase[1];
  Tmp[2] = (ulong)pOm->pLight;
  Tmp[1] = pBase[0x64 / 4];
  Dir = (ulong)(Dir & 0xfff) >> 10;
  switch (Dir) {
  case 0:
    Dx = 1800;
    Dz = 1800;
    Pos.vx = pOm->Pos_x + 900;
    Pos.vz = pOm->Pos_z + 900;
    break;
  case 1:
    Dx = 1800;
    Dz = -1800;
    Pos.vx = pOm->Pos_x + 900;
    Pos.vz = pOm->Pos_z - 900;
    break;
  case 2:
    Dx = -1800;
    Dz = -1800;
    Pos.vx = pOm->Pos_x - 900;
    Pos.vz = pOm->Pos_z - 900;
    break;
  case 3:
    Dx = -1800;
    Dz = 1800;
    Pos.vx = pOm->Pos_x - 900;
    Pos.vz = pOm->Pos_z + 900;
    break;
  }
  pTile = ((OM_TILE_MODEL *)pBase[1])->pTile;
  for (i = 0; i < ((OM_TILE_MODEL *)pBase[1])->nTile; i++) {
    pTile[i].Flg &= 0x7fff;
  }
  w = Om_tile_size[pOm->Attribute][0];
  h = Om_tile_size[pOm->Attribute][1];
  pMask = &Om_tile_mask[Om_tile_ofs[pOm->Attribute]];
  switch (Dir) {
  case 0:
  case 2:
    for (i = 0; i < h; i++) {
      for (k = 0; k < w; k++) {
        if (*pMask & (0x8000 >> k)) {
          if (Hit_ck_point4(&Pos, G.Cccut)) {
            pTile->Flg &= 0x7fff;
          } else {
            pTile->Flg |= 0x8000;
          }
          pTile++;
        }
        Pos.vx += Dx;
      }
      Pos.vx -= w * Dx;
      Pos.vz += Dz;
      pMask++;
    }
    break;
  case 1:
  case 3:
    for (i = 0; i < h; i++) {
      for (k = 0; k < w; k++) {
        if (*pMask & (0x8000 >> k)) {
          if (Hit_ck_point4(&Pos, G.Cccut)) {
            pTile->Flg &= 0x7fff;
          } else {
            pTile->Flg |= 0x8000;
          }
          pTile++;
        }
        Pos.vz += Dz;
      }
      Pos.vz -= w * Dz;
      Pos.vx += Dx;
      pMask++;
    }
    break;
  }
  DCStoreRange(((OM_TILE_MODEL *)pBase[1])->pTile, ((OM_TILE_MODEL *)pBase[1])->nTile << 4);
}
