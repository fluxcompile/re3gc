#include "types.h"
#include "byteorder.h"
#include "debug_print.h"
#include "prim.h"
#include "game_work.h"
#include "room.h"
#include "sub.h"
#include "tera.h"
#include "msl_func.h"

/* Background sprite overlays of the room cuts: the parts of a cut's background that are drawn
   over the models, each at its own depth. */

/* One overlay sprite, kept twice (one per frame buffer). */
typedef struct PSP_SPRT {
  ulong tag;          /* 0x00 */
  ulong tpage;        /* 0x04 */
  ulong Rgb;          /* 0x08, r g b code */
  short x0, y0;       /* 0x0C */
  uchar u0, v0;       /* 0x10 */
  ushort clut;        /* 0x12 */
  short w, h;         /* 0x14 */
} PSP_SPRT;

long Psp_ofs_get(long No);

ushort *pPsp_ofs;
uchar *pPsp_id;
PSP_SPRT *pPsp_sprt;
uchar *pPsp_data;
uchar *pPsp_q;
uchar *pPsp_q0;
ulong Psp_cnt;
ulong Psp_n;
ushort *pPsp_ofs_w;
uchar *pPsp_id_w;
PSP_SPRT *pPsp_s;
ulong Psp_x;
ulong Psp_y;
ulong Psp_i;
ulong Psp_k;
ulong Psp_wh;

void Psp_init(void) {
  GAME_WORK *pG;
  ulong n;
  PSP_SPRT *p;

  pG = &G;
  n = pG->pRoom->nSprite_max;
  pPsp_ofs = (ushort *)pG->pFree_work;
  pPsp_id = (uchar *)(pPsp_ofs + n);
  pPsp_sprt = (PSP_SPRT *)(pPsp_id + n);
  pPsp_sprt = (PSP_SPRT *)(((ulong)pPsp_sprt + 3) & ~3);
  n *= 2;
  pG->pFree_work = (uchar *)(pPsp_sprt + n);
  p = pPsp_sprt;
  while (n-- != 0) {
    p->tpage = 0xE1000095;
    p->Rgb = Swap32(0x64808080);
    p++;
  }
}

void Psp_flg_init(void) {
  ulong i;
  long *p;

  p = G.Psp_flg;
  i = 32;
  do {
    *p++ = -1;
  } while (--i != 0);
}

long Psp_sprt_put(PSP_SPRT *pS, long n, float u, float v) {
  long tp;
  POLY_FT4 s;

  if ((ulong)u >= 0x100) {
    DEBUG_PRINT("bank over %d", (ulong)u);
  }
  if ((ulong)v >= 0x401) {
    DEBUG_PRINT("slot over %d", (ulong)v);
  }
  memset(&s, 0, sizeof(POLY_FT4));
  s.tag = pS->tag;
  s.r0 = pS->Rgb >> 24;
  s.g0 = (pS->Rgb >> 16) & 0xFF;
  s.b0 = (pS->Rgb >> 8) & 0xFF;
  s.code = 0xFF;
  s.tpage = pS->tpage;
  s.clut = pS->clut;
  s.x0 = pS->x0;
  s.y0 = pS->y0;
  s.x1 = pS->x0 + pS->w;
  s.y1 = pS->y0;
  s.x2 = pS->x0;
  s.y2 = pS->y0 + pS->h;
  s.x3 = pS->x0 + pS->w;
  s.y3 = pS->y0 + pS->h;
  s.u0 = pS->u0;
  s.v0 = pS->v0;
  s.u1 = pS->u0 + pS->w - 1;
  s.v1 = pS->v0;
  s.u2 = pS->u0;
  s.v2 = pS->v0 + pS->h - 1;
  s.u3 = pS->u0 + pS->w - 1;
  s.v3 = pS->v0 + pS->h - 1;
  tp = n;
  Tera_ft4_z_set(&s, tp, u, v, s.clut, 0);
  return 1;
}

void Psp_set(void) {
  pPsp_data = G.pRoom->pRcut[G.Cut_no].pSp;
  (0, G.pRoom);
  if (*(ulong *)pPsp_data == 0xFFFFFFFF) {
    G.pRoom->nSprite = 0;
    return;
  }
  pPsp_ofs_w = pPsp_ofs;
  pPsp_id_w = pPsp_id;
  pPsp_s = pPsp_sprt;
  Psp_cnt = Get_le16(pPsp_data);
  G.pRoom->nSprite = Get_le16(pPsp_data + 2);
  pPsp_data += 4;
  pPsp_q = pPsp_data + Psp_cnt * 8;
  for (Psp_i = 0; Psp_i < Psp_cnt; Psp_i++) {
    Psp_n = Get_le16(pPsp_data);
    Psp_x = Swap16(((short *)pPsp_data)[2]);
    Psp_y = Swap16(((short *)pPsp_data)[3]);
    while (Psp_n-- != 0) {
      *pPsp_ofs_w = Get_le16(pPsp_q + 4);
      *pPsp_id_w = Psp_i;
      pPsp_q0 = pPsp_q;
      Psp_wh = Get_le16(pPsp_q + 6);
      if (Psp_wh != 0) {
        Psp_wh = Psp_wh | (Psp_wh << 16);
        pPsp_q += 8;
      } else {
        Psp_wh = Get_le32(pPsp_q + 8);
        pPsp_q += 12;
      }
      Psp_k = 2;
      do {
        setXY0(pPsp_s, Psp_x + (uchar)pPsp_q0[2], Psp_y + (uchar)pPsp_q0[3]);
        setUV0(pPsp_s, (uchar)pPsp_q0[0], (uchar)pPsp_q0[1]);
        pPsp_s->clut = 0x7800;
        *(ulong *)&pPsp_s->w = Swap_half32(Psp_wh);
        pPsp_s++;
      } while (--Psp_k != 0);
      pPsp_ofs_w++;
      pPsp_id_w++;
    }
    pPsp_data += 8;
  }
}

void Psp_trans(void) {
  long Tera_tpage_tex_no(ushort Tpage);
  GAME_WORK *pG;
  long *pFlg;
  ushort *pOfs;
  uchar *pId;
  ulong i;
  PSP_SPRT *pS;
  ulong z;
  long Clut;
  long Ofs;
  ulong v;

  pG = &G;
  pFlg = (long *)((uchar *)pG + pG->Cut_no * 4 + 0x791C);
  pOfs = pPsp_ofs;
  pId = pPsp_id;
  i = pG->pRoom->nSprite;
  pS = pPsp_sprt + pG->Cbuf_id;
  while (i-- != 0) {
    if (Flg_ck((ulong *)pFlg, *pId)) {
      z = *pOfs;
      Ofs = Psp_ofs_get(i);
      z += Ofs;
      if (z < 0x400) {
        v = z;
        z = 0;
      } else {
        v = z & 0x3FF;
        z = (z & 0xFC00) >> 10;
      }
      Clut = Tera_tpage_tex_no(pS->tpage);
      Psp_sprt_put(pS, Clut, z, v);
    }
    pS += 2;
    pOfs++;
    pId++;
  }
}

/* Per-sprite depth corrections for single stage/room/cut cases. */
long Psp_ofs_get(long No) {
  long r;

  r = 0;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x19:
        case 0x1a:
        case 0x1c:
          r = 20;
          break;
        }
        break;
      case 1:
        switch (No) {
        case 0xe:
        case 0xf:
        case 0x12:
        case 0x13:
        case 0x15:
          r = 17;
          break;
        }
        break;
      }
      break;
    case 4:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x32:
        case 0x39:
        case 0x45:
          r = 10;
          break;
        case 0x2b:
          r = 12;
          break;
        case 0x46:
          r = 5;
          break;
        case 0xd:
          r = -7;
          break;
        }
        break;
      }
      break;
    case 6:
      switch (G.Cut_no) {
      case 11:
        switch (No) {
        case 0x39:
          r = -9;
          break;
        }
        break;
      }
      break;
    case 8:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x18:
        case 0x19:
        case 0x1a:
          r = 5;
          break;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x8:
        case 0x11:
          r = 1;
          break;
        }
        break;
      }
      break;
    case 31:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x32:
        case 0x39:
        case 0x45:
          r = 8;
          break;
        case 0x2b:
          r = 12;
          break;
        case 0x46:
          r = 5;
          break;
        case 0xd:
          r = -7;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 1:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 2:
      case 16:
        if (No >= 0x3b && No <= 0x46) {
          r = 36;
        }
        break;
      case 11:
        r = 39;
        break;
      }
      break;
    case 3:
      switch (G.Cut_no) {
      case 10:
        switch (No) {
        case 0x3c:
        case 0x3d:
        case 0x3e:
        case 0x3f:
        case 0x40:
        case 0x41:
        case 0x42:
        case 0x43:
          r = 60;
          break;
        }
        break;
      }
      break;
    case 5:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x52:
        case 0x53:
        case 0x54:
          r = 20;
          break;
        }
        break;
      case 9:
        r = -30;
        break;
      }
      break;
    case 7:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x1d:
        case 0x1e:
        case 0x1f:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
          r = 15;
          break;
        }
        break;
      }
      break;
    case 15:
      switch (G.Cut_no) {
      case 16:
        switch (No) {
        case 0x11:
        case 0x12:
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x3c:
        case 0x3d:
        case 0x42:
        case 0x43:
        case 0x44:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x3f:
        case 0x40:
        case 0x47:
        case 0x4c:
        case 0x4f:
          r = 24;
          break;
        }
        break;
      }
      break;
    case 17:
      switch (G.Cut_no) {
      case 3:
        r = 6;
        break;
      }
      break;
    case 18:
      switch (G.Cut_no) {
      case 2:
        r = 18;
        break;
      }
      break;
    case 20:
      switch (G.Cut_no) {
      case 7:
        r = 512;
        break;
      case 9:
        r = 512;
        break;
      }
      break;
    case 24:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x7:
        case 0x8:
        case 0x9:
        case 0xa:
        case 0xd:
          r = 10;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 2:
    switch (G.Room_no) {
    case 0:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x28:
        case 0x2a:
        case 0x2b:
        case 0x53:
        case 0x54:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 3:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x59:
          r = 24;
          break;
        }
        break;
      }
      break;
    case 4:
      switch (G.Cut_no) {
      case 2:
        r = 9;
        break;
      case 5:
        switch (No) {
        case 0x4a:
        case 0x4b:
        case 0x4c:
        case 0x4d:
        case 0x4e:
        case 0x4f:
        case 0x56:
          r = 40;
          break;
        }
        break;
      case 6:
        switch (No) {
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2a:
          r = 40;
          break;
        }
        break;
      }
      break;
    case 6:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x61:
        case 0x62:
          r = 5;
          break;
        }
        break;
      }
      break;
    case 9:
      switch (G.Cut_no) {
      case 3:
        break;
      case 6:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
          r = 8;
          break;
        }
        break;
      }
      break;
    case 10:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x17:
        case 0x1a:
        case 0x1c:
        case 0x5d:
          r = 40;
          break;
        }
        break;
      }
      break;
    case 11:
      switch (G.Cut_no) {
      case 4:
        switch (No) {
        case 0x17:
        case 0x1c:
        case 0x1d:
          r = 20;
          break;
        }
        break;
      }
      break;
    case 12:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x2e:
        case 0x2f:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 6:
        switch (No) {
        case 0x8:
          r = 25;
          break;
        }
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x28:
        case 0x2a:
        case 0x2b:
        case 0x53:
        case 0x54:
          r = 10;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 3:
    switch (G.Room_no) {
    case 5:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x5f:
          r = 3;
          break;
        }
        break;
      case 1:
        switch (No) {
        case 0x13:
          r = -10;
          break;
        }
        break;
      }
      break;
    case 8:
      switch (G.Cut_no) {
      case 13:
        switch (No) {
        case 0x12:
        case 0x13:
          r = -1;
          break;
        }
        break;
      }
      break;
    case 11:
      switch (G.Cut_no) {
      case 9:
        r = 14;
        break;
      }
      break;
    case 12:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x29:
        case 0x2a:
        case 0x2b:
        case 0x2c:
        case 0x2d:
        case 0x2e:
        case 0x2f:
        case 0x30:
        case 0x31:
          r = 11;
          break;
        }
        break;
      case 6:
        switch (No) {
        case 0x2e:
        case 0x2f:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
        case 0x38:
          r = 29;
          break;
        case 0x55:
          r = 25;
          break;
        case 0x4a:
        case 0x4b:
        case 0x4c:
        case 0x4d:
        case 0x4e:
          r = 14;
          break;
        }
        break;
      case 9:
        switch (No) {
        case 0x3e:
        case 0x40:
          r = 3;
          break;
        case 0x46:
        case 0x47:
          r = -20;
          break;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x12:
        case 0x17:
        case 0x1d:
        case 0x1e:
        case 0x1f:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x23:
        case 0x27:
        case 0x2b:
        case 0x2c:
        case 0x2d:
          r = 36;
          break;
        }
        break;
      case 1:
        r = 20;
        break;
      case 4:
        switch (No) {
        case 0x8:
        case 0x9:
        case 0x10:
        case 0x11:
          r = 25;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 4:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x3b:
        case 0x43:
        case 0x4b:
          r = 20;
          break;
        }
        break;
      }
      break;
    case 4:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0xa:
        case 0xb:
        case 0xc:
        case 0x11:
        case 0x12:
          r = 15;
          break;
        }
        break;
      case 7:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
        case 0x7:
        case 0x8:
        case 0x9:
          r = 24;
          break;
        }
        break;
      }
      break;
    case 7:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0xd:
        case 0xe:
        case 0x10:
          r = 7;
          break;
        }
        break;
      case 3:
        r = 16;
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x2d:
        case 0x2e:
          r = 5;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 5:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x19:
        case 0x1a:
        case 0x1c:
          r = 20;
          break;
        }
        break;
      case 1:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
        case 0x7:
        case 0x8:
        case 0x9:
        case 0xa:
        case 0xb:
        case 0xc:
        case 0xd:
        case 0xe:
        case 0xf:
        case 0x12:
        case 0x13:
        case 0x15:
          r = 17;
          break;
        }
        break;
      }
      break;
    case 31:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x32:
        case 0x39:
        case 0x45:
          r = 8;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 6:
    switch (G.Room_no) {
    case 7:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x1d:
        case 0x1e:
        case 0x1f:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
          r = 15;
          break;
        }
        break;
      }
      break;
    case 20:
      switch (G.Cut_no) {
      case 7:
        r = 512;
        break;
      case 9:
        r = 512;
        break;
      }
      break;
    case 24:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x7:
        case 0x8:
        case 0x9:
        case 0xa:
        case 0xd:
          r = 10;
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
