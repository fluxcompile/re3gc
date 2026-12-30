#ifndef ROOM_H
#define ROOM_H

#include "types.h"
#include "sca.h"

struct ROOM;

/* The room file header that G.pRoom (0x2138) points to, after relocation. */

/* One camera cut, 0x20 bytes. */
typedef struct ROOM_CUT {
  ushort End_flg;          /* 0x00 */
  ushort ViewR;            /* 0x02 */
  long View_p[3];          /* 0x04, camera position */
  long View_r[3];          /* 0x10, camera target */
  uchar *pSp;              /* 0x1C */
} ROOM_CUT;

/* A camera switch zone, 0x14 bytes (G.pRoom->pVcut, G.pCcut): crossing the quad Xz from Fcut
 * changes to Tcut. The list ends with Fcut 0xFF. */
typedef struct ROOM_CCUT {
  uchar Be_flg;            /* 0x00 */
  char nFloor;             /* 0x01, -0x80: any floor */
  uchar Fcut;              /* 0x02 */
  uchar Tcut;              /* 0x03 */
  short Xz[4][2];          /* 0x04 */
} VCUT;

/* The room light file: offset of the light sets, then per cut a count and an offset of its area list. */
typedef struct LIGHT_CUT {
  ushort n;                /* 0x0 */
  ushort Ofs;              /* 0x2 */
} LIGHT_CUT;

typedef struct LIGHT_FILE {
  ulong Ofs;               /* 0x0 */
  LIGHT_CUT Cut[1];        /* 0x4 */
} LIGHT_FILE;

/* A box on the floor plane (Hit_ck_box). */
typedef struct HIT_BOX {
  short X;               /* 0x0 */
  short Z;               /* 0x2 */
  ushort W;              /* 0x4 */
  ushort D;              /* 0x6 */
} HIT_BOX;

/* A light set of the room (0x28 bytes). */
typedef struct LIGHT_DATA {
  uchar Mag;             /* 0x00 */
  uchar Mode[3];         /* 0x01 */
  uchar Col[3][3];       /* 0x04 */
  uchar Amb[3];          /* 0x0D */
  short Pos[3][3];       /* 0x10 */
  ushort L[3];           /* 0x22 */
} LIGHT_DATA;

/* Zone table of a room: per cut, an offset to a ushort zone count and the zones. */
typedef struct LIGHT_ZONE_DATA {
  ushort Num;              /* 0x0, light sets */
  ushort Cut;              /* 0x2, cuts */
  long Ofs[1];             /* 0x4 */
} LIGHT_ZONE_DATA;

/* Object model entry. */
typedef struct OM_ENTRY {
  ulong pModel;            /* 0x0 */
  ulong pTmd;              /* 0x4 */
} OM_ENTRY;

typedef struct ROOM {
  uchar nSprite;           /* 0x00 */
  uchar nCut;              /* 0x01 */
  uchar nOmodel;           /* 0x02 */
  uchar pad3[4];
  uchar nSprite_max;       /* 0x07 */
  uchar pad8[0x18];
  SCA_DATA *pSca;          /* 0x20 */
  ROOM_CUT *pRcut;         /* 0x24 */
  VCUT *pVcut;             /* 0x28 */
  LIGHT_FILE *pLight;      /* 0x2C */
  OM_ENTRY *pOmodel;       /* 0x30 */
  ushort *pFloor;          /* 0x34 */
  short *pBlock;           /* 0x38 */
  uchar pad3C[4];
  LIGHT_ZONE_DATA *pZone;  /* 0x40 */
  uchar pad44[4];
  uchar *pScd;             /* 0x48 */
  uchar pad4C[0x10];
  uchar *pRbj;             /* 0x5C, the room's RBJ file (Rbj_load) */
  ROOM_CUT Cut[1];         /* 0x60, the cut table that pRcut points to */
} ROOM;

/* room.c */
void Set_stage(void);
void Set_room(void);
void Rdt_reloc(struct ROOM *pRdt);

#endif
