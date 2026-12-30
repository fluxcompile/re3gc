#include "types.h"
#include "game_work.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gxt.h"
#include "heap.h"
#include "msl_func.h"
#include "os_func.h"
#include "system.h"
#include "snd_load.h"
#include "tera.h"
#include "main.h"
#include "shi_han.h"
#include "shi_tsk.h"
#include "d_put.h"
#include "tera_view.h"

/* GX texture and TLUT manager: TIM loading, VRAM pages, the TLUT cache and the TLUT list. */

static char tmd_rcsid[] = "$Id: tmd.c,v 1.1.1.1 2002/10/30 12:34:57 kawachi Exp $";

typedef struct GXT_TLUT {
  unsigned short a;       /* 0x00: used, 1-based index in the pool */
  unsigned short id;
  unsigned short fmt, sz; /* 0x04: VRAM position */
  unsigned short w, h;
  unsigned short *buf;    /* 0x0C */
  void *tlut;             /* 0x10 */
  struct GXT_LIST *node;  /* 0x14 */
  ulong TlutObj[3];
} GXT_TLUT;

typedef struct GXT_LIST {
  struct GXT_LIST *a;
  struct GXT_LIST *prev;
  struct GXT_LIST *next;
  GXT_TLUT *c;
} GXT_LIST;

/* A queued 4-bit pixel index swap: a becomes b. */
typedef struct {
  long a, b;
} GXT_RECT_ENT;

typedef struct { ulong x0, x1, y0, y1; } GXT_AREA;

/* The header in front of a CLUT handed to Gxt_clut_load (big-endian). */
typedef struct {
  ulong size;
  unsigned short x, y, w, h;
} GXT_CLUT_HEAD;

typedef struct {
  long type;
  long x, y, w, h;
} GXT_RECT_CMD;

/* A TIM's header and image block header, read from little-endian data. */
typedef struct {
  ulong id, flag;
  ulong size;
  unsigned short x, y, w, h;
} GXT_TIM_HEAD;

unsigned short Gxt_pix_shift_tbl[8] = {2, 1, 0, 0, 0, 1, 2, 0};
/* Work buffers a TIM can be decoded into instead of the heap (flag 0x20). */
ulong *Gxt_buf_tbl[4] = {0, 0, 0, 0};

/* Color correction of the 5-bit red, green and blue values. */
static uchar Gxt_r_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};
static uchar Gxt_g_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
};
static uchar Gxt_b_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};
static float Ambient_scale[4] = {1.0f, 1.0f, 1.0f, 0.0f};

GXT_TEX *Gxt_page_tbl[64];
/* TLUT cache: next slot to replace, loaded TLUTs and their keys. */
static GXT_TLUT *Gxt_tlut_cache[8];
static unsigned short Gxt_tlut_x[8];
static unsigned short Gxt_tlut_y[8];
GXT_RECT_ENT Gxt_pix_swap_tbl[16];
/* Debug records of the last headers; only written. */
GXT_TIM_HEAD *Dbg_tim[10];
GXT_CLUT_HEAD *Dbg_clut[10];
GXT_LIST Gxt_list_buf[0x910];

static ulong Gxt_tlut_next;
GXT_TEX *pGxt_page_buf = 0;
GXT_LIST *pGxt_list = 0;
long Gxt_tex_id = 0;
unsigned short Gxt_clut_x = 0;
unsigned short Gxt_clut_y = 0;
GXT_TEX *pGxt_tex = 0;
GXT_TLUT *pGxt_tlut = 0;
uchar *pGxt_tlut_buf = 0;
long Gxt_image_id = 0;
long Gxt_pix_swap_cnt = 0;

long Gxt_tlut_free(GXT_TLUT *p);

long Gxt_tim_load(long Tim, long Tlut, long Flg, short Attr);
void Gxt_vram_put(GXT_TEX **ppTex, GXT_TEX *p, unsigned short *pOut);
void Gxt_page_put(GXT_TEX *pDst, GXT_TEX *pSrc, GXT_AREA *pArea, long No);
long Gxt_tex_free(GXT_TEX *p);
GXT_TLUT *Gxt_tlut_set(uchar *p, unsigned short No, short Attr, long Small);
void Gxt_image_load(long mode, uchar *pix, long x, long y, long w, long h);
void Gxt_clut_load(unsigned long a, char *b, short s);
GXT_LIST *Gxt_list_add(GXT_LIST *p);
void Gxt_list_init(void);
long Gxt_tlut_free_all(void);
void Gxt_image_clut_load(long a, long x, long y, long w, long h);
void Gxt_list_clear(GXT_LIST *p);
GXT_LIST *Gxt_list_del(GXT_LIST *p);
void Gxt_list_free(GXT_LIST *p);

uchar *Gxm_light_tbl_get(long n) {
  switch (n) {
  default:
    return Gxt_r_tbl;
  case 1:
    return Gxt_g_tbl;
  case 2:
    return Gxt_b_tbl;
  }
}

float *Gxm_amb_scale_get(long n) {
  switch (n) {
  default:
    return &Ambient_scale[0];
  case 1:
    return &Ambient_scale[1];
  case 2:
    return &Ambient_scale[2];
  }
}

/* Allocates the texture, TLUT and VRAM page pools. */
long Gxt_init(long Tlut) {
  long i;
  ulong j;
  long Size0, Size1;
  uchar *p;
  GXT_TEX *pTex;
  GXT_TLUT *pTlut;
  Gxt_list_init();
  Gxt_buf_tbl[0] = (ulong *)Load_buf;
  Gxt_buf_tbl[1] = (ulong *)Bg_tex_buf;
  Gxt_buf_tbl[2] = (ulong *)Load_buf;
  Gxt_buf_tbl[3] = (ulong *)Load_buf;
  pGxt_tex = Sys_heap_alloc(&Sys_heap, 0x4000);
  if (!pGxt_tex) return 0;
  for (j = 0, pTex = pGxt_tex; j < 0x100; pTex++, j++) pTex->a = 0;
  DCStoreRange(pGxt_tex, 0x4000);
  pGxt_tlut = Sys_heap_alloc(&Sys_heap, 0x12000);
  pGxt_tlut_buf = Sys_heap_alloc(&Sys_heap, 0x10000);
  if (!pGxt_tlut || !pGxt_tlut_buf) {
    if (pGxt_tlut) {
      Sys_heap_free(&Sys_heap, pGxt_tlut);
      pGxt_tlut = 0;
    }
    if (pGxt_tlut_buf) {
      Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
      pGxt_tlut_buf = 0;
    }
    return 0;
  }
  for (j = 0, pTlut = pGxt_tlut; j < 0x800; pTlut++, j++) pTlut->a = 0;
  DCStoreRange(pGxt_tlut, 0x12000);
  Size0 = (0x100 >> Gxt_pix_shift_tbl[0]) * 0x100 * 2;
  Size1 = (0x100 >> Gxt_pix_shift_tbl[1]) * 0x100 * 2;
  pGxt_page_buf = Sys_heap_alloc(&Sys_heap, 0x1000);
  if (!pGxt_page_buf) {
    Sys_heap_free(&Sys_heap, pGxt_tex);
    pGxt_tex = 0;
    Sys_heap_free(&Sys_heap, pGxt_tlut);
    pGxt_tlut = 0;
    Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
    pGxt_tlut_buf = 0;
    return 0;
  }
  for (p = (uchar *)pGxt_page_buf, i = 0; i < 32; i++) {
    Gxt_page_tbl[i] = (GXT_TEX *)p;
    p += 0x20;
    Gxt_page_tbl[i]->a = 0x10;
    Gxt_page_tbl[i]->flags = 8;
    Gxt_page_tbl[i]->size = Size0;
    Gxt_page_tbl[i]->x = 0;
    Gxt_page_tbl[i]->y = 0;
    Gxt_page_tbl[i]->w = 0x100;
    Gxt_page_tbl[i]->h = 0x100;
    Gxt_page_tbl[i]->buf = Sys_heap_alloc(&Sys_heap, Gxt_page_tbl[i]->size);
    Gxt_page_tbl[i]->obj = p;
    p += 0x20;
    GXInitTexObjCI(Gxt_page_tbl[i]->obj, Gxt_page_tbl[i]->buf, Gxt_page_tbl[i]->w, Gxt_page_tbl[i]->h, 8, 0, 0, 0,
                   Tlut);
    GXInitTexObjLOD(Gxt_page_tbl[i]->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  }
  for (; i < 64; i++) {
    Gxt_page_tbl[i] = (GXT_TEX *)p;
    p += 0x20;
    Gxt_page_tbl[i]->a = 0x10;
    Gxt_page_tbl[i]->flags = 9;
    Gxt_page_tbl[i]->size = Size1;
    Gxt_page_tbl[i]->x = 0;
    Gxt_page_tbl[i]->y = 0;
    Gxt_page_tbl[i]->w = 0x100;
    Gxt_page_tbl[i]->h = 0x100;
    Gxt_page_tbl[i]->buf = Sys_heap_alloc(&Sys_heap, Gxt_page_tbl[i]->size);
    Gxt_page_tbl[i]->obj = p;
    p += 0x20;
    GXInitTexObjCI(Gxt_page_tbl[i]->obj, Gxt_page_tbl[i]->buf, Gxt_page_tbl[i]->w, Gxt_page_tbl[i]->h, 9, 0, 0, 0,
                   Tlut);
    GXInitTexObjLOD(Gxt_page_tbl[i]->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  }
  pGxt_list = Gxt_list_add(0);
  Gxt_tex_id = 0;
  return 1;
}

long Gxt_exit(void) {
  long i;
  for (i = 0; i < 64; i++) {
    if (Gxt_page_tbl[i]->buf) {
      Sys_heap_free(&Sys_heap, Gxt_page_tbl[i]->buf);
      Gxt_page_tbl[i]->buf = 0;
    }
  }
  if (pGxt_page_buf) {
    Sys_heap_free(&Sys_heap, pGxt_page_buf);
    pGxt_page_buf = 0;
  }
  Gxt_tlut_free_all();
  if (pGxt_tex) {
    Sys_heap_free(&Sys_heap, pGxt_tex);
    pGxt_tex = 0;
  }
  if (pGxt_tlut) {
    Sys_heap_free(&Sys_heap, pGxt_tlut);
    pGxt_tlut = 0;
  }
  if (pGxt_tlut_buf) {
    Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
    pGxt_tlut_buf = 0;
  }
  return 1;
}

void Gxt_tlut_cache_clear(void) {
  long i;
  Gxt_tlut_next = 0;
  for (i = 0; i < 8; i++) {
    Gxt_tlut_cache[i] = 0;
    Gxt_tlut_x[i] = 0xFFFF;
    Gxt_tlut_y[i] = 0xFFFF;
  }
}

long Gxt_tex_load(long a, long b, long c, short d) {
  long r;
  r = Gxt_tim_load(a, b, c, d);
  return r;
}

long Gxt_tex_load_pos(char *name, long b, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load((long)name, b, f, g);
  if (r) {
    r->x = x;
    r->y = y;
  }
  return (long)r;
}

static inline unsigned short Col_conv(unsigned short c) {
  ulong r, g, b;
  if (c == 0) return 0x222;
  r = c & 0x1F;
  g = (c & 0x3E0) >> 5;
  b = (c & 0x7C00) >> 10;
  return b | (r << 10 | 0x8000 | g << 5);
}

/* Finds n free TLUT entries in a row and marks them used with their 1-based pool index. */
static inline GXT_TLUT *Tlut_alloc(long n) {
  long i;
  GXT_TLUT *p;
  long j;
  GXT_TLUT *q;
  for (p = pGxt_tlut, i = 0; i < 0x800; p++, i++) {
    if (p->a == 0) {
      for (q = p + 1, j = 1; j < n; q++, j++) {
        if (q->a) break;
      }
      if (j == n) {
        for (q = p, j = 0; j < n; q++, j++) *(unsigned short *)q = i + j + 1;
        return p;
      }
    }
  }
  return 0;
}

static inline unsigned short *Tlut_buf(GXT_TLUT *p) {
  long No = p->a;
  No--;
  if (No < 0 || No >= 0x800) No = 0;
  return (unsigned short *)(pGxt_tlut_buf + No * 0x20);
}

static inline long Tex_alloc(void) {
  GXT_TEX *p;
  long i;
  for (p = pGxt_tex, i = 0; i < 0x100; p++, i++) {
    if (*(ulong *)p == 0) {
      *(ulong *)p = i + 1;
      return (long)p;
    }
  }
  return 0;
}

static inline unsigned short Col_conv_opaque(unsigned short c) {
  return Col_conv(c | 0x8000);
}

/* Four 4-bit pixels: little-endian TIM order to GX CI4 order. */
#define Ci4_conv(c) (((c) & 0xF000) >> 12 | (((c) & 0xF00) >> 4 | (((c) & 0xF) << 12 | ((c) & 0xF0) << 4)))

/* Compiled-out debug print: data size computed from the dimensions, size in the header. */
static inline void Tex_size_print(ulong Size, ulong Head_size) {
}

/* Loads a TIM: allocates a texture entry, converts the pixels to GX order and sets up the texture object. */
long Gxt_tim_load(long Tim, long Tlut, register long Flg, short Attr) {
  ulong Size;
  long Mem;
  uchar *pBuf;
  ulong h0;
  ulong h1;
  ulong h2;
  ulong h3;
  register GXT_TEX *pTex;
  register unsigned short c;
  register ulong i;
  register uchar *pb;
  register unsigned short *d;
  register ulong w3;
  register ulong j;
  register uchar *p;
  register ulong w0;
  register uchar *s;
  register ulong w1;
  register ulong w2;
  Mem = Flg & 1;
  if (Mem) {
    pBuf = (uchar *)Tim;
  } else {
    Size = Dvd_load_alloc((char *)Tim, (void **)&pBuf);
    if (!Size) return 0;
  }
  p = pBuf;
  pTex = (GXT_TEX *)Tex_alloc();
  pTex->a = Load_le32(p);
  pTex->flags = Load_le32(p + 4);
  p += 8;
  if (pTex->flags & 8) {
    if (!(pTex->flags & 0x10)) {
      Gxt_clut_load(pTex->flags, (char *)p, Attr);
      pTex->clut_x = Gxt_clut_x;
      pTex->clut_y = Gxt_clut_y;
    }
    p += Load_le32(p);
  }
  pTex->size = Load_le32(p) - 12;
  pTex->x = Load_le16(p + 4);
  pTex->y = Load_le16(p + 6);
  pTex->w = Load_le16(p + 8);
  pTex->h = Load_le16(p + 10);
  p += 12;
  switch (pTex->flags & 7) {
  case 0:
    j = (pTex->w << 2) * pTex->h >> 1;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  case 1:
    j = (pTex->w << 1) * pTex->h;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  case 2:
    j = pTex->w * pTex->h * 2;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  }
  if ((pTex->flags & 7) == 3) pTex->size = pTex->size * 4 / 3;
  if (Flg & 0x20) {
    pTex->buf = Gxt_buf_tbl[(Flg >> 6) & 3];
    pTex->flags = pTex->flags | 0x20;
  } else if (Flg & 0x10) {
    if (pTex->size < 0x20000) {
      pTex->buf = Sys_heap_alloc_end(&Sys_heap, 0x20000);
    } else {
      pTex->buf = Sys_heap_alloc_end(&Sys_heap, pTex->size);
    }
  } else {
    pTex->buf = Sys_heap_alloc(&Sys_heap, pTex->size);
  }
  pTex->obj = pTex->TexObj;
  if (!pTex->buf) {
    if (!Mem) {
      Sys_heap_free(&Sys_heap, pBuf);
      pBuf = 0;
    }
    pTex->a = 0;
    return 0;
  }
  d = (unsigned short *)pTex->buf;
  switch (pTex->flags & 7) {
  case 0:
    w0 = pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7];
    h0 = pTex->h;
    for (j = 0; j < h0 / 8; j++) {
      s = p;
      for (i = 0; i < w0 / 8; i++) {
        c = Load_le16(s);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)s + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 2]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 2] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 3]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 3] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 4]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 4] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 5]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 5] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 6]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 6] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 7]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 7] + 1));
        *d++ = Ci4_conv(c);
        s += 4;
      }
      p += w0 / 2 * 8;
    }
    break;
  case 1:
    w1 = pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7];
    h1 = pTex->h;
    for (j = 0; j < h1 / 4; j++) {
      s = p;
      for (i = 0; i < w1 / 8; i++) {
        *d++ = *(unsigned short *)s;
        *d++ = ((unsigned short *)s)[1];
        *d++ = ((unsigned short *)s)[2];
        *d++ = ((unsigned short *)s)[3];
        *d++ = *(unsigned short *)&s[w1];
        *d++ = ((unsigned short *)&s[w1])[1];
        *d++ = ((unsigned short *)&s[w1])[2];
        *d++ = ((unsigned short *)&s[w1])[3];
        *d++ = *(unsigned short *)&s[w1 * 2];
        *d++ = ((unsigned short *)&s[w1 * 2])[1];
        *d++ = ((unsigned short *)&s[w1 * 2])[2];
        *d++ = ((unsigned short *)&s[w1 * 2])[3];
        *d++ = *(unsigned short *)&s[w1 * 3];
        *d++ = ((unsigned short *)&s[w1 * 3])[1];
        *d++ = ((unsigned short *)&s[w1 * 3])[2];
        *d++ = ((unsigned short *)&s[w1 * 3])[3];
        s += 8;
      }
      p += w1 * 4;
    }
    break;
  case 2:
    w2 = pTex->w;
    h2 = pTex->h;
    for (j = 0; j < h2 / 4; j++) {
      s = p;
      for (i = 0; i < w2 / 4; i++) {
        c = Load_le16(s);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 2]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 4]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 6]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 3));
        *d++ = Col_conv_opaque(c);
        s += 8;
      }
      p += w2 * 8;
    }
    break;
  case 3:
    w3 = pTex->w;
    h3 = pTex->h;
    pb = (uchar *)d;
    for (j = 0; j < h3 / 4; j++) {
      s = p;
      for (i = 0; i < w3 / 4; i++) {
        *pb++ = 0;
        *pb++ = s[0];
        *pb++ = 0;
        *pb++ = s[3];
        *pb++ = 0;
        *pb++ = s[6];
        *pb++ = 0;
        *pb++ = s[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[9];
        *pb++ = s[1];
        *pb++ = s[2];
        *pb++ = s[4];
        *pb++ = s[5];
        *pb++ = s[7];
        *pb++ = s[8];
        *pb++ = s[10];
        *pb++ = s[11];
        *pb++ = (&s[w3 * 3])[1];
        *pb++ = (&s[w3 * 3])[2];
        *pb++ = (&s[w3 * 3])[4];
        *pb++ = (&s[w3 * 3])[5];
        *pb++ = (&s[w3 * 3])[7];
        *pb++ = (&s[w3 * 3])[8];
        *pb++ = (&s[w3 * 3])[10];
        *pb++ = (&s[w3 * 3])[11];
        *pb++ = (&s[w3 * 6])[1];
        *pb++ = (&s[w3 * 6])[2];
        *pb++ = (&s[w3 * 6])[4];
        *pb++ = (&s[w3 * 6])[5];
        *pb++ = (&s[w3 * 6])[7];
        *pb++ = (&s[w3 * 6])[8];
        *pb++ = (&s[w3 * 6])[10];
        *pb++ = (&s[w3 * 6])[11];
        *pb++ = (&s[w3 * 9])[1];
        *pb++ = (&s[w3 * 9])[2];
        *pb++ = (&s[w3 * 9])[4];
        *pb++ = (&s[w3 * 9])[5];
        *pb++ = (&s[w3 * 9])[7];
        *pb++ = (&s[w3 * 9])[8];
        *pb++ = (&s[w3 * 9])[10];
        *pb++ = (&s[w3 * 9])[11];
        s += 12;
      }
      p += w3 * 12;
    }
    break;
  default:
    pTex->a = 0;
    if (!Mem) {
      Sys_heap_free(&Sys_heap, pBuf);
      pBuf = 0;
    }
    return 0;
  }
  if (!Mem) {
    Sys_heap_free(&Sys_heap, pBuf);
    pBuf = 0;
  }
  DCStoreRange(pTex->buf, pTex->size);
  if (!(Flg & 0x100)) {
    switch (pTex->flags & 7) {
    case 0:
      GXInitTexObjCI(pTex->obj, pTex->buf, pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7], pTex->h, 8, 0, 0,
                     0, Tlut);
      break;
    case 1:
      GXInitTexObjCI(pTex->obj, pTex->buf, pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7], pTex->h, 9, 0, 0,
                     0, Tlut);
      break;
    case 2:
      GXInitTexObj(pTex->obj, pTex->buf, pTex->w, pTex->h, 5, 0, 0, 0);
      break;
    case 3:
      GXInitTexObj(pTex->obj, pTex->buf, pTex->w, pTex->h, 6, 0, 0, 0);
      break;
    }
  }
  return (long)pTex;
}

void Gxt_pix_swap_add(unsigned short a, unsigned short b) {
  if (Gxt_pix_swap_cnt < 16) {
    Gxt_pix_swap_tbl[Gxt_pix_swap_cnt].a = a;
    Gxt_pix_swap_tbl[Gxt_pix_swap_cnt].b = b;
    Gxt_pix_swap_cnt++;
  }
}

void Gxt_image_load(long mode, uchar *pix, long x, long y, long w, long h) {
  long page;
  uchar *buf;
  long n;
  long j;
  GXT_TIM_HEAD Head;
  uchar *p;

  Dbg_tim[1] = &Head;
  page = x / 64;
  page += (y / 256) * 16;
  Head.x = Swap16(x);
  Head.y = Swap16(y);
  Head.w = Swap16(w);
  Head.h = Swap16(h);
  switch (mode) {
  case 4:
    Head.id = Swap32(0);
    Head.flag = Swap32(0);
    Head.size = Swap32(h * (w * 2) + 0xC);
    break;
  case 8:
    page += 0x20;
    Head.id = Swap32(0x10);
    Head.flag = Swap32(1);
    Head.size = Swap32(h * (w * 2) + 0xC);
    break;
  case 0x10:
    Head.id = Swap32(0);
    Head.flag = Swap32(2);
    Head.size = Swap32(h * (w * 2) + 0xC);
    break;
  case 0x20:
    Head.id = Swap32(0);
    Head.flag = Swap32(3);
    Head.size = Swap32(w * h + 0xC);
    return;
  }
  ((GXT_RECT_CMD *)Dbg_num)->type = page;
  ((GXT_RECT_CMD *)Dbg_num)->x = x;
  ((GXT_RECT_CMD *)Dbg_num)->y = y;
  ((GXT_RECT_CMD *)Dbg_num)->w = w;
  ((GXT_RECT_CMD *)Dbg_num)->h = h;
  buf = Tera_mem_alloc(Swap32(Head.size) + 0x14);
  memcpy(buf, &Head, 0x14);
  memcpy(buf + 0x14, pix, Swap32(Head.size));
  if (Gxt_pix_swap_cnt) {
    n = h * (w * 2);
    p = buf + 0x20;
    switch (mode) {
    case 4:
      for (; n > 0; n--, p++) {
        for (j = 0; j < Gxt_pix_swap_cnt; j++) {
          if (*p >> 4 == Gxt_pix_swap_tbl[j].a) {
            *p = (*p & 0xF) | Gxt_pix_swap_tbl[j].b << 4;
          }
          if ((*p & 0xF) == Gxt_pix_swap_tbl[j].a) {
            *p = (*p & 0xF0) | Gxt_pix_swap_tbl[j].b;
          }
        }
      }
      break;
    case 8:
      break;
    }
  }
  DCStoreRange(buf, Swap32(Head.size) + 0x14);
  switch (mode) {
  case 4:
  case 8:
    Gxt_vram_load_pos((long)buf, 0, 0, x, y, 0, 1, 0);
    break;
  case 0x10:
    Tera_tex_load((uchar)Gxt_image_id, buf, 1, 0);
    break;
  }
  Tera_mem_free(buf);
}

void Gxt_image_clut_load(long a, long x, long y, long w, long h) {
  GXT_CLUT_HEAD Head;
  ulong mode;
  long size;
  long n;
  uchar *buf2;
  long i;
  long num;
  uchar *buf;

  Dbg_clut[1] = &Head;
  switch (w) {
  case 0x10:
    mode = 8;
    break;
  case 0x100:
    mode = 9;
    break;
  default:
    mode = 8;
    break;
  }
  if (w == 0x10 || w == 0x100) {
    Head.size = Swap32(h * (w * 2) + 0xC);
    Head.x = Swap16(x);
    Head.y = Swap16(y);
    Head.w = Swap16(w);
    Head.h = Swap16(h);
    buf = Tera_mem_alloc(h * (w * 2) + 0xC);
    memcpy(buf, &Head, 0xC);
    memcpy(buf + 0xC, (void *)a, h * (w * 2));
    Dbg_ptr[0] = (uchar *)a;
    DCStoreRange(buf, h * (w * 2) + 0xC);
    Gxt_clut_load(mode, (char *)buf, 0);
    Tera_mem_free(buf);
  } else {
    n = h << 5;
    size = n + 0xC;
    Head.size = Swap32(size);
    buf2 = Tera_mem_alloc(size);
    num = w / 16;
    for (i = 0; i < num; i++) {
      Head.x = Swap16(x + i * 0x10);
      Head.y = Swap16(y);
      Head.w = Swap16(0x10);
      Head.h = Swap16(h);
      DEBUG_PRINT("", Swap16(Head.x), Swap16(Head.y), Swap16(Head.w), Swap16(Head.h));
      memcpy(buf2, &Head, 0xC);
      Dbg_ptr[0] = buf2 + 0xC;
      memcpy(buf2 + 0xC, (uchar *)a + i * (h << 5), n);
      DCStoreRange(buf2, size);
      Gxt_clut_load(mode, (char *)buf2, 0);
    }
    Tera_mem_free(buf2);
  }
}

void LoadImage(GXT_RECT *p, long q) {
  GXT_RECT_CMD *c;
  long x;
  long y;
  long w;
  long h;

  c = (GXT_RECT_CMD *)Dbg_num;
  h = ((short *)p)[3];
  w = ((short *)p)[2];
  y = ((short *)p)[1];
  x = ((short *)p)[0];
  c->type = 4;
  c->x = x;
  c->y = y;
  c->w = w;
  c->h = h;
  if (y >= 0x1E0) {
    Gxt_image_clut_load(q, x, y, w, h);
  } else {
    Gxt_image_load(4, (uchar *)q, x, y, w, h);
  }
  Gxt_pix_swap_cnt = 0;
}

ulong Tim_page_load(uchar *p) {
  GXT_CLUT_HEAD Clut;
  long ofs;
  uchar *src;
  ulong len;
  long row;
  ulong size;
  long i;
  GXT_TIM_HEAD Tim;
  long n;
  long pw;
  long mode;
  long j;
  long x;
  uchar *q;
  uchar *pix;
  uchar *buf;
  Dbg_tim[0] = &Tim;
  Dbg_clut[0] = &Clut;
  Tim.id = Load_le32(p);
  Tim.flag = Load_le32(p + 4);
  switch (Tim.flag & 7) {
  case 0:
    mode = 4;
    break;
  case 1:
    mode = 8;
    break;
  default:
    return 0;
  }
  q = p + 8;
  size = 8;
  if (Tim.flag & 8) {
    Clut.size = Load_le32(q);
    Clut.x = Load_le16(q + 4);
    Clut.y = G.Cclut + 0x1E0;
    DEBUG_PRINT("", Load_le16(q + 4), Load_le16(q + 6));
    Clut.w = Load_le16(q + 8);
    Clut.h = Load_le16(q + 10);
    Gxt_image_clut_load((long)(q + 0xC), Clut.x, Clut.y, Clut.w, Clut.h);
    G.Cclut += Clut.h;
    size = Load_le32(q) + 8;
    q += Load_le32(q);
  }
  Tim.size = Load_le32(q) + 0xC;
  Tim.x = (G.Ctpage << 6) - (G.Ctpage > 15 ? 0x400 : 0);
  Tim.y = G.Ctpage > 15 ? 0x100 : 0;
  DEBUG_PRINT("", Load_le16(q + 4), Load_le16(q + 6));
  Tim.w = Load_le16(q + 8);
  Tim.h = Load_le16(q + 10);
  pix = q + 0xC;
  size += Load_le32(q);
  n = Tim.w / 64;
  if (Tim.w % 64) {
    n++;
  }
  buf = Tera_mem_alloc(Tim.h << 7);
  Dbg_ptr[0] = pix;
  Dbg_ptr[1] = buf;
  for (i = 0, x = 0; i < n; i++) {
    pw = 64;
    if (i == n - 1) {
      pw = Tim.w % 64;
      if (pw == 0) {
        pw = 64;
      }
    }
    row = pw * 2;
    len = row;
    src = pix + x * 2;
    for (j = 0, ofs = 0; j < Tim.h; j++) {
      memcpy(buf + ofs, src + j * (Tim.w * 2), len);
      ofs += row;
    }
    DCStoreRange(buf, Tim.h * row);
    Gxt_image_load(mode, buf, Tim.x + x, Tim.y, pw, Tim.h);
    x += pw;
  }
  Tera_mem_free(buf);
  G.Ctpage += (Tim.w + 63) / 64;
  Gxt_pix_swap_cnt = 0;
  return size;
}

long Gxt_page_get(long i) {
  return (long)Gxt_page_tbl[i];
}

void Gxt_vram_load(long a, long b, long c, long d, short e) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load(a, c, d | 0x120, e);
  if (r) {
    Gxt_vram_put(Gxt_page_tbl, r, (unsigned short *)b);
    Gxt_tex_free(r);
  }
}

void Gxt_vram_load_ofs(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load(a, c, f | 0x120, g);
  if (r) {
    r->x += x;
    r->y += y;
    Gxt_vram_put(Gxt_page_tbl, r, (unsigned short *)b);
    Gxt_tex_free(r);
  }
}

long Gxt_vram_load_pos(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load(a, c, f | 0x120, (short)(g | 0x8000));
  if (r) {
    r->x = x;
    r->y = y;
    Gxt_vram_put(Gxt_page_tbl, r, (unsigned short *)b);
    Gxt_tex_free(r);
  }
}

/* Copies a loaded texture into the VRAM pages it covers: 4-bit pages first, 8-bit pages from 32. */
void Gxt_vram_put(GXT_TEX **ppTex, GXT_TEX *p, unsigned short *pOut) {
  GXT_AREA Area;
  long j, i, k;
  Area.y0 = p->y;
  Area.y1 = p->y + (p->h - 1);
  Area.x0 = p->x;
  Area.x1 = p->x + (p->w - 1);
  for (j = Area.y0 >> 8; j <= Area.y1 >> 8; j++) {
    if (j > 1) break;
    for (i = Area.x0 >> 6, k = 0; i <= Area.x1 >> 6; i++, k++) {
      if (p->flags & 7) {
        if (k == 0 && i != 0) Gxt_page_put(ppTex[i - 1 + j * 16 + 32], p, &Area, -1);
        Gxt_page_put(ppTex[i + j * 16 + 32], p, &Area, k);
      } else {
        Gxt_page_put(ppTex[i + j * 16], p, &Area, k);
      }
    }
  }
  if (pOut) {
    pOut[0] = (Area.y0 >> 4 & 0x10) | (Area.x0 >> 6 & 0xF);
    pOut[1] = p->x;
    pOut[2] = p->y;
    pOut[3] = p->w;
    pOut[4] = p->h;
  }
}

/* Copies the part of a texture that falls in one VRAM page into the page's tiled buffer. No is
   the page's index within the texture, -1 for the left neighbor page. */
void Gxt_page_put(GXT_TEX *pDst, GXT_TEX *pSrc, GXT_AREA *pArea, long No) {
  ulong *s;
  long Sx, n;
  ulong *d, *sbuf, *dbuf;
  long j, Block, Dpitch, Dy, Spitch;
  int i;
  long Dx, Shift, h, Sy;
  Shift = Gxt_pix_shift_tbl[pSrc->flags & 7];
  if (Shift == 0) return;
  sbuf = pSrc->buf;
  dbuf = pDst->buf;
  if (No > 0) {
    Dx = 0;
    Sx = (0x40 - (pArea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    n = (pSrc->w << Shift) - Sx;
    if (n > 0x100) n = 0x100;
  } else if (No < 0) {
    Dx = ((pArea->x0 & 0x3F) + 0x40) << Shift;
    Sx = 0;
    n = pSrc->w << Shift;
    if (n > 0x80) n = 0x80;
  } else {
    Dx = (pArea->x0 & 0x3F) << Shift;
    Sx = 0;
    n = pSrc->w << Shift;
    if (n > 0x100) n = 0x100;
  }
  Dy = pArea->y0 & 0xFF;
  Sy = 0;
  if (pSrc->h > 0x100) {
    h = 0x100;
  } else {
    h = pSrc->h;
  }
  Spitch = pSrc->w << Shift;
  Dpitch = 0x100;
  Block = 0x20;
  Spitch = (Spitch >> 3) * Block;
  Dpitch = (Dpitch >> 3) * Block;
  Sx = (Sx >> 3) * Block;
  Dx = (Dx >> 3) * Block;
  if (Shift == 1) {
    Dy = (Dy >> 2) * Dpitch;
    for (j = 0; j < h / 4; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
  } else {
    Dy = (Dy >> 3) * Dpitch;
    for (j = 0; j < h / 8; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
  }
  DCStoreRange(pDst->buf, pDst->size);
}

long Gxt_tex_set(GXT_TEX *p, u16 a, long b, long c) {
  unsigned short Key[2];
  GXT_TLUT *t;
  GXT_LIST *n;
  long i;
  n = pGxt_list;
  if (!p->buf) return 0;
  if (!p->obj) return 0;
  GXLoadTexObj(p->obj, b);
  if (p->flags & 8) {
    Key[1] = ((unsigned short)a & 0x3f) << 4;
    Key[0] = ((unsigned short)a & 0x7fc0) >> 6;
    for (i = 0; i < 8; i++) {
      if (Gxt_tlut_cache[i] && Key[1] == Gxt_tlut_x[i] && Key[0] == Gxt_tlut_y[i]) {
        GXLoadTlut(Gxt_tlut_cache[i]->tlut, c);
        return 1;
      }
    }
    while ((n = n->next) != 0) {
      t = n->c;
      if (t->fmt == Key[1] && t->sz == Key[0]) {
        Gxt_tlut_x[Gxt_tlut_next] = Key[1];
        Gxt_tlut_y[Gxt_tlut_next] = Key[0];
        Gxt_tlut_cache[Gxt_tlut_next] = t;
        Gxt_tlut_next++;
        if (Gxt_tlut_next >= 8) Gxt_tlut_next = 0;
        GXLoadTlut(t->tlut, c);
        return 1;
      }
    }
  } else {
    return 1;
  }
  return 0;
}

long Gxt_tex_free(GXT_TEX *p) {
  if (!p) return 0;
  if (p->flags & 0x20) {
    p->buf = 0;
  } else if (p->buf) {
    Sys_heap_free(&Sys_heap, p->buf);
    p->buf = 0;
  }
  p->a = 0;
  return 1;
}

long Gxt_tim_clut_load(long *p, short s) {
  long t;
  t = Load_le32((uchar *)(p + 1));
  p[1] = Swap32(t | 0x10);
  Gxt_tlut_set((uchar *)(p + 2), 0, s, 1);
}

void Gxt_clut_load(unsigned long a, char *b, short s) {
  unsigned long step;
  unsigned long i;
  unsigned long n;
  unsigned long w;
  long flag;
  w = Load_le16((uchar *)b + 8);
  if ((a & 7) == 0) {
    flag = (w << 16) | 1;
    step = w << 1;
  } else {
    step = w << 1;
    flag = w << 16;
  }
  n = (Load_le32((uchar *)b) - 12) / step;
  for (i = 0; i < n; i++) {
    Gxt_tlut_set((uchar *)b, (unsigned short)i, s, flag);
  }
}

/* Loads palette row No of a TIM CLUT into TLUTs, replacing ones at the same VRAM position. Small
   has the flag "one 16-color TLUT" in its low half and the CLUT width in its high half. */
GXT_TLUT *Gxt_tlut_set(uchar *p, unsigned short No, short Attr, long Small) {
  unsigned short Col;
  unsigned short x;
  ulong i;
  ulong Num;
  GXT_LIST *n;
  GXT_TLUT *t;
  ulong k;
  GXT_TLUT *pNew;
  unsigned short y;
  GXT_TLUT *pOld;
  unsigned short Cnt;
  uchar *pSrc;
  unsigned short c;
  unsigned short *pDst;
  char *pObj;
  if ((unsigned short)Small) {
    Num = 1;
    pSrc = p + 12 + No * ((Small >> 16) * 2);
  } else {
    Num = 0x10;
    pSrc = p + 12 + No * ((Small >> 16) * 2);
  }
  Cnt = 0;
  for (i = 0; i < Num; i++) {
    if (Attr & 0x8000) {
      x = ((Attr & 0x3F) << 4) + (i << 4);
      y = ((Attr & 0x7FC0) >> 6) + No;
    } else {
      x = ((Attr & 0x3F) << 4) + Load_le16(p + 4) + (i << 4);
      y = ((Attr & 0x7FC0) >> 6) + Load_le16(p + 6) + No;
    }
    pOld = 0;
    n = pGxt_list;
    while ((n = n->next) != 0) {
      if ((t = n->c) != 0 && (unsigned short)t->fmt == x && (unsigned short)t->sz == y) {
        pOld = t;
        break;
      }
    }
    if (Cnt != 0) {
      if (pOld) {
        Gxt_tlut_free(pOld);
        pOld = 0;
      }
      pObj += 12;
    } else if (pOld) {
      if (Num == 1) {
        pObj = (char *)pOld;
      } else if (x % 256) {
        pObj = (char *)pOld;
      } else {
        Gxt_tlut_free(pOld);
        pOld = 0;
        pObj = (char *)Tlut_alloc(Num - i);
        Cnt++;
      }
    } else {
      pObj = (char *)Tlut_alloc(Num - i);
      Cnt++;
    }
    pNew = (GXT_TLUT *)pObj;
    pObj += 0x18;
    if (!pNew) return 0;
    pNew->fmt = x;
    pNew->sz = y;
    if (No == 0 && i == 0) {
      Gxt_clut_x = pNew->fmt;
      Gxt_clut_y = pNew->sz;
    }
    if (i) {
      pNew->w = 0x10;
    } else {
      pNew->w = Load_le16(p + 8);
    }
    pNew->h = 1;
    pDst = pNew->buf = Tlut_buf(pNew);
    for (k = 0; k < 16; k++) {
      c = Load_le16(pSrc);
      Col = Col_conv(c);
      *pDst++ = Col;
      pSrc += 2;
    }
    DCStoreRange(pNew->buf, 0x20);
    if (!pOld) {
      n = Gxt_list_add(pGxt_list);
      n->c = pNew;
      pNew->node = n;
    } else {
      n->c = pNew;
    }
    pNew->tlut = pObj;
    GXInitTlutObj(pNew->tlut, pNew->buf, 2, 0x100);
    pNew->id = Gxt_tex_id;
    Gxt_tex_id++;
    DCStoreRange(pNew, 0x24);
  }
  return pNew;
}

long Gxt_tlut_free(GXT_TLUT *p) {
  if (!p->buf) return 0;
  if (!p->tlut) return 0;
  Gxt_list_del(p->node);
  p->a = 0;
  return 1;
}

long Gxt_tlut_free_all(void) {
  GXT_LIST *n = pGxt_list;
  GXT_TLUT *t;
  while ((n = n->next) != 0) {
    if ((t = n->c) != 0) Gxt_tlut_free(t);
  }
  Gxt_list_free(pGxt_list);
  pGxt_list = 0;
  Gxt_tex_id = 0;
  return 1;
}

/* Copies a rectangle from one VRAM page to another (No as in Gxt_page_put). */
void Gxt_page_copy(GXT_TEX *pSrc, GXT_TEX *pDst, long w, long h, GXT_AREA *pSarea, GXT_AREA *pDarea, long No) {
  ulong *s, *d;
  long Shift, n, Sx, Dx, j, Spitch, Dpitch, Block, Sy, Dy;
  ulong *sbuf, *dbuf;
  long H;
  int i;
  Shift = Gxt_pix_shift_tbl[pSrc->flags & 7];
  if (Shift == 0) return;
  sbuf = pSrc->buf;
  dbuf = pDst->buf;
  if (No > 0) {
    Dx = (0x40 - (pDarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    Sx = (0x40 - (pSarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    n = (w << Shift) - Sx;
    if (n > 0x100) n = 0x100;
  } else if (No < 0) {
    Dx = ((pDarea->x0 & 0x3F) + 0x40) << Shift;
    Sx = ((pSarea->x0 & 0x3F) + 0x40) << Shift;
    n = w << Shift;
    if (n > 0x80) n = 0x80;
  } else {
    Dx = (pDarea->x0 & 0x3F) << Shift;
    Sx = (pSarea->x0 & 0x3F) << Shift;
    n = w << Shift;
    if (n > 0x100) n = 0x100;
  }
  Dy = pDarea->y0 & 0xFF;
  Sy = pSarea->y0 & 0xFF;
  if (h > 0x100) {
    H = 0x100;
  } else {
    H = h;
  }
  Spitch = 0x100;
  Dpitch = 0x100;
  Block = 0x20;
  Spitch = (Spitch >> 3) * Block;
  Dpitch = (Dpitch >> 3) * Block;
  Sx = (Sx >> 3) * Block;
  Dx = (Dx >> 3) * Block;
  if (Shift == 1) {
    Dy = (Dy >> 2) * Dpitch;
    Sy = (Sy >> 2) * Spitch;
    for (j = 0; j < H / 4; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
  } else {
    Dy = (Dy >> 3) * Dpitch;
    Sy = (Sy >> 3) * Spitch;
    for (j = 0; j < H / 8; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
  }
  DCStoreRange(pDst->buf, pDst->size);
}

void Gxt_vram_copy(GXT_RECT *r, long x, long y) {
  GXT_AREA Dst;
  GXT_AREA Src;
  long j, i, k, i2, j2;

  Src.y0 = r->y;
  Src.y1 = r->y + (r->h - 1);
  Src.x0 = r->x;
  Src.x1 = r->x + (r->w - 1);
  Dst.y0 = y;
  Dst.y1 = y + (r->h - 1);
  Dst.x0 = x;
  Dst.x1 = x + (r->w - 1);
  for (j = Src.y0 >> 8, j2 = Dst.y0 >> 8; j <= Src.y1 >> 8; j++, j2++) {
    if (j > 1) break;
    for (i = Src.x0 >> 6, i2 = Dst.x0 >> 6, k = 0; i <= Src.x1 >> 6; i++, k++, i2++) {
      if (k == 0 && i != 0 && i2 != 0) {
        Gxt_page_copy(Gxt_page_tbl[i - 1 + j * 16 + 32], Gxt_page_tbl[i2 - 1 + j2 * 16 + 32], r->w, r->h, &Src, &Dst, -1);
      }
      Gxt_page_copy(Gxt_page_tbl[i + j * 16 + 32], Gxt_page_tbl[i2 + j2 * 16 + 32], r->w, r->h, &Src, &Dst, k);
    }
  }
}

static inline GXT_TLUT *Tlut_find(long x, long y) {
  GXT_LIST *n;
  GXT_TLUT *t;

  n = pGxt_list;
  while ((n = n->next) != 0) {
    t = n->c;
    if (t && t->fmt == x && t->sz == y) {
      return t;
    }
  }
  return 0;
}

/* Sets one CLUT entry of the TLUT at (x, y). */
void Gxt_tlut_col_set(long x, long y, long i, unsigned short c) {
  GXT_TLUT *t = Tlut_find(x, y);

  if (t) {
    t->buf[i] = c;
    DCStoreRange(t->buf + i, 2);
  }
}

/* Like Gxt_page_copy, but CI8 pages copy 8-byte tile rows at any row offset and the cache is not flushed. */
void Gxt_page_copy2(GXT_TEX *pSrc, GXT_TEX *pDst, long w, long h, GXT_AREA *pSarea, GXT_AREA *pDarea, long No) {
  static ulong *sbuf, *dbuf, *s, *d;
  static long n, H, Sx, Sy, Dx, Dy, Spitch, Dpitch, Block;
  static long Sx0, Sy0, Dx0, Dy0;
  static int Src_y, Src_x;
  static long Dst_y, Dst_x;
  static ulong Stile, Sline, Dtile, Dline; /* CI8 tiles are 8x4: tile row and line in it, in bytes */
  long Shift;
  long j;
  long i;
  Shift = Gxt_pix_shift_tbl[pSrc->flags & 7];
  if (Shift == 0) return;
  sbuf = pSrc->buf;
  dbuf = pDst->buf;
  if (No > 0) {
    Dx = (0x40 - (pDarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    Sx = (0x40 - (pSarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    n = (w << Shift) - Sx;
    if (n > 0x100) n = 0x100;
  } else if (No < 0) {
    Dx = ((pDarea->x0 & 0x3F) + 0x40) << Shift;
    Sx = ((pSarea->x0 & 0x3F) + 0x40) << Shift;
    n = w << Shift;
    if (n > 0x80) n = 0x80;
  } else {
    Dx = (pDarea->x0 & 0x3F) << Shift;
    Sx = (pSarea->x0 & 0x3F) << Shift;
    n = w << Shift;
    if (n > 0x100) n = 0x100;
  }
  Dy = pDarea->y0 & 0xFF;
  Sy = pSarea->y0 & 0xFF;
  if (h > 0x100) {
    H = 0x100;
  } else {
    H = h;
  }
  Spitch = 0x100;
  Dpitch = 0x100;
  Block = 0x20;
  Spitch = (Spitch >> 3) * Block;
  Dpitch = (Dpitch >> 3) * Block;
  Sx = (Sx >> 3) * Block;
  Dx = (Dx >> 3) * Block;
  Sx0 = (pSarea->x0 & 0x3F) << 1;
  Sy0 = pSarea->y0 & 0xFF;
  Dx0 = (pDarea->x0 & 0x3F) << 1;
  Dy0 = pDarea->y0 & 0xFF;
  if (Shift == 1) {
    Dy = Dy * Dpitch;
    Sy = Sy * Spitch;
    for (Src_y = Sy0, Dst_y = Dy0; Src_y < Sy0 + H; Src_y++, Dst_y++) {
      Stile = (Src_y >> 2) * Spitch;
      Sline = (Src_y & 3) << 3;
      Dtile = (Dst_y >> 2) * Dpitch;
      Dline = (Dst_y & 3) << 3;
      for (Src_x = Sx0, Dst_x = Dx0; Src_x < Sx0 + n; Src_x += 8, Dst_x += 8) {
        s = sbuf + (((Src_x >> 3) << 5) + Stile + Sline) / 4;
        d = dbuf + (((Dst_x >> 3) << 5) + Dtile + Dline) / 4;
        *d = *s;
        d++;
        s++;
        *d = *s;
      }
    }
  } else {
    Dy = (Dy >> 3) * Dpitch;
    Sy = (Sy >> 3) * Spitch;
    for (j = 0; j < H / 8; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
  }
}

void Gxt_vram_copy2(GXT_RECT *r, long x, long y) {
  GXT_AREA Dst;
  GXT_AREA Src;
  long j, i, k, i2, j2;

  Src.y0 = r->y;
  Src.y1 = r->y + (r->h - 1);
  Src.x0 = r->x;
  Src.x1 = r->x + (r->w - 1);
  Dst.y0 = y;
  Dst.y1 = y + (r->h - 1);
  Dst.x0 = x;
  Dst.x1 = x + (r->w - 1);
  for (j = Src.y0 >> 8, j2 = Dst.y0 >> 8; j <= Src.y1 >> 8; j++, j2++) {
    if (j > 1) break;
    for (i = Src.x0 >> 6, i2 = Dst.x0 >> 6, k = 0; i <= Src.x1 >> 6; i++, k++, i2++) {
      if (k == 0 && i != 0 && i2 != 0) {
        Gxt_page_copy2(Gxt_page_tbl[i - 1 + j * 16 + 32], Gxt_page_tbl[i2 - 1 + j2 * 16 + 32], r->w, r->h, &Src, &Dst, -1);
      }
      Gxt_page_copy2(Gxt_page_tbl[i + j * 16 + 32], Gxt_page_tbl[i2 + j2 * 16 + 32], r->w, r->h, &Src, &Dst, k);
    }
  }
}

void Gxt_tpage_pos_get(long n, long *a, long *b) {
  if (n >= 16) {
    *a = (n - 16) << 6;
    *b = 0x100;
  } else {
    *a = n << 6;
    *b = 0;
  }
}

unsigned short Gxt_clut_id_get(unsigned short a, unsigned short b) {
  return ((b << 6) & 0x7FC0) | ((a >> 4) & 0x3F);
}

long Gxt_model_gx_set(long Fmt, GXColor Amb, GXColor Mat) {
  GXSetVtxAttrFmt(Fmt, 9, 1, 3, 0);
  GXSetVtxAttrFmt(Fmt, 0xA, 0, 3, 0xC);
  GXSetVtxAttrFmt(Fmt, 0xB, 1, 5, 0);
  GXSetVtxAttrFmt(Fmt, 0xD, 1, 2, 0xF);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumChans(1);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  GXSetChanCtrl(2, 0, 0, 0, 0, 0, 2);
  GXSetChanAmbColor(4, Amb);
  GXSetChanMatColor(4, Mat);
  GXSetCullMode(2);
  GXSetLineWidth(6, 0);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  GXSetBlendMode(1, 4, 5, 0xF);
  GXSetZMode(1, 3, 1);
  if (Sys_conf.Flg & 0x4000) {
    GXSetNumTevStages(2);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 0, 0, 4);
    D_put_tev_set(0, 0);
    D_put_tev_set(1, 0xD);
    GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
  } else {
    GXSetNumTevStages(3);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 0, 0, 4);
    GXSetTevOrder(2, 0, 0, 4);
    D_put_tev_set(0, 0);
    D_put_tev_set(1, 0xC);
    D_put_tev_set(2, 0xD);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
  }
  GXSetZCompLoc(0);
  return 1;
}

void Gxt_list_init(void) {
  register long i;
  for (i = 0; i < 0x910; i++) {
    Gxt_list_buf[i].a = 0;
    Gxt_list_buf[i].prev = 0;
    Gxt_list_buf[i].next = 0;
    Gxt_list_buf[i].c = 0;
  }
}

void Gxt_list_clear(GXT_LIST *p) {
  if (p) {
    p->a = 0;
    p->prev = 0;
    p->next = 0;
    p->c = 0;
  }
}

static inline GXT_LIST *List_alloc(void) {
  long i;
  for (i = 0; i < 0x910; i++) {
    if (Gxt_list_buf[i].a == 0 && Gxt_list_buf[i].prev == 0 && Gxt_list_buf[i].next == 0 && Gxt_list_buf[i].c == 0) {
      Gxt_list_buf[i].a = (GXT_LIST *)1;
      return &Gxt_list_buf[i];
    }
  }
  return 0;
}

GXT_LIST *Gxt_list_add(GXT_LIST *p) {
  GXT_LIST *n, *t;
  n = List_alloc();
  n->c = 0;
  if (!p) {
    n->a = n;
    n->prev = 0;
    n->next = 0;
    return n;
  }
  t = p->next;
  if (!t) {
    n->a = p->a;
    n->prev = p;
    n->next = 0;
    p->next = n;
  } else {
    n->a = p->a;
    n->prev = p;
    n->next = t;
    t->prev = n;
    p->next = n;
  }
  return n;
}

GXT_LIST *Gxt_list_del(GXT_LIST *p) {
  register GXT_LIST *r = p->prev;
  if (!r) return 0;
  if (p->next) p->next->prev = p->prev;
  if (p->prev) p->prev->next = p->next;
  Gxt_list_clear(p);
  return r;
}

void Gxt_list_free(GXT_LIST *p) {
  if (p->next) Gxt_list_free(p->next);
  Gxt_list_clear(p);
}

/* byteorder.c and snd_load.c are part of this file's compiled unit. */
#include "../src/game/byteorder.c"
#include "../src/game/snd_load.c"
