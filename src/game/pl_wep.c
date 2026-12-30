#include "types.h"
#include "om_work.h"
#include "em_work.h"
#include "be_flg.h"
#include "msl_func.h"
#include "game_work.h"
#include "prim.h"
#include "byteorder.h"
#include "em_sub.h"
#include "libgte.h"
#include "angle.h"
#include "misc_bgm.h"
#include "sce_at.h"
#include "sub.h"
#include "sca.h"
#include "sys_flg.h"
#include "esp.h"
#include "em_func.h"
#include "tera.h"
#include "sound.h"
#include "joint.h"
#include "mojidisp.h"
#include "md_sub.h"
#include "spl_auto.h"
#include "light.h"
#include "moji_sub.h"
#include "item_id.h"
#include "debug_print.h"
#include "em_id.h"

/* Player weapons: weapon init handlers, the bow and its homing helpers. */

/* 8-byte record set and cleared by pl_bow (layout from Bow_lamp_set). */
typedef struct BOW_HIT {
  uchar Flg;
  uchar pad;
  short No;
  long Data;
} BOW_HIT;

/* 0x58-byte sprite record, 6 of them in Bow_lamp; starts like BOW_HIT. */
typedef struct BOW_SPR {
  uchar Flg;             /* 0x00 */
  uchar pad;             /* 0x01 */
  short No;              /* 0x02 */
  long *pPos;            /* 0x04 */
  POLY_FT4 Prim[2];      /* 0x08 */
} BOW_SPR;

/* An arrow part (parts 15-20 of the player), from its Free work on (pl_bow). */
typedef struct BOW_FREE {
  uchar R_0;             /* 0x74: state, 0xFF = free */
  uchar Hit_no;          /* 0x75 */
  short Dir_y;           /* 0x76 */
  ENEMY_WORK *pAe;       /* 0x78 */
  short Ground;          /* 0x7C */
  short Spd;             /* 0x7E */
  uchar Wait;            /* 0x80 */
  uchar Acc;             /* 0x81 */
  uchar pad82[3];        /* 0x82 */
  char Timer1;           /* 0x85 */
  char Fire;             /* 0x86 */
  uchar pad87[0xD];      /* 0x87 */
  short Timer0;          /* 0x94 */
  short Timer3;          /* 0x96 */
  uchar pad98[4];        /* 0x98 */
  short Size_x;          /* 0x9C */
  short Size_y;          /* 0x9E */
  short Size_z;          /* 0xA0 */
  uchar padA2[0xA];      /* 0xA2 */
  short Hit_left;        /* 0xAC: enhanced mine: hits left before it blows up */
  short Home_cnt;        /* 0xAE: enhanced mine: ticks it still turns toward the target */
  uchar padB0[2];        /* 0xB0 */
  short Last_z;          /* 0xB2 */
  short Last_x;          /* 0xB4 */
} BOW_FREE;

#define BOW_FP(pP) ((BOW_FREE *)(pP)->Free)

/* A point and its radius (Em_at_point_ck). */
typedef struct HIT_SV {
  short vx, vy, vz;      /* 0x00 */
  short R;               /* 0x06 */
} HIT_SV;

/* The hit box at ENEMY_WORK + 0x134 (Em_at_point_ck). */
typedef struct EM_BOX {
  short Top;             /* 0x00: from pM's y */
  short Bot;             /* 0x02 */
  uchar Top_rate;        /* 0x04: /256 of the height */
  uchar Bot_rate;        /* 0x05 */
  short R;               /* 0x06 */
  MATRIX *pM;            /* 0x08 */
} EM_BOX;

void Bow_lamp_set(BOW_HIT *pH, short No, long Data);
void Bow_lamp_off(BOW_HIT *pH);
short Rot_3D(long Vx, long Vz);
ulong Bow_goto_parts_no(ENEMY_WORK *pTa, MATRIX *pM, void *pBow_t);
long Goto_pro(short Tdir, short Pdir, short Add_dir, short *pDir);
void Bow_3D(SVECTOR *pTs, SVECTOR *pRot);

void __cvt_fp2unsigned();
extern void *Aim_dat_tbl[];
void Bow_lamp_y_ck(BOW_SPR *p, ENEMY_WORK *pEm);

ulong Blast_at_ck_obj(OM_ESP_SET *pSet, OM_HIT_DAT *pDat);
void Bow_lamp_draw(void);
long Em_ck(ENEMY_WORK *pEm, ulong Max);
long Em_at_point_ck(MATRIX *pM, HIT_SV *pV, ENEMY_WORK *pEm);
void pl_bow_reset(ENEMY_WORK *);
struct AIM_DAT;
ulong Weapon_at_ck(struct MATRIX *, struct AIM_DAT *, ulong);
void Plw06_init(ENEMY_WORK *);

ENEMY_WORK *Bow_Lim_dir_ck(VECTOR *pV, short Cdir_y, ulong Lim, short Dir);

void Plw_set(ENEMY_WORK *);
void Plw0c_init(ENEMY_WORK *);
long Blast_at_ck_em(ENEMY_WORK *pSelf, OM_ESP_SET *pSet, OM_HIT_DAT *pDat);
long Blast_at_ck(OM_ESP_SET *pSet, OM_HIT_DAT *pDat);
void Time_bonus_put(void);
void Plw0e_init(ENEMY_WORK *);
void Weapon_hide(ENEMY_WORK *);
void Plw02_init(ENEMY_WORK *);
void Weapon_cls(ENEMY_WORK *);
void Bow_lamp_col(ulong *p, ulong v);
void Plw10_init(ENEMY_WORK *);
void Mag_set(ENEMY_WORK *pEm);
uchar pl_bow_init(ENEMY_WORK *pEm);
void Bonus_add(long a, long b);
void Em_bonus_add(uchar Id, ulong Flg);
uchar pl_bow_cnt(void);
void Mag_down(ENEMY_WORK *pEm);
void Plw0d_init(ENEMY_WORK *);
long *Obj_search(ENEMY_WORK *pEm, ulong Max);
void Non_init(ENEMY_WORK *pEm);
long pl_bow_clr(ENEMY_WORK *pEm);

void pl_bow(ENEMY_WORK *pEm);
void Bow_lamp_init(void);
void Plw0b_init(ENEMY_WORK *);
ulong Bow_near_ck(long *pPos, long Range1, long Range2);

/* A damage record: three 10-bit damages in Dm (near, middle, far: Weapon_at_ck picks by distance), and in Cnt and
   Flg three 5-bit values in the same order. */
typedef struct PL_DM {
  ulong Dm;              /* 0x0 */
  ushort Cnt;            /* 0x4 */
  ushort Flg;            /* 0x6 */
} PL_DM;

/* A 0x20-byte aim record (Weapon_at_ck, Weapon_at_ck_obj); the caller passes a table of them. */
typedef struct AIM_DAT {
  short unk0;            /* 0x00 */
  short Spread_div;      /* 0x02 */
  short Spread_x;        /* 0x04 */
  uchar pad6[6];         /* 0x06 */
  short Dir;             /* 0x0C */
  short W_x;             /* 0x0E */
  short unk10;           /* 0x10 */
  short Mid_len;         /* 0x12 */
  short Far_len;         /* 0x14 */
  short Range;           /* 0x16 */
  uchar pad18[4];        /* 0x18 */
  ulong **pDm_tbl;       /* 0x1C */
} AIM_DAT;

/* A row of Pl_mag, picked through Pl_wep_mag_type (Mag_set). */
typedef struct WEP_FIRE {
  uchar Parts;           /* 0x00 */
  char Timer;            /* 0x01 */
  uchar Len;             /* 0x02 */
  uchar Timer3;          /* 0x03 */
  short Dir;             /* 0x04 */
} WEP_FIRE;

PL_DM Em10_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x03211864, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x06419064, 0x3DEF, 0x1084}, {0x06E1B86E, 0x3DEF, 0x0421}, {0x0C8320C8, 0x3DEF, 0x2108}, {0x08C2308C, 0x3DEF, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x0320C832, 0x14A5, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x03211864, 0x14A5, 0x0000}, {0x0170601A, 0x14A5, 0x0000}, {0x0170601A, 0x14A5, 0x0000}, {0x04616878, 0x14A5, 0x0000}, {0x05014050, 0x18C6, 0x0000}};
PL_DM Em20_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x02D0DC55, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x05F17C5F, 0x3DEF, 0x1084}, {0x06E1B86E, 0x3DEF, 0x0421}, {0x0C8320C8, 0x3DEF, 0x2108}, {0x08220882, 0x3DEF, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x0320C832, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x02D0DC55, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x03C12C78, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em21_damage_tbl[20] = {{0x00C0300C, 0x2529, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x01E0A03C, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x05014050, 0x14A5, 0x1084}, {0x06419064, 0x14A5, 0x0421}, {0x0C8320C8, 0x14A5, 0x2108}, {0x06419064, 0x14A5, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x00F03C0F, 0x14A5, 0x0000}, {0x00D03810, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x01E0A03C, 0x14A5, 0x0000}, {0x0170601A, 0x14A5, 0x0000}, {0x0170601A, 0x14A5, 0x0000}, {0x0320F050, 0x14A5, 0x0000}, {0x00F03C0F, 0x0C63, 0x0000}};
PL_DM Em22_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x0280C850, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x0691A469, 0x3DEF, 0x1084}, {0x0C8320C8, 0x3DEF, 0x0421}, {0x06E1B86E, 0x3DEF, 0x2108}, {0x08C2308C, 0x3DEF, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x01E0781E, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x0280C850, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x03C12C69, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em23_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x0280C84B, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x05F17C5F, 0x3DEF, 0x1084}, {0x0C8320C8, 0x3DEF, 0x0421}, {0x0781E078, 0x3DEF, 0x2108}, {0x0A0280A0, 0x3DEF, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x02308C23, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x0280C84B, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x03C12C64, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em25_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x0280C850, 0x14A5, 0x0000}, {0x25896258, 0x14A5, 0x0000}, {0x06419064, 0x3DEF, 0x1084}, {0x0C8320C8, 0x3DEF, 0x0421}, {0x06E1B86E, 0x3DEF, 0x2108}, {0x08220882, 0x3DEF, 0x0842}, {0x320C8320, 0x14A5, 0x1084}, {0x00D0340D, 0x0842, 0x0000}, {0x02308C23, 0x14A5, 0x0000}, {0x00D0380F, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x0842, 0x0000}, {0x0280C850, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x01706019, 0x14A5, 0x0000}, {0x03C11864, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em30_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00F04012, 0x14A5, 0x0000}, {0x00F04012, 0x14A5, 0x0000}, {0x01E08C2A, 0x14A5, 0x0000}, {0x04110441, 0x14A5, 0x0000}, {0x0370DC37, 0x4A52, 0x1084}, {0x03C0F03C, 0x4A52, 0x0421}, {0x06419064, 0x4A52, 0x2108}, {0x04611846, 0x4A52, 0x0842}, {0x15E5795E, 0x14A5, 0x1084}, {0x01004010, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x00F04012, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x14A5, 0x0000}, {0x01E08C2A, 0x14A5, 0x0000}, {0x0190681C, 0x14A5, 0x0000}, {0x0190681C, 0x14A5, 0x0000}, {0x02D0C839, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em34_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x01E08C2D, 0x14A5, 0x0000}, {0x04110441, 0x14A5, 0x0000}, {0x0370DC37, 0x4A52, 0x1084}, {0x04611846, 0x4A52, 0x0421}, {0x04110441, 0x4A52, 0x2108}, {0x05F17C5F, 0x4A52, 0x0842}, {0x1F57D5F5, 0x14A5, 0x1084}, {0x01004010, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x14A5, 0x0000}, {0x01E08C2D, 0x14A5, 0x0000}, {0x01906C1D, 0x14A5, 0x0000}, {0x01906C1D, 0x14A5, 0x0000}, {0x02D0C83C, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em35_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x01E08C2D, 0x14A5, 0x0000}, {0x04110441, 0x14A5, 0x0000}, {0x0370DC37, 0x4A52, 0x1084}, {0x04611846, 0x4A52, 0x0421}, {0x04110441, 0x4A52, 0x2108}, {0x05F17C5F, 0x4A52, 0x0842}, {0x1F57D5F5, 0x14A5, 0x1084}, {0x01004010, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x00F04413, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x14A5, 0x0000}, {0x01E08C2D, 0x14A5, 0x0000}, {0x01906C1D, 0x14A5, 0x0000}, {0x01906C1D, 0x14A5, 0x0000}, {0x02D0C83C, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em36_damage_tbl[20] = {{0x00701C07, 0x2529, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x01907828, 0x14A5, 0x0000}, {0x0320C832, 0x14A5, 0x0000}, {0x02D0B42D, 0x4A52, 0x1084}, {0x03C0F03C, 0x4A52, 0x0421}, {0x0370DC37, 0x4A52, 0x2108}, {0x05515455, 0x4A52, 0x0842}, {0x1F57D5F5, 0x14A5, 0x1084}, {0x00C0300C, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x00601806, 0x0421, 0x0000}, {0x00601806, 0x14A5, 0x0000}, {0x01907828, 0x14A5, 0x0000}, {0x01405818, 0x14A5, 0x0000}, {0x01405818, 0x14A5, 0x0000}, {0x0230A032, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em38_damage_tbl[20] = {{0x00701C07, 0x2529, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x01907828, 0x14A5, 0x0000}, {0x0320C832, 0x14A5, 0x0000}, {0x02D0B42D, 0x4A52, 0x1084}, {0x03C0F03C, 0x4A52, 0x0421}, {0x0370DC37, 0x4A52, 0x2108}, {0x05515455, 0x4A52, 0x0842}, {0x0DC370DC, 0x14A5, 0x1084}, {0x00C0300C, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x00A0300E, 0x14A5, 0x0000}, {0x00601806, 0x0421, 0x0000}, {0x00601806, 0x14A5, 0x0000}, {0x01907828, 0x14A5, 0x0000}, {0x01405818, 0x14A5, 0x0000}, {0x01405818, 0x14A5, 0x0000}, {0x0230A032, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
PL_DM Em3f_damage_tbl[20] = {{0x00A0280A, 0x2529, 0x0000}, {0x01204C14, 0x14A5, 0x0000}, {0x01204C14, 0x14A5, 0x0000}, {0x02D0C83C, 0x14A5, 0x0000}, {0x04B12C4B, 0x14A5, 0x0000}, {0x0781E078, 0x4A52, 0x1084}, {0x06419064, 0x4A52, 0x0421}, {0x06419064, 0x4A52, 0x2108}, {0x06419064, 0x4A52, 0x0842}, {0x19565595, 0x14A5, 0x1084}, {0x01004010, 0x14A5, 0x0000}, {0x00501405, 0x14A5, 0x0000}, {0x01204C14, 0x14A5, 0x0000}, {0x00802008, 0x0421, 0x0000}, {0x00802008, 0x14A5, 0x0000}, {0x02D0C83C, 0x14A5, 0x0000}, {0x01C0741E, 0x14A5, 0x0000}, {0x01C0741E, 0x14A5, 0x0000}, {0x0370F046, 0x14A5, 0x0000}, {0x0280A028, 0x18C6, 0x0000}};
void *pEnemy_damage_tbl[48] = {Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em20_damage_tbl, Em21_damage_tbl, Em22_damage_tbl, Em23_damage_tbl, Em22_damage_tbl, Em25_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em23_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em30_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em30_damage_tbl, Em34_damage_tbl, Em35_damage_tbl, Em36_damage_tbl, Em10_damage_tbl, Em38_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em10_damage_tbl, Em3f_damage_tbl};
AIM_DAT Aim_dat[20] = {
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -300, 500, 100, 0, 0, 700, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, 300, 1512, 800, 3000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -500, 600, 600, 900, 900, 900, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -500, 600, 600, 900, 900, 900, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -500, 600, 600, 900, 900, 900, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -500, 600, 600, 900, 900, 900, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -500, 500, 1800, 1000, 1000, 1000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 2000, 2000, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -400, 200, 200, 900, 900, 900, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, -300, 1024, 800, 2000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x400, {0, 0, 0, 0, 0, 0}, 300, 1512, 800, 3000, 6000, 30000, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl},
    {0x0, 0x1000, 0x0, {0, 0, 0, 0, 0, 0}, -400, 100, 100, 700, 700, 700, {0, 0, 0, 0}, (ulong **)pEnemy_damage_tbl}};
void *Aim_dat_tbl[16] = {Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat, Aim_dat};
uchar Pl_bow_hit_parts[0xC0] = {0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x06, 0x08, 0x00, 0x01, 0x03, 0x06, 0x00, 0x00, 0x00, 0x00, 0x01, 0x08, 0x0F, 0x12, 0x00, 0x02, 0x0F, 0x12, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x04, 0x0C, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x0F, 0x12, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x08, 0x02, 0x05, 0x00, 0x01, 0x0A, 0x0D, 0x01, 0x02, 0x03, 0x04, 0x00, 0x08, 0x02, 0x05, 0x00, 0x02, 0x0B, 0x0E, 0x00, 0x02, 0x0B, 0x0E, 0x00, 0x02, 0x0B, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0C, 0x14, 0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x01, 0x0A, 0x0D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x04};
char Plw_name[0x28] = "bio19/data/pld/pl00w00.plw";
void *Pl_weapon_init[24] = {Non_init, Non_init, Plw02_init, Plw02_init, Non_init, Non_init, Plw06_init, Plw06_init, Plw06_init, Plw06_init, Non_init, Plw0b_init, Plw0c_init, Plw0d_init, Plw0e_init, Plw0e_init, Plw10_init, Plw02_init, Plw02_init, Non_init, Plw0c_init, Non_init, Non_init, Non_init};
uchar Dodge_order_tbl[0x20] = {0x01, 0x02, 0x03, 0x00, 0x02, 0x01, 0x03, 0x00, 0x03, 0x01, 0x02, 0x00, 0x04, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x06, 0x07, 0x08, 0x00, 0x07, 0x06, 0x08, 0x00, 0x08, 0x06, 0x07, 0x00};
uchar Pl_wep_mag_type[0x16] = {0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x02, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00};
WEP_FIRE Pl_mag[4] = {{0x16, 0, 0x1E, 2, 0x400}, {0x16, 0, 0x1E, 2, 0x400}, {0x17, -50, 0x32, 0, 0x400}, {0x16, 0, 0x1E, 2, 0x400}};
uchar lbl_8020C48E[0x16] = {0x00, 0x01, 0x00, 0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
OM_HIT_DAT Bow_blast_dat = {0xE4, 0x1B, 1000, -1000, 5, 5, 1000, 1000, 60, 1500, 1500, 60};
OM_HIT_DAT Bow_burst_dat = {0xE4, 0x1B, 1000, -1000, 10, 10, 500, 500, 40, 500, 500, 40};
uchar Bow_lamp[0x210];
char Time_bonus_fmt[7] = "[%dsec";
PARTS_W *pPlw_parts;
PARTS_W *pPlw_oya;
signed char Time_bonus_bounce;
ushort Time_bonus_old;
uchar Bonus_chain;
uchar Pl_mv05_cnt;
uchar Pl_neck_timer;
uchar Aim_dir;
uchar Pl_life_lv;
ulong Plw_hand_tmd;

void Weapon_cls(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pO;
  ulong n;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 21;
  pO->pTmd = pP->pTmd;
  n = ((ulong *)Plw_hand_tmd)[-1];
  pEm->Parts_num -= n;
}

void Weapon_hide(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong n;
  PARTS_W *pO;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 21;
  pO->pTmd = pP->pTmd;
  n = ((ulong *)Plw_hand_tmd)[-1];
  pP = pEm->pSin_parts_ptr + 21;
  do {
    pP->Be_flg = 0;
    pP->Be_flg2 = 0;
    pP++;
  } while (--n != 0);
}

void Plw_set(ENEMY_WORK *pEm) {
  PARTS_W *pO;

  pO = pEm->pSin_parts_ptr + 4;
  pO->pTmd = Plw_hand_tmd;
  ((void (*)(ENEMY_WORK *))Pl_weapon_init[pEm->Type & PL_TYPE_WEAPON_MASK])(pEm);
}

void Non_init(ENEMY_WORK *pEm) {
}

void Plw02_init(ENEMY_WORK *pEm) {
  PARTS_W *pO;
  PARTS_W *pP;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg = 0;
  pP->Be_flg2 |= 0xB;
  pP->pSuper = &pO->Workm;
  pP->pOya_parts = &pO->Be_flg;
  pP->Pos_x = 0;
  pP->Pos_y = 150;
  pP->Pos_z = 0;
}

void Plw06_init(ENEMY_WORK *pEm) {
  pPlw_oya = pEm->pSin_parts_ptr + 4;
  pPlw_parts = pEm->pSin_parts_ptr + 22;
  pPlw_parts->Be_flg = PBE_ACTIVE;
  pPlw_parts->Be_flg2 |= 0xB;
  pPlw_parts->pSuper = &pPlw_oya->Workm;
  pPlw_parts->pOya_parts = &pPlw_oya->Be_flg;
  pPlw_parts->Pos_x = 81;
  pPlw_parts->Pos_y = 644;
  pPlw_parts->Pos_z = 55;
  pPlw_parts->Timer3 = 255;
}

void Plw0b_init(ENEMY_WORK *pEm) {
  pPlw_oya = pEm->pSin_parts_ptr + 4;
  pPlw_parts = pEm->pSin_parts_ptr + 22;
  pPlw_parts->Be_flg = PBE_ACTIVE;
  pPlw_parts->Be_flg2 |= 0xB;
  pPlw_parts->pSuper = &pPlw_oya->Workm;
  pPlw_parts->pOya_parts = &pPlw_oya->Be_flg;
  pPlw_parts->Pos_x = -196;
  pPlw_parts->Pos_y = 395;
  pPlw_parts->Pos_z = 0;
}

void Plw0c_init(ENEMY_WORK *pEm) {
  PARTS_W *pO;
  PARTS_W *pP;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg = PBE_ACTIVE;
  pP->Be_flg2 |= 0xB;
  pP->pSuper = &pO->Workm;
  pP->pOya_parts = &pO->Be_flg;
  pP->Pos_x = 67;
  pP->Pos_y = 441;
  pP->Pos_z = 68;
}

void Plw0d_init(ENEMY_WORK *pEm) {
  PARTS_W *pO;
  PARTS_W *pP;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg = 0;
  pP->Be_flg2 |= 0xB;
  pP->pSuper = &pO->Workm;
  pP->pOya_parts = &pO->Be_flg;
  pP->Pos_x = 0;
  pP->Pos_y = 150;
  pP->Pos_z = 0;
}

void Plw0e_init(ENEMY_WORK *pEm) {
  PARTS_W *pO;
  PARTS_W *pP;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg = 0;
  pP->Be_flg2 |= 0xB;
  pP->pSuper = &pO->Workm;
  pP->pOya_parts = &pO->Be_flg;
  pP->Pos_x = -50;
  pP->Pos_y = 440;
  pP->Pos_z = 10;
}

void Plw10_init(ENEMY_WORK *pEm) {
  PARTS_W *pO;
  PARTS_W *pP;

  pO = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg = PBE_ACTIVE;
  pP->Be_flg2 |= 0xB;
  pP->pSuper = &pO->Workm;
  pP->pOya_parts = &pO->Be_flg;
  pP->Pos_x = -29;
  pP->Pos_y = 126;
  pP->Pos_z = 13;
  pP->Timer3 = 255;
}

long Em_ck(ENEMY_WORK *pEm, ulong Max) {
  GAME_WORK *g;
  ulong Best;
  ENEMY_WORK *pBest;
  ENEMY_WORK *pBest2;
  ulong n;
  ENEMY_WORK **pp;
  ENEMY_WORK *pE;
  long dx;
  long dz;
  ulong Best2;
  ulong d;
  VECTOR V;

  g = &G;
  Best = 0x7FFFFFFF;
  pBest = 0;
  Best2 = 0x7FFFFFFF;
  pBest2 = 0;
  n = g->Em_cnt;
  if (n == 0) {
    pEm->pEnemy_ptr = pEm;
    return 0;
  }
  if (Max != 0) {
    Best = Max;
  }
  pp = &G.pEnemy[2];
  do {
    pE = *pp;
    if (!(pE->Be_flg & BE_ACTIVE)) {
      pp++;
      continue;
    }
    if (pE->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      pp++;
      continue;
    }
    if (pE->Life < 0) {
      pp++;
      continue;
    }
    dx = (pEm->Pos_x - pE->Pos_x) >> 1;
    dz = (pEm->Pos_z - pE->Pos_z) >> 1;
    d = SquareRoot0(dx * dx + dz * dz);
    V.vx = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[0];
    V.vy = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[1];
    V.vz = pE->pSin_parts_ptr[pE->Neck_no].Workm.t[2];
    if (Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, &V, 0x40, 1) == 0) {
      if (!(pE->Type & TYPE_NO_TARGET)) {
        if (Best > d) {
          Best = d;
          pBest = pE;
        }
      } else if (Best2 > d) {
        Best2 = d;
        pBest2 = pE;
      }
    }
    pp++;
  } while (pp != g->pEnemy_end);
  if (pBest != 0) {
    pEm->pEnemy_ptr = pBest;
    return 1;
  }
  if (pBest2 != 0) {
    pEm->pEnemy_ptr = pBest2;
    return 1;
  }
  pEm->pEnemy_ptr = pEm;
  return 0;
}

long Em_at_point_ck(MATRIX *pM, HIT_SV *pV, ENEMY_WORK *pEm) {
  EM_BOX *pX;
  MATRIX *pB;
  long Top;
  long Bot;
  long h;
  VECTOR V;
  ulong d;
  short dx;
  short dz;
  short Dist;

  pX = (EM_BOX *)&pEm->Hit_bot;
  pB = pX->pM;
  Top = pB->t[1] + pX->Top;
  Bot = pB->t[1] + pX->Bot;
  h = Top - Bot;
  ApplyMatrix(pM, (SVECTOR *)pV, &V);
  V.vx += pM->t[0];
  V.vy += pM->t[1];
  V.vz += pM->t[2];
  d = Top - V.vy;
  if (d > h) {
    return 0;
  }
  dx = pB->t[0] - V.vx;
  dz = pB->t[2] - V.vz;
  Dist = SquareRoot0(dx * dx + dz * dz);
  if (Dist > pV->R + pX->R) {
    return 0;
  }
  Bot = Top;
  Top += (h * pX->Top_rate) >> 8;
  Bot += (h * pX->Bot_rate) >> 8;
  if (Top < V.vy) {
    if (!(pEm->Damage_flg & DMGF_NO_SPREAD)) {
      return 1;
    }
    return 0;
  }
  if (Bot > V.vy) {
    if (!(pEm->Damage_flg & DMGF_NO_HIGH)) {
      return 4;
    }
    return 0;
  }
  return 2;
}

long Pl_dodge_ck(long *pPos, long *pOld, PL_HIT *pHit, ENEMY_WORK *pPl) {
  SVECTOR Rot;
  VECTOR V;
  MATRIX M;
  ulong d;

  Rot.vx = 0;
  Rot.vy = -pHit->Dir;
  Rot.vz = 0;
  RotMatrix(&Rot, &M);
  V.vx = pPl->Pos_x - pHit->pPos[0];
  V.vy = 0;
  V.vz = pPl->Pos_z - pHit->pPos[2];
  ApplyMatrixLV(&M, &V, &V);
  V.vx -= pHit->pSize[0];
  V.vz -= pHit->pSize[1];
  d = pHit->pSize[2] - V.vx;
  if (d > pHit->pSize[2] * 2) {
    return 0;
  }
  d = pHit->pSize[3] - V.vz;
  if (d > pHit->pSize[3] * 2) {
    return 0;
  }
  pPl->Be_flg |= BE_DODGE;
  pPl->pDodge_pos = pPos;
  pPl->pDodge_em_pos = pOld;
  pPl->Dodge_flg = pHit->Flg;
  return 1;
}

static inline ulong Aim_ck_c(VECTOR *pV, ulong W_top, ulong Mul_div, long R) {
  short Top;
  short W;
  short Div;
  short Mul;
  short t;
  short Lim;

  Top = W_top & 0xFFFF;
  W = W_top >> 16;
  Div = Mul_div & 0xFFFF;
  Mul = Mul_div >> 16;
  if (Top > pV->vy) {
    return 0;
  }
  t = -Mul * pV->vy / Div;
  Lim = t - W - R;
  if (pV->vz < Lim) {
    return 0;
  }
  t *= -1;
  Lim = t + W + R;
  if (pV->vz > Lim) {
    return 0;
  }
  return 1;
}

static inline ulong Aim_ck_d(VECTOR *pV, ulong W_top, ulong Mul_div) {
  short Top;
  short W;
  short Div;
  short Mul;
  short t;
  short Lim;

  Top = W_top & 0xFFFF;
  W = W_top >> 16;
  Div = Mul_div & 0xFFFF;
  Mul = Mul_div >> 16;
  t = -Mul * pV->vy / Div;
  Lim = t - W;
  if (pV->vx < Lim) {
    return 0;
  }
  t *= -1;
  Lim = t + W;
  if (pV->vx > Lim) {
    return 0;
  }
  return 1;
}

ulong Weapon_at_ck(MATRIX *pM, AIM_DAT *pDat, ulong No) {
  MATRIX Mt;
  VECTOR V;
  VECTOR V2;
  VECTOR Vh;
  VECTOR V2h;
  ulong *pRec;
  ENEMY_WORK **pp;
  ENEMY_WORK **pEnd;
  ENEMY_WORK *pEm;
  ENEMY_WORK *pHit;
  SHOT_BOX *pS;
  long X0;
  long X1;
  SHOT_BOX *pSh;
  MATRIX *pOm;
  long *pPos;
  long Dm;
  ulong Cnt;
  long D0;
  long D1;
  long Best;
  ulong Hit;
  ulong Dir;
  ushort Flg;

  Best = 0x7FFFFFFF;
  Hit = 0;
  pDat += No - 1;
  pPos = pM->t;
  TransposeMatrix(pM, &Mt);
  SetRotMatrix(&Mt);
  pEnd = G.pEnemy_end;
  for (pp = &G.pEnemy[1]; ++pp != pEnd;) {
    pEm = *pp;
    pS = (SHOT_BOX *)&pEm->Hit_bot;
    if (!(pEm->Be_flg & BE_ACTIVE)) {
      continue;
    }
    if (pEm->Damage_cnt) {
      continue;
    }
    if (pEm->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      continue;
    }
    pOm = pS->pM;
    if (Sca_ck_line((VECTOR *)pPos, (VECTOR *)pOm->t, 0x40, 1)) {
      continue;
    }
    D0 = (pPos[0] - pOm->t[0]) >> 1;
    D1 = (pPos[2] - pOm->t[2]) >> 1;
    D0 = SquareRoot0(D0 * D0 + D1 * D1) << 1;
    if (D0 > Best) {
      continue;
    }
    if (D0 > pDat->Range + pS->R) {
      continue;
    }
    V.vx = pOm->t[0] - pM->t[0];
    V.vy = 0;
    V.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V, &V);
    if (!Aim_ck_c(&V, (pDat->W_x << 16) | (ushort)pDat->Dir, (pDat->Spread_x << 16) | (ushort)pDat->Spread_div, pS->R)) {
      continue;
    }
    V.vx = pOm->t[0] - pM->t[0];
    V.vy = pOm->t[1] + pS->Bot - pM->t[1] + (pS->R >> 1);
    V.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V, &V);
    V2.vx = pOm->t[0] - pM->t[0];
    V2.vy = pOm->t[1] + pS->Top - pM->t[1] - (pS->R >> 1);
    V2.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V2, &V2);
    if (V2.vx < 0 || V.vx > 0) {
      if (!Aim_ck_d(&V, (pDat->unk10 << 16) | (ushort)pDat->Dir, (pDat->unk0 << 16) | (ushort)pDat->Spread_div)) {
        if (!Aim_ck_d(&V2, (pDat->unk10 << 16) | (ushort)pDat->Dir, (pDat->unk0 << 16) | (ushort)pDat->Spread_div)) {
          continue;
        }
      }
      if (V2.vx < 0 && (pEm->Damage_flg & DMGF_NO_HIGH)) {
        continue;
      }
      if (pEm->Damage_flg & DMGF_NO_SPREAD) {
        continue;
      }
      Best = D0;
      Hit = 0;
      pHit = pEm;
      Vh = V;
      V2h = V2;
      pSh = pS;
    } else {
      Best = D0;
      Hit = 1;
      pHit = pEm;
      Vh = V;
      V2h = V2;
      pSh = pS;
    }
  }
  if (Best == 0x7FFFFFFF) {
    return 0;
  }
  pHit->Damage_no = No;
  if (No == ITEM_EAGLE_6_0 && (Rnd() & 0xF) == 2) {
    pHit->Damage_no = ITEM_MAGNUM;
    No = ITEM_MAGNUM;
    pDat++;
  }
  pRec = pDat->pDm_tbl[pHit->Id - 16];
  pRec = ((ulong (*)[2])pRec)[No - 1];
  pRec = pRec = pRec;
  pHit->Tmp_routine = *(ulong *)&pHit->Routine_0;
  pHit->Damage_flg &= DMGF_NO_SPREAD | DMGF_NO_HIGH;
  Dm = pRec[0] & 0x3FF;
  Cnt = ((ushort *)pRec)[2] & 0x1F;
  Flg = ((ushort *)pRec)[3] & 0x1F;
  if (pDat->Mid_len < Best) {
    pHit->Damage_flg |= DMGF_RANGE_MID;
    Dm = (pRec[0] >> 10) & 0x3FF;
    Cnt = (((ushort *)pRec)[2] >> 5) & 0x1F;
    Flg = (((ushort *)pRec)[3] >> 5) & 0x1F;
  }
  if (pDat->Far_len < Best) {
    pHit->Damage_flg &= DMGF_NO_SPREAD | DMGF_NO_HIGH;
    pHit->Damage_flg |= DMGF_RANGE_FAR;
    Dm = (pRec[0] >> 20) & 0x3FF;
    Cnt = (((ushort *)pRec)[2] >> 10) & 0x1F;
    Flg = (((ushort *)pRec)[3] >> 10) & 0x1F;
  }
  pHit->Damage_flg |= Flg << 8;
  if (Hit == 0) {
    pHit->Damage_flg |= DMGF_ZONE_LOW;
    Dir = 0;
    if (V2h.vx < 0) {
      pHit->Damage_flg &= ~DMGF_ZONE_MASK;
      pHit->Damage_flg |= DMGF_ZONE_HIGH;
      Dir = 2;
    }
    pHit->Life -= Dm;
    pHit->Damage_cnt = Cnt;
    SET_ROUTINE_W(pHit, ((uchar)Dir << 8) | RT_DAMAGE);
    if (pHit->Life < 0) {
      SET_ROUTINE_W(pHit, ((uchar)Dir << 8) | RT_DIE);
      pHit->Damage_cnt |= DAMAGE_LOCK;
    }
    pHit->Damage_flg |= Behind_ck(pPos[0], pPos[2], pHit) << 4;
    return (ulong)pHit;
  }
  X0 = Vh.vx;
  X1 = X0;
  X0 += (pSh->Rate0 * (V2h.vx - X0)) >> 8;
  X1 += (pSh->Rate1 * (V2h.vx - X1)) >> 8;
  pHit->Damage_flg |= DMGF_ZONE_LOW;
  Dir = 0;
  if (X0 < 0) {
    pHit->Damage_flg &= ~DMGF_ZONE_MASK;
    pHit->Damage_flg |= DMGF_ZONE_MID;
    Dir = 1;
  }
  if (X1 < 0) {
    pHit->Damage_flg &= ~DMGF_ZONE_MASK;
    pHit->Damage_flg |= DMGF_ZONE_HIGH;
    Dir = 2;
  }
  pHit->Life -= Dm;
  pHit->Damage_cnt = Cnt;
  SET_ROUTINE_W(pHit, ((uchar)Dir << 8) | RT_DAMAGE);
  if (pHit->Life < 0) {
    SET_ROUTINE_W(pHit, ((uchar)Dir << 8) | RT_DIE);
    pHit->Damage_cnt |= DAMAGE_LOCK;
  }
  pHit->Damage_flg |= Behind_ck(pPos[0], pPos[2], pHit) << 4;
  return (ulong)pHit;
}

void Mag_set(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong n;
  PARTS_W *pB;
  SVECTOR Rot;
  MATRIX M;
  SVECTOR V;

  n = pEm->Type & PL_TYPE_WEAPON_MASK;
  if (n == 0) {
    return;
  }
  n = Pl_wep_mag_type[n - 1];
  if (n == 0) {
    return;
  }
  n--;
  pP = pEm->pSin_parts_ptr + Pl_mag[n].Parts;
  pB = pEm->pSin_parts_ptr + 4;
  pP->Be_flg |= (PBE_ACTIVE | PBE_KEEP_WORKM);
  pP->Timer0 = Pl_mag[n].Timer;
  pP->Timer1 = 1;
  pP->Timer2 = 0;
  pP->Timer3 = Pl_mag[n].Timer3;
  pP->Cdir_x = 0;
  pP->Cdir_y = 0;
  pP->Cdir_z = 0;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  CompM(&pB->Workm, (MATRIX *)pP->M, &pP->Workm);
  pP->Old_x = pEm->Ground;
  Rot.vx = 0;
  Rot.vy = pEm->Cdir_y + Pl_mag[n].Dir;
  Rot.vz = 0;
  RotMatrix(&Rot, &M);
  Rot.vx = Pl_mag[n].Len;
  Rot.vy = 0;
  ApplyMatrixSV(&M, &Rot, &V);
  pP->Old_y = V.vx;
  pP->Old_z = V.vz;
}

void Mag_down(ENEMY_WORK *pEm) {
  ulong n;
  PARTS_W *pP;

  n = pEm->Type & PL_TYPE_WEAPON_MASK;
  if (n == 0) {
    return;
  }
  n = Pl_wep_mag_type[n - 1];
  if (n == 0) {
    return;
  }
  n--;
  pP = pEm->pSin_parts_ptr + Pl_mag[n].Parts;
  if (!(pP->Be_flg & PBE_ACTIVE)) {
    return;
  }
  pP->Timer0 += 20;
  pP->Workm.t[1] += pP->Timer0;
  if (pP->Workm.t[1] > pP->Old_x) {
    if (pP->Timer1) {
      pP->Workm.t[1] = pP->Old_x;
      pP->Timer1--;
      pP->Timer0 = -(pP->Timer0 / 2);
      if ((pP->Timer3 & 2) && (Rnd() & 1)) {
        pP->Old_y *= -1;
        pP->Old_z *= -1;
      }
      Snd_se_stad(0x10104, (struct SND_POS *)((long)pP->Workm.t), 0, 0);
    } else {
      pP->Be_flg &= ~PBE_ACTIVE;
    }
  }
  if (pP->Timer1 && (pP->Timer3 & 1)) {
    pP->Cdir_x = 0x100;
    RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    MulMatrix2((MATRIX *)pP->M, &pP->Workm);
    pP->Workm.t[0] += pP->Old_y;
    pP->Workm.t[2] += pP->Old_z;
  }
  if (!pP->Timer1) {
    pP->Cdir_x = 0x100;
    RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    MulMatrix2((MATRIX *)pP->M, &pP->Workm);
    pP->Workm.t[0] += pP->Old_y;
    pP->Workm.t[2] += pP->Old_z;
  }
}

void pl_bow_reset(ENEMY_WORK *pEm) {
  pl_bow_clr(pEm);
  Bow_lamp_init();
}

long pl_bow_clr(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong i;

  i = 6;
  pP = pEm->pSin_parts_ptr + 15;
  do {
    BOW_FP(pP)->R_0 = 0xFF;
    pP->Be_flg = 0;
    pP->Old_x2 = 0;
    Esp_kill(0x103, &pP->Workm);
    Esp_kill(0xC03, &pP->Workm);
    Esp_kill(0x105, &pP->Workm);
    Esp_kill(0x805, &pP->Workm);
    pP++;
  } while (--i != 0);
  return 0;
}

uchar pl_bow_init(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pO;
  ulong i;
  SVECTOR Dsv;
  SVECTOR Sv;

  i = 6;
  pP = pEm->pSin_parts_ptr + 15;
  pP->Old_x2 = ITEM_MINE_THROWER;
  if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_MINE_THROWER_E) {
    pP->Old_x2 = ITEM_MINE_THROWER_E;
  }
  do {
    if (BOW_FP(pP)->R_0 == 0xFF) {
      BOW_FP(pP)->R_0 = 0;
      pP->Be_flg = PBE_ACTIVE | PBE_KEEP_WORKM | PBE_CUT_CK;
      pP->Be_flg2 |= 0x200B;
      pP->Pos_x = 170;
      pP->Pos_y = 400;
      pP->Pos_z = 118;
      ((ulong *)pP->M)[0] = Swap_half32(0x1000);
      ((ulong *)pP->M)[1] = 0;
      ((ulong *)pP->M)[2] = Swap_half32(0x1000);
      ((ulong *)pP->M)[3] = 0;
      ((ulong *)pP->M)[4] = Swap_half32(0x1000);
      pP->Rot_y = pEm->Cdir_y;
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_MINE_THROWER_E) {
        Dsv.vx = 0;
        Dsv.vy = 0;
        Dsv.vz = 0;
        Sv.vx = 0;
        Sv.vy = -150;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 8, ESP_FIRE), ESP_MAG_DIR(0x400, 0), &pP->Workm, &Sv, &Dsv);
        Dsv.vx = 0;
        Dsv.vy = ANG_90;
        Dsv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 8, ESP_FIRE), ESP_MAG_DIR(0x400, 0), &pP->Workm, &Sv, &Dsv);
      } else {
        Esp_call(ESP_BIT(0, 0, 1, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      pO = pEm->pSin_parts_ptr + 4;
      pP->pSuper = &pO->Workm;
      pP->pOya_parts = (ulong *)pO;
      CompM(pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
      BOW_FP(pP)->Ground = pEm->Ground;
      return 1;
    }
    pP++;
  } while (--i);
  return 0;
}

uchar pl_bow_cnt(void) {
  PARTS_W *pP;
  ulong n;
  ulong i;
  ENEMY_WORK *pEm;

  i = 6;
  pEm = PL;
  pP = pEm->pSin_parts_ptr + 15;
  n = 0;
  do {
    if (BOW_FP(pP)->R_0 != 0xFF) {
      n++;
    }
    pP++;
  } while (--i != 0);
  return n;
}

ENEMY_WORK *Bow_Lim_dir_ck(VECTOR *pV, short Cdir_y, ulong Lim, short Dir) {
  GAME_WORK *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  long CkDir;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7FFFFFFF;
  pLm = 0;
  DL_max = 0x7FFFFFFF;
  pDLm = 0;
  Em_num = pG->Em_cnt;
  if (!Em_num) {
    return G.pEm;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[2];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Damage_cnt != 0) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      ppEm++;
      continue;
    }
    x = (pV->vx - pAem->Pos_x) >> 1;
    z = (pV->vz - pAem->Pos_z) >> 1;
    L = SquareRoot0(x * x + z * z) << 1;
    CkDir = Direction_ck(pV->vx, pV->vz, pAem->Pos_x, pAem->Pos_z);
    if (pAem->Life >= 0 && !Goto_pro(CkDir, Cdir_y, Dir, (short *)&x) && !Sca_ck_line((VECTOR *)&pAem->Pos_x, pV, 0x40, 1) && L_max > L) {
      L_max = L;
      pLm = pAem;
    }
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  if (pLm) {
    return pLm;
  }
  return G.pEm;
}

void pl_bow(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  ulong n;
  PARTS_W *pP;
  PARTS_W *pO;
  short Water;
  ushort Type;
  short Ground;
  ulong Flg;
  ulong L;
  ulong P_no;
  ENEMY_WORK *pTa;
  ulong i;
  short Add_y;
  uchar Ck;
  short Dy;
  short Add_z;
  short Lim;
  short Dir;
  SVECTOR Sv;
  SVECTOR Spd;
  SVECTOR Ts;
  SVECTOR Rot;
  SVECTOR Rot0;
  OM_ESP_SET Set;
  MATRIX M;

  i = 6;
  Ck = 1;
  Add_y = 24;
  Add_z = 24;
  Lim = 10000;
  Dir = 800;
  pP_ptr = pEm->pSin_parts_ptr + 15;
  n = 0;
  Type = pP_ptr->Old_x2;
  if (Type == ITEM_MINE_THROWER_E) {
    Add_y = (Rnd() & 1) * 96 + 96;
    Add_z = 96;
    Lim = 10000;
    Dir = ANG_180;
  }
  do {
    if (BOW_FP(pP_ptr)->R_0 == 0xFF) {
      pP_ptr++;
      n++;
      continue;
    }
    switch (BOW_FP(pP_ptr)->R_0) {
    case 0:
      BOW_FP(pP_ptr)->R_0 = 1;
      BOW_FP(pP_ptr)->Timer0 = 10;
      BOW_FP(pP_ptr)->Timer1 = 0;
      BOW_FP(pP_ptr)->Fire = 0;
      BOW_FP(pP_ptr)->Timer3 = 0;
      BOW_FP(pP_ptr)->Hit_left = 8;
      BOW_FP(pP_ptr)->Home_cnt = 90;
      Ground = Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 1, 0x2000, 0x10);
      if (pP_ptr->Workm.t[1] > Ground) {
        BOW_FP(pP_ptr)->pAe = 0;
        BOW_FP(pP_ptr)->R_0 = 2;
        if (!(Sca_work.Ground_id & 0x1000)) {
          BOW_FP(pP_ptr)->R_0 = 7;
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_blast_dat);
          Blast_at_ck_obj(&Set, &Bow_blast_dat);
          Snd_se_stad(0x1000D, (struct SND_POS *)((long)pP_ptr->Workm.t), 0, 0);
        }
      }
      BOW_FP(pP_ptr)->Spd = 400;
      BOW_FP(pP_ptr)->Wait = 5;
      BOW_FP(pP_ptr)->Acc = 5;
      if (Type == ITEM_MINE_THROWER_E) {
        BOW_FP(pP_ptr)->Spd = 700;
        BOW_FP(pP_ptr)->Wait = 0;
      }
      pP_ptr->Be_flg |= PBE_SCALE;
      BOW_FP(pP_ptr)->Size_x = 0x1000;
      BOW_FP(pP_ptr)->Size_y = 0x4000;
      BOW_FP(pP_ptr)->Size_z = 0x1000;
      break;
    case 1:
      if (Type == ITEM_MINE_THROWER_E && BOW_FP(pP_ptr)->Home_cnt != 0) {
        BOW_FP(pP_ptr)->Home_cnt--;
      }
      Sv.vx = 0;
      Sv.vy = BOW_FP(pP_ptr)->Spd;
      Sv.vz = 0;
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Spd);
      if (BOW_FP(pP_ptr)->Fire != 9) {
        pP_ptr->Workm.t[0] += Spd.vx;
        pP_ptr->Workm.t[1] += Spd.vy;
        pP_ptr->Workm.t[2] += Spd.vz;
      }
      BOW_FP(pP_ptr)->Spd += BOW_FP(pP_ptr)->Acc;
      if (BOW_FP(pP_ptr)->Spd > 800) {
        BOW_FP(pP_ptr)->Spd = 800;
      }
      if (BOW_FP(pP_ptr)->Wait != 0) {
        BOW_FP(pP_ptr)->Wait--;
        if (BOW_FP(pP_ptr)->Wait == 0) {
          Esp_ctrl(0x805, &pP_ptr->Workm, 0x1001A, 0x78000A);
        }
      } else {
        BOW_FP(pP_ptr)->Acc += 100;
        if (BOW_FP(pP_ptr)->Acc > 200) {
          BOW_FP(pP_ptr)->Acc = 200;
        }
      }
      Bow_3D(&Spd, &Rot0);
      BOW_FP(pP_ptr)->Dir_y = Rot0.vy;
      pTa = Bow_Lim_dir_ck((VECTOR *)pP_ptr->Workm.t, Rot0.vy, Lim, Dir);
      P_no = P_no = Bow_goto_parts_no(pTa, &pP_ptr->Workm, Pl_bow_hit_parts) & 0xFFFF;
      pP = &pTa->pSin_parts_ptr[P_no];
      Ts.vx = (pP->Workm.t[0] - pP_ptr->Workm.t[0]) >> 3;
      Ts.vy = (pP->Workm.t[1] - pP_ptr->Workm.t[1]) >> 3;
      Ts.vz = (pP->Workm.t[2] - pP_ptr->Workm.t[2]) >> 3;
      Bow_3D(&Ts, &Rot);
      if (pTa != pEm && BOW_FP(pP_ptr)->Wait == 0 && BOW_FP(pP_ptr)->Home_cnt != 0) {
        Goto_pro(Rot.vy, Rot0.vy, Add_y, &Dy);
        Rot0.vy = Dy;
        Goto_pro(Rot.vz, Rot0.vz, Add_z, &Dy);
        Rot0.vz = Dy;
        RotMatrix(&Rot0, &pP_ptr->Workm);
        BOW_FP(pP_ptr)->Timer0--;
      }
      Ground = Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 1, 0x2000, 0x10);
      if (pP_ptr->Workm.t[1] > Ground) {
        BOW_FP(pP_ptr)->R_0 = 2;
        BOW_FP(pP_ptr)->Ground == Ground;
        if (!(Sca_work.Ground_id & 0x1000)) {
          BOW_FP(pP_ptr)->R_0 = 7;
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_blast_dat);
          Blast_at_ck_obj(&Set, &Bow_blast_dat);
          Snd_se_stad(0x1000D, (struct SND_POS *)((long)pP_ptr->Workm.t), 0, 0);
        }
        BOW_FP(pP_ptr)->pAe = 0;
        if (Sca_work.pHit_work2 != 0) {
          BOW_FP(pP_ptr)->pAe = (ENEMY_WORK *)Sca_work.pHit_work2;
          BOW_FP(pP_ptr)->R_0 = 2;
        }
        break;
      }
      BOW_FP(pP_ptr)->Ground = Ground;
      if (pP_ptr->Workm.t[0] > 30000 || pP_ptr->Workm.t[0] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        BOW_FP(pP_ptr)->Timer1 = 1;
      }
      if (pP_ptr->Workm.t[1] > 30000 || pP_ptr->Workm.t[1] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        BOW_FP(pP_ptr)->Timer1 = 1;
      }
      if (pP_ptr->Workm.t[2] > 30000 || pP_ptr->Workm.t[2] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        BOW_FP(pP_ptr)->Timer1 = 1;
      }
      BOW_FP(pP_ptr)->pAe = (ENEMY_WORK *)Weapon_at_ck(&pP_ptr->Workm, Aim_dat_tbl[pEm->Id], Type);
      if (BOW_FP(pP_ptr)->pAe != 0 && Type == ITEM_MINE_THROWER) {
        BOW_FP(pP_ptr)->R_0 = 8;
        BOW_FP(pP_ptr)->Hit_no = P_no;
      }
      Water = Water_ck(pP_ptr->Workm.t[0], pP_ptr->Workm.t[2]);
      if (Water != 0 && Water < pP_ptr->Workm.t[1]) {
        Esp_call(0x161C, ESP_MAG_DIR(Rnd() * 2 + 0x418, Rot0.vy + ANG_180), &pP_ptr->Workm, 0, 0);
        Sv.vy = 200;
        Esp_call(0x161C, ESP_MAG_DIR(Rnd() * 2 + 0x418, Rot0.vy + ANG_180), &pP_ptr->Workm, &Sv, 0);
        Sv.vy = 400;
        Esp_call(0x161C, ESP_MAG_DIR(Rnd() * 2 + 0x418, Rot0.vy + ANG_180), &pP_ptr->Workm, &Sv, 0);
        Sv.vy = 600;
        Esp_call(0x161C, ESP_MAG_DIR(Rnd() * 2 + 0x418, Rot0.vy + ANG_180), &pP_ptr->Workm, &Sv, 0);
      }
      if (BOW_FP(pP_ptr)->pAe != 0 && Type == ITEM_MINE_THROWER_E) {
        BOW_FP(pP_ptr)->Hit_left--;
        if (BOW_FP(pP_ptr)->Hit_left == 0) {
          BOW_FP(pP_ptr)->R_0 = 7;
          BOW_FP(pP_ptr)->Hit_no = P_no;
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_blast_dat);
          Blast_at_ck_obj(&Set, &Bow_blast_dat);
        } else {
          BOW_FP(pP_ptr)->Fire = 10;
          BOW_FP(pP_ptr)->Timer3 = (BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 22;
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_burst_dat);
          Blast_at_ck_obj(&Set, &Bow_burst_dat);
          Esp_call(0x1000203, 0x6000000, &pP_ptr->Workm, 0, 0);
          Esp_call((uchar)(BOW_FP(pP_ptr)->Timer3 & 0xF) << 24 | 0x1900, 0x18000000, &pP_ptr->Workm, 0, 0);
          if (Water != 0 && Water < pP_ptr->Workm.t[1]) {
            Sv.vx = pP_ptr->Workm.t[0];
            Sv.vy = pP_ptr->Workm.t[1];
            Sv.vz = pP_ptr->Workm.t[2];
            Esp_call(0x71C, (Rnd() * 2 + 0x338) << 16, &IDMATRIX, &Sv, 0);
          }
        }
      }
      if (BOW_FP(pP_ptr)->Fire != 0) {
        if (BOW_FP(pP_ptr)->Fire == 9) {
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_burst_dat);
          Blast_at_ck_obj(&Set, &Bow_burst_dat);
        }
        Esp_call((uchar)(BOW_FP(pP_ptr)->Timer3 & 0xF) << 24 | 0x1900, 0x10000000, &pP_ptr->Workm, 0, 0);
        BOW_FP(pP_ptr)->Fire--;
      }
      break;
    case 2:
      BOW_FP(pP_ptr)->Timer0 = 20;
      BOW_FP(pP_ptr)->Timer1 = -1;
      BOW_FP(pP_ptr)->R_0 = 3;
      Esp_kill(0x103, &pP_ptr->Workm);
      Esp_kill(0x105, &pP_ptr->Workm);
      Esp_kill(0x805, &pP_ptr->Workm);
      Esp_call(1, 0x10000000, &pP_ptr->Workm, 0, 0);
      BOW_FP(pP_ptr)->Size_y = 0x2000;
      if (BOW_FP(pP_ptr)->pAe != 0) {
        MulLMatrix((MATRIX *)BOW_FP(pP_ptr)->pAe->M, &pP_ptr->Workm, (MATRIX *)pP_ptr->M);
        pP_ptr->pSuper = (MATRIX *)BOW_FP(pP_ptr)->pAe->M;
        pP_ptr->pOya_parts = (ulong *)&BOW_FP(pP_ptr)->pAe->Move_no;
        pP_ptr->Be_flg &= ~PBE_KEEP_WORKM;
      }
      if (Type == ITEM_MINE_THROWER_E) {
        BOW_FP(pP_ptr)->R_0 = 7;
        Set.pPos = pP_ptr->Workm.t;
        Set.Ofs_x = 0;
        Set.Ofs_y = 0;
        Set.Ofs_z = 0;
        Set.Dir = 0;
        Blast_at_ck(&Set, &Bow_blast_dat);
        Blast_at_ck_obj(&Set, &Bow_blast_dat);
        break;
      }
      Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x202000);
    case 3:
      Sv.vx = 0;
      Sv.vy = BOW_FP(pP_ptr)->Timer1 * (BOW_FP(pP_ptr)->Timer0 << 3);
      Sv.vz = BOW_FP(pP_ptr)->Timer1 * (BOW_FP(pP_ptr)->Timer0 << 3);
      RotMatrix(&Sv, &M);
      MulMatrix0(&pP_ptr->Workm, &M, &pP_ptr->Workm);
      BOW_FP(pP_ptr)->Timer1 *= -1;
      BOW_FP(pP_ptr)->Size_y -= 0x198;
      Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), (20 - BOW_FP(pP_ptr)->Timer0) * 5, (long)pP_ptr->Workm.t);
      Bow_lamp_y_ck((BOW_SPR *)Bow_lamp + n, pEm);
      if (BOW_FP(pP_ptr)->Timer0-- == 0) {
        BOW_FP(pP_ptr)->R_0 = 4;
        pP_ptr->Be_flg2 &= ~BE2_DRAW;
      }
      break;
    case 4:
      BOW_FP(pP_ptr)->Spd = 0;
      BOW_FP(pP_ptr)->R_0 = 5;
      BOW_FP(pP_ptr)->Timer0 = 100;
    case 5:
      Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), BOW_FP(pP_ptr)->Timer0, (long)pP_ptr->Workm.t);
      BOW_FP(pP_ptr)->Timer0 -= 15;
      if (BOW_FP(pP_ptr)->Timer0 < 10) {
        BOW_FP(pP_ptr)->R_0 = 4;
      }
      Flg = Bow_near_ck(pP_ptr->Workm.t, 3000, 2000);
      if (Flg == 0) {
        Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x202020);
      }
      if (Flg & 1) {
        Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x202040);
        BOW_FP(pP_ptr)->Timer0 -= 10;
      }
      Bow_lamp_y_ck((BOW_SPR *)Bow_lamp + n, pEm);
      if (Flg & 2) {
        BOW_FP(pP_ptr)->R_0 = 6;
        BOW_FP(pP_ptr)->Timer0 = 10;
      }
      break;
    case 6:
      if (BOW_FP(pP_ptr)->Timer0-- == 0) {
        BOW_FP(pP_ptr)->R_0 = 7;
        Set.pPos = pP_ptr->Workm.t;
        Set.Ofs_x = 0;
        Set.Ofs_y = 0;
        Set.Ofs_z = 0;
        Set.Dir = 0;
        Blast_at_ck(&Set, &Bow_blast_dat);
        Blast_at_ck_obj(&Set, &Bow_blast_dat);
      }
      if (BOW_FP(pP_ptr)->Timer0 & 1) {
        Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), 50, (long)pP_ptr->Workm.t);
      } else {
        Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), 100, (long)pP_ptr->Workm.t);
      }
      Bow_lamp_y_ck((BOW_SPR *)Bow_lamp + n, pEm);
      if (BOW_FP(pP_ptr)->Timer0 < 10) {
        Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x404040);
      }
      break;
    case 7:
      Esp_call(0x1000203, 0xC000000, &pP_ptr->Workm, 0, 0);
      Set.pPos = pP_ptr->Workm.t;
      Set.Ofs_x = 0;
      Set.Ofs_y = 0;
      Set.Ofs_z = 0;
      Set.Dir = 0;
      Blast_at_ck(&Set, &Bow_blast_dat);
      Blast_at_ck_obj(&Set, &Bow_blast_dat);
      Esp_kill(0x103, &pP_ptr->Workm);
      Esp_kill(0x105, &pP_ptr->Workm);
      Esp_kill(0x805, &pP_ptr->Workm);
      Snd_se_stad(0x1000D, (struct SND_POS *)((long)pP_ptr->Workm.t), 0, 0);
      pP_ptr->Be_flg = 0;
      BOW_FP(pP_ptr)->R_0 = 0xFF;
      Bow_lamp_off((BOW_HIT *)((BOW_SPR *)Bow_lamp + n));
      if ((Water = Water_ck(pP_ptr->Workm.t[0], pP_ptr->Workm.t[2])) && Water != 0 && Water < pP_ptr->Workm.t[1]) {
        Sv.vx = pP_ptr->Workm.t[0];
        Sv.vy = pP_ptr->Workm.t[1];
        Sv.vz = pP_ptr->Workm.t[2];
        Esp_call(0x71C, (Rnd() * 2 + 0x338) << 16, &IDMATRIX, &Sv, 0);
      }
      break;
    case 8:
      BOW_FP(pP_ptr)->Timer0 = 60;
      BOW_FP(pP_ptr)->R_0 = 9;
      BOW_FP(pP_ptr)->Timer3 = pP_ptr->Workm.t[1];
      BOW_FP(pP_ptr)->Timer1 = -1;
      pP = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
      Ts.vx = pP->Workm.t[0] - pP_ptr->Workm.t[0];
      Ts.vy = pP->Workm.t[1] - pP_ptr->Workm.t[1];
      Ts.vz = pP->Workm.t[2] - pP_ptr->Workm.t[2];
      Bow_3D(&Ts, &Rot);
      RotMatrix(&Rot, &pP_ptr->Workm);
      L = SquareRoot0(Ts.vx * Ts.vx + Ts.vz * Ts.vz);
      L = SquareRoot0(L * L + Ts.vy * Ts.vy);
      Sv.vx = 0;
      Sv.vy = (L >> 2) * 3;
      Sv.vz = 0;
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Spd);
      pP_ptr->Workm.t[0] += Spd.vx;
      pP_ptr->Workm.t[1] += Spd.vy;
      pP_ptr->Workm.t[2] += Spd.vz;
      pO = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
      MulLMatrix(&pO->Workm, &pP_ptr->Workm, (MATRIX *)pP_ptr->M);
      pP_ptr->pSuper = &pO->Workm;
      pP_ptr->pOya_parts = &pO->Be_flg;
      pP_ptr->Be_flg &= ~PBE_KEEP_WORKM;
      Esp_kill(0x103, &pP_ptr->Workm);
      Esp_kill(0x105, &pP_ptr->Workm);
      Esp_kill(0x805, &pP_ptr->Workm);
    case 9:
      pO = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
      if ((pO->Be_flg2 & (BE2_BOMB | BE2_FLOOR_CLIP)) || !(pO->Be_flg & PBE_ACTIVE)) {
        BOW_FP(pP_ptr)->R_0 = 7;
        Set.pPos = pP_ptr->Workm.t;
        Set.Ofs_x = 0;
        Set.Ofs_y = 0;
        Set.Ofs_z = 0;
        Set.Dir = 0;
        Blast_at_ck(&Set, &Bow_blast_dat);
        Blast_at_ck_obj(&Set, &Bow_blast_dat);
        break;
      }
      if (BOW_FP(pP_ptr)->Timer0-- == 0) {
        BOW_FP(pP_ptr)->Spd = 0;
        BOW_FP(pP_ptr)->R_0 = 5;
        BOW_FP(pP_ptr)->Timer0 = 150;
        Flg = Bow_near_ck(pP_ptr->Workm.t, 3000, 2000);
        if (Flg & 2) {
          BOW_FP(pP_ptr)->R_0 = 7;
          Set.pPos = pP_ptr->Workm.t;
          Set.Ofs_x = 0;
          Set.Ofs_y = 0;
          Set.Ofs_z = 0;
          Set.Dir = 0;
          Blast_at_ck(&Set, &Bow_blast_dat);
          Blast_at_ck_obj(&Set, &Bow_blast_dat);
        }
      }
      if (BOW_FP(pP_ptr)->Timer0 & 1) {
        Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), 100, (long)pP_ptr->Workm.t);
        Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x202020);
      } else {
        Bow_lamp_set((BOW_HIT *)((BOW_SPR *)Bow_lamp + n), 200, (long)pP_ptr->Workm.t);
        Bow_lamp_col((ulong *)((BOW_SPR *)Bow_lamp + n), 0x808080);
      }
      break;
    }
    BOW_FP(pP_ptr)->Last_x = pP_ptr->Workm.t[0];
    BOW_FP(pP_ptr)->Last_z = pP_ptr->Workm.t[2];
    n++;
    pP_ptr++;
  } while (--i != 0);
}


ulong Bow_goto_parts_no(ENEMY_WORK *pTa, MATRIX *pM, void *pBow_t) {
  ulong LL;
  ulong i;
  ulong j;
  uchar *pBhp;
  PARTS_W *pP_ptr;
  ulong S_parts_no;
  ulong S_ll;

  S_ll = 0x7fffffff;
  if (pTa->Id < 16) {
    return 0;
  }
  pBhp = (uchar *)pBow_t + (pTa->Id - 16) * 4;
  i = 4;
  j = 0;
  do {
    pP_ptr = &pTa->pSin_parts_ptr[*pBhp];
    LL = __abs(pP_ptr->Workm.t[1] - pM->t[1]);
    LL += SquareRoot0((pP_ptr->Workm.t[0] - pM->t[0]) * (pP_ptr->Workm.t[0] - pM->t[0]) +
                      (pP_ptr->Workm.t[2] - pM->t[2]) * (pP_ptr->Workm.t[2] - pM->t[2]));
    if (S_ll > LL) {
      S_ll = LL;
      S_parts_no = *pBhp | j << 16;
    }
    pBhp++;
    j++;
  } while (--i != 0);
  return S_parts_no;
}

long Goto_pro(short Tdir, short Pdir, short Add_dir, short *pDir) {
  ushort D;
  D = (Add_dir + (Tdir - Pdir)) & 0xfff;
  if (D < Add_dir + Add_dir) {
    *pDir = Tdir;
    return 0;
  }
  Pdir -= Add_dir;
  if (D <= ANG_180) Pdir += Add_dir + Add_dir;
  *pDir = Pdir;
  return 1;
}

void Bow_3D(SVECTOR *pTs, SVECTOR *pRot) {
  short Dir0;
  short Dir1;
  long Len;

  Dir0 = Rot_3D(pTs->vx, pTs->vz);
  Len = SquareRoot0(pTs->vx * pTs->vx + pTs->vz * pTs->vz);
  Dir1 = Rot_3D(Len, pTs->vy * -1);
  Dir1 -= ANG_90;
  Dir1 &= 0xfff;
  pRot->vx = 0;
  pRot->vy = Dir0;
  pRot->vz = Dir1;
}

short Rot_3D(long Vx, long Vz) {
  long Kakudo;
  Kakudo = ((Vz > 0) << 11) + ANG_90;
  if (Vx) {
    Kakudo = catan((Vz << 12) / Vx);
    return ((ANG_360 - ((Vx < 0) << 11)) - Kakudo) & 0xfff;
  }
  return Kakudo;
}

void Bow_lamp_init(void) {
  BOW_SPR *p;
  ulong n;
  ulong Tpage;
  ulong Clut;

  p = (BOW_SPR *)Bow_lamp;
  n = 6;
  Tpage = PL->Tpage;
  Clut = PL->Clut;
  do {
    p->Flg = 0;
    p->No = 10;
    *(ulong *)&p->Prim[0].r0 = Swap32(0x808080);
    SetPolyFT4(&p->Prim[0]);
    SetSemiTrans(&p->Prim[0], 1);
    p->Prim[0].tpage = GetTPage(1, 1, (Tpage - 14) << 6, 256);
    p->Prim[0].clut = GetClut(0, Clut + 482);
    p->Prim[0].u0 = 0;
    p->Prim[0].v0 = 239;
    p->Prim[0].u1 = 16;
    p->Prim[0].v1 = 239;
    p->Prim[0].u2 = 0;
    p->Prim[0].v2 = 254;
    p->Prim[0].u3 = 16;
    p->Prim[0].v3 = 254;
    Mem_copy(&p->Prim[1], &p->Prim[0], sizeof(POLY_FT4));
    p++;
  } while (--n != 0);
}

void Bow_lamp_set(BOW_HIT *pH, short No, long Data) {
  pH->Flg = 1;
  pH->Data = Data;
  pH->No = No;
}

void Bow_lamp_col(ulong *p, ulong v) {
  p[3] &= Swap32(0xFF000000);
  p[13] &= Swap32(0xFF000000);
  p[3] |= Swap32(v);
  p[13] |= Swap32(v);
}

void Bow_lamp_off(BOW_HIT *pH) {
  pH->Flg = 0;
}

void Bow_lamp_y_ck(BOW_SPR *p, ENEMY_WORK *pEm) {
  short d;
  ulong c;

  p->Flg = 0;
  d = p->pPos[1] - pEm->Pos_y;
  if (d < 1500 && d > -3200) {
    p->Flg = 1;
    c = *(ulong *)&p->Prim[0].r0 & Swap32(0xFFFFFF);
    *(ulong *)&p->Prim[0].r0 &= Swap32(0xFF000000);
    *(ulong *)&p->Prim[1].r0 &= Swap32(0xFF000000);
    *(ulong *)&p->Prim[0].r0 |= (c >> 1) & ~0xFF;
    *(ulong *)&p->Prim[1].r0 |= (c >> 1) & ~0xFF;
  }
  if (d < 1000 && d > -2700) {
    p->Flg = 1;
    *(ulong *)&p->Prim[0].r0 &= Swap32(0xFF000000);
    *(ulong *)&p->Prim[1].r0 &= Swap32(0xFF000000);
    *(ulong *)&p->Prim[0].r0 |= c;
    *(ulong *)&p->Prim[1].r0 |= c;
  }
}

void Bow_lamp_draw(void) {
  SVECTOR Sv;
  ulong Sxy;
  long P;
  void *pLight;
  uchar c;
  GAME_WORK *g;
  BOW_SPR *p;
  short Scale;
  long n;
  short Z;
  short Size;
  POLY_FT4 *pPrim;
  float z;
  float Zf;

  g = &G;
  if (G.Stop_flg & STOP_PAD) {
    return;
  }
  p = (BOW_SPR *)Bow_lamp;
  SetRotMatrix((MATRIX *)&GsWSMATRIX);
  SetTransMatrix((MATRIX *)&GsWSMATRIX);
  Scale = *(ushort *)((uchar *)g->pRoom + g->Cut_no * 32 + 0x62) >> 7;
  n = 6;
  do {
    if (!(p->Flg & 1)) {
      p++;
      continue;
    }
    if (Hit_ck_point4((VECTOR *)p->pPos, G.Cccut) == 0) {
      p++;
      continue;
    }
    pLight = Light_zone_get(p->pPos);
    Esp_zone_no = Light_zone_no;
    Sv.vx = p->pPos[0];
    Sv.vy = p->pPos[1];
    Sv.vz = p->pPos[2];
    Z = RotTransPers(&Sv, (long *)&Sxy, &P, &P);
    if (Z < 8) {
      p++;
      continue;
    }
    Size = p->No * Scale / (Z * 4);
    c = p->pad;
    pPrim = &p->Prim[g->Cbuf_id];
    pPrim->x0 = (Sxy & 0xFFFF) - Size;
    pPrim->y0 = (Sxy >> 16) - Size;
    pPrim->x1 = (Sxy & 0xFFFF) + Size;
    pPrim->y1 = (Sxy >> 16) - Size;
    pPrim->x2 = (Sxy & 0xFFFF) - Size;
    pPrim->y2 = (Sxy >> 16) + Size;
    pPrim->x3 = (Sxy & 0xFFFF) + Size;
    pPrim->y3 = (Sxy >> 16) + Size;
    if (Z > 0x1FFF) {
      Z = 0x1FFF;
    }
    z += Esp_zone_no << 10;
    z += Z >> 3;
    Zf = (ulong)z;
    Esp_ft4_z_put(pPrim, Tera_tpage_tex_no(pPrim->tpage), Zf, 4);
    p++;
  } while (--n != 0);
}

ulong Bow_near_ck(long *pPos, long Range1, long Range2) {
  ENEMY_WORK *pEm;
  ulong Flg;
  long dx;
  long dz;
  long dy;
  long d;
  ENEMY_WORK **ppEm;
  ENEMY_WORK **ppEnd;
  ulong i;
  PARTS_W *pP;

  Flg = 0;
  ppEnd = G.pEnemy_end;
  ppEm = G.pEnemy;
  i = 0;
  do {
    pEm = *ppEm;
    if ((pEm->Be_flg & BE_ACTIVE) && pEm->Life >= 0 && pEm->Damage_cnt == 0 &&
        (pEm->Type & (TYPE_NO_MOVE | TYPE_SCE)) == 0) {
      pP = &pEm->pSin_parts_ptr[pEm->Neck_no];
      dx = (pPos[0] - pP->Workm.t[0]) >> 1;
      dy = (pPos[1] - pP->Workm.t[1]) >> 1;
      dz = (pPos[2] - pP->Workm.t[2]) >> 1;
      d = SquareRoot0(dx * dx + dy * dy + dz * dz) << 1;
      if (Range1 > d) {
        Flg |= 1;
      }
      if (Range2 > d && i != 0) {
        Flg |= 2;
      }
      dx = (pPos[0] - pEm->Pos_x) >> 1;
      dy = (pPos[1] - pEm->Pos_y) >> 1;
      dz = (pPos[2] - pEm->Pos_z) >> 1;
      d = SquareRoot0(dx * dx + dy * dy + dz * dz) << 1;
      if (Range1 > d) {
        Flg |= 1;
      }
      if (Range2 > d && i != 0) {
        Flg |= 2;
      }
    }
    i++;
    ppEm++;
  } while (ppEm != ppEnd);
  return Flg;
}

long Blast_at_ck(OM_ESP_SET *pSet, OM_HIT_DAT *pDat) {
  SVECTOR Sv;
  MATRIX M;
  MATRIX Mt;
  VECTOR V;
  long *pPos;
  short Top;
  short Bot;
  long W;
  MATRIX *pM;
  long Dir;
  ulong Hit;
  long Life;
  ENEMY_WORK *pE;
  EM_BOX *pBox;
  ENEMY_WORK **pp;
  long D;
  long i;
  long Ret;
  uchar Flg;
  ENEMY_WORK **pEnd;
  long Dmg;
  long Y1;
  long Y2;
  long H;

  Ret = 0;
  Sv.vx = 0;
  Sv.vy = pSet->Dir;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  Sv.vx = pSet->Ofs_x;
  Sv.vy = 0;
  Sv.vz = pSet->Ofs_z;
  ApplyMatrixSV(&M, &Sv, &Sv);
  M.t[0] = pSet->pPos[0] + Sv.vx;
  M.t[1] = pSet->pPos[1];
  M.t[2] = pSet->pPos[2] + Sv.vz;
  pPos = M.t;
  if (pDat == 0) {
    return 0;
  }
  Top = pDat->Bot;
  Bot = pDat->Top;
  TransposeMatrix(&M, &Mt);
  SetRotMatrix(&Mt);
  i = 0;
  Flg = pDat->Flg;
  if (!(Flg & 0x80)) {
    pp = &G.pEnemy[2];
    i = 2;
  } else {
    pp = &G.pEnemy[0];
  }
  if (Flg & 0x40) {
    pEnd = G.pEnemy_end;
  } else {
    pEnd = &G.pEnemy[2];
  }
  if (pp == pEnd) {
    return 0;
  }
  Ret = 0;
  do {
    pE = *pp;
    i++;
    if ((pE->Be_flg & BE_ACTIVE) && pE->Damage_cnt == 0 && !(pE->Type & (TYPE_NO_MOVE | TYPE_SCE))) {
      pBox = (EM_BOX *)&pE->Hit_bot;
      pM = pBox->pM;
      if (Sca_ck_line((VECTOR *)pPos, (VECTOR *)pM->t, 0x40, 1) == 0) {
        V.vx = pM->t[0] - pPos[0];
        V.vy = pM->t[1] - pPos[1];
        V.vz = pM->t[2] - pPos[2];
        ApplyRotMatrixLV(&V, &V);
        if (Top <= pBox->Top + V.vy && Bot >= pBox->Bot + V.vy) {
          Hit = 0;
          W = pDat->W + pE->Hit_r;
          D = pDat->D + pE->Hit_r;
          if ((V.vx + W) < (ulong)(W * 2) && (V.vz + D) < (ulong)(D * 2)) {
            Hit = 1;
          }
          W = pDat->W2 + pE->Hit_r;
          D = pDat->D2 + pE->Hit_r;
          if ((ulong)(V.vx + W) < (W * 2) && (V.vz + D) < (ulong)(D * 2)) {
            Hit = 2;
          }
          if (Hit) {
            pE->Damage_flg &= DMGF_NO_SPREAD | DMGF_NO_HIGH;
            pE->Tmp_routine = *(ulong *)&pE->Routine_0;
            if (Hit == 2) {
              Life = pDat->Life2;
              Dmg = pDat->Dmg2;
            } else {
              pE->Damage_flg |= DMGF_RANGE_MID;
              Life = pDat->Life;
              Dmg = pDat->Dmg;
            }
            Dir = 0;
            pE->Damage_flg |= DMGF_ZONE_LOW;
            Y1 = pBox->Top + V.vy;
            Y2 = Y1;
            H = pBox->Bot - pBox->Top;
            Y1 += (H * pE->Hit_rate0) >> 8;
            Y2 += (H * pE->Hit_rate1) >> 8;
            if (Y1 > 0) {
              pE->Damage_flg &= ~DMGF_ZONE_MASK;
              pE->Damage_flg |= DMGF_ZONE_MID;
              Dir = 1;
            }
            if (Y2 > 0) {
              pE->Damage_flg &= ~DMGF_ZONE_MASK;
              pE->Damage_flg |= DMGF_ZONE_HIGH;
              Dir = 2;
            }
            if (pBox->Top + V.vy <= 0) {
              pE->Damage_flg &= ~DMGF_ZONE_MASK;
              pE->Damage_flg |= DMGF_ZONE_LOW;
              Dir = 0;
            }
            if (pBox->Bot + V.vy >= 0) {
              pE->Damage_flg &= ~DMGF_ZONE_MASK;
              pE->Damage_flg |= DMGF_ZONE_HIGH;
              Dir = 2;
            }
            pE->Damage_no = pDat->No;
            pE->Damage_cnt = Dmg;
            Hit = Behind_ck(pPos[0], pPos[2], pE);
            if (i < 3) {
              Life >>= 1;
              SET_ROUTINE_W(pE, ((8 + (pE->Damage_no - 0x18) * 2 + Hit) << 8) | RT_DAMAGE);
              if (i == 1) {
                Ret |= 0x80000001;
                if (Pl_life_down(Life, ((Flg & 0x20) >> 5) & 1) == 2) {
                  SET_ROUTINE(pE, RT_DIE, 0, 0, 0);
                  pE->Damage_cnt |= DAMAGE_LOCK;
                }
              } else {
                Ret |= 0x40000001;
                if (Spl_life_down(Life, ((Flg & 0x20) >> 5) & 1) == 2) {
                  SET_ROUTINE(pE, RT_DIE, 0, 0, 0);
                  pE->Damage_cnt |= DAMAGE_LOCK;
                }
              }
            } else {
              SET_ROUTINE_W(pE, (Dir << 8) | RT_DAMAGE);
              if (pE->Status_flg & ACT_HALF_BLAST) {
                Life >>= 1;
              }
              pE->Life -= Life;
              Ret |= 0x20000001;
              if (pE->Life < 0) {
                SET_ROUTINE_W(pE, (Dir << 8) | RT_DIE);
                pE->Damage_cnt |= DAMAGE_LOCK;
                if (G.System_flg & SYS_MERCENARIES) {
                  Em_bonus_add(pE->Id, 1);
                }
              }
            }
            pE->Damage_flg |= Hit << 4;
            pE->Damage_flg |= (Flg & 0x1F) << 8;
          }
        }
      }
    }
    pp++;
  } while (pp != pEnd);
  return Ret;
}

static inline ulong Aim_ck_a(VECTOR *pV, ulong Xy, long R) {
  short t;
  short Top;
  short W;
  short Div;
  short Mul;
  short Lim;

  Top = Xy & 0xFFFF;
  W = Xy >> 16;
  Div = 0x1000;
  Mul = 0;
  if (Top > pV->vy) {
    return 0;
  }
  t = -Mul * pV->vy / Div;
  Lim = t - W - R;
  if (pV->vz < Lim) {
    return 0;
  }
  t *= -1;
  Lim = t + W + R;
  if (pV->vz > Lim) {
    return 0;
  }
  return 1;
}

static inline ulong Aim_ck_b(VECTOR *pV, ulong Xy) {
  short t;
  short Top;
  short W;
  short Div;
  short Mul;
  short Lim;

  Top = Xy & 0xFFFF;
  W = Xy >> 16;
  Div = 0x1000;
  Mul = 0x100;
  t = -Mul * pV->vy / Div;
  Lim = t - W;
  if (pV->vx < Lim) {
    return 0;
  }
  t *= -1;
  Lim = t + W;
  if (pV->vx > Lim) {
    return 0;
  }
  return 1;
}

ulong Weapon_at_ck_obj(MATRIX *pM, AIM_DAT *pDat, ulong No) {
  MATRIX Mt;
  VECTOR V;
  VECTOR V2;
  long *pPos;
  long D0;
  SCA_OBJ **pp;
  SCA_OBJ *pR;
  SHOT_BOX *pS;
  MATRIX *pOm;
  GAME_WORK *g;
  long D1;
  ulong Best;
  ulong n;

  Best = 0x7FFFFFFF;
  g = &G;
  if (g->Room_player_flg_l == 0) {
    return 0;
  }
  pDat += No - 1;
  pPos = pM->t;
  TransposeMatrix(pM, &Mt);
  SetRotMatrix(&Mt);
  n = g->Room_player_flg_l;
  pp = (SCA_OBJ **)g->pOm_flg;
  do {
    pR = *pp;
    if (pR->Flg == 0xFF) {
      pp++;
      continue;
    }
    if (No == ITEM_KNIFE && !(pR->pOm->Attribute & OM_HIT_STAY)) {
      pp++;
      continue;
    }
    pS = &pR->S;
    pOm = pS->pM;
    if (pR->pOm->Attribute == OM_BURST_BARREL) {
      pOm->t[1] -= 1800;
    }
    if (Sca_ck_line((VECTOR *)pPos, (VECTOR *)pOm->t, 0x40, 1)) {
      pp++;
      if (pR->pOm->Attribute == OM_BURST_BARREL) {
        pOm->t[1] += 1800;
      }
      continue;
    }
    if (pR->pOm->Attribute == OM_BURST_BARREL) {
      pOm->t[1] += 1800;
    }
    D0 = (pPos[0] - pOm->t[0]) >> 1;
    D1 = (pPos[2] - pOm->t[2]) >> 1;
    D0 = SquareRoot0(D0 * D0 + D1 * D1) << 1;
    if (D0 > pDat->Range) {
      pp++;
      continue;
    }
    V.vx = pOm->t[0] - pM->t[0];
    V.vy = 0;
    V.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V, &V);
    if (!Aim_ck_a(&V, (ushort)pDat->Dir | 0x1900000, pS->R)) {
      pp++;
      continue;
    }
    V.vx = pOm->t[0] - pM->t[0];
    V.vy = pOm->t[1] + pS->Bot - pM->t[1];
    V.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V, &V);
    V2.vx = pOm->t[0] - pM->t[0];
    V2.vy = pOm->t[1] + pS->Top - pM->t[1];
    V2.vz = pOm->t[2] - pM->t[2];
    ApplyRotMatrixLV(&V2, &V2);
    if (V2.vx < 0 || V.vx > 0) {
      if (!Aim_ck_b(&V, (ushort)pDat->Dir | 0x3E80000)) {
        if (!Aim_ck_b(&V2, (ushort)pDat->Dir | 0x3E80000)) {
          pp++;
          continue;
        }
      }
    }
    pR->Flg = 0xFF;
    Best = D0;
    pR->No = No;
    pp++;
  } while (--n != 0);
  if (Best == 0x7FFFFFFF) {
    return 0;
  }
  return 1;
}

ulong Blast_at_ck_obj(OM_ESP_SET *pSet, OM_HIT_DAT *pDat) {
  GAME_WORK *g;
  SVECTOR Rot;
  MATRIX M;
  MATRIX Mt;
  VECTOR V;
  MATRIX *pM;
  short Top;
  short Bot;
  ulong Ret;
  SCA_OBJ **pp;
  long *pPos;
  SCA_OBJ *pR;
  SHOT_BOX *pS;
  long W;
  long D;
  ulong n;

  g = &G;
  if (g->Room_player_flg_l == 0) {
    return 0;
  }
  Rot.vx = 0;
  Rot.vy = pSet->Dir;
  Rot.vz = 0;
  RotMatrix(&Rot, &M);
  *(VECTOR *)M.t = *(VECTOR *)pSet->pPos;
  pPos = pSet->pPos;
  if (pDat == 0) {
    return 0;
  }
  Top = pDat->Bot;
  Bot = pDat->Top;
  TransposeMatrix(&M, &Mt);
  SetRotMatrix(&Mt);
  n = g->Room_player_flg_l;
  pp = (SCA_OBJ **)g->pOm_flg;
  Ret = 0;
  do {
    pR = *pp;
    if (pR->Flg == 0xFF) {
      pp++;
      continue;
    }
    pS = &pR->S;
    pM = pS->pM;
    V.vx = pM->t[0] - pPos[0];
    V.vy = pM->t[1] - pPos[1];
    V.vz = pM->t[2] - pPos[2];
    ApplyRotMatrixLV(&V, &V);
    if (Top > pS->Bot + V.vy || Bot < pS->Top + V.vy) {
      pp++;
      continue;
    }
    W = pDat->W + pR->S.R;
    D = pDat->D + pR->S.R;
    if ((V.vx + W) < (ulong)(W * 2) && (V.vz + D) < (ulong)(D * 2)) {
      Ret = 1;
      pR->Flg = 0xFF;
      pR->No = pDat->No;
    }
    pp++;
  } while (--n != 0);
  return Ret;
}

long *Obj_search(ENEMY_WORK *pEm, ulong Max) {
  MATRIX *pM;
  SCA_OBJ *pR;
  SCA_OBJ **pp;
  SCA_OBJ *pBest;
  GAME_WORK *g;
  ulong Best;
  ulong n;
  long dx;
  long dz;
  ulong d;
  SHOT_BOX *pS;

  DPRINTF("                                             OBJ SEARCH\n");
  g = &G;
  Best = 0x7FFFFFFF;
  n = g->Room_player_flg_l;
  if (n == 0) {
    return 0;
  }
  pp = (SCA_OBJ **)g->pOm_flg;
  if (Max != 0) {
    Best = Max;
  }
  pBest = 0;
  do {
    pR = *pp;
    if (pR->Flg == 0xFF) {
      pp++;
      continue;
    }
    pS = &pR->S;
    pM = pS->pM;
    dx = (pEm->Pos_x - pM->t[0]) >> 1;
    dz = (pEm->Pos_z - pM->t[2]) >> 1;
    d = SquareRoot0(dx * dx + dz * dz);
    if (pR->pOm->Attribute == OM_BURST_BARREL) {
      pM->t[1] -= 1800;
    }
    if (Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, (VECTOR *)pM->t, 0x40, 1) == 0 && Best > d) {
      Best = d;
      pBest = pR;
    }
    if (pR->pOm->Attribute == OM_BURST_BARREL) {
      pM->t[1] += 1800;
    }
    pp++;
  } while (--n != 0);
  if (pBest != 0) {
    return pBest->S.pM->t;
  }
  return 0;
}

long Blast_at_ck_em(ENEMY_WORK *pSelf, OM_ESP_SET *pSet, OM_HIT_DAT *pDat) {
  SVECTOR Rot;
  MATRIX M;
  MATRIX Mt;
  VECTOR V;
  long *pPos;
  short Top;
  short Bot;
  uchar No;
  MATRIX *pM;
  ENEMY_WORK **pEnd;
  long Ret;
  ENEMY_WORK *pE;
  EM_BOX *pBox;
  long Dir;
  ulong Hit;
  long W;
  long D;
  long Life;
  long Dmg;
  ENEMY_WORK **pp;
  long Y1;
  long Y2;
  long i;
  long H;

  Rot.vx = 0;
  Rot.vy = pSet->Dir;
  Rot.vz = 0;
  RotMatrix(&Rot, &M);
  *(VECTOR *)M.t = *(VECTOR *)pSet->pPos;
  pPos = pSet->pPos;
  Top = pDat->Bot;
  Bot = pDat->Top;
  TransposeMatrix(&M, &Mt);
  SetRotMatrix(&Mt);
  No = pDat->Flg;
  pp = &G.pEnemy[2];
  i = 2;
  pEnd = G.pEnemy_end;
  if (pp == pEnd) {
    return 0;
  }
  Ret = 0;
  do {
    pE = *pp;
    i++;
    if ((pE->Be_flg & BE_ACTIVE) && pE->Damage_cnt == 0 && !(pE->Type & (TYPE_NO_MOVE | TYPE_SCE)) && pE != pSelf) {
      pBox = (EM_BOX *)&pE->Hit_bot;
      pM = pBox->pM;
      V.vx = pM->t[0] - pPos[0];
      V.vy = pM->t[1] - pPos[1];
      V.vz = pM->t[2] - pPos[2];
      ApplyRotMatrixLV(&V, &V);
      if (Top <= pBox->Top + V.vy && Bot >= pBox->Bot + V.vy) {
        Hit = 0;
        W = pDat->W + pE->Hit_r;
        D = pDat->D + pE->Hit_r;
        if ((V.vx + W) < (ulong)(W * 2) && (ulong)(V.vz + D) < (D * 2)) {
          Hit = 1;
        }
        if (Hit) {
          pE->Damage_flg &= DMGF_NO_SPREAD | DMGF_NO_HIGH;
          pE->Tmp_routine = *(ulong *)&pE->Routine_0;
          pE->Damage_flg |= DMGF_RANGE_MID;
          Life = pDat->Life;
          Dmg = pDat->Dmg;
          Dir = 0;
          pE->Damage_flg |= DMGF_ZONE_LOW;
          Y1 = pBox->Top + V.vy;
          Y2 = Y1;
          H = pBox->Bot - pBox->Top;
          Y1 += (H * pE->Hit_rate0) >> 8;
          Y2 += (H * pE->Hit_rate1) >> 8;
          if (Y1 > 0) {
            pE->Damage_flg &= ~DMGF_ZONE_MASK;
            pE->Damage_flg |= DMGF_ZONE_MID;
            Dir = 1;
          }
          if (Y2 > 0) {
            pE->Damage_flg &= ~DMGF_ZONE_MASK;
            pE->Damage_flg |= DMGF_ZONE_HIGH;
            Dir = 2;
          }
          if (pBox->Top + V.vy <= 0) {
            pE->Damage_flg &= ~DMGF_ZONE_MASK;
            pE->Damage_flg |= DMGF_ZONE_LOW;
            Dir = 0;
          }
          if (pBox->Bot + V.vy >= 0) {
            pE->Damage_flg &= ~DMGF_ZONE_MASK;
            pE->Damage_flg |= DMGF_ZONE_HIGH;
            Dir = 2;
          }
          pE->Damage_no = pDat->No;
          pE->Damage_cnt = Dmg;
          Hit = Behind_ck(pPos[0], pPos[2], pE);
          pE->Damage_flg |= Hit << 4;
          pE->Damage_flg |= (No & 0x1F) << 8;
          SET_ROUTINE_W(pE, (Dir << 8) | RT_DAMAGE);
          pE->Life -= Life;
          Ret |= 0x20000001;
          if (pE->Life < 0) {
            SET_ROUTINE_W(pE, (Dir << 8) | RT_DIE);
            pE->Damage_cnt |= DAMAGE_LOCK;
          }
        }
      }
    }
    pp++;
  } while (pp != pEnd);
  return Ret;
}

void Bonus_add(long a, long b) {
  G.Time_limit += b;
  G.Time_bonus += b;
  G.Score += a;
  if (G.Bonus_disp == 0) {
    G.Bonus_disp += 90;
  }
}

/* Two bytes per enemy Id - 0x10: the score, then the seconds. */
uchar Em_bonus_tbl[0x63] = {0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x06, 0x04, 0x02, 0x01, 0x0A, 0x06, 0x08, 0x05, 0x0A, 0x06, 0x07, 0x04, 0x01, 0x01, 0x01, 0x01, 0x0A, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00, 0x28, 0x14, 0x00, 0x00, 0xFA, 0x78, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
#define EM_BONUS ((uchar (*)[2])Em_bonus_tbl)

void Em_bonus_add(uchar Id, ulong Flg) {
  Id -= 0x10;
  if (Id == EM_TUISEKI2 - 0x10 && Flg != 0) {
    return;
  }
  if ((PL->Type & 0x1F) == ITEM_ROCKET_LAUNCHER) {
    Bonus_add(EM_BONUS[Id][0] / 3, EM_BONUS[Id][1]);
  } else {
    Bonus_add(EM_BONUS[Id][0], EM_BONUS[Id][1]);
  }
  if ((PL->Type & 0x1F) == ITEM_KNIFE) {
    if (Id == EM_TUISEKI2 - 0x10) {
      Bonus_add(EM_BONUS[Id][0], 0);
    } else {
      Bonus_add(EM_BONUS[Id][0], EM_BONUS[Id][1] * 7);
    }
  }
  if (Bonus_chain) {
    Bonus_add(EM_BONUS[Id][0] / 2, EM_BONUS[Id][1] / 2);
  }
  if (Bonus_chain > 1) {
    Bonus_add(EM_BONUS[Id][0], EM_BONUS[Id][1]);
  }
  if (Bonus_chain > 2) {
    Bonus_add(EM_BONUS[Id][0], EM_BONUS[Id][1]);
  }
  if (Flg == 0) {
    Bonus_chain++;
    if (G.Bonus_disp < 15) {
      G.Bonus_disp += 15;
    }
  }
}

void Time_bonus_put(void) {
  if (G.Bonus_disp != 0) {
    if (G.Time_bonus != 0) {
      Print_mode_set(0xFF, 0, 0x100);
      Time_bonus_bounce = Time_bonus_bounce * -1;
      Print14_col(214, Time_bonus_bounce + 32, 2, Time_bonus_fmt, G.Time_bonus);
    }
    G.Bonus_disp--;
    if (Time_bonus_bounce > 0) {
      Time_bonus_bounce--;
    }
    if (Time_bonus_old != G.Time_bonus) {
      Snd_se_stad(0xF, 0, 0, 0);
      Time_bonus_bounce = 4;
    }
    Time_bonus_old = G.Time_bonus;
  } else {
    G.Time_bonus = 0;
    Bonus_chain = 0;
    Time_bonus_old = 0;
    Time_bonus_bounce = 0;
  }
}
