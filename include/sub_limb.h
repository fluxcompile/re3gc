#ifndef SUB_LIMB_H
#define SUB_LIMB_H

#include "types.h"
#include "gte_types.h"

struct LIMB_WORK;

void Limb_rot_copy(MATRIX *pSrc, MATRIX *pDst);
void Limb_matrix_copy(MATRIX *pSrc, MATRIX *pDst);
long Limb_seq(struct LIMB_WORK *pLimb, ulong *pData, ulong *pTbl, ulong Flg);
void Limb_move(struct LIMB_WORK *pLimb, ulong Rate);
void Limb_trans(struct LIMB_WORK *pLimb);
void Limb_len_conv(short *p);

#endif
