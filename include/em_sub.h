#ifndef EM_SUB_H
#define EM_SUB_H

#include "types.h"
#include "gte_types.h"

struct ENEMY_WORK;
struct KAGE_WORK;

short Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
ulong Gacha_ch(void);
void Kage_work_set(ulong **pK, ulong Off, ulong Half, ulong Color, long *pPos);
void Kage_work_sort(void);
void Kage_work9_sort(void);
void Add_speedXYZ(struct ENEMY_WORK *pEm, long muki_y, long muki_z);
void Rot_speedXZ(struct ENEMY_WORK *pEm, long muki, short *pX, short *pZ);
long Goto01_ck(struct ENEMY_WORK *pEm, short Dir, short Add_dir);
long Dir_pos_ck(VECTOR *pV, VECTOR *pP, short Hed_dir, short Hani_dir);
long L_pos_ckXZ(VECTOR *pV, VECTOR *pP, ulong Ll);
long Behind_ck(long x, long z, struct ENEMY_WORK *pT);
uchar Cdir_ck2(struct ENEMY_WORK *pEm, struct ENEMY_WORK *pT);
uchar Cdir_ck_dir(short Dir0, short Dir1);
void Null_pos_set_hokan(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
void Em_seq_sound(struct ENEMY_WORK *pEm);
void Foot_set_pl(struct ENEMY_WORK *pEm, ulong Mode, ulong Foot_no);
void Kage_work_init(void);
void Kage_work9_init(void);
void Kage_work_set9(ulong **pK, ulong Off, ulong Half, ulong Color, long *pPos);
void MulKage(struct KAGE_WORK *pKw, short Ground, short Dir_y, ulong Flg);
void Kage_work_color_set(ulong pK, ulong Color);
void Kage_work9_color_set(ulong pK, ulong Color);
void Rot_neck(struct ENEMY_WORK *pPm, short Cdir_y);
struct ENEMY_WORK *Em_work_copy(struct ENEMY_WORK *pEm);

#endif
