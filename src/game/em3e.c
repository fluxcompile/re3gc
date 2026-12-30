#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "em_sub.h"
#include "sub.h"
#include "game_data.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sound.h"
#include "misc_bgm.h"
#include "root_ck.h"
#include "md_sub.h"
#include "room.h"

/* Helicopter (em3e): HELI_NOR (0x3e) and HELI (0x3f). */

/* ENEMY_WORK.Type */
#define EM3E_TYPE_5_PARTS 1 /* the model with 5 parts, room 50E's; else the one with 8 */

/* ENEMY_WORK as this enemy uses it. */
typedef struct EM3E_WORK {
  uchar pad0[0x124];
  short Spd2_x;          /* 0x124: added to Pos_x each frame */
  short Spd2_y;          /* 0x126 */
  short Spd2_z;          /* 0x128 */
  uchar pad12A[0x14E - 0x12A];
  short Rotor_spd;       /* 0x14E: rotor turn per frame */
  uchar pad150[0x1C4 - 0x150];
  ulong Routine_keep;    /* 0x1C4: Routine_0..3 to return to after a damage */
  uchar pad1C8[4];
  uchar Parts_n;         /* 0x1CC */
  uchar Rotor0;          /* 0x1CD: part index of the first rotor */
  uchar Hide0;           /* 0x1CE */
  uchar Rotor1;          /* 0x1CF: part index of the second rotor */
  uchar Yure_r0;         /* 0x1D0 */
  uchar Bob_r0;          /* 0x1D1: the vertical bob (Pos_y), as Yure_* for the roll */
  uchar Yure_cnt;        /* 0x1D2 */
  uchar Bob_cnt;         /* 0x1D3 */
  uchar Yure_max;        /* 0x1D4 */
  uchar Bob_max;         /* 0x1D5 */
  uchar pad1D6[2];
  ushort Cnt;            /* 0x1D8 */
  short Tmp_y;           /* 0x1DA */
  short Tmp_x;           /* 0x1DC */
  short Tmp_dx;          /* 0x1DE */
  ushort Timer;          /* 0x1E0: frames on screen */
  ushort Dir;            /* 0x1E2 */
  ushort Wait;           /* 0x1E4 */
  short Tilt;            /* 0x1E6: pitch added to the body, follows Spd_x */
  short Life_keep;       /* 0x1E8 */
} EM3E_WORK;

#define EW(pEm) ((EM3E_WORK *)(pEm))

/* PARTS_W as this enemy uses it. */
typedef struct EM3E_PARTS {
  ulong Be_flg;          /* 0x00 */
  uchar pad04[4];
  ulong pTmd;            /* 0x08 */
  uchar pad0C[8];
  short M[3][3];         /* 0x14 */
  uchar pad26[0x40 - 0x26];
  MATRIX Workm;          /* 0x40 */
  SVECTOR Cdir;          /* 0x60 */
  uchar pad68[0x9C - 0x68];
  short Scale_x;         /* 0x9C */
  short Scale_y;         /* 0x9E */
  short Scale_z;         /* 0xA0 */
  short Be_flg2;         /* 0xA2 */
  uchar padA4[0xBC - 0xA4];
} EM3E_PARTS;

#define PARTS(pEm) ((EM3E_PARTS *)(pEm)->pSin_parts_ptr)

void Em3e_Init(ENEMY_WORK *, ulong, ulong);
void Em3e_Move(ENEMY_WORK *, ulong, ulong);
void Em3e_Damage(ENEMY_WORK *, ulong, ulong);
void Em3e_Scenario(ENEMY_WORK *, ulong, ulong);
void Em3e_Dead(ENEMY_WORK *);
void Em3e_br00(ENEMY_WORK *);
void Em3e_br01(ENEMY_WORK *);
void Em3e_mv00(ENEMY_WORK *);
void Em3e_mv01(ENEMY_WORK *);
void Em3e_dm00(ENEMY_WORK *);
void Em3e_dm01(ENEMY_WORK *);
void Em3e_dm02(ENEMY_WORK *);
void Em3e_dm03(ENEMY_WORK *);
void Em3e_sce00(ENEMY_WORK *);
void Em3e_sce01(ENEMY_WORK *);
void Em3e_rotor(ENEMY_WORK *pEm);
void Em3e_yure(ENEMY_WORK *pEm);
void Em3e_set_routine(ENEMY_WORK *pEm, ulong Routine_1);
void Em3e_pos_add(ENEMY_WORK *pEm);
void Em3e_dest_ck(ENEMY_WORK *pEm);
void Em3e_parts_hide(ENEMY_WORK *pEm);
void Em3e_parts_show(ENEMY_WORK *pEm);
void Em3e_parts_off(ENEMY_WORK *pEm, ulong No);
void Em3e_shot(ENEMY_WORK *pEm, ulong Mode);
void Em3e_shot_r(ENEMY_WORK *pEm);
void Em3e_shot_l(ENEMY_WORK *pEm);

void (*Em3e_routine_0[8])() = {Em3e_Init, Em3e_Move, Em3e_Damage, Em3e_Damage, Em3e_Scenario, 0, 0, Em3e_Dead};

extern void (*Em3e_dm[31])();
extern void (*Em3e_br[2])();
extern void (*Em3e_mv[2])();
extern void (*Em3e_sce[2])();

void Em3e_gun_flash(ENEMY_WORK *pEm);
void Em3e_rise_init(ENEMY_WORK *pEm);
void Em3e_part_scale(ENEMY_WORK *pEm, ulong No, long Scale);
void Em3e_rise_end(ENEMY_WORK *pEm);
void Em13e(ENEMY_WORK *pEm);

void (*Em3e_dm[31])() = {Em3e_dm03, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm01, Em3e_dm02, Em3e_dm02, Em3e_dm03, Em3e_dm03, Em3e_dm03, Em3e_dm01, Em3e_dm03, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm00, Em3e_dm02, Em3e_dm03, Em3e_dm03, Em3e_dm03, Em3e_dm02, Em3e_dm03, Em3e_dm03, Em3e_dm02, Em3e_dm03, Em3e_dm03, Em3e_dm03, Em3e_dm03};
void (*Em3e_br[2])() = {Em3e_br00, Em3e_br01};
void (*Em3e_mv[2])() = {Em3e_mv00, Em3e_mv01};
void (*Em3e_sce[2])() = {Em3e_sce00, Em3e_sce01};

void Em13e(ENEMY_WORK *pEm) {
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  Em3e_routine_0[pEm->Routine_0](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Em3e_rotor(pEm);
  Em3e_yure(pEm);
  EW(pEm)->Life_keep = pEm->Life;
}

void Em3e_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM_ATD *pAtd;
  PARTS_W *pP;

  SET_MOTION(pEm, 0, 0, 7, 0);
  SET_ROUTINE(pEm, RT_SCE, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  pEm->pHit_m = (MATRIX *)((uchar *)pEm->pSin_parts_ptr + 0x330);
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -2700;
  pEm->Hit_rate0 = 0x78;
  pEm->Hit_rate1 = 0xBC;
  pEm->Hit_r = 2700;
  pEm->unk140 = 0;
  pAtd = (EM_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pAtd->At_w = pAtd->At_d = 2700;
  pAtd->At_h = 4500;
  pAtd->Ofs_x = 0;
  pAtd->Ofs_z = 0;
  pAtd->Ofs_y = 1800;
  pAtd->At_flg = 0;
  pAtd->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  EW(pEm)->Yure_r0 = 0;
  EW(pEm)->Bob_r0 = 0;
  EW(pEm)->Timer = 0;
  EW(pEm)->Wait = 20;
  EW(pEm)->Tilt = 0;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  EW(pEm)->Spd2_x = 0;
  EW(pEm)->Spd2_y = 0;
  EW(pEm)->Spd2_z = 0;
  pP = pEm->pSin_parts_ptr;
  pP->Cdir_x = 0;
  pEm->Neck_flg = 0;
  pP = &pEm->pSin_parts_ptr[1];
  pEm->Neck_no = 4;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = 250;
  } else {
    pEm->Max_life = pEm->Life = 350;
  }
  if (pEm->Type & EM3E_TYPE_5_PARTS) {
    pEm->Routine_1 = 1;
    EW(pEm)->Parts_n = 5;
    EW(pEm)->Rotor0 = 1;
    EW(pEm)->Hide0 = 2;
    EW(pEm)->Rotor1 = 4;
  } else {
    pEm->Routine_1 = 0;
    EW(pEm)->Parts_n = 8;
    EW(pEm)->Rotor0 = 2;
    EW(pEm)->Hide0 = 3;
    EW(pEm)->Rotor1 = 7;
    Em3e_parts_hide(pEm);
  }
  EW(pEm)->Rotor_spd = 272;
  Em3e_parts_off(pEm, EW(pEm)->Hide0);
  Em3e_parts_off(pEm, EW(pEm)->Rotor1);
  SET_MOTION(pEm, 0, 0, 0, 0);
  Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
}

void Em3e_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (G.System_flg & SYS_EASY) {
    if (EW(pEm)->Timer++ > 1800) {
      Em_dead_flg_on(pEm);
    }
  } else {
    if (EW(pEm)->Timer++ > 3600) {
      Em_dead_flg_on(pEm);
    }
  }
  Em3e_br[pEm->Routine_1](pEm);
  Em3e_mv[pEm->Routine_1](pEm, Kan, Seq);
}

void Em3e_br00(ENEMY_WORK *pEm) {
  if (pEm->Pos_x > 20000) {
    pEm->Dest_x = 10000;
    pEm->Dest_z = Rnd() * -25;
  } else {
    pEm->Dest_x = 27000;
    pEm->Dest_z = Rnd() * -25;
  }
  Em3e_set_routine(pEm, 1);
}

void Em3e_mv00(ENEMY_WORK *pEm) {
}

void Em3e_br01(ENEMY_WORK *pEm) {
  HIT_BOX Box;
  HIT_BOX Area;
  long X;
  long Max;
  long Min;

  if (pEm->Timer0 == 0) {
    Box.X = pEm->Dest_x - 450;
    Box.Z = pEm->Dest_z - 450;
    Box.W = 900;
    Box.D = 900;
    Area.X = 10000;
    Area.Z = -25000;
    Area.W = 17000;
    Area.D = 25000;
    if (Hit_ck_box(&pEm->Pos_x, &Box) != 0 || Hit_ck_box(&pEm->Pos_x, &Area) == 0) {
      pEm->Timer0 = 30;
      Em3e_set_routine(pEm, 0);
    }
  } else {
    pEm->Timer0--;
  }
  if (EW(pEm)->Wait != 0) {
    EW(pEm)->Wait--;
  } else {
    Max = pEm->Pos_x + 1800;
    Min = pEm->Pos_x - 1800;
    X = PL->Pos_x;
    if (Max > X && X > Min) {
      EW(pEm)->Wait = (Rnd() & 0x7F) + 10;
      Em3e_shot(pEm, 2);
    }
  }
}

void Em3e_mv01(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      EW(pEm)->Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
      pEm->Spd_x = (Sin8_tbl[(uchar)(EW(pEm)->Dir / 16 + 0x40)] * 240) / 256;
      pEm->Spd_z = ((Sin8_tbl[(uchar)(EW(pEm)->Dir / 16)] * 240) / 256) * -1;
      pEm->Routine_2++;
    case 1:
      Em3e_pos_add(pEm);
  }
}

void Em3e_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em3e_dm[pEm->Damage_no - 1](pEm, Kan, Seq);
  Em3e_pos_add(pEm);
  Em3e_dest_ck(pEm);
  if (pEm->Life < 0) {
    Em_dead_flg_on(pEm);
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    pEm->Spd_x = 0;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    EW(pEm)->Spd2_x = 0;
    EW(pEm)->Spd2_y = 0;
    EW(pEm)->Spd2_z = 0;
    Misc_BgmEventCheck(0);
  }
}

void Em3e_dm00(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;
  SVECTOR Sv;

  pEm->Damage_cnt = 0;
  pP = PARTS(pEm);
  EW(pEm)->Timer += 60;
  pEm->Life = EW(pEm)->Life_keep;
  Sv.vx = 5150;
  Sv.vy = (char)Rnd() * 4;
  Sv.vz = (char)Rnd() * 4;
  Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &Sv, 0);
  *(ulong *)&pEm->Routine_0 = EW(pEm)->Routine_keep;
}

void Em3e_dm01(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;
  SVECTOR Sv;

  pP = PARTS(pEm);
  EW(pEm)->Timer += 60;
  Sv.vx = 5150;
  Sv.vy = (char)Rnd() * 4;
  Sv.vz = (char)Rnd() * 4;
  Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1C00, 0), &pP->Workm, &Sv, 0);
  *(ulong *)&pEm->Routine_0 = EW(pEm)->Routine_keep;
}

void Em3e_dm02(ENEMY_WORK *pEm) {
  switch (pEm->Routine_3) {
    case 0:
      EW(pEm)->Timer += 60;
      EW(pEm)->Tmp_y = 20;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_3++;
      break;
    case 1:
      pEm->Cdir_y += EW(pEm)->Tmp_y;
      EW(pEm)->Tmp_y--;
      if (EW(pEm)->Tmp_y <= 0) {
        pEm->Routine_3++;
      }
      break;
    case 2:
      pEm->Cdir_y -= 3;
      if (pEm->Cdir_y < ANG_270) {
        pEm->Routine_3++;
      }
      break;
    case 3:
      pEm->Damage_cnt = 0;
      pEm->Cdir_y = ANG_270;
      *(ulong *)&pEm->Routine_0 = EW(pEm)->Routine_keep;
  }
}

void Em3e_dm03(ENEMY_WORK *pEm) {
  EW(pEm)->Timer += 60;
  *(ulong *)&pEm->Routine_0 = EW(pEm)->Routine_keep;
}

void Em3e_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  Em3e_sce[pEm->Routine_1](pEm, Kan, Seq);
}

void Em3e_sce00(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
  case 0:
    pEm->Be_flg |= BE_ALWAYS_DRAW;
    pEm->Routine_2++;
  case 1:
    if (pEm->Sce_free0 != 0) {
      pEm->Routine_2++;
      EW(pEm)->Cnt = 0;
    }
    break;
  case 2:
    if (EW(pEm)->Cnt-- == 0) {
      EW(pEm)->Cnt = 2;
      Em3e_parts_show(pEm);
      Em3e_gun_flash(pEm);
      pEm->Sce_free0--;
      if (pEm->Sce_free0 == 0) {
        pEm->Routine_2++;
      }
    }
    break;
  case 3:
    break;
  case 4:
    Em3e_shot_r(pEm);
    pEm->Routine_2 = 3;
    break;
  case 5:
    Em3e_shot_l(pEm);
    pEm->Routine_2 = 3;
    break;
  case 6:
    Em3e_shot_r(pEm);
    Em3e_shot_l(pEm);
    pEm->Routine_2 = 3;
    break;
  }
}

void Em3e_sce01(ENEMY_WORK *pEm) {
  long Scale;
  long Dist;
  long H;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Be_flg |= (BE_NO_DRAW | BE_ALWAYS_DRAW | BE_NO_SCA);
    pEm->Type |= TYPE_SCE;
    Em3e_rise_init(pEm);
    pEm->Routine_2++;
  case 1:
    if (pEm->Sce_free0 == 1) {
      pEm->Sce_free0 = 0;
      pEm->Be_flg ^= BE_NO_DRAW;
      pEm->Routine_2++;
      EW(pEm)->Cnt = 0;
      EW(pEm)->Tmp_y = pEm->Pos_y;
      EW(pEm)->Tmp_x = pEm->Pos_x;
      EW(pEm)->Tmp_dx = pEm->Pos_x - 20000;
    }
    break;
  case 2:
    pEm->Pos_y -= EW(pEm)->Cnt >> 4;
    EW(pEm)->Cnt += 10;
    Dist = EW(pEm)->Tmp_y + 26000;
    H = EW(pEm)->Tmp_y - pEm->Pos_y;
    Scale = (H << 12) / Dist;
    Em3e_part_scale(pEm, 0, Scale);
    Em3e_part_scale(pEm, 1, Scale);
    Em3e_part_scale(pEm, 2, Scale);
    Scale = EW(pEm)->Tmp_dx * H / Dist;
    pEm->Pos_x = EW(pEm)->Tmp_x - Scale;
    if (pEm->Pos_y <= -26000) {
      pEm->Sce_free0 = 1;
      Em3e_rise_end(pEm);
      pEm->Routine_2++;
    }
    break;
  case 3:
    break;
  }
}

void Em3e_Dead(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 == 0) {
    pEm->Spd_x = 0;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    EW(pEm)->Spd2_x = 0;
    EW(pEm)->Spd2_y = 0;
    EW(pEm)->Spd2_z = 0;
    pEm->Routine_2++;
    Em3e_parts_hide(pEm);
  }
}

void Em3e_rise_init(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;
  ulong i;

  i = 0;
  do {
    pP = &PARTS(pEm)[i];
    pP->Be_flg |= PBE_SCALE;
    pP->Scale_x = 0;
    pP->Scale_y = 0;
    pP->Scale_z = 0;
    i++;
  } while (i < 3);
  pP = &PARTS(pEm)[3];
  pP->Be_flg2 ^= BE2_DRAW;
  pP = &PARTS(pEm)[4];
  pP->Be_flg2 ^= BE2_DRAW;
}

void Em3e_part_scale(ENEMY_WORK *pEm, ulong No, long Scale) {
  EM3E_PARTS *pP;

  pP = &PARTS(pEm)[No];
  pP->Scale_x = Scale;
  pP->Scale_y = Scale;
  pP->Scale_z = Scale;
}

void Em3e_rise_end(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;
  ulong i;

  i = 0;
  do {
    pP = &PARTS(pEm)[i];
    pP->Be_flg |= PBE_SCALE;
    pP->Scale_x = 0x1000;
    pP->Scale_y = 0x1000;
    pP->Scale_z = 0x1000;
    i++;
  } while (i < 3);
  pP = &PARTS(pEm)[3];
  pP->Be_flg2 |= BE2_DRAW;
  pP = &PARTS(pEm)[4];
  pP->Be_flg2 |= BE2_DRAW;
}

void Em3e_parts_hide(ENEMY_WORK *pEm) {
  ulong i;
  EM3E_PARTS *pP;

  for (i = 0; i < EW(pEm)->Parts_n; i++) {
    pP = &PARTS(pEm)[i];
    pP->Be_flg2 |= BE2_FLOOR_CLIP;
  }
}

void Em3e_parts_show(ENEMY_WORK *pEm) {
  ulong i;
  EM3E_PARTS *pP;

  for (i = 0; i < EW(pEm)->Parts_n; i++) {
    pP = &PARTS(pEm)[i];
    pP->Be_flg2 &= ~BE2_FLOOR_CLIP;
  }
}

void Em3e_parts_off(ENEMY_WORK *pEm, ulong No) {
  EM3E_PARTS *pP;

  pP = &PARTS(pEm)[No];
  pP->Be_flg2 |= BE2_SEMI_TRANS;
  Md_abr_set((struct MD_OBJ *)pP->pTmd, 1);
}

void Em3e_rotor(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;

  pP = &PARTS(pEm)[EW(pEm)->Rotor0];
  pP->Cdir.vy += EW(pEm)->Rotor_spd;
  RotMatrix(&pP->Cdir, (MATRIX *)pP->M);
  pP = &PARTS(pEm)[EW(pEm)->Rotor1];
  pP->Cdir.vy += EW(pEm)->Rotor_spd;
  RotMatrix(&pP->Cdir, (MATRIX *)pP->M);
  if (PL->Life >= 0) {
    Misc_BgmEventCheck(1);
  }
}

void Em3e_shot(ENEMY_WORK *pEm, ulong Mode) {
  long x;

  x = pEm->Pos_x;
  if (x > 13000 && x < 26000 && pEm->Pos_y > -5200 && pEm->Pos_y < -3600 && Mode != 0) {
    if (x > 13000 && x < 17900) {
      Em3e_shot_r(pEm);
    }
    if (x > 21400 && x < 26000) {
      Em3e_shot_l(pEm);
    }
    if (x > 17900 && x < 21400) {
      if (Mode == 2) {
        Em3e_shot_r(pEm);
        Em3e_shot_l(pEm);
      } else if (Rnd() & 0x80) {
        Em3e_shot_r(pEm);
      } else {
        Em3e_shot_l(pEm);
      }
    }
  }
}

void Em3e_shot_l(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  EM3E_PARTS *pP;

  Sv.vx = 30;
  Sv.vy = 200;
  Sv.vz = 2060;
  pP = &PARTS(pEm)[1];
  Esp_call(ESP_BIT(0, 0, 0xE, ESP_SHELL), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
  Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
}

void Em3e_shot_r(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  EM3E_PARTS *pP;

  Sv.vx = 30;
  Sv.vy = 200;
  Sv.vz = -2060;
  pP = &PARTS(pEm)[1];
  Esp_call(ESP_BIT(0, 0, 0xE, ESP_SHELL), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
  Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
}

void Em3e_gun_flash(ENEMY_WORK *pEm) {
  VECTOR V;
  SVECTOR Sv;
  SVECTOR Rot;
  EM3E_PARTS *pP;

  pP = &PARTS(pEm)[5];
  V.vx = -700;
  V.vy = 2523;
  V.vz = 0;
  Snd_se_stad(0x1022F, (struct SND_POS *)&V.vx, 0, 0);
  Sv.vx = -700;
  Sv.vy = 2523;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1600, 0), &pP->Workm, &Sv, 0);
  Sv.vx = -700;
  Sv.vy = 2884;
  Sv.vz = 0;
  Rot.vx = 0;
  Rot.vy = 0;
  Rot.vz = -ANG_90;
  Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1600, 0), (void *)&pP->Workm, &Sv, (void *)((long)&Rot));
  Sv.vx = -450;
  Sv.vy = 2523;
  Sv.vz = 20;
  Rot.vx = -ANG_90;
  Rot.vy = ANG_135;
  Rot.vz = 0;
  Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1000, 0), (void *)&pP->Workm, &Sv, (void *)((long)&Rot));
  Sv.vx = -850;
  Sv.vy = 2523;
  Sv.vz = -100;
  Rot.vx = -ANG_45;
  Rot.vy = ANG_45;
  Rot.vz = -0x300;
  Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1000, 0), (void *)&pP->Workm, &Sv, (void *)((long)&Rot));
  Sv.vx = -850;
  Sv.vy = 2523;
  Sv.vz = 140;
  Rot.vx = ANG_45;
  Rot.vy = -ANG_45;
  Rot.vz = -0x300;
  Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1000, 0), (void *)&pP->Workm, &Sv, (void *)((long)&Rot));
}

void Em3e_yure(ENEMY_WORK *pEm) {
  EM3E_PARTS *pP;
  SVECTOR Rot;

  pP = PARTS(pEm);
  switch (EW(pEm)->Yure_r0) {
  case 0:
    EW(pEm)->Yure_max = (Rnd() & 0x1F) + 15;
    EW(pEm)->Yure_cnt = EW(pEm)->Yure_max;
    EW(pEm)->Yure_r0++;
  case 1:
    pP->Cdir.vx += 2;
    if (--EW(pEm)->Yure_cnt == 0) {
      EW(pEm)->Yure_cnt = EW(pEm)->Yure_max * 2;
      EW(pEm)->Yure_r0++;
    }
    break;
  case 2:
    pP->Cdir.vx -= 2;
    if (--EW(pEm)->Yure_cnt == 0) {
      EW(pEm)->Yure_cnt = EW(pEm)->Yure_max;
      EW(pEm)->Yure_r0++;
    }
    break;
  case 3:
    pP->Cdir.vx += 2;
    if (--EW(pEm)->Yure_cnt == 0) {
      EW(pEm)->Yure_r0 = 0;
    }
    break;
  }
  switch (EW(pEm)->Bob_r0) {
  case 0:
    EW(pEm)->Bob_max = (Rnd() & 0x1F) + 25;
    EW(pEm)->Bob_cnt = EW(pEm)->Bob_max;
    EW(pEm)->Bob_r0++;
  case 1:
    pEm->Pos_y += 4;
    if (--EW(pEm)->Bob_cnt == 0) {
      EW(pEm)->Bob_cnt = EW(pEm)->Bob_max * 2;
      EW(pEm)->Bob_r0++;
    }
    break;
  case 2:
    pEm->Pos_y -= 4;
    if (--EW(pEm)->Bob_cnt == 0) {
      EW(pEm)->Bob_cnt = EW(pEm)->Bob_max;
      EW(pEm)->Bob_r0++;
    }
    break;
  case 3:
    pEm->Pos_y += 4;
    if (--EW(pEm)->Bob_cnt == 0) {
      EW(pEm)->Bob_r0 = 0;
    }
    break;
  }
  if (pEm->Spd_x != EW(pEm)->Spd2_x) {
    if (pEm->Spd_x > EW(pEm)->Spd2_x) {
      EW(pEm)->Spd2_x += 4;
      if (EW(pEm)->Spd2_x >= pEm->Spd_x) {
        EW(pEm)->Spd2_x = pEm->Spd_x;
      }
    } else {
      EW(pEm)->Spd2_x -= 4;
      if (EW(pEm)->Spd2_x <= pEm->Spd_x) {
        EW(pEm)->Spd2_x = pEm->Spd_x;
      }
    }
  }
  if (pEm->Spd_x > 0) {
    if (EW(pEm)->Tilt < (pEm->Spd_x << 7) / 240) {
      EW(pEm)->Tilt += 4;
    }
  } else {
    if (EW(pEm)->Tilt >= (pEm->Spd_x << 7) / 240) {
      EW(pEm)->Tilt -= 4;
    }
  }
  Rot.vx = pP->Cdir.vx + EW(pEm)->Tilt;
  Rot.vy = 0;
  Rot.vz = 0;
  RotMatrix(&Rot, (MATRIX *)pP->M);
}

void Em3e_set_routine(ENEMY_WORK *pEm, ulong Routine_1) {
  pEm->Routine_1 = Routine_1;
  *(ushort *)&pEm->Routine_2 = 0;
}

void Em3e_pos_add(ENEMY_WORK *pEm) {
  pEm->Pos_x += EW(pEm)->Spd2_x;
  pEm->Pos_y += pEm->Spd_y;
  pEm->Pos_z += pEm->Spd_z;
}

void Em3e_dest_ck(ENEMY_WORK *pEm) {
  HIT_BOX Box;
  HIT_BOX Area;

  if (pEm->Timer0 == 0) {
    Box.X = pEm->Dest_x - 450;
    Box.Z = pEm->Dest_z - 450;
    Box.W = 900;
    Box.D = 900;
    Area.X = 10000;
    Area.Z = -25000;
    Area.W = 17000;
    Area.D = 25000;
    if (Hit_ck_box(&pEm->Pos_x, &Box) != 0 || Hit_ck_box(&pEm->Pos_x, &Area) == 0) {
      pEm->Timer0 = 30;
      if (pEm->Pos_x > 20000) {
        pEm->Dest_x = 10000;
        pEm->Dest_z = Rnd() * -25;
      } else {
        pEm->Dest_x = 27000;
        pEm->Dest_z = Rnd() * -25;
      }
      EW(pEm)->Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
      pEm->Spd_x = Sin8_tbl[(uchar)(EW(pEm)->Dir / 16 + 0x40)] * 240 / 256;
      pEm->Spd_z = Sin8_tbl[(uchar)(EW(pEm)->Dir / 16)] * 240 / 256 * -1;
    }
  } else {
    pEm->Timer0--;
  }
}
