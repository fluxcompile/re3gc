#ifndef JOINT_H
#define JOINT_H

#include "types.h"
#include "gte_types.h"

struct ENEMY_WORK;
struct JOINT_P;
struct PARTS_W;

void Joint_trans2(struct ENEMY_WORK *pEm, struct PARTS_W *pP_ptr, ulong Be_flg, long *pPos);
void Joint_trans_after(struct ENEMY_WORK *pEm, struct PARTS_W *pP_ptr, ulong Be_flg, long *pPos);
void ko_joint_trans3(struct ENEMY_WORK *pEm, struct PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm);
ulong PartsWork_set(struct ENEMY_WORK *pEm, ulong work_top);
void PartsWork_pos_set(struct ENEMY_WORK *pEm, ulong *pKan_t_ptr);
void HMatrix(MATRIX *pM0, MATRIX *pM1, MATRIX *pM2, ulong Late);
void hokan_svec(SVECTOR *pRot, SVECTOR *pAdd, SVECTOR *pOut, long Rate);
ulong J_seq_hokan(ulong Kan_t_ptr, ulong Seq_t_ptr, long no, ulong Late_flg);
long Joint_move_p(struct JOINT_P *pJp, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);

extern MATRIX COLORMATRIX;
extern MATRIX LIGHTMATRIX;
extern MATRIX IDMATRIX;
extern MATRIX GsWSMATRIX;

#endif
