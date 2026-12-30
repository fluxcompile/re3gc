#ifndef MD_SUB_H
#define MD_SUB_H

#include "types.h"
#include "gte_types.h"

struct LZ_BLOCK;
struct MD_OBJ;
struct PARTS_W;

ulong Mapping_tmd(ulong pTmd, long Tpage, long Clut);
ulong fn_800C129C(long *p, ulong pTim);
void MulLMatrix(MATRIX *lwm, MATRIX *klwm, MATRIX *nlm);
void rot_data_set03(ulong n, struct PARTS_W *pP, long Rate, short Hokan);
void J_hokan_set(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late);
struct LZ_BLOCK *Bomb_Parts_SortGT3(ulong pTmd, struct LZ_BLOCK *pLz, struct PARTS_W *pP);
struct LZ_BLOCK *Bomb_Parts_SortGT4(ulong pTmd, struct LZ_BLOCK *pLz, struct PARTS_W *pP);
void Md_tex_change(struct MD_OBJ *pObj, long Tpage, long Clut, long V, long U);
void Md_abr_set(struct MD_OBJ *pObj, long a);

extern short Bomb_tbl[2][30];
extern short Coat_mtx[16];
extern SVECTOR Gxm_bomb_rot;

#endif
