/* GX model drawing: parts/character/object draws, matrix loads, textured strip drawers and the
   draw calls the effect system runs. */

#include "types.h"
#include "system.h"
#include "d_put.h"
#include "game_work.h"
#include "em_work.h"
#include "be_flg.h"
#include "byteorder.h"
#include "libgte.h"
#include "gte_types.h"
#include "gxt.h"
#include "room.h"
#include "door.h"
#include "sys_flg.h"
#include "sub.h"
#include "tera.h"
#include "joint.h"
#include "main.h"
#include "shi_han.h"
#include "gx_func.h"
#include "shi_tsk.h"
#include "tmd.h"
#include "md_sub.h"
#include "os_func.h"
#include "em_id.h"

typedef float (*MtxP)[4];

/* A textured triangle: texture coordinates, CLUT, texture page and three vertex/normal indices. */
typedef struct GXM_TRI {
  uchar u0, v0;       /* 0x00 */
  ushort Clut;        /* 0x02 */
  uchar u1, v1;       /* 0x04 */
  uchar Tpage;        /* 0x06 */
  uchar n0;           /* 0x07 */
  uchar u2, v2;       /* 0x08 */
  uchar n1;           /* 0x0A */
  uchar n2;           /* 0x0B */
} GXM_TRI;

/* A textured quad; bit 0x8000 of Tpage hides it from the depth sort. */
typedef struct GXM_QUAD {
  uchar u0, v0;       /* 0x00 */
  ushort Clut;        /* 0x02 */
  uchar u1, v1;       /* 0x04 */
  ushort Tpage;       /* 0x06 */
  uchar u2, v2;       /* 0x08 */
  uchar n0;           /* 0x0A */
  uchar n1;           /* 0x0B */
  uchar u3, v3;       /* 0x0C */
  uchar n2;           /* 0x0E */
  uchar n3;           /* 0x0F */
} GXM_QUAD;

/* A draw request (0x18 bytes), chained by pNext. */
typedef struct GXM_DRAW {
  long No;                 /* 0x00 */
  long Cam_no;             /* 0x04 */
  long Mirror;             /* 0x08 */
  uchar pad0C[0x8];        /* 0x0C */
  struct GXM_DRAW *pNext;  /* 0x14 */
} GXM_DRAW;

typedef struct GXM_TMD {
  SVECTOR *pVtx;      /* 0x00 */
  SVECTOR *pNrm;      /* 0x04 */
  ulong Vtx_num;      /* 0x08, also the normal count */
  GXM_TRI *pTri;      /* 0x0C */
  GXM_QUAD *pQuad;    /* 0x10 */
  ushort Tri_num;     /* 0x14 */
  ushort Quad_num;    /* 0x16 */
} GXM_TMD;

typedef struct GXM_PARTS {
  ulong Flg;          /* 0x00 */
  uchar pad0004[0x4];
  GXM_TMD *pTmd;      /* 0x08 */
  uchar pad000C[0x34];
  MATRIX Workm;       /* 0x40 */
  uchar pad0060[0x8];
  ulong Poly_rgb;     /* 0x68 */
  uchar pad006C[0x8];
  long Color1;        /* 0x74 */
  long Color2;        /* 0x78 */
  ushort Cnt0;        /* 0x7C: index into Bomb_tbl (BOMB_FREE) */
  uchar pad007E[0x1E];
  short Size[3];      /* 0x9C: scale, 0x1000 = 1 */
  short Gxm_flg;      /* 0xA2 */
  uchar pad00A4[0x4];
  uchar *pData;       /* 0xA8 */
  uchar pad00AC[0x10];
} GXM_PARTS;

typedef struct GXM_MODEL {
  ulong Flg;          /* 0x000 */
  uchar pad0004[0x4];
  uchar Parts_num;    /* 0x008 */
  uchar pad0009[0x5];
  uchar Light_mtx_no; /* 0x00E */
  uchar pad000F[0x25];
  VECTOR Pos;         /* 0x034 */
  uchar pad0044[0x6];
  uchar Id;           /* 0x04A */
  uchar pad004B[0xBD];
  GXM_PARTS *pParts;  /* 0x108 */
  uchar pad010C[0x6C];
  short Coat[3];      /* 0x178 */
  ushort Coat_type;   /* 0x17E */
} GXM_MODEL;

static inline void GXPosition3s16(short x, short y, short z) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = z;
}

static inline void GXNormal3s16(short x, short y, short z) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = z;
}

long Gxm_mtx_set(MtxP a, MtxP b);
long Gxm_view_mtx_set(MtxP a);

extern void PSMTXConcat(const Mtx, const Mtx, Mtx);
extern void PSMTXMultVec(const Mtx m, const Vec *src, Vec *dst);

void Color_ch_set(ulong Color1, ulong Color2);
void Coat_quad_light(SVECTOR *n0, SVECTOR *n1, SVECTOR *n2, SVECTOR *n3, ulong k);
void Gxm_skin_set(void *pEm, GXM_PARTS *p, uchar *pd, long a);
void Gxm_skin_avg(void *pEm, GXM_PARTS *p, uchar *pd, long a);
void Gxm_skin_blend(void *pEm, GXM_PARTS *p, uchar *pd, long a);
long Gxm_parts_draw(GXM_MODEL *pw, GXM_PARTS *p, long a, long b, MtxP m, long c);
long Gxm_char_draw(long a, long b, MtxP m, ulong idx);
long Gxm_om_draw(long a, long b, MtxP m, ulong idx);
long Gxm_file_draw(long a, long b, MtxP m);
long Gxm_sel_draw(long a, long b, MtxP m);
void Gxm_skin_draw(void *pEm0, void *p0, long a, long b, MtxP m, long c);
long Gxm_strip_draw(void *p, GXM_TMD *t, long a, long b, long c);
long Gxm_strip_draw_color(void *p, GXM_TMD *t, long a, long b, long c);
long Gxm_door_strip_draw(GXM_TMD *t, long a, long b);
long Gxm_strip_draw_bomb(GXM_TMD *t, GXM_PARTS *p, long a, long b, MtxP m, long c);
long Gxm_strip_draw_hide(GXM_TMD *t, long a, long b);
long Gxm_strip_draw_hide1(GXM_TMD *t, long a, long b, long c);
long Gxm_tri_draw(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c);
long Gxm_quad_draw(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c);
long Gxm_door_tri_draw(GXM_TMD *t, long a, long b);
long Gxm_door_quad_draw(GXM_TMD *t, long a, long b);
long Gxm_tri_draw_color(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c);
long Gxm_quad_draw_color(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c);
long Gxm_tri_draw_bomb(GXM_TMD *t, long a, long b, MtxP m);
long Gxm_quad_draw_bomb(GXM_TMD *t, long a, long b, MtxP m);
long Gxm_quad_draw_hide(GXM_TMD *t, long a, long b);
long Gxm_quad_draw_hide1(GXM_TMD *t, long a, long b, ulong c);
long Gxm_obj_z_get(GXM_TMD *p, MATRIX *m, long far);
void Gxm_hide_quad_sort(GXM_TMD *p, MATRIX *m, long a, ulong b, long c);
void Gxm_char_draw_req(ENEMY_WORK *p, long a, long b, long c);
void Gxm_om_draw_req(OM_WORK *pw, long a, long b, long c);
void Gxm_prepass_draw(GXM_DRAW **pp);

GXM_QUAD Coat_quad_tbl[3] = {
    {0x40, 0xC0, 0xF8C0, 0x5E, 0xC0, 0x00B9, 0x40, 0xDE, 0, 0, 0x5E, 0xDE, 0, 0},
    {0x40, 0xE0, 0xF8C0, 0x5E, 0xE0, 0x00D9, 0x40, 0xFE, 0, 0, 0x5E, 0xFE, 0, 0},
    {0x20, 0xE0, 0xF8C0, 0x3E, 0xE0, 0x00D9, 0x20, 0xFE, 0, 0, 0x3E, 0xFE, 0, 0},
};

VTX_DESC Gxm_zclear_vtx_desc[] = {
    {9, 1, 0, 3, 0, 0, 0},
    {0xFF, 2, 0, 4, 0, 0, 0},
};

ulong Gxm_vtx_col[16];
SVECTOR Gxm_skin_vtx[120];
SVECTOR Gxm_skin_nrm[123];

uchar Gxm_alpha_tbl[8] = {0xA0, 0xC0, 0x80, 0x60, 0xF0, 0xC0, 0x80, 0x40};
short Gxm_bomb_ofs[4];

void Col_scale(GXColor *pCol, ulong c) {
    float f;

    f = 1.5f * (c & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    pCol->r = f;
    f = 1.5f * ((c >> 8) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    pCol->g = f;
    f = 1.5f * ((c >> 16) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    pCol->b = f;
}

void Color_ch_set(ulong Color1, ulong Color2) {
    float f;
    ulong r0, g0, b0, r1, g1, b1;
    GXColor *c;

    f = 2.0f * (Color1 & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    r0 = (uchar)f;
    f = 2.0f * ((Color1 >> 8) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    g0 = (uchar)f;
    f = 2.0f * ((Color1 >> 16) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    b0 = (uchar)f;
    f = 2.0f * (Color2 & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    r1 = (uchar)f;
    f = 2.0f * ((Color2 >> 8) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    g1 = (uchar)f;
    f = 2.0f * ((Color2 >> 16) & 0xFF);
    if (f > 255.0f) {
        f = 255.0f;
    }
    b1 = (uchar)f;
    c = (GXColor *)Gxm_vtx_col;
    c[5].r = (r1 + c[5].r) >> 1;
    c[5].g = (g1 + c[5].g) >> 1;
    c[5].b = (b1 + c[5].b) >> 1;
    c[6].r = r0;
    c[6].g = g0;
    c[6].b = b0;
    c[7].r = (r1 + c[7].r) >> 1;
    c[7].g = (g1 + c[7].g) >> 1;
    c[7].b = (b1 + c[7].b) >> 1;
    c[1].r = (r1 + c[1].r) >> 1;
    c[1].g = (g1 + c[1].g) >> 1;
    c[1].b = (b1 + c[1].b) >> 1;
    c[2].r = r0;
    c[2].g = g0;
    c[2].b = b0;
}

void Coat_quad_light(SVECTOR *n0, SVECTOR *n1, SVECTOR *n2, SVECTOR *n3, ulong k) {
    VECTOR v;
    uchar c0, c1, c2, c3;
    float f;

    LocalLight(n0, &v);
    c0 = __abs(v.vx) >> 4;
    ((GXColor *)Gxm_vtx_col)[4].r = c0;
    ((GXColor *)Gxm_vtx_col)[4].g = c0;
    ((GXColor *)Gxm_vtx_col)[4].b = c0;
    LocalLight(n1, &v);
    c1 = __abs(v.vx) >> 4;
    ((GXColor *)Gxm_vtx_col)[5].r = c1;
    ((GXColor *)Gxm_vtx_col)[5].g = c1;
    ((GXColor *)Gxm_vtx_col)[5].b = c1;
    LocalLight(n2, &v);
    c2 = __abs(v.vx) >> 4;
    ((GXColor *)Gxm_vtx_col)[6].r = c2;
    ((GXColor *)Gxm_vtx_col)[6].g = c2;
    ((GXColor *)Gxm_vtx_col)[6].b = c2;
    LocalLight(n3, &v);
    c3 = __abs(v.vx) >> 4;
    ((GXColor *)Gxm_vtx_col)[7].r = c3;
    ((GXColor *)Gxm_vtx_col)[7].g = c3;
    ((GXColor *)Gxm_vtx_col)[7].b = c3;
    ((GXColor *)Gxm_vtx_col)[4].a = c0;
    ((GXColor *)Gxm_vtx_col)[5].a = c1;
    ((GXColor *)Gxm_vtx_col)[6].a = c2;
    ((GXColor *)Gxm_vtx_col)[7].a = c3;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].r;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].g;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].b;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].b = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].r;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].g;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].b;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].b = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].r;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].g;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].b;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].b = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].r;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].g;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].b;
    if (f > 255.0f) {
        f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].b = f;
}

void Gxm_skin_set(void *pEm, GXM_PARTS *p, uchar *pd, long a) {
  MATRIX m;
  VECTOR v;
  GXM_TMD *t;
  SVECTOR *s0;
  SVECTOR *s1;
  SVECTOR *s2;
  ulong n;
  short *pKpos;
  SVECTOR *pVtx;
  ulong j;
  SVECTOR *pNrm;
  ulong i0, i1, i2;
  short *py;

  t = p->pTmd;
  pKpos = *(short **)((uchar *)pEm + 0x11C);
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  do {
    j = pd[0];
    gte_SetRotMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    gte_SetTransMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    v.vx = (short)Get_le16(&pKpos[j * 3]);
    v.vy = (short)Get_le16(&pKpos[j * 3 + 1]);
    v.vz = (short)Get_le16(&pKpos[j * 3 + 2]);
    gte_ldlv0(&v);
    gte_rt();
    gte_stlvnl((VECTOR *)m.t);
    gte_SetTransMatrix(&m);
    n = pd[1];
    pd += 2;
    do {
      i0 = pd[0];
      i1 = pd[1];
      i2 = pd[2];
      gte_ldv3(&pVtx[i0], &pVtx[i1], &pVtx[i2]);
      gte_rtv0tr();
      gte_stsv(s0 = &Gxm_skin_vtx[i0]);
      gte_rtv1tr();
      gte_stsv(s1 = &Gxm_skin_vtx[i1]);
      gte_rtv2tr();
      gte_stsv(s2 = &Gxm_skin_vtx[i2]);
      if (a) {
        py = &s0->vy;
        if (*py > 0) {
          *py = 0;
        }
        py = &s1->vy;
        if (*py > 0) {
          *py = 0;
        }
        py = &s2->vy;
        if (*py > 0) {
          *py = 0;
        }
      }
      gte_ldv3(&pNrm[i0], &pNrm[i1], &pNrm[i2]);
      gte_rtv0();
      gte_stsv(&Gxm_skin_nrm[i0]);
      gte_rtv1();
      gte_stsv(&Gxm_skin_nrm[i1]);
      gte_rtv2();
      gte_stsv(&Gxm_skin_nrm[i2]);
      pd += 3;
    } while (--n);
  } while (*pd != 0xFF);
}

void Gxm_skin_avg(void *pEm, GXM_PARTS *p, uchar *pd, long a) {
  MATRIX m;
  SVECTOR sv[3];
  SVECTOR sn[3];
  VECTOR v;
  GXM_TMD *t;
  ulong n;
  short *pKpos;
  SVECTOR *pVtx;
  ulong j;
  SVECTOR *pNrm;
  uchar i0, i1, i2;
  SVECTOR *s;
  short *py;
  short *pz;

  t = p->pTmd;
  pKpos = *(short **)((uchar *)pEm + 0x11C);
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  do {
    j = pd[0];
    gte_SetRotMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    gte_SetTransMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    v.vx = (short)Get_le16(&pKpos[j * 3]);
    v.vy = (short)Get_le16(&pKpos[j * 3 + 1]);
    v.vz = (short)Get_le16(&pKpos[j * 3 + 2]);
    gte_ldlv0(&v);
    gte_rt();
    gte_stlvnl((VECTOR *)m.t);
    gte_SetTransMatrix(&m);
    n = pd[1];
    pd += 2;
    do {
      i0 = pd[0];
      i1 = pd[1];
      i2 = pd[2];
      gte_ldv3(&pVtx[i0], &pVtx[i1], &pVtx[i2]);
      gte_rtv0tr();
      gte_stsv(&sv[0]);
      gte_rtv1tr();
      gte_stsv(&sv[1]);
      gte_rtv2tr();
      gte_stsv(&sv[2]);
      gte_ldv3(&pNrm[i0], &pNrm[i1], &pNrm[i2]);
      gte_rtv0();
      gte_stsv(&sn[0]);
      gte_rtv1();
      gte_stsv(&sn[1]);
      gte_rtv2();
      gte_stsv(&sn[2]);
      if (i0 != 0xFF) {
        s = &Gxm_skin_vtx[i0];
        py = &s->vy;
        pz = &s->vz;
        s->vx = (sv[0].vx + s->vx) / 2;
        *py = (sv[0].vy + *py) / 2;
        *pz = (sv[0].vz + *pz) / 2;
        if (a && *py > 0) {
          *py = 0;
        }
        Gxm_skin_nrm[i0].vx = (sn[0].vx + Gxm_skin_nrm[i0].vx) / 2;
        Gxm_skin_nrm[i0].vy = (sn[0].vy + Gxm_skin_nrm[i0].vy) / 2;
        Gxm_skin_nrm[i0].vz = (sn[0].vz + Gxm_skin_nrm[i0].vz) / 2;
      }
      if (i1 != 0xFF) {
        Gxm_skin_vtx[i1].vx = (sv[1].vx + Gxm_skin_vtx[i1].vx) / 2;
        Gxm_skin_vtx[i1].vy = (sv[1].vy + Gxm_skin_vtx[i1].vy) / 2;
        Gxm_skin_vtx[i1].vz = (sv[1].vz + Gxm_skin_vtx[i1].vz) / 2;
        py = &Gxm_skin_vtx[i1].vy;
        if (a && *py > 0) {
          *py = 0;
        }
        Gxm_skin_nrm[i1].vx = (sn[1].vx + Gxm_skin_nrm[i1].vx) / 2;
        Gxm_skin_nrm[i1].vy = (sn[1].vy + Gxm_skin_nrm[i1].vy) / 2;
        Gxm_skin_nrm[i1].vz = (sn[1].vz + Gxm_skin_nrm[i1].vz) / 2;
      }
      if (i2 != 0xFF) {
        Gxm_skin_vtx[i2].vx = (sv[2].vx + Gxm_skin_vtx[i2].vx) / 2;
        Gxm_skin_vtx[i2].vy = (sv[2].vy + Gxm_skin_vtx[i2].vy) / 2;
        Gxm_skin_vtx[i2].vz = (sv[2].vz + Gxm_skin_vtx[i2].vz) / 2;
        py = &Gxm_skin_vtx[i2].vy;
        if (a && *py > 0) {
          *py = 0;
        }
        Gxm_skin_nrm[i2].vx = (sn[2].vx + Gxm_skin_nrm[i2].vx) / 2;
        Gxm_skin_nrm[i2].vy = (sn[2].vy + Gxm_skin_nrm[i2].vy) / 2;
        Gxm_skin_nrm[i2].vz = (sn[2].vz + Gxm_skin_nrm[i2].vz) / 2;
      }
      pd += 3;
    } while (--n);
  } while (*pd != 0xFF);
}

void Gxm_skin_blend(void *pEm, GXM_PARTS *p, uchar *pd, long a) {
  SVECTOR *s0;
  SVECTOR *s1;
  SVECTOR *s2;
  ulong i2;
  ulong i0;
  SVECTOR sv[2][3];
  SVECTOR sn[2][3];
  short w1;
  short w2;
  MATRIX m;
  short w0;
  VECTOR v;
  GXM_TMD *t;
  short *py;
  ulong j;
  short *pKpos;
  SVECTOR *pVtx;
  SVECTOR *pNrm;
  ulong i1;

  t = p->pTmd;
  pKpos = *(short **)((uchar *)pEm + 0x11C);
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  do {
    j = pd[0];
    gte_SetRotMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    gte_SetTransMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    v.vx = (short)Get_le16(&pKpos[j * 3]);
    v.vy = (short)Get_le16(&pKpos[j * 3 + 1]);
    v.vz = (short)Get_le16(&pKpos[j * 3 + 2]);
    gte_ldlv0(&v);
    gte_rt();
    gte_stlvnl((VECTOR *)m.t);
    gte_SetTransMatrix(&m);
    i0 = pd[2];
    i1 = pd[4];
    i2 = pd[6];
    gte_ldv3(&pVtx[i0], &pVtx[i1], &pVtx[i2]);
    gte_rtv0tr();
    gte_stsv(&sv[0][0]);
    gte_rtv1tr();
    gte_stsv(&sv[0][1]);
    gte_rtv2tr();
    gte_stsv(&sv[0][2]);
    gte_ldv3(&pNrm[i0], &pNrm[i1], &pNrm[i2]);
    gte_rtv0();
    gte_stsv(&sn[0][0]);
    gte_rtv1();
    gte_stsv(&sn[0][1]);
    gte_rtv2();
    gte_stsv(&sn[0][2]);
    j = pd[1];
    gte_SetRotMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    gte_SetTransMatrix((MATRIX *)(*(uchar **)((uchar *)pEm + 0x108) + j * 0xBC + 0x40));
    v.vx = (short)Get_le16(&pKpos[j * 3]);
    v.vy = (short)Get_le16(&pKpos[j * 3 + 1]);
    v.vz = (short)Get_le16(&pKpos[j * 3 + 2]);
    gte_ldlv0(&v);
    gte_rt();
    gte_stlvnl((VECTOR *)m.t);
    gte_SetTransMatrix(&m);
    w0 = pd[3] << 5;
    w1 = pd[5] << 5;
    w2 = pd[7] << 5;
    gte_ldv3(&pVtx[i0], &pVtx[i1], &pVtx[i2]);
    gte_rtv0tr();
    gte_stsv(&sv[1][0]);
    gte_rtv1tr();
    gte_stsv(&sv[1][1]);
    gte_rtv2tr();
    gte_stsv(&sv[1][2]);
    gte_ldv3(&pNrm[i0], &pNrm[i1], &pNrm[i2]);
    gte_rtv0();
    gte_stsv(&sn[1][0]);
    gte_rtv1();
    gte_stsv(&sn[1][1]);
    gte_rtv2();
    gte_stsv(&sn[1][2]);
    LoadAverageShort12(&sv[0][0], &sv[1][0], 0x1000 - w0, w0, s0 = &Gxm_skin_vtx[i0]);
    LoadAverageShort12(&sv[0][1], &sv[1][1], 0x1000 - w1, w1, s1 = &Gxm_skin_vtx[i1]);
    LoadAverageShort12(&sv[0][2], &sv[1][2], 0x1000 - w2, w2, s2 = &Gxm_skin_vtx[i2]);
    if (a) {
      py = &s0->vy;
      if (*py > 0) {
        *py = 0;
      }
      py = &s1->vy;
      if (*py > 0) {
        *py = 0;
      }
      py = &s2->vy;
      if (*py > 0) {
        *py = 0;
      }
    }
    LoadAverageShort12(&sn[0][0], &sn[1][0], 0x1000 - w0, w0, &Gxm_skin_nrm[i0]);
    LoadAverageShort12(&sn[0][1], &sn[1][1], 0x1000 - w1, w1, &Gxm_skin_nrm[i1]);
    LoadAverageShort12(&sn[0][2], &sn[1][2], 0x1000 - w2, w2, &Gxm_skin_nrm[i2]);
  } while (*(pd += 8) != 0xFF);
}

static inline void Vec_set(Vec *v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

long Gxm_parts_draw(GXM_MODEL *pw, GXM_PARTS *p, long a, long b, MtxP m, long c) {
  extern void Svec_set();
    GXColor col;
    VECTOR sc;
    Vec v;
    MATRIX mat;
    Mtx mtx;
    uchar *pd;
    ulong n;
    SVECTOR *pNrm;
    SVECTOR *pVtx;
    GXM_TMD *t;
    ulong i;
    ulong num;
    SVECTOR *pNrm2;
    SVECTOR *pVtx2;
    GXM_TMD *t2;
    SVECTOR *sv;
    SVECTOR *dv;
    SVECTOR *sn;
    SVECTOR *dn;
    ulong trans;
    ulong semi;
    long lf;

    if ((p->Flg & PBE_CUT_CK) && !Hit_ck_point4((VECTOR *)p->Workm.t, G.Cccut)) {
        return 0;
    }
    lf = 0;
    if (!(p->Gxm_flg & (BE2_SKIN | BE2_NO_PART_LIGHT)) && (p->Gxm_flg & BE2_PART_LIGHT)) {
        Set_light(p->Workm.t);
        Light_mtx_save(pw->Light_mtx_no);
        Light_data_set(pw->Light_mtx_no, 0);
        Light_gx_load(m, 0, 0, 0);
        Light_amb_load(pw->Light_mtx_no, 1);
        lf = 1;
    }
    if ((p->Gxm_flg & BE2_BOMB) || !(p->Gxm_flg & BE2_SKIN)) {
        Matrix_copy(&p->Workm, &mat);
        if (p->Flg & PBE_SCALE) {
            sc.vx = p->Size[0];
            sc.vy = p->Size[1];
            sc.vz = p->Size[2];
            ScaleMatrix(&mat, &sc);
        }
        Matrix_to_mtx(&mat, mtx);
    }
    Col_scale(&col, p->Poly_rgb);
    trans = (p->Gxm_flg & BE2_SEMI_TRANS) && !(p->Gxm_flg & BE2_BOMB);
    if ((c & 0x400) && pw->Id == EM_TUISEKI3 && (trans & 0x7FFF)) {
        trans = 0;
        c |= 0x3F0;
    }
    if (semi = trans & 0x7FFF) {
        if (!(trans & 0x8000) && (c & 0x400)) {
            return 0;
        }
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(4, 0, 0, 4, 0);
        } else {
            GXSetNumTevStages(2);
            D_put_tev_set(1, 0xD);
        }
        GXSetBlendMode(1, 4, 1, 0xF);
        col.a = Gxm_alpha_tbl[1];
    } else {
        col.a = 0xFF;
    }
    GXSetChanMatColor(4, col);
    ((GXColor *)Gxm_vtx_col)[0] = col;
    ((GXColor *)Gxm_vtx_col)[1] = col;
    ((GXColor *)Gxm_vtx_col)[2] = col;
    ((GXColor *)Gxm_vtx_col)[4] = col;
    ((GXColor *)Gxm_vtx_col)[5] = col;
    ((GXColor *)Gxm_vtx_col)[6] = col;
    ((GXColor *)Gxm_vtx_col)[7] = col;
    if (p->Gxm_flg & BE2_BOMB) {
        if (c & 0x400) {
            GXSetCullMode(0);
            Gxm_strip_draw_bomb(p->pTmd, p, a, b, m, (long)mtx);
            GXSetCullMode(2);
        }
    } else if (p->Gxm_flg & BE2_SKIN) {
        if (p->Gxm_flg & BE2_FLOOR_CLIP) {
            pd = p->pData;
            n = Get_le32(pd);
            Gxm_skin_set(pw, p, pd + (n & 0xFFFF), 1);
            if (n >> 16) {
                Gxm_skin_avg(pw, p, pd + (n >> 16), 1);
            }
            if (n = Get_le32(pd + 4)) {
                Gxm_skin_blend(pw, p, pd + n, 1);
            }
        } else {
            pd = p->pData;
            n = Get_le32(pd);
            Gxm_skin_set(pw, p, pd + (n & 0xFFFF), 0);
            if (n >> 16) {
                Gxm_skin_avg(pw, p, pd + (n >> 16), 0);
            }
            if (n = Get_le32(pd + 4)) {
                Gxm_skin_blend(pw, p, pd + n, 0);
            }
        }
        t = p->pTmd;
        GXSetChanCtrl(0, 1, 0, 1, 7, 2, 1);
        pVtx = t->pVtx;
        pNrm = t->pNrm;
        t->pVtx = Gxm_skin_vtx;
        t->pNrm = Gxm_skin_nrm;
        Gxm_view_mtx_set(m);
        Gxm_strip_draw_color(p, t, a, b, c);
        t->pVtx = pVtx;
        t->pNrm = pNrm;
        GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
    } else if (p->Gxm_flg & BE2_RIGID) {
        t2 = p->pTmd;
        GXSetChanCtrl(0, 1, 0, 1, 7, 2, 1);
        if (p->Gxm_flg & BE2_FLOOR_CLIP) {
            pVtx2 = t2->pVtx;
            pNrm2 = t2->pNrm;
            num = p->pTmd->Vtx_num & 0xFFFF;
            sv = pVtx2;
            dv = Gxm_skin_vtx;
            sn = pNrm2;
            dn = Gxm_skin_nrm;
            for (i = 0; i < num; i++) {
                Vec_set(&v, sv->vx, sv->vy, sv->vz);
                PSMTXMultVec(mtx, &v, &v);
                v.x = v.x < -32768.0f ? -32768.0f : (v.x > 32767.0f ? 32767.0f : v.x);
                v.y = v.y < -32768.0f ? -32768.0f : (v.y > 32767.0f ? 32767.0f : v.y);
                v.z = v.z < -32768.0f ? -32768.0f : (v.z > 32767.0f ? 32767.0f : v.z);
                Svec_set(dv, (long)v.x, (long)v.y, (long)v.z);
                if (dv->vy > 0) {
                    dv->vy = 0;
                }
                Vec_set(&v, sn->vx, sn->vy, sn->vz);
                PSMTXMultVecSR(mtx, &v, &v);
                Svec_set(dn, (long)v.x, (long)v.y, (long)v.z);
                sv++;
                dv++;
                sn++;
                dn++;
            }
            t2->pVtx = Gxm_skin_vtx;
            t2->pNrm = Gxm_skin_nrm;
            Gxm_view_mtx_set(m);
            Gxm_strip_draw_color(p, t2, a, b, c);
            t2->pVtx = pVtx2;
            t2->pNrm = pNrm2;
        } else {
            Gxm_mtx_set(mtx, m);
            Gxm_strip_draw(p, t2, a, b, c);
        }
        GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
    }
    if (lf) {
        Set_light((long *)&pw->Pos);
        Light_mtx_save(pw->Light_mtx_no);
        Light_data_set(pw->Light_mtx_no, 0);
        Light_gx_load(m, 0, 0, 0);
        Light_amb_load(pw->Light_mtx_no, 1);
    }
    if (semi) {
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
        } else {
            GXSetNumTevStages(3);
            D_put_tev_set(1, 0xC);
        }
        GXSetBlendMode(1, 4, 5, 0xF);
    }
    return 0;
}

static inline void Gxm_zclear(void) {
  Mtx m;
  Mtx m2;
  GXColor amb = {0xFF, 0xFF, 0xFF, 0xFF};
  GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

  Tera_view_ortho(m);
  GXSetColorUpdate(0);
  D_put_vtx_desc_set(0, Gxm_zclear_vtx_desc);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xFF, 0xFF, 4);
  GXSetTevOp(0, 4);
  GXSetBlendMode(1, 4, 5, 0xF);
  GXSetZMode(1, 7, 1);
  GXSetZCompLoc(1);
  GXSetAlphaCompare(7, 0, 0, 7, 0);
  GXSetNumChans(1);
  GXSetChanAmbColor(4, amb);
  GXSetChanMatColor(4, mat);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  PSMTXTrans(m2, 0.0f, 0.0f, -16769022.0f);
  PSMTXConcat(m, m2, m2);
  GXLoadPosMtxImm(m2, 0);
  GXBegin(0x80, 0, 4);
  GXWGFifo.s16 = 0;
  GXWGFifo.s16 = 0;
  GXWGFifo.s16 = 0x280;
  GXWGFifo.s16 = 0;
  GXWGFifo.s16 = 0x280;
  GXWGFifo.s16 = 0x1E0;
  GXWGFifo.s16 = 0;
  GXWGFifo.s16 = 0x1E0;
  GXSetColorUpdate(1);
  GXSetZMode(1, 7, 0);
}

void Gxm_const_unused(float *p) {
    p[0] = 0.0f;
    p[1] = -16769022.0f;
}

long Gxm_char_draw(long a, long b, MtxP m, ulong idx) {
    GXM_MODEL *pw;
    GXM_PARTS *p;
    ulong i;
    long flg;

    GXInvalidateTexAll();
    pw = (GXM_MODEL *)G.pEnemy[idx & 0xFFF];
    G.pEm = (struct ENEMY_WORK *)pw;
    if (pw != 0) {
        if (pw->Flg & BE_NO_DRAW) {
            return 0;
        }
        if (pw->Parts_num == 0) {
            return 0;
        }
        flg = (idx & 0x10000000) ? 0x400 : 0;
        Light_data_set(pw->Light_mtx_no, 0);
        Light_gx_load(m, 0, 0, 0);
        Light_amb_load(pw->Light_mtx_no, 1);
        p = pw->pParts;
        if (!(pw->Flg & BE_ALWAYS_DRAW) && Hit_ck_point4(&pw->Pos, G.Cccut) == 0) {
            for (i = 0; i < pw->Parts_num; p++, i++) {
                if ((p->Flg & PBE_CUT_CK) && (p->Flg & PBE_ACTIVE) && (p->Gxm_flg & BE2_DRAW)) {
                    Gxm_parts_draw(pw, p, a, b, m, flg);
                }
            }
            p = pw->pParts;
            flg |= 0x800;
            for (i = 0; i < pw->Parts_num; p++, i++) {
                if ((p->Flg & PBE_CUT_CK) && (p->Flg & PBE_ACTIVE) && (p->Gxm_flg & BE2_DRAW) &&
                    (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT))) {
                    Gxm_parts_draw(pw, p, a, b, m, flg);
                }
            }
            return 1;
        }
        if (pw->Flg & 8) {
            Coat_mtx[0] = pw->Coat[0];
            Coat_mtx[1] = pw->Coat[1];
            Coat_mtx[2] = pw->Coat[2];
            Coat_mtx[3] = (pw->Coat_type >> 8) & 0xF;
            *(ulong *)&Coat_mtx[4] = (pw->Coat_type & 0xFF) | (pw->Coat_type & 0xFF) << 8 | (pw->Coat_type & 0xFF) << 16 | (pw->Coat_type & 0xFF) << 24;
        }
        for (i = 0; i < pw->Parts_num; p++, i++) {
            if ((p->Flg & PBE_ACTIVE) && (p->Gxm_flg & BE2_DRAW)) {
                Gxm_parts_draw(pw, p, a, b, m, flg);
            }
        }
        p = pw->pParts;
        flg |= 0x800;
        for (i = 0; i < pw->Parts_num; p++, i++) {
            if ((p->Flg & PBE_ACTIVE) && (p->Gxm_flg & BE2_DRAW) && (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT))) {
                Gxm_parts_draw(pw, p, a, b, m, flg);
            }
        }
    }
    return 1;
}

long Gxm_om_draw(long a, long b, MtxP m, ulong idx) {
    GXColor col;
    VECTOR sc;
    VECTOR sv;
    MATRIX mat;
    Mtx mtx;
    long dx, dy, dz;
    long sx, sy, sz;
    long ox, oy, oz;
    ulong trans;
    long blend;
    long rid;
    ulong ln;
    ulong zw;
    long mir;
    ulong semi;
    long k;
    long mode;
    long sflg;
    ulong no;
    OM_WORK *pw;
    GXM_TMD *t;
    GXM_PARTS *p;
    long room;
    SYS_CONF_WORK *pc;

    GXInvalidateTexAll();
    if (G.pRoom->nOmodel == 0 || (no = idx & 0xFFF) >= G.pRoom->nOmodel) {
        goto end;
    }
    pw = &G.Ob_model[no];
    room = Room_id_get(1);
    G.pEm = (struct ENEMY_WORK *)pw;
    if (!(pw->Be_flg & BE_ACTIVE)) {
        goto end;
    }
    if (pw->Be_flg & BE_NO_DRAW) {
        return 0;
    }
    ln = no + 0xC0;
    Light_data_set(ln, 0);
    Light_gx_load(m, 0, 0, 0);
    Light_amb_load(ln, 1);
    if (!(G.System_flg & SYS_MERCENARIES)) {
        if (room == 0x10107 && no + 1 == 2) {
            return 0;
        }
        if (room == 0x40408 && no + 1 == 3) {
            return 0;
        }
        if ((idx & 0x10000000) && (room & 0xFFFF) == 0x40B &&
            (no + 1 == 0xE || no + 1 == 0xF || no + 1 == 0x11 || no + 1 == 0x12)) {
            return 0;
        }
    }
    mir = idx & 0x10000000;
    sflg = 0;
    if (!mir) {
        switch (pw->Type) {
        case OM_TYPE_ITEM:
            mode = 0x2000;
            break;
        default:
            mode = 0;
            break;
        }
    } else {
        mode = 0;
    }
    trans = 0;
    if (G.System_flg & SYS_MERCENARIES) {
        if (room == 0x30712 && no + 1 == 3) {
            mode = 0;
        } else if ((room & 0xFFFF) == 0x600 && no + 1 == 3) {
            sflg |= 2;
        } else if ((room & 0xFFFF) == 0x600 && no + 1 == 4) {
            sflg |= 2;
        }
    } else if (room == 0x6040B && no == 0) {
        sflg |= 1;
        trans = 0x8000;
        mode = 0;
    } else if ((room & 0xFFFF) == 0x211 && no + 1 == 8) {
        if (pw->Attr & 2) {
            pw->Attr &= ~2;
        }
    } else if ((room & 0xFFFF) == 0x210 && no + 1 == 6) {
        if (pw->Attr & 2) {
            pw->Attr &= ~2;
        }
    } else if ((room & 0xFFFF) == 0x219 && no + 1 == 4) {
        if (pw->Attr & 2) {
            pw->Attr &= ~2;
        }
    } else if ((room & 0xFFFF) == 0x40B &&
               (no + 1 == 0xE || no + 1 == 0xF || no + 1 == 0x11 || no + 1 == 0x12)) {
        mode = 0x1000;
    } else if ((room & 0xFFFF) == 0x20F && no + 1 == 4) {
        mode |= 0x314;
    } else if ((room & 0xFFFF) == 0x406 && no == 0) {
        sflg |= 3;
    } else if ((room & 0xFFFF) == 0x309 && no + 1 == 4) {
        mode = 0;
    }
    Col_scale(&col, pw->Poly_rgb);
    if (pw->Type == OM_TYPE_TILE) {
        trans |= 1;
    } else {
        trans |= (pw->Attr & 2) || (mode & 0x200);
    }
    if (semi = trans & 0x7FFF) {
        if (!(trans & 0x8000) && mir) {
            return 0;
        }
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(4, 0, 0, 4, 0);
        } else {
            GXSetNumTevStages(2);
            D_put_tev_set(1, 0xD);
        }
        if (mode & 0x100) {
            col.a = Gxm_alpha_tbl[mode & 7];
            blend = (mode >> 4) & 3;
        } else {
            blend = (pw->Attr >> 2) & 3;
            col.a = Gxm_alpha_tbl[blend];
        }
        switch (blend) {
        case 1:
        case 3:
            GXSetBlendMode(1, 4, 1, 0xF);
            break;
        case 2:
            GXSetBlendMode(3, 1, 1, 0xF);
            break;
        }
    } else {
        col.a = 0xFF;
    }
    GXSetChanMatColor(4, col);
    if (!mir) {
        switch (mode & 0xF000) {
        case 0x9000:
            GXSetCullMode(0);
        case 0x1000:
            GXSetZMode(1, 1, 0);
            break;
        case 0xA000:
            GXSetCullMode(0);
        case 0x2000:
            GXSetZMode(1, 7, 1);
            break;
        case 0x8000:
            GXSetCullMode(0);
            break;
        }
    }
    if (pw->Type == OM_TYPE_TILE) {
        if (!mir) {
            GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
            Matrix_copy(&pw->Workm, &mat);
            dz = 0;
            dy = 0;
            dx = 0;
            if (room == 0x50503) {
                dx = 200;
                dy = 0;
                dz = 0;
            }
            if (dx || dy || dz) {
                mat.t[0] += dx;
                mat.t[1] += dy;
                mat.t[2] += dz;
            }
            Matrix_to_mtx(&mat, mtx);
            Gxm_mtx_set(mtx, m);
            if (idx & 0x20000000) {
                GXSetZMode(1, 3, 0);
                Gxm_strip_draw_hide1((GXM_TMD *)pw->pTmd, a, b, (idx >> 12) & 0xFFF);
                GXSetZMode(1, 1, 1);
            } else {
                Gxm_strip_draw_hide((GXM_TMD *)pw->pTmd, a, b);
            }
            GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
        }
    } else {
        if (!(pw->Be_flg & BE_ALWAYS_DRAW) && !Hit_ck_point4((VECTOR *)pw->Workm.t, G.Cccut)) {
            return 0;
        }
        t = (GXM_TMD *)pw->pTmd;
        p = (GXM_PARTS *)pw->pParts;
        pc = &Sys_conf;
        k = pw->nParts;
        rid = (room & 0xFFFF);
        zw = mode & 0x2000;
        for (; k > 0; k--) {
            if (p && (p->Flg & PBE_ACTIVE)) {
                if (!(p->Gxm_flg & 8)) {
                    if (semi) {
                        GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
                    } else {
                        D_put_tev_set(0, 0xE);
                        if (!(pc->Flg & 0x4000)) {
                            D_put_tev_set(1, 0xE);
                        }
                    }
                }
                Matrix_copy(&p->Workm, &mat);
                if (p->Flg & PBE_SCALE) {
                    sc.vx = p->Size[0];
                    sc.vy = p->Size[1];
                    sc.vz = p->Size[2];
                    ScaleMatrix(&mat, &sc);
                }
                sz = 0;
                sy = 0;
                sx = 0;
                if (!(G.System_flg & SYS_MERCENARIES)) {
                    if ((room == 0x50305 && no == 0) || (room == 0x20212 && no + 1 == 3)) {
                        sz = 0x1000;
                        sy = 0x1000;
                        sx = 0x1000;
                    } else if (room == 0xB0412 && no + 1 >= 3 && no + 1 <= 0xF) {
                        sx = 0;
                        sy = 0;
                        sz = 0x199;
                    } else if (rid == 0x50C && no == 0) {
                        sz = 0x26C;
                        sy = 0x26C;
                        sx = 0x26C;
                    }
                }
                if (sx || sy || sz) {
                    sv.vx = sx + 0x1000;
                    sv.vy = sy + 0x1000;
                    sv.vz = sz + 0x1000;
                    ScaleMatrix(&mat, &sv);
                }
                oz = 0;
                oy = 0;
                ox = 0;
                if (rid == 0x600 && no + 1 == 3) {
                    ox = 0;
                    oy = 150;
                    oz = -100;
                }
                if (ox || oy || oz) {
                    mat.t[0] += ox;
                    mat.t[1] += oy;
                    mat.t[2] += oz;
                }
                Matrix_to_mtx(&mat, mtx);
                if (p->Gxm_flg & BE2_BOMB) {
                    if (mir) {
                        GXSetCullMode(0);
                        Gxm_strip_draw_bomb(p->pTmd, p, a, b, m, (long)mtx);
                        GXSetCullMode(2);
                    }
                } else if (p->Gxm_flg & BE2_RIGID) {
                    Gxm_mtx_set(mtx, m);
                    Gxm_strip_draw(p, t, a, b, sflg);
                    if (!mir && !semi && zw) {
                        GXSetZMode(1, 1, 1);
                        Gxm_strip_draw(p, t, a, b, sflg);
                    }
                    if (!(p->Gxm_flg & 8)) {
                        if (semi) {
                            GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
                        } else {
                            D_put_tev_set(0, 0);
                            if (!(pc->Flg & 0x4000)) {
                                D_put_tev_set(1, 0xC);
                            }
                        }
                    }
                }
            }
            t++;
            p++;
        }
        pw->Be_flg &= ~BE_FRAME_MASK;
    }
    if (semi) {
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
        } else {
            GXSetNumTevStages(3);
            D_put_tev_set(1, 0xC);
        }
        switch (blend) {
        case 1:
        case 2:
        case 3:
            GXSetBlendMode(1, 4, 5, 0xF);
            break;
        }
    }
    if (!mir && (mode & 0xF000)) {
        GXSetCullMode(2);
        GXSetZMode(1, 1, 1);
    }
end:
    return 1;
}

static inline void Gxm_door_draw(DOOR_WORK *dw, long a, long b, MtxP m, ulong no, ulong z) {
    GXColor col;
    Mtx mtx;
    ulong semi;

    Col_scale(&col, dw->Poly_rgb);
    if (semi = dw->Attribute2 & 0x200) {
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(4, 0, 0, 4, 0);
        } else {
            GXSetNumTevStages(2);
            D_put_tev_set(1, 0xD);
        }
        GXSetBlendMode(1, 4, 1, 0xF);
        col.a = Gxm_alpha_tbl[1];
    } else {
        col.a = 0xFF;
    }
    GXSetChanMatColor(4, col);
    Light_data_set_raw(0xFF - no, 0);
    Light_gx_load(m, 0, 0, 0);
    Matrix_to_mtx(&dw->Workm, mtx);
    Gxm_mtx_set(mtx, m);
    if (z) {
        GXSetZMode(1, 7, 1);
    }
    Gxm_door_strip_draw((GXM_TMD *)dw->pTmd, a, b);
    if (z) {
        GXSetZMode(1, 3, 1);
    }
    if (semi) {
        if (Sys_conf.Flg & 0x4000) {
            GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
        } else {
            GXSetNumTevStages(3);
            D_put_tev_set(1, 0xC);
        }
        GXSetBlendMode(1, 4, 5, 0xF);
    }
}

long Gxm_file_draw(long a, long b, MtxP m) {
    ulong hm;
    ulong i1;
    ulong fl;
    ulong i;
    DOOR_WORK *dw2;
    ulong j;
    DOOR_WORK *dw1;
    DOOR_WORK *dw;
    ulong mask;

    if (!pDoor) {
        return 0;
    }
    GXInvalidateTexAll();
    dw = pDwork[0];
    mask = 0;
    for (i = 0; i < 10; i++) {
        if (dw->Be_flg) {
            fl = dw->Attribute2;
            if (fl & 0x200) {
                switch (fl & 0x30) {
                default:
                    mask |= (1 << i) | 0x8000 | (1 << (i + 0x10));
                    break;
                case 0x10:
                case 0x20:
                    mask |= (1 << i) | 0x8000;
                    break;
                }
            }
            if ((mask & 0x8000) && ((mask >> i) & 1)) {
                continue;
            }
            switch (fl & 0x30) {
            case 0x10:
            case 0x20:
                Gxm_door_draw(dw, a, b, m, i, 0);
                break;
            }
        }
        dw++;
    }
    hm = mask & 0x8000;
    dw1 = pDwork[0];
    for (i1 = 0; i1 < 10; i1++) {
        if (dw1->Be_flg) {
            if (hm && ((mask >> i1) & 1)) {
                continue;
            }
            switch (dw1->Attribute2 & 0x30) {
            case 0x10:
            case 0x20:
                break;
            default:
                Gxm_door_draw(dw1, a, b, m, i1, ((1U << (i1 + 0x10)) >> (i1 + 0x10)) & 1);
                Gxm_door_draw(dw1, a, b, m, i1, 0);
                break;
            }
        }
        dw1++;
    }
    if (hm) {
        for (j = 0, dw2 = pDwork[0]; j < 10; j++, dw2++) {
            if (dw2->Be_flg && ((mask >> j) & 1)) {
                Gxm_door_draw(dw2, a, b, m, j, (mask >> (j + 0x10)) & 1);
            }
        }
    }
    return 1;
}

long Gxm_sel_draw(long a, long b, MtxP m) {
  GAME_WORK *g = &G;
  GXM_MODEL *pw;
  long i;
  long n;
  GXM_PARTS *p;

  GXInvalidateTexAll();
  for (i = 3; i != 0; i--) {
    pw = (GXM_MODEL *)(g->pEm = *(struct ENEMY_WORK **)((uchar *)g + (3 - i) * 4 + 0x2664));
    Light_data_set(3 - i, 0);
    Light_gx_load(m, 0, 0, 0);
    if (!(pw->Flg & BE_NO_DRAW)) {
      n = pw->Parts_num;
      p = pw->pParts;
      do {
        if ((p->Flg & PBE_ACTIVE) && (p->Gxm_flg & BE2_DRAW)) {
          Gxm_parts_draw(pw, p, a, b, m, 0);
        }
        p++;
      } while (--n);
    }
  }
  return 1;
}

void Gxm_skin_draw(void *pEm0, void *p0, long a, long b, MtxP m, long c) {
  uchar *pd;
  char *pEm = pEm0;
  GXM_PARTS *p = p0;
  void *vtx;
  void *nrm;
  ulong ofs;
  GXM_TMD *t;

  pd = p->pData;
  t = p->pTmd;
  ofs = Get_le32(pd);
  Gxm_skin_set(pEm, p, pd + (ofs & 0xFFFF), 0);
  if (ofs >> 16) {
    Gxm_skin_avg(pEm, p, pd + (ofs >> 16), 0);
  }
  ofs = Get_le32(pd + 4);
  if (ofs) {
    Gxm_skin_blend(pEm, p, pd + ofs, 0);
  }
  vtx = t->pVtx;
  nrm = t->pNrm;
  t->pVtx = Gxm_skin_vtx;
  t->pNrm = Gxm_skin_nrm;
  Gxm_view_mtx_set(m);
  Gxm_strip_draw_color(p, t, a, b, c);
  t->pVtx = vtx;
  t->pNrm = nrm;
}

long Gxm_mtx_set(MtxP a, MtxP b) {
  Mtx m;
  Mtx inv;
  PSMTXConcat(b, a, m);
  GXLoadPosMtxImm(m, 0);
  Mtx_trans_clr(m);
  PSMTXInverse(m, inv);
  PSMTXTranspose(inv, m);
  GXLoadNrmMtxImm(m, 0);
  return 1;
}

long Gxm_view_mtx_set(MtxP a) {
  Mtx m;
  Mtx inv;
  GXLoadPosMtxImm(a, 0);
  Mtx_copy(a, m);
  Mtx_trans_clr(m);
  PSMTXInverse(m, inv);
  PSMTXTranspose(inv, m);
  GXLoadNrmMtxImm(m, 0);
  return 1;
}

long Gxm_strip_draw(void *p0, GXM_TMD *t, long a, long b, long c) {
  GXM_PARTS *p = p0;
  GXInvalidateVtxCache();
  GXSetArray(9, t->pVtx, 8);
  GXSetArray(10, t->pNrm, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  if (p->Gxm_flg & BE2_COLOR_CH) {
    Color_ch_set(p->Color1, p->Color2);
  }
  Gxm_tri_draw(p, t, a, b, c);
  Gxm_quad_draw(p, t, a, b, c);
  return 1;
}

long Gxm_strip_draw_color(void *p0, GXM_TMD *t, long a, long b, long c) {
  GXM_PARTS *p = p0;
  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(10, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  if (p->Gxm_flg & BE2_COLOR_CH) {
    Color_ch_set(p->Color1, p->Color2);
  }
  DCFlushRange(Gxm_skin_vtx, 0x3C0);
  DCFlushRange(Gxm_skin_nrm, 0x3C0);
  Gxm_tri_draw_color(p, t, a, b, c);
  Gxm_quad_draw_color(p, t, a, b, c);
  return 1;
}

long Gxm_door_strip_draw(GXM_TMD *t, long a, long b) {
  GXInvalidateVtxCache();
  GXSetArray(9, t->pVtx, 8);
  GXSetArray(10, t->pNrm, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  Gxm_door_tri_draw(t, a, b);
  Gxm_door_quad_draw(t, a, b);
  return 1;
}

long Gxm_strip_draw_bomb(GXM_TMD *t, GXM_PARTS *p, long a, long b, MtxP m, long c) {
  ushort n;

  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
  Gxm_view_mtx_set(m);
  n = p->Cnt0;
  Gxm_bomb_ofs[0] = Bomb_tbl[n >> 15][n & 0x7FFF];
  RotMatrix(&Gxm_bomb_rot, &Gxm_bomb_mtx);
  if (!(Sys_work.Chara & 0x10000)) {
    Gxm_bomb_rot.vy += 0x80;
    Gxm_bomb_rot.vx += 0x80;
  }
  Gxm_tri_draw_bomb(t, a, b, (MtxP)c);
  Gxm_quad_draw_bomb(t, a, b, (MtxP)c);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  return 1;
}

long Gxm_strip_draw_hide(GXM_TMD *t, long a, long b) {
  GXInvalidateVtxCache();
  GXSetArray(9, t->pVtx, 8);
  GXSetArray(10, t->pNrm, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  Gxm_quad_draw_hide(t, a, b);
  return 1;
}

long Gxm_strip_draw_hide1(GXM_TMD *t, long a, long b, long c) {
  GXInvalidateVtxCache();
  GXSetArray(9, t->pVtx, 8);
  GXSetArray(10, t->pNrm, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  Gxm_quad_draw_hide1(t, a, b, c);
  return 1;
}

long Gxm_tri_draw(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c) {
  extern void GXBegin();
  VECTOR vec;
  ushort hi;
  uchar c1;
  uchar c2;
  GXColor col;
  GXM_TRI *v2;
  long fix;
  ushort no;
  GXM_TRI *v3;
  ulong j;
  long page;
  long w1;
  long w0;
  long mode;
  GXM_TRI *v;
  ushort s0;
  SVECTOR *pNrm;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ulong i;
  uchar c0;
  ulong k;
  SVECTOR *pN0;
  SVECTOR *pN1;
  SVECTOR *pVtx;
  float f;
  SVECTOR *pN2;

  v = t->pTri;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  if (!(c & 0x800)) {
    fix = c & 0x200;
    page = (c >> 4) & 0x1F;
    w1 = c & 0x2000;
    w0 = c & 0x1000;
    mode = c & 0xF;
    for (i = 0; i < t->Tri_num; i++, v++) {
      if (fix) {
        no = page;
      } else {
        no = v->Tpage & 0x1F;
      }
      hi = (v->Tpage >> 7) & 1;
      if (w1) {
        s0 = (v->u0 + 1) << 7;
        t0 = (v->v0 + 1) << 7;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 + 1) << 7;
        s2 = (v->u2 + 1) << 7;
        t2 = (v->v2 + 1) << 7;
      } else if (w0) {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 + 1) << 7;
      } else {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 << 15) / 255U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 << 15) / 255U;
      }
      Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], v->Clut, 0, b);
      pVtx = t->pVtx;
      switch (mode) {
      case 1:
        if (pVtx[v->n0].vy <= -185 || pVtx[v->n1].vy <= -185 || pVtx[v->n2].vy <= -185) {
          col.a = 0xFF;
        } else {
          col.a = 0xA0;
        }
        GXSetChanMatColor(2, col);
        break;
      case 2:
        col.a = 0xE0;
        GXSetChanMatColor(2, col);
        break;
      case 3:
        if (pVtx[v->n0].vy == 0 && pVtx[v->n1].vy == 0 && pVtx[v->n2].vy == 0) {
          col.a = 0x80;
        } else {
          col.a = 0xFF;
        }
        GXSetChanMatColor(2, col);
        break;
      }
      GXBegin(0x90, a, 3);
      GXWGFifo.u16 = v->n0;
      GXWGFifo.u16 = v->n0;
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v->n1;
      GXWGFifo.u16 = v->n1;
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v->n2;
      GXWGFifo.u16 = v->n2;
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
    return 1;
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    k = Coat_mtx[3];
    if (k > 2) {
      k = 2;
    }
    no = Coat_quad_tbl[k].Tpage & 0x1F;
    hi = (Coat_quad_tbl[k].Tpage >> 7) & 1;
    s0 = (Coat_quad_tbl[k].u0 << 15) / 255U;
    t0 = (Coat_quad_tbl[k].v0 << 15) / 255U;
    s1 = (Coat_quad_tbl[k].u1 << 15) / 255U;
    t1 = (Coat_quad_tbl[k].v1 << 15) / 255U;
    s2 = (Coat_quad_tbl[k].u2 << 15) / 255U;
    t2 = (Coat_quad_tbl[k].v2 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], Coat_quad_tbl[k].Clut, 0, b);
    if (k == 0) {
      GXSetBlendMode(1, 4, 1, 0xF);
    } else {
      GXSetBlendMode(3, 1, 1, 0xF);
    }
    GXSetZMode(1, 3, 1);
  }
  if (p->Gxm_flg & BE2_COAT_FLAT) {
    v2 = t->pTri;
    Gxm_vtx_col[0] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[1] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[2] = *(ulong *)&Coat_mtx[4];
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[0])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[1])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[1])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[2])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[2])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].b = f;
    for (j = 0; j < t->Tri_num; j++, v2++) {
      GXBegin(0x90, a, 3);
      GXWGFifo.u16 = v2->n0;
      GXWGFifo.u16 = v2->n0;
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v2->n1;
      GXWGFifo.u16 = v2->n1;
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v2->n2;
      GXWGFifo.u16 = v2->n2;
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & BE2_COAT_LIT) {
    v3 = t->pTri;
    pN2 = &pNrm[v3->n2];
    pN1 = &pNrm[v3->n1];
    pN0 = &pNrm[v3->n0];
    SetLightMatrix((MATRIX *)Coat_mtx);
    LocalLight(pN0, &vec);
    c0 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[0])->r = c0;
    ((GXColor *)Gxm_vtx_col)[0].g = c0;
    ((GXColor *)Gxm_vtx_col)[0].b = c0;
    LocalLight(pN1, &vec);
    c1 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[1])->r = c1;
    ((GXColor *)Gxm_vtx_col)[1].g = c1;
    ((GXColor *)Gxm_vtx_col)[1].b = c1;
    LocalLight(pN2, &vec);
    c2 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[2])->r = c2;
    ((GXColor *)Gxm_vtx_col)[2].g = c2;
    ((GXColor *)Gxm_vtx_col)[2].b = c2;
    ((GXColor *)Gxm_vtx_col)[0].a = c0;
    ((GXColor *)Gxm_vtx_col)[1].a = c1;
    ((GXColor *)Gxm_vtx_col)[2].a = c2;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[0])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[1])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[1])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[2])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[2])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].b = f;
    for (j = 0; j < t->Tri_num; j++, v3++) {
      GXBegin(0x90, a, 3);
      GXWGFifo.u16 = v3->n0;
      GXWGFifo.u16 = v3->n0;
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v3->n1;
      GXWGFifo.u16 = v3->n1;
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v3->n2;
      GXWGFifo.u16 = v3->n2;
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    GXSetBlendMode(1, 4, 5, 0xF);
    GXSetZMode(1, 1, 1);
  }
  return 1;
}

long Gxm_quad_draw(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c) {
  extern void GXBegin();
  ushort hi;
  GXColor col;
  GXM_QUAD *v2;
  long fix;
  ushort no;
  GXM_QUAD *v3;
  ulong j;
  long page;
  long w1;
  long w0;
  long mode;
  GXM_QUAD *v;
  ushort s0;
  SVECTOR *pNrm;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ushort s3;
  ushort t3;
  ulong i;
  ulong k;
  SVECTOR *pVtx;
  float f;

  v = t->pQuad;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  if (!(c & 0x800)) {
    fix = c & 0x200;
    page = (c >> 4) & 0x1F;
    w1 = c & 0x2000;
    w0 = c & 0x1000;
    mode = c & 0xF;
    for (i = 0; i < t->Quad_num; i++, v++) {
      if (fix) {
        no = page;
      } else {
        no = v->Tpage & 0x1F;
      }
      hi = (v->Tpage >> 7) & 1;
      if (w1) {
        s0 = (v->u0 + 1) << 7;
        t0 = (v->v0 + 1) << 7;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 + 1) << 7;
        s2 = (v->u2 + 1) << 7;
        t2 = (v->v2 + 1) << 7;
        s3 = (v->u3 + 1) << 7;
        t3 = (v->v3 + 1) << 7;
      } else if (w0) {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = ((v->u1 + 1) << 15) / 256U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = ((v->v2 + 1) << 15) / 256U;
        s3 = ((v->u3 + 1) << 15) / 256U;
        t3 = ((v->v3 + 1) << 15) / 256U;
      } else {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 << 15) / 255U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 << 15) / 255U;
        s3 = (v->u3 << 15) / 255U;
        t3 = (v->v3 << 15) / 255U;
      }
      Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], v->Clut, 0, b);
      pVtx = t->pVtx;
      switch (mode) {
      case 1:
        if (pVtx[v->n0].vy <= -185 || pVtx[v->n1].vy <= -185 || pVtx[v->n2].vy <= -185 ||
            pVtx[v->n3].vy <= -185) {
          col.a = 0xFF;
        } else {
          col.a = 0xA0;
        }
        GXSetChanMatColor(2, col);
        break;
      case 2:
        col.a = 0xE0;
        GXSetChanMatColor(2, col);
        break;
      case 3:
        if (pVtx[v->n0].vy == 0 && pVtx[v->n1].vy == 0 && pVtx[v->n2].vy == 0 && pVtx[v->n3].vy == 0) {
          col.a = 0x80;
        } else {
          col.a = 0xFF;
        }
        GXSetChanMatColor(2, col);
        break;
      }
      GXBegin(0x80, a, 4);
      GXWGFifo.u16 = v->n0;
      GXWGFifo.u16 = v->n0;
      GXWGFifo.u32 = Gxm_vtx_col[4];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v->n1;
      GXWGFifo.u16 = v->n1;
      GXWGFifo.u32 = Gxm_vtx_col[5];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v->n3;
      GXWGFifo.u16 = v->n3;
      GXWGFifo.u32 = Gxm_vtx_col[7];
      GXWGFifo.u16 = s3;
      GXWGFifo.u16 = t3;
      GXWGFifo.u16 = v->n2;
      GXWGFifo.u16 = v->n2;
      GXWGFifo.u32 = Gxm_vtx_col[6];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
    return 1;
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    k = Coat_mtx[3];
    if (k > 2) {
      k = 2;
    }
    no = Coat_quad_tbl[k].Tpage & 0x1F;
    hi = (Coat_quad_tbl[k].Tpage >> 7) & 1;
    s0 = (Coat_quad_tbl[k].u0 << 15) / 255U;
    t0 = (Coat_quad_tbl[k].v0 << 15) / 255U;
    s1 = (Coat_quad_tbl[k].u1 << 15) / 255U;
    t1 = (Coat_quad_tbl[k].v1 << 15) / 255U;
    s2 = (Coat_quad_tbl[k].u2 << 15) / 255U;
    t2 = (Coat_quad_tbl[k].v2 << 15) / 255U;
    s3 = (Coat_quad_tbl[k].u3 << 15) / 255U;
    t3 = (Coat_quad_tbl[k].v3 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)],
                Coat_quad_tbl[k].Clut, 0, b);
    if (k == 0) {
      GXSetBlendMode(1, 4, 1, 0xF);
    } else {
      GXSetBlendMode(3, 1, 1, 0xF);
    }
    GXSetZMode(1, 3, 1);
  }
  if (p->Gxm_flg & BE2_COAT_FLAT) {
    v2 = t->pQuad;
    Gxm_vtx_col[4] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[5] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[6] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[7] = *(ulong *)&Coat_mtx[4];
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[4])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[4])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[5])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[5])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[6])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[6])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[7])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[7])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].b = f;
    for (j = 0; j < t->Quad_num; j++, v2++) {
      GXBegin(0x80, a, 4);
      GXWGFifo.u16 = v2->n0;
      GXWGFifo.u16 = v2->n0;
      GXWGFifo.u32 = Gxm_vtx_col[4];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v2->n1;
      GXWGFifo.u16 = v2->n1;
      GXWGFifo.u32 = Gxm_vtx_col[5];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v2->n3;
      GXWGFifo.u16 = v2->n3;
      GXWGFifo.u32 = Gxm_vtx_col[7];
      GXWGFifo.u16 = s3;
      GXWGFifo.u16 = t3;
      GXWGFifo.u16 = v2->n2;
      GXWGFifo.u16 = v2->n2;
      GXWGFifo.u32 = Gxm_vtx_col[6];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & BE2_COAT_LIT) {
    v3 = t->pQuad;
    Coat_quad_light(&pNrm[v3->n0], &pNrm[v3->n1], &pNrm[v3->n2], &pNrm[v3->n3], k);
    for (j = 0; j < t->Quad_num; j++, v3++) {
      GXBegin(0x80, a, 4);
      GXWGFifo.u16 = v3->n0;
      GXWGFifo.u16 = v3->n0;
      GXWGFifo.u32 = Gxm_vtx_col[4];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXWGFifo.u16 = v3->n1;
      GXWGFifo.u16 = v3->n1;
      GXWGFifo.u32 = Gxm_vtx_col[5];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXWGFifo.u16 = v3->n3;
      GXWGFifo.u16 = v3->n3;
      GXWGFifo.u32 = Gxm_vtx_col[7];
      GXWGFifo.u16 = s3;
      GXWGFifo.u16 = t3;
      GXWGFifo.u16 = v3->n2;
      GXWGFifo.u16 = v3->n2;
      GXWGFifo.u32 = Gxm_vtx_col[6];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    GXSetBlendMode(1, 4, 5, 0xF);
    GXSetZMode(1, 1, 1);
  }
  return 1;
}

long Gxm_door_tri_draw(GXM_TMD *t, long a, long b) {
  extern void GXBegin();
  GXM_TRI *v;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ulong i;

  v = t->pTri;
  if (v == 0) {
    return 0;
  }
  for (i = 0; i < t->Tri_num; i++, v++) {
    s0 = (v->u0 << 15) / 255U;
    t0 = (v->v0 << 15) / 255U;
    s1 = (v->u1 << 15) / 255U;
    t1 = (v->v1 << 15) / 255U;
    s2 = (v->u2 << 15) / 255U;
    t2 = (v->v2 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + ((v->Tpage >> 2) & 0x20)], v->Clut, 0, b);
    GXBegin(0x90, a, 3);
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u32 = Gxm_vtx_col[0];
    GXWGFifo.u16 = s0;
    GXWGFifo.u16 = t0;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u32 = Gxm_vtx_col[1];
    GXWGFifo.u16 = s1;
    GXWGFifo.u16 = t1;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u32 = Gxm_vtx_col[2];
    GXWGFifo.u16 = s2;
    GXWGFifo.u16 = t2;
  }
  return 1;
}

long Gxm_door_quad_draw(GXM_TMD *t, long a, long b) {
  extern void GXBegin();
  GXM_QUAD *v;
  ushort s0;
  ulong i;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ushort s3;
  ushort t3;

  v = t->pQuad;
  if (v == 0) {
    return 0;
  }
  for (i = 0; i < t->Quad_num; i++, v++) {
    s0 = (v->u0 << 15) / 255U;
    t0 = (v->v0 << 15) / 255U;
    s1 = (v->u1 << 15) / 255U;
    t1 = (v->v1 << 15) / 255U;
    s2 = (v->u2 << 15) / 255U;
    t2 = (v->v2 << 15) / 255U;
    s3 = (v->u3 << 15) / 255U;
    t3 = (v->v3 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + (((v->Tpage >> 7) & 1) << 5)], v->Clut, 0, b);
    GXBegin(0x80, a, 4);
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u32 = Gxm_vtx_col[4];
    GXWGFifo.u16 = s0;
    GXWGFifo.u16 = t0;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u32 = Gxm_vtx_col[5];
    GXWGFifo.u16 = s1;
    GXWGFifo.u16 = t1;
    GXWGFifo.u16 = v->n3;
    GXWGFifo.u16 = v->n3;
    GXWGFifo.u32 = Gxm_vtx_col[7];
    GXWGFifo.u16 = s3;
    GXWGFifo.u16 = t3;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u32 = Gxm_vtx_col[6];
    GXWGFifo.u16 = s2;
    GXWGFifo.u16 = t2;
  }
  return 1;
}

long Gxm_tri_draw_color(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c) {
  extern void GXBegin();
  long fix;
  long page;
  long w1;
  long w0;
  SVECTOR *pVtx;
  SVECTOR *pNrm;
  GXM_TRI *v;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ulong i;
  ushort hi;
  GXM_TRI *v2;
  float f;
  uchar c1;
  SVECTOR *pN1;
  SVECTOR *pN0;
  VECTOR vec;
  ulong k;
  ulong j;
  uchar c0;
  ushort no;
  uchar c2;
  SVECTOR *pN2;
  GXM_TRI *v3;

  v = t->pTri;
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  if (!(c & 0x800)) {
    fix = c & 0x200;
    page = (c >> 4) & 0x1F;
    w1 = c & 0x2000;
    w0 = c & 0x1000;
    for (i = 0; i < t->Tri_num; i++, v++) {
      if (fix) {
        no = page;
      } else {
        no = v->Tpage & 0x1F;
      }
      hi = (v->Tpage >> 7) & 1;
      if (w1) {
        s0 = (v->u0 + 1) << 7;
        t0 = (v->v0 + 1) << 7;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 + 1) << 7;
        s2 = (v->u2 + 1) << 7;
        t2 = (v->v2 + 1) << 7;
      } else if (w0) {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 + 1) << 7;
      } else {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 << 15) / 255U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 << 15) / 255U;
      }
      Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], v->Clut, 0, b);
      GXBegin(0x90, a, 3);
      GXPosition3s16(pVtx[v->n0].vx, pVtx[v->n0].vy, pVtx[v->n0].vz);
      GXNormal3s16(pNrm[v->n0].vx, pNrm[v->n0].vy, pNrm[v->n0].vz);
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXPosition3s16(pVtx[v->n1].vx, pVtx[v->n1].vy, pVtx[v->n1].vz);
      GXNormal3s16(pNrm[v->n1].vx, pNrm[v->n1].vy, pNrm[v->n1].vz);
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXPosition3s16(pVtx[v->n2].vx, pVtx[v->n2].vy, pVtx[v->n2].vz);
      GXNormal3s16(pNrm[v->n2].vx, pNrm[v->n2].vy, pNrm[v->n2].vz);
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
    return 1;
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    k = Coat_mtx[3];
    if (k > 2) {
      k = 2;
    }
    no = Coat_quad_tbl[k].Tpage & 0x1F;
    hi = (Coat_quad_tbl[k].Tpage >> 7) & 1;
    s0 = (Coat_quad_tbl[k].u0 << 15) / 255U;
    t0 = (Coat_quad_tbl[k].v0 << 15) / 255U;
    s1 = (Coat_quad_tbl[k].u1 << 15) / 255U;
    t1 = (Coat_quad_tbl[k].v1 << 15) / 255U;
    s2 = (Coat_quad_tbl[k].u2 << 15) / 255U;
    t2 = (Coat_quad_tbl[k].v2 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], Coat_quad_tbl[k].Clut, 0, b);
    if (k == 0) {
      GXSetBlendMode(1, 4, 1, 0xF);
    } else {
      GXSetBlendMode(3, 1, 1, 0xF);
    }
    GXSetZMode(1, 3, 1);
  }
  if (p->Gxm_flg & BE2_COAT_FLAT) {
    v2 = t->pTri;
    Gxm_vtx_col[0] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[1] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[2] = *(ulong *)&Coat_mtx[4];
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[0])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[1])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[1])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[2])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[2])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].b = f;
    for (j = 0; j < t->Tri_num; j++, v2++) {
      GXBegin(0x90, a, 3);
      GXPosition3s16(pVtx[v2->n0].vx, pVtx[v2->n0].vy, pVtx[v2->n0].vz);
      GXNormal3s16(pNrm[v2->n0].vx, pNrm[v2->n0].vy, pNrm[v2->n0].vz);
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXPosition3s16(pVtx[v2->n1].vx, pVtx[v2->n1].vy, pVtx[v2->n1].vz);
      GXNormal3s16(pNrm[v2->n1].vx, pNrm[v2->n1].vy, pNrm[v2->n1].vz);
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXPosition3s16(pVtx[v2->n2].vx, pVtx[v2->n2].vy, pVtx[v2->n2].vz);
      GXNormal3s16(pNrm[v2->n2].vx, pNrm[v2->n2].vy, pNrm[v2->n2].vz);
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & BE2_COAT_LIT) {
    v3 = t->pTri;
    pN2 = &pNrm[v3->n2];
    pN1 = &pNrm[v3->n1];
    pN0 = &pNrm[v3->n0];
    SetLightMatrix((MATRIX *)Coat_mtx);
    LocalLight(pN0, &vec);
    c0 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[0])->r = c0;
    ((GXColor *)Gxm_vtx_col)[0].g = c0;
    ((GXColor *)Gxm_vtx_col)[0].b = c0;
    LocalLight(pN1, &vec);
    c1 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[1])->r = c1;
    ((GXColor *)Gxm_vtx_col)[1].g = c1;
    ((GXColor *)Gxm_vtx_col)[1].b = c1;
    LocalLight(pN2, &vec);
    c2 = __abs(vec.vx) >> 4;
    ((GXColor *)&Gxm_vtx_col[2])->r = c2;
    ((GXColor *)Gxm_vtx_col)[2].g = c2;
    ((GXColor *)Gxm_vtx_col)[2].b = c2;
    ((GXColor *)Gxm_vtx_col)[0].a = c0;
    ((GXColor *)Gxm_vtx_col)[1].a = c1;
    ((GXColor *)Gxm_vtx_col)[2].a = c2;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[0])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[0].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[0].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[1])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[1])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[1].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[1].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[2])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[2])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[2].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[2].b = f;
    for (j = 0; j < t->Tri_num; j++, v3++) {
      GXBegin(0x90, a, 3);
      GXPosition3s16(pVtx[v3->n0].vx, pVtx[v3->n0].vy, pVtx[v3->n0].vz);
      GXNormal3s16(pNrm[v3->n0].vx, pNrm[v3->n0].vy, pNrm[v3->n0].vz);
      GXWGFifo.u32 = Gxm_vtx_col[0];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXPosition3s16(pVtx[v3->n1].vx, pVtx[v3->n1].vy, pVtx[v3->n1].vz);
      GXNormal3s16(pNrm[v3->n1].vx, pNrm[v3->n1].vy, pNrm[v3->n1].vz);
      GXWGFifo.u32 = Gxm_vtx_col[1];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXPosition3s16(pVtx[v3->n2].vx, pVtx[v3->n2].vy, pVtx[v3->n2].vz);
      GXNormal3s16(pNrm[v3->n2].vx, pNrm[v3->n2].vy, pNrm[v3->n2].vz);
      GXWGFifo.u32 = Gxm_vtx_col[2];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    GXSetBlendMode(1, 4, 5, 0xF);
    GXSetZMode(1, 1, 1);
  }
  return 1;
}

static inline void Gxm_fifo3s16(ulong fifo, short x, short y, short z) {
  ((volatile PPCWGPipe *)(fifo - 0x8000))->s16 = x;
  ((volatile PPCWGPipe *)(fifo - 0x8000))->s16 = y;
  ((volatile PPCWGPipe *)(fifo - 0x8000))->s16 = z;
}

#pragma push
#pragma opt_lifetimes off
#pragma opt_dead_assignments off
#pragma opt_propagation off
long Gxm_quad_draw_color(GXM_PARTS *p, GXM_TMD *t, long a, long b, long c) {
  extern void GXBegin();
  GXM_QUAD *v2;
  SVECTOR *pVtx;
  SVECTOR *pNrm;
  float f;
  GXM_QUAD *v;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  long fix;
  long page;
  ushort hi;
  ushort s2;
  ulong k;
  ushort t2;
  ushort s3;
  ushort t3;
  long w1;
  GXM_QUAD *v3;
  ulong k2;
  ushort no;
  ulong j;
  long w0;
  ulong i;

  v = t->pQuad;
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  if (!(c & 0x800)) {
    fix = c & 0x200;
    page = (c >> 4) & 0x1F;
    w1 = c & 0x2000;
    w0 = c & 0x1000;
    for (i = 0; i < t->Quad_num; i++, v++) {
      if (fix) {
        no = page;
      } else {
        no = v->Tpage & 0x1F;
      }
      hi = (v->Tpage >> 7) & 1;
      if (w1) {
        s0 = (v->u0 + 1) << 7;
        t0 = (v->v0 + 1) << 7;
        s1 = (v->u1 + 1) << 7;
        t1 = (v->v1 + 1) << 7;
        s2 = (v->u2 + 1) << 7;
        t2 = (v->v2 + 1) << 7;
        s3 = (v->u3 + 1) << 7;
        t3 = (v->v3 + 1) << 7;
      } else if (w0) {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = ((v->u1 + 1) << 15) / 256U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = ((v->v2 + 1) << 15) / 256U;
        s3 = ((v->u3 + 1) << 15) / 256U;
        t3 = ((v->v3 + 1) << 15) / 256U;
      } else {
        s0 = (v->u0 << 15) / 255U;
        t0 = (v->v0 << 15) / 255U;
        s1 = (v->u1 << 15) / 255U;
        t1 = (v->v1 << 15) / 255U;
        s2 = (v->u2 << 15) / 255U;
        t2 = (v->v2 << 15) / 255U;
        s3 = (v->u3 << 15) / 255U;
        t3 = (v->v3 << 15) / 255U;
      }
      Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)], v->Clut, 0, b);
      GXBegin(0x80, a, 4);
      GXPosition3s16(pVtx[v->n0].vx, pVtx[v->n0].vy, pVtx[v->n0].vz);
      GXNormal3s16(pNrm[v->n0].vx, pNrm[v->n0].vy, pNrm[v->n0].vz);
      GXWGFifo.u32 = Gxm_vtx_col[4];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXPosition3s16(pVtx[v->n1].vx, pVtx[v->n1].vy, pVtx[v->n1].vz);
      GXNormal3s16(pNrm[v->n1].vx, pNrm[v->n1].vy, pNrm[v->n1].vz);
      GXWGFifo.u32 = Gxm_vtx_col[5];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXPosition3s16(pVtx[v->n3].vx, pVtx[v->n3].vy, pVtx[v->n3].vz);
      GXNormal3s16(pNrm[v->n3].vx, pNrm[v->n3].vy, pNrm[v->n3].vz);
      GXWGFifo.u32 = Gxm_vtx_col[7];
      GXWGFifo.u16 = s3;
      GXWGFifo.u16 = t3;
      GXPosition3s16(pVtx[v->n2].vx, pVtx[v->n2].vy, pVtx[v->n2].vz);
      GXNormal3s16(pNrm[v->n2].vx, pNrm[v->n2].vy, pNrm[v->n2].vz);
      GXWGFifo.u32 = Gxm_vtx_col[6];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
    return 1;
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    k = Coat_mtx[3];
    if (k > 2) {
      k = 2;
    }
    no = Coat_quad_tbl[k].Tpage & 0x1F;
    s0 = (Coat_quad_tbl[k].u0 << 15) / 255U;
    t0 = (Coat_quad_tbl[k].v0 << 15) / 255U;
    s1 = (Coat_quad_tbl[k].u1 << 15) / 255U;
    t1 = (Coat_quad_tbl[k].v1 << 15) / 255U;
    s2 = (Coat_quad_tbl[k].u2 << 15) / 255U;
    t2 = (Coat_quad_tbl[k].v2 << 15) / 255U;
    s3 = (Coat_quad_tbl[k].u3 << 15) / 255U;
    t3 = (Coat_quad_tbl[k].v3 << 15) / 255U;
    hi = (Coat_quad_tbl[k].Tpage >> 7) & 1;
    Gxt_tex_set(Gxt_page_tbl[no + (hi << 5)],
                Coat_quad_tbl[k].Clut, 0, b);
    if (k == 0) {
      GXSetBlendMode(1, 4, 1, 0xF);
    } else {
      GXSetBlendMode(3, 1, 1, 0xF);
    }
    GXSetZMode(1, 3, 1);
  }
  if (p->Gxm_flg & BE2_COAT_FLAT) {
    v2 = t->pQuad;
    Gxm_vtx_col[4] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[5] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[6] = *(ulong *)&Coat_mtx[4];
    Gxm_vtx_col[7] = *(ulong *)&Coat_mtx[4];
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[4])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[4])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[4].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[4].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[5])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[5])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[5].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[5].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[6])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[6])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[6].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[6].b = f;
    f = 1.5f * ((GXColor *)&Gxm_vtx_col[7])->r;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)&Gxm_vtx_col[7])->r = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].g;
    if (f > 255.0f) {
      f = 255.0f;
    }
    ((GXColor *)Gxm_vtx_col)[7].g = f;
    f = 1.5f * ((GXColor *)Gxm_vtx_col)[7].b;
    if (f > 255.0f) {
      f = 255.0f;
    }
    j = (uchar)f;
    ((GXColor *)Gxm_vtx_col)[7].b = j;
    b = ~j;
    for (j = 0, b = 0xCC010000; j < t->Quad_num; j++, v2++) {
      GXBegin(0x80, a, 4);
      Gxm_fifo3s16(b, pVtx[v2->n0].vx, pVtx[v2->n0].vy, pVtx[v2->n0].vz);
      Gxm_fifo3s16(b, pNrm[v2->n0].vx, pNrm[v2->n0].vy, pNrm[v2->n0].vz);
      ((volatile PPCWGPipe *)(b - 0x8000))->u32 = Gxm_vtx_col[4];
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = s0;
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = t0;
      Gxm_fifo3s16(b, pVtx[v2->n1].vx, pVtx[v2->n1].vy, pVtx[v2->n1].vz);
      Gxm_fifo3s16(b, pNrm[v2->n1].vx, pNrm[v2->n1].vy, pNrm[v2->n1].vz);
      ((volatile PPCWGPipe *)(b - 0x8000))->u32 = Gxm_vtx_col[5];
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = s1;
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = t1;
      Gxm_fifo3s16(b, pVtx[v2->n3].vx, pVtx[v2->n3].vy, pVtx[v2->n3].vz);
      Gxm_fifo3s16(b, pNrm[v2->n3].vx, pNrm[v2->n3].vy, pNrm[v2->n3].vz);
      ((volatile PPCWGPipe *)(b - 0x8000))->u32 = Gxm_vtx_col[7];
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = s3;
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = t3;
      Gxm_fifo3s16(b, pVtx[v2->n2].vx, pVtx[v2->n2].vy, pVtx[v2->n2].vz);
      Gxm_fifo3s16(b, pNrm[v2->n2].vx, pNrm[v2->n2].vy, pNrm[v2->n2].vz);
      ((volatile PPCWGPipe *)(b - 0x8000))->u32 = Gxm_vtx_col[6];
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = s2;
      ((volatile PPCWGPipe *)(b - 0x8000))->u16 = t2;
    }
  }
  if (p->Gxm_flg & BE2_COAT_LIT) {
    v3 = t->pQuad;
    Coat_quad_light(&pNrm[v3->n0], &pNrm[v3->n1], &pNrm[v3->n2], &pNrm[v3->n3], k);
    for (k2 = 0; k2 < t->Quad_num; k2++, v3++) {
      GXBegin(0x80, a, 4);
      GXPosition3s16(pVtx[v3->n0].vx, pVtx[v3->n0].vy, pVtx[v3->n0].vz);
      GXNormal3s16(pNrm[v3->n0].vx, pNrm[v3->n0].vy, pNrm[v3->n0].vz);
      GXWGFifo.u32 = Gxm_vtx_col[4];
      GXWGFifo.u16 = s0;
      GXWGFifo.u16 = t0;
      GXPosition3s16(pVtx[v3->n1].vx, pVtx[v3->n1].vy, pVtx[v3->n1].vz);
      GXNormal3s16(pNrm[v3->n1].vx, pNrm[v3->n1].vy, pNrm[v3->n1].vz);
      GXWGFifo.u32 = Gxm_vtx_col[5];
      GXWGFifo.u16 = s1;
      GXWGFifo.u16 = t1;
      GXPosition3s16(pVtx[v3->n3].vx, pVtx[v3->n3].vy, pVtx[v3->n3].vz);
      GXNormal3s16(pNrm[v3->n3].vx, pNrm[v3->n3].vy, pNrm[v3->n3].vz);
      GXWGFifo.u32 = Gxm_vtx_col[7];
      GXWGFifo.u16 = s3;
      GXWGFifo.u16 = t3;
      GXPosition3s16(pVtx[v3->n2].vx, pVtx[v3->n2].vy, pVtx[v3->n2].vz);
      GXNormal3s16(pNrm[v3->n2].vx, pNrm[v3->n2].vy, pNrm[v3->n2].vz);
      GXWGFifo.u32 = Gxm_vtx_col[6];
      GXWGFifo.u16 = s2;
      GXWGFifo.u16 = t2;
    }
  }
  if (p->Gxm_flg & (BE2_COAT_LIT | BE2_COAT_FLAT)) {
    GXSetBlendMode(1, 4, 5, 0xF);
    GXSetZMode(1, 1, 1);
  }
  return 1;
}
#pragma pop

long Gxm_tri_draw_bomb(GXM_TMD *t, long a, long b, MtxP m) {
  extern void GXBegin();
  Mtx m2;
  Vec p0;
  Vec p1;
  Vec p2;
  Vec nrm;
  float c[3];
  SVECTOR *pVtx;
  GXM_TRI *v;
  SVECTOR *pNrm;
  SVECTOR *n;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  short k;
  ulong i;

  v = t->pTri;
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  for (i = 0; i < t->Tri_num; v++, i++) {
    s0 = (v->u0 << 15) / 255U;
    t0 = (v->v0 << 15) / 255U;
    s1 = (v->u1 << 15) / 255U;
    t1 = (v->v1 << 15) / 255U;
    s2 = (v->u2 << 15) / 255U;
    t2 = (v->v2 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + (((v->Tpage >> 7) & 1) << 5)], v->Clut, 0, b);
    k = Gxm_bomb_ofs[0];
    n = &pNrm[v->n0];
    Vec_set(&nrm, k * (n->vx >> 10), k * (n->vy >> 10), k * (n->vz >> 10));
    PSMTXMultVecSR(m, &nrm, &nrm);
    Vec_set(&p0, pVtx[v->n0].vx, pVtx[v->n0].vy, pVtx[v->n0].vz);
    Vec_set(&p1, pVtx[v->n1].vx, pVtx[v->n1].vy, pVtx[v->n1].vz);
    Vec_set(&p2, pVtx[v->n2].vx, pVtx[v->n2].vy, pVtx[v->n2].vz);
    Vec_set((Vec *)c, (pVtx[v->n0].vx + pVtx[v->n1].vx + pVtx[v->n2].vx) / 3,
            (pVtx[v->n0].vy + pVtx[v->n1].vy + pVtx[v->n2].vy) / 3,
            (pVtx[v->n0].vz + pVtx[v->n1].vz + pVtx[v->n2].vz) / 3);
    p0.x -= c[0];
    p0.y -= c[1];
    p0.z -= c[2];
    p1.x -= c[0];
    p1.y -= c[1];
    p1.z -= c[2];
    p2.x -= c[0];
    p2.y -= c[1];
    p2.z -= c[2];
    Matrix_to_mtx(&Gxm_bomb_mtx, m2);
    Mtx_trans_clr(m2);
    PSMTXConcat(m, m2, m2);
    PSMTXMultVec(m2, &p0, &p0);
    PSMTXMultVec(m2, &p1, &p1);
    PSMTXMultVec(m2, &p2, &p2);
    p0.x += nrm.x;
    p0.y += nrm.y;
    p0.z += nrm.z;
    p1.x += nrm.x;
    p1.y += nrm.y;
    p1.z += nrm.z;
    p2.x += nrm.x;
    p2.y += nrm.y;
    p2.z += nrm.z;
    p0.x = p0.x < -32768.0f ? -32768.0f : (p0.x > 32767.0f ? 32767.0f : p0.x);
    p0.y = p0.y < -32768.0f ? -32768.0f : (p0.y > 32767.0f ? 32767.0f : p0.y);
    p0.z = p0.z < -32768.0f ? -32768.0f : (p0.z > 32767.0f ? 32767.0f : p0.z);
    p1.x = p1.x < -32768.0f ? -32768.0f : (p1.x > 32767.0f ? 32767.0f : p1.x);
    p1.y = p1.y < -32768.0f ? -32768.0f : (p1.y > 32767.0f ? 32767.0f : p1.y);
    p1.z = p1.z < -32768.0f ? -32768.0f : (p1.z > 32767.0f ? 32767.0f : p1.z);
    p2.x = p2.x < -32768.0f ? -32768.0f : (p2.x > 32767.0f ? 32767.0f : p2.x);
    p2.y = p2.y < -32768.0f ? -32768.0f : (p2.y > 32767.0f ? 32767.0f : p2.y);
    p2.z = p2.z < -32768.0f ? -32768.0f : (p2.z > 32767.0f ? 32767.0f : p2.z);
    GXBegin(0x90, a, 3);
    GXWGFifo.s16 = p0.x;
    GXWGFifo.s16 = p0.y;
    GXWGFifo.s16 = p0.z;
    GXWGFifo.u16 = s0;
    GXWGFifo.u16 = t0;
    GXWGFifo.s16 = p1.x;
    GXWGFifo.s16 = p1.y;
    GXWGFifo.s16 = p1.z;
    GXWGFifo.u16 = s1;
    GXWGFifo.u16 = t1;
    GXWGFifo.s16 = p2.x;
    GXWGFifo.s16 = p2.y;
    GXWGFifo.s16 = p2.z;
    GXWGFifo.u16 = s2;
    GXWGFifo.u16 = t2;
  }
  return 1;
}

long Gxm_quad_draw_bomb(GXM_TMD *t, long a, long b, MtxP m) {
  extern void GXBegin();
  Mtx m2;
  Vec p0;
  Vec p1;
  Vec p2;
  Vec p3;
  Vec nrm;
  float c[3];
  SVECTOR *pVtx;
  GXM_QUAD *v;
  SVECTOR *pNrm;
  SVECTOR *n;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ushort s3;
  ushort t3;
  short k;
  ulong i;

  v = t->pQuad;
  pVtx = t->pVtx;
  pNrm = t->pNrm;
  if (v == 0) {
    return 0;
  }
  for (i = 0; i < t->Quad_num; v++, i++) {
    s0 = (v->u0 << 15) / 255U;
    t0 = (v->v0 << 15) / 255U;
    s1 = (v->u1 << 15) / 255U;
    t1 = (v->v1 << 15) / 255U;
    s2 = (v->u2 << 15) / 255U;
    t2 = (v->v2 << 15) / 255U;
    s3 = (v->u3 << 15) / 255U;
    t3 = (v->v3 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + (((v->Tpage >> 7) & 1) << 5)], v->Clut, 0, b);
    k = Gxm_bomb_ofs[0];
    n = &pNrm[v->n0];
    Vec_set(&nrm, k * (n->vx >> 10), k * (n->vy >> 10), k * (n->vz >> 10));
    PSMTXMultVecSR(m, &nrm, &nrm);
    Vec_set(&p0, pVtx[v->n0].vx, pVtx[v->n0].vy, pVtx[v->n0].vz);
    Vec_set(&p1, pVtx[v->n1].vx, pVtx[v->n1].vy, pVtx[v->n1].vz);
    Vec_set(&p2, pVtx[v->n2].vx, pVtx[v->n2].vy, pVtx[v->n2].vz);
    Vec_set(&p3, pVtx[v->n3].vx, pVtx[v->n3].vy, pVtx[v->n3].vz);
    Vec_set((Vec *)c, (pVtx[v->n0].vx + pVtx[v->n1].vx + pVtx[v->n2].vx + pVtx[v->n3].vx) / 4,
            (pVtx[v->n0].vy + pVtx[v->n1].vy + pVtx[v->n2].vy + pVtx[v->n3].vy) / 4,
            (pVtx[v->n0].vz + pVtx[v->n1].vz + pVtx[v->n2].vz + pVtx[v->n3].vz) / 4);
    p0.x -= c[0];
    p0.y -= c[1];
    p0.z -= c[2];
    p1.x -= c[0];
    p1.y -= c[1];
    p1.z -= c[2];
    p2.x -= c[0];
    p2.y -= c[1];
    p2.z -= c[2];
    p3.x -= c[0];
    p3.y -= c[1];
    p3.z -= c[2];
    Matrix_to_mtx(&Gxm_bomb_mtx, m2);
    Mtx_trans_clr(m2);
    PSMTXConcat(m, m2, m2);
    PSMTXMultVec(m2, &p0, &p0);
    PSMTXMultVec(m2, &p1, &p1);
    PSMTXMultVec(m2, &p2, &p2);
    PSMTXMultVec(m2, &p3, &p3);
    p0.x += nrm.x;
    p0.y += nrm.y;
    p0.z += nrm.z;
    p1.x += nrm.x;
    p1.y += nrm.y;
    p1.z += nrm.z;
    p2.x += nrm.x;
    p2.y += nrm.y;
    p2.z += nrm.z;
    p3.x += nrm.x;
    p3.y += nrm.y;
    p3.z += nrm.z;
    p0.x = p0.x < -32768.0f ? -32768.0f : (p0.x > 32767.0f ? 32767.0f : p0.x);
    p0.y = p0.y < -32768.0f ? -32768.0f : (p0.y > 32767.0f ? 32767.0f : p0.y);
    p0.z = p0.z < -32768.0f ? -32768.0f : (p0.z > 32767.0f ? 32767.0f : p0.z);
    p1.x = p1.x < -32768.0f ? -32768.0f : (p1.x > 32767.0f ? 32767.0f : p1.x);
    p1.y = p1.y < -32768.0f ? -32768.0f : (p1.y > 32767.0f ? 32767.0f : p1.y);
    p1.z = p1.z < -32768.0f ? -32768.0f : (p1.z > 32767.0f ? 32767.0f : p1.z);
    p2.x = p2.x < -32768.0f ? -32768.0f : (p2.x > 32767.0f ? 32767.0f : p2.x);
    p2.y = p2.y < -32768.0f ? -32768.0f : (p2.y > 32767.0f ? 32767.0f : p2.y);
    p2.z = p2.z < -32768.0f ? -32768.0f : (p2.z > 32767.0f ? 32767.0f : p2.z);
    p3.x = p3.x < -32768.0f ? -32768.0f : (p3.x > 32767.0f ? 32767.0f : p3.x);
    p3.y = p3.y < -32768.0f ? -32768.0f : (p3.y > 32767.0f ? 32767.0f : p3.y);
    p3.z = p3.z < -32768.0f ? -32768.0f : (p3.z > 32767.0f ? 32767.0f : p3.z);
    GXBegin(0x80, a, 4);
    GXWGFifo.s16 = p0.x;
    GXWGFifo.s16 = p0.y;
    GXWGFifo.s16 = p0.z;
    GXWGFifo.u16 = s0;
    GXWGFifo.u16 = t0;
    GXWGFifo.s16 = p1.x;
    GXWGFifo.s16 = p1.y;
    GXWGFifo.s16 = p1.z;
    GXWGFifo.u16 = s1;
    GXWGFifo.u16 = t1;
    GXWGFifo.s16 = p3.x;
    GXWGFifo.s16 = p3.y;
    GXWGFifo.s16 = p3.z;
    GXWGFifo.u16 = s3;
    GXWGFifo.u16 = t3;
    GXWGFifo.s16 = p2.x;
    GXWGFifo.s16 = p2.y;
    GXWGFifo.s16 = p2.z;
    GXWGFifo.u16 = s2;
    GXWGFifo.u16 = t2;
  }
  return 1;
}

long Gxm_quad_draw_hide(GXM_TMD *t, long a, long b) {
  extern void GXBegin();
  GXM_QUAD *v;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ushort s3;
  ushort t3;
  ulong i;

  v = t->pQuad;
  if (v == 0) {
    return 0;
  }
  for (i = 0; i < t->Quad_num; i++, v++) {
    if (v->Tpage & 0x8000) {
      continue;
    }
    s0 = (v->u0 << 15) / 255U;
    t0 = (v->v0 << 15) / 255U;
    s1 = (v->u1 << 15) / 255U;
    t1 = (v->v1 << 15) / 255U;
    s2 = (v->u2 << 15) / 255U;
    t2 = (v->v2 << 15) / 255U;
    s3 = (v->u3 << 15) / 255U;
    t3 = (v->v3 << 15) / 255U;
    Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + ((v->Tpage >> 2) & 0x20)], v->Clut, 0, b);
    GXBegin(0x80, a, 4);
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u16 = v->n0;
    GXWGFifo.u32 = Gxm_vtx_col[4];
    GXWGFifo.u16 = s0;
    GXWGFifo.u16 = t0;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u16 = v->n1;
    GXWGFifo.u32 = Gxm_vtx_col[5];
    GXWGFifo.u16 = s1;
    GXWGFifo.u16 = t1;
    GXWGFifo.u16 = v->n3;
    GXWGFifo.u16 = v->n3;
    GXWGFifo.u32 = Gxm_vtx_col[7];
    GXWGFifo.u16 = s3;
    GXWGFifo.u16 = t3;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u16 = v->n2;
    GXWGFifo.u32 = Gxm_vtx_col[6];
    GXWGFifo.u16 = s2;
    GXWGFifo.u16 = t2;
  }
  return 1;
}

long Gxm_quad_draw_hide1(GXM_TMD *t, long a, long b, ulong c) {
  GXM_QUAD *v;
  ushort s0;
  ushort t0;
  ushort s1;
  ushort t1;
  ushort s2;
  ushort t2;
  ushort s3;
  ushort t3;

  v = t->pQuad;
  if (v == 0) {
    return 0;
  }
  if (c >= t->Quad_num) {
    return 0;
  }
  v += c;
  if (v->Tpage & 0x8000) {
    return 0;
  }
  s0 = (v->u0 << 15) / 255U;
  t0 = (v->v0 << 15) / 255U;
  s1 = (v->u1 << 15) / 255U;
  t1 = (v->v1 << 15) / 255U;
  s2 = (v->u2 << 15) / 255U;
  t2 = (v->v2 << 15) / 255U;
  s3 = (v->u3 << 15) / 255U;
  t3 = (v->v3 << 15) / 255U;
  Gxt_tex_set(Gxt_page_tbl[(v->Tpage & 0x1F) + ((v->Tpage >> 2) & 0x20)], v->Clut, 0, b);
  GXBegin(0x80, a, 4);
  GXWGFifo.u16 = v->n0;
  GXWGFifo.u16 = v->n0;
  GXWGFifo.u32 = Gxm_vtx_col[4];
  GXWGFifo.u16 = s0;
  GXWGFifo.u16 = t0;
  GXWGFifo.u16 = v->n1;
  GXWGFifo.u16 = v->n1;
  GXWGFifo.u32 = Gxm_vtx_col[5];
  GXWGFifo.u16 = s1;
  GXWGFifo.u16 = t1;
  GXWGFifo.u16 = v->n3;
  GXWGFifo.u16 = v->n3;
  GXWGFifo.u32 = Gxm_vtx_col[7];
  GXWGFifo.u16 = s3;
  GXWGFifo.u16 = t3;
  GXWGFifo.u16 = v->n2;
  GXWGFifo.u16 = v->n2;
  GXWGFifo.u32 = Gxm_vtx_col[6];
  GXWGFifo.u16 = s2;
  GXWGFifo.u16 = t2;
  return 1;
}

long Gxm_obj_z_get(GXM_TMD *p, MATRIX *m, long far) {
  MATRIX mat;
  long z0;
  long z1;
  long z2;
  long z3;
  GXM_TRI *t;
  GXM_QUAD *q;
  SVECTOR *v;
  long i;
  long z;

  t = p->pTri;
  q = p->pQuad;
  v = p->pVtx;
  CompMatrix((MATRIX *)&GsWSMATRIX, m, &mat);
  SetRotMatrix(&mat);
  SetTransMatrix(&mat);
  SetGeomOffset(160, 120);
  if (far) {
    z = 0;
  } else {
    z = 0x8001;
  }
  if (t) {
    for (i = 0; i < p->Tri_num; i++, t++) {
      gte_ldv3(&v[t->n0], &v[t->n1], &v[t->n2]);
      gte_rtpt();
      gte_stsz3(&z0, &z1, &z2);
      if (far) {
        if (z < z0) z = z0;
        if (z < z1) z = z1;
        if (z < z2) z = z2;
      } else {
        if (z > z0) z = z0;
        if (z > z1) z = z1;
        if (z > z2) z = z2;
      }
    }
  }
  if (q) {
    for (i = 0; i < p->Quad_num; i++, q++) {
      gte_ldv3(&v[q->n0], &v[q->n1], &v[q->n2]);
      gte_rtpt();
      gte_ldv0(&v[q->n3]);
      gte_rtps();
      gte_stsz4(&z0, &z1, &z2, &z3);
      if (far) {
        if (z < z0) z = z0;
        if (z < z1) z = z1;
        if (z < z2) z = z2;
        if (z < z3) z = z3;
      } else {
        if (z > z0) z = z0;
        if (z > z1) z = z1;
        if (z > z2) z = z2;
        if (z > z3) z = z3;
      }
    }
  }
  return z;
}

#pragma dont_inline on
void Gxm_hide_quad_sort(GXM_TMD *p, MATRIX *m, long a, ulong b, long c) {
  MATRIX mat;
  long z0;
  long z1;
  long z2;
  long z3;
  GXM_QUAD *q;
  SVECTOR *v;
  long i;
  long z;
  long w;

  q = p->pQuad;
  v = p->pVtx;
  CompMatrix((MATRIX *)&GsWSMATRIX, m, &mat);
  SetRotMatrix(&mat);
  SetTransMatrix(&mat);
  SetGeomOffset(160, 120);
  if (q) {
    for (i = 0; i < p->Quad_num; i++, q++) {
      if (!(q->Tpage & 0x8000)) {
        gte_ldv3(&v[q->n0], &v[q->n1], &v[q->n2]);
        gte_rtpt();
        gte_ldv0(&v[q->n3]);
        gte_rtps();
        gte_stsz4(&z0, &z1, &z2, &z3);
        w = z1 > z0 ? z1 : z0;
        z = w;
        if (z2 > w) z = z2;
        if (z3 > z) z = z3;
        if (z < 1) z = 1;
        Tera_om_set(a, z, (b & 0xFFF) | ((i & 0xFFF) << 12) | 0x20000000, c);
      }
    }
  }
}
#pragma dont_inline reset

void Gxm_char_draw_req(ENEMY_WORK *p, long a, long b, long c) {
    ulong id;
    long n;
    long w;
    long z2;
    long z;
    long zmax;
    PARTS_W *e;
    long i;
    long k;

    id = Room_id_get(1);
    if (p->Be_flg & BE_LIGHT_NO) {
        n = p->Light_no;
    } else {
        for (n = 0; n < 4; n++) {
            if (p->pLight == G.pLight[0][n] || p->pLight == G.pLight[1][n]) {
                break;
            }
        }
    }
    if (n == 4) {
        n = 0;
    }
    if (id == 0xA0203 && SquareRoot0((12441 - p->Pos_x) * (12441 - p->Pos_x) +
                                     (1110 - p->Pos_z) * (1110 - p->Pos_z)) < 100) {
        n = 1;
    }
    if (p->Id < 0x10 || p->Id >= 0x50) {
        Pos_to_screen((VECTOR *)&p->Pos_x, &w, &z);
        zmax = z;
        e = p->pSin_parts_ptr + 8;
        Pos_to_screen((VECTOR *)e->Workm.t, &w, &z2);
        if (z > z2) {
            z = z2;
        }
        if (zmax < z2) {
            zmax = z2;
        }
        e = p->pSin_parts_ptr + 1;
        Pos_to_screen((VECTOR *)e->Workm.t, &w, &z2);
        if (z > z2) {
            z = z2;
        }
        if (zmax < z2) {
            zmax = z2;
        }
        if (id == 0xC0303) {
            Tera_model_set(n, zmax, a, 1, c | 0x40000000);
        } else {
            Tera_model_set(n, zmax, a, b, c | 0x40000000);
        }
        if (id == 0x20117) {
            Tera_model_set(n, 0x56, a, b, c);
        } else if (id == 0x20116) {
            Tera_model_set(n, 0xBA, a, b, c);
        } else {
            z -= 0x200;
            if (z < 1) {
                z = 1;
            }
            if (id == 0xC0303) {
                Tera_model_set(n, z, a, 1, c);
            } else {
                Tera_model_set(n, z, a, b, c);
            }
        }
    } else {
        switch (p->Id) {
        default:
            Pos_to_screen((VECTOR *)&p->Pos_x, &w, &z);
            e = p->pSin_parts_ptr;
            k = 1;
            for (i = 0; i < p->Parts_num; i++) {
                if ((e->Be_flg & PBE_ACTIVE) && (e->Be_flg2 & BE2_DRAW)) {
                    Pos_to_screen((VECTOR *)e->Workm.t, &w, &z2);
                    z += z2;
                    k++;
                }
                e++;
            }
            z /= k;
            z -= 0x200;
            if (z < 1) {
                z = 1;
            }
            Tera_model_set(n, z, a, b, c);
            break;
        case EM_TUISEKI3:
        case EM_TUISEKI3_SYO:
            Pos_to_screen((VECTOR *)&p->Pos_x, &w, &z);
            e = p->pSin_parts_ptr;
            for (i = 0; i < p->Parts_num; i++) {
                if ((e->Be_flg & PBE_ACTIVE) && (e->Be_flg2 & BE2_DRAW)) {
                    Pos_to_screen((VECTOR *)e->Workm.t, &w, &z2);
                    if (z > z2) {
                        z = z2;
                    }
                }
                e++;
            }
            Tera_model_set(n, z, a, b, c);
            break;
        }
    }
}

void Gxm_om_draw_req(OM_WORK *pw, long a, long b, long c) {
    ulong id;
    long n;
    long z;
    long sx0;
    long sx1;

    id = Room_id_get(1);
    if (pw->Be_flg & BE_LIGHT_NO) {
        n = pw->Light_no;
    } else {
        for (n = 0; n < 4; n++) {
            if (pw->pLight == G.pLight[0][n] || pw->pLight == G.pLight[1][n]) {
                break;
            }
        }
    }
    if (n == 4) {
        n = 0;
    }
    if (id == 0xA0203 && a == 4) {
        n = 1;
    }
    switch (c) {
    case -1:
        Tera_om_set(n, 1, a, b);
        return;
    case 1:
        Tera_om_set(n, 0x8000, a, b);
        return;
    }
    switch (pw->Type) {
    case OM_TYPE_ITEM:
        if (id == 0x6040B && a == 1) {
            z = 1;
        } else if ((id == 0x1011B || id == 0x4011B || id == 0xA011B) && a == 5) {
            Pos_to_screen((VECTOR *)&pw->Workm.t, &sx0, &z);
        } else {
            z = Gxm_obj_z_get((GXM_TMD *)pw->pTmd, &pw->Workm, 0);
        }
        Tera_om_set(n, z, a, b);
        break;
    case OM_TYPE_TILE:
        if (id == 0x7040D) {
            Tera_om_set(n, 1, a, b);
        } else {
            Gxm_hide_quad_sort((GXM_TMD *)pw->pTmd, &pw->Workm, n, a, b);
        }
        break;
    default:
        if (id == 0xC0120 || id == 0x100120 || ((id == 0x1011B || id == 0xA011B) && a == 2)) {
            z = Gxm_obj_z_get((GXM_TMD *)pw->pTmd, &pw->Workm, 0);
        } else if (id == 0xB0412 && a >= 2 && a <= 14) {
            z = Gxm_obj_z_get((GXM_TMD *)pw->pTmd, &pw->Workm, 1);
        } else {
            Pos_to_screen((VECTOR *)&pw->Workm.t, &sx1, &z);
        }
        Tera_om_set(n, z, a, b);
        break;
    }
}

void Gxm_char_draw_call(GXM_DRAW *d) {
  register GXM_DRAW *p = d;
  register SHI_CAMERA *e;
  GXColor col = {0xFF, 0xFF, 0xFF, 0xFF};
  if (!(G.System_flg & SYS_MOVIE) && p->Cam_no >= 0) {
    e = D_put_cam3d_get(p->Cam_no);
    Camera_persp_set(e);
    Gxt_model_gx_set(0, *Light_amb_get(), col);
    if (!(p->Mirror & 0x10000000)) {
      GXSetZMode(1, 1, 1);
    }
    Gxm_char_draw(0, 0, e->mV, p->No | (p->Mirror & 0x50000000));
    if (!(p->Mirror & 0x10000000)) {
      GXSetZMode(1, 3, 1);
    }
  }
}

void Gxm_om_draw_call(GXM_DRAW *d) {
  register GXM_DRAW *p = d;
  register SHI_CAMERA *e;
  GXColor col = {0xFF, 0xFF, 0xFF, 0xFF};
  if (!(G.System_flg & SYS_MOVIE) && p->Cam_no >= 0) {
    e = D_put_cam3d_get(p->Cam_no);
    Camera_persp_set(e);
    Gxt_model_gx_set(0, *Light_amb_get(), col);
    if (!(p->Mirror & 0x10000000)) {
      GXSetZMode(1, 1, 1);
    }
    Gxm_om_draw(0, 0, e->mV, p->No | (p->Mirror & 0x10000000));
    if (!(p->Mirror & 0x10000000)) {
      GXSetZMode(1, 3, 1);
    }
  }
}

void Gxm_prepass_draw(GXM_DRAW **pp) {
  GXM_DRAW *d;

  Gxm_zclear();
  for (d = pp[0]; d != 0; d = d->pNext) {
    if (!(d->Mirror & 0x40000000)) {
      d->Mirror |= 0x10000000;
      DCStoreRange(&d->Mirror, 4);
      Gxm_char_draw_call(d);
      d->Mirror &= ~0x10000000;
      DCStoreRange(&d->Mirror, 4);
    }
  }
  for (d = pp[2]; d != 0; d = d->pNext) {
    if (!(d->Mirror & 0x40000000)) {
      d->Mirror |= 0x10000000;
      DCStoreRange(&d->Mirror, 4);
      Gxm_om_draw_call(d);
      d->Mirror &= ~0x10000000;
      DCStoreRange(&d->Mirror, 4);
    }
  }
  GXSetZMode(1, 3, 1);
}
