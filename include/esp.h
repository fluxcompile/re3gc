#ifndef ESP_H
#define ESP_H

#include "types.h"
#include "gte_types.h"

struct ESP_WORK;

/* An enemy's blood effect. */
typedef struct BLOOD_TBL {
  uchar Id;               /* 0x0 */
  uchar Type;             /* 0x1 */
  ushort Dir;             /* 0x2 */
  ushort Ofs;             /* 0x4 */
  ushort Zoom;            /* 0x6 */
} BLOOD_TBL;

/* Esp_call's two packed arguments. Bit: the CLUT group, a byte Esp_call only stores, the sequence
   and the effect type (matched against the room's effect table). Mag_dir: speed and direction. */
#define ESP_BIT(grp, b2, seq, type) ((grp) << 24 | (b2) << 16 | (seq) << 8 | (type))
#define ESP_MAG_DIR(mag, dir) ((mag) << 16 | (ushort)(dir))

/* Effect types, checked by rendering each effect's sprites from the disc and by the code that calls
   them. 0-5 are core00.esp (slots 0-15, loaded once). Type 4 is a single 8x8 square and has no
   name. */
#define ESP_BLOOD 0
#define ESP_MUZZLE 1
#define ESP_SHELL 2
#define ESP_SMOKE 3
#define ESP_FIRE 5

/* Room types (slots 16-31, from each room file; an id means the same effect in every room). */
#define ESP_GORE 8       /* red spray */
#define ESP_FLESH 9      /* flesh chunks */
#define ESP_RAIN 10      /* Rain_move's drops */
#define ESP_EXPLOSION 12 /* fireball */
#define ESP_RIPPLE 14    /* expanding ring, Em10_water and the player in water */
#define ESP_FEATHER 15
#define ESP_POISON2 24
#define ESP_POISON 26    /* gas cloud */
#define ESP_SPLASH 28
#define ESP_ELECTRIC 43  /* lightning arcs, em30 */
#define ESP_ROCK 54      /* rocks, em30 */
int Esp_init_C(void);
int Esp_init_R(void);
struct ESP_WORK *Esp_child_call(struct ESP_WORK *pEsp, u32 Bit, u32 Mag_dir, void *pMat, long *pPos, void *pDsv);
struct ESP_WORK *Esp_call(u32 Bit, u32 Mag_dir, void *pMat, SVECTOR *pSv, void *pDsv);
int Esp_kill(u32 Bit, void *pSprt);
int Esp_ctrl(u32 Id, void *pSprt, u32 Rtn, u32 Free);
void Esp_move(void);
void Esp_speed_move(struct ESP_WORK *pEsp);
void Esp_pos_calc(struct ESP_WORK *pEsp);
void Esp_anim(struct ESP_WORK *pEsp);

extern ushort Esp_rumble_tbl[46];
extern void (*Esp_tblj[])(struct ESP_WORK *pEsp);
extern struct OM_HIT_DAT *pEsp_hit_tbl[];

#endif
