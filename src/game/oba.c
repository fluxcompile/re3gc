/* Enemy-to-enemy collision: the list of collision blocks (ENEMY_WORK+0x80). */
#include "types.h"
#include "om_work.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sys_flg.h"
#include "libgte.h"
#include "sca.h"
#include "room.h"
#include "em_func.h"
#include "sub.h"
#include "joint.h"
#include "msl_func.h"
#include "om.h"

typedef struct OM_ATD_HEAD {
  OM_ATD *pTop;          /* 0x00 */
  OM_ATD *pLast;         /* 0x04 */
  OM_HIT Hit[60];        /* 0x08: built each frame, Floor -1 after the last */
} OM_ATD_HEAD;

#define EM_AT(pEm) ((OM_ATD *)&(pEm)->At_no)

long Oba_init(void);
uchar Oba_add(OM_ATD *pAt, long No);
long Em_no_get(ENEMY_WORK *pEm);
long Oba_ck_all(OM_ATD *pAt, OM_HIT *pHit);
long Oba_move(void);
long Oba_set_ground(OM_ATD *pAt);
OM_HIT *Oba_climb_set(OM_ATD *pAt, OM_HIT *pHit);
void Oba_climb_step_set(OM_ATD *pAt, OM_HIT *pHit, long n);
void Oba_set_ofs(OM_ATD *pAt);
void Oba_pos_reset(OM_ATD *pAt);
void Oba_area_set(OM_ATD *pAt, OM_HIT *pHit);
ulong Oma_obj_ck_all(void *pPos, ENEMY_WORK *pEm);
ulong Oba_ck_only(long *pPos, ENEMY_WORK *pEm, ENEMY_WORK *pEm2);
long Oba_ck_em(ENEMY_WORK *pEm, long w, ulong t, OM_ATD *pAt);
void Oba_climb_ck(OM_ATD *pAt, OM_HIT *pHit, long a, long n);
void Oba_box_set(OM_ATD *pAt, OM_HIT *pHit);
long Oba_ck_om(ENEMY_WORK *pEm, long w, ulong t, OM_ATD *pAt);

unsigned long Oba_att_tbl[] = {
    0x00008000, 0x00000800, 0x00000200, 0x00004000, 0x00004000, 0x00000000
};

OM_ATD *Oba_list[64];

OM_ATD_HEAD Oba_work;

long Oba_init(void) {
  ENEMY_WORK *pPl;
  OM_ATD *pAt;

  pPl = PL;
  pAt = (OM_ATD *)&pPl->At_no;
  Oba_work.pTop = Oba_work.pLast = 0;
  Oba_work.Hit[0].Floor = -1;
  pAt->pEm = pPl;
  pAt->Old_w = pAt->Old_d = pAt->At_w = pAt->At_d = 450;
  pAt->At_h = 2800;
  pAt->Ofs_x = 0;
  pAt->Ofs_y = 0;
  pAt->Ofs_z = 0;
  pAt->At_flg = 0;
  pAt->At_type = 0;
  Oba_add((OM_ATD *)&pPl->At_no, 0);
  return 0;
}

uchar Oba_add(OM_ATD *pAt, long No) {
  OM_ATD *p;
  long i;
  long j;

  i = 1;
  for (p = Oba_work.pTop; p != 0; p = p->pNext) {
    if (p == pAt) {
      return 0;
    }
  }
  pAt->pNext = 0;
  pAt->pSca_hit_data = 0;
  pAt->unk2A = 0;
  pAt->unk2C = 0;
  if (No != 0) {
    pAt->No = No;
  } else {
    do {
      j = i;
      for (p = Oba_work.pTop; p != 0; p = p->pNext) {
        if (p->No == i) {
          i++;
          break;
        }
      }
    } while (i != j);
    pAt->No = i;
  }
  pAt->Sca_info = 0;
  if (Oba_work.pTop != 0) {
    p = Oba_work.pTop;
    Oba_work.pTop = pAt;
    pAt->pNext = p;
  } else {
    Oba_work.pLast = pAt;
    Oba_work.pTop = pAt;
  }
  Oba_pos_reset(pAt);
  pAt->Old_x = pAt->Pos_x;
  pAt->Old_y = pAt->Pos_y;
  pAt->Old_z = pAt->Pos_z;
  pAt->Old_w = pAt->At_w;
  pAt->Old_d = pAt->At_d;
  pAt->pSuper = 0;
  pAt->Slope = 8;
  if (pAt->At_type < 3) {
    pAt->Em_no = Em_no_get(pAt->pEm);
  }
  return pAt->No;
}

long Em_no_get(ENEMY_WORK *pEm) {
  long i;

  for (i = 0; i < 42; i++) {
    if (G.pEnemy[i] == pEm) {
      return i;
    }
  }
  return 0;
}

long Oba_ck_all(OM_ATD *pAt, OM_HIT *pHit) {
  ENEMY_WORK *pEm;
  OM_HIT *p;
  long x;
  long y;
  long t;
  long z;
  long dx;
  long dz;
  long i;

  i = 0;
  for (pAt = Oba_list[0]; pAt != 0; pAt = Oba_list[++i]) {
    pEm = pAt->pEm;
    for (pHit = Oba_work.Hit; pHit->pAt != pAt; pHit++) {
    }
    if (pAt->At_type < 5) {
      t = Oba_att_tbl[pAt->At_type];
      if (pAt->At_type < 3 && (pEm->Damage_cnt & DAMAGE_LOCK)) {
        pAt->Sca_info |= SCAF_DAMAGE;
      }
    } else {
      t = -1;
    }
    if (pAt->At_type < 3) {
      Oba_ck_em(pEm, pAt->At_w, t, pAt);
    } else {
      Om_ck_oba(pEm, pAt->At_w, t, pAt);
    }
    if (!(pAt->At_flg & ATF_NO_SCA)) {
      Sca_ck_hit(pEm, pAt->At_w, t, pAt);
    }
    if (pAt->At_type < 3) {
      Oba_ck_om(pEm, pAt->At_w, t, pAt);
    }
    pAt->Sca_info |= SCAF_CHECKED;
    if (pAt->Sca_info & SCAF_UNDO) {
      x = pAt->Old_x;
      y = pAt->Old_y;
      z = pAt->Old_z;
      pAt->Pos_x = x;
      pAt->Pos_y = y;
      pAt->Pos_z = z;
      x = pAt->pEm->Old_x;
      y = pAt->pEm->Old_z;
      pAt->pEm->Pos_x = x;
      pAt->pEm->Pos_z = y;
      if (pAt->At_type < 3) {
        pEm->Base_pos_x = x;
        pEm->Base_pos_z = y;
      }
      dx = 0;
      dz = 0;
    } else {
      dx = pEm->Pos_x - pEm->Old_x;
      dz = pEm->Pos_z - pEm->Old_z;
      x = pEm->Pos_x;
      y = pEm->Pos_z;
      z = pEm->Pos_y;
      pEm->Old_x = x;
      pEm->Old_z = y;
      pEm->Old_y = z;
      x = pAt->Pos_x;
      y = pAt->Pos_z;
      z = pAt->Pos_y;
      pAt->Old_x = x;
      pAt->Old_z = y;
      pAt->Old_y = z;
      pAt->Old_w = pAt->At_w;
      pAt->Old_d = pAt->At_d;
    }
    p = pHit;
    p->X0 += dx;
    p->X1 += dx;
    p->Z0 += dz;
    p->Z1 += dz;
  }
  return 0;
}

long Oba_move(void) {
  OM_ATD *pAt2;
  OM_ATD *pAt;
  OM_HIT *pHit;
  OM_HIT *p;
  ENEMY_WORK *pEm;
  OM_ATD *pTop;
  long n;
  long pass;
  OM_HIT *pHit0;
  long i;
  ENEMY_WORK *pEm2;
  long b;
  long a;

  i = i;
  pHit0 = pHit0;
  pass = pass;
  pTop = Oba_work.pTop;
  pHit0 = Oba_work.Hit;
  pAt = pTop;
  n = 0;
  pass = -1;
  do {
    for (pAt = Oba_work.pTop; pAt != 0; pAt = pAt->pNext) {
      pEm = pAt->pEm;
      if (pAt->No == 0 || !(pEm->Be_flg & BE_ACTIVE) || (pEm->Be_flg & BE_NO_DRAW) || (pEm->Be_flg & (BE_NO_SCA | BE_NO_OBA)) == (BE_NO_SCA | BE_NO_OBA)) {
        if (!(pAt->No & 0x80)) {
          continue;
        }
      }
      if (pass < 0) {
        if (pAt->At_type >= 3) {
          Oba_list[n++] = pAt;
        }
      } else {
        Oba_list[n++] = pAt;
      }
    }
  } while (++pass != 1);
  Oba_list[n] = 0;
  Oba_set_ofs(pTop);
  pHit = pHit0;
  pAt2 = pTop;
  i = 0;
  for (pAt2 = Oba_list[0]; pAt2 != 0; pAt2 = Oba_list[++i]) {
    pEm2 = pAt2->pEm;
    pAt2->Sca_info &= SCAF_CLIMB | SCAF_GROUND | SCAF_STAIRS;
    if (pAt2->At_type < 2 && (pEm2->Routine_0 == RT_DAMAGE || pEm2->Routine_0 == RT_EM_DAMAGE)) {
      pAt2->Sca_info &= ~SCAF_CLIMB;
    }
    a = pAt2->At_type;
    b = pAt2->Em_no;
    pHit->pAt = pAt2;
    pHit->At_type = a;
    pHit->Em_no = b;
    if (pAt2->At_flg & ATF_CLIMB) {
      pHit = Oba_climb_set(pAt2, pHit);
    } else {
      p = pHit;
      p->Id = 0xFE40;
      p->Type = SCAT_SIDE_MASK;
      p->Floor = 0;
      Oba_area_set(pAt2, p);
    }
    pHit++;
  }
  pHit->Floor = -1;
  Oba_ck_all(pTop, pHit0);
  Oba_set_ground(pTop);
  return 0;
}

long Oba_set_ground(OM_ATD *pAt) {
  VECTOR *pV;
  ENEMY_WORK *pEm;
  long i;
  long w;
  long t;
  VECTOR v;

  pV = &v;
  i = 0;
  for (pAt = Oba_list[0]; pAt != 0; pAt = Oba_list[++i]) {
    pEm = pAt->pEm;
    if (pEm->Be_flg & BE_NO_SCA) {
      continue;
    }
    if (pAt->At_type >= 3) {
      continue;
    }
    w = pAt->At_w;
    t = Oba_att_tbl[pAt->At_type];
    pV->vx = pAt->Pos_x;
    pV->vz = pAt->Pos_z;
    pV->vy = pAt->Pos_y;
    if (pEm->Foot_ofs != 0) {
      pV->vy -= pEm->Foot_ofs;
    }
    Sca_work.Slope_flg = 0;
    pAt->Slope &= ~8;
    if (pAt->Sca_info & SCAF_GROUND) {
      Sca_set_ground(pEm, pAt, Sca_get_ground(pV, w, t, 9));
    }
    if (Sca_work.Slope_flg == 0) {
      pAt->Slope |= 8;
      pAt->Sca_info &= ~SCAF_STAIRS;
      if (pAt->At_type < 3) {
        pEm->Sway_flg = pAt->Slope;
      }
    }
  }
  return 0;
}

OM_HIT *Oba_climb_set(OM_ATD *pAt, OM_HIT *pHit) {
  OM_HIT *p;
  ENEMY_WORK *pPl;
  ENEMY_WORK *pEm;
  long x;
  long z;
  long w;
  long d;
  long a;
  long n;
  long b;

  pPl = PL;
  pEm = pAt->pEm;
  x = pAt->Pos_x - (pEm->Pos_x - pEm->Old_x);
  z = pAt->Pos_z - (pEm->Pos_z - pEm->Old_z);
  w = pAt->At_w;
  d = pAt->At_d;
  p = pHit;
  p->X0 = x - w;
  p->X1 = x + w;
  p->Z0 = z - d;
  p->Z1 = z + d;
  a = pAt->At_type;
  p->Id = 0xFE41;
  n = pEm->nFloor;
  p->Id |= 7;
  p->Type = SCAT_SIDE_MASK;
  Oba_area_set(pAt, p);
  b = pAt->At_h + (n * -1800 - pAt->Pos_y);
  p->Floor = (n * -1800 - b) << 16;
  p->Floor = p->Floor | ((n << 8 & 0xFF00) | (n & 0xFF));
  pHit++;
  pHit->pAt = pAt;
  p = pHit;
  p->X0 = x - w;
  p->X1 = x + w;
  p->Z0 = z - d;
  p->Z1 = z + d;
  pHit->pAt = pAt;
  pHit->At_type = a;
  p->Id = 0xFE41;
  p->Type = 0;
  Oba_area_set(pAt, p);
  p->Floor = (n * -1800 - b) << 16;
  p->Floor = p->Floor | ((n << 8 & 0xFF00) | (n & 0xFF));
  n++;
  pHit++;
  p = pHit;
  Oba_climb_step_set(pAt, pHit, n);
  a = w * 2;
  b = d * 2;
  p->X0 = x - a;
  p->X1 = x + a;
  p->Z0 = z + d;
  p->Z1 = z + b;
  pHit++;
  p = pHit;
  Oba_climb_step_set(pAt, pHit, n);
  p->X0 = x + w;
  p->X1 = x + a;
  p->Z0 = z - b;
  p->Z1 = z + b;
  pHit++;
  p = pHit;
  Oba_climb_step_set(pAt, pHit, n);
  p->X0 = x - a;
  p->X1 = x + a;
  p->Z1 = z - d;
  p->Z0 = z - b;
  pHit++;
  p = pHit;
  Oba_climb_step_set(pAt, pHit, n);
  p->X0 = x - a;
  p->X1 = x - w;
  p->Z0 = z - b;
  p->Z1 = z + b;
  return pHit;
}

void Oba_climb_step_set(OM_ATD *pAt, OM_HIT *pHit, long n) {
  OM_HIT *p;
  long v;

  v = pAt->At_type;
  pHit->pAt = pAt;
  pHit->At_type = v;
  p = pHit;
  p->Id = 0x8008;
  p->Type = SCAT_SIDE_MASK;
  Oba_area_set(pAt, p);
  v = pAt->At_h + (n * -1800 - pAt->Pos_y);
  p->Floor = (n * -1800 - v) << 16;
  p->Floor = p->Floor | ((n << 8 & 0xFF00) | (n & 0xFF));
}

void Oba_set_ofs(OM_ATD *pAt) {
  SVECTOR *pSv;
  ENEMY_WORK *pEm;
  long i;
  SVECTOR sv;
  VECTOR v;
  MATRIX m;

  pSv = &sv;
  i = 0;
  for (pAt = Oba_list[0]; pAt != 0; pAt = Oba_list[++i]) {
    pEm = pAt->pEm;
    pAt->unk2A = 0;
    pAt->unk2C = 0;
    pAt->At_em_no = 0xFF;
    pAt->At_em_flg = 0;
    if (pAt->pSuper) {
      m = *(MATRIX *)&IDMATRIX;
      MulMatrix2(pAt->pSuper, &m);
    } else {
      RotMatrix((SVECTOR *)&pEm->Cdir_x, &m);
    }
    ApplyMatrix(&m, (SVECTOR *)&pAt->Ofs_x, &v);
    if (pAt->pSuper) {
      pAt->Pos_x = pAt->pSuper->t[0] + v.vx;
      pAt->Pos_y = pAt->pSuper->t[1] + v.vy;
      pAt->Pos_z = pAt->pSuper->t[2] + v.vz;
    } else {
      pAt->Pos_x = pEm->Pos_x + v.vx;
      pAt->Pos_y = pEm->Pos_y + v.vy;
      pAt->Pos_z = pEm->Pos_z + v.vz;
    }
  }
}

void Oba_pos_reset(OM_ATD *pAt) {
  SVECTOR *pSv;
  ENEMY_WORK *pEm;
  SVECTOR sv;
  VECTOR v;
  MATRIX m;

  pSv = &sv;
  if (pAt->No != 0) {
    pEm = pAt->pEm;
    pAt->unk2A = 0;
    pAt->unk2C = 0;
    pAt->Sca_info = 0;
    pAt->At_em_no = 0xFF;
    pAt->At_em_flg = 0;
    pSv->vx = pEm->Cdir_x;
    pSv->vy = pEm->Cdir_y;
    pSv->vz = pEm->Cdir_z;
    RotMatrix(pSv, &m);
    pSv->vx = pAt->Ofs_x;
    pSv->vy = pAt->Ofs_y;
    pSv->vz = pAt->Ofs_z;
    ApplyMatrix(&m, pSv, &v);
    v.vx = pAt->Old_x = pAt->Pos_x = pEm->Pos_x + v.vx;
    v.vy = pAt->Old_y = pAt->Pos_y = pEm->Pos_y + v.vy;
    v.vz = pAt->Old_z = pAt->Pos_z = pEm->Pos_z + v.vz;
    if (pAt->At_type < 3) {
      pEm->Ground = Sca_get_ground(&v, pAt->At_w, Oba_att_tbl[pAt->At_type], 9);
    }
  }
}

void Oba_area_set(OM_ATD *pAt, OM_HIT *pHit) {
  long b;
  long a;
  long z0;
  long z1;
  short *p;
  long x0;
  long x1;
  long w;
  long x;
  long z;

  p = (short *)G.pRoom->pSca;
  x = pAt->Old_x;
  z = pAt->Old_z;
  w = pAt->At_w;
  a = p[2];
  b = p[3];
  x0 = x - w - 900;
  x1 = x + w + 900;
  z0 = z - w - 900;
  z1 = z + w + 900;
  if (x0 >= a || x1 >= a) {
    if (z0 >= b || z1 >= b) {
      pHit->Type |= SCAT_AREA1_HX_HZ;
    }
    if (z0 <= b || z1 <= b) {
      pHit->Type |= SCAT_AREA1_HX_LZ;
    }
  }
  if (x0 <= a || x1 <= a) {
    if (z0 >= b || z1 >= b) {
      pHit->Type |= SCAT_AREA1_LX_HZ;
    }
    if (z0 <= b || z1 <= b) {
      pHit->Type |= SCAT_AREA1_LX_LZ;
    }
  }
  a = p[4];
  b = p[5];
  if (x0 >= a || x1 >= a) {
    if (z0 >= b || z1 >= b) {
      pHit->Type |= SCAT_AREA2_HX_HZ;
    }
    if (z0 <= b || z1 <= b) {
      pHit->Type |= SCAT_AREA2_HX_LZ;
    }
  }
  if (x0 <= a || x1 <= a) {
    if (z0 >= b || z1 >= b) {
      pHit->Type |= SCAT_AREA2_LX_HZ;
    }
    if (z0 <= b || z1 <= b) {
      pHit->Type |= SCAT_AREA2_LX_LZ;
    }
  }
}

ulong Oma_obj_ck_all(void *pPos, ENEMY_WORK *pEm) {
  ENEMY_WORK *p;
  ENEMY_WORK **pp;
  ENEMY_WORK *p2;

  if (pEm->Be_flg & BE_NO_OBA) {
    return 0;
  }
  for (pp = G.pEnemy; pp != G.pEnemy_end; pp++) {
    p = *pp;
    if (pEm == p) {
      continue;
    }
    p2 = p;
    if (!(p2->Be_flg & BE_ACTIVE)) {
      continue;
    }
    if (p2->Be_flg & BE_NO_DRAW) {
      continue;
    }
    if ((p2->Be_flg & (BE_NO_SCA | BE_NO_OBA)) == (BE_NO_SCA | BE_NO_OBA)) {
      continue;
    }
    if (p->At_no == pEm->At_no) {
      continue;
    }
    if (Oba_ck_only(pPos, pEm, p)) {
      return 1;
    }
  }
  return 0;
}

ulong Oba_ck_only(long *pPos, ENEMY_WORK *pEm, ENEMY_WORK *pEm2) {
  OM_ATD *pB;
  OM_ATD *pA;
  long w;
  long dx;
  long dz;
  long h;
  long dy;
  long d;

  if ((pEm->Be_flg | pEm2->Be_flg) & BE_NO_OBA) {
    return 0;
  }
  if (pEm->Be_flg & pEm2->Be_flg & BE_GRAB) {
    return 0;
  }
  pA = (OM_ATD *)&pEm->At_no;
  pB = (OM_ATD *)&pEm2->At_no;
  if (!(pA->No & pB->No)) {
    return 0;
  }
  w = pA->At_w + pB->At_w;
  if (pB->Sca_info & SCAF_CHECKED) {
    dx = pB->Pos_x - (pPos[0] + pA->At_w);
    dz = pB->Pos_z - (pPos[2] + pA->At_w);
  } else {
    dx = pB->Old_x - (pPos[0] + pA->At_w);
    dz = pB->Old_z - (pPos[2] + pA->At_w);
  }
  if ((dx + w) > (ulong)(w * 2)) {
    return 0;
  }
  if ((dz + w) > (ulong)(w * 2)) {
    return 0;
  }
  d = SquareRoot0(dx * dx + dz * dz);
  if (w - d <= 0) {
    return 0;
  }
  h = pB->At_h + pA->At_h;
  dy = pB->Pos_y - (pPos[1] + pA->Ofs_y);
  if (dy <= -h || dy >= h) {
    return 0;
  }
  return 1;
}

long Oba_ck_em(ENEMY_WORK *pEm, long w, ulong t, OM_ATD *pAt) {
  OM_ATD *pB;
  OM_HIT *p;
  OM_HIT *pH;
  long x0;
  long x1;
  long z0;
  long z1;
  long xw;
  long zw;
  long dx;
  long dz;
  long hit;
  ulong m;
  ulong pk;
  long fl;
  SCA_WORK *pSca;
  short *pRd;
  long ox;
  long oz;
  long mx;
  long mz;
  long bx;
  long bz;
  long bw;

  x0 = x0;
  z0 = z0;
  pSca = &Sca_work;
  pRd = (short *)G.pRoom->pSca;
  pH = Oba_work.Hit;
  p = pH;
  m = Sca_get_area((short)pAt->Pos_x, (short)pAt->Pos_z);
  for (; p->Floor != 0xFFFFFFFF; pH++, p = pH) {
    if (m != (p->Type & m)) {
      continue;
    }
    if (!(p->Id & t)) {
      continue;
    }
    if (pAt == pH->pAt) {
      continue;
    }
    pB = pH->pAt;
    if (pAt->pEm->Be_flg & pB->pEm->Be_flg & BE_GRAB) {
      continue;
    }
    if (pAt->No == pB->No) {
      continue;
    }
    if (pH->At_type >= 3) {
      if ((pEm->Be_flg & BE_NO_PUSH) && (pB->pEm->Be_flg & BE_OM_PASS)) {
        continue;
      }
      if ((pEm->Be_flg | pB->pEm->Be_flg) & BE_NO_OMA) {
        continue;
      }
      if (pB->pEm->Be_flg & BE_NO_OBA) {
        continue;
      }
    } else {
      if (pEm->Be_flg & BE_NO_PUSH) {
        continue;
      }
      if ((pEm->Be_flg | pB->pEm->Be_flg) & BE_NO_OBA) {
        continue;
      }
    }
    hit = 0;
    fl = p->Id & 0xF;
    if (fl < 2) {
      if (pAt->Pos_y - pAt->At_h >= pB->Pos_y) {
        continue;
      }
      if (pAt->Pos_y <= pB->Pos_y - pB->At_h) {
        continue;
      }
    }
    ox = dx = pAt->Pos_x;
    oz = dz = pAt->Pos_z;
    dx -= pAt->Old_x;
    dz -= pAt->Old_z;
    pk = pAt->Old_x << 16 | (ushort)pAt->Old_z;
    if (fl == 0) {
      if ((pB->Sca_info & SCAF_CHECKED) || (pB->pEm->Be_flg & BE_NO_PUSH)) {
        x0 = pB->Pos_x - pB->At_w;
        x1 = pB->Pos_x + pB->At_w;
        z0 = pB->Pos_z - pB->At_d;
        z1 = pB->Pos_z + pB->At_d;
      } else {
        x0 = pB->Old_x - pB->At_w;
        x1 = pB->Old_x + pB->At_w;
        z0 = pB->Old_z - pB->At_d;
        z1 = pB->Old_z + pB->At_d;
      }
      xw = pAt->Pos_x + w;
      zw = pAt->Pos_z + w;
      x1 += w * 2;
      z1 += w * 2;
      if ((xw - x0) < (ulong)(x1 - x0) && (zw - z0) < (ulong)(z1 - z0)) {
        bw = pB->At_w;
        if ((pB->Sca_info & SCAF_CHECKED) || (pB->pEm->Be_flg & BE_NO_PUSH)) {
          bx = pB->Pos_x;
          bz = pB->Pos_z;
        } else {
          bx = pB->Old_x;
          bz = pB->Old_z;
        }
        xw = pAt->Pos_x;
        zw = pAt->Pos_z;
        dx = xw - bx;
        dz = zw - bz;
        if (dx != 0 || dz != 0) {
          hit |= Sca_hit_em(pAt, w, bx, bz, bw, pk);
        }
      }
    } else {
      if (pEm->nFloor < (char)(uchar)p->Floor) {
        continue;
      }
      if (pEm->nFloor > (char)((p->Floor & 0xFF00) >> 8)) {
        continue;
      }
      x0 = p->X0;
      x1 = p->X1;
      z0 = p->Z0;
      z1 = p->Z1;
      xw = pAt->Pos_x + w;
      zw = pAt->Pos_z + w;
      x1 += w * 2;
      z1 += w * 2;
      if ((ulong)(xw - x0) < (x1 - x0) && (zw - z0) < (ulong)(z1 - z0)) {
        if (pAt->At_type == 0 && (pB->pEm->Be_flg & BE_PUSHABLE) && (G.Status_flg & STAT_PUSHING) &&
            pAt->pEm->Damage_cnt == 0) {
          continue;
        }
        hit = Oba_box_ofs(pAt, w, p);
      }
    }
    if (hit) {
      if (pH->At_type != 4) {
        mx = pAt->Pos_x - ox;
        mz = pAt->Pos_z - oz;
        pAt->pEm->Pos_x += mx;
        pAt->pEm->Pos_z += mz;
        pAt->pEm->Base_pos_x += mx;
        pAt->pEm->Base_pos_z += mz;
      } else {
        pAt->Pos_x = ox;
        pAt->Pos_z = oz;
        mx = 0;
        mz = 0;
      }
      pAt->Sca_info |= SCAF_HIT_OBA;
      if (pH->At_type < 3) {
        *(ushort *)&pAt->At_em_flg |= 0x8000 >> pH->Em_no;
        pAt->At_em_no = pH->Em_no;
      }
      *(ushort *)&pB->At_em_flg |= 0x8000 >> pAt->Em_no;
      pB->At_em_no = pAt->Em_no;
      if (pH->At_type >= 3 && pAt->At_type == 0) {
        Oba_climb_ck(pAt, pH, (long)pB, fl);
      }
    }
  }
  return 0;
}

void Oba_climb_ck(OM_ATD *pAt, OM_HIT *pHit, long a, long n) {
  ENEMY_WORK *pEm;
  long w;
  long d;
  long dz;
  long dx;
  ulong hit;
  OM_HIT *p;
  long ofs;
  SVECTOR sv;

  p = pHit;
  pEm = pHit->pAt->pEm;
  ofs = -272;
  sv.vx = EM_AT(PL)->At_w * 120 / 100 - ofs;
  sv.vz = 0;
  Rot_vector(PL->Cdir_y, &sv, &sv);
  sv.vx += PL->Pos_x;
  sv.vz += PL->Pos_z;
  w = ofs;
  d = w;
  d += EM_AT(pEm)->At_w;
  w += EM_AT(pEm)->At_d;
  dx = pEm->Pos_x - PL->Pos_x;
  dz = pEm->Pos_z - PL->Pos_z;
  if ((dx + d) > (ulong)(d * 2) && (dz + w) > (ulong)(w * 2)) {
    hit = 0;
  } else {
    if (__abs(dx) > __abs(dz)) {
      dx = sv.vx - EM_AT(pEm)->Pos_x;
      dz = PL->Pos_z - EM_AT(pEm)->Pos_z;
      w += EM_AT(PL)->At_w;
    } else {
      dx = PL->Pos_x - EM_AT(pEm)->Pos_x;
      dz = sv.vz - EM_AT(pEm)->Pos_z;
      d += EM_AT(PL)->At_w;
    }
    if ((dx + d) > (ulong)(d * 2)) {
      hit = 0;
    } else if ((dz + w) > (ulong)(w * 2)) {
      hit = 0;
    } else {
      hit = 1;
    }
  }
  if (hit) {
    if (n == 7 && !(pAt->Sca_info & SCAF_CLIMB)) {
      if (Sca_climb_ck((SCA_DATA *)p, n, 0) == 0) {
        pHit->pAt->Sca_info |= SCAF_HIT_OBA;
        *(ushort *)&pHit->pAt->At_em_flg |= 0x8000;
      } else {
        PL->Climb_step_flg = 1;
      }
    }
  } else if (n == 8 && !(pAt->Sca_info & SCAF_CLIMB)) {
    if (Sca_climb_ck((SCA_DATA *)p, n, 0)) {
      PL->Climb_step_flg = 0;
    }
  }
}

void Oba_box_set(OM_ATD *pAt, OM_HIT *pHit) {
  long x;
  long z;
  long w;
  long n;

  pHit = (OM_HIT *)Tmp_Scd;
  pHit->Id = 0xFE40;
  pHit->Type = SCAT_SIDE_MASK;
  x = pAt->Pos_x;
  z = pAt->Pos_z;
  w = pAt->At_w;
  pHit->X0 = x - w;
  pHit->Z0 = z - w;
  pHit->X1 = x + w;
  pHit->Z1 = z + w;
  n = pAt->pEm->nFloor;
  x = pAt->At_h + (n * -1800 - pAt->Pos_y);
  pHit->Floor = 0;
  pHit->Floor = pHit->Floor | (n * -1800 - x) << 16;
  pHit->Floor = pHit->Floor | ((n << 8 & 0xFF00) | (n & 0xFF));
  Oba_area_set(pAt, pHit);
}

long Oba_ck_om(ENEMY_WORK *pEm, long w, ulong t, OM_ATD *pAt) {
  OM_HIT *p;
  OM_ATD *pB;
  OM_HIT *pH;
  ENEMY_WORK *pPl;
  long x0;
  long z0;
  long x1;
  long z1;
  ulong m;
  long x;
  long z;
  long fl;
  long k;
  SCA_WORK *pSca;
  short *pRd;
  long ox;
  long oz;
  long xw;
  long zw;

  x0 = x0;
  z0 = z0;
  pPl = PL;
  pSca = &Sca_work;
  pRd = (short *)G.pRoom->pSca;
  if (((uchar *)G.pRoom)[2] == 0) {
    return 0;
  }
  pH = Oba_work.Hit;
  p = pH;
  m = Sca_get_area((short)pAt->Pos_x, (short)pAt->Pos_z);
  for (; p->Floor != 0xFFFFFFFF; pH++, p = pH) {
    if ((p->Type & m) != m) {
      continue;
    }
    if (!(p->Id & t)) {
      continue;
    }
    if (pAt == pH->pAt) {
      continue;
    }
    if (pH->At_type != 3) {
      continue;
    }
    pB = pH->pAt;
    if (pEm->Be_flg & BE_NO_PUSH) {
      continue;
    }
    if (pAt->pEm->Be_flg & pB->pEm->Be_flg & BE_GRAB) {
      continue;
    }
    if ((pEm->Be_flg | pB->pEm->Be_flg) & BE_NO_OMA) {
      continue;
    }
    if (pB->pEm->Be_flg & BE_NO_OBA) {
      continue;
    }
    k = 0;
    fl = p->Id & 0xF;
    if (fl < 2) {
      if (pAt->Pos_y - pAt->At_h >= pB->Pos_y) {
        continue;
      }
      if (pAt->Pos_y <= pB->Pos_y - pB->At_h) {
        continue;
      }
    }
    ox = x = pAt->Pos_x;
    oz = z = pAt->Pos_z;
    x -= pAt->Old_x;
    z -= pAt->Old_z;
    if (pEm->nFloor < (char)(uchar)p->Floor) {
      continue;
    }
    if (pEm->nFloor > (char)((p->Floor & 0xFF00) >> 8)) {
      continue;
    }
    if (fl == 0) {
      continue;
    }
    x0 = p->X0;
    x1 = p->X1;
    z0 = p->Z0;
    z1 = p->Z1;
    xw = pAt->Pos_x + w;
    zw = pAt->Pos_z + w;
    x1 += w * 2;
    z1 += w * 2;
    if ((xw - x0) >= (ulong)(x1 - x0)) {
      continue;
    }
    if ((zw - z0) >= (ulong)(z1 - z0)) {
      continue;
    }
    if (pAt->At_type != 0 || !(pB->pEm->Be_flg & BE_PUSHABLE) || !(G.Status_flg & STAT_PUSHING) || pPl->Damage_cnt != 0 ||
        (pPl->At_em_flg & 0x7FFF)) {
      pAt->Sca_info |= SCAF_UNDO;
    }
  }
  return 0;
}
