#ifndef TMD_H
#define TMD_H

#include "types.h"
#include "gx_types.h"

struct GXT_RECT;

/* Model data (TMD). The objects come in pairs: triangles, then quads. */

typedef struct TMD_OBJ {
  void *pVert;            /* 0x00 */
  ulong nVert;            /* 0x04 */
  void *pNormal;          /* 0x08 */
  ulong nNormal;          /* 0x0C */
  void *pPrim;            /* 0x10, vertex and normal indices */
  ulong nPrim;            /* 0x14 */
  void *pPrim2;           /* 0x18, texture coordinates, CLUT and page */
} TMD_OBJ;

typedef struct TMD_HEAD {
  ulong Size;             /* 0x00 */
  ulong Flg;              /* 0x04 */
  ulong nObj;             /* 0x08 */
} TMD_HEAD;

typedef struct TMD {
  TMD_HEAD Head;          /* 0x00 */
  TMD_OBJ Obj[1];         /* 0x0C */
} TMD;

/* tmd.c */
void Gxt_tpage_pos_get(long n, long *a, long *b);
uchar *Gxm_light_tbl_get(long n);
float *Gxm_amb_scale_get(long n);
void Gxt_pix_swap_add(unsigned short a, unsigned short b);
void LoadImage(struct GXT_RECT *p, long q);
ulong Tim_page_load(uchar *p);
void Gxt_tlut_col_set(long x, long y, long i, unsigned short c);
long Gxt_model_gx_set(long Fmt, GXColor Amb, GXColor Mat);

#endif
