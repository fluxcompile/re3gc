#include "types.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "om_work.h"
#include "sca.h"
#include "room.h"
#include "gte_types.h"
#include "libgte.h"
#include "angle.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "msl_func.h"
#include "oba.h"
#include "sub.h"

/* An entry of the object collision list at Oba_work + 8 (0x18 bytes). */
typedef struct SCA_OM {
  SCA_DATA Sd;           /* 0x00 */
  uchar At_type;         /* 0x10 */
  uchar pad11[3];        /* 0x11 */
  uchar *pOm;            /* 0x14 */
} SCA_OM;

ulong Sca_ground_list[64];
ulong Tmp_Scd[4];
SCA_WORK Sca_work;

static inline ulong Sca_ck_round(long Dz, long Dx, long R) {
  long L;

  if (Dx != 0 || Dz != 0) {
    L = SquareRoot0(Dx * Dx + Dz * Dz);
    if (R > L) {
      return 2;
    }
  }
  return 0;
}

long Sca_ck_hit(ENEMY_WORK *pEm, long R, ulong Att, OM_ATD *pAt);
ulong Sca_climb_ck(SCA_DATA *pSd, long n, long a);
void Sca_set_ground(ENEMY_WORK *pEm, struct OM_ATD *pAt, long h);
ulong Sca_hit_line(OM_ATD *pAt, long R, long P);
ulong Sca_hit_hishi(OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_circle(struct OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_koban_x(struct OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_koban_z(struct OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_box(struct OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hosei_box(struct OM_ATD *pAt, long X, long Z, SCA_DATA *pSd);
ulong Sca_hit_slope(OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_naname(struct OM_ATD *pAt, long R, SCA_DATA *pSd, long P);
ulong Sca_hit_em(struct OM_ATD *pAt, long Arg, short X, short Z, short R, long P);
ulong Sca_hit_line_cross(struct OM_ATD *pAt, long Arg, long P);
ulong Sca_hit_om_non(void);
ulong Sca_get_area(long X, long Z);
long Sca_get_ground(VECTOR *pPos, long R, ulong Att, ulong Flg);
long Sca_get_ground_oba(VECTOR *pPos, long R, ulong Att, ulong Flg, long Def);
long Sca_get_ground_list(VECTOR *pPos, long Arg, uchar *pData, uchar *pOut);
long Sca_hit_non(SCA_DATA *pSd, VECTOR *pPos, ulong Flg, long Def);
long Sca_ck_box(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_circle(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_naname(SCA_DATA *pSd, VECTOR *pPos, ulong Flg, long Def);
long Sca_ck_naname_a(SCA_DATA *pSd, VECTOR *pPos, long Def);
long Sca_ck_naname_b(SCA_DATA *pSd, VECTOR *pPos, long Def);
long Sca_ck_naname_c(SCA_DATA *pSd, VECTOR *pPos, long Def);
long Sca_ck_naname_d(SCA_DATA *pSd, VECTOR *pPos, long Def);
long Sca_ck_slope(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_stairs(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_koban_x(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_koban_z(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_hishi(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
long Sca_ck_cone(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def);
ulong Sca_ck_line(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg);
ulong Sca_ck_line_oba(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg);
ulong Sca_ck_line_non(void);
long Sca_ck_line_line(long P0, long P1, SCA_DATA *pSd);
long Sca_ck_line_circle(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_slope(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_box(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_koban_x(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_koban_z(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_hishi(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_naname(ulong P0, ulong P1, SCA_DATA *pSd);
long Sca_ck_line_xy(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd);
long Sca_ck_line_yz(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd);
long Sca_ck_line_naname_xy(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd);
long Sca_ck_line_naname_yz(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd);
void Sca_search(ulong Area, long Mask, ulong Level);
ushort Sca_get_dir(VECTOR *pPos, SCA_DATA *pT_xz);
ulong Sca_climb_width_ck(struct OM_ATD *pAt, SCA_DATA *pT_xz);

void *Sca_ck_hit_om_tbl[13] = {(void *)Sca_hit_circle, (void *)Sca_hit_box, (void *)Sca_hit_koban_x, (void *)Sca_hit_koban_z, (void *)Sca_hit_hishi, (void *)Sca_hit_box, (void *)Sca_hit_naname, (void *)Sca_hit_box, (void *)Sca_hit_box, (void *)Sca_hit_slope, (void *)Sca_hit_slope, (void *)Sca_hit_om_non, (void *)Sca_hit_om_non};
void *Sca_ck_hit_tbl[26] = {(void *)Sca_ck_circle, (void *)Sca_ck_box, (void *)Sca_ck_koban_x, (void *)Sca_ck_koban_z, (void *)Sca_ck_hishi, (void *)Sca_hit_non, (void *)Sca_ck_naname, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_ck_slope, (void *)Sca_ck_stairs, (void *)Sca_hit_non, (void *)Sca_ck_cone, (void *)Sca_hit_non, (void *)Sca_ck_box, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_hit_non, (void *)Sca_ck_slope, (void *)Sca_ck_stairs, (void *)Sca_hit_non, (void *)Sca_ck_cone};
void *Sca_ck_line_tbl[13] = {(void *)Sca_ck_line_circle, (void *)Sca_ck_line_box, (void *)Sca_ck_line_koban_x, (void *)Sca_ck_line_koban_z, (void *)Sca_ck_line_hishi, (void *)Sca_ck_line_line, (void *)Sca_ck_line_naname, (void *)Sca_ck_line_box, (void *)Sca_ck_line_non, (void *)Sca_ck_line_slope, (void *)Sca_ck_line_slope, (void *)Sca_ck_line_non, (void *)Sca_ck_line_non};

long Sca_ck_hit(ENEMY_WORK *pEm, long R, ulong Att, OM_ATD *pAt) {
  SCA_DATA *pSd;
  long Z0;
  long X0;
  long Z1;
  SCA_WORK *pW;
  long X1;
  long Type;
  long Ret;
  long Px;
  long Pz;
  long X;
  long Z;
  ulong Area;
  SCA_DATA *pEnd;
  SCA_DATA *pHead;
  long P;
  long Ox;
  long Oz;
  long Mx;
  long Mz;
  long T;
  long Dx;
  long Dz;

  pW = pW;
  X1 = X1;
  Type = Type;
  X0 = X0;
  Ret = Ret;
  pSd = G.pRoom->pSca;
  pEnd = pSd + *(short *)G.pRoom->pSca;
  pHead = G.pRoom->pSca;
  pW = &Sca_work;
  if (*(short *)G.pRoom->pSca == 0) {
    return 0;
  }
  if (pEm->Be_flg & BE_NO_SCA) {
    return 0;
  }
  P = (pAt->Old_x << 16) | (ushort)pAt->Old_z;
  X = pAt->Pos_x;
  Z = pAt->Pos_z;
  Area = Sca_get_area((short)X, (short)Z);
  X -= pAt->Old_x;
  Z -= pAt->Old_z;
  pAt->pSca_hit_data = 0;
  if (X == 0 && Z == 0 && pAt->At_w == pAt->Old_w) {
    goto end;
  }
  pAt->Sca_info &= ~(SCAF_STAIRS | SCAF_GROUND);
  while (++pSd != pEnd) {
    Ret = 0;
    Type = pSd->Id & 0xF;
    if (Area != (pSd->Type & Area)) {
      continue;
    }
    if (!(pSd->Id & Att)) {
      continue;
    }
    if (pEm->nFloor < (char)(pSd->Floor & 0xFF)) {
      continue;
    }
    if (pEm->nFloor > (char)((pSd->Floor & 0xFF00) >> 8)) {
      continue;
    }
    X0 = pSd->X;
    X1 = pSd->X2;
    Z0 = pSd->Z;
    Z1 = pSd->Z2;
    Ox = pAt->Pos_x;
    Oz = pAt->Pos_z;
    if (Type != 5) {
      if (pSd->Type & SCAT_TURNED) {
        Dx = pAt->Pos_x - X0;
        Dz = pAt->Pos_z - Z0;
        Px = ((Dx - Dz) * 0xB5) >> 8;
        Pz = ((Dx + Dz) * 0xB5) >> 8;
        Px = R + Px;
        Px = X0 + Px;
        Pz = R + Pz;
        Pz = Z0 + Pz;
      } else {
        Px = pAt->Pos_x + R;
        Pz = pAt->Pos_z + R;
      }
      pW->Pos_x = Px - R;
      pW->Pos_z = Pz - R;
      X1 += R << 1;
      Z1 += R << 1;
      if ((Px - X0) < (ulong)(X1 - X0) && (Pz - Z0) < (ulong)(Z1 - Z0)) {
        Ret = ((ulong (*)(OM_ATD *, long, SCA_DATA *, long))Sca_ck_hit_om_tbl[Type])(pAt, R, pSd, P);
        if (Type > 6) {
          if (Type > 8) {
            pAt->Sca_info |= SCAF_GROUND;
            if (Type == 10) {
              pAt->Sca_info |= SCAF_STAIRS;
              pAt->Slope = ((pSd->Id >> 4) & 3) + ((pSd->Type & SCAT_TURNED) ? 4 : 0);
            }
          } else if (pAt->At_type == 0 && Ret != 0 && !(pAt->Sca_info & SCAF_CLIMB) && Sca_climb_width_ck(pAt, pSd)) {
            Sca_climb_ck(pSd, Type, 1);
          }
        }
      }
    } else {
      pW->Line[0] = (X0 << 16) | (ushort)Z0;
      pW->Line[1] = (X1 << 16) | (ushort)Z1;
      R <<= 1;
      X0 -= R;
      X1 += R;
      T = Z0 > Z1 ? Z0 : Z1;
      Z0 = (Z0 < Z1 ? Z0 : Z1) - R;
      Z1 = T + R;
      R >>= 1;
      if ((pAt->Pos_x - X0) < (ulong)(X1 - X0) && (pAt->Pos_z - Z0) < (ulong)(Z1 - Z0)) {
        Ret = Sca_hit_line(pAt, R, P);
      }
    }
    if (Ret) {
      Mx = pAt->Pos_x - Ox;
      Mz = pAt->Pos_z - Oz;
      pAt->pEm->Pos_x += Mx;
      pAt->pEm->Pos_z += Mz;
      if (pAt->At_type < 3) {
        pAt->pEm->Base_pos_x += Mx;
        pAt->pEm->Base_pos_z += Mz;
      }
      pAt->Sca_info |= SCAF_HIT_WALL;
      pAt->pSca_hit_data = (ulong)pSd;
    }
  }
end:
  return Ret;
}

ulong Sca_climb_ck(SCA_DATA *pSd, long n, long a) {
  ENEMY_WORK *pPl;
  long Dir;
  long H;
  long Q;
  SVECTOR V;
  VECTOR P;

  pPl = PL;
  Dir = pPl->Cdir_y + ANG_45;
  Q = Dir;
  Q &= 0xFFF;
  Q >>= 10;
  Q ^= 2;
  if (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_WEAPON) {
    return 0;
  }
  if (pPl->Damage_cnt || (G.Status_flg & STAT_STATUS_LOCK)) {
    return 0;
  }
  if (!(G.Key & KEY_ACTION)) {
    return 0;
  }
  if (a && Q != Sca_get_dir((VECTOR *)&pPl->Pos_x, pSd)) {
    return 0;
  }
  if (n == 7) {
    V.vx = 1000;
    V.vz = 0;
    Dir &= 0xFC00;
    Rot_vector(Dir, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y - 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H != P.vy) {
      return 0;
    }
    if (Oma_obj_ck_all(&P, pPl)) {
      return 0;
    }
    if (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 != PL_MV_UPDOWN && pPl->Routine_1 != PL_MV_JUMP_DOWN) {
      G.Status_flg &= ~STAT_ACTION_TRG;
      G.Status_flg |= STAT_STATUS_LOCK;
      pPl->Sca_info |= SCAF_CLIMB_UP | SCAF_GROUND;
      SET_ROUTINE(pPl, RT_MOVE, PL_MV_UPDOWN, 0, 0);
      return 1;
    }
  }
  if (n == 8) {
    V.vx = 1000;
    V.vz = 0;
    Dir &= 0xFC00;
    Rot_vector(Dir, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y + 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H < P.vy) {
      return 0;
    }
    V.vx = 1518;
    V.vz = 0;
    Rot_vector(Dir + 196, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y + 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H < P.vy) {
      return 0;
    }
    V.vx = 1518;
    V.vz = 0;
    Rot_vector(Dir - 196, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y + 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H < P.vy) {
      return 0;
    }
    V.vx = pPl->At_w + 1000;
    V.vz = 0;
    Dir &= 0xFC00;
    Rot_vector(Dir, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y + 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H < P.vy) {
      return 0;
    }
    V.vx = 1000 - pPl->At_w;
    V.vz = 0;
    Dir &= 0xFC00;
    Rot_vector(Dir, &V, &V);
    P.vx = V.vx + pPl->Pos_x;
    P.vy = pPl->Pos_y + 1800;
    P.vz = V.vz + pPl->Pos_z;
    H = Sca_get_ground(&P, pPl->At_w, 0x8000, 0x10);
    if (H < P.vy) {
      return 0;
    }
    if (Oma_obj_ck_all(&P, pPl)) {
      return 0;
    }
    if (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 != PL_MV_UPDOWN && pPl->Routine_1 != PL_MV_JUMP_DOWN) {
      G.Status_flg &= ~STAT_ACTION_TRG;
      G.Status_flg |= STAT_STATUS_LOCK;
      pPl->Sca_info |= SCAF_JUMP_DOWN | SCAF_GROUND;
      SET_ROUTINE(pPl, RT_MOVE, PL_MV_UPDOWN, 2, 0);
      return 1;
    }
  }
  return 0;
}

void Sca_set_ground(ENEMY_WORK *pEm, struct OM_ATD *pAt, long h) {
  pEm->Ground = h;
  pEm->nFloor = h / -1800;
  if (!(pEm->Be_flg & BE_NO_GROUND)) {
    pEm->Base_pos_y = pEm->Pos_y = pEm->Ground;
  }
  if (Sca_work.Slope_flg) {
    pEm->Pos_y += pEm->Foot_ofs;
    if (pEm->Pos_y > pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
    }
  } else {
    pEm->Foot_ofs = 0;
  }
}

ulong Sca_hit_line(OM_ATD *pAt, long R, long P) {
  ulong Ret;
  long A;
  long B;
  long Ox;
  long Oz;
  long Dx;
  long Dz;
  SCA_WORK *pW;
  long Q;
  long L;
  long Neg;
  long S0;
  long S1;
  long S2;
  long S3;

  Ret = 0;
  Neg = 0;
  pW = &Sca_work;
  A = pW->Line[0];
  B = pW->Line[1];
  Ret |= Sca_hit_line_cross(pAt, R, P);
  P = (pAt->Pos_x << 16) | (ushort)pAt->Pos_z;
  Dx = (short)(B >> 16);
  Dx -= (short)(A >> 16);
  Dz = (short)(B & 0xFFFF);
  Dz -= (short)(A & 0xFFFF);
  Dx >>= 1;
  Dz >>= 1;
  Oz = -Dx;
  Ox = Dz;
  L = SquareRoot0(Ox * Ox + Oz * Oz);
  if (L == 0) {
    return Ret;
  }
  if (R < 0) {
    R = -R;
    Neg = 1;
  }
  gte_NormalClip(P, A, B, &S0);
  Ox *= R;
  Oz *= R;
  Ox /= L;
  Oz /= L;
  if (S0 > 0) {
    Ox = -Ox;
    Oz = -Oz;
  }
  Q = P + ((Ox << 16) | (ushort)Oz);
  gte_NormalClip(Q, A, B, &S1);
  if ((S0 ^ S1) & 0x80000000) {
    gte_NormalClip(A, P, Q, &S2);
    gte_NormalClip(B, P, Q, &S3);
    if ((S2 ^ S3) & 0x80000000) {
      Ox *= S1 >> 8;
      Oz *= S1 >> 8;
      Ox /= (S0 >> 8) + (-S1 >> 8);
      Oz /= (S0 >> 8) + (-S1 >> 8);
      pAt->Pos_x += Ox;
      pAt->Pos_z += Oz;
      Ret |= 1;
    }
  }
  if (!Neg) {
    ((SCA_DATA *)Tmp_Scd)->X = A >> 16;
    ((SCA_DATA *)Tmp_Scd)->Z = A & 0xFFFF;
    ((SCA_DATA *)Tmp_Scd)->X2 = A >> 16;
    ((SCA_DATA *)Tmp_Scd)->Z2 = A & 0xFFFF;
    Ret |= Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
    ((SCA_DATA *)Tmp_Scd)->X = B >> 16;
    ((SCA_DATA *)Tmp_Scd)->Z = B & 0xFFFF;
    ((SCA_DATA *)Tmp_Scd)->X2 = B >> 16;
    ((SCA_DATA *)Tmp_Scd)->Z2 = B & 0xFFFF;
    Ret |= Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
  }
  return Ret;
}

ulong Sca_hit_hishi(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  long ZZ;
  long XX;
  long Tmp_x;
  long Tmp_z;
  long Tmp;
  long X1;
  long X0;
  long Y1;
  long Y0;
  long W;
  long D;
  long Px;
  long Pz;
  short Id;
  short Xw;
  short Zd;
  short Cx;
  short Cz;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Xw = pSd->X2;
  Zd = pSd->Z2;
  Px = pAt->Pos_x;
  Pz = pAt->Pos_z;
  Cx = pSd->X + (W >> 1);
  Cz = pSd->Z + (D >> 1);
  Id = ((Pz - Cz) & 0x80000000) >> 30;
  Id |= (ulong)(Px - Cx) >> 31;
  switch (Id) {
  case 0:
    ZZ = (Cz - (Zd + R)) * (Px - Cx);
    ZZ /= Xw + R - Cx;
    if (ZZ <= Pz - (Zd + R)) {
      goto Ret0;
    }
    ZZ = Pz - (Zd + R) - ZZ;
    XX = ZZ * (Xw + R - Cx) / (Zd + R - Cz);
    Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
    Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
    if (__abs(Tmp_x) > 400 || __abs(Tmp_z) > 400) {
      goto Over;
    }
    pAt->Pos_x -= Tmp_x;
    pAt->Pos_z -= Tmp_z;
    X0 = Cx / 18;
    Y0 = Zd / 18;
    X1 = Xw / 18;
    Y1 = Cz / 18;
    Tmp = (Px / 18 - X0) * (Y1 - Y0) - (Pz / 18 - Y0) * (X1 - X0);
    if (Tmp > 0) {
      pAt->Sca_info |= SCAF_UNDO;
    }
    return 1;
  case 1:
    ZZ = (Zd + R - Cz) * (Px - (pSd->X - R));
    ZZ /= Cx - (pSd->X - R);
    if (ZZ <= Pz - Cz) {
      goto Ret0;
    }
    ZZ = Pz - Cz - ZZ;
    XX = ZZ * (Cx - (pSd->X - R)) / (Zd + R - Cz);
    Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
    Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
    if (__abs(Tmp_x) > 400 || __abs(Tmp_z) > 400) {
      goto Over;
    }
    pAt->Pos_x += Tmp_x;
    pAt->Pos_z -= Tmp_z;
    X0 = pSd->X / 18;
    Y0 = Cz / 18;
    X1 = Cx / 18;
    Y1 = Zd / 18;
    Tmp = (Px / 18 - X0) * (Y1 - Y0) - (Pz / 18 - Y0) * (X1 - X0);
    if (Tmp > 0) {
      pAt->Sca_info |= SCAF_UNDO;
    }
    return 1;
  case 2:
    ZZ = (Cz - (pSd->Z - R)) * (Px - Cx);
    ZZ /= Xw + R - Cx;
    if (ZZ >= Pz - (pSd->Z - R)) {
      goto Ret0;
    }
    ZZ = Pz - (pSd->Z - R) - ZZ;
    XX = ZZ * (Xw + R - Cx) / (Cz - (pSd->Z - R));
    Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
    Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
    if (__abs(Tmp_x) > 400 || __abs(Tmp_z) > 400) {
      goto Over;
    }
    pAt->Pos_x += Tmp_x;
    pAt->Pos_z -= Tmp_z;
    X0 = Cx / 18;
    Y0 = pSd->Z / 18;
    X1 = Xw / 18;
    Y1 = Cz / 18;
    Tmp = (Px / 18 - X0) * (Y1 - Y0) - (Pz / 18 - Y0) * (X1 - X0);
    if (Tmp < 0) {
      pAt->Sca_info |= SCAF_UNDO;
    }
    return 1;
  case 3:
    ZZ = (pSd->Z - R - Cz) * (Px - (pSd->X - R));
    ZZ /= Cx - (pSd->X - R);
    if (ZZ >= Pz - Cz) {
      goto Ret0;
    }
    ZZ = Pz - Cz - ZZ;
    XX = ZZ * (Cx - (pSd->X - R)) / (Cz - (pSd->Z - R));
    Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
    Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
    if (__abs(Tmp_x) > 400 || __abs(Tmp_z) > 400) {
      goto Over;
    }
    pAt->Pos_x -= Tmp_x;
    pAt->Pos_z -= Tmp_z;
    X0 = pSd->X / 18;
    Y0 = Cz / 18;
    X1 = Cx / 18;
    Y1 = pSd->Z / 18;
    Tmp = (Px / 18 - X0) * (Y1 - Y0) - (Pz / 18 - Y0) * (X1 - X0);
    if (Tmp < 0) {
      pAt->Sca_info |= SCAF_UNDO;
    }
    return 1;
  }
Over:
  pAt->Sca_info |= SCAF_UNDO;
  return 1;
Ret0:
  return 0;
}

ulong Sca_hit_circle(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  SCA_WORK *pW;
  long Mx;
  long Mz;
  long X;
  long Z;
  long Rot;
  long Hw;
  long Cx;
  long Cz;
  long D;
  long Dx;
  long Dz;
  long L;

  Rot = 0;
  pW = &Sca_work;
  if (R < 0) {
    X = pW->Pos_x;
    Z = pW->Pos_z;
    R = -R;
    Rot = 1;
  } else {
    X = pAt->Pos_x;
    Z = pAt->Pos_z;
  }
  Hw = (pSd->X2 - pSd->X) >> 1;
  Cx = pSd->X + Hw;
  Cz = pSd->Z + Hw;
  D = Hw + R;
  Dx = X - Cx;
  Dz = Z - Cz;
  L = SquareRoot0(Dx * Dx + Dz * Dz);
  D -= L;
  if (D > 0) {
    if (D == 0) {
      Dx = Dz = 0;
    } else {
      if (Dx > 0) {
        Dx = (Dx + 8) * D / L;
      } else {
        Dx = (Dx - 8) * D / L;
      }
      if (Dz > 0) {
        Dz = (Dz + 8) * D / L;
      } else {
        Dz = (Dz - 8) * D / L;
      }
    }
    if (Rot) {
      Mx = ((Dx + Dz) * 0xB5) >> 8;
      Mz = ((Dz - Dx) * 0xB5) >> 8;
    } else {
      Mx = Dx;
      Mz = Dz;
    }
    pAt->Pos_x += Mx;
    pAt->Pos_z += Mz;
    return 1;
  }
  return 0;
}

ulong Sca_hit_koban_x(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  SCA_WORK *pW;
  ulong Id;
  long Px;
  long Pz;
  long X;
  long Z;
  short D;
  short Xr;
  short Xl;
  short W;

  pW = &Sca_work;
  X = pSd->X;
  Z = pSd->Z;
  W = pSd->X2 - X;
  D = pSd->Z2 - Z;
  Xr = W + X - (D >> 1);
  Xl = X + (D >> 1);
  if (pSd->Type & SCAT_TURNED) {
    Px = pW->Pos_x;
    Pz = pW->Pos_z;
  } else {
    Px = pAt->Pos_x;
    Pz = pAt->Pos_z;
  }
  Id = (Px - Xr & 0x80000000) >> 30;
  Id |= (ulong)(Px - Xl) >> 31;
  switch (Id) {
  case 0:
    ((SCA_DATA *)Tmp_Scd)->X2 = pSd->X2;
    ((SCA_DATA *)Tmp_Scd)->X = pSd->X2 - D;
    ((SCA_DATA *)Tmp_Scd)->Z2 = Z + D;
    ((SCA_DATA *)Tmp_Scd)->Z = Z;
    Sca_work.Pos_x = Px;
    Sca_work.Pos_z = Pz;
    if (pSd->Type & SCAT_TURNED) {
      R = -R;
    }
    return Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
  case 2:
    return Sca_hit_box(pAt, R, pSd, P);
  case 3:
    ((SCA_DATA *)Tmp_Scd)->X2 = X + D;
    ((SCA_DATA *)Tmp_Scd)->X = X;
    ((SCA_DATA *)Tmp_Scd)->Z2 = Z + D;
    ((SCA_DATA *)Tmp_Scd)->Z = Z;
    Sca_work.Pos_x = Px;
    Sca_work.Pos_z = Pz;
    if (pSd->Type & SCAT_TURNED) {
      R = -R;
    }
    return Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
  }
  return 0;
}

ulong Sca_hit_koban_z(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  SCA_WORK *pW;
  ulong Id;
  long Pz;
  long Px;
  long X;
  long Z;
  short W;
  short Zr;
  short Zl;
  short D;

  pW = &Sca_work;
  X = pSd->X;
  Z = pSd->Z;
  W = pSd->X2 - X;
  D = pSd->Z2 - Z;
  Zr = D + Z - (W >> 1);
  Zl = Z + (W >> 1);
  if (pSd->Type & SCAT_TURNED) {
    Px = pW->Pos_x;
    Pz = pW->Pos_z;
  } else {
    Px = pAt->Pos_x;
    Pz = pAt->Pos_z;
  }
  Id = (Pz - Zr & 0x80000000) >> 30;
  Id |= (ulong)(Pz - Zl) >> 31;
  switch (Id) {
  case 0:
    ((SCA_DATA *)Tmp_Scd)->Z2 = pSd->Z2;
    ((SCA_DATA *)Tmp_Scd)->Z = pSd->Z2 - W;
    ((SCA_DATA *)Tmp_Scd)->X2 = X + W;
    ((SCA_DATA *)Tmp_Scd)->X = X;
    Sca_work.Pos_x = Px;
    Sca_work.Pos_z = Pz;
    if (pSd->Type & SCAT_TURNED) {
      R = -R;
    }
    return Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
  case 2:
    return Sca_hit_box(pAt, R, pSd, P);
  case 3:
    ((SCA_DATA *)Tmp_Scd)->Z2 = Z + W;
    ((SCA_DATA *)Tmp_Scd)->Z = Z;
    ((SCA_DATA *)Tmp_Scd)->X2 = X + W;
    ((SCA_DATA *)Tmp_Scd)->X = X;
    Sca_work.Pos_x = Px;
    Sca_work.Pos_z = Pz;
    if (pSd->Type & SCAT_TURNED) {
      R = -R;
    }
    return Sca_hit_circle(pAt, R, (SCA_DATA *)Tmp_Scd, P);
  }
  return 0;
}

static inline ulong Sca_box_ofs(OM_ATD *pAt, SCA_DATA *pSd) {
  long A;
  long B;
  long C;
  long D;
  long Same;
  long Sx;
  long Sz;
  SCA_WORK *pW2;
  long Tmp;
  long Pm;
  long Tmp_x;
  long Tmp_z;

  Same = 0;
  pW2 = &Sca_work;
  Sx = pSd->X;
  Sz = pSd->Z;
  A = pW2->Pos_x;
  B = pW2->Pos_z;
  C = pW2->Old_x;
  D = pW2->Old_z;
  if (((A - C) | (B - D)) == 0) {
    Same = 1;
  }
  Pm = ((A - C) & 0x80000000) >> 31;
  Pm |= ((B - D) & 0x80000000) >> 30;
  Tmp_x = pSd->X2 + pAt->At_w - A + 1;
  Tmp = pSd->X - pAt->At_w - A - 1;
  if (!Same) {
    if (!(Pm & 1)) {
      Tmp_x = Tmp;
    }
  } else if (Tmp_x > Tmp * -1) {
    Tmp_x = Tmp;
  }
  Tmp_z = pSd->Z2 + pAt->At_d - B + 1;
  Tmp = pSd->Z - pAt->At_d - B - 1;
  if (!Same) {
    if (!(Pm & 2)) {
      Tmp_z = Tmp;
    }
  } else if (Tmp_z > Tmp * -1) {
    Tmp_z = Tmp;
  }
  return Sca_hosei_box(pAt, Tmp_x, Tmp_z, pSd);
}

ulong Sca_hit_box(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  long Dx3;
  long Dz3;
  long Wx;
  long Wz;
  long Cx2;
  long Cz2;
  long Dold;
  long Cx;
  long Cz;
  long Dx;
  long Dz;
  long Sx;
  long Sz;
  long Rx;
  long Rz;
  long T;
  SCA_WORK *pW;
  ulong Flg;
  long Ox;
  long Oz;
  long W;
  long Dd;
  long Mx;
  long Mz;

  T = pSd->Type & SCAT_SIDE_MASK;
  pW = &Sca_work;
  if (T == 0) {
    pAt->Sca_info |= SCAF_GROUND;
    return 0;
  }
  Sx = pSd->X;
  Sz = pSd->Z;
  Mx = Mz = 0;
  if (pSd->Type & SCAT_TURNED) {
    Dx = pAt->Old_x - Sx;
    Dz = pAt->Old_z - Sz;
    Ox = ((Dx - Dz) * 0xB5) >> 8;
    Oz = ((Dx + Dz) * 0xB5) >> 8;
    Ox += Sx;
    Oz += Sz;
    Cx = pW->Pos_x;
    Cz = pW->Pos_z;
  } else {
    Ox = pAt->Old_x;
    Oz = pAt->Old_z;
    Cx = pAt->Pos_x;
    Cz = pAt->Pos_z;
  }
  pW->Old_x = Ox;
  pW->Old_z = Oz;
  Dx3 = Ox + pAt->At_w - pSd->X;
  Dz3 = Oz + pAt->At_d - pSd->Z;
  W = pSd->X2 - pSd->X;
  Dd = pSd->Z2 - pSd->Z;
  Wx = W + pAt->At_w * 2;
  Wz = Dd + pAt->At_d * 2;
  Flg = (Dx3 >= (ulong)(W + pAt->At_w * 2)) << 1;
  Flg |= Dz3 >= (ulong)(Dd + pAt->At_d * 2);
  if (Dx3 == -1 || Dx3 == W + pAt->At_w * 2 + 1) {
    Flg = 2;
  }
  if (Dz3 == -1 || Dz3 == Dd + pAt->At_d * 2 + 1) {
    Flg = 1;
  }
  if (!Flg) {
    return Sca_box_ofs(pAt, pSd);
  }
  if (Flg & 2) {
    Dold = Cx - Ox;
    Wx = pAt->At_w + W / 2 + 1;
    Cx2 = pSd->X + W / 2;
    Cx2 += Dold < 0 ? Wx : -Wx;
    Mx = Cx2 - Cx;
    if (__abs(Mx) > pAt->At_w * 2) {
      pAt->Sca_info |= SCAF_UNDO;
      return 1;
    }
  }
  if (Flg & 1) {
    Dold = Cz - Oz;
    Wz = pAt->At_d + Dd / 2 + 1;
    Cz2 = pSd->Z + Dd / 2;
    Cz2 += Dold < 0 ? Wz : -Wz;
    Mz = Cz2 - Cz;
    if (__abs(Mz) > pAt->At_w * 2) {
      pAt->Sca_info |= SCAF_UNDO;
      return 1;
    }
  }
  if (pSd->Type & SCAT_TURNED) {
    Rx = ((Mx + Mz) * 0xB5) >> 8;
    Rz = ((Mz - Mx) * 0xB5) >> 8;
  } else {
    Rx = Mx;
    Rz = Mz;
  }
  pAt->Pos_x += Rx;
  pAt->Pos_z += Rz;
  return 1;
}

ulong Sca_hosei_box(OM_ATD *pAt, long X, long Z, SCA_DATA *pSd) {
  SCA_WORK *pW;
  long R;
  long A;
  long B;
  long C;
  long Mx;
  long Mz;
  ulong Pm;
  long Rx;
  long Rz;
  long D;
  long Sx;
  long Sz;

  pW = &Sca_work;
  Sx = pSd->X;
  Sz = pSd->Z;
  R = pAt->At_w > 400 ? 400 : pAt->At_w;
  A = pW->Pos_x;
  B = pW->Pos_z;
  C = pW->Old_x;
  D = pW->Old_z;
  Mx = Mz = 0;
  Pm = ((X ^ (A - C)) & 0x80000000) >> 31;
  Pm |= ((Z ^ (B - D)) & 0x80000000) >> 30;
  switch (Pm) {
  case 1:
    if (__abs(X) <= R) {
      Mx = X;
      break;
    }
    goto Both;
  case 2:
    if (__abs(Z) <= R) {
      Mz = Z;
      break;
    }
  case 3:
  Both:
    if (__abs(X) < __abs(Z)) {
      if (__abs(X) > R * 2) {
        goto Over;
      }
      Mx = X;
    } else {
      if (__abs(Z) > R * 2) {
        goto Over;
      }
      Mz = Z;
    }
    break;
  default:
    if (__abs(X) < __abs(Z)) {
      Mx = X;
    } else {
      Mz = Z;
    }
    break;
  Over:
    pAt->Sca_info |= SCAF_UNDO;
    return 1;
  }
  if (pSd->Type & SCAT_TURNED) {
    Rx = ((Mx + Mz) * 181) >> 8;
    Rz = ((Mz - Mx) * 181) >> 8;
  } else {
    Rx = Mx;
    Rz = Mz;
  }
  pAt->Pos_x += Rx;
  pAt->Pos_z += Rz;
  return 1;
}

ulong Sca_hit_slope(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  long T0;
  ulong Ret;
  long Type;
  SCA_WORK *pW;
  long Az;
  long Bx;
  long X;
  long Z;
  long T1;
  long T2;
  long Px;
  long Pz;
  long T3;
  long T4;
  long T5;
  long Ax;
  long Bz;
  long Cx;
  long Cz;

  Ret = Ret;
  Ret = 0;
  Type = pSd->Type & SCAT_SIDE_MASK;
  pW = &Sca_work;
  Az = pSd->Z2;
  Bx = pSd->X2;
  X = pSd->X;
  Z = pSd->Z;
  if (pSd->Type & SCAT_TURNED) {
    Bx -= X;
    Az -= Z;
    T0 = (Az * 181) >> 8;
    T1 = T0;
    T2 = (Bx * 181) >> 8;
    T3 = T2 + T0;
    T4 = T0 - T2;
    T5 = -T2;
    T0 += X;
    T3 += X;
    T2 += X;
    T1 += Z;
    T4 += Z;
    T5 += Z;
    Ax = T0;
    Az = T1;
    Bx = T3;
    Bz = T4;
    Cx = T2;
    Cz = T5;
    T0 = pAt->Pos_x - X;
    T1 = pAt->Pos_z - Z;
    Px = ((T0 - T1) * 181) >> 8;
    Pz = ((T0 + T1) * 181) >> 8;
    Px += X;
    Pz += Z;
  } else {
    Ax = X;
    Bz = Az;
    Cx = Bx;
    Cz = Z;
    Px = pAt->Pos_x;
    Pz = pAt->Pos_z;
  }
  if ((pAt->Sca_info & SCAF_DAMAGE) && (pSd->Id & 0xF) == 10) {
    if (Type == (SCAT_SIDE_X | SCAT_SIDE_X2)) {
      if (__abs(pSd->Z - Pz) > pAt->At_d) {
        Type |= SCAT_SIDE_Z;
      }
      if (__abs(pSd->Z2 - Pz) > pAt->At_d) {
        Type |= SCAT_SIDE_Z2;
      }
    }
    if (Type == (SCAT_SIDE_Z2 | SCAT_SIDE_Z)) {
      if (__abs(pSd->X - Px) > pAt->At_w) {
        Type |= SCAT_SIDE_X;
      }
      if (__abs(pSd->X2 - Px) > pAt->At_w) {
        Type |= SCAT_SIDE_X2;
      }
    }
  }
  if (Type & SCAT_SIDE_X) {
    pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z;
    pW->Line[1] = (Ax << 16) | (ushort)Az;
    Ret = Sca_hit_line(pAt, R, P);
  }
  if (Type & SCAT_SIDE_Z2) {
    pW->Line[0] = (Ax << 16) | (ushort)Az;
    pW->Line[1] = (Bx << 16) | (ushort)Bz;
    Ret |= Sca_hit_line(pAt, R, P);
  }
  if (Type & SCAT_SIDE_X2) {
    pW->Line[0] = (Bx << 16) | (ushort)Bz;
    pW->Line[1] = (Cx << 16) | (ushort)Cz;
    Ret |= Sca_hit_line(pAt, R, P);
  }
  if (Type & SCAT_SIDE_Z) {
    pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z;
    pW->Line[1] = (Cx << 16) | (ushort)Cz;
    Ret |= Sca_hit_line(pAt, R, P);
  }
  return Ret;
}

ulong Sca_hit_naname(OM_ATD *pAt, long R, SCA_DATA *pSd, long P) {
  ulong Ret;
  SCA_WORK *pW;
  long Type;
  long Dir;

  Ret = 0;
  Type = pSd->Type;
  Dir = (pSd->Id >> 4) & 3;
  pW = &Sca_work;
  if (Type & SCAT_LEG_X) {
    if (Dir & 2) {
      pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z;
      pW->Line[1] = (pSd->X2 << 16) | (ushort)pSd->Z;
      Ret = Sca_hit_line(pAt, R, P);
    } else {
      pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z2;
      pW->Line[1] = (pSd->X2 << 16) | (ushort)pSd->Z2;
      Ret = Sca_hit_line(pAt, R, P);
    }
  }
  if (Type & SCAT_LEG_Z) {
    if (Dir & 1) {
      pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z;
      pW->Line[1] = (pSd->X << 16) | (ushort)pSd->Z2;
      Ret |= Sca_hit_line(pAt, R, P);
    } else {
      pW->Line[0] = (pSd->X2 << 16) | (ushort)pSd->Z;
      pW->Line[1] = (pSd->X2 << 16) | (ushort)pSd->Z2;
      Ret |= Sca_hit_line(pAt, R, P);
    }
  }
  if (Type & SCAT_LONG_SIDE) {
    if (Dir == 0 || Dir == 3) {
      pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z2;
      pW->Line[1] = (pSd->X2 << 16) | (ushort)pSd->Z;
      Ret |= Sca_hit_line(pAt, R, P);
    } else {
      pW->Line[0] = (pSd->X << 16) | (ushort)pSd->Z;
      pW->Line[1] = (pSd->X2 << 16) | (ushort)pSd->Z2;
      Ret |= Sca_hit_line(pAt, R, P);
    }
  }
  return Ret;
}

ulong Sca_hit_em(OM_ATD *pAt, long Arg, short X, short Z, short R, long P) {
  long Unk;
  ulong Ret;
  SCA_WORK *pW;
  long L;
  long Dz;
  long Dx;

  Unk = 0;
  Ret = 0;
  pW = &Sca_work;
  Dx = pAt->Old_x - pAt->Pos_x;
  Dz = pAt->Pos_z - pAt->Old_z;
  L = SquareRoot0(Dz * Dz + Dx * Dx);
  if (L != 0) {
    Dz *= R;
    Dx *= R;
    Dz /= L;
    Dx /= L;
    pW->Line[0] = ((X + Dz) << 16) | (ushort)(Z + Dx);
    pW->Line[1] = ((X - Dz) << 16) | (ushort)(Z - Dx);
    Ret |= Sca_hit_line_cross(pAt, Arg, P);
  }
  ((short *)Tmp_Scd)[0] = X - R;
  ((short *)Tmp_Scd)[1] = Z - R;
  ((short *)Tmp_Scd)[2] = X + R;
  ((short *)Tmp_Scd)[3] = Z + R;
  Ret |= Sca_hit_circle(pAt, Arg, (SCA_DATA *)Tmp_Scd, P);
  return Ret;
}

ulong Sca_hit_line_cross(OM_ATD *pAt, long Arg, long P) {
  SCA_WORK *pW;
  long Pk;
  ulong Ret;
  long A;
  long B;
  long Dx;
  long Dz;
  long X;
  long Z;
  long S0;
  long S1;
  long S2;
  long S3;
  long Unk;

  Ret = 0;
  Unk = 0;
  pW = &Sca_work;
  A = pW->Line[0];
  B = pW->Line[1];
  X = pAt->Pos_x;
  Z = pAt->Pos_z;
  Dx = pAt->Old_x - X;
  Dz = pAt->Old_z - Z;
  if ((Dx | Dz) == 0) {
    return 0;
  }
  Pk = (X << 16) | (ushort)Z;
  gte_NormalClip(P, A, B, &S0);
  gte_NormalClip(Pk, A, B, &S1);
  if ((S0 ^ S1) & 0x80000000) {
    gte_NormalClip(A, P, Pk, &S2);
    gte_NormalClip(B, P, Pk, &S3);
    if ((S2 ^ S3) & 0x80000000) {
      pAt->Pos_x += Dx;
      pAt->Pos_z += Dz;
      Ret |= 1;
    }
  }
  return Ret;
}

ulong Sca_hit_om_non(void) {
  return 0;
}

ulong Sca_get_area(long X, long Z) {
  short *pHead;
  ulong Area1;
  ulong Area0;
  long Sx;
  long Sz;

  pHead = (short *)G.pRoom->pSca;
  Sx = pHead[2];
  Sz = pHead[3];
  Area0 = 1 << ((ulong)(X - Sx) >> 31);
  Area0 <<= ((Z - Sz) & 0x80000000) >> 30;
  Sx = pHead[4];
  Sz = pHead[5];
  Area1 = 1 << ((ulong)(X - Sx) >> 31);
  Area1 <<= ((Z - Sz) & 0x80000000) >> 30;
  Area1 <<= 4;
  return Area0 | Area1;
}

long Sca_get_ground(VECTOR *pPos, long R, ulong Att, ulong Flg) {
  short *pHead;
  SCA_DATA *pSd;
  VECTOR *pP;
  SCA_WORK *pW;
  uchar *pList;
  long Low;
  long H;
  long Type;
  long Ext;
  long Dx;
  long Dz;
  uchar *pGrid;
  SCA_DATA *pTop;
  long Def;
  long Tbl;
  VECTOR Pos;

  pSd = G.pRoom->pSca;
  pHead = (short *)pSd;
  pGrid = (uchar *)(pSd + pHead[0]);
  pTop = pSd + 1;
  pW = &Sca_work;
  Low = pHead[7];
  Def = Low;
  H = 0x7080;
  pP = &Pos;
  pList = (uchar *)Sca_ground_list;
  if (*(short *)G.pRoom->pSca == 0) {
    return 0;
  }
  pW->Ground_id = 0x1000;
  pW->Ground_type = 0;
  Tbl = (Flg & 8) >> 3;
  if (pPos->vx < -0x8000 || pPos->vx > 0x7FFF) {
    return Low;
  }
  if (pPos->vz < -0x8000 || pPos->vz > 0x7FFF) {
    return Low;
  }
  if (Sca_get_ground_list(pPos, (long)pSd, pGrid, pList)) {
    while (*pList != 0xFF) {
      pSd = pTop + *pList;
      pList++;
      if (!(pSd->Id & Att)) {
        continue;
      }
      if (pPos->vy > (char)(pSd->Floor & 0xFF) * -1800) {
        continue;
      }
      if (Low <= (short)(pSd->Floor >> 16) && !(Flg & 1)) {
        continue;
      }
      if (pSd->Type & SCAT_TURNED) {
        Dx = pPos->vx - pSd->X;
        Dz = pPos->vz - pSd->Z;
        pP->vx = ((Dx - Dz) * 0xB5) >> 8;
        pP->vz = ((Dx + Dz) * 0xB5) >> 8;
        pP->vx += pSd->X;
        pP->vz += pSd->Z;
      } else {
        pP->vx = pPos->vx;
        pP->vz = pPos->vz;
      }
      if (Flg & 0x20) {
        pP->vx += R;
        pP->vz += R;
        Ext = R << 1;
      } else {
        Ext = 0;
      }
      if ((pP->vx - pSd->X) > (ulong)(Ext + (pSd->X2 - pSd->X))) {
        continue;
      }
      if ((pP->vz - pSd->Z) > (ulong)(Ext + (pSd->Z2 - pSd->Z))) {
        continue;
      }
      if (Flg & 0x20) {
        pP->vx -= R;
        pP->vz -= R;
      }
      Type = pSd->Id & 0xF;
      if ((Flg & 0x40) && Type != 10) {
        continue;
      }
      H = ((long (*(*)[13])(SCA_DATA *, VECTOR *, ulong, long))Sca_ck_hit_tbl)[Tbl][Type](pSd, pP, Flg, Def);
      if (H < Low) {
        if ((pW->Ground_id & 0xF) == 10 && Type == 1 && !(pSd->Type & SCAT_SIDE_MASK)) {
          continue;
        }
        Low = H;
        pW->Ground_id = pSd->Id;
        pW->Ground_type = pSd->Type;
      } else if (Type == 10 && (Flg & 3) != 2 && (pW->Ground_id & 0xF) == 1 && !(pW->Ground_type & SCAT_SIDE_MASK)) {
        Low = H;
        pW->Ground_id = pSd->Id;
        pW->Ground_type = pSd->Type;
      }
    }
  }
  return Sca_get_ground_oba(pPos, R, Att, Flg, Low);
}

static inline ulong Sca_area(long X, long Z) {
  short *pHead;
  ulong Area1;
  ulong Area0;
  long Sx;
  long Sz;

  pHead = (short *)G.pRoom->pSca;
  Sx = pHead[2];
  Sz = pHead[3];
  Area0 = 1 << ((ulong)(X - Sx) >> 31);
  Area0 <<= ((Z - Sz) & 0x80000000) >> 30;
  Sx = pHead[4];
  Sz = pHead[5];
  Area1 = 1 << ((ulong)(X - Sx) >> 31);
  Area1 <<= ((Z - Sz) & 0x80000000) >> 30;
  Area1 = Area1 <<= 4;
  return Area0 | Area1;
}

long Sca_get_ground_oba(VECTOR *pPos, long R, ulong Att, ulong Flg, long Def) {
  long Sr;
  SCA_DATA *pSd;
  SCA_WORK *pW;
  SCA_OM *pOa;
  long H;
  ulong Area;

  H = H = Def;
  pW = &Sca_work;
  pW->pHit_work = 0;
  pW->pHit_work2 = 0;
  Area = Sca_area((short)pPos->vx, (short)pPos->vz);
  for (pOa = (SCA_OM *)((char *)&Oba_work + 8), pSd = &pOa->Sd; pSd->Floor != 0xFFFFFFFF; pOa++, pSd = &pOa->Sd) {
    if (!(pSd->Type & Area)) {
      continue;
    }
    if (!(pSd->Id & Att)) {
      continue;
    }
    switch (pSd->Id & 0xF) {
    case 1:
    case 7:
      if (pPos->vy > (char)(pSd->Floor & 0xFF) * -1800) {
        continue;
      }
      if (Def <= (short)(pSd->Floor >> 16)) {
        continue;
      }
      if ((pPos->vx - pSd->X) >= (ulong)(pSd->X2 - pSd->X)) {
        break;
      }
      if ((pPos->vz - pSd->Z) >= (ulong)(pSd->Z2 - pSd->Z)) {
        break;
      }
      H = (short)(pSd->Floor >> 16);
      break;
    case 0:
      if (!(Flg & 0x14)) {
        break;
      }
      if ((Flg & 0x10) && pOa->At_type != 3) {
        break;
      }
      pSd = (SCA_DATA *)Tmp_Scd;
      Oba_box_set((OM_ATD *)pOa->pOm, (OM_HIT *)pSd);
      if (pPos->vy > (char)(pSd->Floor & 0xFF) * -1800) {
        continue;
      }
      if (Def <= (short)(pSd->Floor >> 16)) {
        continue;
      }
      Sr = Sr = Sr = (pSd->X2 - pSd->X) >> 1;
      if (Sca_ck_round(pPos->vz - (pSd->Z + Sr), pPos->vx - (pSd->X + Sr), Sr)) {
        H = (short)(pSd->Floor >> 16);
      }
      break;
    }
    if (H >= Def) {
      continue;
    }
    Def = H;
    if (pPos->vy <= H) {
      continue;
    }
    if (pOa->At_type < 3) {
      pW->pHit_work = *(ulong *)(pOa->pOm + 4);
      pW->pHit_work2 = 0;
      pW->Ground_id = 0x1000;
    } else {
      pW->pHit_work2 = *(ulong *)(pOa->pOm + 4);
      pW->pHit_work = 0;
      pW->Ground_id = 0x1000;
    }
  }
  return Def;
}

long Sca_get_ground_list(VECTOR *pPos, long Arg, uchar *pData, uchar *pOut) {
  ushort *pIdx;
  uchar *p;
  long Z;
  long X;

  pIdx = (ushort *)pData;
  p = (uchar *)pIdx;
  X = pPos->vx + 0x8000;
  Z = pPos->vz + 0x8000;
  X >>= 12;
  Z >>= 8;
  Z &= 0xFFF0;
  pIdx += Z + X;
  if (*pIdx == 0xFFFF) {
    return 0;
  }
  p += 0x200;
  p += Get_le16(pIdx);
  do {
    *pOut = *p;
    pOut++;
    p++;
  } while (*p != 0xFF);
  *pOut = 0xFF;
  return 1;
}

long Sca_hit_non(SCA_DATA *pSd, VECTOR *pPos, ulong Flg, long Def) {
  return Def;
}

long Sca_ck_box(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long Type;

  Type = pSd->Type & SCAT_SIDE_MASK;
  if (!(Flg & 8) || !Type) {
    Def = (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_circle(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long R;
  long Dz;
  long Dx;

  R = (pSd->X2 - pSd->X) >> 1;
  Dx = pPos->vx - (pSd->X + R);
  Dz = pPos->vz - (pSd->Z + R);
  if (Sca_ck_round(Dz, Dx, R)) {
    Def = (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_naname(SCA_DATA *pSd, VECTOR *pPos, ulong Flg, long Def) {
  long (*Tbl[4])(SCA_DATA *pSd, VECTOR *pPos, long Def) = {Sca_ck_naname_a, Sca_ck_naname_b, Sca_ck_naname_c, Sca_ck_naname_d};
  ulong No;

  No = (pSd->Id >> 4) & 3;
  return Tbl[No](pSd, pPos, Def);
}

long Sca_ck_naname_a(SCA_DATA *pSd, VECTOR *pPos, long Def) {
  long Z;
  long W;
  long D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Z = -D * (pPos->vx - pSd->X) / W;
  if (Z < pPos->vz - pSd->Z2) {
    return (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_naname_b(SCA_DATA *pSd, VECTOR *pPos, long Def) {
  long Z;
  long W;
  long D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Z = -D * (pPos->vx - pSd->X2) / -W;
  if (Z < pPos->vz - pSd->Z2) {
    return (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_naname_c(SCA_DATA *pSd, VECTOR *pPos, long Def) {
  long Z;
  long W;
  long D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Z = D * (pPos->vx - pSd->X) / W;
  if (Z > pPos->vz - pSd->Z) {
    return (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_naname_d(SCA_DATA *pSd, VECTOR *pPos, long Def) {
  long Z;
  long W;
  long D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Z = -D * (pPos->vx - pSd->X2) / W;
  if (Z > pPos->vz - pSd->Z) {
    return (short)(pSd->Floor >> 16);
  }
  return Def;
}

long Sca_ck_slope(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long Y;
  long Lo;
  long H;
  long Hi;
  long X;
  long Z;

  X = pPos->vx;
  Z = pPos->vz;
  Lo = (char)(pSd->Floor & 0xFF) * -1800;
  Hi = (short)(pSd->Floor >> 16) + 1800;
  H = Hi - Lo;
  switch ((pSd->Id >> 4) & 3) {
  case 0:
    Y = H * (X - pSd->X) / (pSd->X2 - pSd->X);
    break;
  case 1:
    Y = H * (pSd->X2 - X) / (pSd->X2 - pSd->X);
    break;
  case 2:
    Y = H * (Z - pSd->Z) / (pSd->Z2 - pSd->Z);
    break;
  case 3:
    Y = H * (pSd->Z2 - Z) / (pSd->Z2 - pSd->Z);
    break;
  }
  Y += Lo;
  if (Y < Hi) {
    Y = Hi;
  }
  if (Y > Lo) {
    Y = Lo;
  }
  return Y;
}

long Sca_ck_stairs(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long Y2;
  long Y;
  long H;
  long Lo;
  long Lo2;
  long Hi;
  long Hi2;
  long Z;
  long X;
  long Kind;

  Kind = (pSd->Id >> 4) & 3;
  Sca_work.Slope_flg = 1;
  if (Flg & 1) {
    X = pPos->vx;
    Z = pPos->vz;
    Lo = (char)(pSd->Floor & 0xFF) * -1800;
    Hi = (short)(pSd->Floor >> 16) + 1800;
    H = Hi - Lo;
    switch ((pSd->Id >> 4) & 3) {
    case 0:
      Y = H * (X - pSd->X) / (pSd->X2 - pSd->X);
      break;
    case 1:
      Y = H * (pSd->X2 - X) / (pSd->X2 - pSd->X);
      break;
    case 2:
      Y = H * (Z - pSd->Z) / (pSd->Z2 - pSd->Z);
      break;
    case 3:
      Y = H * (pSd->Z2 - Z) / (pSd->Z2 - pSd->Z);
      break;
    }
    Y += Lo;
    if (Y < Hi) {
      Y = Hi;
    }
    if (Y > Lo) {
      Y = Lo;
    }
    return Y;
  }
  if (Flg & 2) {
    return (short)(pSd->Floor >> 16);
  }
  Hi2 = (short)(pSd->Floor >> 16) + 1800;
  Lo2 = (char)(pSd->Floor & 0xFF) * -1800;
  switch (Kind) {
  case 0:
    Y2 = (pSd->X - pPos->vx) / 540 * 450;
    break;
  case 1:
    Y2 = (pPos->vx - pSd->X2) / 540 * 450;
    break;
  case 2:
    Y2 = (pSd->Z - pPos->vz) / 540 * 450;
    break;
  case 3:
    Y2 = (pPos->vz - pSd->Z2) / 540 * 450;
    break;
  }
  Y2 += Lo2;
  if (Y2 < Hi2) {
    Y2 = Hi2;
  }
  if (Y2 > Lo2) {
    Y2 = Lo2;
  }
  return Y2;
}

long Sca_ck_koban_x(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  ulong Id;
  short D;
  short Xr;
  short Xl;
  short W;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Xr = W + pSd->X - (D >> 1);
  Xl = pSd->X + (D >> 1);
  Id = (pPos->vx - Xr & 0x80000000) >> 30;
  Id |= (ulong)(pPos->vx - Xl) >> 31;
  switch (Id) {
  case 0:
    ((SCA_DATA *)Tmp_Scd)->X2 = pSd->X2;
    ((SCA_DATA *)Tmp_Scd)->X = pSd->X2 - D;
    ((SCA_DATA *)Tmp_Scd)->Z2 = pSd->Z2;
    ((SCA_DATA *)Tmp_Scd)->Z = pSd->Z;
    {
      long L;
      long R;
      long Dz;
      long Dx;

      L = (((SCA_DATA *)Tmp_Scd)->X2 - ((SCA_DATA *)Tmp_Scd)->X) >> 1;
      R = L;
      Dx = pPos->vx - (((SCA_DATA *)Tmp_Scd)->X + L);
      Dz = pPos->vz - (((SCA_DATA *)Tmp_Scd)->Z + L);
      L = SquareRoot0(Dx * Dx + Dz * Dz);
      if (R > L) {
        return (short)(pSd->Floor >> 16);
      }
      return Def;
    }
  case 2:
    return (short)(pSd->Floor >> 16);
  case 3:
    ((SCA_DATA *)Tmp_Scd)->X2 = pSd->X + D;
    ((SCA_DATA *)Tmp_Scd)->X = pSd->X;
    ((SCA_DATA *)Tmp_Scd)->Z2 = pSd->Z2;
    ((SCA_DATA *)Tmp_Scd)->Z = pSd->Z;
    {
      long L;
      long R;
      long Dz;
      long Dx;

      L = (((SCA_DATA *)Tmp_Scd)->X2 - ((SCA_DATA *)Tmp_Scd)->X) >> 1;
      R = L;
      Dx = pPos->vx - (((SCA_DATA *)Tmp_Scd)->X + L);
      Dz = pPos->vz - (((SCA_DATA *)Tmp_Scd)->Z + L);
      L = SquareRoot0(Dx * Dx + Dz * Dz);
      if (R > L) {
        return (short)(pSd->Floor >> 16);
      }
      return Def;
    }
  }
  return 0;
}

long Sca_ck_koban_z(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  ulong Id;
  short W;
  short Zr;
  short Zl;
  short D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  Zr = D + pSd->Z - (W >> 1);
  Zl = pSd->Z + (W >> 1);
  Id = (pPos->vz - Zr & 0x80000000) >> 30;
  Id |= (ulong)(pPos->vz - Zl) >> 31;
  switch (Id) {
  case 0:
    ((SCA_DATA *)Tmp_Scd)->Z2 = pSd->Z2;
    ((SCA_DATA *)Tmp_Scd)->Z = pSd->Z2 - W;
    ((SCA_DATA *)Tmp_Scd)->X2 = pSd->X2;
    ((SCA_DATA *)Tmp_Scd)->X = pSd->X;
    {
      long L;
      long R;
      long Dz;
      long Dx;

      L = (((SCA_DATA *)Tmp_Scd)->X2 - ((SCA_DATA *)Tmp_Scd)->X) >> 1;
      R = L;
      Dx = pPos->vx - (((SCA_DATA *)Tmp_Scd)->X + L);
      Dz = pPos->vz - (((SCA_DATA *)Tmp_Scd)->Z + L);
      L = SquareRoot0(Dx * Dx + Dz * Dz);
      if (R > L) {
        return (short)(pSd->Floor >> 16);
      }
      return Def;
    }
  case 2:
    return (short)(pSd->Floor >> 16);
  case 3:
    ((SCA_DATA *)Tmp_Scd)->Z2 = pSd->Z + W;
    ((SCA_DATA *)Tmp_Scd)->Z = pSd->Z;
    ((SCA_DATA *)Tmp_Scd)->X2 = pSd->X2;
    ((SCA_DATA *)Tmp_Scd)->X = pSd->X;
    {
      long L;
      long R;
      long Dz;
      long Dx;

      L = (((SCA_DATA *)Tmp_Scd)->X2 - ((SCA_DATA *)Tmp_Scd)->X) >> 1;
      R = L;
      Dx = pPos->vx - (((SCA_DATA *)Tmp_Scd)->X + L);
      Dz = pPos->vz - (((SCA_DATA *)Tmp_Scd)->Z + L);
      L = SquareRoot0(Dx * Dx + Dz * Dz);
      if (R > L) {
        return (short)(pSd->Floor >> 16);
      }
      return Def;
    }
  }
  return 0;
}

long Sca_ck_hishi(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long T;
  short Cx;
  short Cz;
  long Px;
  long Pz;
  short Area;
  short Z2;
  short X2;
  long W;
  long D;

  W = pSd->X2 - pSd->X;
  D = pSd->Z2 - pSd->Z;
  X2 = pSd->X2;
  Z2 = pSd->Z2;
  Px = pPos->vx;
  Pz = pPos->vz;
  Cx = pSd->X + (W >> 1);
  Cz = pSd->Z + (D >> 1);
  Area = ((Pz - Cz) & 0x80000000) >> 30;
  Area |= (ulong)(Px - Cx) >> 31;
  switch (Area) {
  case 0:
    T = (Cz - Z2) * (Px - Cx);
    T /= (X2 - Cx);
    if (T > Pz - Z2) {
      return (short)(pSd->Floor >> 16);
    }
    break;
  case 1:
    T = (Z2 - Cz) * (Px - pSd->X);
    T /= (Cx - pSd->X);
    if (T > Pz - Cz) {
      return (short)(pSd->Floor >> 16);
    }
    break;
  case 2:
    T = (Cz - pSd->Z) * (Px - Cx);
    T /= (X2 - Cx);
    if (T < Pz - pSd->Z) {
      return (short)(pSd->Floor >> 16);
    }
    break;
  case 3:
    T = (pSd->Z - Cz) * (Px - pSd->X);
    T /= (Cx - pSd->X);
    if (T < Pz - Cz) {
      return (short)(pSd->Floor >> 16);
    }
    break;
  }
  return Def;
}

long Sca_ck_cone(SCA_DATA *pSd, VECTOR *pPos, long Flg, long Def) {
  long R;
  long Dx;
  long Dz;
  long L;
  short Top;
  long R2;
  short H;

  Top = pSd->Floor >> 16;
  H = Top - (char)(pSd->Floor & 0xFF) * -1800;
  R = (pSd->X2 - pSd->X) >> 1;
  R2 = R;
  Dx = pPos->vx - (pSd->X + R);
  Dz = pPos->vz - (pSd->Z + R);
  L = SquareRoot0(Dx * Dx + Dz * Dz);
  R -= L;
  if (R > 0) {
    return Top - H * L / R2;
  }
  return Def;
}

ulong Sca_ck_line(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg) {
  VECTOR V1;
  VECTOR V2;
  SCA_DATA *pEnd;
  long Area1;
  long Area2;
  ulong Q1;
  ulong Q2;
  SCA_DATA *pSd;
  VECTOR *pP1;
  VECTOR *pP2;
  long Ret;
  long Dx;
  long Dz;
  long Max;
  long Min;
  SCA_WORK *pW;

  pSd = G.pRoom->pSca;
  pEnd = pSd + *(short *)G.pRoom->pSca;
  Ret = 0;
  pP1 = &V1;
  pP2 = &V2;
  pW = &Sca_work;
  pW->pHit_work = 0;
  pW->pHit_work2 = 0;
  if (*(short *)G.pRoom->pSca == 0) {
    return 0;
  }
  if ((pV1->vx >> 1) == (pV2->vx >> 1) && (pV1->vz >> 1) == (pV2->vz >> 1)) {
    return 0;
  }
  Area1 = Sca_get_area((short)pV1->vx, (short)pV1->vz);
  Area2 = Sca_get_area((short)pV2->vx, (short)pV2->vz);
  if (Area1 != Area2) {
    Area1 = 0xFF;
  }
  if (!(Flg & 4)) {
    while (++pSd != pEnd && Ret == 0) {
      if (!(pSd->Id & Att)) {
        continue;
      }
      if ((pSd->Id & 0xF) == 0xB) {
        continue;
      }
      if (!(pSd->Type & Area1)) {
        continue;
      }
      if (pSd->Type & SCAT_TURNED) {
        Dx = pV1->vx - pSd->X;
        Dz = pV1->vz - pSd->Z;
        pP1->vx = ((Dx - Dz) * 0xB5) >> 8;
        pP1->vz = ((Dx + Dz) * 0xB5) >> 8;
        pP1->vx += pSd->X;
        pP1->vz += pSd->Z;
        Dx = pV2->vx - pSd->X;
        Dz = pV2->vz - pSd->Z;
        pP2->vx = ((Dx - Dz) * 0xB5) >> 8;
        pP2->vz = ((Dx + Dz) * 0xB5) >> 8;
        pP2->vx += pSd->X;
        pP2->vz += pSd->Z;
      } else {
        pP1->vx = pV1->vx;
        pP1->vz = pV1->vz;
        pP2->vx = pV2->vx;
        pP2->vz = pV2->vz;
      }
      pP1->vy = pV1->vy;
      pP2->vy = pV2->vy;
      Max = pP1->vx > pP2->vx ? pP1->vx : pP2->vx;
      Min = pP1->vx < pP2->vx ? pP1->vx : pP2->vx;
      if (Min > pSd->X2) {
        continue;
      }
      if (Max < pSd->X) {
        continue;
      }
      Max = pP1->vz > pP2->vz ? pP1->vz : pP2->vz;
      Min = pP1->vz < pP2->vz ? pP1->vz : pP2->vz;
      if (Min > pSd->Z2) {
        continue;
      }
      if (Max < pSd->Z) {
        continue;
      }
      if (Flg & 1) {
        Max = pP1->vy > pP2->vy ? pP1->vy : pP2->vy;
        Min = pP1->vy < pP2->vy ? pP1->vy : pP2->vy;
        if (Max < (short)(pSd->Floor >> 16)) {
          continue;
        }
        if (Min > (char)(pSd->Floor & 0xFF) * -1800) {
          continue;
        }
      }
      Q1 = ((pP1->vx >> 1) << 16) | (ushort)(pP1->vz >> 1);
      Q2 = ((pP2->vx >> 1) << 16) | (ushort)(pP2->vz >> 1);
      Ret = ((long (*)(ulong, ulong, SCA_DATA *))Sca_ck_line_tbl[pSd->Id & 0xF])(Q1, Q2, pSd);
      if (!(Flg & 1)) {
        continue;
      }
      if ((pSd->Id & 0xF) == 6) {
        if (Ret == 2) {
          Ret = 0;
          continue;
        }
        if (Ret == 0) {
          continue;
        }
        Ret = Sca_ck_line_naname_xy(pP1, pP2, pSd);
        if (Ret == 0) {
          continue;
        }
        Ret = Sca_ck_line_naname_yz(pP1, pP2, pSd);
      } else {
        if (Ret == 0) {
          continue;
        }
        Ret = Sca_ck_line_xy(pP1, pP2, pSd);
        if (Ret == 0) {
          continue;
        }
        Ret = Sca_ck_line_yz(pP1, pP2, pSd);
      }
    }
    if (!(Flg & 2)) {
      return Ret;
    }
  }
  return Sca_ck_line_oba(pV1, pV2, Att, Flg);
}

ulong Sca_ck_line_oba(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg) {
  SCA_DATA *pSd;
  SCA_DATA *pEnd;
  SCA_DATA *pTop;
  long Ret;
  SCA_WORK *pW;
  ulong P0;
  ulong P1;
  SCA_OM *pOa;

  pSd = G.pRoom->pSca;
  pEnd = pSd + *(short *)G.pRoom->pSca;
  pTop = G.pRoom->pSca;
  Ret = 0;
  pW = &Sca_work;
  if (*(short *)G.pRoom->pSca == 0) {
    return 0;
  }
  P0 = ((pV1->vx >> 1) << 16) | (ushort)(pV1->vz >> 1);
  P1 = ((pV2->vx >> 1) << 16) | (ushort)(pV2->vz >> 1);
  for (pOa = (SCA_OM *)((char *)&Oba_work + 8), pSd = &pOa->Sd; pSd->Floor != 0xFFFFFFFF && Ret == 0;
       pOa++, pSd = &pOa->Sd) {
    if (pSd->Id & Att) {
      if ((pOa->pOm[1] & 7) == 0) {
        pSd = (SCA_DATA *)Tmp_Scd;
        Oba_box_set((OM_ATD *)pOa->pOm, (OM_HIT *)pSd);
      }
      Ret = ((long (*)(ulong, ulong, SCA_DATA *))Sca_ck_line_tbl[pSd->Id & 0xF])(P0, P1, pSd);
      if (!(Flg & 1)) {
        if (Ret != 0) {
          if (pOa->At_type < 3) {
            pW->pHit_work = *(ulong *)(pOa->pOm + 4);
            pW->pHit_work2 = 0;
          } else {
            pW->pHit_work2 = *(ulong *)(pOa->pOm + 4);
            pW->pHit_work = 0;
          }
        }
      } else if (Ret != 0) {
        Ret = Sca_ck_line_xy(pV1, pV2, pSd);
        if (Ret != 0) {
          Ret = Sca_ck_line_yz(pV1, pV2, pSd);
          if (Ret != 0) {
            if (pOa->At_type < 3) {
              pW->pHit_work = *(ulong *)(pOa->pOm + 4);
              pW->pHit_work2 = 0;
            } else {
              pW->pHit_work2 = *(ulong *)(pOa->pOm + 4);
              pW->pHit_work = 0;
            }
          }
        }
      }
    }
  }
  return Ret;
}

ulong Sca_ck_line_non(void) {
  return 0;
}

long Sca_ck_line_line(long P0, long P1, SCA_DATA *pSd) {
  long A;
  long B;
  long Ret;
  long Side[2];

  A = ((pSd->X >> 1) << 16) | (ushort)(pSd->Z >> 1);
  B = ((pSd->X2 >> 1) << 16) | (ushort)(pSd->Z2 >> 1);
  gte_NormalClip(P0, A, B, &Side[0]);
  gte_NormalClip(P1, A, B, &Side[1]);
  if (!((Side[0] ^ Side[1]) & 0x80000000)) {
    Ret = 0;
  } else {
    gte_NormalClip(A, P0, P1, &Side[0]);
    gte_NormalClip(B, P0, P1, &Side[1]);
    if (!((Side[0] ^ Side[1]) & 0x80000000)) {
      Ret = 0;
    } else {
      Ret = 1;
    }
  }
  return Ret;
}

static inline long Sca_ck_cross(ulong P0, ulong P1, long A, long B) {
  long Side[2];
  long Ret;

  gte_NormalClip(P0, A, B, &Side[0]);
  gte_NormalClip(P1, A, B, &Side[1]);
  if (!((Side[0] ^ Side[1]) & 0x80000000)) {
    Ret = 0;
  } else {
    gte_NormalClip(A, P0, P1, &Side[0]);
    gte_NormalClip(B, P0, P1, &Side[1]);
    if (!((Side[0] ^ Side[1]) & 0x80000000)) {
      Ret = 0;
    } else {
      Ret = 1;
    }
  }
  return Ret;
}

static inline long Sca_ck_cross2(ulong P0, ulong P1, long A, long B) {
  long S0;
  long S1;
  long Ret;

  gte_NormalClip(P0, A, B, &S0);
  gte_NormalClip(P1, A, B, &S1);
  if (!((S0 ^ S1) & 0x80000000)) {
    Ret = 0;
  } else {
    gte_NormalClip(A, P0, P1, &S0);
    gte_NormalClip(B, P0, P1, &S1);
    if (!((S0 ^ S1) & 0x80000000)) {
      Ret = 0;
    } else {
      Ret = 1;
    }
  }
  return Ret;
}

long Sca_ck_line_circle(ulong P0, ulong P1, SCA_DATA *pSd) {
  long L2[2];
  long Dz;
  long Dx;
  long R;
  long X;
  long L;
  long Z;
  long A;
  long B;
  long Ex;
  long Ez;
  long Q;

  X = pSd->X >> 1;
  R = pSd->X2 >> 1;
  Z = pSd->Z >> 1;
  R = (R - X) >> 1;
  X += R;
  Z += R;
  Dx = (short)(P0 >> 16) - (short)(P1 >> 16);
  Dz = (short)(P1 & 0xFFFF) - (short)(P0 & 0xFFFF);
  L = SquareRoot0(Dz * Dz + Dx * Dx);
  Dz *= R;
  Dx *= R;
  if (L == 0) {
    L = 1;
  }
  Dz /= L;
  Dx /= L;
  A = ((X + Dz) << 16) | (ushort)(Z + Dx);
  B = ((X - Dz) << 16) | (ushort)(Z - Dx);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  X = (short)(P1 >> 16);
  R = (short)(P1 & 0xFFFF);
  Q = (pSd->X2 - pSd->X) >> 2;
  Ex = X - ((pSd->X >> 1) + Q);
  Ez = R - ((pSd->Z >> 1) + Q);
  if (Ex != 0 || Ez != 0) {
    L2[0] = SquareRoot0(Ex * Ex + Ez * Ez);
    if (Q > L2[0]) {
      return 1;
    }
  }
  return 0;
}

long Sca_ck_line_slope(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  long *p[2];
  long A;
  long B;
  long Type;
  long X0;
  long Z0;
  long X1;
  long Z1;

  p[1] = Buf0;
  p[0] = Buf1;
  Type = pSd->Type;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  A = (X0 << 16) | (ushort)Z0;
  B = (X0 << 16) | (ushort)Z1;
  if (Type & SCAT_SIDE_X) {
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  A = (X1 << 16) | (ushort)Z1;
  if (Type & SCAT_SIDE_Z2) {
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  B = (X1 << 16) | (ushort)Z0;
  if (Type & SCAT_SIDE_X2) {
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  A = (X0 << 16) | (ushort)Z0;
  if (Type & SCAT_SIDE_Z) {
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  return 0;
}

long Sca_ck_line_box(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  long *p[2];
  long A;
  long B;
  long Ret0;
  long Ret1;
  long X0;
  long X1;
  long Z0;
  long Z1;

  p[1] = Buf0;
  p[0] = Buf1;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  A = (X0 << 16) | (ushort)Z1;
  B = (X1 << 16) | (ushort)Z0;
  {
  long S0[2];
  gte_NormalClip(P0, A, B, &S0[0]);
  gte_NormalClip(P1, A, B, &S0[1]);
  if (!((S0[0] ^ S0[1]) & 0x80000000)) {
    Ret0 = 0;
  } else {
    gte_NormalClip(A, P0, P1, &S0[0]);
    gte_NormalClip(B, P0, P1, &S0[1]);
    if (!((S0[0] ^ S0[1]) & 0x80000000)) {
      Ret0 = 0;
    } else {
      Ret0 = 1;
    }
  }
  }
  if (Ret0) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Z0;
  B &= 0xFFFF0000;
  B |= (ushort)Z1;
  {
  long S1[2];
  gte_NormalClip(P0, A, B, &S1[0]);
  gte_NormalClip(P1, A, B, &S1[1]);
  if (!((S1[0] ^ S1[1]) & 0x80000000)) {
    Ret1 = 0;
  } else {
    gte_NormalClip(A, P0, P1, &S1[0]);
    gte_NormalClip(B, P0, P1, &S1[1]);
    if (!((S1[0] ^ S1[1]) & 0x80000000)) {
      Ret1 = 0;
    } else {
      Ret1 = 1;
    }
  }
  }
  if (Ret1) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_koban_x(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  long *p[2];
  long A;
  long B;
  long X0;
  long Z0;
  long X1;
  long Z1;
  long Q;

  p[1] = Buf0;
  p[0] = Buf1;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  Q = (pSd->Z2 - pSd->Z) >> 2;
  A = (X0 << 16) | (ushort)(Z0 + Q);
  B = (X1 << 16) | (ushort)(Z0 + Q);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A = (ushort)Z0 | ((X0 + Q) << 16);
  B = (ushort)Z1 | ((X1 - Q) << 16);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Z1;
  B &= 0xFFFF0000;
  B |= (ushort)Z0;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_koban_z(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  long *p[2];
  long A;
  long B;
  long X0;
  long X1;
  long Z0;
  long Z1;
  long Q;

  p[1] = Buf0;
  p[0] = Buf1;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  Q = (pSd->X2 - pSd->X) >> 2;
  A = (ushort)Z0 | ((X0 + Q) << 16);
  B = (ushort)Z1 | ((X0 + Q) << 16);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A = (X0 << 16) | (ushort)(Z0 + Q);
  B = (X1 << 16) | (ushort)(Z1 - Q);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF;
  A |= X1 << 16;
  B &= 0xFFFF;
  B |= X0 << 16;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_hishi(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  long *p[2];
  long A;
  long B;
  long X0;
  long Z0;
  long X1;
  long Z1;
  long Hx;
  long Hz;

  p[1] = Buf0;
  p[0] = Buf1;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  Hx = (X1 - X0) >> 1;
  Hz = (Z1 - Z0) >> 1;
  A = (ushort)Z0 | ((X0 + Hx) << 16);
  B = (ushort)Z1 | ((X0 + Hx) << 16);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A = (X0 << 16) | (ushort)(Z0 + Hz);
  B = (X1 << 16) | (ushort)(Z0 + Hz);
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_naname(ulong P0, ulong P1, SCA_DATA *pSd) {
  long Buf0[4];
  long Buf1[4];
  ulong p[3];
  long A;
  long B;
  long D;
  long X0;
  long X1;
  long Z0;
  long Z1;

  p[2] = pSd->Type;
  D = pSd->Id & 0x30;
  p[1] = (ulong)Buf0;
  p[0] = (ulong)Buf1;
  X0 = pSd->X >> 1;
  X1 = pSd->X2 >> 1;
  Z0 = pSd->Z >> 1;
  Z1 = pSd->Z2 >> 1;
  if (D & 0x20) {
    A = (X0 << 16) | (ushort)Z0;
    B = (X1 << 16) | (ushort)Z0;
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  } else {
    A = (X0 << 16) | (ushort)Z1;
    B = (X1 << 16) | (ushort)Z1;
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  if (D & 0x10) {
    A = (X0 << 16) | (ushort)Z0;
    B = (X0 << 16) | (ushort)Z1;
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  } else {
    A = (X1 << 16) | (ushort)Z0;
    B = (X1 << 16) | (ushort)Z1;
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 1;
    }
  }
  if (D == 0 || D == 0x30) {
    A = (X0 << 16) | (ushort)Z1;
    B = (X1 << 16) | (ushort)Z0;
    if (Sca_ck_cross(P0, P1, A, B)) {
      return 2;
    }
  } else {
    A = (X0 << 16) | (ushort)Z0;
    B = (X1 << 16) | (ushort)Z1;
    if (Sca_ck_cross2(P0, P1, A, B)) {
      return 2;
    }
  }
  return 0;
}

long Sca_ck_line_xy(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd) {
  long Tk[2];
  ulong A;
  ulong B;
  ulong P0;
  ulong P1;
  long X;
  long Lo;
  long X1;
  long Y1;
  long X2;
  long Y2;
  long Xr;
  long Hi;

  Tk[1] = pSd->Type;
  Tk[0] = pSd->Id & 0xF;
  X1 = pV1->vx;
  Y1 = pV1->vy;
  X2 = pV2->vx;
  Y2 = pV2->vy;
  X1 >>= 1;
  Y1 >>= 1;
  X2 >>= 1;
  Y2 >>= 1;
  P0 = (X1 << 16) | (ushort)Y1;
  P1 = (X2 << 16) | (ushort)Y2;
  X = pSd->X >> 1;
  Xr = pSd->X2 >> 1;
  Lo = ((char)(pSd->Floor & 0xFF) * -1800) >> 1;
  Hi = (short)(pSd->Floor >> 16) >> 1;
  if (Tk[0] > 8) {
    Hi += 900;
    if (!(pSd->Id & 0x20)) {
      if (pSd->Id & 0x10) {
        A = (X << 16) | (ushort)Lo;
        B = (X << 16) | (ushort)Hi;
        if (Sca_ck_cross(P0, P1, A, B)) {
          return 1;
        }
        A &= 0xFFFF;
        A |= Xr << 16;
        if (Sca_ck_cross(P0, P1, A, B)) {
          return 1;
        }
      } else {
        A = (Xr << 16) | (ushort)Lo;
        B = (Xr << 16) | (ushort)Hi;
        if (Sca_ck_cross2(P0, P1, A, B)) {
          return 1;
        }
        A &= 0xFFFF;
        A |= X << 16;
        if (Sca_ck_cross2(P0, P1, A, B)) {
          return 1;
        }
      }
      A = (X << 16) | (ushort)Lo;
      B = (Xr << 16) | (ushort)Lo;
      if (Sca_ck_cross2(P0, P1, A, B)) {
        return 1;
      }
    }
    return 0;
  }
  if (X1 >= X && X2 >= X && X1 <= Xr && X2 <= Xr && Y1 >= Hi && Y2 >= Hi && Y1 <= Lo && Y2 <= Lo) {
    return 1;
  }
  A = (X << 16) | (ushort)Lo;
  B = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF;
  A |= Xr << 16;
  B &= 0xFFFF;
  B |= Xr << 16;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Lo;
  B &= 0xFFFF0000;
  B |= (ushort)Lo;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_yz(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd) {
  long Tk[2];
  ulong A;
  ulong B;
  ulong P0;
  ulong P1;
  long Z;
  long Lo;
  long Z1;
  long Y1;
  long Z2;
  long Y2;
  long Zr;
  long Hi;

  Tk[1] = pSd->Type;
  Tk[0] = pSd->Id & 0xF;
  Z1 = pV1->vz;
  Y1 = pV1->vy;
  Z2 = pV2->vz;
  Y2 = pV2->vy;
  Z1 >>= 1;
  Y1 >>= 1;
  Z2 >>= 1;
  Y2 >>= 1;
  P0 = (Z1 << 16) | (ushort)Y1;
  P1 = (Z2 << 16) | (ushort)Y2;
  Z = pSd->Z >> 1;
  Zr = pSd->Z2 >> 1;
  Lo = ((char)(pSd->Floor & 0xFF) * -1800) >> 1;
  Hi = (short)(pSd->Floor >> 16) >> 1;
  if (Tk[0] > 8) {
    Hi += 900;
    if (pSd->Id & 0x20) {
      if (pSd->Id & 0x10) {
        A = (Z << 16) | (ushort)Lo;
        B = (Z << 16) | (ushort)Hi;
        if (Sca_ck_cross(P0, P1, A, B)) {
          return 1;
        }
        A = (Zr << 16) | (ushort)Lo;
        if (Sca_ck_cross(P0, P1, A, B)) {
          return 1;
        }
      } else {
        A = (Zr << 16) | (ushort)Lo;
        B = (Zr << 16) | (ushort)Hi;
        if (Sca_ck_cross2(P0, P1, A, B)) {
          return 1;
        }
        A = (Z << 16) | (ushort)Lo;
        if (Sca_ck_cross2(P0, P1, A, B)) {
          return 1;
        }
      }
      A = (Z << 16) | (ushort)Lo;
      B = (Zr << 16) | (ushort)Lo;
      if (Sca_ck_cross2(P0, P1, A, B)) {
        return 1;
      }
    }
    return 0;
  }
  if (Z1 >= Z && Z2 >= Z && Z1 <= Zr && Z2 <= Zr && Y1 >= Hi && Y2 >= Hi && Y1 <= Lo && Y2 <= Lo) {
    return 1;
  }
  A = (Z << 16) | (ushort)Lo;
  B = (Z << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF;
  A |= Zr << 16;
  B &= 0xFFFF;
  B |= Zr << 16;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A = (Z << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Lo;
  B &= 0xFFFF0000;
  B |= (ushort)Lo;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_naname_xy(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd) {
  ulong Tk[2];
  ulong A;
  ulong B;
  ulong P0;
  ulong P1;
  long X;
  long Lo;
  long X1;
  long Y1;
  long X2;
  long Y2;
  long Xr;
  long Hi;

  Tk[1] = pSd->Type;
  Tk[0] = pSd->Id & 0xF;
  X1 = pV1->vx;
  Y1 = pV1->vy;
  X2 = pV2->vx;
  Y2 = pV2->vy;
  X1 >>= 1;
  Y1 >>= 1;
  X2 >>= 1;
  Y2 >>= 1;
  P0 = (X1 << 16) | (ushort)Y1;
  P1 = (X2 << 16) | (ushort)Y2;
  X = pSd->X >> 1;
  Xr = pSd->X2 >> 1;
  Lo = ((char)(pSd->Floor & 0xFF) * -1800) >> 1;
  Hi = (short)(pSd->Floor >> 16) >> 1;
  if (X1 >= X && X2 >= X && X1 <= Xr && X2 <= Xr && Y1 >= Hi && Y2 >= Hi && Y1 <= Lo && Y2 <= Lo) {
    return 1;
  }
  A = (X << 16) | (ushort)Lo;
  B = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF;
  A |= Xr << 16;
  B &= 0xFFFF;
  B |= Xr << 16;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Lo;
  B &= 0xFFFF0000;
  B |= (ushort)Lo;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

long Sca_ck_line_naname_yz(VECTOR *pV1, VECTOR *pV2, SCA_DATA *pSd) {
  ulong Tk[2];
  ulong A;
  ulong B;
  ulong P0;
  ulong P1;
  long X;
  long Lo;
  long X1;
  long Y1;
  long X2;
  long Y2;
  long Xr;
  long Hi;

  Tk[1] = pSd->Type;
  Tk[0] = pSd->Id & 0xF;
  X1 = pV1->vz;
  Y1 = pV1->vy;
  X2 = pV2->vz;
  Y2 = pV2->vy;
  X1 >>= 1;
  Y1 >>= 1;
  X2 >>= 1;
  Y2 >>= 1;
  P0 = (X1 << 16) | (ushort)Y1;
  P1 = (X2 << 16) | (ushort)Y2;
  X = pSd->Z >> 1;
  Xr = pSd->Z2 >> 1;
  Lo = ((char)(pSd->Floor & 0xFF) * -1800) >> 1;
  Hi = (short)(pSd->Floor >> 16) >> 1;
  if (X1 >= X && X2 >= X && X1 <= Xr && X2 <= Xr && Y1 >= Hi && Y2 >= Hi && Y1 <= Lo && Y2 <= Lo) {
    return 1;
  }
  A = (X << 16) | (ushort)Lo;
  B = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF;
  A |= Xr << 16;
  B &= 0xFFFF;
  B |= Xr << 16;
  if (Sca_ck_cross(P0, P1, A, B)) {
    return 1;
  }
  A = (X << 16) | (ushort)Hi;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  A &= 0xFFFF0000;
  A |= (ushort)Lo;
  B &= 0xFFFF0000;
  B |= (ushort)Lo;
  if (Sca_ck_cross2(P0, P1, A, B)) {
    return 1;
  }
  return 0;
}

void Sca_search(ulong Area, long Mask, ulong Level) {
  SCA_DATA *pSd;
  SCA_DATA **pList;
  ulong n;
  GAME_WORK *pG;
  SCA_DATA *pEnd;

  n = 0;
  pG = &G;
  pList = (SCA_DATA **)pG->pSca_hit_data;
  *pList = 0;
  pSd = pG->pRoom->pSca;
  pEnd = pSd + *(short *)G.pRoom->pSca;
  if (*(short *)G.pRoom->pSca) {
  next:
    if (++pSd != pEnd) {
    loop:
      if (!(pSd->Type & Area)) {
        goto next;
      }
      if (!(pSd->Id & Mask)) {
        goto next;
      }
      if (Level < (char)(pSd->Floor & 0xFF)) {
        goto next;
      }
      if (Level > (char)((pSd->Floor & 0xFF00) >> 8)) {
        goto next;
      }
      *pList = pSd;
      *++pList = 0;
      n++;
      if (n == 32) {
        return;
      }
      if (++pSd != pEnd) {
        goto loop;
      }
    }
  }
}

ushort Sca_get_dir(VECTOR *pPos, SCA_DATA *pT_xz) {
  VECTOR V;
  VECTOR *pV;
  ulong Flg;
  long Tmp;
  long Dx;
  long Dz;

  pV = &V;
  Flg = 0;
  if (pT_xz->Type & SCAT_TURNED) {
    Dx = pPos->vx - pT_xz->X;
    Dz = pPos->vz - pT_xz->Z;
    pV->vx = ((Dx - Dz) * 181) >> 8;
    pV->vz = ((Dx + Dz) * 181) >> 8;
    pV->vx += pT_xz->X;
    pV->vz += pT_xz->Z;
  } else {
    pV->vx = pPos->vx;
    pV->vz = pPos->vz;
  }
  Tmp = (pT_xz->Z2 - pT_xz->Z) * (pV->vx - pT_xz->X) / (pT_xz->X2 - pT_xz->X);
  if (pV->vz - pT_xz->Z > Tmp) {
    Flg |= 2;
    if (-Tmp < pV->vz - pT_xz->Z2) {
      Flg |= 1;
    }
  } else {
    if (-Tmp > pV->vz - pT_xz->Z2) {
      Flg |= 1;
    }
  }
  return Flg;
}

static inline ushort Sca_get_dir_at(OM_ATD *pAt, SCA_DATA *pT_xz) {
  VECTOR V;
  VECTOR *pV;
  ulong Flg;
  long Tmp;
  long Dx;
  long Dz;

  pV = &V;
  Flg = 0;
  if (pT_xz->Type & SCAT_TURNED) {
    Dx = pAt->Pos_x - pT_xz->X;
    Dz = pAt->Pos_z - pT_xz->Z;
    pV->vx = ((Dx - Dz) * 181) >> 8;
    pV->vz = ((Dx + Dz) * 181) >> 8;
    pV->vx += pT_xz->X;
    pV->vz += pT_xz->Z;
  } else {
    pV->vx = pAt->Pos_x;
    pV->vz = pAt->Pos_z;
  }
  Tmp = (pT_xz->Z2 - pT_xz->Z) * (pV->vx - pT_xz->X) / (pT_xz->X2 - pT_xz->X);
  if (pV->vz - pT_xz->Z > Tmp) {
    Flg |= 2;
    if (-Tmp < pV->vz - pT_xz->Z2) {
      Flg |= 1;
    }
  } else {
    if (-Tmp > pV->vz - pT_xz->Z2) {
      Flg |= 1;
    }
  }
  return Flg;
}

ulong Sca_climb_width_ck(OM_ATD *pAt, SCA_DATA *pT_xz) {
  long Dir;
  long P;
  long Lo;
  long Hi;
  long W;
  long A;
  long B;

  Dir = Sca_get_dir_at(pAt, pT_xz);
  if (Dir & 1) {
    Lo = pT_xz->X;
    Hi = pT_xz->X2;
    W = pAt->At_w;
    A = Lo + W;
    B = Hi - W;
    P = pAt->Pos_x;
  } else {
    Lo = pT_xz->Z;
    Hi = pT_xz->Z2;
    W = pAt->At_w;
    A = Lo + W;
    B = Hi - W;
    P = pAt->Pos_z;
  }
  if (P < A) {
    return 0;
  }
  if (P > B) {
    return 0;
  }
  return 1;
}
