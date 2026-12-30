#ifndef PL_MV05_H
#define PL_MV05_H

#include "types.h"

struct ENEMY_WORK;

void pl_mv05_pad(struct ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv05(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv05_w0(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w0_t2(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w0_t7(struct ENEMY_WORK *pEm);
void pl_mv05_w1(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t0(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t1(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t2(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t3(struct ENEMY_WORK *pEm);
void pl_mv05_w2_t4(struct ENEMY_WORK *pEm);
void pl_mv05_w1_t5(struct ENEMY_WORK *pEm);
void pl_mv05_sub(struct ENEMY_WORK *pEm);
void pl_mv05_w0_t6(struct ENEMY_WORK *pEm);
void pl_mv05_w0_t8(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w0_t9(struct ENEMY_WORK *pEm);
void pl_mv05_w0_t10(struct ENEMY_WORK *pEm);
void pl_mv05_w2(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w2_t1(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w2_t2(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t4(struct ENEMY_WORK *pEm);
void pl_mv05_w5(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w5_t2(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void G_rot(struct ENEMY_WORK *pEm);
void Plw10_rot(struct ENEMY_WORK *pEm);
void Gat_lp_st(struct ENEMY_WORK *pEm);
void Gat_rot(struct ENEMY_WORK *pEm);
void pl_w01_t2_move(struct ENEMY_WORK *pEm);
void pl_w02_t2_move(struct ENEMY_WORK *pEm);
void pl_w04_t2_move(struct ENEMY_WORK *pEm);
void pl_w05_t2_move(struct ENEMY_WORK *pEm);
void pl_w06_t2_move(struct ENEMY_WORK *pEm);
void pl_w07_t2_move(struct ENEMY_WORK *pEm);
void pl_w08_t2_move(struct ENEMY_WORK *pEm);
void pl_w09_t2_move(struct ENEMY_WORK *pEm);
void pl_w0a_t2_move(struct ENEMY_WORK *pEm);
void pl_w0b_t2_move(struct ENEMY_WORK *pEm);
void pl_w0c_t2_move(struct ENEMY_WORK *pEm);
void pl_w0d_t2_move(struct ENEMY_WORK *pEm);
void pl_w0e_t2_move(struct ENEMY_WORK *pEm);
void pl_w0f_t2_move(struct ENEMY_WORK *pEm);
void pl_w10_t2_move(struct ENEMY_WORK *pEm);
void pl_w11_t2_move(struct ENEMY_WORK *pEm);
void pl_w13_t2_move(struct ENEMY_WORK *pEm);
void pl_w14_t2_move(struct ENEMY_WORK *pEm);
void Plw_load(struct ENEMY_WORK *pEm);

extern void *pl_mv05_t2_spr[20];
extern uchar Pl_weapon_kyan[0x3C];
extern uchar Pl_weapon_rot[0x14];
extern uchar Pl_weapon_mot_type[0x15];
extern uchar Pl_weapon_rumble_tbl[0x73];
extern void *pl_mv05_w0_tbl[11];
extern void *pl_mv05_w1_tbl[11];
extern void *pl_mv05_w2_tbl[11];
extern void *pl_mv05_w5_tbl[11];
extern short G_rot_data_z[20];
extern short Plw10_rot_data_z[12];

#endif
