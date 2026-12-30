#include "types.h"
#include "tera_mem.h"
#include "prim.h"
#include "gx_types.h"
#include "gxt.h"
#include "debug_print.h"
#include "libgte.h"
#include "shi_han.h"
#include "gx_func.h"
#include "d_put.h"
#include "msl_func.h"
#include "gx_model.h"
#include "shiba01.h"
#include "tera.h"

#undef GXWGFifo
volatile PPCWGPipe GXWGFifo : 0xCC008000;

/* GX effect / sprite drawing: texture slots, the draw callback table and the draw functions. */

static inline void GXPosition2s16(const s16 x, const s16 y) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
}

static inline void GXPosition2f32(const f32 x, const f32 y) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
}

static inline void GXPosition3f32(const f32 x, const f32 y, const f32 z) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
  GXWGFifo.f32 = z;
}

static inline void GXTexCoord2u16(const u16 s, const u16 t) {
  GXWGFifo.u16 = s;
  GXWGFifo.u16 = t;
}

static inline void GXColor4u8(const u8 r, const u8 g, const u8 b, const u8 a) {
  GXWGFifo.u8 = r;
  GXWGFifo.u8 = g;
  GXWGFifo.u8 = b;
  GXWGFifo.u8 = a;
}

typedef struct TE_TEX {
  long Id;                        /* 0x00, -1 free */
  long Flg;                       /* 0x04, -1 free, 0 used */
  void *pTex;                     /* 0x08 */
} TE_TEX;

typedef struct TE_WORK {
  long pad0;                      /* 0x000 */
  TE_TEX Tex[256];                /* 0x004 */
  void *pFunc[21];                /* 0xC04, draw callbacks (Tera_eff_init) */
} TE_WORK;                        /* 0xC58 */

long Tera_sprt_draw(void *);
long Tera_sprt_abr_draw(void *);
long Tera_ft4_draw(void *);
long Tera_gt4_draw(void *);
long Tera_ft4_persp_draw(void *);
long Tera_ft4_z_draw(void *);
long Tera_ft4_ortho_draw(void *);
long Tera_quad_draw(void *);
long Tera_fill_draw(void *);
long Tera_box_draw(void *);
long Tera_line_draw(void *);
long Tera_ft4s_draw(void *);
long Tera_tile_draw(void *);
long Tera_tpage_draw(void *);
long Tera_g4_draw(void *);
long Tera_gt4s_draw(void *);
long Tera_alpha_draw(void *);

void Tera_tex_init(void);

typedef struct TE_LINE_SRC {
  long v;        /* 0x0 */
  uchar Col[4];  /* 0x4 */
  short x0;      /* 0x8 */
  short y0;      /* 0xA */
  short x1;      /* 0xC */
  short y1;      /* 0xE */
} TE_LINE_SRC;

typedef struct TE_LINE {
  long v;        /* 0x00 */
  uchar Col0[4]; /* 0x04 */
  short x0;      /* 0x08 */
  short y0;      /* 0x0A */
  uchar Col1[4]; /* 0x0C */
  short x1;      /* 0x10 */
  short y1;      /* 0x12 */
  float f;       /* 0x14 */
  long n;        /* 0x18 */
} TE_LINE;

typedef struct TE_G4 {
  POLY_G4 g4; /* 0x00 */
  float z;    /* 0x24 */
} TE_G4;

typedef struct TE_TILEF {
  TILE tile; /* 0x00 */
  float z;   /* 0x10 */
} TE_TILEF;

typedef struct TE_FT4Z {
  POLY_FT4 ft4; /* 0x00 */
  float z;      /* 0x28 */
  long b;       /* 0x2C */
  ushort a;     /* 0x30 */
  uchar id;     /* 0x32 */
} TE_FT4Z;      /* 0x34 */

typedef struct TE_GT4 {
  POLY_GT4 gt4;   /* 0x00 */
  float f;        /* 0x34 */
  uchar pad38[4]; /* 0x38 */
  ushort clut;    /* 0x3C */
  uchar tex;      /* 0x3E */
} TE_GT4;         /* 0x40 */

/* Tera_quad_set (0x58 bytes) and Tera_fill_set (0x50 bytes, no tex). */
typedef struct TE_QUAD {
  float x, y, z;      /* 0x00 */
  uchar r, g, b, a;   /* 0x0C */
  float w, h, d;      /* 0x10 */
  float s;            /* 0x1C */
  uchar pad20[4];     /* 0x20 */
  uchar tex;          /* 0x24 */
  uchar pad25[0x33];  /* 0x25 */
} TE_QUAD;            /* 0x58 */

typedef struct TE_FILL {
  uchar pad0[0x50];
} TE_FILL;            /* 0x50 */

/* Draw entry 11 data made from a SPRT (Tera_sprt_ft4_set, Tera_sprt_ft4_flg_set). */
typedef struct TE_FT4S {
  POLY_FT4 ft4; /* 0x00 */
  float z;      /* 0x28 */
  ushort clut;  /* 0x2C */
  ushort w;     /* 0x2E */
  ushort h;     /* 0x30 */
  uchar tex;    /* 0x32 */
  uchar flg;    /* 0x33 */
} TE_FT4S;      /* 0x34 */

/* Draw entry 1 data (Tera_sprt_abr_set, Tera_ft4_abr_set), 0x94 bytes. */
typedef struct TE_POLY {
  POLY_FT4 ft4;      /* 0x00 */
  POLY_GT4 gt4;      /* 0x28, Tera_gt4_draw */
  long z;            /* 0x5C */
  ushort tex_no;     /* 0x60 */
  uchar tex;         /* 0x62 */
  uchar pad63;       /* 0x63 */
  Mtx mtx;           /* 0x64 */
} TE_POLY;           /* 0x94 */

/* Draw entry 5 data (Tera_ft4_persp_draw). */
typedef struct TE_FT4P {
  POLY_FT4 ft4;  /* 0x00 */
  long z;        /* 0x28 */
  ushort tex_no; /* 0x2C */
  uchar tex;     /* 0x2E */
  uchar pad2F;   /* 0x2F */
  Mtx mtx;       /* 0x30 */
} TE_FT4P;       /* 0x60 */

/* Sprite (draw entry 0), 0x5C bytes. */
typedef struct TE_SPRF {
  float x, y, z;      /* 0x00 */
  uchar r, g, b, a;   /* 0x0C */
  float w, h;         /* 0x10 */
  float rot;          /* 0x18 */
  float scale;        /* 0x1C */
  short u0, v0;       /* 0x20 */
  short u1, v1;       /* 0x24 */
  ushort tex_no;      /* 0x28 */
  uchar tex;          /* 0x2A */
  uchar pad2B;        /* 0x2B */
  Mtx mtx;            /* 0x2C */
} TE_SPRF;            /* 0x5C */

/* Draw entries 16/17 (Gxm_char_draw_call, Gxm_om_draw_call), 0x18 bytes, also chained per n. */
typedef struct TE_CALL {
  long a;                  /* 0x00 */
  long b;                  /* 0x04 */
  long c;                  /* 0x08 */
  long n;                  /* 0x0C */
  long z;                  /* 0x10 */
  struct TE_CALL *pNext;   /* 0x14 */
} TE_CALL;                 /* 0x18 */

/* The four 0x10-byte blocks Tera_prepass_set hands out: two chains of TE_CALL. */
typedef struct TE_CHAIN {
  TE_CALL *pTop0; /* 0x0, Tera_model_set */
  TE_CALL *pEnd0; /* 0x4 */
  TE_CALL *pTop1; /* 0x8, Tera_om_set */
  TE_CALL *pEnd1; /* 0xC */
} TE_CHAIN;

typedef struct TE_LINEF {
  LINE_G2 line; /* 0x00 */
  float f;      /* 0x14 */
  long n;       /* 0x18 */
} TE_LINEF;
ulong Tera_tex_set(long i, long flg, long id, void *pTex);

void __cvt_fp2unsigned();
void PSMTXConcat(const Mtx, const Mtx, Mtx);
long Tera_sprt_ft4_set(ushort Key, ushort Sub, SPRT *pS, ulong tpage, float z, ushort clut);
void *Tera_tex_get(uchar id);
long Tera_tex_clr(uchar id);
long Tera_tex_load(uchar id, void *pName, long b, short c);
long k_SprTimFileAdd(uchar id, void *pTim, long w, long h, long a, short b);
long Tera_ft4_z_set(POLY_FT4 *pPrim, uchar id, float u, float v, ushort a, long b);
long Tera_ft4s_set(ushort Key, ushort Sub, POLY_FT4 *pSrc, uchar c, float f, ushort clut);
long Tera_sprt_ft4_flg_set(ushort Key, ushort Sub, SPRT *pS, ulong tpage, float z, uchar flg);
long Tera_gt4s_set(long Key, long Sub, POLY_GT4 *pSrc, float f);
long Tera_sprt_abr_set(long Key, long Sub, SPRT *pS, ushort tpage, float z, ushort clut);
long Tera_ft4_abr_set(long Key, long Sub, POLY_FT4 *pP, float z, ushort clut);
long Tera_sprt_set(short a, short b, SPRT *pSp, float z, short d, float e, uchar tex, ushort f);
long Tera_quad_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r,
                   uchar g, uchar b, uchar a, uchar tex);
long Tera_fill_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r,
                   uchar g, uchar b, uchar a);
void *Tera_prepass_set(long n);
long Tera_model_set(long n, long z, long a, long b, long c);
long Tera_om_set(long n, long z, long a, long b);
void Tera_mode_reset_set(long Key, long Sub);

typedef struct TE_SLOT40 {
  uchar a, b, c, d; /* 0x00 */
  long v;           /* 0x04 */
  uchar pad8[0x38]; /* 0x08 */
} TE_SLOT40;        /* 0x40 */

extern void *Tera_prepass[0x6A];
extern uchar TE_ent[0x800];
extern uchar Tera_alpha_flg;
extern DR_TPAGE Tera_tpage;

uchar Tera_alpha = 0x80;
uchar Tera_alpha_flg = 0;
TE_WORK TE_work;
Vec TE_eye;
Vec TE_at;
TERA_CAMERA TE_cam;
void *Tera_prepass[0x6A];
uchar TE_ent[0x800];
DR_TPAGE Tera_tpage;

void Tera_const_unused(float *p) {
  p[0] = 1.0f;
  p[1] = 0.0f;
}

void Tera_eff_init(void) {
  Tera_tex_init();
  TE_work.pFunc[0] = Tera_sprt_draw;
  TE_work.pFunc[1] = Tera_sprt_abr_draw;
  TE_work.pFunc[3] = Tera_ft4_draw;
  TE_work.pFunc[4] = Tera_gt4_draw;
  TE_work.pFunc[5] = Tera_ft4_persp_draw;
  TE_work.pFunc[6] = Tera_ft4_z_draw;
  TE_work.pFunc[7] = Tera_ft4_ortho_draw;
  TE_work.pFunc[2] = Tera_quad_draw;
  TE_work.pFunc[8] = Tera_fill_draw;
  TE_work.pFunc[9] = Tera_box_draw;
  TE_work.pFunc[10] = Tera_line_draw;
  TE_work.pFunc[11] = Tera_ft4s_draw;
  TE_work.pFunc[12] = Tera_tile_draw;
  TE_work.pFunc[13] = Tera_tpage_draw;
  TE_work.pFunc[14] = Tera_g4_draw;
  TE_work.pFunc[15] = Tera_gt4s_draw;
  TE_work.pFunc[16] = Gxm_char_draw_call;
  TE_work.pFunc[17] = Gxm_om_draw_call;
  TE_work.pFunc[18] = Efb_copy_move;
  TE_work.pFunc[19] = Gxm_prepass_draw;
  TE_work.pFunc[20] = Tera_alpha_draw;
}

void Tera_tex_init(void) {
  long i;

  for (i = 0; i < 0x100; i++) {
    Tera_tex_set(i, -1, -1, 0);
  }
}

static inline long te_valid(long i) {
  long ok = 0;

  if (i < 0) {
    return ok;
  }
  if (i >= 0x100) {
    return ok;
  }
  ok = 1;
  return ok;
}

ulong Tera_tex_set(long i, long flg, long id, void *pTex) {
  long ok;

  ok = te_valid(i);
  if (ok == 1) {
    TE_work.Tex[i].Id = id;
    TE_work.Tex[i].Flg = flg;
    TE_work.Tex[i].pTex = pTex;
  }
  return ok;
}

void Tera_abr_conv(ulong Flg, ulong Mode, uchar *pR, uchar *pG, uchar *pB, long *pA) {
  *pA = 0xff;
  if (!(Flg & 2)) {
    return;
  }
  switch (Mode & 0xf) {
  case 0:
    *pA = 0x80;
    break;
  case 1:
    *pA = 0x80;
    break;
  case 2:
    if (*pR == 0xff) {
      *pA = 0xff;
      *pB = 0;
      *pG = 0;
      *pR = 0;
    } else {
      *pA = *pR;
      *pB = 0;
      *pG = 0;
      *pR = 0;
    }
    break;
  case 3:
    if (*pR == 0xff) {
      *pA = 0xff;
      *pB = 0;
      *pG = 0;
      *pR = 0;
    } else {
      *pA = *pR;
      *pB = 0;
      *pG = 0;
      *pR = 0;
    }
    break;
  }
}

static inline long te_find(long id) {
  long i;
  long idx = -1;

  for (i = 0; i < 0x100; i++) {
    if (TE_work.Tex[i].Flg == 0 && id == TE_work.Tex[i].Id) {
      idx = i;
      break;
    }
  }
  return idx;
}

static inline void *te_get(long i) {
  void *p = 0;

  if (te_valid(i) == 1) {
    p = TE_work.Tex[i].pTex;
  }
  return p;
}

void *Tera_tex_get(uchar id) {
  if (id < 0xBF) {
    long i = te_find(id);
    return te_get(i);
  } else {
    return (void *)Gxt_page_get(id - 0xBF);
  }
}

void Tera_tex_clr_all(void) {
  long i;

  for (i = 0; i < 0x100; i++) {
    if (te_valid(i) == 1) {
      if (TE_work.Tex[i].pTex) {
        Gxt_tex_free(TE_work.Tex[i].pTex);
      }
      TE_work.Tex[i].Id = -1;
      TE_work.Tex[i].Flg = -1;
      TE_work.Tex[i].pTex = 0;
    }
  }
}

static inline void te_clear(long i) {
  if (te_valid(i) == 1) {
    if (TE_work.Tex[i].pTex != 0) {
      Gxt_tex_free(TE_work.Tex[i].pTex);
    }
    TE_work.Tex[i].Id = -1;
    TE_work.Tex[i].Flg = -1;
    TE_work.Tex[i].pTex = 0;
  }
}

long Tera_tex_clr(uchar id) {
  ulong ret = 1;
  long i;

  DEBUG_PRINT("clear id %d", id);
  i = te_find(id);
  DEBUG_PRINT("clear no %d", i);
  te_clear(i);
  return ret;
}

static inline long te_find_free(void) {
  long i;
  long idx = -1;

  for (i = 0; i < 0x100; i++) {
    if (TE_work.Tex[i].Flg == -1 && TE_work.Tex[i].Id == -1) {
      idx = i;
      break;
    }
  }
  return idx;
}

static inline ulong te_entry(uchar id, void *pTex) {
  ulong ret = 0;
  long i;

  i = te_find(id);
  if (i >= 0) {
    te_clear(i);
    ret = 1;
  }
  if (pTex != 0) {
    i = te_find_free();
    if (i >= 0) {
      ret = 1;
      Tera_tex_set(i, 0, id, pTex);
    } else {
      ret = 0;
    }
  }
  return ret;
}

long Tera_tex_load(uchar id, void *pName, long b, short c) {
  ulong ret = 0;
  void *pTex;
  long i;

  i = te_find(id);
  if (i >= 0) {
    Tera_tex_clr(id);
  }
  pTex = (void *)Gxt_tex_load((long)pName, 0, b, c);
  if (pTex != 0) {
    ret = 1;
    ret = te_entry(id, pTex);
  }
  return ret;
}

long k_SprTimFileAdd(uchar id, void *pTim, long w, long h, long a, short b) {
  short ofs[8];

  te_find(id);
  ofs[1] = 0;
  ofs[2] = 0;
  Gxt_vram_load_ofs((long)pTim, (long)ofs, 0, w, h, 0, a, b);
  return 1;
}

ulong Tera_tpage_set(long Key, long Sub, DR_TPAGE *pSrc) {
  DR_TPAGE *p;

  p = Tera_mem_alloc(sizeof(DR_TPAGE));
  if (p == 0) {
    return Tera_list_flg_get();
  }
  *p = *pSrc;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[13], 13);
  return Tera_list_flg_get();
}

long Tera_tpage_draw(void *pData) {
  if (pData == 0) {
    return 0;
  }
  Tera_tpage = *(DR_TPAGE *)pData;
  return 0;
}

void Tera_alpha_init(uchar a, uchar b) {
  Tera_alpha_flg = a;
  Tera_alpha = b;
}

ulong Tera_alpha_set(long Key, long Sub, uchar a, uchar b) {
  uchar *p;

  p = Tera_mem_alloc(2);
  if (p == 0) {
    return Tera_list_flg_get();
  }
  p[0] = a;
  p[1] = b;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[20], 20);
  return Tera_list_flg_get();
}

long Tera_alpha_draw(void *pData) {
  uchar *p = pData;
  uchar a;
  uchar b;

  if (NULL == p) {
    return 0;
  }
  a = p[0];
  b = p[1];
  Tera_alpha_flg = a;
  Tera_alpha = b;
  return 0;
}

long Tera_ft4_z_set(POLY_FT4 *pPrim, uchar id, float u, float v, ushort a, long b) {
  TE_FT4Z *p;
  ulong sub;

  p = Tera_mem_alloc(sizeof(TE_FT4Z));
  if (p == 0) {
    return -1;
  }
  sub = v;
  p->z = sub << 5;
  p->ft4 = *pPrim;
  p->a = a;
  p->id = id;
  p->b = b;
  Tera_list_entry((ulong)u + 5, sub, p, TE_work.pFunc[6], 6);
  return Tera_list_flg_get();
}

long Tera_tpage_tex_no(long n) {
  long ret;
  ushort c;

  c = n;
  ret = 0;
  switch ((n >> 7) & 3) {
  case 0:
    ret = (c & 0x1f) + 0xbf;
    break;
  case 1:
    ret = (c & 0x1f) + 0xdf;
    break;
  }
  return ret;
}

static inline void TE_fix_col(POLY_FT4 *p, long tpage) {
  setRGB0(p, p->r0 == 0 ? 0 : (p->r0 < 0x80 ? p->r0 * 2 : 0xFF),
          p->g0 == 0 ? 0 : (p->g0 < 0x80 ? p->g0 * 2 : 0xFF),
          p->b0 == 0 ? 0 : (p->b0 < 0x80 ? p->b0 * 2 : 0xFF));
  if (p->code != 0xFF) {
    if (p->code & 2) {
      switch ((tpage >> 5) & 3) {
      case 0:
        p->code = 0x80;
        break;
      case 1:
        p->code = 0x80;
        break;
      case 2:
        p->code = 0x80;
        break;
      case 3:
        p->code = 0xC0;
        break;
      }
    } else {
      p->code = 0xFF;
    }
  }
}

static inline long te_abs(long x) {
  return x >= 0 ? x : x * -1;
}

long Tera_ft4_z_draw(void *pData) {
  static long w, h;
  static short x0, y0, x1, y1, x2, y2, x3, y3;
  static float z;
  static GXColor mat;
  static ushort tex_no;
  static float scale;
  static ushort u0, u1, v0, v1, u2, u3, v2, v3;
  static TE_FT4Z *p;
  static GXT_TEX *tex;
  static Mtx trans;
  static Mtx m;
  long dx, dy;

  p = pData;
  if (pData == 0) {
    return 0;
  }
  tex = Tera_tex_get(p->id);
  if (tex == 0) {
    return 0;
  }
  x0 = p->ft4.x0 * 2;
  y0 = p->ft4.y0 * 2;
  x1 = p->ft4.x1 * 2;
  y1 = p->ft4.y1 * 2;
  x2 = p->ft4.x2 * 2;
  y2 = p->ft4.y2 * 2;
  x3 = p->ft4.x3 * 2;
  y3 = p->ft4.y3 * 2;
  scale = Camera_depth_get(p->z, 0);
  switch (p->b) {
  case 3:
    z = -1.0 * (16777214.0f * scale) + 1.600000023841858;
    dx = x0 - x3;
    dy = y0 - y3;
    if (te_abs(dx) > 1000) {
      return 0;
    }
    if (te_abs(dy) > 1000) {
      return 0;
    }
    break;
  default:
    z = -1.0 * (16777214.0f * scale) + 1.600000023841858;
    break;
  }
  TE_eye.x = 0.0f;
  TE_eye.y = 0.0f;
  TE_eye.z = 0.0f;
  TE_at.x = 0.0f;
  TE_at.y = 0.0f;
  TE_at.z = -8192.0f;
  Tera_view_set(0, &TE_cam, &TE_eye, &TE_at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  tex_no = p->a;
  Gxt_tex_set(tex, tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  GXSetZMode(1, 3, 1);
  GXSetCullMode(0);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  TE_fix_col(&p->ft4, p->ft4.tpage);
  if (p->ft4.code != 0xFF) {
    switch ((p->ft4.tpage >> 5) & 3) {
    case 0:
      p->ft4.code = 0x66;
      GXSetBlendMode(1, 4, 5, 15);
      break;
    case 1:
      p->ft4.code = 0xC0;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->ft4.code = 0xC0;
      GXSetBlendMode(3, 4, 5, 15);
      break;
    case 3:
      p->ft4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
    if (Tera_alpha_flg == 1) {
      p->ft4.code = Tera_alpha;
    }
  } else {
    p->ft4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  mat = *(GXColor *)&p->ft4.r0;
  w = tex->w;
  h = tex->h;
  switch (tex->flags & 7) {
  case 0:
    u0 = p->ft4.u0;
    u1 = p->ft4.u1;
    u2 = p->ft4.u2;
    u3 = p->ft4.u3;
    v0 = p->ft4.v0;
    v1 = p->ft4.v1;
    v2 = p->ft4.v2;
    v3 = p->ft4.v3;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 1:
    if (p->id != 0xF8) {
      u0 = p->ft4.u0;
      u1 = p->ft4.u1 + 1;
      u2 = p->ft4.u2;
      u3 = p->ft4.u3 + 1;
      v0 = p->ft4.v0;
      v1 = p->ft4.v1;
      v2 = p->ft4.v2 + 1;
      v3 = p->ft4.v3 + 1;
      if (w < 0x100) {
        u0 = (u0 << 8) / w;
        u1 = (u1 << 8) / w;
        u2 = (u2 << 8) / w;
        u3 = (u3 << 8) / w;
      }
      if (h < 0x100) {
        v0 = (v0 << 8) / h;
        v1 = (v1 << 8) / h;
        v2 = (v2 << 8) / h;
        v3 = (v3 << 8) / h;
      }
      u0 = u0 > 0xFF ? 0x100 : u0;
      u1 = u1 > 0xFF ? 0x100 : u1;
      u2 = u2 > 0xFF ? 0x100 : u2;
      u3 = u3 > 0xFF ? 0x100 : u3;
      v0 = v0 > 0xFF ? 0x100 : v0;
      v1 = v1 > 0xFF ? 0x100 : v1;
      v2 = v2 > 0xFF ? 0x100 : v2;
      v3 = v3 > 0xFF ? 0x100 : v3;
    } else {
      u0 = p->ft4.u0 + 1;
      u1 = p->ft4.u1;
      u2 = p->ft4.u2 + 1;
      u3 = p->ft4.u3;
      v0 = p->ft4.v0;
      v1 = p->ft4.v1;
      v2 = p->ft4.v2;
      v3 = p->ft4.v3;
    }
    break;
  case 2:
  default:
    u0 = p->ft4.u0;
    u1 = p->ft4.u1;
    u2 = p->ft4.u2;
    u3 = p->ft4.u3;
    v0 = p->ft4.v0;
    v1 = p->ft4.v1;
    v2 = p->ft4.v2;
    v3 = p->ft4.v3;
    break;
  }
  PSMTXTrans(trans, 0.0f, 0.0f, z);
  PSMTXConcat(TE_cam.View, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(x1, y1);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(x3, y3);
  GXTexCoord2u16(u3, v3);
  GXPosition2f32(x2, y2);
  GXTexCoord2u16(u2, v2);
  return 0;
}

long Tera_ft4s_set(ushort Key, ushort Sub, POLY_FT4 *pSrc, uchar c, float f, ushort clut) {
  TE_FT4S *p;

  p = Tera_mem_alloc(sizeof(TE_FT4S));
  if (p == 0) {
    return -1;
  }
  p->flg = 1;
  p->ft4 = *pSrc;
  p->z = f;
  p->clut = clut;
  p->tex = c;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[11], 11);
  return Tera_list_flg_get();
}

static inline void te_sprt_ft4(TE_FT4S *p, SPRT *pS) {
  setWH(p, pS->w, pS->h);
  p->ft4.tag = pS->tag;
  setRGB0(&p->ft4, pS->r0, pS->g0, pS->b0);
  p->ft4.code = pS->code;
  p->ft4.x0 = pS->x0;
  p->ft4.y0 = pS->y0;
  p->ft4.x1 = pS->x0 + pS->w;
  p->ft4.y1 = pS->y0;
  p->ft4.x2 = pS->x0;
  p->ft4.y2 = pS->y0 + pS->h;
  p->ft4.x3 = pS->x0 + pS->w;
  p->ft4.y3 = pS->y0 + pS->h;
  setUV0(&p->ft4, pS->u0, pS->v0);
  p->ft4.clut = pS->clut;
}

#pragma push
#pragma auto_inline off
long Tera_sprt_ft4_set(ushort Key, ushort Sub, SPRT *pS, ulong tpage, float z, ushort clut) {
  TE_FT4S *p;
  long tex;

  if (tpage != 0xFFFF) {
    if (clut == 0) {
      tex = tpage & 0x1F;
    } else {
      tex = Tera_tpage_tex_no(tpage);
    }
  }
  p = Tera_mem_alloc(sizeof(TE_FT4S));
  if (p == 0) {
    return -1;
  }
  p->flg = 2;
  te_sprt_ft4(p, pS);
  p->ft4.tpage = tpage;
  p->z = z;
  p->clut = clut;
  p->tex = tex;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[11], 11);
  return Tera_list_flg_get();
}
#pragma pop

long Tera_sprt_ft4_flg_set(ushort Key, ushort Sub, SPRT *pS, ulong tpage, float z, uchar flg) {
  TE_FT4S *p;
  long tex;

  if (tpage != 0xFFFF) {
    tex = Tera_tpage_tex_no(tpage);
  }
  p = Tera_mem_alloc(sizeof(TE_FT4S));
  if (p == 0) {
    return -1;
  }
  p->flg = flg;
  te_sprt_ft4(p, pS);
  p->ft4.tpage = tpage;
  p->z = z;
  p->clut = pS->clut;
  p->tex = tex;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[11], 11);
  return Tera_list_flg_get();
}

long Tera_ft4s_draw(void *pData) {
  static short x0, y0, x1, y1, x2, y2, x3, y3;
  static float fz2;
  static ushort tex_no;
  static float fz;
  static TE_FT4S *p;
  static ushort u0, u1, v0, v1, u2, u3, v2, v3;
  static GXT_TEX *tex;
  static DR_TPAGE *pTpage;
  static long tpage;
  static ushort first;
  static Vec eye, at;
  static TERA_CAMERA cam;
  static Mtx trans;
  static Mtx m;
  int h, w;

  p = pData;
  if (pData == 0) {
    return 0;
  }
  if (p->ft4.tpage == 0xFFFF) {
    pTpage = &Tera_tpage;
    tpage = (ushort)pTpage->code[0];
    p->tex = Tera_tpage_tex_no(tpage);
    p->ft4.tpage = tpage;
  }
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return 0;
  }
  first = 1;
  fz2 = fz = p->z;
  x0 = p->ft4.x0 * 2;
  y0 = p->ft4.y0 * 2;
  x1 = p->ft4.x1 * 2;
  y1 = p->ft4.y1 * 2;
  x2 = p->ft4.x2 * 2;
  y2 = p->ft4.y2 * 2;
  x3 = p->ft4.x3 * 2;
  y3 = p->ft4.y3 * 2;
  switch (p->flg) {
  case 1:
    u0 = p->ft4.u0;
    u1 = p->ft4.u1;
    u2 = p->ft4.u2;
    u3 = p->ft4.u3;
    v0 = p->ft4.v0;
    v1 = p->ft4.v1;
    v2 = p->ft4.v2;
    v3 = p->ft4.v3;
    break;
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
  case 7:
  case 8:
    u0 = p->ft4.u0;
    v0 = p->ft4.v0;
    u1 = u0 + p->w;
    v1 = v0;
    u2 = u0;
    v2 = v0 + p->h;
    u3 = u0 + p->w;
    v3 = v0 + p->h;
    break;
  }
  eye.x = 0.0f;
  eye.y = 0.0f;
  eye.z = 8192.0f;
  at.x = 0.0f;
  at.y = 0.0f;
  at.z = 0.0f;
  Tera_view_set(0, &cam, &eye, &at);
  if (first == 1) {
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(1, 9, 0, 4, 0);
    GXSetVtxAttrFmt(1, 13, 1, 2, 8);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  }
  tex_no = p->clut;
  Gxt_tex_set(tex, tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  if (first == 1) {
    GXSetNumTevStages(2);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 0, 0, 4);
    GXSetTevOp(0, 0);
    D_put_tev_set(1, 0xd);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetZMode(1, 7, 1);
    GXSetCullMode(0);
    GXSetZCompLoc(0);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
  }
  TE_fix_col(&p->ft4, p->ft4.tpage);
  if (p->ft4.code != 0xFF) {
    switch ((p->ft4.tpage >> 5) & 3) {
    case 0:
      p->ft4.code = 0x80;
      GXSetBlendMode(1, 4, 5, 15);
      switch (p->flg) {
      case 3:
        if (p->ft4.g0 == p->ft4.r0 && p->ft4.b0 == p->ft4.r0) {
          p->ft4.code = p->ft4.r0;
        }
        break;
      }
      break;
    case 1:
      p->ft4.code = 0xFF;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->ft4.code = 0xFF;
      GXSetBlendMode(3, 4, 5, 15);
      break;
    case 3:
      p->ft4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
    if (Tera_alpha_flg == 1) {
      p->ft4.code = Tera_alpha;
    }
  } else {
    p->ft4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  w = tex->w;
  h = tex->h;
  switch (tex->flags & 7) {
  case 0:
    w <<= 2;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 1:
    w <<= 1;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 2:
  default:
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0x100 : u0;
    u1 = u1 > 0xFF ? 0x100 : u1;
    u2 = u2 > 0xFF ? 0x100 : u2;
    u3 = u3 > 0xFF ? 0x100 : u3;
    v0 = v0 > 0xFF ? 0x100 : v0;
    v1 = v1 > 0xFF ? 0x100 : v1;
    v2 = v2 > 0xFF ? 0x100 : v2;
    v3 = v3 > 0xFF ? 0x100 : v3;
    break;
  }
  PSMTXTrans(trans, 0.0f, 0.0f, fz2);
  PSMTXConcat(cam.View, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(x1, y1);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(x3, y3);
  GXTexCoord2u16(u3, v3);
  GXPosition2f32(x2, y2);
  GXTexCoord2u16(u2, v2);
  return 0;
}

long Tera_g4_set(long Key, long Sub, POLY_G4 *pSrc, float f) {
  TE_G4 *p;

  p = Tera_mem_alloc(0x30);
  if (p == 0) {
    return -1;
  }
  p->g4 = *pSrc;
  p->z = f;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[14], 14);
  return Tera_list_flg_get();
}

static inline void TE_fix_rgbc(tpage, c)
  ushort tpage;
  uchar *c;
{
  c[0] = c[0] == 0 ? 0 : (c[0] < 0x80 ? c[0] * 2 : 0xFF);
  c[1] = c[1] == 0 ? 0 : (c[1] < 0x80 ? c[1] * 2 : 0xFF);
  c[2] = c[2] == 0 ? 0 : (c[2] < 0x80 ? c[2] * 2 : 0xFF);
  if (c[3] != 0xFF) {
    if (c[3] & 2) {
      switch ((tpage >> 5) & 3) {
      case 0:
        c[3] = 0x80;
        break;
      case 1:
        c[3] = 0x80;
        break;
      case 2:
        c[3] = 0x80;
        break;
      case 3:
        c[3] = 0xC0;
        break;
      }
    } else {
      c[3] = 0xFF;
    }
  }
}

long Tera_g4_draw(void *pData) {
  static float x0, y0, x1, y1, x2, y2, x3, y3;
  static TE_G4 *p;
  static DR_TPAGE *pTpage;
  static ushort tpage;
  static Mtx mtx;
  static Mtx trans;
  static Mtx m;

  p = pData;
  if (p == 0) {
    return 0;
  }
  pTpage = &Tera_tpage;
  tpage = pTpage->code[0];
  Tera_view_ortho(mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(0, 9, 0, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  p->g4.p1 = p->g4.code;
  p->g4.p2 = p->g4.code;
  p->g4.p3 = p->g4.code;
  TE_fix_rgbc(tpage, &p->g4.r0);
  TE_fix_rgbc(tpage, &p->g4.r1);
  TE_fix_rgbc(tpage, &p->g4.r2);
  TE_fix_rgbc(tpage, &p->g4.r3);
  if (p->g4.code != 0xFF) {
    switch ((tpage >> 5) & 3) {
    case 0:
      p->g4.code = 0x80;
      GXSetBlendMode(1, 4, 5, 15);
      break;
    case 1:
      p->g4.code = 0xFF;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->g4.code = 0xFF;
      GXSetBlendMode(3, 1, 1, 15);
      break;
    case 3:
      p->g4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
    if (Tera_alpha_flg == 1) {
      p->g4.code = Tera_alpha;
    }
  } else {
    p->g4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  p->g4.p1 = p->g4.code;
  p->g4.p2 = p->g4.code;
  p->g4.p3 = p->g4.code;
  GXSetZMode(1, 3, 1);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetNumChans(1);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = 0xFF;
    mat.g = 0xFF;
    mat.b = 0xFF;
    mat.a = p->g4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  x0 = p->g4.x0 * 2;
  y0 = p->g4.y0 * 2;
  x1 = p->g4.x1 * 2;
  y1 = p->g4.y1 * 2;
  x2 = p->g4.x2 * 2;
  y2 = p->g4.y2 * 2;
  x3 = p->g4.x3 * 2;
  y3 = p->g4.y3 * 2;
  PSMTXTrans(trans, 0.0f, 0.0f, p->z);
  PSMTXConcat(mtx, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 0, 4);
  GXPosition2f32(x0, y0);
  GXColor4u8(p->g4.r0, p->g4.g0, p->g4.b0, p->g4.code);
  GXPosition2f32(x1, y1);
  GXColor4u8(p->g4.r1, p->g4.g1, p->g4.b1, p->g4.p1);
  GXPosition2f32(x3, y3);
  GXColor4u8(p->g4.r3, p->g4.g3, p->g4.b3, p->g4.p3);
  GXPosition2f32(x2, y2);
  GXColor4u8(p->g4.r2, p->g4.g2, p->g4.b2, p->g4.p2);
  return 0;
}

long Tera_gt4s_set(long Key, long Sub, POLY_GT4 *pSrc, float f) {
  TE_GT4 *p;

  p = Tera_mem_alloc(sizeof(TE_GT4));
  if (p == 0) {
    return -1;
  }
  p->gt4 = *pSrc;
  p->f = f;
  p->clut = pSrc->clut;
  p->tex = Tera_tpage_tex_no(pSrc->tpage);
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[15], 15);
  return Tera_list_flg_get();
}

long Tera_gt4s_draw(void *pData) {
  static long tw, th;
  static short x0, y0, x1, y1, x2, y2, x3, y3;
  static float fz2;
  static ushort tex_no;
  static float fz;
  static TE_GT4 *p;
  static ushort u0, u1, v0, v1, u2, u3, v2, v3;
  static GXT_TEX *tex;
  static Vec eye, at;
  static TERA_CAMERA cam;
  static Mtx trans;
  static Mtx m;
  long w;
  p = pData;
  if (pData == 0) {
    return 0;
  }
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return 0;
  }
  fz2 = fz = p->f;
  x0 = p->gt4.x0 * 2;
  y0 = p->gt4.y0 * 2;
  x1 = p->gt4.x1 * 2;
  y1 = p->gt4.y1 * 2;
  x2 = p->gt4.x2 * 2;
  y2 = p->gt4.y2 * 2;
  x3 = p->gt4.x3 * 2;
  y3 = p->gt4.y3 * 2;
  u0 = p->gt4.u0;
  u1 = p->gt4.u1;
  u2 = p->gt4.u2;
  u3 = p->gt4.u3;
  v0 = p->gt4.v0;
  v1 = p->gt4.v1;
  v2 = p->gt4.v2;
  v3 = p->gt4.v3;
  eye.x = 0.0f;
  eye.y = 0.0f;
  eye.z = 8192.0f;
  at.x = 0.0f;
  at.y = 0.0f;
  at.z = 0.0f;
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 11, 1, 5, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  tex_no = p->clut;
  Gxt_tex_set(tex, tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  GXSetBlendMode(1, 4, 5, 0);
  GXSetZMode(1, 3, 1);
  GXSetCullMode(0);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  TE_fix_rgbc(p->gt4.tpage, &p->gt4.r0);
  TE_fix_rgbc(p->gt4.tpage, &p->gt4.r1);
  TE_fix_rgbc(p->gt4.tpage, &p->gt4.r2);
  TE_fix_rgbc(p->gt4.tpage, &p->gt4.r3);
  if (p->gt4.code != 0xFF) {
    switch ((p->gt4.tpage >> 5) & 3) {
    case 0:
      p->gt4.code = 0x80;
      GXSetBlendMode(1, 4, 5, 15);
      break;
    case 1:
      p->gt4.code = 0x80;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->gt4.code = 0x80;
      GXSetBlendMode(3, 4, 5, 15);
      break;
    case 3:
      p->gt4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
    if (Tera_alpha_flg == 1) {
      p->gt4.code = Tera_alpha;
    }
  } else {
    p->gt4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  p->gt4.p1 = p->gt4.code;
  p->gt4.p2 = p->gt4.code;
  p->gt4.p3 = p->gt4.code;
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    mat.r = p->gt4.r0;
    mat.g = p->gt4.g0;
    mat.b = p->gt4.b0;
    mat.a = p->gt4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  tw = tex->w;
  th = tex->h;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    if (tw < 0x100) {
      u0 = (u0 << 8) / tw;
      u1 = (u1 << 8) / tw;
      u2 = (u2 << 8) / tw;
      u3 = (u3 << 8) / tw;
    }
    if (th < 0x100) {
      v0 = (v0 << 8) / th;
      v1 = (v1 << 8) / th;
      v2 = (v2 << 8) / th;
      v3 = (v3 << 8) / th;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 1:
    tw <<= 1;
    if (tw < 0x100) {
      u0 = (u0 << 8) / tw;
      u1 = (u1 << 8) / tw;
      u2 = (u2 << 8) / tw;
      u3 = (u3 << 8) / tw;
    }
    if (th < 0x100) {
      v0 = (v0 << 8) / th;
      v1 = (v1 << 8) / th;
      v2 = (v2 << 8) / th;
      v3 = (v3 << 8) / th;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 2:
  default:
    u0 = p->gt4.u0;
    u1 = p->gt4.u1 + 1;
    u2 = p->gt4.u2;
    u3 = p->gt4.u3 + 1;
    v0 = p->gt4.v0;
    v1 = p->gt4.v1;
    v2 = p->gt4.v2 + 1;
    v3 = p->gt4.v3 + 1;
    w = tw;
    if (w < 0x100) {
      u0 = (u0 << 8) / tw;
      u1 = (u1 << 8) / tw;
      u2 = (u2 << 8) / tw;
      u3 = (u3 << 8) / tw;
    }
    if (th < 0x100) {
      v0 = (v0 << 8) / th;
      v1 = (v1 << 8) / th;
      v2 = (v2 << 8) / th;
      v3 = (v3 << 8) / th;
    }
    u0 = u0 > 0xFF ? 0x100 : u0;
    u1 = u1 > 0xFF ? 0x100 : u1;
    u2 = u2 > 0xFF ? 0x100 : u2;
    u3 = u3 > 0xFF ? 0x100 : u3;
    v0 = v0 > 0xFF ? 0x100 : v0;
    v1 = v1 > 0xFF ? 0x100 : v1;
    v2 = v2 > 0xFF ? 0x100 : v2;
    v3 = v3 > 0xFF ? 0x100 : v3;
    break;
  }
  PSMTXTrans(trans, 0.0f, 0.0f, fz2);
  PSMTXConcat(cam.View, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x0, y0);
  GXColor4u8(p->gt4.r0, p->gt4.g0, p->gt4.b0, p->gt4.code);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(x1, y1);
  GXColor4u8(p->gt4.r1, p->gt4.g1, p->gt4.b1, p->gt4.p1);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(x3, y3);
  GXColor4u8(p->gt4.r3, p->gt4.g3, p->gt4.b3, p->gt4.p3);
  GXTexCoord2u16(u3, v3);
  GXPosition2f32(x2, y2);
  GXColor4u8(p->gt4.r2, p->gt4.g2, p->gt4.b2, p->gt4.p2);
  GXTexCoord2u16(u2, v2);
  return 0;
}

static inline void te_abr_col(TE_POLY *p, POLY_FT4 *pS) {
  if (pS->r0 != 0) {
    p->ft4.r0 = pS->r0 * 2 - 1;
  }
  if (pS->g0 != 0) {
    p->ft4.g0 = pS->g0 * 2 - 1;
  }
  if (pS->b0 != 0) {
    p->ft4.b0 = pS->b0 * 2 - 1;
  }
}

static inline void te_abr_code(TE_POLY *p, POLY_FT4 *pS) {
  if (pS->code & 2) {
    switch (pS->tag & 0xF) {
    case 0:
      p->ft4.code = 0x80;
      break;
    case 2:
      p->ft4.code = 0x80;
      if (p->ft4.r0 == 0xFF) {
        p->ft4.code = 0;
        p->ft4.b0 = 0;
        p->ft4.g0 = 0;
        p->ft4.r0 = 0;
      } else {
        p->ft4.code = p->ft4.r0;
        p->ft4.b0 = 0;
        p->ft4.g0 = 0;
        p->ft4.r0 = 0;
      }
      break;
    default:
      p->ft4.code = 0xFF;
      break;
    }
  } else {
    p->ft4.code = 0xFF;
  }
}

long Tera_sprt_abr_set(long Key, long Sub, SPRT *pS, ushort tpage, float z, ushort clut) {
  TE_POLY *p;

  p = Tera_mem_alloc(sizeof(TE_POLY));
  if (p == 0) {
    return -1;
  }
  memset(p, 0, sizeof(TE_POLY));
  p->ft4.x0 = pS->x0 * 2;
  p->ft4.y0 = pS->y0 * 2;
  p->ft4.x1 = (pS->x0 + pS->w) * 2;
  p->ft4.y1 = pS->y0 * 2;
  p->ft4.x2 = pS->x0 * 2;
  p->ft4.y2 = (pS->y0 + pS->h) * 2;
  p->ft4.x3 = (pS->x0 + pS->w) * 2;
  p->ft4.y3 = (pS->y0 + pS->h) * 2;
  p->ft4.u0 = pS->u0;
  p->ft4.v0 = pS->v0;
  p->ft4.u1 = pS->u0 + pS->w - 1;
  p->ft4.v1 = pS->v0;
  p->ft4.u2 = pS->u0;
  p->ft4.v2 = pS->v0 + pS->h - 1;
  p->ft4.u3 = pS->u0 + pS->w - 1;
  p->ft4.v3 = pS->v0 + pS->h - 1;
  p->z = z;
  te_abr_col(p, (POLY_FT4 *)pS);
  p->ft4.clut = clut;
  p->ft4.tpage = tpage;
  te_abr_code(p, (POLY_FT4 *)pS);
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[1], 1);
  return Tera_list_flg_get();
}

long Tera_ft4_abr_set(long Key, long Sub, POLY_FT4 *pP, float z, ushort clut) {
  TE_POLY *p;

  p = Tera_mem_alloc(sizeof(TE_POLY));
  if (p == 0) {
    return -1;
  }
  memset(p, 0, sizeof(TE_POLY));
  p->ft4.x0 = pP->x0 * 2;
  p->ft4.y0 = pP->y0 * 2;
  p->ft4.x1 = pP->x1 * 2;
  p->ft4.y1 = pP->y1 * 2;
  p->ft4.x2 = pP->x2 * 2;
  p->ft4.y2 = pP->y2 * 2;
  p->ft4.x3 = pP->x3 * 2;
  p->ft4.y3 = pP->y3 * 2;
  p->ft4.u0 = pP->u0;
  p->ft4.v0 = pP->v0;
  p->ft4.u1 = pP->u1;
  p->ft4.v1 = pP->v1;
  p->ft4.u2 = pP->u2;
  p->ft4.v2 = pP->v2;
  p->ft4.u3 = pP->u3;
  p->ft4.v3 = pP->v3;
  p->z = z;
  te_abr_col(p, pP);
  p->ft4.clut = clut;
  p->ft4.tpage = pP->tpage;
  te_abr_code(p, pP);
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[1], 1);
  return Tera_list_flg_get();
}

long Tera_sprt_abr_draw(void *pData) {
  TE_POLY *p = pData;
  Mtx m;
  Mtx trans;
  long tw;
  float hw, hh;
  long th;
  ushort s0, s1, t0, t1;
  GXT_TEX *tex;

  if (p == 0) {
    return 0;
  }
  Tera_view_ortho(p->mtx);
  tex = Gxt_page_tbl[p->ft4.tpage & 0x7F];
  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  Gxt_tex_set(tex, p->ft4.clut, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};

    GXSetChanAmbColor(4, amb);
  }
  {
    GXColor mat;

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanMatColor(4, mat);
  }
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZMode(1, 3, 1);
  GXSetZCompLoc(0);
  GXSetCullMode(0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  hw = (p->ft4.x3 - p->ft4.x0) / 2.0f;
  hh = (p->ft4.y3 - p->ft4.y0) / 2.0f;
  tw = tex->w;
  th = tex->h;
  s0 = (p->ft4.u0 << 8) / tw;
  s1 = (p->ft4.u3 << 8) / tw;
  t0 = (p->ft4.v0 << 8) / th;
  t1 = (p->ft4.v3 << 8) / th;
  PSMTXTrans(trans, p->ft4.x0 + hw, p->ft4.y0 + hh, p->z);
  PSMTXConcat(p->mtx, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(-hw, -hh);
  GXTexCoord2u16(s0, t0);
  GXPosition2s16(hw, -hh);
  GXTexCoord2u16(s1, t0);
  GXPosition2s16(hw, hh);
  GXTexCoord2u16(s1, t1);
  GXPosition2s16(-hw, hh);
  GXTexCoord2u16(s0, t1);
  return 0;
}

long Tera_ft4_persp_draw(void *pData) {
  Mtx m;
  Mtx m2;
  Mtx trans;
  long w;
  u16 u0, u1, v0, v1;
  long ret;
  f32 fx0, fy0, fx1, fy2, fz;
  f32 hw, hh, cx, cy;
  long h;
  u16 tex_no;
  GXT_TEX *tex;
  TE_FT4P *p;

  ret = 0;
  p = pData;
  if (p == 0) {
    return ret;
  }
  Tera_view_cut_persp(p->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return ret;
  }
  tex_no = 0;
  tex_no |= ((tex->x >> 4) & 0x3F) + (p->tex_no & 0x3F);
  tex_no |= ((tex->y << 6) & 0x7FC0) + (p->tex_no & 0x7FC0);
  Gxt_tex_set(tex, tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetCullMode(0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  fx0 = -1.0 * p->ft4.x0;
  fy0 = -1.0 * p->ft4.y0;
  fx1 = -1.0 * p->ft4.x1;
  fy2 = -1.0 * p->ft4.y2;
  fz = (double)p->z;
  hw = (fx1 - fx0) / 2.0;
  hh = (fy2 - fy0) / 2.0;
  if (0.0f > hw) {
    hw *= -1.0;
    cx = fx0 - hw;
  } else {
    cx = fx0 + hw;
  }
  if (0.0f > hh) {
    hh *= -1.0;
    cy = fy0 - hh;
  } else {
    cy = fy0 + hh;
  }
  w = tex->w << 1;
  h = tex->h;
  if ((tex->flags & 7) == 0) {
    w <<= 1;
  }
  u0 = (p->ft4.u0 << 8) / w;
  u1 = (p->ft4.u3 << 8) / w;
  v0 = (p->ft4.v0 << 8) / h;
  v1 = (p->ft4.v3 << 8) / h;
  PSMTXIdentity(trans);
  PSMTXTrans(trans, cx, cy, fz);
  PSMTXConcat(p->mtx, trans, m);
  PSMTXIdentity(m2);
  m2[0][3] = m[0][3];
  m2[1][3] = m[1][3];
  m2[2][3] = m[2][3];
  GXLoadPosMtxImm(m2, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(-hw, hh);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(hw, hh);
  GXTexCoord2u16(u1, v0);
  GXPosition2f32(hw, -hh);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(-hw, -hh);
  GXTexCoord2u16(u0, v1);
  return ret;
}

long Tera_gt4_draw(void *pData) {
  TE_POLY *p = pData;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;
  short x0, y0, x1, y1, x2, y2, x3, y3;
  short hw, hh, cx, cy;
  long tw, th;
  ushort u0, u3, v0, v3;
  GXT_TEX *tex;

  if (p == 0) {
    return 0;
  }
  Tera_view_ortho(p->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 11, 1, 5, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (tex != Tera_tex_get(p->tex)) {
    return 0;
  }
  Gxt_tex_set(tex, p->tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetCullMode(0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  hw = (p->gt4.x1 * 2 - p->gt4.x0 * 2) / 2;
  hh = (p->gt4.y2 * 2 - p->gt4.y0 * 2) / 2;
  cx = p->gt4.x0 * 2 + hw;
  cy = p->gt4.y0 * 2 + hh;
  x0 = p->gt4.x0 * 2 - cx;
  y0 = p->gt4.y0 * 2 - cy;
  x1 = p->gt4.x1 * 2 - cx;
  y1 = p->gt4.y1 * 2 - cy;
  x2 = p->gt4.x2 * 2 - cx;
  y2 = p->gt4.y2 * 2 - cy;
  x3 = p->gt4.x3 * 2 - cx;
  y3 = p->gt4.y3 * 2 - cy;
  tw = tex->w;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  th = tex->h;
  u0 = (p->gt4.u0 << 8) / (tw - 1);
  u3 = (p->gt4.u3 << 8) / (tw - 1);
  v0 = (p->gt4.v0 << 8) / (th - 1);
  v3 = (p->gt4.v3 << 8) / (th - 1);
  MTXRotRad(rot, 'z', 0.0f);
  PSMTXTrans(trans, cx, cy, p->z);
  PSMTXScale(scale, 1.0f, 1.0f, 1.0f);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(m, p->mtx, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(x0, y0);
  GXColor4u8(p->gt4.r0, p->gt4.g0, p->gt4.b0, p->gt4.code);
  GXTexCoord2u16(u0, v0);
  GXPosition2s16(x1, y1);
  GXColor4u8(p->gt4.r1, p->gt4.g1, p->gt4.b1, p->gt4.code);
  GXTexCoord2u16(u3, v0);
  GXPosition2s16(x3, y3);
  GXColor4u8(p->gt4.r3, p->gt4.g3, p->gt4.b3, p->gt4.code);
  GXTexCoord2u16(u3, v3);
  GXPosition2s16(x2, y2);
  GXColor4u8(p->gt4.r2, p->gt4.g2, p->gt4.b2, p->gt4.code);
  GXTexCoord2u16(u0, v3);
  return 0;
}

long Tera_ft4_draw(void *pData) {
  TE_POLY *p = pData;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;
  GXT_TEX *tex;
  short x0, y0, x1, y1, x2, y2, x3, y3;
  short hw, hh, cx, cy;
  long tw;
  ushort u0, u1, v0, v1;

  if (p == 0) {
    return 0;
  }
  Tera_view_ortho(p->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return 0;
  }
  Gxt_tex_set(tex, p->tex_no, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  hw = (p->ft4.x1 * 2 - p->ft4.x0 * 2) / 2;
  hh = (p->ft4.y2 * 2 - p->ft4.y0 * 2) / 2;
  cx = p->ft4.x0 * 2 + hw;
  cy = p->ft4.y0 * 2 + hh;
  x0 = p->ft4.x0 * 2 - cx;
  y0 = p->ft4.y0 * 2 - cy;
  x1 = p->ft4.x1 * 2 - cx;
  y1 = p->ft4.y1 * 2 - cy;
  x2 = p->ft4.x2 * 2 - cx;
  y2 = p->ft4.y2 * 2 - cy;
  x3 = p->ft4.x3 * 2 - cx;
  y3 = p->ft4.y3 * 2 - cy;
  tw = tex->w;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  u0 = (p->ft4.u0 << 8) / tw;
  u1 = (p->ft4.u3 << 8) / tw;
  v0 = (p->ft4.v0 << 8) / tex->h;
  v1 = (p->ft4.v3 << 8) / tex->h;
  MTXRotRad(rot, 'z', 0.0f);
  PSMTXTrans(trans, cx, cy, p->z);
  PSMTXScale(scale, 1.0f, 1.0f, 1.0f);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(p->mtx, m, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2s16(x1, y1);
  GXTexCoord2u16(u1, v0);
  GXPosition2s16(x3, y3);
  GXTexCoord2u16(u1, v1);
  GXPosition2s16(x2, y2);
  GXTexCoord2u16(u0, v1);
  return 0;
}

long Tera_ft4_ortho_draw(void *pData) {
  long ret = 0;
  TE_POLY *p = pData;
  GXT_TEX *tex;
  Mtx m2;
  Mtx m;
  Mtx rot;
  Mtx scale;
  long th;
  f32 ex, ey, ez;
  float x0, y0, x1, y1, x2, y2, x3, y3;
  long tw;
  u16 s0, s1, t0, t1;

  if (p == 0) {
    return ret;
  }
  Tera_view_cut_ortho(p->mtx);
  Tera_cut_at_get(&ex, &ey, &ez);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 1, 4, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return ret;
  }
  Gxt_tex_set(tex, p->tex_no * 100, 0, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->ft4.r0;
    mat.g = p->ft4.g0;
    mat.b = p->ft4.b0;
    mat.a = p->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetCullMode(0);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 0);
  D_put_tev_set(1, 0xd);
  x0 = p->ft4.x0 * 2 - 1;
  y0 = p->ft4.y0 * 2 - 1;
  x1 = p->ft4.x1 * 2 - 1;
  y1 = p->ft4.y1 * 2 - 1;
  x2 = p->ft4.x2 * 2 - 1;
  y2 = p->ft4.y2 * 2 - 1;
  x3 = p->ft4.x3 * 2 - 1;
  y3 = p->ft4.y3 * 2 - 1;
  ex *= -1.0;
  ey *= -1.0;
  tw = tex->w;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  th = tex->h;
  s0 = (p->ft4.u0 << 8) / tw;
  s1 = (p->ft4.u3 << 8) / tw;
  t0 = (p->ft4.v0 << 8) / th;
  t1 = (p->ft4.v3 << 8) / th;
  PSMTXIdentity(m);
  MTXRotRad(rot, 'z', 0.0f);
  PSMTXScale(scale, 1.0f, 1.0f, 1.0f);
  PSMTXIdentity(m2);
  m2[0][3] = m[0][3];
  m2[1][3] = m[1][3];
  m2[2][3] = m[2][3];
  GXLoadPosMtxImm(m2, 0);
  GXBegin(0x80, 1, 4);
  GXPosition3f32(x0, y0, 0.0f);
  GXTexCoord2u16(s0, t0);
  GXPosition3f32(x1, y1, 0.0f);
  GXTexCoord2u16(s1, t0);
  GXPosition3f32(x3, y3, 0.0f);
  GXTexCoord2u16(s1, t1);
  GXPosition3f32(x2, y2, 0.0f);
  GXTexCoord2u16(s0, t1);
  return ret;
}

long Tera_sprt_set(short a, short b, SPRT *pSp, float z, short d, float e, uchar tex, ushort f) {
  TE_SPRF *p;

  p = Tera_mem_alloc(sizeof(TE_SPRF));
  if (p == 0) {
    return -1;
  }
  p->x = (pSp->x0 << 1) + pSp->w;
  p->y = (pSp->y0 << 1) + pSp->h;
  p->z = z;
  p->r = 0;
  p->g = 0;
  p->b = 0;
  if (pSp->r0) {
    p->r = pSp->r0 * 2 - 1;
  }
  if (pSp->g0) {
    p->g = pSp->g0 * 2 - 1;
  }
  if (pSp->b0) {
    p->b = pSp->b0 * 2 - 1;
  }
  p->a = pSp->code;
  setWH(p, pSp->w * 2, pSp->h * 2);
  p->rot = d;
  p->scale = e;
  p->tex = tex;
  setUV0(p, pSp->u0, pSp->v0);
  p->u1 = pSp->u0 + pSp->w;
  p->v1 = pSp->v0 + pSp->h;
  p->tex_no = f;
  Tera_list_entry(a, b, p, TE_work.pFunc[0], 0);
  return Tera_list_flg_get();
}

long Tera_sprt_draw(void *pData) {
  static long tw, th;
  static float hw, hh;
  static TE_SPRF *p;
  static ushort s0, s1, t0, t1;
  static GXT_TEX *tex;
  static long ret;
  static ushort first = 1;
  static Mtx trans;
  static Mtx m;

  ret = 0;
  p = pData;
  if (pData == 0) {
    return 0;
  }
  tex = Tera_tex_get(p->tex);
  if (tex == 0) {
    return ret;
  }
  first = 1;
  Tera_view_ortho(p->mtx);
  if (first == 1) {
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(1, 9, 0, 3, 0);
    GXSetVtxAttrFmt(1, 13, 1, 2, 8);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  }
  if (Gxt_tex_set(tex, p->tex_no, 0, 0) == 0) {
    return ret;
  }
  GXInitTexObjLOD(tex->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  if (first == 1) {
    GXSetNumTevStages(2);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 0, 0, 4);
    GXSetTevOp(0, 0);
    D_put_tev_set(1, 0xd);
    GXSetZMode(1, 3, 1);
    GXSetCullMode(0);
    GXSetZCompLoc(0);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
  }
  GXSetBlendMode(1, 4, 5, 15);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};

    GXSetChanAmbColor(4, amb);
  }
  GXSetChanMatColor(4, *(GXColor *)&p->r);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  tw = tex->w;
  th = tex->h;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  s0 = (p->u0 << 8) / tw;
  s1 = (p->u1 << 8) / tw;
  t0 = (p->v0 << 8) / th;
  t1 = (p->v1 << 8) / th;
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXConcat(p->mtx, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(-hw, -hh);
  GXTexCoord2u16(s0, t0);
  GXPosition2s16(hw, -hh);
  GXTexCoord2u16(s1, t0);
  GXPosition2s16(hw, hh);
  GXTexCoord2u16(s1, t1);
  GXPosition2s16(-hw, hh);
  GXTexCoord2u16(s0, t1);
  return ret;
}

long Tera_quad_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r,
                   uchar g, uchar b, uchar a, uchar tex) {
  TE_QUAD *p;

  p = Tera_mem_alloc(sizeof(TE_QUAD));
  if (p == 0) {
    return -1;
  }
  p->x = x;
  p->y = y;
  p->z = z;
  p->r = r;
  p->g = g;
  p->b = b;
  p->a = a;
  setWH(p, w, h);
  p->d = d;
  p->s = s;
  p->tex = tex;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[2], 2);
  return Tera_list_flg_get();
}

long Tera_quad_draw(void *pData) {
  long ret = 0;
  TE_QUAD *p = pData;
  float hw, hh;
  u16 s, t;
  Vec eye;
  Vec at;
  TERA_CAMERA cam;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;

  if (p == 0) {
    return ret;
  }
  Tera_eye_get(&eye.x, &eye.y, &eye.z);
  Tera_at_get(&at.x, &at.y, &at.z);
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (Tera_tex_get(p->tex) == 0) {
    return ret;
  }
  Gxt_tex_set(Tera_tex_get(p->tex), 4, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetNumTevStages(2);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOrder(1, 0, 0, 4);
  GXSetTevOp(0, 3);
  D_put_tev_set(1, 0xd);
  GXSetCullMode(0);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  PSMTXIdentity(m);
  PSMTXIdentity(trans);
  MTXRotRad(rot, 'z', 0.017453292f * p->d);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->s, p->s, p->s);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(m, cam.View, m);
  GXLoadPosMtxImm(m, 0);
  s = 0x100;
  t = 0x100;
  GXBegin(0x80, 1, 4);
  GXPosition2s16(-hw, -hh);
  GXTexCoord2u16(0, 0);
  GXPosition2s16(hw, -hh);
  GXTexCoord2u16(s, 0);
  GXPosition2s16(hw, hh);
  GXTexCoord2u16(s, t);
  GXPosition2s16(-hw, hh);
  GXTexCoord2u16(0, t);
  return ret;
}

long Tera_fill_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r,
                   uchar g, uchar b, uchar a) {
  TE_QUAD *p;

  p = Tera_mem_alloc(sizeof(TE_FILL));
  if (p == 0) {
    return -1;
  }
  p->x = x;
  p->y = y;
  p->z = z;
  p->r = r;
  p->g = g;
  p->b = b;
  p->a = a;
  setWH(p, w, h);
  p->d = d;
  p->s = s;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[8], 8);
  return Tera_list_flg_get();
}

long Tera_fill_draw(void *pData) {
  long ret = 0;
  TE_QUAD *p = pData;
  float hw, hh;
  Mtx cam;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;

  if (p == 0) {
    return ret;
  }
  Tera_view_ortho(cam);
  GXSetVtxAttrFmt(0, 9, 1, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  D_put_blend_set(0x25, 0);
  GXSetZCompLoc(0);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  MTXRotRad(rot, 'z', 0.017453292f * p->d);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->s, p->s, p->s);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(cam, m, m);
  GXLoadPosMtxImm(m, 0);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXBegin(0x80, 0, 4);
  GXWGFifo.f32 = -hw;
  GXWGFifo.f32 = -hh;
  GXWGFifo.f32 = 0.0f;
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXWGFifo.f32 = hw;
  GXWGFifo.f32 = -hh;
  GXWGFifo.f32 = 0.0f;
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXWGFifo.f32 = hw;
  GXWGFifo.f32 = hh;
  GXWGFifo.f32 = 0.0f;
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXWGFifo.f32 = -hw;
  GXWGFifo.f32 = hh;
  GXWGFifo.f32 = 0.0f;
  GXColor4u8(p->r, p->g, p->b, p->a);
  return ret;
}

long Tera_tile_set(long Key, long Sub, TILE *pSrc, float f) {
  TE_TILEF *p;

  p = Tera_mem_alloc(sizeof(TE_TILEF));
  if (p == 0) {
    return -1;
  }
  p->tile = *pSrc;
  p->z = f;
  Tera_list_entry(Key, Sub, p, TE_work.pFunc[12], 12);
  return Tera_list_flg_get();
}

long Tera_tile_draw(void *pData) {
  long tpage;
  TE_TILEF *p = pData;
  TERA_CAMERA cam;
  Mtx m;
  Mtx trans;
  Vec eye;
  Vec at;
  float x, y, w, h;

  if (p == 0) {
    return 0;
  }
  tpage = (ushort)Tera_tpage.code[0];
  eye.x = 0.0f;
  eye.y = 0.0f;
  eye.z = 8192.0f;
  at.x = 0.0f;
  at.y = 0.0f;
  at.z = 0.0f;
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 11, 1, 5, 0);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  GXSetZMode(1, 3, 1);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  TE_fix_col((POLY_FT4 *)&p->tile, tpage);
  if (p->tile.code != 0xFF) {
    switch ((tpage >> 5) & 3) {
    case 0:
      p->tile.code = 0x80;
      GXSetBlendMode(1, 4, 5, 15);
      break;
    case 1:
      p->tile.code = 0xFF;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->tile.code = 0xFF;
      GXSetBlendMode(3, 1, 1, 15);
      break;
    case 3:
      p->tile.code = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
  } else {
    p->tile.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->tile.r0;
    mat.g = p->tile.g0;
    mat.b = p->tile.b0;
    mat.a = p->tile.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  w = 2.0f * p->tile.w;
  h = 2.0f * p->tile.h;
  x = p->tile.x0 * 2.0;
  y = p->tile.y0 * 2.0;
  PSMTXTrans(trans, 0.0f, 0.0f, p->z);
  PSMTXConcat(cam.View, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x, y);
  GXColor4u8(p->tile.r0, p->tile.g0, p->tile.b0, p->tile.code);
  GXPosition2f32(x + w, y);
  GXColor4u8(p->tile.r0, p->tile.g0, p->tile.b0, p->tile.code);
  GXPosition2f32(x + w, y + h);
  GXColor4u8(p->tile.r0, p->tile.g0, p->tile.b0, p->tile.code);
  GXPosition2f32(x, y + h);
  GXColor4u8(p->tile.r0, p->tile.g0, p->tile.b0, p->tile.code);
  return 0;
}

long Tera_box_draw(void *pData) {
  TE_QUAD *p = pData;
  Mtx cam;
  Mtx m;
  Mtx trans;
  float hw, hh;
  float y0, x0, x1, y1;
  uchar r, g, b, a;

  if (p == 0) {
    return 0;
  }
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  x0 = p->x - hw;
  y0 = p->y - hh;
  x1 = p->x + hw;
  y1 = p->y + hh;
  r = p->r;
  g = p->g;
  b = p->b;
  a = p->a;
  Tera_view_ortho(cam);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(0, 9, 0, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  D_put_blend_set(0x24, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetLineWidth(10, 5);
  GXSetPointSize(10, 5);
  PSMTXTrans(trans, 0.0f, 0.0f, p->z);
  PSMTXConcat(cam, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x0, y0);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x1, y0);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x0, y0);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x0, y1);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x1, y1);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x1, y0);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x1, y1);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x0, y1);
  GXColor4u8(r, g, b, a);
  return 0;
}

long Tera_line_set(LINE_G2 *pSrc, ushort Sub, float f) {
  TE_LINEF *p;

  p = Tera_mem_alloc(sizeof(TE_LINEF));
  if (p == 0) {
    return -1;
  }
  p->line = *pSrc;
  p->f = f;
  p->n = 12;
  Tera_list_entry(5, Sub, p, TE_work.pFunc[10], 10);
  return Tera_list_flg_get();
}

long Tera_line_f2_set(TE_LINE_SRC *pSrc, ushort Sub, float f) {
  TE_LINE *p;

  p = Tera_mem_alloc(sizeof(TE_LINE));
  if (p == 0) {
    return -1;
  }
  p->v = pSrc->v;
  p->Col0[0] = pSrc->Col[0];
  p->Col0[1] = pSrc->Col[1];
  p->Col0[2] = pSrc->Col[2];
  p->Col0[3] = pSrc->Col[3];
  p->Col1[0] = pSrc->Col[0];
  p->Col1[1] = pSrc->Col[1];
  p->Col1[2] = pSrc->Col[2];
  p->Col1[3] = pSrc->Col[3];
  setXY0(p, pSrc->x0, pSrc->y0);
  p->x1 = pSrc->x1;
  p->y1 = pSrc->y1;
  p->f = f;
  p->n = 12;
  Tera_list_entry(5, Sub, p, TE_work.pFunc[10], 10);
  return Tera_list_flg_get();
}

static inline void TE_line_col(TE_LINE *p, long tpage) {
  if (p->Col0[3] != 0xFF) {
    if (p->Col0[3] & 2) {
      switch ((tpage >> 5) & 3) {
      case 0:
        p->Col0[3] = 0x80;
        break;
      case 1:
        p->Col0[3] = 0x80;
        break;
      case 2:
        p->Col0[3] = 0x80;
        break;
      case 3:
        p->Col0[3] = 0xC0;
        break;
      }
    } else {
      p->Col0[3] = 0xFF;
    }
  }
}

long Tera_line_draw(void *pData) {
  TE_LINE *p = pData;
  TERA_CAMERA cam;
  Mtx trans;
  Mtx m;
  Vec eye;
  Vec at;
  float x0, y0, x1, y1;
  uchar r, g, b, a;

  if (p == 0) {
    return 0;
  }
  eye.x = 0.0f;
  eye.y = 0.0f;
  eye.z = 8192.0f;
  at.x = 0.0f;
  at.y = 0.0f;
  at.z = 0.0f;
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(0, 9, 0, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  TE_line_col(p, p->v << 5);
  if (p->Col0[3] != 0xFF) {
    switch (p->v & 3) {
    case 0:
      p->Col0[3] = 0x80;
      GXSetBlendMode(1, 4, 5, 15);
      break;
    case 1:
      p->Col0[3] = 0xFF;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    case 2:
      p->Col0[3] = 0xFF;
      GXSetBlendMode(3, 1, 1, 15);
      break;
    case 3:
      p->Col0[3] = 0x40;
      GXSetBlendMode(1, 4, 1, 15);
      break;
    }
  } else {
    p->Col0[3] = 0xFF;
    GXSetBlendMode(0, 1, 1, 15);
  }
  GXSetZMode(1, 3, 1);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetNumChans(1);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = p->Col0[0];
    mat.g = p->Col0[1];
    mat.b = p->Col0[2];
    mat.a = p->Col0[3];
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  GXSetLineWidth((uchar)p->n, 5);
  GXSetPointSize((uchar)p->n, 5);
  x0 = p->x0;
  y0 = p->y0;
  x1 = p->x1;
  y1 = p->y1;
  r = p->Col0[0];
  g = p->Col0[1];
  b = p->Col0[2];
  a = p->Col0[3];
  PSMTXTrans(trans, 0.0f, 0.0f, p->f);
  PSMTXConcat(cam.View, trans, m);
  GXLoadPosMtxImm(m, 0);
  GXSetBlendMode(1, 4, 5, 15);
  if (x0 == x1 && y0 == y1) {
    GXBegin(0xb8, 0, 1);
    GXPosition2f32(x0, y0);
    GXColor4u8(r, g, b, a);
  } else {
    GXBegin(0xb0, 0, 2);
    GXPosition2f32(x0, y0);
    GXColor4u8(r, g, b, a);
    GXPosition2f32(x1, y1);
    GXColor4u8(r, g, b, a);
  }
  return 0;
}

void *Tera_prepass_set(long n) {
  long i;
  long *p;

  if (n >= 4) {
    n = 3;
  }
  if (n < 0) {
    if (n == -1) {
      for (i = 0; i < 4; i++) {
        p = Tera_mem_alloc(0x10);
        p[0] = p[1] = 0;
        p[2] = p[3] = 0;
        Tera_list_entry(i + 5, 0x400, p, TE_work.pFunc[19], 19);
        Tera_prepass[i] = p;
      }
    } else {
      Tera_prepass[0] = 0;
      Tera_prepass[1] = 0;
      Tera_prepass[2] = 0;
      Tera_prepass[3] = 0;
    }
  } else {
    return Tera_prepass[n];
  }
  return 0;
}

long Tera_model_set(long n, long z, long a, long b, long c) {
  TE_CALL *p;
  TE_CHAIN *q;

  p = Tera_mem_alloc(sizeof(TE_CALL));
  p->a = a;
  p->b = b;
  p->c = c;
  p->n = n;
  p->z = z;
  z >>= 5;
  if (z >= 0x401) {
    z = 0x400;
  }
  Tera_list_entry(n + 5, z, p, TE_work.pFunc[16], 16);
  q = Tera_prepass_set(n);
  if (q != 0) {
    if (q->pTop0 == 0) {
      q->pEnd0 = p;
      q->pTop0 = p;
    } else {
      q->pEnd0->pNext = p;
      q->pEnd0 = p;
    }
    p->pNext = 0;
  }
  return 0;
}

long Tera_om_set(long n, long z, long a, long b) {
  TE_CALL *p;
  TE_CHAIN *q;

  p = Tera_mem_alloc(sizeof(TE_CALL));
  p->a = a;
  p->b = b;
  p->c = 0;
  p->n = n;
  p->z = z;
  z >>= 5;
  if (z >= 0x401) {
    z = 0x400;
  }
  Tera_list_entry(n + 5, z, p, TE_work.pFunc[17], 17);
  q = Tera_prepass_set(n);
  if (q != 0) {
    if (q->pTop1 == 0) {
      q->pEnd1 = p;
      q->pTop1 = p;
    } else {
      q->pEnd1->pNext = p;
      q->pEnd1 = p;
    }
    p->pNext = 0;
  }
  return 0;
}

void Tera_mode_reset_set(long Key, long Sub) {
  SPRT s;
  DR_TPAGE dr;

  SetSprt(&s);
  s.b0 = s.g0 = s.r0 = 1;
  SetSemiTrans(&s, 1);
  setXY0(&s, 640, 240);
  setUV0(&s, 0, 60);
  setWH(&s, 1, 1);
  s.clut = 0x7811;
  Tera_sprt_ft4_set(Key, Sub, &s, 0xFFFF, 100.0f, 0x7811);
  SetDrawTPage(&dr, 0, 0, GetTPage(0, 0, 0x380, 0x100));
  Tera_tpage_set(Key, Sub, &dr);
}

void Tera_ent_init(void) {
  ulong i;

  for (i = 0; i < 32; i++) {
    ((TE_SLOT40 *)TE_ent)[i].a = 0;
    ((TE_SLOT40 *)TE_ent)[i].v = 0;
    ((TE_SLOT40 *)TE_ent)[i].c = 0;
    ((TE_SLOT40 *)TE_ent)[i].d = 0;
    ((TE_SLOT40 *)TE_ent)[i].b = 0;
  }
}
