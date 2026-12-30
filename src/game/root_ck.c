#include "types.h"
#include "byteorder.h"
#include "gte_types.h"
#include "game_work.h"
#include "em_work.h"
#include "room.h"
#include "libgte.h"
#include "sub.h"
#include "sca.h"
#include "os_func.h"
#include "em_id.h"

/* Route checks: enemies find a path to their target through the room's guide blocks. */

typedef struct ROOT_OBJ {
  SVECTOR *pVert;                 /* 0x0 */
  ulong pad4;                     /* 0x4 */
  ulong nVert;                    /* 0x8 */
} ROOT_OBJ;

typedef struct ROOT_PARTS {
  uchar pad0[0x8];
  ROOT_OBJ *pObj;                 /* 0x8 */
  uchar padc[0x84 - 0xC];
  uchar Parts_no;                    /* 0x84 */
  uchar pad85[0x98 - 0x85];
  SA_HEAD *pSa_dat_head;          /* 0x98 */
  uchar pad9c[0xBC - 0x9C];
} ROOT_PARTS;

typedef struct ROOT_EM {
  uchar pad0[0x14];
  void *pParts_tbl;               /* 0x14 */
  uchar pad18[0xE8 - 0x18];
  uchar *pE8;                     /* 0xE8 */
  uchar padec[0x108 - 0xEC];
  ROOT_PARTS *pParts;             /* 0x108 */
  uchar pad10c[0x118 - 0x10C];
  ulong *pSa_dat;               /* 0x118 */
} ROOT_EM;

uchar Guide_check(short target_x, short target_z, uchar Flg);
/* Route request passed to kara_rootck2. */
typedef struct ROOT_ARG {
  uchar P_area;                   /* 0x0 */
  uchar T_area;                   /* 0x1 */
  uchar pad2[2];
  short T_x;                      /* 0x4 */
  short T_z;                      /* 0x6 */
} ROOT_ARG;

/* A guide block (0x30 bytes): Tnari has a bit per neighboring block, Pt[n] is the guide point
 * shared with block n, and Tbl + Ofs + Idx[a] * Mul + Idx[b] the distance between two of them. */
typedef struct ROOT_BLK {
  short X;                        /* 0x00 */
  short Z;                        /* 0x02 */
  ushort W;                       /* 0x04 */
  ushort D;                       /* 0x06 */
  uchar Pt[16];                   /* 0x08 */
  uchar Idx[16];                  /* 0x18 */
  ushort Tnari;                   /* 0x28 */
  ushort Ofs;                     /* 0x2A */
  uchar Mul;                      /* 0x2C */
  uchar pad2D;
  ushort Type;                    /* 0x2E */
} ROOT_BLK;

/* A guide point (8 bytes): a passage of width W, along z when Dir is set. */
typedef struct ROOT_PT {
  short X;                        /* 0x0 */
  short Z;                        /* 0x2 */
  ushort W;                       /* 0x4 */
  uchar Dir;                      /* 0x6 */
  uchar pad7;
} ROOT_PT;

/* A step of kara_rootck2's search. */
typedef struct ROOT_NODE {
  long X;                         /* 0x0 */
  long Z;                         /* 0x4 */
  ushort Tnari;                   /* 0x8, neighbors left to try */
  ushort Tuuka;                   /* 0xA, blocks passed */
  ushort Ll;                      /* 0xC, length so far */
  uchar Area;                     /* 0xE */
  uchar Pt;                       /* 0xF */
} ROOT_NODE;

typedef struct ROOT_LINE {
  short X1;                       /* 0x0 */
  short Z1;                       /* 0x2 */
  short X2;                       /* 0x4 */
  short Z2;                       /* 0x6 */
} ROOT_LINE;

ulong kara_rootck2(ENEMY_WORK *pEm, short *pBlock, ROOT_ARG *pArg, long *pPos);
void Root_ck_dist(VECTOR *pPos, SVECTOR *pDest, long Spd, SVECTOR *pOut);

uchar Subpl_walk[20][2] = {
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
};
uchar Subpl_back[20][2] = {
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
  {65, 48}, {65, 48}, {65, 48}, {65, 48}, {65, 48},
};
uchar Subpl_dir[20][2] = {
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96},
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96},
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96},
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96},
};
uchar Subpl_ato[20][2] = {
  {45, 48}, {45, 48}, {45, 48}, {45, 48}, {45, 48},
  {45, 48}, {45, 48}, {45, 48}, {45, 48}, {45, 48},
  {45, 48}, {45, 48}, {45, 48}, {45, 48}, {45, 48},
  {45, 48}, {45, 48}, {45, 48}, {45, 48}, {45, 48},
};
uchar Subpl_run[20][2] = {
  {210, 72}, {210, 72}, {210, 72}, {210, 72}, {210, 72},
  {210, 72}, {210, 72}, {210, 72}, {210, 72}, {210, 72},
  {210, 72}, {210, 72}, {210, 72}, {210, 72}, {210, 72},
  {210, 72}, {210, 72}, {210, 72}, {210, 72}, {210, 72},
};

uchar Root_ck(ENEMY_WORK *pEm, VECTOR *Dest, uchar Dest_area, uchar Mode) {
  GAME_WORK *pG;
  ushort *pFlg;
  uchar *pCnt;
  short *block;
  ulong T_area_no;
  long T_x;
  long T_z;
  ulong P_area_no;
  long T_floor;
  ROOT_ARG Arg;

  pG = pG;
  pG = &G;
  pCnt = &pEm->Root_ck_cnt;
  pFlg = &pEm->Status_flg;
  if (!pG->pRoom->pBlock) {
    *pFlg |= ACT_SEE_PL;
    return 0;
  }
  if (!pEm->Routine_0) {
    *pFlg |= ACT_SEE_PL;
    return 0;
  }
  if (!*pCnt) {
    *pCnt = 8;
  }
  (*pCnt)--;
  if (pEm->Life < 0 && pEm->Id != EM_TUISEKI2_TEN) {
    return 0;
  }
  if (!(*pCnt & 0xf)) {
    if (!(pEm->Type & TYPE_SEE_PL)) {
      *pFlg &= ~ACT_SEE_PL;
      if (((ENEMY_WORK *)pG->Player)->pSin_parts_ptr) {
        if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t,
                         (VECTOR *)(((ENEMY_WORK *)pG->Player)->pSin_parts_ptr[((ENEMY_WORK *)pG->Player)->Neck_no].Workm.t),
                         0x40, 1)) {
          *pFlg |= ACT_SEE_PL;
        }
      }
    } else {
      *pFlg |= ACT_SEE_PL;
    }
  }
  if (*pFlg & 0x8000) {
    pEm->Dest_x = Dest->vx;
    pEm->Dest_z = Dest->vz;
    return 2;
  }
  if (pEm->Type & (TYPE_SCE | TYPE_DIRECT)) {
    return 2;
  }
  P_area_no = Guide_check(pEm->Pos_x, pEm->Pos_z, pEm->nFloor);
  if (!Dest) {
    return 2;
  }
  T_x = Dest->vx;
  T_z = Dest->vz;
  T_floor = Dest->vy / -1800;
  T_area_no = Guide_check(T_x, T_z, T_floor);
  if ((P_area_no == 0xff || T_area_no == 0xff) && !Mode) {
    return 2;
  }
  if (Mode) {
    T_area_no = Dest_area;
    block = pG->pRoom->pBlock + T_area_no * 24 + 4;
    T_x = (block[0] + block[2]) >> 1;
    T_z = (block[1] + block[3]) >> 1;
  }
  if (P_area_no == T_area_no) {
    pEm->Dest_x = T_x;
    pEm->Dest_z = T_z;
    return 1;
  }
  if (*pCnt) {
    return 2;
  }
  Arg.P_area = P_area_no;
  Arg.T_area = T_area_no;
  Arg.T_x = T_x;
  Arg.T_z = T_z;
  kara_rootck2(pEm, pG->pRoom->pBlock, &Arg, &pEm->Pos_x);
  pG = pG;
  return 1;
}

uchar Rnd_area(void) {
  ulong atari_ctr;

  atari_ctr = Get_le16(G.pRoom->pBlock);
  if (atari_ctr == 0) {
    return 0xff;
  }
  atari_ctr = Rnd() % atari_ctr;
  return atari_ctr;
}

uchar Guide_check(short target_x, short target_z, uchar Flg) {
  short *atari_ptr;
  short atari_ctr;
  ushort atari_size;

  atari_ctr = Get_le16(G.pRoom->pBlock);
  atari_ptr = (short *)G.pRoom->pBlock + atari_ctr * 24 + 4;
  do {
    atari_ptr -= 24;
    atari_ctr--;
    if (!Get_le16(&atari_ptr[23]) || Flg + 0x11 == Get_le16(&atari_ptr[23])) {
      atari_size = atari_ptr[2];
      if ((ushort)(target_x - atari_ptr[0]) < atari_size) {
        atari_size = atari_ptr[3];
        if ((ushort)(target_z - atari_ptr[1]) < atari_size) {
          return atari_ctr;
        }
      }
    }
  } while (atari_ctr);
  return 0xff;
}

static inline uchar Root_line_cross(ROOT_LINE *pA, ROOT_LINE *pB) {
  short Ax1 = pA->X1;
  short Az1 = pA->Z1;
  short Ax2 = pA->X2;
  short Az2 = pA->Z2;
  short Bx1 = pB->X1;
  short Bz1 = pB->Z1;
  short Bx2 = pB->X2;
  short Bz2 = pB->Z2;
  long D;
  long T0;
  long T1;

  D = (Ax2 - Ax1) * (Bz2 - Bz1) - (Az2 - Az1) * (Bx2 - Bx1);
  if (D == 0) {
    return 0;
  }
  T0 = (Az1 - Bz1) * (Bx2 - Bx1) - (Ax1 - Bx1) * (Bz2 - Bz1);
  T1 = (Az1 - Bz1) * (Ax2 - Ax1) - (Ax1 - Bx1) * (Az2 - Az1);
  if (((D > 0 && T0 >= 0 && T0 <= D) || (D < 0 && D <= T0 && T0 <= 0)) &&
      ((D > 0 && T1 >= 0 && T1 <= D) || (D < 0 && D <= T1 && T1 <= 0))) {
    return 1;
  }
  return 0;
}

ulong kara_rootck2(ENEMY_WORK *pEm, short *pBlock, ROOT_ARG *pArg, long *pPos) {
  short Bx;
  ROOT_NODE Node[16];
  uchar Dist_t[16];
  uchar Dist_p[16];
  SVECTOR Dest;
  SVECTOR Out;
  ROOT_LINE A;
  ROOT_LINE B;
  ROOT_BLK *pBlk;
  ROOT_PT *pP;
  uchar *pTbl;
  long Dz;
  ulong D;
  long W;
  short T_x;
  short T_z;
  short Bz;
  short Mx;
  short Mz;
  short Nx;
  short Nz;
  uchar T_area;
  uchar P_area;
  uchar Pt;
  uchar Cur;
  uchar B_pt;
  uchar Unused;
  ROOT_NODE *pNode;
  ROOT_BLK *pB;
  ROOT_PT *pPt;
  uchar Area_no;
  uchar i;
  long D7;
  ushort Bits;
  long D6;

  D6 = 0x7fffffff;
  pNode = Node;
  Unused = 0;
  pBlk = (ROOT_BLK *)((ulong)pBlock + ((ushort *)pBlock)[1]);
  pPt = (ROOT_PT *)((ulong)pBlock + ((ushort *)pBlock)[2]);
  pTbl = (uchar *)((ulong)pBlock + ((ushort *)pBlock)[3]);
  T_area = pArg->T_area;
  P_area = pArg->P_area;
  T_x = pArg->T_x;
  T_z = pArg->T_z;
  pB = &pBlk[T_area];
  Bits = pB->Tnari;
  for (i = 0; Bits; i++, Bits >>= 1) {
    if (Bits & 1) {
      Pt = pB->Pt[i];
      D7 = pPt[Pt].X - T_x;
      Dz = pPt[Pt].Z - T_z;
      Dist_t[i] = SquareRoot0(D7 * D7 + Dz * Dz) >> 8;
    }
  }
  pB = &pBlk[P_area];
  Bits = pB->Tnari;
  for (i = 0; Bits; i++, Bits >>= 1) {
    if (Bits & 1) {
      Pt = pB->Pt[i];
      D7 = pPt[Pt].X - pPos[0];
      Dz = pPt[Pt].Z - pPos[2];
      Dist_p[i] = SquareRoot0(D7 * D7 + Dz * Dz) >> 8;
    }
  }
  pNode->Tuuka = 1 << P_area;
  pNode->Tnari = pB->Tnari;
  pNode->X = pPos[0];
  pNode->Z = pPos[2];
  pNode->Ll = 0;
  pNode->Pt = 0xff;
  pNode->Area = Area_no = P_area;
  while (Node[0].Tnari || pNode != Node) {
    Cur = Area_no;
    D7 = 0;
    if (Cur == T_area) {
      D7 = Dist_t[pNode[-1].Area] + pNode->Ll;
      if (D7 < D6) {
        pNode[1].X = T_x;
        pNode[1].Z = T_z;
        D6 = D7;
        Bx = Node[1].X;
        Bz = Node[1].Z;
        B_pt = Node[1].Pt;
        Nx = Node[2].X;
        Nz = Node[2].Z;
      }
    }
    if (!pNode->Tnari || D7) {
      pNode--;
      Area_no = pNode->Area;
    } else {
      for (Area_no = 0; !(pNode->Tnari & (1 << Area_no)); Area_no++) {
      }
      pNode->Tnari &= ~(1 << Area_no);
      if (Cur == P_area) {
        pNode[1].Ll = Dist_p[Area_no];
      } else {
        pB = &pBlk[Cur];
        i = pB->Idx[pNode[-1].Area] * pB->Mul;
        Pt = pB->Idx[Area_no];
        pNode[1].Ll = *(pTbl + pB->Ofs + i + Pt);
      }
      pNode[1].Ll += pNode->Ll;
      pB = &pBlk[Area_no];
      pNode++;
      pNode->Tuuka = pNode[-1].Tuuka | (1 << Area_no);
      pNode->Tnari = pB->Tnari & ~pNode->Tuuka;
      pNode->Pt = pB->Pt[Cur];
      pNode->X = pPt[pNode->Pt].X;
      pNode->Z = pPt[pNode->Pt].Z;
      pNode->Area = Area_no;
    }
  }
  if (D6 == 0x7fffffff) {
    return D6 << 16;
  }
  Dest.vx = Nx;
  Dest.vz = Nz;
  Root_ck_dist((VECTOR *)pPos, &Dest, pEm->At_w, &Out);
  pP = &pPt[B_pt];
  W = pP->W - pEm->At_w;
  if (W < 0) {
    W = 100;
  }
  if (pP->Dir) {
    A.X1 = Bx;
    A.Z1 = Bz + W;
    A.X2 = Bx;
    A.Z2 = Bz - W;
  } else {
    A.X1 = Bx + W;
    A.Z1 = Bz;
    A.X2 = Bx - W;
    A.Z2 = Bz;
  }
  B.X1 = pPos[0] + Out.vx;
  B.Z1 = pPos[2] + Out.vz;
  B.X2 = Dest.vx;
  B.Z2 = Dest.vz;
  if (Root_line_cross(&A, &B)) {
    B.X1 -= Out.vx * 2;
    B.Z1 -= Out.vz * 2;
    if (Root_line_cross(&A, &B)) {
      pEm->Dest_x = Nx;
      pEm->Dest_z = Nz;
      return D6 << 16 | 1;
    }
  }
  if (pP->Dir) {
    D = A.Z1 - pPos[2];
    if (D < W * 2) {
      pEm->Dest_x = Bx;
      pEm->Dest_z = pPos[2];
      return D6 << 16 | 1;
    }
  } else {
    D = A.X1 - pPos[0];
    if (D < W * 2) {
      pEm->Dest_x = pPos[0];
      pEm->Dest_z = Bz;
      return D6 << 16 | 1;
    }
  }
  Dest.vx = Bx;
  Dest.vz = Bz;
  Root_ck_dist((VECTOR *)pPos, &Dest, pEm->At_w, &Out);
  Mx = -Out.vx;
  Mz = -Out.vz;
  if (P_area == Guide_check(pPos[0] + Out.vx, pPos[2] + Out.vz, pEm->nFloor)) {
    if (P_area == Guide_check(pPos[0] - Out.vx, pPos[2] - Out.vz, pEm->nFloor)) {
      pEm->Dest_x = Bx;
      pEm->Dest_z = Bz;
      return D6 << 16 | 1;
    }
    Mx = Out.vx;
    Mz = Out.vz;
  }
  pEm->Dest_x = Bx + Mx;
  pEm->Dest_z = Bz + Mz;
  return D6 << 16 | 1;
}

void Root_ck_dist(VECTOR *pPos, SVECTOR *pDest, long Spd, SVECTOR *pOut) {
  long dz;
  long dx;
  long len;

  dx = (pDest->vx - pPos->vx) >> 1;
  dz = (pDest->vz - pPos->vz) >> 1;
  len = SquareRoot0(dz * dz + dx * dx) + 1;
  dz <<= 8;
  dx <<= 8;
  dz = Spd * (dz / len);
  dx = Spd * (dx / len);
  pOut->vx = dz >> 8;
  pOut->vz = dx >> 8;
}

void Sa_dat_set(ROOT_EM *pEm, ulong *pData) {
  ulong *p;
  ROOT_PARTS *pParts;
  ulong i;
  ulong n;
  ulong *pHead;
  ulong size;

  p = pData;
  pHead = p;
  pEm->pSa_dat = pHead;
  if (Get_le32(pHead)) {
    n = ((ulong *)pEm->pParts_tbl)[-1];
    pParts = pEm->pParts;
    i = 0;
    p += 3;
    do {
      pParts->pSa_dat_head = 0;
      if (Get_le32(pHead) & (1 << i)) {
        pParts->pSa_dat_head = (SA_HEAD *)p;
        size = Get_le32(&p[2]);
        p += size + 3;
      }
      pParts++;
      i++;
      n--;
    } while (n);
  }
}

void Sa_parts_allmv(ROOT_EM *pEm, ROOT_PARTS *pParts) {
  SVECTOR *pVert;
  short *p;
  ulong idx;
  long n;
  uchar *pIdx;
  PARTS_W *pPw;
  ulong k;
  long w;
  SA_HEAD *pMorph;
  ROOT_OBJ *pObj;
  uchar *E;
  uchar *B;
  uchar *pBase;
  long n_save;
  long m_save;
  long H;
  ulong Stride;
  ulong G;
  PARTS_W *pPw_top;
  SVECTOR *pVert_top;
  short *p_top;
  uchar *K;
  uchar *A;
  ulong F;
  uchar *C;
  ulong nFrame;
  ulong J;
  uchar b84;
  SVECTOR sv;

  k = 1;
  pObj = pParts->pObj;
  n_save = n = (ushort)pObj->nVert;
  pVert_top = pVert = pObj->pVert;
  pMorph = pParts->pSa_dat_head;
  pBase = (uchar *)pEm->pSa_dat;
  p_top = p = (short *)(pBase + Get_le32(&pMorph->Ofs));
  do {
    pVert->vx = Get_le16(p++);
    pVert->vy = Get_le16(p++);
    pVert->vz = Get_le16(p++);
    pVert++;
    n--;
  } while (n);
  nFrame = (ushort)Get_le32(&pMorph->Ent[0]);
  Stride = Get_le32(&pMorph->Size) >> 1;
  pPw_top = (PARTS_W *)pEm->pParts;
  A = B = pEm->pE8 + (Get_le32(pEm->pE8) & 0xffff) / 4 * 4;
  B += pParts->Parts_no * 4;
  C = pIdx = A + ((Get_le32(B) & 0xffff0000) >> 16);
  E = pBase + Get_le32(pBase + 4);
  F = (ushort)Get_le32(pEm->pE8 + 4);
  b84 = pParts->Parts_no;
  if (F > b84) {
    m_save = n = (ushort)Get_le32(B);
    while (n--) {
      idx = *pIdx;
      pPw = &pPw_top[idx];
      idx *= 3;
      pPw->Pos_x = (short)Get_le16(E + idx * 2);
      pPw->Pos_y = (short)Get_le16(E + idx * 2 + 2);
      pPw->Pos_z = (short)Get_le16(E + idx * 2 + 4);
      pIdx++;
    }
  }
  G = Get_le32(pBase + 8);
  do {
    w = pMorph->Ent[k].Rate;
    H = 0x1000 - w;
    if (w == 0) {
      k++;
    } else {
      p = p_top + Stride * k;
      pVert = pVert_top;
      n = n_save;
      do {
        pVert->vx += w * (short)Get_le16(p) >> 12;
        p++;
        pVert->vy += w * (short)Get_le16(p) >> 12;
        p++;
        pVert->vz += w * (short)Get_le16(p) >> 12;
        p++;
        n--;
        pVert++;
      } while (n);
      if (F < b84 + 1) {
        k++;
      } else {
        pIdx = C;
        J = Get_le32(&pMorph->Ent[k]) >> 16;
        K = E + G * J;
        n = m_save;
        idx = *pIdx;
        while (n--) {
          pPw = &pPw_top[idx];
          gte_lddp(H);
          gte_ldlvl((VECTOR *)&pPw->Pos_x);
          idx *= 3;
          gte_gpf12();
          sv.vx = Get_le16(K + idx * 2);
          sv.vy = Get_le16(K + idx * 2 + 2);
          sv.vz = Get_le16(K + idx * 2 + 4);
          gte_lddp(w);
          gte_ldsv(&sv);
          pIdx++;
          idx = *pIdx;
          gte_gpl0();
          gte_stlvl(&pPw->Pos_x);
        }
        k++;
      }
    }
  } while (--nFrame);
  DCStoreRange(pVert_top, n_save * 8);
}

void Sa_parts_vtx_morph(ROOT_EM *pEm, ROOT_PARTS *pParts) {
  SVECTOR *pVert;
  uchar *p;
  long n;
  ulong k;
  long w;
  ROOT_OBJ *pObj;
  SA_HEAD *pMorph;
  uchar *pBase;
  uchar *B;
  long n_save;
  SVECTOR *pVert_top;
  ulong nFrame;
  ulong Stride;
  long H;
  ulong G;
  ROOT_PARTS *pP;
  uchar *p_top;
  uchar *E;
  uchar *A;
  ulong F;
  uchar *C;
  uchar *D;

  pObj = pObj;
  pParts = pParts;
  n = n;
  k = k;
  w = w;
  pEm = pEm;
  k = 1;
  pObj = pParts->pObj;
  n_save = n = (ushort)pObj->nVert;
  pVert_top = pVert = pObj->pVert;
  pMorph = pParts->pSa_dat_head;
  pBase = (uchar *)pEm->pSa_dat;
  p_top = p = pBase + Get_le32(&pMorph->Ofs);
  do {
    pVert->vx = Get_le16(p);
    pVert->vy = Get_le16(p + 2);
    pVert->vz = Get_le16(p + 4);
    p += 6;
    pVert++;
    n--;
  } while (n);
  nFrame = (ushort)Get_le32(&pMorph->Ent[0]);
  Stride = Get_le32(&pMorph->Size) >> 1;
  pP = pEm->pParts;
  A = B = pEm->pE8 + (Get_le32(pEm->pE8) & 0xffff) / 4 * 4;
  B += pParts->Parts_no * 4;
  D = C = A + ((Get_le32(B) & 0xffff0000) >> 16);
  E = pBase + Get_le32(pBase + 4);
  F = (ushort)Get_le32(pEm->pE8 + 4);
  G = Get_le32(pBase + 8);
  do {
    w = pMorph->Ent[k].Rate;
    H = 0x1000 - w;
    if (w == 0) {
      k++;
    } else {
      p = p_top + Stride * k * 2;
      pVert = pVert_top;
      n = n_save;
      do {
        pVert->vx += w * (short)Get_le16(p) >> 12;
        pVert->vy += w * (short)Get_le16(p + 2) >> 12;
        pVert->vz += w * (short)Get_le16(p + 4) >> 12;
        p += 6;
        n--;
        pVert++;
      } while (n);
      k++;
    }
  } while (--nFrame);
  DCStoreRange(pVert_top, n_save * 8);
}
