#include "types.h"
#include "gte_types.h"
#include "be_flg.h"
#include "em_work.h"
#include "byteorder.h"
#include "game_work.h"
#include "libgte.h"
#include "angle.h"
#include "joint.h"
#include "os_func.h"

/* Model helpers: texture page/CLUT offsets of a model, local matrices and part interpolation. */

/* A model's object table entry (0x18 bytes). */
typedef struct MD_OBJ {
  ulong pad0;            /* 0x00 */
  ulong pad4;            /* 0x04 */
  ulong Flg;             /* 0x08 */
  uchar *pPrim3;         /* 0x0C: 0xC-byte primitives */
  uchar *pPrim4;         /* 0x10: 0x10-byte primitives */
  ushort N_prim3;        /* 0x14 */
  ushort N_prim4;        /* 0x16 */
} MD_OBJ;

typedef struct MD_HEAD {
  ulong Size;            /* 0x00 */
  ulong N_obj;           /* 0x04 */
  MD_OBJ Obj[1];         /* 0x08 */
} MD_HEAD;

/* Fields of a part that the interpolation uses. */
#define P_L(pP, o) (*(ulong *)((uchar *)(pP) + (o)))

short Bomb_tbl[2][30] = {
  {
    30, 59, 87, 114, 140, 165, 189, 212, 234, 255, 275, 294, 312, 329, 345,
    360, 374, 387, 399, 410, 420, 429, 437, 444, 450, 455, 459, 462, 464, 465,
  },
  {
    60, 118, 174, 228, 280, 330, 378, 424, 468, 510, 550, 588, 624, 658, 690,
    720, 748, 774, 798, 820, 840, 858, 874, 888, 900, 910, 918, 924, 928, 930,
  },
};
short Coat_mtx[16] = {0, 0, 0x1000};
SVECTOR Gxm_bomb_rot = {0};

ulong Mapping_tmd(ulong pTmd, long Tpage, long Clut) {
  MD_OBJ *pObj;
  uchar *pP3;
  uchar *pP4;
  ulong n;
  MD_HEAD *pH;
  ulong i;

  pH = *(MD_HEAD **)&pTmd;
  i = pH->N_obj;
  pObj = pH->Obj;
  Clut <<= 6;
  do {
    pObj->Flg = pObj->Flg | (pObj->Flg + 2) / 3 << 16;
    pP3 = pObj->pPrim3;
    for (n = pObj->N_prim3; n != 0; n--) {
      pP3[6] += Tpage;
      *(ushort *)&pP3[2] += Clut;
      pP3 += 0xC;
    }
    pP4 = pObj->pPrim4;
    for (n = pObj->N_prim4; n != 0; n--) {
      *(ushort *)&pP4[6] += Tpage;
      *(ushort *)&pP4[2] += Clut;
      pP4 += 0x10;
    }
    pObj++;
  } while (--i != 0);
  DCStoreRange(pH, pH->Size);
  return pH->Size;
}

ulong fn_800C129C(long *p, ulong pTim) {
  return pTim;
}

void MulLMatrix(MATRIX *lwm, MATRIX *klwm, MATRIX *nlm) {
  VECTOR vec;
  MATRIX tmp;

  TransposeMatrix(lwm, &tmp);
  MulMatrix0(&tmp, klwm, nlm);
  vec.vx = klwm->t[0] - lwm->t[0];
  vec.vy = klwm->t[1] - lwm->t[1];
  vec.vz = klwm->t[2] - lwm->t[2];
  ApplyRotMatrixLV(&vec, &vec);
  nlm->t[0] = vec.vx;
  nlm->t[1] = vec.vy;
  nlm->t[2] = vec.vz;
}

void rot_data_set03(ulong n, PARTS_W *pP, long Rate, short Hokan) {
  void hokan_svec(SVECTOR *pRot, SVECTOR *pAdd, SVECTOR *pOut, short Rate);
  long Late;
  SVECTOR *pAdd;

  pAdd = (SVECTOR *)((uchar *)&Hokan + 2);
  Late = (short)(0x1000 - G.pEm->Hokan_flg * Hokan);
  do {
    pAdd->vx = pP->Rot_x + ((ulong)(pP->Old_x2 * Rate) >> 8);
    pAdd->vy = pP->Rot_y + ((ulong)(pP->Old_y2 * Rate) >> 8);
    pAdd->vz = pP->Rot_z + ((ulong)(pP->Old_z2 * Rate) >> 8);
    hokan_svec((SVECTOR *)&pP->Cdir_x, pAdd, (SVECTOR *)&pP->Cdir_x, Late);
    if (!(pP->Be_flg & PBE_KEEP_M)) {
      RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    }
    pP++;
  } while (--n != 0);
}

void J_hokan_rot_diff(PARTS_W *pP, ulong n);

void J_hokan_set(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late) {
  ulong *data_ptr;
  ulong *data_top;
  PARTS_W *pP;
  ulong top;
  ulong i;
  ulong j;
  long Pos_y;
  ENEMY_WORK *pEm;

  pEm = G.pEm;
  if (pEm->Be_flg & BE_HOKAN) {
    return;
  }
  pEm->Be_flg |= BE_HOKAN;
  top = (ushort)Get_le32((void *)(Seq_t_ptr + (pEm->Move_no * 2 + 1) * 4));
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_top = data_ptr;
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (top + (uchar)(ushort)Get_le16(pSeq_ptr));
  pP = pEm->pSin_parts_ptr;
  Pos_y = pEm->Parts0_pos_y * (short)(Get_le32(data_ptr + 1) >> 16);
  pP->Hokan_y = Pos_y >> 12;
  pP->Hokan_x = Get_le32(data_ptr);
  pP->Hokan_z = Get_le32(data_ptr + 1);
  if (Late) {
    do {
      pSeq_ptr--;
    } while (Get_le16(pSeq_ptr) & 0x100);
  } else {
    do {
      pSeq_ptr++;
    } while (Get_le16(pSeq_ptr) & 0x100);
  }
  data_top += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (top + (uchar)(ushort)Get_le16(pSeq_ptr));
  Pos_y = pEm->Parts0_pos_y * (short)(Get_le32(data_top + 1) >> 16);
  pP->Hokan_add_y = (Pos_y >> 12) - pP->Hokan_y;
  pP->Hokan_add_x = (short)Get_le32(data_top) - pP->Hokan_x;
  pP->Hokan_add_z = (short)Get_le32(data_top + 1) - pP->Hokan_z;
  data_top += 2;
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  do {
    P_L(&pP[0], 0x90) = Swap_half32((Get_le32(data_top) & 0xfff) | (Get_le32(data_top) & 0xfff000) << 4);
    pP[0].Old_z2 = Get_le32(data_top) >> 24 | Get_le32(data_top + 1) << 8;
    if (--j == 0) {
      break;
    }
    P_L(&pP[1], 0x90) = Swap_half32((Get_le32(data_top + 1) & 0xfff0) >> 4 | (Get_le32(data_top + 1) & 0xfff0000));
    pP[1].Old_z2 = Get_le32(data_top + 1) >> 28 | Get_le32(data_top + 2) << 4;
    if (--j == 0) {
      break;
    }
    P_L(&pP[2], 0x90) = Swap_half32((Get_le32(data_top + 2) & 0xfff00) >> 8 | (Get_le32(data_top + 2) & 0xfff00000) >> 4);
    pP[2].Old_z2 = Get_le32(data_top + 3);
    if (--j == 0) {
      break;
    }
    P_L(&pP[3], 0x90) = Swap_half32((Get_le32(data_top + 3) & 0xfff000) >> 12 | ((Get_le32(data_top + 3) & 0xff000000) >> 8 | Get_le32(data_top + 4) << 24));
    pP[3].Old_z2 = Get_le32(data_top + 4) >> 4;
    if (--j == 0) {
      break;
    }
    P_L(&pP[4], 0x90) = Swap_half32(Get_le32(data_top + 4) >> 16 | ((Get_le32(data_top + 4) & 0xf0000000) >> 12 | Get_le32(data_top + 5) << 20));
    pP[4].Old_z2 = Get_le32(data_top + 5) >> 8;
    if (--j == 0) {
      break;
    }
    P_L(&pP[5], 0x90) = Swap_half32(Get_le32(data_top + 5) >> 20 | Get_le32(data_top + 6) << 16);
    pP[5].Old_z2 = Get_le32(data_top + 6) >> 12;
    if (--j == 0) {
      break;
    }
    P_L(&pP[6], 0x90) = Swap_half32((Get_le32(data_top + 7) & 0xfff0) << 12 | (Get_le32(data_top + 6) >> 24 | (Get_le32(data_top + 7) & 0xf) << 8));
    pP[6].Old_z2 = Get_le32(data_top + 7) >> 16;
    if (--j == 0) {
      break;
    }
    P_L(&pP[7], 0x90) = Swap_half32((Get_le32(data_top + 8) & 0xfff00) << 8 | (Get_le32(data_top + 7) >> 28 | (Get_le32(data_top + 8) & 0xfff) << 4));
    pP[7].Old_z2 = Get_le32(data_top + 8) >> 20;
    data_top += 9;
    pP += 8;
  } while (--j);
  J_hokan_rot_diff(pEm->pSin_parts_ptr, i);
}

void J_hokan_rot_diff(PARTS_W *pP, ulong n) {
  ulong Msk;
  ulong d0;
  ulong d1;
  ulong d2;

  Msk = 0x80000000;
  do {
    P_L(pP, 0x90) &= 0x0FFF0FFF;
    d0 = pP->Old_x2 -= pP->Rot_x;
    d0 += ANG_180;
    if (d0 > ANG_360) {
      pP->Old_x2 += ANG_360 - (((d0 & Msk) == 0) << 13);
    }
    d1 = pP->Old_y2 -= pP->Rot_y;
    d1 += ANG_180;
    if (d1 > ANG_360) {
      pP->Old_y2 += ANG_360 - (((d1 & Msk) == 0) << 13);
    }
    pP->Old_z2 &= 0xFFF;
    d2 = pP->Old_z2 -= pP->Rot_z;
    d2 += ANG_180;
    if (d2 > ANG_360) {
      pP->Old_z2 += ANG_360 - (((d2 & Msk) == 0) << 13);
    }
    pP++;
  } while (--n != 0);
}

LZ_BLOCK *Bomb_Parts_SortGT3(ulong pTmd, LZ_BLOCK *pLz, PARTS_W *pP) {
  ulong a = a, b = b, c = c, d = d, e = e, f = f;
  ulong g = g, h = h, i = i, j = j, k = k, l = l;

  return pLz;
}

LZ_BLOCK *Bomb_Parts_SortGT4(ulong pTmd, LZ_BLOCK *pLz, PARTS_W *pP) {
  ulong a = a, b = b, c = c, d = d, e = e, f = f;
  ulong g = g, h = h, i = i, j = j, k = k, l = l;

  return pLz;
}

void Md_tex_change(MD_OBJ *pObj, long Tpage, long Clut, long V, long U) {
  uchar *pP4;
  uchar *pP3;
  MD_OBJ *pO;
  ulong n;

  pO = pObj;
  Clut <<= 6;
  pP3 = pO->pPrim3;
  for (n = pO->N_prim3; n != 0; n--, pP3 += 0xC) {
    pP3[6] += Tpage;
    *(ushort *)&pP3[2] += Clut;
    pP3[1] += V;
    pP3[5] += V;
    pP3[9] += V;
    pP3[0] += U;
    pP3[4] += U;
    pP3[8] += U;
  }
  pP4 = pO->pPrim4;
  for (n = pO->N_prim4; n != 0; n--, pP4 += 0x10) {
    *(ushort *)&pP4[6] += Tpage;
    *(ushort *)&pP4[2] += Clut;
    pP4[1] += V;
    pP4[5] += V;
    pP4[9] += V;
    pP4[0xD] += V;
    pP4[0] += U;
    pP4[4] += U;
    pP4[8] += U;
    pP4[0xC] += U;
  }
}

void Md_abr_set(MD_OBJ *pObj, long a) {
  uchar *pP;
  ulong n;

  a <<= 21;
  pP = pObj->pPrim3;
  for (n = *(ulong *)&pObj->N_prim3 & 0xFFFF; n != 0; n--, pP += 0xC) {
    *(ulong *)&pP[4] &= ~0x00600000;
    *(ulong *)&pP[4] |= a;
  }
  pP = pObj->pPrim4;
  for (n = *(ulong *)&pObj->N_prim3 >> 16; n != 0; n--, pP += 0x10) {
    *(ulong *)&pP[4] &= ~0x00600000;
    *(ulong *)&pP[4] |= a;
  }
}
