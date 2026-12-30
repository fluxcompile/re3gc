#ifndef OM_WORK_H
#define OM_WORK_H

#include "types.h"
#include "gte_types.h"

/* OM_WORK.Type */
#define OM_TYPE_TILE 1      /* drawn as tiles (om_tile.c) */
#define OM_TYPE_RAISED 2    /* drawn 900 higher than it stands */
#define OM_TYPE_ITEM 3      /* an item to pick up */
#define OM_TYPE_BREAK 4     /* breaks when hit (G.pOm_flg) */
#define OM_TYPE_DROP_ITEM 8 /* the item an enemy drops (Em_drop_item) */

/* OM_WORK.Attribute of an OM_TYPE_BREAK object: how it breaks, and what a hit does */
#define OM_BURST_MASK 0x1F
#define OM_BURST_BARREL 0    /* explodes to all sides */
#define OM_BURST_FRONT 1     /* explodes to its front */
#define OM_BURST_FRAGMENTS 2 /* flies apart in pieces that hurt */
#define OM_BURST_CRASH 3     /* smoke, and hurts what is near (room 203) */
#define OM_HIT_MASK 0xC0
#define OM_HIT_BREAK 0       /* breaks at once */
#define OM_HIT_FALL 0x40     /* falls, then breaks */
#define OM_HIT_STAY 0x80     /* does not break, only sets its Sca_flg; the knife hits it too */

/* Object model work, 0x194 bytes: G.Ob_model[32] at 0x4330. */
typedef struct OM_WORK {
  ulong Be_flg;                     /* 0x000 */
  uchar Routine_0;                  /* 0x004 */
  uchar Routine_1;                  /* 0x005 */
  uchar Routine_2;                  /* 0x006 */
  uchar Routine_3;                  /* 0x007 */
  uchar nParts;                     /* 0x008 */
  char nFloor;                      /* 0x009 */
  uchar padA[0xD - 0xA];
  uchar Light_no;                   /* 0x00D */
  uchar padE[0x10 - 0xE];
  ulong Attr;                       /* 0x010 */
  ulong pTmd;                       /* 0x014 */
  uchar pad18[0x20 - 0x18];
  short M[3][3];                    /* 0x020 */
  short pad32;                      /* 0x032 */
  long Pos_x;                       /* 0x034 */
  long Pos_y;                       /* 0x038 */
  long Pos_z;                       /* 0x03C */
  short Old_x;                      /* 0x040 */
  short Old_y;                      /* 0x042 */
  short Old_z;                      /* 0x044 */
  ushort Attribute;                 /* 0x046 */
  uchar Tpage;                      /* 0x048 */
  uchar Clut;                       /* 0x049 */
  uchar Type;                       /* 0x04A: OM_TYPE_* */
  uchar pad4B;                      /* 0x04B */
  MATRIX Workm;                     /* 0x04C */
  short Cdir_x;                     /* 0x06C */
  short Cdir_y;                     /* 0x06E */
  short Cdir_z;                     /* 0x070 */
  uchar pad72[0x74 - 0x72];
  ulong Poly_rgb;                   /* 0x074 */
  MATRIX *pSuper;                   /* 0x078 */
  void *pLight;                     /* 0x07C */
  uchar At_no;                      /* 0x080: an OM_ATD starts here, as in ENEMY_WORK */
  uchar pad81[0xAE - 0x81];
  ushort At_sca_info;               /* 0x0AE: the OM_ATD's Sca_info, SCAF_* */
  uchar padB0[0xBA - 0xB0];
  ushort At_em_flg;                 /* 0x0BA: the OM_ATD's At_em_flg */
  uchar padBC[0xC0 - 0xBC];
  uchar Push_cnt;                   /* 0x0C0 */
  uchar Sca_id;                     /* 0x0C1, also the index into G.pOm_flg (om.c) */
  uchar Flg_no;                     /* 0x0C2 */
  uchar Kira_type;                  /* 0x0C3 */
  uchar *pParts;                    /* 0x0C4 */
  uchar padC8[0x130 - 0xC8];
  ulong unk130;                     /* 0x130 */
  uchar pad134[0x184 - 0x134];
  ulong pAnim;                      /* 0x184 */
  uchar pad188[0x18C - 0x188];
  short Pos_spd;                    /* 0x18C, Om_move_01 */
  short Pos_spd_add;                /* 0x18E */
  short Fall_spd;                   /* 0x190 */
  short Om_ground;                  /* 0x192 */
} OM_WORK;

/* A shot hit box, as at ENEMY_WORK.Hit_bot */
typedef struct SHOT_BOX {
  short Bot;             /* 0x00: y offsets from pM */
  short Top;             /* 0x02 */
  uchar Rate0;           /* 0x04: /256 of the box height, damage zone bounds from Bot */
  uchar Rate1;           /* 0x05 */
  short R;               /* 0x06: added to the shot's width and depth */
  MATRIX *pM;            /* 0x08 */
} SHOT_BOX;

/* An entry of the list at G.pOm_flg: an object that can be hit */
typedef struct SCA_OBJ {
  ushort Flg;            /* 0x00: 0xFF = off */
  ushort No;             /* 0x02: set from the hit data (Blast_at_ck_obj) */
  OM_WORK *pOm;          /* 0x04 */
  SHOT_BOX S;             /* 0x08 */
  ulong unk14;           /* 0x14 */
} SCA_OBJ;

struct ENEMY_WORK;

/* Object texture work (Cc_work) and Obj_model_set: what it animates */
#define CCF_COL 0x20 /* animates the colors (Col_chg_init) */
#define CCF_TEX 0x40 /* animates the texture (Tex_chg_init) */

/* OM_ATD.At_flg bits */
#define ATF_CLIMB 0x7       /* an object to climb on (Oba_climb_set) */
#define ATF_NO_SCA 0x80     /* walls do not stop it (no Sca_ck_hit) */

/* A collision block (0x40 bytes), as at ENEMY_WORK+0x80. Linked from Oba_work. */
typedef struct OM_ATD {
  uchar No;              /* 0x00 */
  uchar At_flg;          /* 0x01: ATF_* */
  uchar At_type;         /* 0x02: 0 player, 1 partner, 2 enemy, 3/4 object (Oba_att_tbl index) */
  uchar At_em_no;        /* 0x03: Em_no of the last block that touched it, 0xFF none */
  struct ENEMY_WORK *pEm; /* 0x04 */
  long Pos_x;            /* 0x08 */
  long Pos_y;            /* 0x0C */
  long Pos_z;            /* 0x10 */
  short Old_x;           /* 0x14 */
  short Old_y;           /* 0x16 */
  short Old_z;           /* 0x18 */
  ushort At_w;           /* 0x1A */
  ushort At_d;           /* 0x1C */
  ushort At_h;           /* 0x1E */
  ushort Old_w;          /* 0x20 */
  ushort Old_d;          /* 0x22 */
  short Ofs_x;           /* 0x24 */
  short Ofs_y;           /* 0x26 */
  short Ofs_z;           /* 0x28 */
  short unk2A;           /* 0x2A */
  short unk2C;           /* 0x2C */
  ushort Sca_info;       /* 0x2E: SCAF_* */
  MATRIX *pSuper;        /* 0x30 */
  struct OM_ATD *pNext;  /* 0x34 */
  uchar Em_no;           /* 0x38: Em_no_get of the owner */
  char Slope;            /* 0x39 */
  ushort At_em_flg;      /* 0x3A: 0x8000 >> Em_no of each block that touched it */
  ulong pSca_hit_data;   /* 0x3C: the SCA_DATA last hit */
} OM_ATD;

/* A hit record filled by Oba_climb_step_set. */
typedef struct OM_HIT {
  short X0;              /* 0x00 */
  short Z0;              /* 0x02 */
  short X1;              /* 0x04 */
  short Z1;              /* 0x06 */
  ushort Id;             /* 0x08 */
  ushort Type;           /* 0x0A: SCAT_* (sca.h) */
  ulong Floor;           /* 0x0C */
  uchar At_type;         /* 0x10: the block's At_type */
  uchar Em_no;           /* 0x11: the block's Em_no */
  uchar pad12[2];        /* 0x12 */
  OM_ATD *pAt;           /* 0x14 */
} OM_HIT;

/* Where the hit box of a blast is, for Blast_at_ck, Blast_at_ck_obj and Blast_at_ck_em. */
typedef struct OM_ESP_SET {
  long *pPos;            /* 0x0 */
  short Ofs_x;           /* 0x4: turned by Dir; only Blast_at_ck adds x and z */
  short Ofs_y;           /* 0x6: never read */
  short Ofs_z;           /* 0x8 */
  short padA;            /* 0xA */
  short Dir;             /* 0xC */
  short padE;            /* 0xE */
} OM_ESP_SET;

#endif
