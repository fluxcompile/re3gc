#include "types.h"
#include "be_flg.h"
#include "byteorder.h"
#include "em_work.h"
#include "game_work.h"
#include "pad_key.h"
#include "prim.h"
#include "libgte.h"
#include "angle.h"
#include "sub.h"
#include "misc_bgm.h"
#include "sys_flg.h"
#include "em_func.h"
#include "tera.h"
#include "pl_wep.h"
#include "joint.h"
#include "shi_tsk.h"
#include "msl_func.h"
#include "md_sub.h"
#include "os_func.h"
#include "light.h"

/* Enemy helpers: movement, direction checks, animation offsets, shadows and neck rotation. */

/* Shadow work array and the player's texture page / CLUT bytes in the player work */
#define KAGE_WORK_TOP ((KAGE_WORK *)G.Kage_work)
#define KAGE_SUB_TOP ((KAGE_SUB *)G.Kage_sub)
#define PL_TPAGE (PL->Tpage)
#define PL_CLUT (PL->Clut)

/* Multi-part shadow (nine KAGE_WORKs). */
typedef struct KAGE_SUB {
  short Off_x;           /* 0x00 */
  short Off_z;           /* 0x02 */
  short Half_x;          /* 0x04 */
  short Half_z;          /* 0x06 */
  short Pos_x;           /* 0x08 */
  short Pos_y;           /* 0x0A */
  short Pos_z;           /* 0x0C */
  uchar Use;             /* 0x0E */
  uchar padF;            /* 0x0F */
  short Dir_y;           /* 0x10 */
  uchar pad12[2];        /* 0x12 */
  long *pPos;            /* 0x14 */
  KAGE_WORK *pKw;        /* 0x18 */
} KAGE_SUB;

/* Spd_base_x/y/z: the last frame's animation offset */
#define SPD_BASE(p) ((short *)((uchar *)(p) + 0x124))

void get_null_pos(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq);
POLY_FT4 Kage_ft4;
POLY_FT4 Kage9_ft4;
POLY_FT4 *pKage9_ft4;

void Add_speedXZ(ENEMY_WORK *pEm, long muki) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  if ((pEm->Sca_info & SCAF_STAIRS) && !(pEm->Be_flg & BE_NO_GROUND)) {
    pEm->Spd_x *= 3;
    pEm->Spd_x >>= 2;
  }
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_z += Sv.vz;
}

void Add_speedXYZ(ENEMY_WORK *pEm, long muki_y, long muki_z) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki_y;
  Sv.vz = pEm->Cdir_z + muki_z;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_y += Sv.vy;
  pEm->Pos_z += Sv.vz;
}

/* Add_speedXZ that returns the step instead of moving. */
void Rot_speedXZ(ENEMY_WORK *pEm, long muki, short *pX, short *pZ) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  *pX = Sv.vx;
  *pZ = Sv.vz;
}

short Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z) {
  short Kakudo;
  long XX;
  long ZZ;

  XX = Target_x - Hontai_x;
  ZZ = Target_z - Hontai_z;
  Kakudo = ((ZZ > 0) << 11) + ANG_90;
  if (XX) {
    Kakudo = catan((ZZ * 4096) / XX);
    return (ANG_360 - (((ulong)XX >> 31) << 11) - Kakudo) & 0xfff;
  }
  return Kakudo;
}

short Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
void Null_pos_get_hokan(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq);
ulong Neck_Dir_ZY(VECTOR *pSv0, VECTOR *pSv1, SVECTOR *pRot, short Front_dir_y);
void Kage_work9_sort(void);
long Kage_y_ofs_get(long X, long Z, long Flg);

void Goto00(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  ushort Sa;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, Vec_x, Vec_z);
  if (Add_dir & 0x8000) {
    Add_dir *= -1;
    Dir = (Dir + ANG_180) & 0xfff;
  }
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_y = Dir;
  } else {
    pEm->Cdir_y -= Add_dir;
    if (Sa <= ANG_180) {
      pEm->Cdir_y += Add_dir + Add_dir;
    }
  }
}

long Goto00_ck(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  ushort Sa;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, Vec_x, Vec_z);
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    return 0;
  }
  if (Sa <= ANG_180) {
    return Add_dir;
  }
  return Add_dir * -1;
}

void Goto01(ENEMY_WORK *pEm, short Dir, short Add_dir) {
  ushort Sa;

  if (Add_dir & 0x8000) {
    Add_dir *= -1;
    Dir = (Dir + ANG_180) & 0xfff;
  }
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_y = Dir;
  } else {
    pEm->Cdir_y -= Add_dir;
    if (Sa <= ANG_180) {
      pEm->Cdir_y += Add_dir + Add_dir;
    }
  }
}

long Goto01_ck(ENEMY_WORK *pEm, short Dir, short Add_dir) {
  ushort Sa;

  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    return 0;
  }
  if (Sa <= ANG_180) {
    return Add_dir;
  }
  return Add_dir * -1;
}

long Dir_pos_ck(VECTOR *pV, VECTOR *pP, short Hed_dir, short Hani_dir) {
  ulong Rot;
  long Dir;

  Dir = Direction_ck(pV->vx, pV->vz, pP->vx, pP->vz);
  Rot = Dir - Hed_dir + Hani_dir & 0xfff;
  if (Rot < Hani_dir + Hani_dir) {
    return 0;
  }
  return 1;
}

long L_pos_ckXZ(VECTOR *pV, VECTOR *pP, ulong Ll) {
  long x;
  long z;
  ulong L;

  x = (pV->vx - pP->vx) >> 1;
  z = (pV->vz - pP->vz) >> 1;
  L = SquareRoot0(x * x + z * z) << 1;
  if (L < Ll) {
    return 1;
  }
  return 0;
}

uchar Cdir_ck(ENEMY_WORK *pEm, ENEMY_WORK *pT) {
  if (((pT->Cdir_y - pEm->Cdir_y) + ANG_90 & 0xfff) < ANG_180) {
    return 1;
  }
  return 0;
}

/* Cdir_ck2 from a position. */
long Behind_ck(long x, long z, ENEMY_WORK *pT) {
  ushort Sa;
  short Dir;

  Dir = Direction_ck(x, z, pT->Pos_x, pT->Pos_z);
  Sa = pT->Cdir_y - Dir + ANG_90 & 0xfff;
  if (Sa < ANG_180) {
    return 1;
  }
  return 0;
}

uchar Cdir_ck2(ENEMY_WORK *pEm, ENEMY_WORK *pT) {
  long Dir;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pT->Pos_x, pT->Pos_z);
  if ((pT->Cdir_y - Dir + ANG_90 & 0xfff) < ANG_180) {
    return 1;
  }
  return 0;
}

/* Cdir_ck on two directions. */
uchar Cdir_ck_dir(short Dir0, short Dir1) {
  if (((Dir1 - Dir0) + ANG_90 & 0xfff) < ANG_180) {
    return 1;
  }
  return 0;
}

ulong Gacha_ch(void) {
  if (G.Key_trg & (KEY_FORWARD | KEY_TURN_RIGHT | KEY_BACK | KEY_TURN_LEFT | KEY_FIRE | KEY_AIM | KEY_RUN | KEY_AIM_OBJ | KEY_NEXT_TARGET)) {
    return 1;
  }
  return 0;
}

void Set_base_pos(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  ENEMY_WORK *pE;
  MATRIX Tm;
  SVECTOR Sv;

  pE = G.pEm;
  get_null_pos(&Sv, R_flg, Kan, Seq);
  Tm = IDMATRIX;
  RotMatrixY(pE->Cdir_y, &Tm);
  ApplyMatrixSV(&Tm, &Sv, &Sv);
  pE->Base_pos_x = pE->Pos_x - Sv.vx;
  pE->Base_pos_y = pE->Pos_y - Sv.vy;
  pE->Base_pos_z = pE->Pos_z - Sv.vz;
  pEm->Base_pos_x = pE->Base_pos_x;
  pEm->Base_pos_y = pE->Base_pos_y;
  pEm->Base_pos_z = pE->Base_pos_z;
}

void Null_pos_set(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  MATRIX Tm;
  SVECTOR Sv;

  get_null_pos(&Sv, R_flg, Kan, Seq);
  Tm = IDMATRIX;
  RotMatrixY(pEm->Cdir_y, &Tm);
  ApplyMatrixSV(&Tm, &Sv, &Sv);
  pEm->Pos_x = pEm->Base_pos_x + Sv.vx;
  pEm->Pos_y = pEm->Base_pos_y + Sv.vy;
  pEm->Pos_z = pEm->Base_pos_z + Sv.vz;
}

void get_null_pos(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq) {
  ushort *pSeq_ptr;
  ulong *pData_ptr;
  ulong no;
  ulong f_num;
  ulong Base;
  ENEMY_WORK *pEm;
  ulong pK;

  pEm = G.pEm;
  pSeq_ptr = (ushort *)(Seq + pEm->Move_no * 2 * 4);
  f_num = Get_le16(pSeq_ptr);
  Base = (ushort)Get_le32((void *)(Seq + (pEm->Move_no * 2 + 1) * 4));
  pSeq_ptr++;
  if (R_flg) {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + pEm->Move_cnt;
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  }
  pK = Kan;
  pData_ptr = (ulong *)(pK + (Get_le32((void *)pK) >> 16));
  no = Get_le32((void *)(pK + 4)) >> 18;
  if (Get_le16(pSeq_ptr) & 0x100) {
    do {
      pSeq_ptr++;
    } while (Get_le16(pSeq_ptr) & 0x100);
  }
  pData_ptr = (ulong *)((uchar *)pData_ptr + no * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
  pSv->vx = (ushort)Get_le32(pData_ptr);
  pSv->vy = Get_le32(pData_ptr) >> 16;
  pSv->vz = (ushort)Get_le32(pData_ptr + 1);
}

void Null_pos_set_hokan(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  MATRIX Tm;
  SVECTOR Sv;

  Null_pos_get_hokan(&Sv, R_flg, Kan, Seq);
  Tm = IDMATRIX;
  RotMatrixY(pEm->Cdir_y, &Tm);
  ApplyMatrixSV(&Tm, &Sv, &Sv);
  pEm->Pos_x = pEm->Base_pos_x + Sv.vx;
  pEm->Pos_y = pEm->Base_pos_y + Sv.vy;
  pEm->Pos_z = pEm->Base_pos_z + Sv.vz;
}

void Null_pos_get_hokan(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq) {
  ushort *pSeq_ptr;
  ulong *pData_ptr;
  ulong Size;
  ulong f_num;
  ulong Base;
  ushort Rate;
  ENEMY_WORK *pEm;

  pEm = G.pEm;
  pSeq_ptr = (ushort *)(Seq + pEm->Move_no * 2 * 4);
  f_num = Get_le16(pSeq_ptr);
  Base = (ushort)Get_le32((void *)(Seq + (pEm->Move_no * 2 + 1) * 4));
  pSeq_ptr++;
  if (R_flg) {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + pEm->Move_cnt;
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  }
  if (Get_le16(pSeq_ptr) & 0x100) {
    PARTS_W *pP;

    Rate = Get_le16(pSeq_ptr) & 0xff;
    if (R_flg) {
      if (!(Get_le16(pSeq_ptr + 1) & 0x100)) {
        J_hokan_set(Kan, Seq, pSeq_ptr + 1, R_flg);
      }
      Rate = 0x100 - Rate;
    } else {
      if (!(Get_le16(pSeq_ptr - 1) & 0x100)) {
        J_hokan_set(Kan, Seq, pSeq_ptr - 1, R_flg);
      }
    }
    pP = pEm->pSin_parts_ptr;
    pSv->vx = pP->Hokan_x + ((pP->Hokan_add_x * Rate) >> 8);
    pSv->vy = 0;
    pSv->vz = pP->Hokan_z + ((pP->Hokan_add_z * Rate) >> 8);
  } else {
    pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
    Size = Get_le32((void *)(Kan + 4)) >> 16;
    pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
    pSv->vx = (ushort)Get_le32(pData_ptr);
    pSv->vy = 0;
    pSv->vz = (ushort)Get_le32(pData_ptr + 1);
  }
}

void Spd_get(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  uchar *pS;
  ushort *pSeq_ptr;
  ulong *pData_ptr;
  ulong f_num;
  ulong Size;
  short Base;
  short Spd_x;
  short Spd_y;
  short Spd_z;

  pS = (uchar *)Seq;
  pSeq_ptr = (ushort *)(pS + pEm->Move_no * 2 * 4);
  Base = (ushort)Get_le32(pS + (pEm->Move_no * 2 + 1) * 4);
  f_num = Get_le16(pSeq_ptr);
  pSeq_ptr++;
  if (R_flg & 1) {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + pEm->Move_cnt;
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  }
  pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
  Size = Get_le32((void *)(Kan + 4)) >> 16;
  pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
  Spd_x = (ushort)Get_le32(pData_ptr);
  Spd_y = Get_le32(pData_ptr) >> 16;
  Spd_z = (ushort)Get_le32(pData_ptr + 1);
  if (!pEm->Move_cnt && !(R_flg & 0x80000000)) {
    *(ulong *)SPD_BASE(pEm) = 0;
    SPD_BASE(pEm)[2] = 0;
    if (R_flg & 1) {
      SPD_BASE(pEm)[0] = Spd_x;
      SPD_BASE(pEm)[1] = Spd_y;
      SPD_BASE(pEm)[2] = Spd_z;
      pSeq_ptr = (ushort *)(pS + pEm->Move_no * 2 * 4);
      pSeq_ptr++;
      pSeq_ptr = (ushort *)(Seq + Get_le16(pSeq_ptr));
      pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
      pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
      SPD_BASE(pEm)[0] += (short)(ushort)Get_le32(pData_ptr);
      SPD_BASE(pEm)[1] += (short)(Get_le32(pData_ptr) >> 16);
      SPD_BASE(pEm)[2] += (short)(ushort)Get_le32(pData_ptr + 1);
    }
  }
  pEm->Spd_x = Spd_x;
  pEm->Spd_y = Spd_y;
  pEm->Spd_z = Spd_z;
  if (!(R_flg & 0x80000000)) {
    pEm->Spd_x -= SPD_BASE(pEm)[0];
    pEm->Spd_y -= SPD_BASE(pEm)[1];
    pEm->Spd_z -= SPD_BASE(pEm)[2];
    *(ulong *)SPD_BASE(pEm) = Swap_half32(Spd_x | Spd_y << 16);
    SPD_BASE(pEm)[2] = Spd_z;
  }
}

void Spd_get_hokan(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  ushort *pSeq_ptr;
  PARTS_W *pP;
  ulong *pData_ptr;
  ushort Rate;
  short Spd_x;
  short Spd_y;
  short Spd_z;
  uchar *pS;
  ulong Size;
  short Base;
  ulong f_num;

  pS = (uchar *)Seq;
  pSeq_ptr = (ushort *)(pS + pEm->Move_no * 2 * 4);
  Base = (ushort)Get_le32(pS + (pEm->Move_no * 2 + 1) * 4);
  f_num = Get_le16(pSeq_ptr);
  pSeq_ptr++;
  if (R_flg) {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ushort *)(ushort)Get_le16(pSeq_ptr) + pEm->Move_cnt;
    pSeq_ptr = (ushort *)(Seq + (ulong)pSeq_ptr);
  }
  if (Get_le16(pSeq_ptr) & 0x100) {
    Rate = Get_le16(pSeq_ptr) & 0xff;
    if (R_flg) {
      if (!(Get_le16(pSeq_ptr + 1) & 0x100)) {
        J_hokan_set(Kan, Seq, pSeq_ptr + 1, R_flg);
      }
      Rate = 0x100 - Rate;
    } else {
      if (!(Get_le16(pSeq_ptr - 1) & 0x100)) {
        J_hokan_set(Kan, Seq, pSeq_ptr - 1, R_flg);
      }
    }
    pP = pEm->pSin_parts_ptr;
    Spd_x = pP->Hokan_x + ((pP->Hokan_add_x * Rate) >> 8);
    Spd_y = pP->Hokan_y + ((pP->Hokan_add_y * Rate) >> 8);
    Spd_z = pP->Hokan_z + ((pP->Hokan_add_z * Rate) >> 8);
  } else {
    pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
    Size = Get_le32((void *)(Kan + 4)) >> 16;
    pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
    Spd_x = (ushort)Get_le32(pData_ptr);
    Spd_y = Get_le32(pData_ptr) >> 16;
    Spd_z = (ushort)Get_le32(pData_ptr + 1);
  }
  if (!pEm->Move_cnt) {
    if (R_flg) {
      SPD_BASE(pEm)[0] = Spd_x;
      SPD_BASE(pEm)[1] = Spd_y;
      SPD_BASE(pEm)[2] = Spd_z;
      pSeq_ptr = (ushort *)(pS + pEm->Move_no * 2 * 4);
      pSeq_ptr++;
      pSeq_ptr = (ushort *)(Seq + Get_le16(pSeq_ptr));
      pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
      pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Base + (Get_le16(pSeq_ptr) & 0xff)) * 4);
      SPD_BASE(pEm)[0] += (short)(ushort)Get_le32(pData_ptr);
      SPD_BASE(pEm)[1] += (short)(Get_le32(pData_ptr) >> 16);
      SPD_BASE(pEm)[2] += (short)(ushort)Get_le32(pData_ptr + 1);
    } else {
      *(ulong *)SPD_BASE(pEm) = 0;
      SPD_BASE(pEm)[2] = 0;
    }
  }
  pEm->Spd_x = Spd_x - SPD_BASE(pEm)[0];
  pEm->Spd_y = Spd_y - SPD_BASE(pEm)[1];
  pEm->Spd_z = Spd_z - SPD_BASE(pEm)[2];
  *(ulong *)SPD_BASE(pEm) = Swap_half32(Spd_x | Spd_y << 16);
  SPD_BASE(pEm)[2] = Spd_z;
}

void Em_seq_sound(ENEMY_WORK *pEm) {
  ushort Seq;
  ushort No;

  Seq = Get_le16(pEm->pNow_seq);
  if (Seq & 0xf000) {
    No = Seq >> 12;
    Snd_se_enem(No - 1, pEm);
  }
}

void Foot_set_pl(ENEMY_WORK *pEm, ulong Mode, ulong Foot_no) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  MATRIX M;
  long x;
  long z;

  if (pEm->Status_flg & ACT_SCE_MOVED) {
    return;
  }
  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  if (pEm->Be_flg & (BE_SWAY_RETURN | BE_SWAY)) {
    Sv.vy = 0;
    Sv.vx = pEm->Sway_x;
    Sv.vz = pEm->Sway_z;
    RotMatrix(&Sv, &M);
    MulMatrix2(&M, (MATRIX *)pEm->M);
  }
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &M);
  CompM(&M, (MATRIX *)pP_ptr[8].M, &M);
  pP_ptr += Foot_no * 3 + 11;
  CompM(&M, (MATRIX *)pP_ptr[-2].M, &M);
  CompM(&M, (MATRIX *)pP_ptr[-1].M, &M);
  CompM(&M, (MATRIX *)pP_ptr->M, &M);
  if (!Mode) {
    pEm->Pos_x -= M.t[0] - pP_ptr->Workm.t[0];
    pEm->Pos_z -= M.t[2] - pP_ptr->Workm.t[2];
  } else {
    x = M.t[0] - pP_ptr->Workm.t[0];
    z = M.t[2] - pP_ptr->Workm.t[2];
    pEm->Spd_x = SquareRoot0(x * x + z * z);
  }
}

void Kage_work_init(void) {
  ulong Tpage;
  ulong Clut;
  KAGE_WORK *pK;
  ulong i;

  pK = KAGE_WORK_TOP;
  i = 50;
  Tpage = PL_TPAGE;
  Clut = PL_CLUT;
  do {
    pK->Use = 0;
    pK->Prim[0].Code = Swap32(0x80808080);
    ((POLY_FT4 *)&pK->Prim[0])->tpage = GetTPage(1, 2, 576, 256);
    ((POLY_FT4 *)&pK->Prim[0])->clut = GetClut(0, 483);
    ((POLY_FT4 *)&pK->Prim[0])->u0 = 98;
    ((POLY_FT4 *)&pK->Prim[0])->v0 = 225;
    ((POLY_FT4 *)&pK->Prim[0])->u1 = 126;
    ((POLY_FT4 *)&pK->Prim[0])->v1 = 225;
    ((POLY_FT4 *)&pK->Prim[0])->u2 = 98;
    ((POLY_FT4 *)&pK->Prim[0])->v2 = 255;
    ((POLY_FT4 *)&pK->Prim[0])->u3 = 126;
    ((POLY_FT4 *)&pK->Prim[0])->v3 = 255;
    Mem_copy(&pK->Prim[1], &pK->Prim[0], sizeof(POLY_FT4));
    pK++;
  } while (--i != 0);
}

void Kage_work9_init(void) {
  uchar *pK;
  ulong i;

  pK = G.Kage_sub[0];
  i = 5;
  do {
    pK[0xe] = 0;
    pK += 0x1c;
  } while (--i != 0);
}

void Kage_work_set(ulong **pK, ulong Off, ulong Half, ulong Color, long *pPos) {
  KAGE_WORK *pKw;
  ulong i;

  i = 50;
  pKw = KAGE_WORK_TOP;
  do {
    if (!pKw->Use) {
      break;
    }
    pKw++;
  } while (--i != 0);
  if (i == 0) {
    *pK = 0;
    return;
  }
  *pK = (ulong *)pKw;
  pKw->Use = 5;
  pKw->pPos = (VECTOR *)pPos;
  if (Color) {
    pKw->Prim[0].Code &= Swap32(0xFF000000);
    pKw->Prim[0].Code |= Swap32(Color);
    pKw->Prim[1].Code &= Swap32(0xFF000000);
    pKw->Prim[1].Code |= Swap32(Color);
  } else {
    pKw->Prim[0].Code &= Swap32(0xFF000000);
    pKw->Prim[0].Code |= Swap32(0x808080);
    pKw->Prim[1].Code &= Swap32(0xFF000000);
    pKw->Prim[1].Code |= Swap32(0x808080);
  }
  *(ulong *)&pKw->Off_x = Swap_half32(Off);
  *(ulong *)&pKw->Half_x = Swap_half32(Half);
}

void Kage_work_set9(ulong **pK, ulong Off, ulong Half, ulong Color, long *pPos) {
  KAGE_SUB *pS;
  KAGE_WORK *pKw;
  POLY_FT4 *pP;
  ulong i;

  i = 5;
  pS = KAGE_SUB_TOP;
  do {
    if (!pS->Use) {
      break;
    }
    pS++;
  } while (--i != 0);
  if (i == 0) {
    return;
  }
  pS->Use = 7;
  i = 41;
  pKw = KAGE_WORK_TOP;
  do {
    if (!pKw->Use) {
      break;
    }
    pKw++;
  } while (--i != 0);
  if (i == 0) {
    pS->Use = 0;
    *pK = 0;
    return;
  }
  *pK = (ulong *)pS;
  pS->pKw = pKw;
  *(ulong *)&pS->Off_x = Swap_half32(Off);
  *(ulong *)&pS->Half_x = Swap_half32(Half);
  pS->pPos = pPos;
  i = 9;
  do {
    pKw->Use = 2;
    if (Color) {
      pKw->Prim[0].Code &= Swap32(0xFF000000);
      pKw->Prim[0].Code |= Swap32(Color);
      pKw->Prim[1].Code &= Swap32(0xFF000000);
      pKw->Prim[1].Code |= Swap32(Color);
    }
    i--;
    pKw++;
  } while (i != 0);
  pKw -= 9;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 98;
  pP->v0 = 225;
  pP->u1 = 107;
  pP->v1 = 225;
  pP->u2 = 98;
  pP->v2 = 235;
  pP->u3 = 107;
  pP->v3 = 235;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 98;
  pP->v0 = 225;
  pP->u1 = 107;
  pP->v1 = 225;
  pP->u2 = 98;
  pP->v2 = 235;
  pP->u3 = 107;
  pP->v3 = 235;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 107;
  pP->v0 = 225;
  pP->u1 = 116;
  pP->v1 = 225;
  pP->u2 = 107;
  pP->v2 = 235;
  pP->u3 = 116;
  pP->v3 = 235;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 107;
  pP->v0 = 225;
  pP->u1 = 116;
  pP->v1 = 225;
  pP->u2 = 107;
  pP->v2 = 235;
  pP->u3 = 116;
  pP->v3 = 235;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 116;
  pP->v0 = 225;
  pP->u1 = 126;
  pP->v1 = 225;
  pP->u2 = 116;
  pP->v2 = 235;
  pP->u3 = 126;
  pP->v3 = 235;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 116;
  pP->v0 = 225;
  pP->u1 = 126;
  pP->v1 = 225;
  pP->u2 = 116;
  pP->v2 = 235;
  pP->u3 = 126;
  pP->v3 = 235;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 98;
  pP->v0 = 235;
  pP->u1 = 107;
  pP->v1 = 235;
  pP->u2 = 98;
  pP->v2 = 245;
  pP->u3 = 107;
  pP->v3 = 245;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 98;
  pP->v0 = 235;
  pP->u1 = 107;
  pP->v1 = 235;
  pP->u2 = 98;
  pP->v2 = 245;
  pP->u3 = 107;
  pP->v3 = 245;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 107;
  pP->v0 = 235;
  pP->u1 = 116;
  pP->v1 = 235;
  pP->u2 = 107;
  pP->v2 = 245;
  pP->u3 = 116;
  pP->v3 = 245;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 107;
  pP->v0 = 235;
  pP->u1 = 116;
  pP->v1 = 235;
  pP->u2 = 107;
  pP->v2 = 245;
  pP->u3 = 116;
  pP->v3 = 245;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 116;
  pP->v0 = 235;
  pP->u1 = 126;
  pP->v1 = 235;
  pP->u2 = 116;
  pP->v2 = 245;
  pP->u3 = 126;
  pP->v3 = 245;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 116;
  pP->v0 = 235;
  pP->u1 = 126;
  pP->v1 = 235;
  pP->u2 = 116;
  pP->v2 = 245;
  pP->u3 = 126;
  pP->v3 = 245;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 98;
  pP->v0 = 245;
  pP->u1 = 107;
  pP->v1 = 245;
  pP->u2 = 98;
  pP->v2 = 255;
  pP->u3 = 107;
  pP->v3 = 255;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 98;
  pP->v0 = 245;
  pP->u1 = 107;
  pP->v1 = 245;
  pP->u2 = 98;
  pP->v2 = 255;
  pP->u3 = 107;
  pP->v3 = 255;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 107;
  pP->v0 = 245;
  pP->u1 = 116;
  pP->v1 = 245;
  pP->u2 = 107;
  pP->v2 = 255;
  pP->u3 = 116;
  pP->v3 = 255;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 107;
  pP->v0 = 245;
  pP->u1 = 116;
  pP->v1 = 245;
  pP->u2 = 107;
  pP->v2 = 255;
  pP->u3 = 116;
  pP->v3 = 255;
  pKw++;
  pP = (POLY_FT4 *)&pKw->Prim[0];
  pP->u0 = 116;
  pP->v0 = 245;
  pP->u1 = 126;
  pP->v1 = 245;
  pP->u2 = 116;
  pP->v2 = 255;
  pP->u3 = 126;
  pP->v3 = 255;
  pP = (POLY_FT4 *)&pKw->Prim[1];
  pP->u0 = 116;
  pP->v0 = 245;
  pP->u1 = 126;
  pP->v1 = 245;
  pP->u2 = 116;
  pP->v2 = 255;
  pP->u3 = 126;
  pP->v3 = 255;
}

void MulKage(KAGE_WORK *pKw, short Ground, short Dir_y, ulong Flg) {
  MATRIX Tm;
  SVECTOR P0;
  SVECTOR P1;

  if (pKw && pKw->Use) {
    *(ulong *)&Tm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&Tm.m[0][2] = 0;
    *(ulong *)&Tm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&Tm.m[2][0] = 0;
    *(ulong *)&Tm.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(Dir_y, &Tm);
    *(ulong *)&P0.vx = Swap_half32(pKw->Off_x);
    P0.vz = pKw->Off_z;
    ApplyMatrixSV(&Tm, &P0, &P1);
    pKw->Dir_y = Dir_y;
    pKw->Pos_x = P1.vx + pKw->pPos->vx;
    pKw->Pos_y = Ground;
    pKw->Pos_z = P1.vz + pKw->pPos->vz;
    pKw->Use |= 4;
    if (Flg && !(pKw->Use & 0x80)) {
      pKw->Use &= ~4;
    }
  }
}

void Kage_work_sort(void) {
  KAGE_WORK *p;
  MATRIX M;
  MATRIX M2;
  VECTOR V2;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  SVECTOR Sv3;
  void *pZone;
  long z0;
  long z1;
  long z2;
  long z3;
  long Dmy;
  POLY_FT4 *pP;
  void *pCut;
  ulong i;
  short x;
  long z;
  long Zmin;
  long Ofs;
  short *p0;
  short *p1;
  short *p2;
  short *p3;

  i = 50;
  p = KAGE_WORK_TOP;
  pCut = G.Cccut;
  do {
    if (!(p->Use & 4)) {
      p++;
      continue;
    }
    if (p->Use & 8) {
      p++;
      continue;
    }
    pZone = Light_zone_get((long *)p->pPos);
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(p->Dir_y, &M);
    M.t[0] = p->Pos_x;
    M.t[1] = p->Pos_y;
    M.t[2] = p->Pos_z;
    CompM(&GsWSMATRIX, &M, &M2);
    SetRotMatrix(&M2);
    SetTransMatrix(&M2);
    x = p->Half_x;
    *(ulong *)&Sv0.vx = Swap_half32(~x - 1);
    Sv0.vz = p->Half_z;
    *(ulong *)&Sv1.vx = Swap_half32(x);
    Sv1.vz = p->Half_z;
    *(ulong *)&Sv2.vx = Swap_half32(~x - 1);
    Sv2.vz = ~p->Half_z - 1;
    *(ulong *)&Sv3.vx = Swap_half32(x);
    Sv3.vz = Sv2.vz;
    V2 = *(VECTOR *)M.t;
    pP = (POLY_FT4 *)&p->Prim[0];
    if (Hit_ck_point4(&V2, pCut)) {
      p0 = &pP->x0;
      p1 = &pP->x1;
      p2 = &pP->x2;
      p3 = &pP->x3;
      RotTransPers4(&Sv0, &Sv1, &Sv2, &Sv3, (long *)p0, (long *)p1, (long *)p2, (long *)p3, &Dmy, &Dmy);
      gte_stsz4(&z0, &z1, &z2, &z3);
      z = z0;
      if (z < z1) {
        z = z1;
      }
      if (z < z2) {
        z = z2;
      }
      if (z < z3) {
        z = z3;
      }
      Zmin = z0;
      if (Zmin > z1) {
        Zmin = z1;
      }
      if (Zmin > z2) {
        Zmin = z2;
      }
      if (Zmin > z3) {
        Zmin = z3;
      }
      memcpy(&Kage_ft4, pP, sizeof(POLY_FT4));
      *(ulong *)&Kage_ft4.x0 = Swap_half32(*(ulong *)&Kage_ft4.x0);
      *(ulong *)&Kage_ft4.x1 = Swap_half32(*(ulong *)&Kage_ft4.x1);
      *(ulong *)&Kage_ft4.x2 = Swap_half32(*(ulong *)&Kage_ft4.x2);
      *(ulong *)&Kage_ft4.x3 = Swap_half32(*(ulong *)&Kage_ft4.x3);
      DCStoreRange(&Kage_ft4, sizeof(POLY_FT4));
      Kage_ft4.code = 2;
      z >>= 5;
      Zmin >>= 5;
      z += (long)Light_zone_no << 10;
      Zmin += (long)Light_zone_no << 10;
      Ofs = Kage_y_ofs_get(z, Zmin, 0);
      if (Ofs == 0) {
        z = z / 0.98;
      } else if (Ofs == 99999) {
        z = 0xFFF;
      } else {
        z = (z + Ofs) / 0.98;
      }
      if (G.System_flg & SYS_DIE_DEMO) {
        z = 0xFFF;
      }
      Tera_ft4_z_set(&Kage_ft4, Tera_tpage_tex_no(Kage_ft4.tpage),
                     ((ushort)z & 0xFC00) >> 10, (ulong)(z & 0x3FF), Kage_ft4.clut, 3);
    }
    p++;
  } while (--i != 0);
}

void Kage_work9_sort(void) {
  KAGE_SUB *pS;
  MATRIX M;
  MATRIX M2;
  VECTOR V2;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  SVECTOR Sv3;
  long Dmy;
  void *pZone;
  void *pCut;
  long z0;
  long z1;
  long z2;
  long z3;
  long Room;
  long X1;
  long X2;
  long A0;
  long A3;
  long z;
  long B0;
  short x;
  long Z1;
  long Z2;
  long B3;
  ulong j;
  KAGE_WORK *pKw;
  long Ofs;
  ulong i;

  i = 5;
  pS = KAGE_SUB_TOP;
  pCut = G.Cccut;
  do {
    if (!(pS->Use & 4)) {
      pS++;
      continue;
    }
    pZone = Light_zone_get(pS->pPos);
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(pS->Dir_y, &M);
    M.t[0] = pS->Pos_x;
    M.t[1] = pS->Pos_y;
    M.t[2] = pS->Pos_z;
    CompM(&GsWSMATRIX, &M, &M2);
    SetRotMatrix(&M2);
    SetTransMatrix(&M2);
    x = pS->Half_x;
    *(ulong *)&Sv0.vx = Swap_half32((ushort)~x - 1);
    Sv0.vz = pS->Half_z;
    *(ulong *)&Sv1.vx = Swap_half32(x);
    Sv1.vz = pS->Half_z;
    *(ulong *)&Sv2.vx = Swap_half32((ushort)~x - 1);
    Sv2.vz = ~pS->Half_z - 1;
    *(ulong *)&Sv3.vx = Swap_half32(x);
    Sv3.vz = Sv2.vz;
    A0 = Sv0.vx;
    B0 = Sv0.vz;
    A3 = Sv3.vx;
    B3 = Sv3.vz;
    X1 = A0 + (A3 - A0) / 3;
    Z1 = B0 + (B3 - B0) / 3;
    X2 = A0 + (A3 - A0) / 3 * 2;
    Z2 = B0 + (B3 - B0) / 3 * 2;
    V2 = *(VECTOR *)M.t;
    pKw = pS->pKw;
    if (Hit_ck_point4(&V2, G.Cccut)) {
      j = 9;
      do {
        switch (j - 1) {
        case 0:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 1:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 2:
          Sv0.vx = A0;
          Sv0.vz = Z2;
          Sv1.vx = X1;
          Sv1.vz = Z2;
          Sv3.vx = X1;
          Sv3.vz = B3;
          Sv2.vx = A0;
          Sv2.vz = B3;
          break;
        case 3:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 4:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 5:
          Sv0.vx = A0;
          Sv0.vz = Z1;
          Sv1.vx = X1;
          Sv1.vz = Z1;
          Sv3.vx = X1;
          Sv3.vz = Z2;
          Sv2.vx = A0;
          Sv2.vz = Z2;
          break;
        case 6:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 7:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 8:
          Sv0.vx = A0;
          Sv0.vz = B0;
          Sv1.vx = X1;
          Sv1.vz = B0;
          Sv3.vx = X1;
          Sv3.vz = Z1;
          Sv2.vx = A0;
          Sv2.vz = Z1;
          break;
        }
        pKage9_ft4 = (POLY_FT4 *)&pKw->Prim[0];
        z = RotTransPers4(&Sv0, &Sv1, &Sv2, &Sv3, (long *)&pKage9_ft4->x0, (long *)&pKage9_ft4->x1,
                          (long *)&pKage9_ft4->x2, (long *)&pKage9_ft4->x3, &Dmy, &Dmy);
        if (NormalClip(*(long *)&pKage9_ft4->x0, *(long *)&pKage9_ft4->x1, *(long *)&pKage9_ft4->x2) >= 0) {
          gte_stsz4(&z0, &z1, &z2, &z3);
          z = z0;
          if (z < z1) {
            z = z1;
          }
          if (z < z2) {
            z = z2;
          }
          if (z < z3) {
            z = z3;
          }
          memcpy(&Kage9_ft4, pKage9_ft4, sizeof(POLY_FT4));
          *(ulong *)&Kage9_ft4.x0 = Swap_half32(*(ulong *)&Kage9_ft4.x0);
          *(ulong *)&Kage9_ft4.x1 = Swap_half32(*(ulong *)&Kage9_ft4.x1);
          *(ulong *)&Kage9_ft4.x2 = Swap_half32(*(ulong *)&Kage9_ft4.x2);
          *(ulong *)&Kage9_ft4.x3 = Swap_half32(*(ulong *)&Kage9_ft4.x3);
          DCStoreRange(&Kage9_ft4, sizeof(POLY_FT4));
          Kage9_ft4.code = 2;
          z >>= 5;
          z += (long)Light_zone_no << 10;
          Ofs = Kage_y_ofs_get(z, z, 1);
          if (Ofs == 0) {
            z = z / 0.98;
          } else if (Ofs == 99999) {
            z = 0xFFF;
          } else {
            z = (z + Ofs) / 0.98;
          }
          if (G.System_flg & SYS_DIE_DEMO) {
            z = 0xFFF;
          }
          Room = Room_id_get(1);
          if (Room == 0xA0203) {
            if (SquareRoot0((12441 - pS->pPos[0]) * (12441 - pS->pPos[0]) +
                            (1110 - pS->pPos[2]) * (1110 - pS->pPos[2])) < 100) {
              z |= 0x400;
            }
          }
          Tera_ft4_z_set(&Kage9_ft4, Tera_tpage_tex_no(Kage9_ft4.tpage),
                         (ulong)(z & 0xFC00) >> 10, (ulong)(z & 0x3FF), Kage9_ft4.clut, 3);
          pKw++;
        }
      } while (--j != 0);
    }
    pS++;
  } while (--i != 0);
}

void Kage_work_color_set(ulong pK, ulong Color) {
  KAGE_WORK *pKw;

  pKw = (KAGE_WORK *)pK;
  if (Color == Swap32(0x80BFBF10)) {
    Color = Swap32(0x80808010);
  }
  pKw->Prim[0].Code &= Swap32(0xFF000000);
  pKw->Prim[0].Code |= Swap32(Color);
  pKw->Prim[1].Code &= Swap32(0xFF000000);
  pKw->Prim[1].Code |= Swap32(Color);
}

void Kage_work9_color_set(ulong pK, ulong Color) {
  KAGE_SUB *pS;
  KAGE_WORK *pKw;
  uchar i;

  i = 0;
  pS = (KAGE_SUB *)pK;
  pKw = pS->pKw;
  if (Color == Swap32(0x80BFBF10)) {
    Color = Swap32(0x80808010);
  }
  i = 9;
  do {
    pKw->Prim[0].Code &= Swap32(0xFF000000);
    pKw->Prim[0].Code |= Swap32(Color);
    pKw->Prim[1].Code &= Swap32(0xFF000000);
    pKw->Prim[1].Code |= Swap32(Color);
    i--;
    pKw++;
  } while (i != 0);
}

void Rot_neck(ENEMY_WORK *pPm, short Cdir_y) {
  PARTS_W *pP_ptr;
  PARTS_W *pEm_p_ptr;
  SVECTOR Rot;
  short Add_dir;
  short Hani;
  short Sa;
  short Sin_y;
  short *pNow_rot;
  ENEMY_WORK *pEm;
  VECTOR V_point;

  Rot.vx = Rot.vy = Rot.vz = 0;
  if (!(pPm->Neck_flg & NECK_OFF)) {
    pEm = pPm->pEnemy_neck;
    pP_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
    pEm_p_ptr = &pEm->pSin_parts_ptr[pEm->Neck_no];
    Sin_y = pPm->pSin_parts_ptr->Cdir_y;
    if (!pEm_p_ptr) {
      V_point.vx = V_point.vy = V_point.vz = 0;
    } else {
      V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
    }
    if (pPm->Neck_flg & NECK_LOOK_POINT) {
      V_point.vy = pPm->Neck_point_y;
      V_point.vx = pPm->Neck_point_x;
      V_point.vz = pPm->Neck_point_z;
      if ((ushort)V_point.vy == 0x8000) {
        pEm_p_ptr = &G.pEnemy[V_point.vx]->pSin_parts_ptr[G.pEnemy[V_point.vx]->Neck_no];
        if (V_point.vx == 21) {
          pEm_p_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
        }
        if (pEm_p_ptr) {
          V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
        } else {
          V_point.vx = V_point.vy = V_point.vz = 0;
        }
      }
    }
    Neck_Dir_ZY((VECTOR *)pP_ptr->Workm.t, &V_point, &Rot, Cdir_y + Sin_y);
    if (pPm->Neck_flg & NECK_SET_DIR) {
      Rot.vx = 0;
      Rot.vy = pPm->Neck_point_y + Cdir_y + Sin_y;
      Rot.vz = pPm->Neck_point_z;
    }
    if (pPm->Neck_flg & NECK_SHAKE) {
      if (pPm->Neck_point_z == 0) {
        pPm->Neck_point_z = 1;
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_y - 128 + Cdir_y + Sin_y;
      }
      Rot.vy = pPm->Neck_point_y;
    }
    if (pPm->Neck_flg & NECK_NO_YAW) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
    }
    if (pPm->Neck_flg & NECK_NO_PITCH) {
      Rot.vz = pP_ptr->Cdir_z;
    }
    if (pPm == pEm && !(pPm->Neck_flg & NECK_SCE)) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
      Rot.vz = 0;
      Rot.vz = pP_ptr->Cdir_z;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_y;
    Hani = NECK_FP(pP_ptr)->L_rot_y;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_y;
    }
    if (((Rot.vy - Cdir_y - Sin_y + Hani) & 0xfff) > Hani * 2) {
      if ((Rot.vy - Cdir_y - Sin_y) & 0x800) {
        Rot.vy = Cdir_y + Sin_y - Hani;
      } else {
        Rot.vy = Hani + (Cdir_y + Sin_y);
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_y;
    Sa = (Add_dir + (Rot.vy - (*pNow_rot + (Cdir_y + pP_ptr->Cdir_y + Sin_y)))) & 0xfff;
    *pNow_rot -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vy - (Cdir_y + pP_ptr->Cdir_y + Sin_y);
      if (pPm->Neck_flg & NECK_SHAKE) {
        if (--pPm->Neck_point_x == 0) {
          pPm->Neck_flg = NECK_FORWARD;
        }
        pPm->Neck_point_y = Sin_y + ((pPm->Neck_point_y - 128 - Cdir_y - Sin_y) * -1 + Cdir_y);
      }
    }
    pP_ptr->Cdir_y += *pNow_rot;
    if (pPm->Neck_flg & NECK_NOD) {
      if (pPm->Neck_point_z == 0) {
        pPm->Neck_point_z = 1;
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_z;
      }
      Rot.vz = pPm->Neck_point_y;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_z;
    Hani = NECK_FP(pP_ptr)->L_rot_z;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_z;
    }
    if (!(pPm->Neck_flg & NECK_NO_PITCH)) {
      if (((Rot.vz + Hani) & 0xfff) > Hani * 2) {
        if (Rot.vz & 0x800) {
          Rot.vz = -Hani;
        } else {
          Rot.vz = Hani;
        }
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_z;
    Sa = (Add_dir + (Rot.vz - (pP_ptr->Cdir_z + *pNow_rot))) & 0xfff;
    *pNow_rot -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vz - pP_ptr->Cdir_z;
      if ((pPm->Neck_flg & NECK_NOD) && Rot.vz != 0) {
        if (--pPm->Neck_point_x == 0) {
          pPm->Neck_flg = NECK_FORWARD;
        }
        pPm->Neck_point_y = 0;
      }
      if ((pPm->Neck_flg & NECK_NOD) && Rot.vz == 0) {
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_z;
      }
    }
    pP_ptr->Cdir_z += *pNow_rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= NECK_FP(pP_ptr)->N_rot_y;
    pP_ptr->Cdir_z -= *pNow_rot;
  }
}

void Rot_neck_em(ENEMY_WORK *pPm, short Cdir_y) {
  PARTS_W *pP_ptr;
  short Sin_y;
  short *pNow_rot;
  short Add_dir;
  ENEMY_WORK *pEm;
  short Hani;
  PARTS_W *pEm_p_ptr;
  short Sa;
  SVECTOR Rot;
  VECTOR V_point;

  if (!(pPm->Neck_flg & NECK_OFF)) {
    pEm = pPm->pEnemy_ptr;
    pP_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
    pEm_p_ptr = &pEm->pSin_parts_ptr[pEm->Neck_no];
    Sin_y = pPm->pSin_parts_ptr->Cdir_y;
    if (!pEm_p_ptr) {
      V_point.vx = V_point.vy = V_point.vz = 0;
    } else {
      V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
    }
    Neck_Dir_ZY((VECTOR *)pP_ptr->Workm.t, &V_point, &Rot, Cdir_y + Sin_y);
    if (pPm->Neck_flg & NECK_NO_YAW) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
    }
    if (pPm == pEm) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
      Rot.vz = 0;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_y;
    Hani = NECK_FP(pP_ptr)->L_rot_y;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_y;
    }
    if (((Rot.vy - Cdir_y - Sin_y + Hani) & 0xfff) > Hani * 2) {
      if ((Rot.vy - Cdir_y - Sin_y) & 0x800) {
        Rot.vy = Cdir_y + Sin_y - Hani;
      } else {
        Rot.vy = Hani + (Cdir_y + Sin_y);
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_y;
    Sa = (Add_dir + (Rot.vy - (*pNow_rot + (Cdir_y + pP_ptr->Cdir_y + Sin_y)))) & 0xfff;
    *pNow_rot -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vy - (Cdir_y + pP_ptr->Cdir_y + Sin_y);
    }
    pP_ptr->Cdir_y += *pNow_rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= NECK_FP(pP_ptr)->N_rot_y;
  }
}

ulong Neck_Dir_ZY(VECTOR *pSv0, VECTOR *pSv1, SVECTOR *pRot, short Front_dir_y) {
  long L2;
  long F2;
  long y;
  long x;
  long z;
  short *pVy;
  short *pVz;
  ulong Flg;

  Flg = 0;
  pVy = &pRot->vy;
  pVz = &pRot->vz;
  x = pSv1->vx - pSv0->vx;
  y = pSv0->vy - pSv1->vy;
  z = pSv1->vz - pSv0->vz;
  L2 = x * x + z * z;
  F2 = SquareRoot0(L2);
  if (z) {
    *pVy = (~(z & 0x80000000) >> 31) * ANG_180 + ANG_90;
    Flg |= 1;
  }
  if (x) {
    *pVy = catan((z << 12) / x);
    *pVy = (ANG_360 - ((x & 0x80000000) >> 20) - *pVy) & 0xfff;
    Flg |= 1;
  }
  if (y) {
    *pVz = (~(y & 0x80000000) >> 31) * ANG_180 + ANG_270;
    Flg |= 2;
  }
  if (F2) {
    *pVz = catan((y << 12) / F2);
    *pVz = (ANG_360 - *pVz) & 0xfff;
    Flg |= 2;
  }
  return Flg;
}

void Em_dead_flg_on(ENEMY_WORK *pEm) {
  if (G.System_flg & SYS_MERCENARIES) {
    if (!Flg_ck(G.Enemy_flg, pEm->Em_set_flg)) {
      Em_bonus_add(pEm->Id, 0);
    }
    Flg_on(G.Enemy_flg, pEm->Em_set_flg);
  } else if (G.Stage_no >= 2) {
    Flg_on(G.Enemy_flg2, pEm->Em_set_flg);
  } else {
    Flg_on(G.Enemy_flg, pEm->Em_set_flg);
  }
}

/* Sets the hit height range from two packed parts (hi: offset, lo: parts index). */
void Em_hit_y_set(ENEMY_WORK *pEm, ulong Top, ulong Under) {
  short Base_y = pEm->pHit_m->t[1];
  PARTS_W *pParts = pEm->pSin_parts_ptr;

  pEm->Hit_top = (short)(Top >> 16) + (pParts[Top & 0xFFFF].Workm.t[1] - Base_y);
  pEm->Hit_bot = (short)(Under >> 16) + (pParts[Under & 0xFFFF].Workm.t[1] - Base_y);
}

/* Copies an enemy work into a new slot with its own parts. */
ENEMY_WORK *Em_work_copy(ENEMY_WORK *pEm) {
  GAME_WORK *pG = &G;
  long i;
  ulong Mem_top;

  for (i = 0; ; i++) {
    if (&pG->pEnemy[i] == pG->pEnemy_end) {
      break;
    }
  }
  pG->Em_cnt++;
  pG->pEnemy[i] = (ENEMY_WORK *)pG->pFree_work;
  pG->pFree_work += sizeof(ENEMY_WORK);
  pG->pEnemy_end = &pG->pEnemy[i + 1];
  *pG->pEnemy[i] = *pEm;
  Mem_top = (ulong)pG->pFree_work;
  Mem_top = PartsWork_set(pG->pEnemy[i], Mem_top);
  Mem_top = PartsWork_link(pG->pEnemy[i], Mem_top, pG->pEnemy[i]->pLink_kan_t_ptr);
  pG->pFree_work = (uchar *)Mem_top;
  return pG->pEnemy[i];
}

/* Shadow height offset for the rooms that need one; 0 elsewhere. */
long Kage_y_ofs_get(long X, long Z, long Flg) {
  long Ofs = 0;

  switch (G.Stage_no) {
    case 0:
      switch (G.Room_no) {
        case 13:
          switch (G.Cut_no) {
            case 3:
              Ofs = -9;
              break;
          }
          break;
        case 8:
        case 34:
          if (Flg == 0) {
            Ofs = (Z - X) / 3 - 4;
          }
          break;
      }
      break;
    case 4:
      switch (G.Room_no) {
        case 13:
          switch (G.Cut_no) {
            case 1:
            case 23:
              Ofs = 99999;
              break;
          }
          break;
      }
      break;
    case 5:
      switch (G.Room_no) {
        case 34:
          if (Flg == 0) {
            Ofs = (Z - X) / 3 - 4;
          }
          break;
      }
      break;
    case 6:
      break;
  }
  return Ofs;
}
