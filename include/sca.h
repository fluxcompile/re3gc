#ifndef SCA_H
#define SCA_H

#include "types.h"
#include "gte_types.h"

struct ENEMY_WORK;
struct OM_ATD;
struct SCA_DATA;

/* SCA_DATA.Type. The low byte tells in which quarters of the room the block is searched: X and Z each higher (H) or
   lower (L) than the room's first middle point (AREA1), then than its second (AREA2). */
#define SCAT_AREA1_HX_HZ 0x1
#define SCAT_AREA1_LX_HZ 0x2
#define SCAT_AREA1_HX_LZ 0x4
#define SCAT_AREA1_LX_LZ 0x8
#define SCAT_AREA2_HX_HZ 0x10
#define SCAT_AREA2_LX_HZ 0x20
#define SCAT_AREA2_HX_LZ 0x40
#define SCAT_AREA2_LX_LZ 0x80
/* SCA_DATA.Type: which of the block's four sides are closed; none: it is only a floor */
#define SCAT_SIDE_X 0x100
#define SCAT_SIDE_Z2 0x200
#define SCAT_SIDE_X2 0x400
#define SCAT_SIDE_Z 0x800
#define SCAT_SIDE_MASK 0xF00
#define SCAT_TURNED 0x1000 /* turned 45 degrees around its corner X, Z */
/* SCA_DATA.Type of a diagonal block, a triangle (Sca_hit_naname): which sides are closed */
#define SCAT_LEG_X 0x100
#define SCAT_LEG_Z 0x200
#define SCAT_LONG_SIDE 0x400

/* A collision block of the room (0x10 bytes). */
typedef struct SCA_DATA {
  short X;               /* 0x00 */
  short Z;               /* 0x02 */
  short X2;              /* 0x04 */
  short Z2;              /* 0x06 */
  ushort Id;             /* 0x08 */
  ushort Type;           /* 0x0A: SCAT_* */
  ulong Floor;           /* 0x0C */
} SCA_DATA;

/* The sca work (0x30 bytes). */
typedef struct SCA_WORK {
  ulong Line[2];         /* 0x00: X << 16 | Z of the line block's ends */
  short Slope_flg;       /* 0x08 */
  short unkA;            /* 0x0A */
  ulong Pos_x;           /* 0x0C */
  ulong Pos_z;           /* 0x10 */
  ulong Old_x;           /* 0x14 */
  ulong Old_z;           /* 0x18 */
  uchar unk1C[8];        /* 0x1C */
  short Ground_id;       /* 0x24: Id of the block Sca_get_ground found */
  short Ground_type;     /* 0x26 */
  ulong pHit_work;       /* 0x28 */
  ulong pHit_work2;      /* 0x2C */
} SCA_WORK;

extern SCA_WORK Sca_work;
long Sca_ck_hit(struct ENEMY_WORK *pEm, long R, ulong Att, struct OM_ATD *pAt);
ulong Sca_climb_ck(struct SCA_DATA *pSd, long n, long a);
void Sca_set_ground(struct ENEMY_WORK *pEm, struct OM_ATD *pAt, long h);
ulong Sca_hosei_box(struct OM_ATD *pAt, long X, long Z, struct SCA_DATA *pSd);
ulong Sca_hit_em(struct OM_ATD *pAt, long Arg, short X, short Z, short R, long P);
long Sca_get_ground(VECTOR *pPos, long R, ulong Att, ulong Flg);
ulong Sca_ck_line(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg);
long Sca_ck_line_circle(ulong P0, ulong P1, struct SCA_DATA *pSd);
long Sca_ck_line_slope(ulong P0, ulong P1, struct SCA_DATA *pSd);
long Sca_ck_line_koban_x(ulong P0, ulong P1, struct SCA_DATA *pSd);
long Sca_ck_line_koban_z(ulong P0, ulong P1, struct SCA_DATA *pSd);
void Sca_search(ulong Area, long Mask, ulong Level);
ushort Sca_get_dir(VECTOR *pPos, struct SCA_DATA *pT_xz);

extern ulong Tmp_Scd[4];

#endif
