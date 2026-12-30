#include "types.h"
#include "be_flg.h"
#include "byteorder.h"
#include "gte_types.h"
#include "em_work.h"
#include "game_work.h"
#include "esp_work.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "esp.h"
#include "pad.h"
#include "sca.h"
#include "em_id.h"

/* A Nemesis form (em39). */

/* ENEMY_WORK.Type */
#define EM39_TYPE_LEFT 1

/* ENEMY_WORK.Free as this enemy uses it. */
typedef struct EM39_FREE {
  struct ENEMY_WORK *pEm38; /* 0x1CC: the em38 in the room */
  ushort Atk_wait;  /* 0x1D0: ticks before br00 may attack again */
  ushort Grow_flg;  /* 0x1D2: bit 0 while it grows (mv03) */
  short Dir_ofs;    /* 0x1D4: turn toward the player on top of em38's part, +-0x100 */
} EM39_FREE;

#define EM39_FP(pEm) ((EM39_FREE *)(pEm)->Free)

/* PARTS_W as this enemy uses it. */
typedef struct EM39_PARTS {
  uchar pad00[0x9C];
  short Scale_x;    /* 0x9C */
  short Scale_y;    /* 0x9E */
  short Scale_z;    /* 0xA0 */
  uchar padA2[0xBC - 0xA2];
} EM39_PARTS;

#define EM39_PP(pP) ((EM39_PARTS *)(pP))

extern void (*Em39_type_tbl[2])();
extern void (*Em39_br[])();
extern void (*Em39_mv[])();

short Em39_parts_dir(ENEMY_WORK *pEm, PARTS_W *pP);
void Em39_parts_pos_set(ENEMY_WORK *pEm, PARTS_W *pP, long Scale);
void Em39_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em39_type_call(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em39_Damage(ENEMY_WORK *pEm);
void Em39_Die(ENEMY_WORK *pEm);
void Em39_Scenario(ENEMY_WORK *pEm);
void Em39_Dead(ENEMY_WORK *pEm);
void Em39_br00(ENEMY_WORK *pEm);
void Em39_br01(ENEMY_WORK *pEm);
void Em39_br02(ENEMY_WORK *pEm);
void Em39_br03(ENEMY_WORK *pEm);
void Em39_br04(ENEMY_WORK *pEm);
void Em39_br05(ENEMY_WORK *pEm);
void Em39_br06(ENEMY_WORK *pEm);
void Em39_br07(ENEMY_WORK *pEm);
void Em39_br08(ENEMY_WORK *pEm);
void Em39_br09(ENEMY_WORK *pEm);
void Em39_br0a(ENEMY_WORK *pEm);
void Em39_mv00(ENEMY_WORK *, ulong, ulong);
void Em39_mv01(ENEMY_WORK *, ulong, ulong);
void Em39_mv02(ENEMY_WORK *pEm);
void Em39_mv03(ENEMY_WORK *, ulong, ulong);
void Em39_mv04(ENEMY_WORK *pEm);
void Em39_mv05(ENEMY_WORK *pEm);
void Em39_mv06(ENEMY_WORK *pEm);
void Em39_mv07(ENEMY_WORK *pEm);
void Em39_mv08(ENEMY_WORK *pEm);
void Em39_mv09(ENEMY_WORK *pEm);
void Em39_mv0a(ENEMY_WORK *pEm);
void Em39_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em139(ENEMY_WORK *pEm);

extern void *Em39_routine_0[9];
extern short Em39_dodge_mv01_0[4];
extern short Em39_dodge_mv01_2[4];
extern short Em39_dodge_mv01_1[4];
extern uchar Em39_mv00_mot[0x8];

void *Em39_routine_0[9] = {Em39_Init, Em39_type_call, Em39_Damage, Em39_Die, Em39_Scenario, (void *)0x00000000, (void *)0x00000000, Em39_Dead, (void *)0x00000000};
void (*Em39_br[11])() = {Em39_br00, Em39_br01, Em39_br02, Em39_br03, Em39_br04, Em39_br05, Em39_br06, Em39_br07, Em39_br08, Em39_br09, Em39_br0a};
void (*Em39_mv[12])() = {Em39_mv00, Em39_mv01, Em39_mv02, Em39_mv03, Em39_mv04, Em39_mv05, Em39_mv06, Em39_mv07, Em39_mv08, Em39_mv09, Em39_mv0a, (void *)0x00000000};
short Em39_dodge_mv01_0[4] = {2000, -2500, 2200, 2200};
short Em39_dodge_mv01_2[4] = {2000, 2500, 2200, 2200};
short Em39_dodge_mv01_1[4] = {3000, 0, 2200, 2200};
void (*Em39_type_tbl[2])() = {Em39_Move, Em39_Move};
uchar Em39_mv00_mot[0x8] = {0x00, 0x01, 0x04, 0x00, 0x04, 0x00, 0x00, 0x01};

void Em139(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short n;
  short Gnd;
  ENEMY_WORK *pPl;
  short Add;
  SVECTOR Sv;

  pPl = PL;
  pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP = pP;
  if (pEm->Routine_0) {
    pP = EM39_FP(pEm)->pEm38->pSin_parts_ptr;
    if (pEm->Type & EM39_TYPE_LEFT) {
      Sv.vx = -440;
      Sv.vy = -150;
      Sv.vz = 150;
      pEm->Cdir_y = Em39_parts_dir(EM39_FP(pEm)->pEm38, &pP[12]) + ANG_45 + EM39_FP(pEm)->Dir_ofs;
    } else {
      Sv.vx = -440;
      Sv.vy = -150;
      Sv.vz = -150;
      pEm->Cdir_y = Em39_parts_dir(EM39_FP(pEm)->pEm38, &pP[12]) - 0x100 + EM39_FP(pEm)->Dir_ofs;
    }
    Add = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 8);
    EM39_FP(pEm)->Dir_ofs += Add;
    if (EM39_FP(pEm)->Dir_ofs > 0x100) {
      EM39_FP(pEm)->Dir_ofs = 0x100;
    }
    if (EM39_FP(pEm)->Dir_ofs < -0x100) {
      EM39_FP(pEm)->Dir_ofs = -0x100;
    }
    ApplyMatrixSV(&pP->Workm, &Sv, &Sv);
    pEm->Pos_x = pP->Workm.t[0] + Sv.vx;
    pEm->Pos_y = pP->Workm.t[1] + Sv.vy;
    pEm->Pos_z = pP->Workm.t[2] + Sv.vz;
  }
  ((void (*)(ENEMY_WORK *, ulong *, ulong *))Em39_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  if (EM39_FP(pEm)->Atk_wait) {
    EM39_FP(pEm)->Atk_wait--;
  }
  if (pEm->Spd_z) {
    pEm->Spd_z--;
  }
  if (!(EM39_FP(pEm)->Grow_flg & 1)) {
    pP = pEm->pSin_parts_ptr;
    if (pEm->Spd_x != EM39_PP(pP)->Scale_y) {
      if (pEm->Spd_x < EM39_PP(pP)->Scale_y) {
        EM39_PP(pP)->Scale_y -= pEm->Spd_y + 0x40;
        if (pEm->Spd_x >= EM39_PP(pP)->Scale_y) {
          EM39_PP(pP)->Scale_y = pEm->Spd_x;
        }
      } else {
        EM39_PP(pP)->Scale_y += pEm->Spd_y + 0x40;
        if (pEm->Spd_x <= EM39_PP(pP)->Scale_y) {
          EM39_PP(pP)->Scale_y = pEm->Spd_x;
        }
      }
    }
    n = 0;
    Gnd = Sca_get_ground((VECTOR *)pP[3].Workm.t, 500, 0x2000, 0);
    if (Gnd < pP[3].Workm.t[1]) {
      n++;
    }
    Gnd = Sca_get_ground((VECTOR *)pP[4].Workm.t, 500, 0x2000, 0);
    if (Gnd < pP[4].Workm.t[1]) {
      n++;
    }
    Gnd = Sca_get_ground((VECTOR *)pP[5].Workm.t, 500, 0x2000, 0);
    if (Gnd < pP[5].Workm.t[1]) {
      n++;
    }
    EM39_PP(pP)->Scale_y -= n * 128;
    if (EM39_PP(pP)->Scale_y > 0x1000) {
      EM39_PP(pP)->Scale_y = 0x1000;
    }
    if (EM39_PP(pP)->Scale_y < 0x200) {
      EM39_PP(pP)->Scale_y = 0x200;
    }
    n = EM39_PP(pP)->Scale_y;
    EM39_PP(&pP[1])->Scale_y = n;
    pP[1].Pos_y = n * 0x272 / 4096;
    EM39_PP(&pP[2])->Scale_y = n;
    pP[2].Pos_y = n * 0x4D3 / 4096;
    EM39_PP(&pP[3])->Scale_y = n;
    pP[3].Pos_y = n * 0x5B4 / 4096;
  }
  if (pEm->Routine_0 != RT_DIE) {
    Em_seq_sound(pEm);
  }
}

void Em39_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK **ppEm;
  GAME_WORK *pG;
  ENEMY_WORK *pE;
  ulong i;

  pP = pEm->pSin_parts_ptr;
  pG = &G;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Damage_cnt = DAMAGE_LOCK;
  EM39_FP(pEm)->Atk_wait = 0;
  EM39_FP(pEm)->Grow_flg = 0;
  switch (EM39_FP(pEm)->Dir_ofs) {
  }
  pEm->Spd_x = 0x800;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 0;
  pEm->Hit_top = 0;
  pEm->Hit_rate0 = 0;
  pEm->Hit_rate1 = 0;
  pEm->Hit_r = 0;
  pEm->unk140 = 0;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr;
  pEm->Neck_no = 0;
  pEm->Max_life = pEm->Life = -1;
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  EM39_FP(pEm)->pEm38 = 0;
  ppEm = &pG->pEnemy[2];
  do {
    pE = *ppEm;
    if (pE->Id == EM_TUISEKI3) {
      EM39_FP(pEm)->pEm38 = pE;
    }
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  pP = pEm->pSin_parts_ptr;
  pP[0].Be_flg |= PBE_CUT_CK;
  pP[3].Be_flg |= PBE_CUT_CK;
  pEm->Be_flg |= BE_PARTS_SCALE;
  pP = pEm->pSin_parts_ptr;
  pP[0].Be_flg |= PBE_SCALE;
  EM39_PP(&pP[0])->Scale_x = 0x1000;
  EM39_PP(&pP[0])->Scale_y = 0x800;
  EM39_PP(&pP[0])->Scale_z = 0x1000;
  pP[1].Be_flg |= PBE_SCALE;
  EM39_PP(&pP[1])->Scale_x = 0x1000;
  EM39_PP(&pP[1])->Scale_y = 0x800;
  EM39_PP(&pP[1])->Scale_z = 0x1000;
  pP[2].Be_flg |= PBE_SCALE;
  EM39_PP(&pP[2])->Scale_x = 0x1000;
  EM39_PP(&pP[2])->Scale_y = 0x800;
  EM39_PP(&pP[2])->Scale_z = 0x1000;
  pP[3].Be_flg |= PBE_SCALE;
  EM39_PP(&pP[3])->Scale_x = 0x1000;
  EM39_PP(&pP[3])->Scale_y = 0x800;
  EM39_PP(&pP[3])->Scale_z = 0x1000;
  SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  i = 6;
  pP = pEm->pSin_parts_ptr;
  do {
    pP->Be_flg |= PBE_SCALE;
    EM39_PP(pP)->Scale_x = 0x1000;
    EM39_PP(pP)->Scale_y = 0;
    EM39_PP(pP)->Scale_z = 0x1000;
    Em39_parts_pos_set(pEm, pP, 0);
    pP++;
  } while (--i != 0);
}

void Em39_type_call(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em39_type_tbl[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em39_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em39_br[pEm->Routine_1])(pEm);
  (*Em39_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em39_br00(ENEMY_WORK *pEm) {
  short Goto0;
  short Goto2;
  short Dir_ck;
  ENEMY_WORK *pPl = PL;
  short Goto1;
  ulong L = pEm->L_pl;

  Goto0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Goto1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  Goto2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir_ck = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + ANG_90, 0x264);
  if (L < 7000 && Goto1 == 0 && EM39_FP(pEm)->Atk_wait == 0 && pEm->Spd_z == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em39_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0x3F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer0 = (Rnd() & 0x3F) + 60;
    pEm->Spd_x = 0x400;
    pEm->Spd_y = 0;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x40);
    if (pEm->Timer0-- == 0) {
      SET_MOTION_W(pEm, ((Rnd() & 0xF) << 8) + 0x3F0000 + Em39_mv00_mot[(Rnd() >> (Rnd() & 3)) & 7]);
      pEm->Timer0 = (Rnd() & 0x3F) + 60;
    }
    break;
  }
  if (pEm->Cdir_z > -128) {
    pEm->Cdir_z -= 8;
    if (pEm->Cdir_z < -128) {
      pEm->Cdir_z = -128;
    }
  }
}

void Em39_br01(ENEMY_WORK *pEm) {
}

void Em39_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Hit;
  long Dir;
  PARTS_W *pP;
  long Old;
  PL_HIT H;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Timer2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1);
    SET_MOTION(pEm, 2, 0, 0x1F, 0);
    if (pEm->Timer2 == 1) {
      pEm->Move_no++;
    }
    pEm->Routine_2 = 1;
    pEm->Spd_x = 0x1000;
    pEm->Spd_y = 0x50;
    pEm->Timer3 = 0;
  case 1:
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM39_FP(pEm)->Atk_wait = (Rnd() & 0x3F) + 90;
      if (pPl->Life < 100) {
        EM39_FP(pEm)->Atk_wait = (Rnd() & 0x3F) + 120;
      }
      if (pPl->Life < 20) {
        EM39_FP(pEm)->Atk_wait = (Rnd() & 0x7F) + 150;
      }
    }
    if (pPl->Damage_cnt) {
      pEm->Timer3 = -0x80;
    }
    if (Get_le16(pEm->pNow_seq) & 0x200 && pPl->Damage_cnt == 0) {
      pEm->Timer3 = -0x80;
      Hit = 0;
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 1200;
      Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
      Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
      Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
      Hit |= Em_at_point_ck(&pP[5].Workm, (struct HIT_SV *)&Sv, pPl);
      if (Hit) {
        Old = pEm->Cdir_y;
        pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
        pEm->Cdir_y -= ANG_90;
        if (pEm->Move_no == 3) {
          pEm->Cdir_y += ANG_180;
        }
        Dir = pEm->Cdir_y;
        Hit = Cdir_ck(pEm, pPl);
        pEm->Cdir_y = Old;
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE_W(pPl, (Hit + 4) << 8 | RT_DAMAGE);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        Dir -= ANG_180;
        if (Hit) {
          Dir += ANG_180;
        }
        Goto01(pPl, Dir, ANG_45);
        Snd_se_enem(1, pEm);
        Hit = Pl_life_down(10, 1);
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
        pEm->Spd_x = 0;
        pEm->Spd_y = 0;
      }
    }
    break;
  }
  if (EM39_FP(pEm)->pEm38->Pos_y == 0) {
    if (pEm->Timer2 == 1) {
      if (pEm->Move_cnt > 11 && pEm->Move_cnt < 18) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_2;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
      if (pEm->Move_cnt > 16 && pEm->Move_cnt < 21) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_1;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
      if (pEm->Move_cnt > 19 && pEm->Move_cnt < 24) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_0;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
    } else {
      if (pEm->Move_cnt > 11 && pEm->Move_cnt < 18) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_0;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
      if (pEm->Move_cnt > 16 && pEm->Move_cnt < 21) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_1;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
      if (pEm->Move_cnt > 19 && pEm->Move_cnt < 24) {
        H.pPos = &pEm->Pos_x;
        H.pSize = Em39_dodge_mv01_2;
        H.Dir = pEm->Cdir_y;
        H.Flg = 0x43;
        Pl_dodge_ck(pEm->pSin_parts_ptr->Workm.t, &pEm->Pos_x, &H, PL);
      }
    }
    if (pEm->Cdir_z < 0) {
      pEm->Cdir_z += 16;
      if (pEm->Cdir_z > 0) {
        pEm->Cdir_z = 0;
      }
    }
  }
}

void Em39_br02(ENEMY_WORK *pEm) {
}

void Em39_mv02(ENEMY_WORK *pEm) {
}

void Em39_br03(ENEMY_WORK *pEm) {
}

void Em39_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long S;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0x3F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer0 = 0;
    pEm->Timer1 = 0;
    EM39_FP(pEm)->Grow_flg |= 1;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x40);
    pP = pEm->pSin_parts_ptr;
    S = EM39_PP(pP)->Scale_y;
    S += 0x80;
    if (S > 0x1000) {
      S = 0x1000;
      pEm->Timer1 = 1;
    }
    EM39_PP(&pP[0])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[0], S);
    EM39_PP(&pP[1])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[1], S);
    EM39_PP(&pP[2])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[2], S);
    EM39_PP(&pP[3])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[3], S);
    EM39_PP(&pP[4])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[4], S);
    EM39_PP(&pP[5])->Scale_y = S;
    Em39_parts_pos_set(pEm, &pP[5], S);
    if (pEm->Timer1) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM39_FP(pEm)->Atk_wait = (Rnd() & 0x7F) + 30;
      pP[4].Be_flg &= ~PBE_SCALE;
      pP[5].Be_flg &= ~PBE_SCALE;
      EM39_FP(pEm)->Grow_flg &= ~1;
    }
    pEm->Timer0++;
    if (!(pEm->Move_cnt & 3)) {
      pP = pEm->pSin_parts_ptr;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(0x1900, ((Rnd() << 1) + 0x1800) << 16 | (ushort)(Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call(0x1800, 0x10000000, &pP->Workm, &V, 0);
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1900, ((Rnd() << 1) + 0x1800) << 16 | (ushort)(Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1800, 0x10000000, &pP->Workm, &V, 0);
    }
    break;
  }
}

void Em39_br04(ENEMY_WORK *pEm) {
}

void Em39_mv04(ENEMY_WORK *pEm) {
}

void Em39_br05(ENEMY_WORK *pEm) {
}

void Em39_mv05(ENEMY_WORK *pEm) {
}

void Em39_br06(ENEMY_WORK *pEm) {
}

void Em39_mv06(ENEMY_WORK *pEm) {
}

void Em39_br07(ENEMY_WORK *pEm) {
}

void Em39_mv07(ENEMY_WORK *pEm) {
}

void Em39_br08(ENEMY_WORK *pEm) {
}

void Em39_mv08(ENEMY_WORK *pEm) {
}

void Em39_br09(ENEMY_WORK *pEm) {
}

void Em39_mv09(ENEMY_WORK *pEm) {
}

void Em39_br0a(ENEMY_WORK *pEm) {
}

void Em39_mv0a(ENEMY_WORK *pEm) {
}

void Em39_Damage(ENEMY_WORK *pEm) {
}

void Em39_Die(ENEMY_WORK *pEm) {
}

void Em39_Scenario(ENEMY_WORK *pEm) {
}

void Em39_Dead(ENEMY_WORK *pEm) {
}

short Em39_parts_dir(ENEMY_WORK *pEm, PARTS_W *pP) {
  VECTOR V;
  long X;
  long Z;
  short Dir;

  V.vx = -4000;
  V.vy = 4000;
  V.vz = 0;
  ApplyMatrixLV(&pP->Workm, &V, &V);
  X = V.vx;
  Z = V.vz;
  if (X != 0) {
    Dir = ANG_360 - ((ulong)X >> 31 << 11) - catan((Z << 12) / X);
  } else {
    Dir = ((Z > 0) << 11) + ANG_90;
  }
  return Dir;
}

void Em39_parts_pos_set(ENEMY_WORK *pEm, PARTS_W *pP, long Scale) {
  short *p;
  ulong No;

  No = pP->Parts_no;
  p = (short *)((char *)pEm->pKan_t_ptr + 8);
  p += No * 3;
  pP->Pos_x = (Scale * (short)Get_le16(p)) >> 12;
  pP->Pos_y = (Scale * (short)Get_le16(p + 1)) >> 12;
  pP->Pos_z = (Scale * (short)Get_le16(p + 2)) >> 12;
}
