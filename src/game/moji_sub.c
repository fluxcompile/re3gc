#include "types.h"
#include "byteorder.h"
#include "debug_print.h"
#include "msl_func.h"
#include "prim.h"

/* Effect sprite drawing: one POLY_FT4 per sprite, added to the terrain polygon list by depth. */

#include "gte_types.h"
#include "game_work.h"
#include "room.h"
#include "libgte.h"
#include "esp_work.h"
#include "sub.h"
#include "tera.h"
#include "joint.h"
#include "misc_bgm.h"
#include "light.h"

typedef struct MOJI_BUF {
  POLY_FT4 Pkt[2][0x180];
  POLY_FT4 *pNow;
} MOJI_BUF;

MOJI_BUF Esp_pkt_buf;
ulong Esp_zone_no; /* light zone being drawn in; each has 0x400 OT entries */
ulong lbl_805D929C;
ulong lbl_805D9298;

void Trans_pointer_set(void);
void Esp_trans_main(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity, ulong pG_offset);
void Esp_trans_3d(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity, ulong pG_offset);

long Esp_ofs_get(long No, ushort Tp, POLY_FT4 *pP);
long Esp_3d_ofs_get(long No, long Tp, long u, long v);

long Esp_ft4_z_put(POLY_FT4 *pP, long n, float z, long Clut);

/* Draws every active effect, picking each one's terrain list by its light zone. */
void Eff_sprt_trans(void) {
  GAME_WORK *pG;
  ESP_WORK *pEff;
  POLY_FT4 *pP;
  ulong nSpr;
  ulong D0;
  ulong D1;
  ulong D2;
  void *pCcut;
  SSEQUENCE *pAseq;
  ulong *pOt;
  POLY_FT4 *pP_limit;
  MATRIX *pWs;
  long Proj;
  ulong Be_flg;
  ulong Flg;
  MATRIX m;
  MATRIX workm;
  MATRIX workm2;

  lbl_805D929C = 0;
  lbl_805D9298 = 0;
  Flg = 0;
  Trans_pointer_set();
  pG = &G;
  pP = Esp_pkt_buf.pNow;
  D0 = pG->Cbuf_id;
  pP_limit = Esp_pkt_buf.Pkt[D0] + 0x180;
  Proj = pG->pRoom->Cut[pG->Cut_no].ViewR >> 7;
  pCcut = pG->Cccut;
  pOt = pG->Ot1[D0];
  pEff = &Esp[96];
  pWs = &GsWSMATRIX;
  SetRotMatrix(pWs);
  SetTransMatrix(pWs);
loop:
  pEff--;
  D0 = pEff->Pos[0];
  D1 = pEff->Pos[1];
  D2 = pEff->Pos[2];
  workm.t[0] = D0;
  workm.t[1] = D1;
  workm.t[2] = D2;
  Be_flg = pEff->Be_flg;
  pAseq = &pEff->pSeq[pEff->Seq_no];
  if (pAseq) {
    nSpr = pAseq->nSpr;
  } else {
    nSpr = 0;
  }
  if ((Be_flg & (ESPF_ON | ESPF_DISP)) != (ESPF_ON | ESPF_DISP) || !Hit_ck_point4((VECTOR *)workm.t, pCcut) || !nSpr) {
    goto next;
  }
  pOt = Light_zone_get(workm.t);
  Esp_zone_no = Light_zone_no;
  if (Be_flg & ESPF_SEMI) {
    D0 = 0x2E;
  } else {
    D0 = 0x2C;
  }
  if (pEff->Eff_type == 0x3A) {
    D0 = 0x2C;
  }
  if (pEff->Eff_type == 0x36 || pEff->Eff_type == 0x37 || pEff->Eff_type == 0x38) {
    D0 = 0x2C;
  }
  D1 = pAseq->Twh;
  D2 = pAseq->pGp;
  if (Be_flg & ESPF_3D) {
    workm.t[0] = pEff->Pos2[0] + pEff->Trans_x;
    workm.t[1] = pEff->Pos2[1] + pEff->Trans_y;
    workm.t[2] = pEff->Pos2[2] + pEff->Trans_z;
    RotMatrix((SVECTOR *)&pEff->Cdir[0], &workm);
    CompM(&pEff->m, &workm, &workm2);
    CompM(pWs, &workm2, &m);
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    if (pP + nSpr >= pP_limit) {
      pEff->Be_flg = 0;
      goto next;
    }
    Esp_trans_3d(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
    pP += nSpr;
    Flg = 1;
  } else {
    if (Flg) {
      gte_SetRotMatrix(pWs);
      gte_SetTransMatrix(pWs);
      Flg = 0;
    }
    if (pP + nSpr >= pP_limit) {
      pEff->Be_flg = 0;
      goto next;
    }
    Esp_trans_main(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
    pP += nSpr;
  }
next:
  if (pEff != Esp) {
    goto loop;
  }
  Esp_pkt_buf.pNow = pP;
}

/* Draws an effect's sprites as screen-aligned quads scaled by distance. */
unsigned long __cvt_fp2unsigned(double d);
void Esp_trans_main(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity, ulong pG_offset) {
  long D0;
  long D1;
  long D2;
  long D3;
  ulong Clut;
  ulong Tpage;
  long Hot_x;
  long Hot_y;
  long Dummy;
  ulong Mag_x;
  ulong Mag_y;
  long Tp;
  long Sxy;
  long Xsize;
  long Ysize;
  long Def_size_s;
  long Add;
  ulong *pOld_prim;
  SPRITEGp *pSpGp;
  SVECTOR Svec;
  float z;

  Add = 0;
  Sxy = 0;
  Svec.vx = pEff->Pos[0];
  Svec.vy = pEff->Pos[1];
  Svec.vz = pEff->Pos[2];
  Dummy = 0;
  gte_ldv0(&Svec);
  Def_size_s = Def_size << 8;
  D3 = pEff->Mag;
  gte_rtps();
  pSpGp = &pEff->pSprg[pG_offset];
  Clut = pEff->Clut << 16;
  Tpage = pEff->Tpage << 16;
  D2 = Projection * (Def_size * D3);
  D0 = nSpr;
  gte_stsz(&D1);
  gte_stsxy(&D3);
  Sxy = D3;
  if ((short)(D3 & 0xFFFF) >= 0x3FF) {
    return;
  }
  if ((short)(D3 & 0xFFFF) <= -0x3FF) {
    return;
  }
  if ((short)(D3 >> 16) >= 0x3FF) {
    return;
  }
  if ((short)(D3 >> 16) <= -0x3FF) {
    return;
  }
  D3 = (long)pP;
  if (D1 >> 9 == 0) {
    return;
  }
  if ((ulong)D1 > 0x7FFF) {
    D1 = 0x7FFF;
  }
  pOld_prim = pOt + (D1 >> 5);
  z = (ulong)D1 >> 5;
  z += Esp_zone_no << 10;
  do {
    *(ulong *)D3 = *pOld_prim | 3;
    *pOld_prim = D3 & ~3;
    D3 += sizeof(POLY_FT4);
  } while (--D0 != 0);
  D0 = Sxy;
  Hot_x = D0 << 16;
  Hot_y = D0 & 0xFFFF0000;
  D0 = D2 / (D1 << 4);
  Xsize = D0 * pEff->Pos_x;
  Ysize = D0 * pEff->Pos_y;
  Mag_x = Xsize / Def_size;
  Mag_y = Ysize / Def_size;
  if (Mag_x >= 0x20000) {
    Def_size--;
  }
  if (Mag_y >= 0x20000) {
    Def_size_s -= 0x100;
  }
  do {
    D2 = pSpGp->Ofsx;
    D3 = pSpGp->Ofsy;
    D0 = Hot_x + D2 * Mag_x;
    D1 = Hot_y + D3 * Mag_y;
    D2 = D0 + Xsize;
    D3 = D1 + Ysize;
    D0 &= 0xFFFF0000;
    D1 = (ulong)D1 >> 16;
    D2 &= 0xFFFF0000;
    D3 = (ulong)D3 >> 16;
    *(ulong *)&pP->x0 = D0 | D1;
    *(ulong *)&pP->x1 = D2 | D1;
    *(ulong *)&pP->x2 = D0 | D3;
    *(ulong *)&pP->x3 = D2 | D3;
    D0 = pSpGp->U;
    D1 = pSpGp->V << 8;
    D2 = D0 + Def_size;
    D3 = D1 + Def_size_s;
    setUV0(pP, D0, D1 >> 8);
    pP->clut = Clut >> 16;
    pP->u1 = D2;
    pP->v1 = D1 >> 8;
    pP->tpage = Tpage >> 16;
    pP->u2 = D0;
    pP->v2 = D3 >> 8;
    pP->u3 = D2;
    pP->v3 = D3 >> 8;
    *(ulong *)&pP->r0 = *(ulong *)pEff->Col;
    pP->code = H_clarity;
    Add = 0;
    Tp = Tera_tpage_tex_no(pP->tpage);
    Add = Esp_ofs_get(z, Tp - 0xBF, pP);
    z += Add;
    pP->x0--;
    pP->y0--;
    pP->x1--;
    pP->y1--;
    pP->x2--;
    pP->y2--;
    pP->x3--;
    pP->y3--;
    if (Xsize >> 16 > 1 && Ysize >> 16 > 1) {
      Esp_ft4_z_put(pP, Tp, (ulong)z, 1);
    }
    pP++;
    pSpGp++;
  } while (--nSpr != 0);
}

/* Adds one sprite quad to the terrain list, the depth split into the list's bank and slot. */
long Esp_ft4_z_put(POLY_FT4 *pP, long n, float z, long Clut) {
  ulong tx;
  long tp;
  ulong v;
  ulong u;
  POLY_FT4 s;

  memcpy(&s, pP, sizeof(POLY_FT4));
  tx = s.tpage & 0x1F;
  tp = n;
  if ((ulong)z < 0x400) {
    u = u = 0;
    v = v = z;
  } else {
    u = ((ulong)z & 0xFC00) >> 10;
    v = (ulong)z & 0x3FF;
  }
  if (u >= 0x100) {
    DEBUG_MES("bank over");
  }
  if (v >= 0x401) {
    DEBUG_MES("slot over");
  }
  Tera_ft4_z_set(&s, tp, u, v, s.clut, Clut);
  return 1;
}

/* Draws an effect's sprites as quads turned by the current matrix. */
void Esp_trans_3d(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity, ulong pG_offset) {
  long D0;
  long D2;
  long D3;
  long Add;
  long Disp;
  long Tp;
  ulong Otz;
  ulong *pOld_prim;
  SPRITEGp *pSpGp;
  long D1;
  ulong Clut;
  ulong Tpage;
  long Mag_x;
  long Mag_y;
  ulong Size_x;
  ulong Size_y;
  long Sz0;
  long Sz1;
  long Sz2;
  long Sz3;
  SVECTOR Svec[4];
  float z;

  Add = 0;
  Disp = 0;
  D0 = (long)&pEff->pSprg[pG_offset];
  pSpGp = (SPRITEGp *)D0;
  Clut = pEff->Clut << 16;
  Tpage = pEff->Tpage << 16;
  Projection >>= 4;
  D1 = pEff->Mag * Projection;
  Mag_x = D1 * pEff->Pos_x >> 12;
  Mag_y = D1 * pEff->Pos_y >> 12;
  Size_x = Def_size * Mag_x >> 12;
  Size_y = Def_size * Mag_y >> 12;
  Def_size--;
  Svec[0].vz = 0;
  Svec[1].vz = 0;
  Svec[2].vz = 0;
  Svec[3].vz = 0;
  do {
    D0 = pSpGp->Ofsx * Mag_x >> 12;
    D1 = pSpGp->Ofsy * Mag_y >> 12;
    Svec[0].vx = D0;
    Svec[0].vy = D1;
    gte_ldv0(&Svec[0]);
    D2 = D0 + Size_x;
    D3 = D1 + Size_y;
    gte_rtps();
    Svec[1].vx = D2;
    Svec[1].vy = D1;
    Svec[2].vx = D0;
    Svec[2].vy = D3;
    Svec[3].vx = D2;
    Svec[3].vy = D3;
    gte_stsxy((long *)&pP->x0);
    *(ulong *)&pP->x0 = Swap_half32(*(ulong *)&pP->x0);
    gte_stsz(&Sz0);
    gte_ldv3(&Svec[1], &Svec[2], &Svec[3]);
    D0 = pSpGp->U;
    D1 = pSpGp->V << 8;
    D2 = D0 + Def_size;
    D3 = D1 + (Def_size << 8);
    gte_rtpt();
    setUV0(pP, D0, D1 >> 8);
    pP->clut = Clut >> 16;
    pP->u1 = D2;
    pP->v1 = D1 >> 8;
    pP->tpage = Tpage >> 16;
    pP->u2 = D0;
    pP->v2 = D3 >> 8;
    pP->u3 = D2;
    pP->v3 = D3 >> 8;
    Tp = Tera_tpage_tex_no(pP->tpage);
    *(ulong *)&pP->r0 = *(ulong *)pEff->Col;
    pP->code = H_clarity;
    gte_stsz3(&Sz1, &Sz2, &Sz3);
    Otz = Sz0 + Sz1 + Sz2 + Sz3;
    Otz >>= 4;
    if (Otz > 0x1FFF) {
      Otz = 0x1FFF;
    }
    if (Otz >> 7 == 0) {
      return;
    }
    pOld_prim = pOt + (Otz >> 3);
    z = Otz >> 3;
    z += Esp_zone_no << 10;
    Add = Esp_3d_ofs_get(z, Tp, pP->u0, pP->v0);
    pP->tag = *pOld_prim | 3;
    *pOld_prim = (ulong)pP & ~3;
    pSpGp++;
    gte_stsxy3((long *)&pP->x1, (long *)&pP->x2, (long *)&pP->x3);
    *(ulong *)&pP->x1 = Swap_half32(*(ulong *)&pP->x1);
    *(ulong *)&pP->x2 = Swap_half32(*(ulong *)&pP->x2);
    *(ulong *)&pP->x3 = Swap_half32(*(ulong *)&pP->x3);
    Disp = 1;
    switch (G.Stage_no) {
    case 1:
      switch (G.Room_no) {
      case 0x10:
        switch (G.Cut_no) {
        case 1:
          switch ((ulong)z) {
          case 0x137:
            if (pP->u0 >= 0x60 && pP->u0 <= 0x80 && pP->v0 == 0 && Tp == 0xCC) {
              Disp = 0;
            }
            break;
          }
          break;
        }
        break;
      }
      break;
    case 2:
      switch (G.Room_no) {
      case 0xB:
        switch (G.Cut_no) {
        case 9:
          if ((ulong)z < 0x12C) {
            if (Tp == 0xCE) {
              pP->x0 += 4;
              pP->y0 -= 8;
              pP->x1 += 4;
              pP->y1 -= 8;
              pP->x2 += 4;
              pP->y2 -= 8;
              pP->x3 += 4;
              pP->y3 -= 8;
            }
          } else if (Tp == 0xCE) {
            pP->x0 += 4;
            pP->x1 += 4;
            pP->x2 += 4;
            pP->x3 += 4;
          }
          break;
        }
        break;
      }
      break;
    case 3:
      switch (G.Room_no) {
      case 0xB:
        switch (G.Cut_no) {
        case 7:
          switch ((ulong)z) {
          case 0x43:
            if (pP->u0 == 0xB8 && pP->v0 == 0 && Tp == 0xCE) {
              pP->u0 = 185;
              pP->u2 = 185;
            }
            break;
          }
          break;
        }
        break;
      }
      break;
    }
    if (Add != 99999) {
      z += Add;
      if (Disp == 1) {
        pP->x0--;
        pP->y0--;
        pP->x1--;
        pP->y1--;
        pP->x2--;
        pP->y2--;
        pP->x3--;
        pP->y3--;
      }
      Esp_ft4_z_put(pP, Tp, (ulong)z, 2);
    }
    pP++;
  } while (--nSpr != 0);
}

/* Fills both packet buffers with blank quad headers. */
void Trans_work_init(void) {
  POLY_FT4 *p;
  ulong n;

  p = Esp_pkt_buf.Pkt[0];
  n = 0x300;
  do {
    p->tag = 3;
    *(ulong *)&p->r0 = 0x2C808080;
    p++;
  } while (--n != 0);
  Trans_pointer_set();
}

/* Starts this frame's quads at the front of its packet buffer. */
void Trans_pointer_set(void) {
  Esp_pkt_buf.pNow = Esp_pkt_buf.Pkt[G.Cbuf_id];
}

/* Sprites cut from texture page 0x1E at u 0xA0..0xD0, v 0x80. */
#define MOJI_CK (Tp == 0x1E && pP->u0 >= 0xA0 && pP->u0 <= 0xD0 && pP->v0 == 0x80)

/* Depth nudges for flat sprites that would sort wrongly in some cuts. */
long Esp_ofs_get(long No, ushort Tp, POLY_FT4 *pP) {
  long r;

  r = 0;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 4:
      switch (G.Cut_no) {
      case 14:
        if (MOJI_CK && pP->x0 == 0xEF && pP->y0 == 0x9C) {
          r = 10;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 10:
        r = 23;
        break;
      }
      break;
    case 22:
      switch (G.Cut_no) {
      case 1:
        if (MOJI_CK) {
          r = 24;
          pP->x0--;
          pP->x1--;
          pP->x2--;
          pP->x3--;
        }
        break;
      case 4:
        if (MOJI_CK) {
          r = 20;
        }
        break;
      }
      break;
    case 26:
      switch (G.Cut_no) {
      case 5:
        if (MOJI_CK) {
          r = 53;
        }
        break;
      }
      break;
    case 27:
      switch (G.Cut_no) {
      case 1:
        if (MOJI_CK) {
          r = -7;
        }
        break;
      }
      break;
    }
    break;
  case 2:
    switch (G.Room_no) {
    case 12:
      switch (G.Cut_no) {
      case 0:
        if (MOJI_CK) {
          r = -6;
        }
        break;
      }
      break;
    }
    break;
  case 3:
    switch (G.Room_no) {
    case 4:
      switch (G.Cut_no) {
      case 2:
        if (MOJI_CK) {
          r = -3;
        }
        break;
      case 3:
        break;
      case 4:
        if (MOJI_CK) {
          r = -3;
        }
        break;
      }
      break;
    }
    break;
  }
  return r;
}

/* Depth nudges for turned sprites, by effect depth, texture page and uv. */
long Esp_3d_ofs_get(long No, long Tp, long u, long v) {
  long r;

  r = 0;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 27:
      switch (G.Cut_no) {
      case 19:
        r = 99999;
        break;
      }
      break;
    }
    break;
  case 4:
    switch (G.Room_no) {
    case 9:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x19A:
          if (u >= 0xA0 && u <= 0xD8 && v == 0x70 && Tp == 0xCE) {
            r = 20;
          }
          break;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 1:
      case 23:
        switch (No) {
        case 0x107:
          if (u >= 0 && u <= 0x40 && v == 0x90 && Tp == 0xCE) {
            r = 20;
          }
          break;
        }
        break;
      case 4:
      case 25:
        switch (No) {
        case 0x1B6:
          if (u >= 0 && u <= 0x40 && v == 0x90 && Tp == 0xCE) {
            r = 20;
          }
          break;
        }
        break;
      case 6:
        switch (No) {
        case 0x12C:
          if (u >= 0 && u <= 0x40 && v == 0x90 && Tp == 0xCE) {
            r = 20;
          }
          break;
        }
        break;
      }
      break;
    }
    break;
  }
  return r;
}
