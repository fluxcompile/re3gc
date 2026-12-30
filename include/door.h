#ifndef DOOR_H
#define DOOR_H

#include "types.h"
#include "gte_types.h"

struct DOOR;
struct DOOR_WORK;
struct SCE_TASK;

/* One door model, 0xC8 bytes; door.c allocates ten in a row and gx_model.c draws them. */
typedef struct DOOR_WORK {
  ulong Be_flg;           /* 0x00 */
  uchar pad4[0xC];
  long Attribute;         /* 0x10 */
  ulong pTmd;             /* 0x14 */
  ulong pPacket;          /* 0x18 */
  uchar pad1C[4];
  MATRIX M;               /* 0x20, t is the position */
  uchar pad40[0xA];
  uchar Id;               /* 0x4A */
  uchar pad4B;
  MATRIX Workm;           /* 0x4C */
  SVECTOR Cdir;           /* 0x6C */
  ulong Poly_rgb;         /* 0x74 */
  MATRIX *pSuper;         /* 0x78 */
  uchar pad7C[0xC0 - 0x7C];
  ushort Attribute2;      /* 0xC0 */
  uchar Model_no;         /* 0xC2 */
  uchar Type;             /* 0xC3 */
  ushort Fade_ctr;        /* 0xC4 */
  ushort Fade_lv;         /* 0xC6 */
} DOOR_WORK;
void Door_main(void);
ulong Door_model_set(struct SCE_TASK *pSce);
void Door_snd_load(void);

extern struct DOOR *pDoor;
extern struct DOOR_WORK *pDwork[10];

#endif
