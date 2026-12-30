#include "types.h"
#include "gte_types.h"
#include "byteorder.h"
#include "game_work.h"
#include "sys_flg.h"
#include "em_work.h"
#include "room.h"
#include "libgte.h"
#include "sub.h"
#include "esp.h"
#include "tera.h"
#include "joint.h"
#include "misc_bgm.h"
#include "sca.h"
#include "gearbox.h"

typedef struct RAIN_POS {
  long x, y, z;           /* 0x00 */
} RAIN_POS;               /* 0x0C */

/* A draw mode followed by a shaded line (LINE_G2), drawn with GX. */
typedef struct RAIN_PRIM {
  ulong Tag;              /* 0x00 */
  ulong Mode;             /* 0x04 */
  ulong Tag2;             /* 0x08 */
  ulong Rgb0;             /* 0x0C, color and code */
  ulong Xy0;              /* 0x10 */
  ulong Rgb1;             /* 0x14 */
  ulong Xy1;              /* 0x18 */
} RAIN_PRIM;              /* 0x1C */

typedef struct RAIN_WORK {
  uchar *pFlg;            /* 0x00, per drop: bit 0 = falling */
  RAIN_POS *pPos;         /* 0x04 */
  RAIN_PRIM *pPrim;       /* 0x08, two per drop (double buffered) */
  short Cx;               /* 0x0C, center of the rain area */
  short Cz;               /* 0x0E */
  ushort Radius;          /* 0x10 */
  ushort Speed;           /* 0x12, fall speed */
  ushort Num;             /* 0x14, drops placed by Rain_spawn */
  ushort Density;         /* 0x16, Rain_set's argument; drops added per frame */
  short Vx;               /* 0x18, wind */
  short Vz;               /* 0x1A */
  short Dx;               /* 0x1C, drop length */
  short Dz;               /* 0x1E */
  uchar Rnd_ctr;          /* 0x20 */
  uchar Wind_mode;        /* 0x21 */
  uchar Wind_time;        /* 0x22 */
  uchar Wind_ctr;         /* 0x23 */
  ushort Wind_dir0;       /* 0x24 */
  ushort Wind_pow0;       /* 0x26 */
  short Wind_ddir;        /* 0x28 */
  short Wind_dpow;        /* 0x2A */
  long pad2C;             /* 0x2C */
} RAIN_WORK;              /* 0x30 */

void Rain_spawn(void);
void Rain_wind(RAIN_WORK *pW);

RAIN_WORK Rain_work;
ulong Rain_esp_id;

void Rain_init(ulong Density) {
  RAIN_WORK *pW;
  uchar *p;
  RAIN_PRIM *pPrim;
  ulong i;

  pW = &Rain_work;
  p = G.pFree_work;
  pW->pFlg = p;
  p += 100;
  pW->pPos = (RAIN_POS *)p;
  p += 100 * sizeof(RAIN_POS);
  pW->pPrim = (RAIN_PRIM *)p;
  p += 0x1900;
  Memclr(G.pFree_work, p - G.pFree_work);
  G.pFree_work = p;
  pPrim = pW->pPrim;
  i = 200;
  do {
    pPrim->Mode = 0xE1000420;
    pPrim->Rgb0 = Swap32(0x52000000);
    pPrim++;
  } while (--i != 0);
  pW->Rnd_ctr = 0;
  pW->Wind_mode = 0;
  pW->Density = Density;
  Rain_spawn();
  G.Status_flg |= STAT_RAIN;
}

void Rain_move(void) {
  RAIN_WORK *pW;
  RAIN_POS *pPos_top;
  uchar *pFlg;
  ulong i;
  RAIN_POS *pPos;
  long x, y, z;
  long Nx, Nz;
  ulong Cnt;
  SVECTOR Sv;

  pW = &Rain_work;
  Rain_wind(pW);
  pW->Speed = pW->Density * 40 + 500;
  pW->Num = pW->Density * 7;
  pW->Vx = (G.Wind_pow * rcos3(G.Wind_dir)) >> 12;
  pW->Vz = (G.Wind_pow * rsin3(G.Wind_dir)) >> 12;
  pW->Dx = pW->Vx * 900 / pW->Speed;
  pW->Dz = pW->Vz * 900 / pW->Speed;
  pPos_top = pW->pPos;
  pFlg = pW->pFlg;
  i = 0;
  do {
    if (*pFlg & 1) {
      pPos = &pPos_top[i];
      x = pPos->x + pW->Vx;
      y = pPos->y + pW->Speed;
      z = pPos->z + pW->Vz;
      Nx = x + pW->Dx;
      Nz = z + pW->Dz;
      Nx += 0x8000;
      Nz += 0x8000;
      if ((Nx & 0xFFFF0000) || (Nz & 0xFFFF0000)) {
        *pFlg = 0;
      } else {
        pPos->x = x;
        pPos->y = y;
        pPos->z = z;
        Nx = Sca_get_ground((VECTOR *)pPos, 10, 0x400, 0);
        if (y > Nx) {
          *pFlg = 0;
          Sv.vx = x;
          Sv.vy = Nx;
          Sv.vz = z;
          if (Rnd() & 1) {
            Esp_call(ESP_BIT((uchar)(Rain_esp_id & 0xF), 0, Rnd() % 3, ESP_RAIN), ESP_MAG_DIR(0x1000, 0),
                        &IDMATRIX, &Sv, 0);
          }
        }
      }
    }
    pFlg++;
    i++;
  } while (i < 100);
  x = pW->Cx;
  y = PL->Pos_y;
  z = pW->Cz;
  pFlg = pW->pFlg;
  i = 0;
  Cnt = 0;
  do {
    if (!(*pFlg & 1)) {
      if (Cnt == pW->Density) {
        break;
      }
      pPos = &pPos_top[i];
      pPos->y = y + (char)Rnd() * 10 - 9000;
      Nx = (char)Rnd();
      Nz = (char)Rnd_tbl[pW->Rnd_ctr++];
      Nx = x + ((pW->Radius * (Nx + Nz)) >> 8);
      Nz = Nx + pW->Dx;
      pPos->x = Nx;
      Nx += 0x8000;
      Nz += 0x8000;
      if (!(Nx & 0xFFFF0000) && !(Nz & 0xFFFF0000)) {
        Nx = (char)Rnd();
        Nz = (char)Rnd_tbl[pW->Rnd_ctr++];
        Nx = z + ((pW->Radius * (Nx + Nz)) >> 8);
        Nz = Nx + pW->Dz;
        pPos->z = Nx;
        Nx += 0x8000;
        Nz += 0x8000;
        if (!(Nx & 0xFFFF0000) && !(Nz & 0xFFFF0000)) {
          *pFlg = 1;
          Cnt++;
        }
      }
    }
    pFlg++;
    i++;
  } while (i < 100);
}

void Rain_draw(void) {
  RAIN_PRIM *pPrim;
  long a;
  RAIN_POS *pPos;
  uchar *pFlg;
  ulong *pTag;
  long y;
  long z;
  ulong i;
  ulong *pOt;
  ulong Sz;
  SVECTOR Sv2;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pPos = Rain_work.pPos;
  pFlg = Rain_work.pFlg;
  pPrim = Rain_work.pPrim;
  pPrim += G.Cbuf_id;
  Sv0.vx = 0;
  Sv0.vy = 0;
  Sv0.vz = 0;
  pOt = G.pOt;
  SetRotMatrix(&GsWSMATRIX);
  SetTransMatrix(&GsWSMATRIX);
  i = 100;
  do {
    a = *pFlg;
    i--;
    pFlg++;
    if (a & 1) {
      a = pPos->x;
      y = pPos->y;
      z = pPos->z;
      Sv2.vx = a;
      Sv2.vy = y;
      Sv2.vz = z;
      a += Rain_work.Dx;
      y += 900;
      z += Rain_work.Dz;
      Sv1.vx = a;
      Sv1.vy = y;
      Sv1.vz = z;
      gte_ldv3(&Sv0, &Sv1, &Sv2);
      gte_rtpt();
      gte_stsz((long *)&Sz);
      if (Sz >= 0x20) {
        Sz &= 0x7FFF;
        Sz >>= 5;
        a = Sz >> 5;
        if (a >= 0x10) {
          a = 0x10;
        }
        pPrim->Rgb1 = Swap32(0x181818 - a * 0x10101);
        pPrim->Rgb0 = Swap32(0x52484848 - a * 0x30303);
        pTag = &pOt[Sz];
        a = *pTag;
        *pTag = (ulong)pPrim & ~3;
        pPrim->Tag = (ulong)&pPrim->Tag2 | 3;
        pPrim->Tag2 = a | 3;
        gte_stsxy1((long *)&pPrim->Xy1);
        gte_stsxy2((long *)&pPrim->Xy0);
        pPrim->Xy1 = Swap_half32(pPrim->Xy1);
        pPrim->Xy0 = Swap_half32(pPrim->Xy0);
        Tera_line_set((LINE_G2 *)&pPrim->Tag2, 0, 10.0f);
        pPrim += 2;
      }
    }
    pPos++;
  } while (i != 0);
}

void Rain_spawn(void) {
  long *pP;
  long *pR;
  long Dx, Dz;
  ulong d;
  long x, y, z;
  uchar *pFlg;
  RAIN_POS *pPos;
  ulong i;
  long r, t;

  pP = G.pRoom->pRcut[G.Cut_no].View_p;
  pR = G.pRoom->pRcut[G.Cut_no].View_r;
  Dx = pR[0] - pP[0];
  Dz = pR[2] - pP[2];
  Rain_work.Cx = (pP[0] + pR[0]) >> 1;
  Rain_work.Cz = (pP[2] + pR[2]) >> 1;
  d = SquareRoot0(Dx * Dx + Dz * Dz);
  d = d < 9000 ? 9000 : d > 19800 ? 19800 : d;
  Rain_work.Radius = d;
  x = Rain_work.Cx;
  y = PL->Pos_y;
  z = Rain_work.Cz;
  pFlg = Rain_work.pFlg;
  Memclr(pFlg, 100);
  pPos = Rain_work.pPos;
  for (i = 0; i < Rain_work.Num; ) {
    *pFlg = 1;
    r = (char)Rnd();
    t = (char)Rnd_tbl[Rain_work.Rnd_ctr++];
    pPos->x = x + ((Rain_work.Radius * (r + t)) >> 8);
    pPos->y = y + Rnd() * -40;
    r = (char)Rnd();
    t = (char)Rnd_tbl[Rain_work.Rnd_ctr++];
    pPos->z = z + ((Rain_work.Radius * (r + t)) >> 8);
    pFlg++;
    pPos++;
    i++;
    if (i == 100) {
      break;
    }
  }
}

void Rain_wind(RAIN_WORK *pW) {
  switch (pW->Wind_mode) {
  case 0:
    pW->Wind_time--;
    if (pW->Wind_time == 0) {
      pW->Wind_mode = 1;
    }
    break;
  case 1:
    pW->Wind_dir0 = G.Wind_dir;
    pW->Wind_pow0 = G.Wind_pow;
    pW->Wind_ddir = (Rnd() << 4) - G.Wind_dir;
    pW->Wind_dpow = Rnd() * 250 / 256 - G.Wind_pow;
    pW->Wind_time = (Rnd() >> 4) + 10;
    pW->Wind_ctr = 0;
    pW->Wind_mode = 2;
  case 2:
    pW->Wind_ctr++;
    G.Wind_dir = pW->Wind_dir0 + pW->Wind_ddir * pW->Wind_ctr / pW->Wind_time;
    G.Wind_pow = pW->Wind_pow0 + pW->Wind_dpow * pW->Wind_ctr / pW->Wind_time;
    if (pW->Wind_ctr == pW->Wind_time) {
      pW->Wind_mode = 3;
    }
    break;
  case 3:
    G.Wind_dir = pW->Wind_dir0 + pW->Wind_ddir;
    G.Wind_pow = pW->Wind_pow0 + pW->Wind_dpow;
    pW->Wind_time = Rnd();
    pW->Wind_mode = 0;
    break;
  }
}
