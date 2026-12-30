#ifndef GTE_TYPES_H
#define GTE_TYPES_H

/* Geometry types used by the software GTE (libgte.c) and the code that calls it. */

typedef struct MATRIX {
  short m[3][3];         /* 0x00 */
  long t[3];             /* 0x14 */
} MATRIX;

typedef struct SVECTOR {
  short vx;              /* 0x0 */
  short vy;              /* 0x2 */
  short vz;              /* 0x4 */
  unsigned short pad;    /* 0x6 */
} SVECTOR;

typedef struct VECTOR {
  long vx;               /* 0x0 */
  long vy;               /* 0x4 */
  long vz;               /* 0x8 */
  long pad;              /* 0xC */
} VECTOR;

#endif
