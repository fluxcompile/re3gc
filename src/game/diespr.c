#include "types.h"
#include "byteorder.h"
#include "diedemo.h"
#include "game_work.h"
#include "em_work.h"
#include "libgte.h"
#include "misc_bgm.h"
#include "sub.h"
#include "game_data.h"
#include "sys_flg.h"
#include "tera.h"
#include "joint.h"
#include "shi_tsk.h"
#include "tmd.h"

/* Death screen sheet: a 17x17 grid of textured quads that drops in, ripples and fades. */

DIESPR *pDiespr;
long Die_spr_erase_cnt;

ROOM_CUT Camera = {0, 0x683C, {240, 1008, 88}, {240, -792, 88}, 0};

void (*pDie_spr_tbl[4])(void) = {Die_spr_move_main, Die_spr_move_hold, Die_spr_move_erase, Die_spr_move_end};

void Die_spr_init(void) {
  *(ushort *)&G.Ctpage = Swap16(0x1F15);
  Tim_page_load(WORK_TOP - 0x5F614);
  pDiespr = (DIESPR *)(WORK_TOP - 0x4A614);
  pDiespr->Rno = 0;
  pDiespr->Ctr2 = 0;
  Die_spr_move_init();
}

void Die_spr_move(void) {
  Set_view(Camera.View_p, Camera.View_r);
  Camera_pos_set(0, Camera.View_p, Camera.View_r);
  SetGeomScreen(208);
  Camera_fov_set(0, 0x3C);
  gte_SetRotMatrix(&GsWSMATRIX);
  gte_SetTransMatrix(&GsWSMATRIX);
  pDie_spr_tbl[pDiespr->Rno]();
}

void Die_spr_move_init(void) {
  short Ctr1;
  short Ctr2;
  short Ctr3;
  short Tx;
  short Ty;
  short Wx;
  short Wy;
  POLY_GT4 *pPgt4;
  uchar Uw;
  uchar Vh;
  short Vx;
  short Vz;
  short Dist;

  for (Ctr3 = 0; Ctr3 <= 1; Ctr3++) {
    pPgt4 = pDiespr->Pgt4[Ctr3];
    Ty = 0;
    for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
      Tx = 0;
      for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
        if (Ctr3) {
          pDiespr->Pos[Ctr1][Ctr2].vx = Vx = Ctr1 * 30;
          pDiespr->Pos[Ctr1][Ctr2].vz = Ctr2 * 11;
          pDiespr->Pos[Ctr1][Ctr2].vz += rcos(Ctr1 << 12) >> 9;
          Vz = pDiespr->Pos[Ctr1][Ctr2].vz;
          pDiespr->Pos[Ctr1][Ctr2].vy = 530;
          Wx = 240 - Vx;
          Wy = 88 - Vz;
          Dist = SquareRoot0(Wx * Wx + Wy * Wy);
          pDiespr->Dist[Ctr1][Ctr2] = Dist;
        }
        if (Ctr2 != 16 && Ctr1 != 16) {
          SetPolyGT4(pPgt4);
          pPgt4->tpage = 0xb5;
          pPgt4->clut = 0x7fc0;
          *(ulong *)&pPgt4->r0 = Swap32(0x3e202020);
          *(ulong *)&pPgt4->r1 = Swap32(0x3e202020);
          *(ulong *)&pPgt4->r2 = Swap32(0x3e202020);
          *(ulong *)&pPgt4->r3 = Swap32(0x3e202020);
          Uw = Ctr1 == 15 ? 15 : 16;
          Vh = Ctr2 == 15 ? 3 : 4;
          pPgt4->u0 = Tx;
          pPgt4->v0 = Ty;
          pPgt4->u1 = Tx + Uw;
          pPgt4->v1 = Ty;
          pPgt4->u2 = Tx;
          pPgt4->v2 = Ty + Vh;
          pPgt4->u3 = Tx + Uw;
          pPgt4->v3 = Ty + Vh;
          pPgt4++;
          Tx += 16;
        }
      }
      Ty += 4;
    }
  }
  pDiespr->Ctr = 0;
  pDiespr->Free = 0;
  pDiespr->Addpos = 15;
  pDiespr->Addctr = 1;
  pDiespr->Move_start = (G.System_flg & SYS_EM_KILL) ? 52 : 22;
}

void Die_spr_move_main(void) {
  short Ctr1;
  short Ctr2;
  short r0;
  short Mv;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;
  POLY_GT4 *pPgt4b;

  if (++pDiespr->Ctr < pDiespr->Move_start) {
    return;
  }
  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      if (pDiespr->Addpos) {
        pDiespr->Pos[Ctr1][Ctr2].vy += pDiespr->Addpos;
      }
    }
  }
  if (--pDiespr->Addctr == 0) {
    switch (pDiespr->Addpos) {
      case 4:
        pDiespr->Addctr = 3;
        break;
      case 3:
        pDiespr->Addctr = 5;
        break;
      case 2:
        pDiespr->Addctr = 8;
        break;
      default:
        pDiespr->Addctr = 1;
        break;
    }
    pDiespr->Addpos -= pDiespr->Addpos != 0 ? 1 : 0;
  }
  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  pPgt4b = pDiespr->Pgt4[G.Cbuf_id ^ 1];
  Tera_alpha_set(5, 10, 0, 0x80);
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers3(&p0, &p1, &p2, (long *)&pPgt4->x0, (long *)&pPgt4->x1, (long *)&pPgt4->x2, 0, 0);
      RotTransPers(&p3, (long *)&pPgt4->x3, 0, 0);
      *(long *)&pPgt4->x0 = Swap_half32(*(long *)&pPgt4->x0);
      *(long *)&pPgt4->x1 = Swap_half32(*(long *)&pPgt4->x1);
      *(long *)&pPgt4->x2 = Swap_half32(*(long *)&pPgt4->x2);
      *(long *)&pPgt4->x3 = Swap_half32(*(long *)&pPgt4->x3);
      Mv = pDiespr->Ctr - pDiespr->Move_start;
      p0.vz += Mv * Ctr2 >> 1;
      p1.vz += Mv * Ctr2 >> 1;
      p2.vz += Mv * (Ctr2 + 1) >> 1;
      p3.vz += Mv * (Ctr2 + 1) >> 1;
      r0 = (255 - pDiespr->Dist[Ctr1][Ctr2]) / 28;
      r0 += pPgt4->r0;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->r0 = r0;
      pPgt4b->r0 = r0;
      r0 = (255 - pDiespr->Dist[Ctr1 + 1][Ctr2]) / 28;
      r0 += pPgt4->r1;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->r1 = r0;
      pPgt4b->r1 = r0;
      r0 = (255 - pDiespr->Dist[Ctr1][Ctr2 + 1]) / 28;
      r0 += pPgt4->r2;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->r2 = r0;
      pPgt4b->r2 = r0;
      r0 = (255 - pDiespr->Dist[Ctr1 + 1][Ctr2 + 1]) / 28;
      r0 += pPgt4->r3;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->r3 = r0;
      pPgt4b->r3 = r0;
      Tera_gt4s_set(5, 10, pPgt4, 10.0f);
      Tera_alpha_set(5, 10, 1, 0xff);
      pPgt4++;
      pPgt4b++;
    }
  }
  if (pDiespr->Ctr > pDiespr->Move_start + 48) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_hold(void) {
  short Ctr1;
  short Ctr2;
  short Ctr3;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;

  Die_spr_erase_cnt = 0;
  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      if (Ctr2 == 15 && (Ctr1 & 1)) {
        pDiespr->Pos[Ctr1][Ctr2].vz += Rnd() & 1;
      }
      if (Ctr2 == 12 && !(Ctr1 & 1) && (pDiespr->Ctr & 1)) {
        for (Ctr3 = Ctr2; Ctr3 <= 16; Ctr3++) {
          pDiespr->Pos[Ctr1][Ctr3].vz += Rnd() & 1;
        }
      }
    }
  }
  Tera_alpha_set(5, 10, 0, 0x80);
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers3(&p0, &p1, &p2, (long *)&pPgt4->x0, (long *)&pPgt4->x1, (long *)&pPgt4->x2, 0, 0);
      RotTransPers(&p3, (long *)&pPgt4->x3, 0, 0);
      *(long *)&pPgt4->x0 = Swap_half32(*(long *)&pPgt4->x0);
      *(long *)&pPgt4->x1 = Swap_half32(*(long *)&pPgt4->x1);
      *(long *)&pPgt4->x2 = Swap_half32(*(long *)&pPgt4->x2);
      *(long *)&pPgt4->x3 = Swap_half32(*(long *)&pPgt4->x3);
      Tera_gt4s_set(5, 10, pPgt4, 10.0f);
      Tera_alpha_set(5, 10, 1, 0xff);
      pPgt4++;
    }
  }
  if (++pDiespr->Ctr > 60) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_erase(void) {
  short Ctr1;
  short Ctr2;
  short r0;
  long Tvy;
  short Dist;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;

  Die_spr_erase_cnt++;
  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      pDiespr->Pos[Ctr1][Ctr2].vy = 0;
      Dist = pDiespr->Dist[Ctr1][Ctr2];
      Tvy = rsin((Dist << 6) - (pDiespr->Ctr << 7)) >> 6;
      Tvy *= pDiespr->Ctr;
      Tvy /= Dist * 20 / 255 + 80;
      Tvy += 671;
      pDiespr->Pos[Ctr1][Ctr2].vy += Tvy;
    }
  }
  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  Tera_alpha_set(5, 10, 0, 0x80);
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers3(&p0, &p1, &p2, (long *)&pPgt4->x0, (long *)&pPgt4->x1, (long *)&pPgt4->x2, 0, 0);
      RotTransPers(&p3, (long *)&pPgt4->x3, 0, 0);
      *(long *)&pPgt4->x0 = Swap_half32(*(long *)&pPgt4->x0);
      *(long *)&pPgt4->x1 = Swap_half32(*(long *)&pPgt4->x1);
      *(long *)&pPgt4->x2 = Swap_half32(*(long *)&pPgt4->x2);
      *(long *)&pPgt4->x3 = Swap_half32(*(long *)&pPgt4->x3);
      r0 = pPgt4->r0;
      r0 -= (255 - pDiespr->Dist[Ctr1][Ctr2]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->r0 = r0;
      r0 = pPgt4->r1;
      r0 -= (255 - pDiespr->Dist[Ctr1 + 1][Ctr2]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->r1 = r0;
      r0 = pPgt4->r2;
      r0 -= (255 - pDiespr->Dist[Ctr1][Ctr2 + 1]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->r2 = r0;
      r0 = pPgt4->r3;
      r0 -= (255 - pDiespr->Dist[Ctr1 + 1][Ctr2 + 1]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->r3 = r0;
      Tera_gt4s_set(5, 10, pPgt4, 10.0f);
      Tera_alpha_set(5, 10, 1, 0xff);
      pPgt4++;
    }
  }
  if (++pDiespr->Ctr > 200) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_end(void) {
  if (++pDiespr->Ctr > 180) {
    pDiespr->Ctr = 0;
    pDiespr->Rno = 0;
  }
}

/* Load the death sheet's texture, with the sub player's sheet when they are the one down. */
void Die_spr_load(void) {
  uchar Id;

  Id = PL->Id;
  if (!(G.System_flg & SYS_EM_KILL) && (G.Status_flg & STAT_SUB_PLAYER) &&
      (G.pEnemy[1]->Routine_0 == RT_DIE || G.pEnemy[1]->Routine_0 == RT_DEAD)) {
    Diedemo.Free2 = 1;
    Id = PL_CARLOS;
  }
  switch (Id) {
    default: {
      char Name[30] = "bio19/data_j/etc2/died00j.tim";

      Name[11] = Name[24] = Lang_get();
      File_load(Name, BG_ADR + 0x9EC);
    }
  }
}
