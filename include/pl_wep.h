#ifndef PL_WEP_H
#define PL_WEP_H

#include "types.h"
#include "gte_types.h"

struct AIM_DAT;
struct ENEMY_WORK;
struct HIT_SV;
struct OM_ESP_SET;
struct OM_HIT_DAT;
struct PL_HIT;

void Weapon_cls(struct ENEMY_WORK *pEm);
void Weapon_hide(struct ENEMY_WORK *pEm);
void Plw_set(struct ENEMY_WORK *pEm);
long Em_ck(struct ENEMY_WORK *pEm, ulong Max);
long Em_at_point_ck(MATRIX *pM, struct HIT_SV *pV, struct ENEMY_WORK *pEm);
long Pl_dodge_ck(long *pPos, long *pOld, struct PL_HIT *pHit, struct ENEMY_WORK *pPl);
ulong Weapon_at_ck(MATRIX *pM, struct AIM_DAT *pDat, ulong No);
void Mag_set(struct ENEMY_WORK *pEm);
void Mag_down(struct ENEMY_WORK *pEm);
void pl_bow_reset(struct ENEMY_WORK *pEm);
long pl_bow_clr(struct ENEMY_WORK *pEm);
uchar pl_bow_init(struct ENEMY_WORK *pEm);
uchar pl_bow_cnt(void);
void pl_bow(struct ENEMY_WORK *pEm);
short Rot_3D(long Vx, long Vz);
void Bow_lamp_init(void);
void Bow_lamp_draw(void);
long Blast_at_ck(struct OM_ESP_SET *pSet, struct OM_HIT_DAT *pDat);
ulong Weapon_at_ck_obj(MATRIX *pM, struct AIM_DAT *pDat, ulong No);
ulong Blast_at_ck_obj(struct OM_ESP_SET *pSet, struct OM_HIT_DAT *pDat);
long *Obj_search(struct ENEMY_WORK *pEm, ulong Max);
long Blast_at_ck_em(struct ENEMY_WORK *pSelf, struct OM_ESP_SET *pSet, struct OM_HIT_DAT *pDat);
void Bonus_add(long a, long b);
void Em_bonus_add(uchar Id, ulong Flg);
void Time_bonus_put(void);

extern char Plw_name[0x28];
extern uchar Em10_damage_tbl[0xA0];
extern uchar Em20_damage_tbl[0xA0];
extern uchar Em21_damage_tbl[0xA0];
extern uchar Em22_damage_tbl[0xA0];
extern uchar Em23_damage_tbl[0xA0];
extern uchar Em25_damage_tbl[0xA0];
extern uchar Em30_damage_tbl[0xA0];
extern uchar Em34_damage_tbl[0xA0];
extern uchar Em35_damage_tbl[0xA0];
extern uchar Em36_damage_tbl[0xA0];
extern uchar Em38_damage_tbl[0xA0];
extern uchar Em3f_damage_tbl[0xA0];
extern void *pEnemy_damage_tbl[48];
extern void *Aim_dat[160];
extern void *Pl_weapon_init[24];
extern uchar Dodge_order_tbl[0x20];
extern uchar Pl_mv05_cnt;
extern uchar Pl_neck_timer;
extern uchar Aim_dir;
/* The player's life level (0 fine, 1 caution or poisoned, 2 danger). */
extern uchar Pl_life_lv;
extern ulong Plw_hand_tmd;

#endif
