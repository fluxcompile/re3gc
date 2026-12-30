#ifndef TERA_H
#define TERA_H

/* The effect callback list and the cameras of the effect code. */

#include "gx_types.h"
#include "gxt.h"
#include "prim.h"

struct POLY_FT4;
struct POLY_GT4;
struct SPRT;
struct TE_LINE_SRC;

typedef struct TERA_NODE {
  struct TERA_NODE *pNext; /* 0x00, next node at the same level */
  struct TERA_NODE *pChild; /* 0x04, next node in the same slot */
  ushort Key;             /* 0x08 */
  ushort Type;            /* 0x0A */
  void *pData;            /* 0x0C */
  void (*pFunc)(void *);  /* 0x10 */
} TERA_NODE;

typedef struct TERA_LIST {
  ulong Flg;              /* 0x00, error bits */
  ulong Open;             /* 0x04, 1 while entries are accepted */
  TERA_NODE *pTop;        /* 0x08 */
  ulong Key;              /* 0x0C, key drawn by Tera_list_draw_bg */
  ushort Type;            /* 0x10 */
} TERA_LIST;

typedef struct TERA_CAMERA {
  long unk0;              /* 0x00 */
  Mtx View;               /* 0x04 */
  Vec Up;                 /* 0x34 */
  Vec Pos;                /* 0x40 */
  Vec At;                 /* 0x4C */
} TERA_CAMERA;

extern TERA_LIST Tera_list;

/* tera_eff.c */
void Tera_eff_init(void);
void *Tera_tex_get(uchar id);
void Tera_tex_clr_all(void);
long Tera_tex_clr(uchar id);
long Tera_tex_load(uchar id, void *pName, long b, short c);
ulong Tera_tex_load_bg(uchar type, void *pName);
long Tera_ft4_z_set(POLY_FT4 *pPrim, uchar id, float u, float v, ushort a, long b);
long Tera_bg_set(ushort a, ushort b, POLY_FT4 *pPrim, uchar id, float f, ushort c);
long Tera_gt4_set(POLY_GT4 *prim, uchar id, f32 time, u16 tex_no);
long Tera_ft4_set(POLY_FT4 *prim, uchar id, f32 time, u16 tex_no);
long Tera_sprt_set(short a, short b, SPRT *pSp, float z, short d, float e, uchar tex, ushort f);
long Tera_quad_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r, uchar g, uchar b, uchar a, uchar tex);
long Tera_line_set(LINE_G2 *pSrc, ushort Sub, float f);
long Tera_model_set(long n, long z, long a, long b, long c);
long Tera_om_set(long n, long z, long a, long b);
void Tera_ent_init(void);
void Tera_abr_conv(ulong Flg, ulong Mode, uchar *pR, uchar *pG, uchar *pB, long *pA);
long k_SprTimFileAdd(uchar id, void *pTim, long w, long h, long a, short b);
ulong Tera_tpage_set(long Key, long Sub, DR_TPAGE *pSrc);
void Tera_alpha_init(uchar a, uchar b);
ulong Tera_alpha_set(long Key, long Sub, uchar a, uchar b);
long Tera_tpage_tex_no(long n);
long Tera_ft4s_set(ushort Key, ushort Sub, POLY_FT4 *pSrc, uchar c, float f, ushort clut);
long Tera_sprt_ft4_set(ushort Key, ushort Sub, struct SPRT *pS, ulong tpage, float z, ushort clut);
long Tera_sprt_ft4_flg_set(ushort Key, ushort Sub, struct SPRT *pS, ulong tpage, float z, uchar flg);
long Tera_g4_set(long Key, long Sub, POLY_G4 *pSrc, float f);
long Tera_gt4s_set(long Key, long Sub, struct POLY_GT4 *pSrc, float f);
long Tera_sprt_abr_set(long Key, long Sub, struct SPRT *pS, ushort tpage, float z, ushort clut);
long Tera_ft4_abr_set(long Key, long Sub, struct POLY_FT4 *pP, float z, ushort clut);
long Tera_fill_set(long Key, long Sub, float x, float y, float z, short w, short h, short d, float s, uchar r, uchar g, uchar b, uchar a);
long Tera_fill_draw(void *pData);
long Tera_tile_set(long Key, long Sub, TILE *pSrc, float f);
long Tera_line_f2_set(struct TE_LINE_SRC *pSrc, ushort Sub, float f);
void *Tera_prepass_set(long n);
void Tera_mode_reset_set(long Key, long Sub);

/* tera_list.c */
void Tera_list_top_set(TERA_NODE *pTop);
ulong Tera_list_flg_get(void);
void Tera_list_clr(void);
long Tera_list_entry(ushort Key, ushort Sub, void *pData, void *pFunc, ushort Type);
void Tera_list_draw_bg(void);
void Tera_list_draw(void);

/* tera_mem.c */
long Tera_mem_link_num(void);
long Tera_mem_rest_size(void);
void Tera_mem_init(void);
void *Tera_mem_alloc(ulong size);
ulong Tera_mem_free(void *ptr);

/* tera_view.c */
void Tera_at_get(float *x, float *y, float *z);
void Tera_eye_get(float *x, float *y, float *z);
void Tera_view_ortho(Mtx m);
void Tera_view_set(long mode, TERA_CAMERA *cam, Vec *pos, Vec *at);
void Tera_view_cut_persp(Mtx m);
void Tera_cut_at_get(float *x, float *y, float *z);
void Tera_view_cut_ortho(Mtx m);
void Tera_init(void);
void Tera_exit(void);
void Tera_draw(void);
void Tera_draw_bg(void);

#endif
