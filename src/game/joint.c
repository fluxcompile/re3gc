#include "types.h"
#include "system.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sys_flg.h"
#include "libgte.h"
#include "angle.h"
#include "misc_bgm.h"
#include "sub.h"
#include "esp.h"
#include "sca.h"
#include "md_sub.h"
#include "sub_limb.h"
#include "gx_model.h"

/* Joint (skeleton) animation: the part matrices of an enemy model, built from its joint tree
 * and animated from its key-frame sequences. */

void ko_joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm);
void Sway_move(ENEMY_WORK *pEm);
void Sway_return(ENEMY_WORK *pEm);
void Parts_down(PARTS_W *pP_ptr, MATRIX *wm);
void Parts_bomb(PARTS_W *pP_ptr);
ulong J_seq_hokan(ulong Kan_t_ptr, ulong Seq_t_ptr, long no, ulong Late_flg);
ulong J_seq(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late_flg);

ulong J_seq2(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late_flg);
void Rigid_Parts_sort(ulong *p, ulong be_flg, PARTS_W *pP);
void Skin_Parts_sort(ulong *p, ulong be_flg, PARTS_W *pP);
ulong J_seq_hokan2(ulong Kan_t_ptr, ulong Seq_t_ptr, long no, ulong Late_flg);
void rot_data_set03_2(ulong n, PARTS_W *pP, long Rate, short Hokan);

MATRIX COLORMATRIX = {{{0x800, 0x800, 0x800}, {0x800, 0x800, 0x800}, {0x800, 0x800, 0x800}}, {0, 0, 0}};
MATRIX LIGHTMATRIX = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
MATRIX IDMATRIX = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
MATRIX GsWSMATRIX = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};

long pSkin_m;
long pSkin_v;

void Joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong Be_flg, long *pPos) {
  SVECTOR sv;
  VECTOR v;
  MATRIX m;
  ulong i;

  if (Be_flg & BE_NO_DRAW) {
    return;
  }
  if (Blood_off_ck() && (Be_flg & BE_VANISHED)) {
    return;
  }
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  if (pEm->Be_flg & BE_SCALE) {
    v.vx = 0x1000;
    v.vy = pEm->Size_y;
    v.vz = 0x1000;
    ScaleMatrix((MATRIX *)pEm->M, &v);
  }
  if (pEm->Be_flg & BE_SWAY_RETURN) {
    if (!(G.Status_flg & STAT_STATUS_SCREEN) && !(G.unk2474 & 0x40000000)) {
      Sway_return(pEm);
    }
    sv.vy = 0;
    sv.vx = pEm->Sway_x;
    sv.vz = pEm->Sway_z;
    RotMatrix(&sv, &m);
    MulMatrix2(&m, (MATRIX *)pEm->M);
  } else if (pEm->Be_flg & BE_SWAY) {
    if (!(G.Status_flg & STAT_STATUS_SCREEN) && !(G.unk2474 & 0x40000000)) {
      Sway_move(pEm);
    }
    sv.vy = 0;
    sv.vx = pEm->Sway_x;
    sv.vz = pEm->Sway_z;
    RotMatrix(&sv, &m);
    MulMatrix2(&m, (MATRIX *)pEm->M);
  }
  i = pEm->Parts_num;
  do {
    if (pP_ptr->Be_flg & PBE_ACTIVE) {
      ko_joint_trans2(pEm, pP_ptr, pP_ptr->Be_flg, &pP_ptr->Workm);
    }
    pP_ptr++;
  } while (--i);
  if (pEm->Be_flg & BE_PARTS_SCALE) {
    i = pEm->Parts_num;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      if (pP_ptr->Be_flg & PBE_SCALE) {
        if ((pP_ptr->Be_flg2 & BE2_SKIN) || pP_ptr->Be_flg2 == 0) {
          v.vx = pP_ptr->Size_x;
          v.vy = pP_ptr->Size_y;
          v.vz = pP_ptr->Size_z;
          ScaleMatrix(&pP_ptr->Workm, &v);
        }
      }
      pP_ptr++;
    } while (--i);
  }
}

void ko_joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm) {
  MATRIX *m0;
  MATRIX *m1;
  ushort flg2;
  ulong *pOya;

  flg2 = pP_ptr->Be_flg2;
  m0 = pP_ptr->pSuper;
  m1 = (MATRIX *)pP_ptr->M;
  pOya = pP_ptr->pOya_parts;
  if (pOya) {
    if (!(*pOya & PBE_ACTIVE)) {
      if (*pOya & PBE_DOWN) {
        pP_ptr->Be_flg &= ~PBE_ACTIVE;
        pP_ptr->Be_flg |= PBE_DOWN;
        return;
      }
    }
  }
  if (!(be_flg & PBE_KEEP_WORKM)) {
    CompM(m0, m1, wm);
  }
  if (!(Sys_work.Chara & 0x10000)) {
    if (be_flg & PBE_DOWN) {
      Parts_down(pP_ptr, wm);
    } else if (flg2 & BE2_BOMB) {
      Parts_bomb(pP_ptr);
      return;
    }
  }
}

void Joint_trans_after(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong Be_flg, long *pPos) {
  ulong i;

  if (!(Be_flg & BE_NO_DRAW)) {
    Sys_work.Draw_flg |= 2;
    Gxm_char_draw_req(pEm, (ushort)Sys_work.Chara, 0, 0);
    if (!(Sys_work.Chara & 0x10000)) {
      i = pEm->Parts_num;
      do {
        if (pP_ptr->Be_flg2 & BE2_BOMB) {
          Parts_bomb(pP_ptr);
        }
        pP_ptr++;
      } while (--i);
    }
  }
}

void ko_joint_trans3(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm) {
  MATRIX m;
  VECTOR v;
  ulong flg;
  GAME_WORK *g;

  g = &G;
  flg = pP_ptr->Be_flg;
  if ((flg & PBE_CUT_CK) && !Hit_ck_point4((VECTOR *)wm->t, G.Cccut)) {
    return;
  }
  if (!(be_flg & (BE2_SKIN | BE2_NO_PART_LIGHT))) {
    if (!(be_flg & BE2_PART_LIGHT)) {
      MulMatrix0(&LIGHTMATRIX, wm, &m);
      gte_SetLightMatrix(&m);
    } else {
      Set_light(wm->t);
      MulMatrix0(&LIGHTMATRIX, wm, &m);
      gte_SetLightMatrix(&m);
      SetColorMatrix(&COLORMATRIX);
      Set_light(&pEm->Pos_x);
    }
  }
  if (!(be_flg & BE2_SKIN)) {
    CompM(&GsWSMATRIX, wm, &m);
    if (flg & PBE_SCALE) {
      v.vx = pP_ptr->Size_x;
      v.vy = pP_ptr->Size_y;
      v.vz = pP_ptr->Size_z;
      ScaleMatrix(&m, &v);
    }
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
  }
  if (be_flg & BE2_BOMB) {
    g->pLz = Bomb_Parts_SortGT3(pP_ptr->pTmd, g->pLz, pP_ptr);
    g->pLz = Bomb_Parts_SortGT4(pP_ptr->pTmd, g->pLz, pP_ptr);
    Parts_bomb(pP_ptr);
  } else if (be_flg & BE2_SKIN) {
    pSkin_m = (long)&m;
    pSkin_v = (long)&v;
    Skin_Parts_sort(&pP_ptr->Attribute, be_flg, pP_ptr);
  } else if (be_flg & BE2_RIGID) {
    Rigid_Parts_sort(&pP_ptr->Attribute, be_flg, pP_ptr);
    return;
  }
}

void Rigid_Parts_sort(ulong *p, ulong be_flg, PARTS_W *pP) {
}

void Skin_Parts_sort(ulong *p, ulong be_flg, PARTS_W *pP) {
}

ulong PartsWork_set(ENEMY_WORK *pEm, ulong work_top) {
  pEm->Parts_num = ((ulong *)pEm->pTmd)[-1];
  pEm->pSin_parts_ptr = (PARTS_W *)work_top;
  return work_top + pEm->Parts_num * sizeof(PARTS_W);
}

ulong PartsWork_link(ENEMY_WORK *pEm, ulong Packet_top, ulong *pKan_t_ptr) {
  ulong parts_num;
  ulong joi_num;
  ulong parts_no;
  ulong *link_ptr;
  ulong i;
  ulong *ko_link_ptr;
  PARTS_W *pP_ptr;
  PARTS_W *oya;
  ulong t_head;
  uchar *data_ptr;
  uchar *kodata;

  parts_no = 0;
  parts_num = pEm->Parts_num;
  pP_ptr = pEm->pSin_parts_ptr;
  oya = pP_ptr;
  t_head = pEm->pTmd;
  data_ptr = (uchar *)(pKan_t_ptr + 2);
  ko_link_ptr = (ulong *)((uchar *)pKan_t_ptr + ((ulong)(ushort)Get_le32(pKan_t_ptr) >> 2 << 2));
  link_ptr = ko_link_ptr;
  joi_num = (ushort)Get_le32(pKan_t_ptr + 1);
  pP_ptr->pSuper = (MATRIX *)pEm->M;
  pP_ptr->pOya_parts = (ulong *)pEm;
  while (parts_num--) {
    Limb_matrix_copy(&IDMATRIX, &pP_ptr->Workm);
    Limb_rot_copy((MATRIX *)&IDMATRIX, (MATRIX *)pP_ptr->M);
    pP_ptr->Attribute = 0;
    pP_ptr->Poly_rgb = RGB24(128, 128, 128);
    *(long *)&pP_ptr->Cdir_x = 0;
    pP_ptr->Cdir_z = 0;
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 0;
    NECK_FP(pP_ptr)->Add_dir_z = 0;
    NECK_FP(pP_ptr)->L_rot_y = 0;
    NECK_FP(pP_ptr)->L_rot_z = 0;
    pP_ptr->Be_flg = PBE_ACTIVE;
    *(short *)&pP_ptr->Workm.t[0] = 0;
    pP_ptr->Parts_no = parts_no;
    pP_ptr->Be_flg2 = 0xB;
    pP_ptr->pTmd = t_head;
    if ((ushort)*(ulong *)(t_head + 8) < 4) {
      pP_ptr->Be_flg2 = 0;
      *(ulong *)(t_head + 8) = 0;
    }
    pP_ptr->Old_x = pP_ptr->Pos_x = (short)Get_le16(data_ptr);
    pP_ptr->Old_y = pP_ptr->Pos_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Old_z = pP_ptr->Pos_z = (short)Get_le16(data_ptr + 4);
    data_ptr += 6;
    if (joi_num) {
      kodata = (uchar *)ko_link_ptr + (Get_le32(link_ptr) >> 16);
      i = (ushort)Get_le32(link_ptr);
      while (i--) {
        oya[*kodata].pSuper = &pP_ptr->Workm;
        oya[*kodata].pOya_parts = (ulong *)pP_ptr;
        kodata++;
      }
      link_ptr++;
      joi_num--;
    } else {
      pP_ptr->pSuper = &IDMATRIX;
      pP_ptr->pOya_parts = 0;
    }
    pP_ptr++;
    parts_no++;
    t_head += 0x18;
  }
  return Packet_top;
}

void PartsWork_pos_set(ENEMY_WORK *pEm, ulong *pKan_t_ptr) {
  ulong parts_num;
  PARTS_W *pP_ptr;
  uchar *data_ptr;

  parts_num = pEm->Parts_num;
  pP_ptr = pEm->pSin_parts_ptr;
  data_ptr = (uchar *)(pKan_t_ptr + 2);
  while (parts_num--) {
    pP_ptr->Old_x = pP_ptr->Pos_x = (short)Get_le16(data_ptr);
    pP_ptr->Old_y = pP_ptr->Pos_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Old_z = pP_ptr->Pos_z = (short)Get_le16(data_ptr + 4);
    data_ptr += 6;
    pP_ptr++;
  }
}

void Sway_set(ENEMY_WORK *pEm, short max, short spd, long flg) {
  pEm->Sway_max = max;
  pEm->Sway_flg = flg;
  pEm->Sway_spd = spd;
  pEm->Be_flg |= BE_SWAY;
  pEm->Be_flg &= ~BE_SWAY_RETURN;
}

void Sway_move(ENEMY_WORK *pEm) {
  if (pEm->Sway_flg & 8) {
    pEm->Be_flg &= ~BE_SWAY;
    pEm->Be_flg |= BE_SWAY_RETURN;
    return;
  }
  if (pEm->Sway_flg & 2) {
    if (pEm->Sway_flg & 4) {
      if (pEm->Sway_flg & 1) {
        pEm->Sway_z += pEm->Sway_spd;
      } else {
        pEm->Sway_z -= pEm->Sway_spd;
      }
    } else {
      pEm->Sway_z = 0;
    }
    if (pEm->Sway_flg & 1) {
      pEm->Sway_x -= pEm->Sway_spd;
    } else {
      pEm->Sway_x += pEm->Sway_spd;
    }
  } else {
    if (pEm->Sway_flg & 4) {
      if (pEm->Sway_flg & 1) {
        pEm->Sway_x += pEm->Sway_spd;
      } else {
        pEm->Sway_x -= pEm->Sway_spd;
      }
    } else {
      pEm->Sway_x = 0;
    }
    if (pEm->Sway_flg & 1) {
      pEm->Sway_z += pEm->Sway_spd;
    } else {
      pEm->Sway_z -= pEm->Sway_spd;
    }
  }
  if (__abs(pEm->Sway_x) > pEm->Sway_max) {
    pEm->Sway_x = pEm->Sway_x > 0 ? pEm->Sway_max : -pEm->Sway_max;
  }
  if (__abs(pEm->Sway_z) > pEm->Sway_max) {
    pEm->Sway_z = pEm->Sway_z > 0 ? pEm->Sway_max : -pEm->Sway_max;
  }
}

void Sway_return(ENEMY_WORK *pEm) {
  pEm->Be_flg &= ~BE_SWAY;
  if (pEm->Sway_x != 0 || pEm->Sway_z != 0) {
    if (pEm->Sway_x > 0) {
      if (pEm->Sway_x > pEm->Sway_spd) {
        pEm->Sway_x -= pEm->Sway_spd;
      } else {
        pEm->Sway_x = 0;
      }
    } else {
      if (-pEm->Sway_x > pEm->Sway_spd) {
        pEm->Sway_x += pEm->Sway_spd;
      } else {
        pEm->Sway_x = 0;
      }
    }
    if (pEm->Sway_z > 0) {
      if (pEm->Sway_z > pEm->Sway_spd) {
        pEm->Sway_z -= pEm->Sway_spd;
      } else {
        pEm->Sway_z = 0;
      }
    } else {
      if (-pEm->Sway_z > pEm->Sway_spd) {
        pEm->Sway_z += pEm->Sway_spd;
      } else {
        pEm->Sway_z = 0;
      }
    }
  } else {
    pEm->Be_flg &= ~BE_SWAY_RETURN;
  }
}

void HMatrix(MATRIX *pM0, MATRIX *pM1, MATRIX *pM2, ulong Late) {
  long i;
  ulong a;

  a = 0x1000 - Late;
  for (i = 0; i < 9; i++) {
    pM2->m[0][i] = (a * pM0->m[0][i] >> 12) + (Late * pM1->m[0][i] >> 12);
  }
  Matrix_norm_xz(pM2, pM2);
}

ulong Joint_move(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong f_num;
  ushort *seq_ptr;

  seq_ptr = (ushort *)((ulong *)Seq_t_ptr + pEm->Move_no * 2);
  f_num = Get_le16(seq_ptr);
  seq_ptr++;
  if (Late_flg & 0xffff0000) {
    seq_ptr = (ushort *)(Seq_t_ptr + Get_le16(seq_ptr) + (f_num - pEm->Move_cnt - 1) * 2);
  } else {
    seq_ptr = (ushort *)(Seq_t_ptr + Get_le16(seq_ptr) + pEm->Move_cnt * 2);
  }
  if (Get_le16(seq_ptr) & 0x100) {
    if (!(Get_le16(pEm->pNow_seq) & 0x100)) {
      J_hokan_set(Kan_t_ptr, Seq_t_ptr, (ushort *)pEm->pNow_seq, Late_flg >> 16);
    }
    pEm->pNow_seq = (ulong *)seq_ptr;
    return J_seq_hokan(Kan_t_ptr, Seq_t_ptr, (uchar)(ushort)Get_le16(seq_ptr), Late_flg);
  } else {
    pEm->pNow_seq = (ulong *)seq_ptr;
    return J_seq(Kan_t_ptr, Seq_t_ptr, seq_ptr, Late_flg);
  }
}

ulong J_seq(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late_flg) {
  VECTOR Old;
  ulong *data_ptr;
  PARTS_W *pP_ptr1;
  PARTS_W *pP_ptr;
  ulong i;
  ulong j;
  ulong hokan;
  ulong ck;
  ulong ck1;
  ulong ck2;
  long Pos_y;
  ulong f_num;
  ulong top;
  ENEMY_WORK *pEm;

  pEm = G.pEm;
  f_num = (ushort)Get_le32((void *)(Seq_t_ptr + pEm->Move_no * 2 * 4));
  top = (ushort)Get_le32((void *)(Seq_t_ptr + (pEm->Move_no * 2 + 1) * 4));
  pP_ptr1 = pEm->pSin_parts_ptr;
  pP_ptr = pP_ptr1;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (top + (uchar)(ushort)Get_le16(pSeq_ptr));
  Pos_y = (short)(Get_le32(data_ptr + 1) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pP_ptr1->Pos_y = Pos_y >> 12;
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  hokan = pEm->Hokan_flg;
  if (hokan) {
    Old.vx = pP_ptr1->Old_x;
    Old.vy = pP_ptr1->Old_y;
    Old.vz = pP_ptr1->Old_z;
    Pos_y = (ushort)Late_flg * hokan;
    gte_LoadAverage12((VECTOR *)&pP_ptr1->Pos_x, &Old, 0x1000 - Pos_y, Pos_y, (VECTOR *)&pP_ptr1->Pos_x);
  }
  pP_ptr1->Old_x = pP_ptr1->Pos_x;
  pP_ptr1->Old_y = pP_ptr1->Pos_y;
  pP_ptr1->Old_z = pP_ptr1->Pos_z;
  data_ptr += 2;
  do {
    *(ulong *)&pP_ptr1[0].Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
    pP_ptr1[0].Rot_z = Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[1].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 1) & 0xfff0) >> 4) | (Get_le32(data_ptr + 1) & 0xfff0000));
    pP_ptr1[1].Rot_z = Get_le32(data_ptr + 1) >> 28 | (Get_le32(data_ptr + 2) & 0xff) << 4;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[2].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 2) & 0xfff00) >> 8) | (Get_le32(data_ptr + 2) & 0xfff00000) >> 4);
    pP_ptr1[2].Rot_z = Get_le32(data_ptr + 3) & 0xfff;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[3].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 3) & 0xfff000) >> 12) | ((Get_le32(data_ptr + 3) & 0xff000000) >> 8 | (Get_le32(data_ptr + 4) & 0xf) << 24));
    pP_ptr1[3].Rot_z = (Get_le32(data_ptr + 4) & 0xfff0) >> 4;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[4].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 4) & 0xfff0000) >> 16) | ((Get_le32(data_ptr + 4) & 0xf0000000) >> 12 | (Get_le32(data_ptr + 5) & 0xff) << 20));
    pP_ptr1[4].Rot_z = (Get_le32(data_ptr + 5) & 0xfff00) >> 8;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[5].Rot_x = Swap_half32((short)(Get_le32(data_ptr + 5) >> 20) | (Get_le32(data_ptr + 6) & 0xfff) << 16);
    pP_ptr1[5].Rot_z = (Get_le32(data_ptr + 6) & 0xfff000) >> 12;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[6].Rot_x = Swap_half32((Get_le32(data_ptr + 7) & 0xfff0) << 12 | (short)(Get_le32(data_ptr + 6) >> 24 | (Get_le32(data_ptr + 7) & 0xf) << 8));
    pP_ptr1[6].Rot_z = (Get_le32(data_ptr + 7) & 0xfff0000) >> 16;
    if (--i == 0) {
      break;
    }
    *(ulong *)&pP_ptr1[7].Rot_x = Swap_half32((Get_le32(data_ptr + 8) & 0xfff00) << 8 | (short)(Get_le32(data_ptr + 7) >> 28 | (Get_le32(data_ptr + 8) & 0xff) << 4));
    pP_ptr1[7].Rot_z = Get_le32(data_ptr + 8) >> 20;
    data_ptr += 9;
    pP_ptr1 += 8;
  } while (--i);
  i = j;
  pP_ptr1 = pP_ptr;
  if (!hokan) {
    do {
      *(ulong *)&pP_ptr->Cdir_x = *(ulong *)&pP_ptr->Rot_x;
      pP_ptr->Cdir_z = pP_ptr->Rot_z;
      pP_ptr++;
    } while (--j);
  } else {
    pEm->Hokan_flg--;
    do {
      *(ulong *)&pP_ptr->Cdir_x &= 0xfff0fff;
      pP_ptr->Cdir_z &= 0xfff;
      gte_lddp(Pos_y);
      gte_ldsv((SVECTOR *)&pP_ptr->Cdir_x);
      ck = pP_ptr->Rot_x - pP_ptr->Cdir_x + ANG_180;
      ck1 = pP_ptr->Rot_y - pP_ptr->Cdir_y + ANG_180;
      ck2 = pP_ptr->Rot_z - pP_ptr->Cdir_z + ANG_180;
      gte_gpf0();
      if (ck > ANG_360) {
        pP_ptr->Rot_x += ANG_360 - (((ck & 0x80000000) == 0) << 13);
      }
      if (ck1 > ANG_360) {
        pP_ptr->Rot_y += ANG_360 - (((ck1 & 0x80000000) == 0) << 13);
      }
      if (ck2 > ANG_360) {
        pP_ptr->Rot_z += ANG_360 - (((ck2 & 0x80000000) == 0) << 13);
      }
      gte_lddp(0x1000 - Pos_y);
      gte_ldsv((SVECTOR *)((uchar *)pP_ptr + 0x88));
      ck = (ulong)&pP_ptr->Cdir_x;
      j--;
      gte_gpl0();
      pP_ptr++;
      gte_stsv((SVECTOR *)ck);
    } while (j);
  }
  do {
    if (!(pP_ptr1->Be_flg & PBE_KEEP_M)) {
      RotMatrix((SVECTOR *)&pP_ptr1->Cdir_x, (MATRIX *)pP_ptr1->M);
    }
    pP_ptr1++;
  } while (--i);
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

void hokan_svec(SVECTOR *pRot, SVECTOR *pAdd, SVECTOR *pOut, long Rate) {
  ulong ck;
  ulong ck1;
  ulong ck2;

  *(ulong *)&pRot->vx &= 0xfff0fff;
  pRot->vz &= 0xfff;
  gte_lddp(0x1000 - Rate);
  gte_ldsv(pRot);
  ck = pAdd->vx - pRot->vx + ANG_180;
  ck1 = pAdd->vy - pRot->vy + ANG_180;
  ck2 = pAdd->vz - pRot->vz + ANG_180;
  if (ck > ANG_360) {
    pAdd->vx = pAdd->vx + (ANG_360 - (!(ck & 0x80000000) << 13));
  }
  if (ck1 > ANG_360) {
    pAdd->vy = pAdd->vy + (ANG_360 - (!(ck1 & 0x80000000) << 13));
  }
  if (ck2 > ANG_360) {
    pAdd->vz = pAdd->vz + (ANG_360 - (!(ck2 & 0x80000000) << 13));
  }
  gte_gpf0();
  gte_lddp(Rate);
  gte_ldsv(pAdd);
  gte_gpl12();
  gte_stsv(pOut);
}

ulong J_seq_hokan(ulong Kan_t_ptr, ulong Seq_t_ptr, long no, ulong Late_flg) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pEm;
  PARTS_W *pP_top;
  ulong i;
  ulong Late;
  ulong f_num;
  VECTOR V;

  pEm = G.pEm;
  f_num = Get_le16((void *)(Seq_t_ptr + pEm->Move_no * 2 * 4));
  if (Late_flg & 0xffff0000) {
    no = ~no;
    no &= 0xff;
  }
  pP_ptr = pEm->pSin_parts_ptr;
  pP_top = pP_ptr;
  pP_ptr->Pos_y = pP_ptr->Hokan_y + ((pP_ptr->Hokan_add_y * no) >> 8);
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  if (!pEm->Hokan_flg) {
    do {
      pP_ptr->Cdir_x = pP_ptr->Rot_x + ((*(short *)((uchar *)pP_ptr + 0x90) * no) >> 8);
      pP_ptr->Cdir_y = pP_ptr->Rot_y + ((*(short *)((uchar *)pP_ptr + 0x92) * no) >> 8);
      pP_ptr->Cdir_z = pP_ptr->Rot_z + ((*(short *)((uchar *)pP_ptr + 0x8E) * no) >> 8);
      if (!(pP_ptr->Be_flg & PBE_KEEP_M)) {
        RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      }
      pP_ptr++;
    } while (--i);
  } else {
    Late_flg = (ushort)Late_flg;
    Late = Late_flg * pEm->Hokan_flg;
    V.vx = pP_ptr->Old_x;
    V.vy = pP_ptr->Old_y;
    V.vz = pP_ptr->Old_z;
    gte_LoadAverage12((VECTOR *)&pP_ptr->Pos_x, &V, 0x1000 - Late, Late, (VECTOR *)&pP_ptr->Pos_x);
    pEm->Hokan_flg--;
    rot_data_set03(i, pP_ptr, no, Late_flg);
  }
  pP_top->Old_x = pP_top->Pos_x;
  pP_top->Old_y = pP_top->Pos_y;
  pP_top->Old_z = pP_top->Pos_z;
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

void Parts_down(PARTS_W *pP_ptr, MATRIX *wm) {
  ENEMY_WORK *pEm;
  SVECTOR Sv;
  VECTOR Pos_bak;
  MATRIX M;
  long Ground;
  long Ground2;
  ulong Rate;
  ulong Rate2;
  long i;

  pEm = G.pEm;
  if (pP_ptr->Timer3 == 0) {
    Sv.vy = pP_ptr->Old_x;
    Sv.vx = Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = pP_ptr->Old_z;
    Sv.vy = pP_ptr->Old_y;
    ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pP_ptr->Old_x);
    pP_ptr->Timer3 = 3;
    pP_ptr->Timer2 = 15;
  }
  if (pP_ptr->Timer3 > 1) {
    Pos_bak = *(VECTOR *)pP_ptr->Workm.t;
    Ground = Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 100, 0x2000, 1);
    wm->t[0] += pP_ptr->Old_x;
    wm->t[1] += (pP_ptr->Old_y += pP_ptr->Timer1);
    wm->t[2] += pP_ptr->Old_z;
    Ground2 = Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 100, 0x2000, 1);
    if (Ground > Ground2) {
      *(VECTOR *)pP_ptr->Workm.t = Pos_bak;
      pP_ptr->Old_x >>= 2;
      pP_ptr->Old_z >>= 2;
      pP_ptr->Old_x *= -1;
      pP_ptr->Old_z *= -1;
    }
    if (wm->t[1] > Ground) {
      pP_ptr->Timer3--;
      wm->t[1] -= pP_ptr->Old_y;
      pP_ptr->Old_y *= -1;
      pP_ptr->Old_y >>= 2;
      pP_ptr->Old_x >>= 2;
      pP_ptr->Old_z >>= 2;
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR(0x7D0, Rnd() << 4), &pP_ptr->Workm, 0, 0);
      if (pP_ptr->Timer3 == 1) {
        pP_ptr->Be_flg &= ~PBE_ACTIVE;
        Esp_kill(0xFF05, &pP_ptr->Workm);
      }
    }
  }
  if (pP_ptr->Old_x2 != 0xFF && pP_ptr->Timer2 >= 0) {
    Sv.vx = pP_ptr->Old_x2;
    Sv.vy = pP_ptr->Old_y2;
    Sv.vz = pP_ptr->Old_z2;
    RotMatrix(&Sv, &M);
    Rate = 0x1000 - (pP_ptr->Timer2 << 8);
    Rate2 = 0x1000 - Rate;
    for (i = 0; i < 9; i++) {
      ((short *)&pP_ptr->Workm)[i] = (Rate2 * ((short *)&pP_ptr->Workm)[i] >> 12) + (Rate * M.m[0][i] >> 12);
    }
    Matrix_norm_xz(&pP_ptr->Workm, &pP_ptr->Workm);
    pP_ptr->Timer2--;
  }
}

void Parts_bomb(PARTS_W *pP_ptr) {
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Sv1;

  if ((BOMB_FP(pP_ptr)->Cnt0 & 0x7fff) > 28) {
    pP_ptr->Be_flg = 0;
    pP_ptr->Be_flg2 = 0;
    Esp_kill(0xFF05, &pP_ptr->Workm);
  } else {
    BOMB_FP(pP_ptr)->Cnt0++;
  }
  pP_ptr->Workm.t[1] += (BOMB_FP(pP_ptr)->V0_y += BOMB_FP(pP_ptr)->G);
  Sv.vy = BOMB_FP(pP_ptr)->V0_x;
  Sv.vx = Sv.vz = 0;
  RotMatrix(&Sv, &M);
  BOMB_FP(pP_ptr)->V0_z += BOMB_FP(pP_ptr)->Gxz;
  if (BOMB_FP(pP_ptr)->V0_z < 0) {
    BOMB_FP(pP_ptr)->V0_z = 0;
  }
  Sv.vx = BOMB_FP(pP_ptr)->V0_z;
  Sv.vz = 0;
  ApplyMatrixSV(&M, &Sv, &Sv1);
  pP_ptr->Workm.t[0] += Sv1.vx;
  pP_ptr->Workm.t[2] += Sv1.vz;
}

ulong Joint_move2(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong f_num;
  ushort *seq_ptr;

  seq_ptr = (ushort *)((ulong *)Seq_t_ptr + pEm->Move_no * 2);
  f_num = Get_le16(seq_ptr);
  seq_ptr++;
  if (Late_flg & 0xffff0000) {
    seq_ptr = (ushort *)(Seq_t_ptr + Get_le16(seq_ptr) + (f_num - pEm->Move_cnt - 1) * 2);
  } else {
    seq_ptr = (ushort *)(Seq_t_ptr + Get_le16(seq_ptr) + pEm->Move_cnt * 2);
  }
  if (Get_le16(seq_ptr) & 0x100) {
    if (!(Get_le16(pEm->pNow_seq) & 0x100)) {
      J_hokan_set(Kan_t_ptr, Seq_t_ptr, (ushort *)pEm->pNow_seq, Late_flg >> 16);
    }
    pEm->pNow_seq = (ulong *)seq_ptr;
    return J_seq_hokan2(Kan_t_ptr, Seq_t_ptr, (uchar)(ushort)Get_le16(seq_ptr), Late_flg);
  } else {
    pEm->pNow_seq = (ulong *)seq_ptr;
    return J_seq2(Kan_t_ptr, Seq_t_ptr, seq_ptr, (ushort)Late_flg | f_num << 16);
  }
}

ulong J_seq2(ulong Kan_t_ptr, ulong Seq_t_ptr, ushort *pSeq_ptr, ulong Late_flg) {
  MATRIX M1;
  VECTOR Old;
  ulong *data_ptr;
  PARTS_W *pP_ptr;
  ulong i;
  ulong j;
  ulong hokan;
  long Pos_y;
  ulong f_num;
  ENEMY_WORK *pEm;
  ulong ck2;
  ulong ck1;
  ulong ck;
  ulong a;
  long n;

  pEm = G.pEm;
  f_num = Late_flg >> 16;
  pP_ptr = pEm->pSin_parts_ptr;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * ((ushort)Get_le32((void *)(Seq_t_ptr + (pEm->Move_no * 2 + 1) * 4)) + (uchar)(ushort)Get_le16(pSeq_ptr));
  Pos_y = (short)(Get_le32(data_ptr + 1) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pP_ptr->Pos_y = Pos_y >> 12;
  j = i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  hokan = pEm->Hokan_flg;
  j = j;
  if (hokan) {
    Old.vx = pP_ptr->Old_x;
    Old.vy = pP_ptr->Old_y;
    Old.vz = pP_ptr->Old_z;
    Pos_y = (ushort)Late_flg * hokan;
    LoadAverage12((VECTOR *)&pP_ptr->Pos_x, &Old, 0x1000 - Pos_y, Pos_y, (VECTOR *)&pP_ptr->Pos_x);
  }
  pP_ptr->Old_x = pP_ptr->Pos_x;
  pP_ptr->Old_y = pP_ptr->Pos_y;
  pP_ptr->Old_z = pP_ptr->Pos_z;
  data_ptr += 2;
  *(ulong *)&pP_ptr[0].Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
  pP_ptr[0].Rot_z = Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8;
  *(ulong *)&pP_ptr[1].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 1) & 0xfff0) >> 4) | (Get_le32(data_ptr + 1) & 0xfff0000));
  pP_ptr[1].Rot_z = Get_le32(data_ptr + 1) >> 28 | (Get_le32(data_ptr + 2) & 0xff) << 4;
  *(ulong *)&pP_ptr[2].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 2) & 0xfff00) >> 8) | (Get_le32(data_ptr + 2) & 0xfff00000) >> 4);
  pP_ptr[2].Rot_z = Get_le32(data_ptr + 3) & 0xfff;
  *(ulong *)&pP_ptr[3].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 3) & 0xfff000) >> 12) | ((Get_le32(data_ptr + 3) & 0xff000000) >> 8 | (Get_le32(data_ptr + 4) & 0xf) << 24));
  pP_ptr[3].Rot_z = (Get_le32(data_ptr + 4) & 0xfff0) >> 4;
  *(ulong *)&pP_ptr[4].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 4) & 0xfff0000) >> 16) | ((Get_le32(data_ptr + 4) & 0xf0000000) >> 12 | (Get_le32(data_ptr + 5) & 0xff) << 20));
  pP_ptr[4].Rot_z = (Get_le32(data_ptr + 5) & 0xfff00) >> 8;
  *(ulong *)&pP_ptr[5].Rot_x = Swap_half32((short)(Get_le32(data_ptr + 5) >> 20) | (Get_le32(data_ptr + 6) & 0xfff) << 16);
  pP_ptr[5].Rot_z = (Get_le32(data_ptr + 6) & 0xfff000) >> 12;
  *(ulong *)&pP_ptr[6].Rot_x = Swap_half32((Get_le32(data_ptr + 7) & 0xfff0) << 12 | (short)(Get_le32(data_ptr + 6) >> 24 | (Get_le32(data_ptr + 7) & 0xf) << 8));
  pP_ptr[6].Rot_z = (Get_le32(data_ptr + 7) & 0xfff0000) >> 16;
  *(ulong *)&pP_ptr[7].Rot_x = Swap_half32((Get_le32(data_ptr + 8) & 0xfff00) << 8 | (short)(Get_le32(data_ptr + 7) >> 28 | (Get_le32(data_ptr + 8) & 0xff) << 4));
  pP_ptr[7].Rot_z = Get_le32(data_ptr + 8) >> 20;
  *(ulong *)&pP_ptr[8].Rot_x = Swap_half32((short)(Get_le32(data_ptr + 9) & 0xfff) | (Get_le32(data_ptr + 9) & 0xfff000) << 4);
  pP_ptr[8].Rot_z = Get_le32(data_ptr + 9) >> 24 | (Get_le32(data_ptr + 10) & 0xf) << 8;
  *(ulong *)&pP_ptr[9].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 10) & 0xfff0) >> 4) | (Get_le32(data_ptr + 10) & 0xfff0000));
  pP_ptr[9].Rot_z = Get_le32(data_ptr + 10) >> 28 | (Get_le32(data_ptr + 11) & 0xff) << 4;
  *(ulong *)&pP_ptr[10].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 11) & 0xfff00) >> 8) | (Get_le32(data_ptr + 11) & 0xfff00000) >> 4);
  pP_ptr[10].Rot_z = Get_le32(data_ptr + 12) & 0xfff;
  *(ulong *)&pP_ptr[11].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 12) & 0xfff000) >> 12) | ((Get_le32(data_ptr + 12) & 0xff000000) >> 8 | (Get_le32(data_ptr + 13) & 0xf) << 24));
  pP_ptr[11].Rot_z = (Get_le32(data_ptr + 13) & 0xfff0) >> 4;
  *(ulong *)&pP_ptr[12].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 13) & 0xfff0000) >> 16) | ((Get_le32(data_ptr + 13) & 0xf0000000) >> 12 | (Get_le32(data_ptr + 14) & 0xff) << 20));
  pP_ptr[12].Rot_z = (Get_le32(data_ptr + 14) & 0xfff00) >> 8;
  *(ulong *)&pP_ptr[13].Rot_x = Swap_half32((short)(Get_le32(data_ptr + 14) >> 20) | (Get_le32(data_ptr + 15) & 0xfff) << 16);
  pP_ptr[13].Rot_z = (Get_le32(data_ptr + 15) & 0xfff000) >> 12;
  *(ulong *)&pP_ptr[14].Rot_x = Swap_half32((Get_le32(data_ptr + 16) & 0xfff0) << 12 | (short)(Get_le32(data_ptr + 15) >> 24 | (Get_le32(data_ptr + 16) & 0xf) << 8));
  pP_ptr[14].Rot_z = (Get_le32(data_ptr + 16) & 0xfff0000) >> 16;
  if (!hokan) {
    do {
      *(ulong *)&pP_ptr->Cdir_x = *(ulong *)&pP_ptr->Rot_x;
      pP_ptr->Cdir_z = pP_ptr->Rot_z;
      RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      pP_ptr++;
    } while (--j);
  } else {
    pEm->Hokan_flg--;
    do {
      if (j > 6) {
        *(ulong *)&pP_ptr->Rot_x &= 0xfff0fff;
        pP_ptr->Rot_z &= 0xfff;
        gte_lddp(0x1000 - Pos_y);
        gte_ldsv((SVECTOR *)((uchar *)pP_ptr + 0x88));
        ck = pP_ptr->Cdir_x - pP_ptr->Rot_x + ANG_180;
        ck1 = pP_ptr->Cdir_y - pP_ptr->Rot_y + ANG_180;
        ck2 = pP_ptr->Cdir_z - pP_ptr->Rot_z + ANG_180;
        if (ck > ANG_360) {
          pP_ptr->Cdir_x += ANG_360 - (((ck & 0x80000000) == 0) << 13);
        }
        if (ck1 > ANG_360) {
          pP_ptr->Cdir_y += ANG_360 - (((ck1 & 0x80000000) == 0) << 13);
        }
        if (ck2 > ANG_360) {
          pP_ptr->Cdir_z += ANG_360 - (((ck2 & 0x80000000) == 0) << 13);
        }
        gte_gpf0();
        gte_lddp(Pos_y);
        gte_ldsv((SVECTOR *)&pP_ptr->Cdir_x);
        gte_gpl12();
        gte_stsv((SVECTOR *)&pP_ptr->Cdir_x);
        RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      } else {
        RotMatrix((SVECTOR *)((uchar *)pP_ptr + 0x88), &M1);
        a = 0x1000 - (0xfff - Pos_y);
        for (n = 0; n < 9; n++) {
          *(short *)((char *)pP_ptr->M + n * 2) = (a * *(short *)((char *)pP_ptr->M + n * 2) >> 12) + ((ulong)(0xfff - Pos_y) * M1.m[0][n] >> 12);
        }
        Matrix_norm_xz((MATRIX *)pP_ptr->M, (MATRIX *)pP_ptr->M);
      }
      pP_ptr++;
    } while (--j);
  }
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

ulong J_seq_hokan2(ulong Kan_t_ptr, ulong Seq_t_ptr, long no, ulong Late_flg) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pEm;
  PARTS_W *pP_top;
  ulong i;
  ulong Late;
  ulong f_num;
  VECTOR V;

  pEm = G.pEm;
  f_num = Get_le16((void *)(Seq_t_ptr + pEm->Move_no * 2 * 4));
  if (Late_flg & 0xffff0000) {
    no = ~no;
    no &= 0xff;
  }
  pP_ptr = pEm->pSin_parts_ptr;
  pP_top = pP_ptr;
  pP_ptr->Pos_y = pP_ptr->Hokan_y + ((pP_ptr->Hokan_add_y * no) >> 8);
  i = 15;
  if (!pEm->Hokan_flg) {
    do {
      pP_ptr->Cdir_x = pP_ptr->Rot_x + ((*(short *)((uchar *)pP_ptr + 0x90) * no) >> 8);
      pP_ptr->Cdir_y = pP_ptr->Rot_y + ((*(short *)((uchar *)pP_ptr + 0x92) * no) >> 8);
      pP_ptr->Cdir_z = pP_ptr->Rot_z + ((*(short *)((uchar *)pP_ptr + 0x8E) * no) >> 8);
      RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      pP_ptr++;
    } while (--i);
  } else {
    Late_flg = (ushort)Late_flg;
    Late = Late_flg * pEm->Hokan_flg;
    V.vx = pP_ptr->Old_x;
    V.vy = pP_ptr->Old_y;
    V.vz = pP_ptr->Old_z;
    gte_LoadAverage12((VECTOR *)&pP_ptr->Pos_x, &V, 0x1000 - Late, Late, (VECTOR *)&pP_ptr->Pos_x);
    pEm->Hokan_flg--;
    rot_data_set03_2(i, pP_ptr, no, Late_flg);
  }
  pP_top->Old_x = pP_top->Pos_x;
  pP_top->Old_y = pP_top->Pos_y;
  pP_top->Old_z = pP_top->Pos_z;
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

void rot_data_set03_2(ulong n, PARTS_W *pP, long Rate, short Hokan) {
  SVECTOR *pAdd;
  SVECTOR Add;
  short Late;
  ulong d2;
  ulong d1;
  ulong d0;
  MATRIX M;
  ulong Late2;
  long i;

  pAdd = &Add;
  Late = 0x1000 - G.pEm->Hokan_flg * Hokan;
  do {
    pAdd->vx = pP->Rot_x + ((ulong)(pP->Old_x2 * Rate) >> 8);
    pAdd->vy = pP->Rot_y + ((ulong)(pP->Old_y2 * Rate) >> 8);
    pAdd->vz = pP->Rot_z + ((ulong)(pP->Old_z2 * Rate) >> 8);
    if (n > 6) {
      *(ulong *)&pP->Cdir_x &= 0x0FFF0FFF;
      pP->Cdir_z &= 0xFFF;
      gte_lddp(0x1000 - Late);
      gte_ldsv((SVECTOR *)&pP->Cdir_x);
      d0 = pAdd->vx - pP->Cdir_x + ANG_180;
      d1 = pAdd->vy - pP->Cdir_y + ANG_180;
      d2 = pAdd->vz - pP->Cdir_z + ANG_180;
      if (d0 > ANG_360) {
        pAdd->vx += ANG_360 - ((d0 & 0x80000000) == 0) * 0x2000;
      }
      if (d1 > ANG_360) {
        pAdd->vy += ANG_360 - ((d1 & 0x80000000) == 0) * 0x2000;
      }
      if (d2 > ANG_360) {
        pAdd->vz += ANG_360 - ((d2 & 0x80000000) == 0) * 0x2000;
      }
      gte_gpf0();
      gte_lddp(Late);
      gte_ldsv(pAdd);
      gte_gpl12();
      gte_stsv((SVECTOR *)&pP->Cdir_x);
      RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    } else {
      RotMatrix(pAdd, &M);
      Late2 = 0x1000 - Late;
      for (i = 0; i < 9; i++) {
        ((short *)pP->M)[i] = (Late2 * ((short *)pP->M)[i] >> 12) + ((ulong)(Late * M.m[0][i]) >> 12);
      }
      Matrix_norm_xz((MATRIX *)pP->M, (MATRIX *)pP->M);
    }
  } while (--n != 0);
}

long Joint_move_p(JOINT_P *pJp, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong *data_ptr;
  PARTS_W *pP_ptr1;
  ulong i;
  ulong j;
  ulong hokan;
  long Pos_y;
  ulong ck;
  ulong ck1;
  ulong ck2;
  ulong f_num;
  ulong top;
  ENEMY_WORK *pEm;
  ushort *pSeq_ptr;
  ulong k;
  ulong Jp_flg;
  PARTS_W *pP_ptr;

  pSeq_ptr = (ushort *)((ulong *)Seq_t_ptr + pJp->Move_no * 2);
  f_num = Get_le16(pSeq_ptr);
  pSeq_ptr++;
  pSeq_ptr = (ushort *)Get_le16(pSeq_ptr) + pJp->Move_cnt;
  pSeq_ptr = (ushort *)(Seq_t_ptr + (ulong)pSeq_ptr);
  pEm = G.pEm;
  f_num = (ushort)Get_le32((void *)(Seq_t_ptr + pJp->Move_no * 2 * 4));
  top = (ushort)Get_le32((void *)(Seq_t_ptr + (pJp->Move_no * 2 + 1) * 4));
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr1 = pP_ptr;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (top + (uchar)(ushort)Get_le16(pSeq_ptr));
  Pos_y = (short)(Get_le32(data_ptr + 1) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pJp->P0_m.t[1] = Pos_y >> 12;
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  hokan = pJp->Hokan_flg;
  data_ptr += 2;
  k = pJp->P0_parts_no;
  Jp_flg = pJp->On_parts_flg;
  Pos_y = Late_flg & 0xffff;
  Pos_y = Pos_y;
  do {
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[0].Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
      pP_ptr[0].Rot_z = Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8;
    }
    if (k == 0) {
      k--;
      *(ulong *)&pJp->P0_sv.vx = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
      pJp->P0_sv.vz = Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8;
      RotMatrix(&pJp->P0_sv, &pJp->P0_m);
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[1].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 1) & 0xfff0) >> 4) | (Get_le32(data_ptr + 1) & 0xfff0000));
      pP_ptr[1].Rot_z = Get_le32(data_ptr + 1) >> 28 | (Get_le32(data_ptr + 2) & 0xff) << 4;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[2].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 2) & 0xfff00) >> 8) | (Get_le32(data_ptr + 2) & 0xfff00000) >> 4);
      pP_ptr[2].Rot_z = Get_le32(data_ptr + 3) & 0xfff;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[3].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 3) & 0xfff000) >> 12) | ((Get_le32(data_ptr + 3) & 0xff000000) >> 8 | (Get_le32(data_ptr + 4) & 0xf) << 24));
      pP_ptr[3].Rot_z = (Get_le32(data_ptr + 4) & 0xfff0) >> 4;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[4].Rot_x = Swap_half32((short)((Get_le32(data_ptr + 4) & 0xfff0000) >> 16) | ((Get_le32(data_ptr + 4) & 0xf0000000) >> 12 | (Get_le32(data_ptr + 5) & 0xff) << 20));
      pP_ptr[4].Rot_z = (Get_le32(data_ptr + 5) & 0xfff00) >> 8;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[5].Rot_x = Swap_half32((short)(Get_le32(data_ptr + 5) >> 20) | (Get_le32(data_ptr + 6) & 0xfff) << 16);
      pP_ptr[5].Rot_z = (Get_le32(data_ptr + 6) & 0xfff000) >> 12;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[6].Rot_x = Swap_half32((Get_le32(data_ptr + 7) & 0xfff0) << 12 | (short)(Get_le32(data_ptr + 6) >> 24 | (Get_le32(data_ptr + 7) & 0xf) << 8));
      pP_ptr[6].Rot_z = (Get_le32(data_ptr + 7) & 0xfff0000) >> 16;
    }
    Jp_flg >>= 1;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr[7].Rot_x = Swap_half32((Get_le32(data_ptr + 8) & 0xfff00) << 8 | (short)(Get_le32(data_ptr + 7) >> 28 | (Get_le32(data_ptr + 8) & 0xff) << 4));
      pP_ptr[7].Rot_z = Get_le32(data_ptr + 8) >> 20;
    }
    Jp_flg >>= 1;
    data_ptr += 9;
    pP_ptr += 8;
  } while (--i);
  Jp_flg = pJp->On_parts_flg;
  if (!hokan) {
    do {
      if (Jp_flg & 1) {
        *(ulong *)&pP_ptr1->Cdir_x = *(ulong *)&pP_ptr1->Rot_x;
        pP_ptr1->Cdir_z = pP_ptr1->Rot_z;
        RotMatrix((SVECTOR *)((uchar *)pP_ptr1 + 0x88), (MATRIX *)pP_ptr1->M);
      }
      Jp_flg >>= 1;
      pP_ptr1++;
    } while (--j);
  } else {
    do {
      if (Jp_flg & 1) {
        *(ulong *)&pP_ptr1->Cdir_x &= 0xfff0fff;
        pP_ptr1->Cdir_z &= 0xfff;
        gte_lddp(Pos_y);
        gte_ldsv((SVECTOR *)&pP_ptr1->Cdir_x);
        ck = pP_ptr1->Rot_x - pP_ptr1->Cdir_x + ANG_180;
        ck1 = pP_ptr1->Rot_y - pP_ptr1->Cdir_y + ANG_180;
        ck2 = pP_ptr1->Rot_z - pP_ptr1->Cdir_z + ANG_180;
        if (ck > ANG_360) {
          pP_ptr1->Rot_x += ANG_360 - (((ck & 0x80000000) == 0) << 13);
        }
        if (ck1 > ANG_360) {
          pP_ptr1->Rot_y += ANG_360 - (((ck1 & 0x80000000) == 0) << 13);
        }
        if (ck2 > ANG_360) {
          pP_ptr1->Rot_z += ANG_360 - (((ck2 & 0x80000000) == 0) << 13);
        }
        gte_gpf0();
        gte_lddp(0x1000 - Pos_y);
        gte_ldsv((SVECTOR *)((uchar *)pP_ptr1 + 0x88));
        gte_gpl12();
        gte_stsv((SVECTOR *)&pP_ptr1->Cdir_x);
        RotMatrix((SVECTOR *)&pP_ptr1->Cdir_x, (MATRIX *)pP_ptr1->M);
      }
      Jp_flg >>= 1;
      pP_ptr1++;
      pJp->Hokan_flg--;
    } while (--j);
  }
  if (++pJp->Move_cnt >= f_num) {
    pJp->Move_cnt = 0;
    return 1;
  }
  return 0;
}
