#include "types.h"
#include "gte_types.h"
#include "em_work.h"
#include "game_work.h"
#include "byteorder.h"
#include "libgte.h"
#include "joint.h"
#include "misc_bgm.h"
#include "sca.h"
#include "md_sub.h"
#include "os_func.h"

/* Limb helpers for the player models: two-bone leg solving, the leg angles read from the
 * motion data, matrix copies and the foot height adjustment on uneven ground. */

/* The model work as these functions see it (ENEMY_WORK's head, then the limb fields). */
typedef struct LIMB_WORK {
  ulong Be_flg;         /* 0x000 */
  short Routine;        /* 0x004: Routine_0/1 as one halfword */
  uchar pad006[0x1A];   /* 0x006 */
  MATRIX Workm;         /* 0x020 */
  uchar pad040[6];      /* 0x040 */
  ushort Type;          /* 0x046 */
  uchar pad048[0x24];   /* 0x048 */
  SVECTOR Cdir;         /* 0x06C */
  uchar pad074[0x3A];   /* 0x074 */
  ushort Sca_info;      /* 0x0AE */
  uchar pad0B0[0x58];   /* 0x0B0 */
  PARTS_W *pSin_parts_ptr; /* 0x108 */
  uchar pad10C[0x16];   /* 0x10C */
  short Ground;         /* 0x122 */
  uchar pad124[0x7C];   /* 0x124 */
  uchar Limb_no;        /* 0x1A0 */
  uchar Limb_cnt;       /* 0x1A1 */
  uchar Limb_hokan_flg; /* 0x1A2 */
  uchar Limb_mplay_flg; /* 0x1A3 */
  SVECTOR Foot[2];      /* 0x1A4 */
  ulong pLimb_len;         /* 0x1B4 */
  short Foot_ofs;       /* 0x1B8 */
} LIMB_WORK;

/* Leg matrices: [2] and [5] get the foot angles read by Limb_seq. */
MATRIX Limb_matrix[6];

void Limb_leg_solve(MATRIX *pOut, MATRIX *pM, long *pV, short *pLen);
void Limb_rot_copy(MATRIX *pSrc, MATRIX *pDst);
void Limb_matrix_copy(MATRIX *pSrc, MATRIX *pDst);
void Limb_trans(LIMB_WORK *pLimb);
void Limb_foot_set(LIMB_WORK *pLimb, long Lim);

/* Two-bone solve: turns pOut toward the target pV, and when the target is closer than the two
 * bone lengths (pLen[3], pLen[7]) bends the joint, writing the elbow rotation to pM. */
void Limb_leg_solve(MATRIX *pOut, MATRIX *pM, long *pV, short *pLen) {
  long c;
  long dist;
  long s;
  long l1;
  long l2;
  long x;
  long y;
  long z;
  long hl;
  long sum;
  MATRIX M2;
  MATRIX M1;

  x = pV[0];
  y = pV[1];
  z = -pV[2];
  hl = SquareRoot0(x * x + y * y);
  dist = SquareRoot0(x * x + y * y + z * z);
  s = (z << 12) / dist;
  c = (hl << 12) / dist;
  *(long *)&M2.m[0][0] = Swap_half32(0x1000);
  *(long *)&M2.m[0][2] = 0;
  M2.m[1][1] = c;
  M2.m[1][2] = s;
  M2.m[2][0] = 0;
  M2.m[2][1] = -s;
  M2.m[2][2] = c;
  s = (x << 12) / hl;
  c = (y << 12) / hl;
  M1.m[0][0] = c;
  M1.m[0][1] = s;
  M1.m[0][2] = 0;
  M1.m[1][0] = -s;
  M1.m[1][1] = c;
  M1.m[1][2] = 0;
  *(long *)&M1.m[2][0] = 0;
  *(long *)&M1.m[2][2] = Swap_half32(0x1000);
  CompM(&M1, &M2, &M1);
  l1 = pLen[3];
  l2 = pLen[7];
  sum = l1 + l2;
  if (dist < sum) {
    c = ((dist * dist + l1 * l1 - l2 * l2) << 3) / l1;
    c <<= 8;
    c /= dist;
    s = SquareRoot0(0x1000000 - c * c);
    M2.m[0][0] = c;
    M2.m[0][1] = s;
    M2.m[0][2] = 0;
    M2.m[1][0] = -s;
    M2.m[1][1] = c;
    M2.m[1][2] = 0;
    *(long *)&M2.m[2][0] = 0;
    *(long *)&M2.m[2][2] = Swap_half32(0x1000);
    MulMatrix(&M1, &M2);
    if (dist > sum + 500) {
      c = ((l2 * l2 + l1 * l1 - dist * dist) << 3) / l1;
      c <<= 8;
    c /= l2;
    } else {
      c = ((l2 * l2 + l1 * l1 - dist * dist) << 4) / l1;
      c <<= 7;
    c /= l2;
    }
    s = SquareRoot0(0x1000000 - c * c);
    pM->m[0][0] = -c;
    pM->m[0][1] = -s;
    pM->m[0][2] = 0;
    pM->m[1][0] = s;
    pM->m[1][1] = -c;
    pM->m[1][2] = 0;
    *(long *)&pM->m[2][0] = 0;
    *(long *)&pM->m[2][2] = Swap_half32(0x1000);
  }
  MulMatrix(pOut, &M1);
}

void Limb_rot_copy(MATRIX *pSrc, MATRIX *pDst) {
  long r0, r1, r2, r3, r4;

  r0 = ((long *)pSrc)[0];
  r1 = ((long *)pSrc)[1];
  r2 = ((long *)pSrc)[2];
  r3 = ((long *)pSrc)[3];
  r4 = ((long *)pSrc)[4];
  ((long *)pDst)[0] = r0;
  ((long *)pDst)[1] = r1;
  ((long *)pDst)[2] = r2;
  ((long *)pDst)[3] = r3;
  ((long *)pDst)[4] = r4;
}

void Limb_matrix_copy(MATRIX *pSrc, MATRIX *pDst) {
  long r0, r1, r2, r3, r4, r5, r6, r7;

  r0 = ((long *)pSrc)[0];
  r1 = ((long *)pSrc)[1];
  r2 = ((long *)pSrc)[2];
  r3 = ((long *)pSrc)[3];
  r4 = ((long *)pSrc)[4];
  r5 = ((long *)pSrc)[5];
  r6 = ((long *)pSrc)[6];
  r7 = ((long *)pSrc)[7];
  ((long *)pDst)[0] = r0;
  ((long *)pDst)[1] = r1;
  ((long *)pDst)[2] = r2;
  ((long *)pDst)[3] = r3;
  ((long *)pDst)[4] = r4;
  ((long *)pDst)[5] = r5;
  ((long *)pDst)[6] = r6;
  ((long *)pDst)[7] = r7;
}

/* Reads one frame of limb data: the two foot offsets and the packed 12-bit leg angles of parts
 * 9, 11, 12 and 14. Flg's high half plays the frames backward. Returns 1 after the last frame. */
long Limb_seq(LIMB_WORK *pLimb, ulong *pData, ulong *pTbl, ulong Flg) {
  long Ret;
  PARTS_W *pP;
  ulong n;
  MATRIX *pM;
  short k;
  long f;

  pM = Limb_matrix;
  Ret = 0;
  n = Get_le32(&pTbl[pLimb->Limb_no * 2]);
  k = (ushort)Get_le32((uchar *)pTbl + pLimb->Limb_no * 2 * 4 + 4);
  pTbl = (ulong *)((ushort *)pTbl + (n >> 17));
  n &= 0xffff;
  if (Flg & 0xffff0000) {
    pTbl = (ulong *)((ushort *)pTbl + (n - pLimb->Limb_cnt - 1));
  } else {
    pTbl = (ulong *)((ushort *)pTbl + pLimb->Limb_cnt);
  }
  f = (uchar)(ushort)Get_le16(pTbl);
  pData += (Get_le32(pData) >> 16) / 4;
  pData += (f + k) * 8;
  *(long *)&pLimb->Foot[0].vx = Swap_half32(Get_le32(&pData[5]));
  pLimb->Foot[0].vz = (ushort)Get_le32(&pData[6]);
  *(long *)&pLimb->Foot[1].vx = Swap_half32(Get_le32(&pData[6]) >> 16 | Get_le32(&pData[7]) << 16);
  pLimb->Foot[1].vz = Get_le32(&pData[7]) >> 16;
  pP = &pLimb->pSin_parts_ptr[9];
  pP->Cdir_y = Get_le32(&pData[2]) & 0xfff;
  pP = &pLimb->pSin_parts_ptr[12];
  pP->Cdir_y = (Get_le32(&pData[3]) & 0xfffffff) >> 16;
  pP = &pLimb->pSin_parts_ptr[11];
  *(long *)&pP->Cdir_x = Swap_half32(((short)(Get_le32(&pData[2]) >> 24) | (short)((Get_le32(&pData[3]) & 0xf) << 8)) << 16 |
                                     (short)((Get_le32(&pData[2]) & 0xfff000) >> 12));
  pP->Cdir_z = (Get_le32(&pData[3]) & 0xfff0) >> 4;
  RotMatrixYXZ((SVECTOR *)&pP->Cdir_x, &pM[2]);
  pP = &pLimb->pSin_parts_ptr[14];
  *(long *)&pP->Cdir_x = Swap_half32(((short)(Get_le32(&pData[3]) >> 28) | (short)((Get_le32(&pData[4]) & 0xff) << 4)) |
                                     (short)((Get_le32(&pData[4]) & 0xfff00) >> 8) << 16);
  pP->Cdir_z = Get_le32(&pData[4]) >> 20;
  RotMatrixYXZ((SVECTOR *)&pP->Cdir_x, &pM[5]);
  if (++pLimb->Limb_cnt >= n) {
    pLimb->Limb_cnt = 0;
    return 1;
  }
  return 0;
}

void Limb_move(LIMB_WORK *pLimb, ulong Rate) {
  MATRIX Mb;
  MATRIX Mf;
  MATRIX Me;
  MATRIX Mc;
  MATRIX Ma;
  MATRIX Md;
  VECTOR Vt;
  short H;
  short *pLen;
  PARTS_W *pP2;
  PARTS_W *pP;
  MATRIX *pM;
  uchar Cnt;

  pM = Limb_matrix;
  Cnt = pLimb->Limb_hokan_flg;
  pP = pLimb->pSin_parts_ptr;
  RotMatrix(&pLimb->Cdir, &pLimb->Workm);
  CompM(&pLimb->Workm, (MATRIX *)pP->M, &Ma);
  CompM(&Ma, (MATRIX *)pP[8].M, &pP[8].Workm);
  pP = &pLimb->pSin_parts_ptr[8];
  Limb_rot_copy(&pP->Workm, &Mb);
  Mb.t[0] = (pP->Workm.t[0] - pLimb->Workm.t[0]) << 3;
  Mb.t[1] = (pP->Workm.t[1] - pLimb->Workm.t[1]) << 3;
  Mb.t[2] = (pP->Workm.t[2] - pLimb->Workm.t[2]) << 3;
  pLen = (short *)pLimb->pLimb_len;
  pP = &pLimb->pSin_parts_ptr[9];
  pP2 = &pLimb->pSin_parts_ptr[12];
  RotMatrix((SVECTOR *)&pP->Cdir_x, &pM[0]);
  RotMatrix((SVECTOR *)&pP2->Cdir_x, &pM[3]);
  Limb_rot_copy(&pLimb->Workm, &Mc);
  Limb_rot_copy(&pM[0], &Ma);
  Limb_rot_copy(&pM[3], &Md);
  Limb_rot_copy(&IDMATRIX, &pM[1]);
  Limb_rot_copy(&IDMATRIX, &pM[4]);
  Ma.t[0] = pLen[0];
  Ma.t[1] = pLen[1];
  Ma.t[2] = pLen[2];
  Md.t[0] = pLen[4];
  Md.t[1] = pLen[5];
  Md.t[2] = pLen[6];
  CompM(&Mb, &Md, &Me);
  CompM(&Mb, &Ma, &Mf);
  if (pLimb->Sca_info & SCAF_STAIRS) {
    Limb_foot_set(pLimb, pLimb->pSin_parts_ptr->Pos_y);
  }
  ApplyMatrix(&Mc, &pLimb->Foot[0], (VECTOR *)Mc.t);
  ApplyRotMatrix(&pLimb->Foot[1], &Vt);
  MulLMatrix(&Mf, &Mc, &Ma);
  Mc.t[0] = Vt.vx;
  Mc.t[1] = Vt.vy;
  Mc.t[2] = Vt.vz;
  MulLMatrix(&Me, &Mc, &Md);
  Limb_leg_solve(&pM[0], &pM[1], Ma.t, pLen);
  Limb_leg_solve(&pM[3], &pM[4], Md.t, pLen);
  if (Cnt == 0) {
    Limb_rot_copy(&pM[0], (MATRIX *)pP[0].M);
    Limb_rot_copy(&pM[1], (MATRIX *)pP[1].M);
    Limb_rot_copy(&pM[2], (MATRIX *)pP[2].M);
    Limb_rot_copy(&pM[3], (MATRIX *)pP2[0].M);
    Limb_rot_copy(&pM[4], (MATRIX *)pP2[1].M);
    Limb_rot_copy(&pM[5], (MATRIX *)pP2[2].M);
  } else {
    H = (ushort)Rate * Cnt;
    HMatrix((MATRIX *)pP[0].M, &pM[0], (MATRIX *)pP[0].M, 0x1000 - H);
    HMatrix((MATRIX *)pP[1].M, &pM[1], (MATRIX *)pP[1].M, 0x1000 - H);
    HMatrix((MATRIX *)pP[2].M, &pM[2], (MATRIX *)pP[2].M, 0x1000 - H);
    HMatrix((MATRIX *)pP2[0].M, &pM[3], (MATRIX *)pP2[0].M, 0x1000 - H);
    HMatrix((MATRIX *)pP2[1].M, &pM[4], (MATRIX *)pP2[1].M, 0x1000 - H);
    HMatrix((MATRIX *)pP2[2].M, &pM[5], (MATRIX *)pP2[2].M, 0xfff - H);
    pLimb->Limb_hokan_flg--;
  }
}

/* Puts the two feet (parts 11 and 14) into the model's frame. */
void Limb_trans(LIMB_WORK *pLimb) {
  PARTS_W *pR;
  PARTS_W *pL;

  pR = &pLimb->pSin_parts_ptr[9];
  pL = &pLimb->pSin_parts_ptr[12];
  MulMatrix0(&pLimb->Workm, (MATRIX *)pR[2].M, &pR[2].Workm);
  MulMatrix0(&pLimb->Workm, (MATRIX *)pL[2].M, &pL[2].Workm);
}

/* Lowers the model (Foot_ofs) when the ground under a foot is more than Lim below it, and raises
 * a foot whose ground is higher. */
void Limb_foot_set(LIMB_WORK *pLimb, long Lim) {
  long n;
  long h;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Ofs;
  SVECTOR Rot = {0, 0, 0, 0};

  n = 0;
  pLimb->Foot_ofs = 0;
  Rot.vy = pLimb->Cdir.vy;
  RotMatrix(&Rot, &M);
  ApplyMatrixSV(&M, &pLimb->Foot[0], &Ofs);
  ApplyMatrixSV(&M, &pLimb->Foot[1], &Rot);
  Pos.vx = pLimb->Workm.t[0] + (Ofs.vx >> 3);
  Pos.vz = pLimb->Workm.t[2] + (Ofs.vz >> 3);
  Pos.vy = pLimb->Workm.t[1];
  h = Sca_get_ground(&Pos, 800, 0x8000, 0x69);
  h -= pLimb->Ground;
  if (h > Lim) {
    h <<= 3;
    if (h < pLimb->Foot[0].vy) {
      pLimb->Foot[0].vy = h;
    } else {
      pLimb->Foot_ofs += (h - pLimb->Foot[0].vy) >> 6;
      n++;
    }
  }
  Pos.vx = pLimb->Workm.t[0] + (Rot.vx >> 3);
  Pos.vz = pLimb->Workm.t[2] + (Rot.vz >> 3);
  Pos.vy = pLimb->Workm.t[1];
  h = Sca_get_ground(&Pos, 800, 0x8000, 0x69);
  h -= pLimb->Ground;
  if (h > Lim) {
    h <<= 3;
    if (h < pLimb->Foot[1].vy) {
      if ((ENEMY_WORK *)pLimb != G.pEnemy[0] && pLimb->Type != 1) {
        pLimb->Foot[1].vy = h;
      }
    } else {
      pLimb->Foot_ofs += (h - pLimb->Foot[1].vy) >> 6;
      n++;
    }
  }
  if (n != 0) {
    pLimb->Foot_ofs >>= n - 1;
  }
  if (pLimb->Routine != Swap16(0x501)) {
    pLimb->Foot_ofs = 0;
  }
}

/* Byte-swaps a matrix's rotation part (10 halfwords) in place and flushes it. */
void Limb_len_conv(short *p) {
  p[0] = Get_le16(&p[0]);
  p[1] = Get_le16(&p[1]);
  p[2] = Get_le16(&p[2]);
  p[3] = Get_le16(&p[3]);
  p[4] = Get_le16(&p[4]);
  p[5] = Get_le16(&p[5]);
  p[6] = Get_le16(&p[6]);
  p[7] = Get_le16(&p[7]);
  p[8] = Get_le16(&p[8]);
  p[9] = Get_le16(&p[9]);
  DCStoreRange(p, 20);
}
