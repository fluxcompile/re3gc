#ifndef PRIM_H
#define PRIM_H

#include "types.h"

#define setRGB0(p, _r0, _g0, _b0) ((p)->r0 = (_r0), (p)->g0 = (_g0), (p)->b0 = (_b0))
#define setRGB1(p, _r1, _g1, _b1) ((p)->r1 = (_r1), (p)->g1 = (_g1), (p)->b1 = (_b1))
#define setRGB2(p, _r2, _g2, _b2) ((p)->r2 = (_r2), (p)->g2 = (_g2), (p)->b2 = (_b2))
#define setRGB3(p, _r3, _g3, _b3) ((p)->r3 = (_r3), (p)->g3 = (_g3), (p)->b3 = (_b3))
#define setXY0(p, _x0, _y0) ((p)->x0 = (_x0), (p)->y0 = (_y0))
#define setUV0(p, _u0, _v0) ((p)->u0 = (_u0), (p)->v0 = (_v0))
#define setWH(p, _w, _h) ((p)->w = (_w), (p)->h = (_h))
#define setRECT(r, _x, _y, _w, _h) ((r)->x = (_x), (r)->y = (_y), (r)->w = (_w), (r)->h = (_h))

/* The head of every primitive. */
typedef struct P_TAG {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
} P_TAG;

typedef struct POLY_F4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short x1, y1;           /* 0x0C */
  short x2, y2;           /* 0x10 */
  short x3, y3;           /* 0x14 */
} POLY_F4;

typedef struct POLY_FT4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  short x1, y1;           /* 0x10 */
  uchar u1, v1;           /* 0x14 */
  ushort tpage;           /* 0x16 */
  short x2, y2;           /* 0x18 */
  uchar u2, v2;           /* 0x1C */
  ushort pad1;            /* 0x1E */
  short x3, y3;           /* 0x20 */
  uchar u3, v3;           /* 0x24 */
  ushort pad2;            /* 0x26 */
} POLY_FT4;

/* Gouraud textured quad. `code` is the alpha on GC. */
typedef struct POLY_GT4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  uchar r1, g1, b1, p1;   /* 0x10 */
  short x1, y1;           /* 0x14 */
  uchar u1, v1;           /* 0x18 */
  ushort tpage;           /* 0x1A */
  uchar r2, g2, b2, p2;   /* 0x1C */
  short x2, y2;           /* 0x20 */
  uchar u2, v2;           /* 0x24 */
  ushort pad2;            /* 0x26 */
  uchar r3, g3, b3, p3;   /* 0x28 */
  short x3, y3;           /* 0x2C */
  uchar u3, v3;           /* 0x30 */
  ushort pad3;            /* 0x32 */
} POLY_GT4;

/* Gouraud flat quad. `code` is the alpha on GC. */
typedef struct POLY_G4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar r1, g1, b1, p1;   /* 0x0C */
  short x1, y1;           /* 0x10 */
  uchar r2, g2, b2, p2;   /* 0x14 */
  short x2, y2;           /* 0x18 */
  uchar r3, g3, b3, p3;   /* 0x1C */
  short x3, y3;           /* 0x20 */
} POLY_G4;

typedef struct SPRT {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  short w, h;             /* 0x10 */
} SPRT;

typedef struct SPRT_8 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
} SPRT_8;

typedef struct TILE {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short w, h;             /* 0x0C */
} TILE;

typedef struct LINE_F2 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short x1, y1;           /* 0x0C */
} LINE_F2;

typedef struct LINE_G2 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar r1, g1, b1, p1;   /* 0x0C */
  short x1, y1;           /* 0x10 */
} LINE_G2;

/* Draw-mode packet: texture page. */
typedef struct DR_TPAGE {
  ulong tag;              /* 0x00 */
  ulong code[1];          /* 0x04 */
} DR_TPAGE;

/* Draw-mode packet: texture page and texture window. */
typedef struct DR_MODE {
  ulong tag;              /* 0x00 */
  ulong code[2];          /* 0x04 */
} DR_MODE;

#endif
