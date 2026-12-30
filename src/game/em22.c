#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "em_func.h"
#include "em_sub.h"
#include "libgte.h"
#include "angle.h"
#include "misc_bgm.h"
#include "pad.h"
#include "root_ck.h"
#include "sub.h"
#include "debug_print.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "sca.h"
#include "item_id.h"
#include "em_id.h"

/* Hunters (em22): HUNTER (0x22) and HUNTER_S (0x24). */

/* ENEMY_WORK.Type; RISE, LEAP and RUN_PAST are hidden until the script clears TYPE_SCE */
#define EM22_TYPE_KIND_MASK 0xF
#define EM22_TYPE_RISE 1        /* comes up out of the water */
#define EM22_TYPE_LEAP 2        /* leaps down to Dest_x, Sce_free0, Dest_z */
#define EM22_TYPE_RUN_PAST 3    /* runs and leaps along fixed points, then is gone */
#define EM22_TYPE_POOL 4        /* starts standing in the water (room 40C) */
#define EM22_TYPE_NO_LEAP 0x100 /* does not leap while Room_flg 0x1F is on */

/* Limb_flg bits: what is blown off */
#define EM22_LIMB_ARM_R 0x1
#define EM22_LIMB_ARM_L 0x2
#define EM22_LIMB_LEG_R 0x4

/* ENEMY_WORK.Free as this enemy uses it. */
typedef struct EM22_FREE {
  short Jump_dir;   /* 0x1CC: direction he turns to in a wall jump */
  uchar Alert;      /* 0x1CE: set once it has seen the player, cleared when it goes idle */
  uchar Wait;       /* 0x1CF: idle count-down */
  short Start_x;    /* 0x1D0: where the wall jump started */
  short Start_z;    /* 0x1D2 */
  short Jump_flg;   /* 0x1D4: set while in the air */
  short Dest_x;     /* 0x1D6 */
  short Dest_z;     /* 0x1D8 */
  uchar Stuck_cnt;  /* 0x1DA: ticks of running against a wall or another enemy */
  uchar Limb_flg;   /* 0x1DB: limbs blown off by a grenade, EM22_LIMB_* */
  uchar Rno2_bak;   /* 0x1DC */
  uchar Rno3_bak;   /* 0x1DD */
  uchar Dm_ignore;  /* 0x1DE: the next hit gets no reaction */
  uchar Land_flg;   /* 0x1DF: 0 while a pool hunter (EM22_TYPE_POOL) is in the water, 2 once it is out, 1 otherwise */
  uchar unk1E0;     /* 0x1E0 */
  uchar pad1E1;     /* 0x1E1 */
  uchar Leg_dm;     /* 0x1E2: low-zone hits, up to 3; 0xFF once lamed (fourth low hit, freeze): walks, no run */
  uchar Atk_cnt;    /* 0x1E3: ticks into the current attack */
  uchar Twitch_cnt; /* 0x1E4: ticks to the next twitch of the dead body, up to Run_cnt */
  char Run_cnt;     /* 0x1E5: ticks of running at the player */
  uchar Behead_flg; /* 0x1E6: set by a kill in mv06: he goes to mv0c, not back to mv01 */
  char Kill_timer;  /* 0x1E7: count-down; no kill (mv06/mv0d) or mv0f while set */
  short Start_y;    /* 0x1E8: never read */
  short Spd_y;      /* 0x1EA: vertical speed of the jump */
  short Atk_r;      /* 0x1EC: radius of the claw/mouth hit point (Em_at_point_ck) */
  uchar Dm_side;    /* 0x1EE: Damage_flg bit 4: which flinch, and the push direction */
  uchar Atk_timer;  /* 0x1EF: count-down after a broken-off slash; no attack from the run while set */
  short Spd_x_bak;  /* 0x1F0: Spd_x after the move; the push speed when hit */
  ushort Hop_timer; /* 0x1F2: count-down; no turning hop (motion 0x1D) while set */
  uchar Pl_free;    /* 0x1F4: Em22_pl_free_ck each tick; the death pose while dying */
  uchar Mirror;     /* 0x1F5: picks the mirror motion of a pair (wall jump 0x13/0x15, 0x14/0x16; mv09) */
  uchar Leap_ll;    /* 0x1F6: L_pl during a leap, cut to a byte; a third of that in mv06 */
  uchar Rifle_cnt;  /* 0x1F7: assault rifle hits; only every third gets a reaction */
  short Wall_x;     /* 0x1F8: wall point of the wall jump */
  short Wall_z;     /* 0x1FA */
} EM22_FREE;

#define EM22_FP(pEm) ((EM22_FREE *)(pEm)->Free)

long Em22_seq_sound(ENEMY_WORK *pEm);
long Em22_ck_routine(ENEMY_WORK *pEm, ushort Routine);

static void (*Em22_sce[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*Em22_dm[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em122(ENEMY_WORK *pEm);
void Em22_Init(ENEMY_WORK *pEm);
void Em22_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br00(ENEMY_WORK *pEm);
void Em22_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br01(ENEMY_WORK *pEm);
void Em22_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br02(ENEMY_WORK *pEm);
void Em22_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Em22_leap_ck(ENEMY_WORK *pEm);
long Em22_leap_ok_ck(ENEMY_WORK *pEm);
void Em22_br03(ENEMY_WORK *pEm);
void Em22_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br04(ENEMY_WORK *pEm);
void Em22_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br05(ENEMY_WORK *pEm);
void Em22_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br06(ENEMY_WORK *pEm);
void Em22_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Em22_wall_jump_ck(ENEMY_WORK *pEm);
void Em22_br07(void);
void Em22_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br08(ENEMY_WORK *pEm);
void Em22_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br09(void);
void Em22_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br0a(void);
void Em22_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br0b(void);
void Em22_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br0c(void);
void Em22_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br0d(ENEMY_WORK *pEm);
void Em22_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_br0e(void);
void Em22_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Em22_sidestep_ck(ENEMY_WORK *pEm);
void Em22_br0f(void);
void Em22_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_emerge_splash(ENEMY_WORK *);
void Em22_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_set_blood(ENEMY_WORK *pEm);
void Em22_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_dm_freeze(ENEMY_WORK *pEm);
void Em22_dm_fire(ENEMY_WORK *pEm);
void Em22_dm_acid(ENEMY_WORK *);
void Em22_dm_bomb(ENEMY_WORK *pEm);
void Em22_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_die_freeze(ENEMY_WORK *pEm);
void Em22_die_fire(ENEMY_WORK *pEm);
void Em22_die_fire_s(ENEMY_WORK *pEm);
void Em22_die_acid(ENEMY_WORK *);
void Em22_die_bomb(ENEMY_WORK *pEm);
void Em22_die_bomb_s(ENEMY_WORK *pEm);
void Em22_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em122(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldamege_Em124(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em124(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em22_water(ENEMY_WORK *pEm);
long Em22_pl_free_ck(void);
long Em22_kill_ck(void);
long Em22_head_spray(ENEMY_WORK *pEm);
long Em22_land_ck(ENEMY_WORK *pEm);

ushort Em22_life[16] = {99, 72, 120, 72, 120, 99, 94, 72, 72, 99, 72, 94, 94, 120, 94, 99}; /* Life, by a random index */
ushort Em22_life_easy[16] = {59, 72, 99, 72, 99, 59, 72, 59, 59, 59, 72, 99, 72, 59, 72, 59}; /* Life when G.System_flg & SYS_EASY */
void (*Em22_routine_0[8])() = {Em22_Init, Em22_Move, Em22_Damage, Em22_Die, Em22_Scenario, 0, 0, Em22_Dead};
static void (*Em22_br[16])() = {Em22_br00, Em22_br01, Em22_br02, Em22_br03, Em22_br04, Em22_br05, Em22_br06, Em22_br07, Em22_br08, Em22_br09, Em22_br0a, Em22_br0b, Em22_br0c, Em22_br0d, Em22_br0e, Em22_br0f};
static void (*Em22_mv[16])() = {Em22_mv00, Em22_mv01, Em22_mv02, Em22_mv03, Em22_mv04, Em22_mv05, Em22_mv06, Em22_mv07, Em22_mv08, Em22_mv09, Em22_mv0a, Em22_mv0b, Em22_mv0c, Em22_mv0d, Em22_mv0e, Em22_mv0f};
uchar Em22_behead_parts[4] = {0, 1, 2, 5};
char Em22_swallow_time[8] = {13, 45, 52, 52, 57, 57, 59, 0}; /* Pldie_Em124: Timer0 at which each part is hidden */
char Em22_swallow_parts[8] = {1, 0, 4, 7, 2, 5, 8, 0}; /* Pldie_Em124: part hidden */

void Em122(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  (*Em22_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  pEm->Ofs_y = pEm->pSin_parts_ptr->Pos_y + 800;
  if (pEm->Ofs_y > 0) {
    pEm->Ofs_y = 0;
  }
  if (EM22_FP(pEm)->Land_flg) {
    if (EM22_FP(pEm)->Jump_flg) {
      pEm->At_w = pEm->At_d = 600;
    } else if (pEm->At_w < 800) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
  } else if (pEm->At_w < 600) {
    pEm->At_w += 50;
    pEm->At_d = pEm->At_w;
  }
  if (pEm->Water) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water && (pEm->Move_cnt & 15) == 1 && pEm->Spd_x > 10) {
      Em22_water(pEm);
    } else {
      pP = pEm->pSin_parts_ptr + 16;
      if (pP->Workm.t[1] > pEm->Water && (pEm->Move_cnt & 15) == 1 && pEm->Spd_x > 10) {
        Em22_water(pEm);
      }
    }
  }
}

void Em22_Init(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  EM_ATD *pAtd;

  SET_MOTION(pEm, 0, 0, 0xF, 0);
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  Kage_work_set(&pEm->pKage_work, 0, 0x3e803e8, 0, pEm->pSin_parts_ptr[1].Workm.t);
  pEm->pHit_m = &pEm->pSin_parts_ptr[2].Workm;
  pEm->Hit_bot = 1600;
  pEm->Hit_top = -1000;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 188;
  pEm->Hit_r = 600;
  pEm->unk140 = 0;
  pEm->Spray_no = pEm->Spray_cnt = 0;
  pAtd = (EM_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pAtd->At_w = pAtd->At_d = 800;
  pAtd->At_h = 2000;
  pAtd->Ofs_x = 500;
  pAtd->Ofs_z = 0;
  pAtd->Ofs_y = 0;
  pAtd->At_flg = 0;
  pAtd->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr + 3;
  pEm->Neck_no = 3;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 64;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = Em22_life_easy[(Rnd() >> (Rnd() & 3)) & 0xf];
  } else {
    pEm->Max_life = pEm->Life = Em22_life[(Rnd() >> (Rnd() & 3)) & 0xf];
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 10;
    pEm->Life += 10;
  }
  EM22_FP(pEm)->Dm_ignore = 0;
  EM22_FP(pEm)->Alert = 0;
  EM22_FP(pEm)->Jump_flg = 0;
  EM22_FP(pEm)->unk1E0 = 0;
  EM22_FP(pEm)->Behead_flg = 0;
  EM22_FP(pEm)->Kill_timer = 0;
  EM22_FP(pEm)->Twitch_cnt = 0;
  EM22_FP(pEm)->Atk_timer = 0;
  EM22_FP(pEm)->Leg_dm = 0;
  EM22_FP(pEm)->Stuck_cnt = 0;
  EM22_FP(pEm)->Limb_flg = 0;
  EM22_FP(pEm)->Run_cnt = 0;
  EM22_FP(pEm)->Hop_timer = 150;
  EM22_FP(pEm)->Rifle_cnt = 0;
  EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
  EM22_FP(pEm)->Wait = (Rnd() & 31) + 30;
  EM22_FP(pEm)->Land_flg = 1;
  pP = pEm->pSin_parts_ptr + 1;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 5;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 7;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 8;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 10;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 11;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 12;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 13;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 14;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 15;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 16;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 17;
  pP->Be_flg |= PBE_CUT_CK;
  if (pEm->Id == EM_HUNTER) {
    G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em122;
    pP = pEm->pSin_parts_ptr + 20;
    pP->Be_flg2 = 0;
  } else {
    G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em124;
    G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em124;
  }
  if (pEm->Type == (TYPE_SCE | EM22_TYPE_RISE)) {
    pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW | BE_NO_SCA);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_SCE, 0, 0, 0);
  }
  if (pEm->Type == (TYPE_SCE | TYPE_DIRECT | EM22_TYPE_LEAP)) {
    pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW | BE_NO_SCA);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_SCE, 1, 0, 0);
  }
  if (pEm->Type == (TYPE_SCE | TYPE_DIRECT | EM22_TYPE_RUN_PAST)) {
    pEm->Pos_x = -12945;
    pEm->Pos_z = -11485;
    pEm->Pos_y = -3600;
    pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW | BE_NO_SCA);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_SCE, 3, 0, 0);
  }
  if ((pEm->Type & EM22_TYPE_KIND_MASK) == EM22_TYPE_POOL) {
    EM22_FP(pEm)->Land_flg = 0;
  }
}

void Em22_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  if (Guide_check(pEm->Pos_x, pEm->Pos_z, pEm->nFloor) != 0xff) {
    Root_ck(pEm, (VECTOR *)&pPl->Pos_x, 0, 0);
  } else {
    pEm->Dest_x = pPl->Pos_x;
    pEm->Dest_z = pPl->Pos_z;
  }
  Sca_search(Sca_get_area(pEm->Pos_x, pEm->Pos_z), 0x100, pEm->nFloor);
  EM22_FP(pEm)->Pl_free = Em22_pl_free_ck();
  (*Em22_br[pEm->Routine_1])(pEm);
  (*Em22_mv[pEm->Routine_1])(pEm, Kan, Seq);
  EM22_FP(pEm)->Spd_x_bak = pEm->Spd_x;
  Em_hit_y_set(pEm, 0xfce00001, 0x1f40010);
  if (EM22_FP(pEm)->Kill_timer) {
    EM22_FP(pEm)->Kill_timer--;
  }
  if (EM22_FP(pEm)->Hop_timer) {
    EM22_FP(pEm)->Hop_timer--;
  }
  pEm->pEnemy_ptr = pEm->pEnemy_neck = PL;
  Rot_neck_em(pEm, pEm->Cdir_y);
  if (pEm->Id == EM_HUNTER_S) {
    if (Get_le16(pEm->pNow_seq) & 0x800) {
      pEm->Spray_no = 1;
    }
    Em22_head_spray(pEm);
  }
}

void Em22_br00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong Lpl;
  long Flg;
  short Ck0;
  short Ck1;
  long Sts;

  Lpl = pEm->L_pl;
  pPl = PL;
  Flg = 1;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Sts = pEm->Status_flg & ACT_SEE_PL;
  if (EM22_FP(pEm)->Wait) {
    EM22_FP(pEm)->Wait--;
    if (Lpl < 3000) {
      EM22_FP(pEm)->Wait = 0;
    }
    return;
  }
  if (!EM22_FP(pEm)->Alert) {
    if (Sts) {
      if (Ck1 == 0) {
        EM22_FP(pEm)->Alert = 1;
        EM22_FP(pEm)->Kill_timer = 30;
      } else if (EM22_FP(pEm)->Leg_dm != 0xff) {
        EM22_FP(pEm)->Run_cnt = 0;
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
  }
  if (EM22_FP(pEm)->Alert) {
    if (EM22_FP(pEm)->Leg_dm != 0xff) {
      if (Lpl > 6400 || !EM22_FP(pEm)->Land_flg) {
        EM22_FP(pEm)->Run_cnt = 0;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      } else if (Lpl <= 6400) {
        if (Em22_wall_jump_ck(pEm)) {
          EM22_FP(pEm)->Rno2_bak = 0;
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
          if (Sts) {
            Flg = Em22_leap_ok_ck(pEm);
            if (EM22_FP(pEm)->Pl_free && EM22_FP(pEm)->Land_flg) {
              if (Lpl < 5000 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) &&
                  Em22_ck_routine(pEm, 4 << 8 | RT_MOVE)) {
                if (Flg) {
                  SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
                } else {
                  SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
                }
              }
              if (Lpl < 3000 && Ck1 == 0) {
                if (Em22_leap_ck(pEm)) {
                  if (Flg) {
                    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
                  }
                } else {
                  SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
                }
              }
            }
          }
        }
      }
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
  }
}

void Em22_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->Alert = 0;
      SET_MOTION(pEm, 0, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      Spd_get_hokan(pEm, Kan, Seq, 0);
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
  }
  Add_speedXZ(pEm, 0);
}

void Em22_br01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong L;
  long Flg;
  short Ck1;
  long Near;
  short Ck0;
  long Ck2;
  long Jmp;

  L = pEm->L_pl;
  pPl = PL;
  Flg = 1;
  Ck2 = Em22_wall_jump_ck(pEm);
  Flg = Em22_leap_ok_ck(pEm);
  if (pEm->Timer1) {
    pEm->Timer1--;
  }
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 350);
  if (!EM22_FP(pEm)->Land_flg) {
    Near = (long)pEm->L_pl < 7000;
    if (Near) {
      EM22_FP(pEm)->Alert = 1;
      EM22_FP(pEm)->Kill_timer = 5;
      EM22_FP(pEm)->Run_cnt = 0;
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    }
    return;
  }
  Near = pEm->Status_flg & ACT_SEE_PL;
  if ((long)pEm->L_pl < 2500) {
    Near = 1;
  }
  if (!EM22_FP(pEm)->Alert && Near && !Ck1) {
    EM22_FP(pEm)->Alert = 1;
    if (EM22_FP(pEm)->Kill_timer == 0) {
      EM22_FP(pEm)->Kill_timer = 15;
    }
  }
  if (EM22_FP(pEm)->Alert) {
    if (EM22_FP(pEm)->Leg_dm != 0xff) {
      if (L > 6400) {
        EM22_FP(pEm)->Run_cnt = 0;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
      if (pEm->Timer1 == 0 && EM22_FP(pEm)->Pl_free && (pEm->Status_flg & ACT_SEE_PL)) {
        if (L < 5000 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) &&
            EM22_FP(pEm)->Land_flg) {
          if (Flg) {
            SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
          } else {
            SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
          }
        }
        if (L < 3000 && !Ck1) {
          if (Em22_leap_ck(pEm)) {
            if (EM22_FP(pEm)->Land_flg && Flg) {
              SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
            }
          } else {
            SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
          }
        }
        if (pPl->Life <= 70) {
          if (pEm->Id == EM_HUNTER) {
            if (L < 6400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128) && Em22_kill_ck() &&
                Em22_ck_routine(pEm, 6 << 8 | RT_MOVE)) {
              SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
            }
          } else if (L < 5400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 164) && Em22_kill_ck()) {
            SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
          }
        }
      }
      if ((Rnd() & 15) == 0 && !Ck1 && Ck2) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    } else if (pEm->Timer1 == 0 && EM22_FP(pEm)->Pl_free && (pEm->Status_flg & ACT_SEE_PL)) {
      if (L < 3000 && !Ck1) {
        if (Em22_leap_ck(pEm)) {
          if (EM22_FP(pEm)->Land_flg && Flg) {
            SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
          }
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        }
      }
      if (pPl->Life <= 70) {
        if (pEm->Id == EM_HUNTER) {
          if (L < 6400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128) && Em22_kill_ck() &&
              Em22_ck_routine(pEm, 6 << 8 | RT_MOVE)) {
            SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
          }
        } else if (L < 5400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 164) && Em22_kill_ck()) {
          SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
        }
      }
    }
  } else if (EM22_FP(pEm)->Leg_dm != 0xff && L < 3000) {
    EM22_FP(pEm)->Run_cnt = 0;
    pEm->Move_no = 2;
    pEm->Hokan_flg = 15;
    SET_ROUTINE(pEm, RT_MOVE, 5, 1, 0);
  }
  if (EM22_FP(pEm)->Leg_dm != 0xff) {
    if (L < 2000 && (Rnd() & 7) == 0) {
      if (Rnd() & 1) {
        if (EM22_FP(pEm)->Hop_timer == 0 && Ck0) {
          SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        }
      } else if (Ck2) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    } else if (EM22_FP(pEm)->Hop_timer == 0 && Ck0) {
      if (Rnd() & 1) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
      } else {
        EM22_FP(pEm)->Run_cnt = (Rnd() & 31) + 30;
      }
    }
    if (L > 1800 && L < 6000 && pPl->Routine_1 == PL_MV_WEAPON && pPl->Routine_2 && pPl->pEnemy_ptr == pEm) {
      Jmp = Em22_sidestep_ck(pEm);
      if (Jmp) {
        SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
        pEm->Routine_3 = Jmp;
      }
    }
  }
  if (EM22_FP(pEm)->Kill_timer == 0 && (long)pEm->L_pl < 3000 && pPl->Routine_0 == RT_EM_DAMAGE &&
      !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300) && Em22_ck_routine(pEm, 0xF << 8 | RT_MOVE)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (pPl->Routine_1 == PL_MV_WEAPON && pPl->Routine_2 && pPl->pEnemy_ptr == pEm && (Rnd() & 3) == 1 &&
      (pEm->Status_flg & ACT_SEE_PL) && Flg && L < 5000 && !Ck0 && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) &&
      EM22_FP(pEm)->Land_flg) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (L < 2000) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (Rnd() + 24) & 15);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (Rnd() + 16) & 15);
  }
}

void Em22_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      if (EM22_FP(pEm)->Leg_dm != 0xff) {
        SET_MOTION(pEm, 2, 0, 0xF, 0);
      } else {
        SET_MOTION(pEm, 0x12, 0, 0xF, 0);
      }
    case 1:
      pEm->Timer0 = (Rnd() & 31) + 300;
      pEm->Routine_2 = 2;
      Spd_get_hokan(pEm, Kan, Seq, 0);
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
      if (--pEm->Timer0 == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        EM22_FP(pEm)->Wait = Rnd() & 63;
      }
  }
  Add_speedXZ(pEm, 0);
  Em22_seq_sound(pEm);
}

void Em22_br02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong L;
  long Flg;
  long Ck0;
  long Jmp;
  long St;
  long Add;
  long Ck1;

  L = pEm->L_pl;
  pPl = PL;
  Flg = 1;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 64);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 384);
  St = pEm->Status_flg & ACT_SEE_PL;
  Ck0 = Ck0;
  Flg = Em22_leap_ok_ck(pEm);
  if (++EM22_FP(pEm)->Run_cnt == 90) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (EM22_FP(pEm)->Atk_timer) {
    EM22_FP(pEm)->Atk_timer--;
  }
  if (St && !EM22_FP(pEm)->Atk_timer && L < 3000 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128) &&
      EM22_FP(pEm)->Pl_free) {
    if (Em22_leap_ck(pEm)) {
      if (EM22_FP(pEm)->Land_flg && Flg) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      }
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
    }
  }
  if (St && !EM22_FP(pEm)->Atk_timer && EM22_FP(pEm)->Alert && EM22_FP(pEm)->Pl_free) {
    if (L < 3000 && !Ck1) {
      if (Em22_leap_ck(pEm)) {
        if (EM22_FP(pEm)->Land_flg && Flg) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
      }
    }
    if (L < 5000 && !Ck0 && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) && EM22_FP(pEm)->Land_flg) {
      if (Flg) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
      }
    }
    if (EM22_FP(pEm)->Kill_timer == 0 && pPl->Life <= 70) {
      if (pEm->Id == EM_HUNTER) {
        if (L < 6400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128) && Em22_kill_ck() &&
            Em22_ck_routine(pEm, 6 << 8 | RT_MOVE)) {
          SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
        }
      } else if (L < 5400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 164) && Em22_kill_ck()) {
        SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
      }
    }
  }
  if (pPl->Routine_1 == PL_MV_WEAPON && pPl->Routine_2 && pPl->pEnemy_ptr == pEm) {
    if ((Rnd() & 3) == 1) {
      if (L > 3000 && L < 5000 && !Ck0) {
        Jmp = Em22_sidestep_ck(pEm);
        if (Jmp) {
          SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
          pEm->Routine_3 = Jmp;
        }
      }
    } else if ((Rnd() & 1) && St && L < 5000 && !Ck0 && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) &&
               EM22_FP(pEm)->Land_flg) {
      if (Flg) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
      }
    }
  }
  if (L < 3000) {
    Add = 3000 - L;
    Add /= 20;
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, (Rnd() & 31) + 108 + Add);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 64);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    EM22_FP(pEm)->Stuck_cnt++;
    if (EM22_FP(pEm)->Stuck_cnt > 10 && Flg && !EM22_FP(pEm)->Land_flg && pEm->nFloor == pPl->nFloor &&
        pEm->Pos_y == pPl->Pos_y && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE)) {
      SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    }
    if (EM22_FP(pEm)->Stuck_cnt > 60) {
      EM22_FP(pEm)->Stuck_cnt = 0;
      EM22_FP(pEm)->Run_cnt = 0;
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    }
  }
  if (pEm->At_em_flg & 0x3fff) {
    EM22_FP(pEm)->Stuck_cnt++;
    if (EM22_FP(pEm)->Stuck_cnt > (Rnd() & 15) + 20) {
      if ((Rnd() & 3) == 1) {
        EM22_FP(pEm)->Stuck_cnt = 0;
        Jmp = Em22_sidestep_ck(pEm);
        if (Jmp) {
          SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
          pEm->Routine_3 = Jmp;
        } else if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        }
      } else if ((pEm->Status_flg & ACT_SEE_PL) && Flg && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) &&
                 EM22_FP(pEm)->Land_flg) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      }
    }
  }
}

void Em22_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      Spd_get_hokan(pEm, Kan, Seq, 0);
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
  }
  Add_speedXZ(pEm, 0);
  Em22_seq_sound(pEm);
}

long Em22_leap_ck(ENEMY_WORK *pEm) {
  PARTS_W *pP = pEm->pSin_parts_ptr + 11;

  if ((pEm->Type & EM22_TYPE_NO_LEAP) && Flg_ck(G.Room_flg, 0x1f)) {
    return 1;
  }
  if (__abs(pEm->nFloor - PL->nFloor) > 1) {
    return 1;
  }
  if (pEm->Ground - 1600 > Sca_get_ground((VECTOR *)pP->Workm.t, pEm->At_w, 0x200, 0)) {
    return 1;
  }
  return 0;
}

long Em22_leap_ok_ck(ENEMY_WORK *pEm) {
  if (__abs(pEm->nFloor - PL->nFloor) > 1) {
    return 0;
  }
  if ((pEm->Type & EM22_TYPE_NO_LEAP) && Flg_ck(G.Room_flg, 0x1f)) {
    return 0;
  }
  return 1;
}

void Em22_br03(ENEMY_WORK *pEm) {
  pEm->Spray_no = 0;
}

void Em22_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  PL_HIT Hit0;
  PL_HIT Hit1;
  SVECTOR Sv;
  SVECTOR Sz0;
  SVECTOR Sz1;
  long Ck0;
  long Ck1;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 3, 0, 3, 0);
    pEm->Routine_2 = 1;
    Spd_get_hokan(pEm, Kan, Seq, 0);
    pEm->Timer2 = 0;
    EM22_FP(pEm)->Atk_cnt = 0;
    Sway_set(pEm, 400, 40, pEm->Slope);
  case 1:
    if (EM22_FP(pEm)->Atk_cnt == 4) {
      Snd_se_enem(9, pEm);
    }
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      pP = pEm->pSin_parts_ptr + 11;
      pP->Poly_rgb = 0x808080;
      pP = pEm->pSin_parts_ptr + 12;
      pP->Poly_rgb = 0x808080;
      pP = pEm->pSin_parts_ptr + 13;
      pP->Poly_rgb = 0x808080;
      pEm->Timer1 = (Rnd() & 15) + 10;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Be_flg |= BE_SWAY_RETURN;
      break;
    }
    if (++EM22_FP(pEm)->Atk_cnt < 15 && __abs(PL->nFloor - pEm->nFloor) < 2) {
      Sz0.vx = 700;
      Sz0.vy = 0;
      Sz0.vz = 600;
      Sz0.pad = 1400;
      Hit0.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit0.pSize = (short *)&Sz0;
      Hit0.Dir = pEm->Cdir_y;
      if (pEm->Water) {
        Hit0.Flg = 0x82;
      } else {
        Hit0.Flg = 0x85;
        if ((Rnd() & 3) == 1) {
          Hit0.Flg = 0x82;
        }
      }
      Ck0 = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit0, pPl);
      Sz1.vx = 2000;
      Sz1.vy = 0;
      Sz1.vz = 700;
      Sz1.pad = 1400;
      Hit1.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit1.pSize = (short *)&Sz1;
      Hit1.Dir = pEm->Cdir_y;
      Hit1.Flg = 0x80;
      Ck1 = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit1, pPl);
    }
    if (EM22_FP(pEm)->Atk_cnt == 5) {
      Snd_se_enem(5, pEm);
    }
    if (EM22_FP(pEm)->Atk_cnt > 6 && EM22_FP(pEm)->Atk_cnt < 11) {
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Sv.pad = 800;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sv, pPl) && pEm->Timer2 == 0) {
        pP = pEm->pSin_parts_ptr + 11;
        pP->Poly_rgb = 0x202070;
        pP = pEm->pSin_parts_ptr + 12;
        pP->Poly_rgb = 0x303075;
        pP = pEm->pSin_parts_ptr + 13;
        pP->Poly_rgb = 0x282875;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Sv.vx = Rnd() & 0x3f;
        Sv.vy = 150;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr[8].Workm, &Sv, 0);
        {
          long Ret = Pl_life_down(15, 0);

          if (Ret & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        pEm->Timer2 = 1;
      }
    }
    if (pEm->Timer2 && pEm->Timer2 < 6) {
      if (pEm->Timer2 < 4) {
        Sv.vx = (4 - pEm->Timer2) * 50;
        Sv.vz = 0;
        Add_speedXZ(pPl, pPl->Cdir_y - pEm->Cdir_y);
      }
      pEm->Timer2++;
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
    }
    DPRINTF("sake_timer : %d timer2 : %d\n");
    DPRINTF("sake timer : %d\n");
    DPRINTF("check point0 Timer2 : %d\n");
  }
  Add_speedXZ(pEm, 0);
}

uchar Em22_wall_jump_rate[12] = {5, 7, 12, 17, 22, 25, 28, 30, 31, 32, 0, 0}; /* Em22_mv07/Em22_mv0b: how far along each jump is, by Move_cnt */
static void (*Em22_sce[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em22_sce00, Em22_sce01, Em22_sce02, Em22_sce03};
/* Em22_Damage: the damage routines, by Routine_2. */
static void (*Em22_dm[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em22_sce04, Em22_sce05, Em22_sce06};
/* Em22_Damage: by Damage_no - 1, the Damage_flg bits that let the damage through without a reaction. */
static uchar Em22_dm_mask[30] = {0, 0, 0, 0, 7, 7, 7, 7, 7, 7, 7, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 7, 0, 0, 3, 0, 0, 0};
/* Em22_sce04: by Damage_no - 1, 1 when the hit knocks the hunter down (Em22_sce06). */
uchar Em22_dm_down[30] = {0x0, 0x0, 0x0, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0};

void Em22_br04(ENEMY_WORK *pEm) {
  if (pEm->Move_cnt > 11 && pEm->Move_cnt < 22) {
    pEm->Damage_flg |= DMGF_NO_SPREAD;
  } else {
    pEm->Damage_flg &= ~DMGF_NO_SPREAD;
  }
  if (pEm->Move_cnt == 8 && EM22_FP(pEm)->Land_flg) {
    if (!(Rnd() & 15) || !Em22_leap_ok_ck(pEm)) {
      EM22_FP(pEm)->Atk_timer = 15;
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    }
    if ((long)pEm->L_pl < 2800 && (Rnd() & 1) && !Em22_leap_ck(pEm)) {
      SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
    }
  }
  pEm->Spray_no = 0;
}

void Em22_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  long Life;
  long Goto;
  PL_HIT Hit;
  VECTOR Pos;
  SVECTOR Sv;
  SVECTOR Rv;

  Goto = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 384);
  Rv.vx = 200;
  Rv.vz = 0;
  Rot_vector(pEm->Cdir_y, &Rv, &Rv);
  EM22_FP(pEm)->Dest_x = pPl->Pos_x + Rv.vx;
  EM22_FP(pEm)->Dest_z = pPl->Pos_z + Rv.vz;
  EM22_FP(pEm)->Leap_ll = pEm->L_pl;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 4, 0, 7, 0);
    pEm->Routine_2 = 1;
    Spd_get_hokan(pEm, Kan, Seq, 0);
    EM22_FP(pEm)->Jump_flg = 1;
    pEm->Timer1 = 0;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    EM22_FP(pEm)->Jump_dir = pEm->Ground;
    EM22_FP(pEm)->Atk_cnt = 0;
    EM22_FP(pEm)->Spd_y = 0;
    pEm->Sce_mot = pEm->L_pl;
    if (!EM22_FP(pEm)->Land_flg && pEm->nFloor == pPl->nFloor) {
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_PUSH);
    }
  case 1:
    if (pEm->Move_cnt == 9) {
      if (((pEm->Type & EM22_TYPE_KIND_MASK) == EM22_TYPE_POOL && !EM22_FP(pEm)->Land_flg) ||
          (G.Stage_no == 4 && G.Room_no == 7 && pEm->Water)) {
        Pos.vx = pEm->Pos_x;
        Pos.vy = pEm->Pos_y;
        Pos.vz = pEm->Pos_z;
        Snd_se_stad(0x10201, (struct SND_POS *)&Pos, 0, 0);
      } else {
        Snd_se_enem(2, pEm);
      }
    }
    if (EM22_FP(pEm)->Atk_cnt == 18) {
      Snd_se_enem(10, pEm);
    }
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if ((long)pEm->L_pl > pEm->Sce_mot) {
      if (EM22_FP(pEm)->Spd_y < 280) {
        EM22_FP(pEm)->Spd_y += 40;
      }
    } else if (EM22_FP(pEm)->Spd_y > 0) {
      EM22_FP(pEm)->Spd_y -= 40;
    }
    pEm->Sce_mot = pEm->L_pl;
    if (pEm->Move_cnt > 8 && pEm->Move_cnt < 20 && EM22_FP(pEm)->Land_flg) {
      pEm->Spd_x += EM22_FP(pEm)->Spd_y;
    }
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      if (!EM22_FP(pEm)->Land_flg) {
        pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
        EM22_FP(pEm)->Land_flg = 2;
      }
      pP = pEm->pSin_parts_ptr + 11;
      pP->Poly_rgb = 0x808080;
      pP = pEm->pSin_parts_ptr + 12;
      pP->Poly_rgb = 0x808080;
      pP = pEm->pSin_parts_ptr + 13;
      pP->Poly_rgb = 0x808080;
      EM22_FP(pEm)->Jump_flg = 0;
      if ((long)pEm->L_pl < 3000 && !Goto && (Rnd() & 1) && (pEm->Status_flg & ACT_SEE_PL)) {
        if (Em22_leap_ck(pEm)) {
          if (Em22_leap_ok_ck(pEm)) {
            SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
          }
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        }
      } else {
        pEm->Timer1 = (Rnd() & 0x3F) + 50;
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
          EM22_FP(pEm)->Wait = Rnd() & 0x3F;
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          EM22_FP(pEm)->Kill_timer = 10;
          EM22_FP(pEm)->Run_cnt = 0;
          EM22_FP(pEm)->Alert = 1;
        }
      }
      break;
    }
    if (pEm->Move_cnt > 7 && !EM22_FP(pEm)->Land_flg && Em22_land_ck(pEm)) {
      pEm->At_w = pEm->At_d = 200;
      pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
    }
    if (++EM22_FP(pEm)->Atk_cnt < 16 && __abs(PL->nFloor - pEm->nFloor) < 2) {
      Sv.vx = 1400;
      Sv.vy = 200;
      Sv.vz = 1200;
      Sv.pad = 1200;
      Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit.pSize = (short *)&Sv;
      Hit.Dir = pEm->Cdir_y;
      if (!pEm->Water) {
        if (Rnd() & 1) {
          Hit.Flg = 0xA2;
        } else {
          Hit.Flg = 0x81;
        }
      } else if (Rnd() & 1) {
        Hit.Flg = 0x82;
      } else {
        Hit.Flg = 0x81;
      }
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    }
    if (pEm->Move_cnt > 14 && pEm->Move_cnt < 25) {
      Sv.vx = 400;
      Sv.vy = 0;
      Sv.vz = 0;
      Sv.pad = 800;
      if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sv, pPl) && pEm->Timer1 == 0) {
        pP = pEm->pSin_parts_ptr + 11;
        pP->Poly_rgb = 0x202070;
        pP = pEm->pSin_parts_ptr + 12;
        pP->Poly_rgb = 0x303075;
        pP = pEm->pSin_parts_ptr + 13;
        pP->Poly_rgb = 0x282875;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl) + 2;
        pPl->Routine_2 = 0;
        Snd_se_enem(3, pEm);
        Sv.vx = 0;
        Sv.vy = Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr->Workm, &Sv, 0);
        Life = Pl_life_down(25, 0);
        if (Life & 2) {
          SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
        }
        pEm->Timer1 = 1;
      }
    }
    if (pEm->Timer1 && pEm->Timer1 < 6) {
      if (pEm->Timer1 < 5) {
        pPl->Spd_x = (5 - pEm->Timer1) * 50;
        pPl->Spd_z = 0;
        Add_speedXZ(pPl, pPl->Cdir_y - pEm->Cdir_y);
      }
      pEm->Timer1++;
      Sv.vx = 0;
      Sv.vy = Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
    }
    if (EM22_FP(pEm)->Atk_cnt == 27) {
      Snd_se_enem(4, pEm);
    }
  }
  if (pEm->Move_cnt > 15 && pEm->Water) {
    if (pEm->Water) {
      pP = pEm->pSin_parts_ptr;
      if (pP->Workm.t[1] > pEm->Water && pEm->Timer2 < 2) {
        pEm->Timer2++;
        Em22_water(pEm);
      } else {
        pP = pEm->pSin_parts_ptr + 16;
        if (pP->Workm.t[1] > pEm->Water && pEm->Timer2 < 2) {
          pEm->Timer2++;
          Em22_water(pEm);
        }
      }
    }
  }
  if (pEm->Move_cnt > 9 && (pEm->Type & EM22_TYPE_KIND_MASK) == EM22_TYPE_POOL &&
      !EM22_FP(pEm)->Land_flg && pEm->Timer2 < 2) {
    pEm->Timer2++;
    Em22_water(pEm);
  }
  if (*(short *)&pPl->Routine_0 != Swap16(7 << 8 | RT_MOVE) && EM22_FP(pEm)->Land_flg) {
    Goto00(pEm, EM22_FP(pEm)->Dest_x, EM22_FP(pEm)->Dest_z, 24);
  }
  if (EM22_FP(pEm)->Leap_ll > 4000 && EM22_FP(pEm)->Atk_cnt > 8 &&
      EM22_FP(pEm)->Atk_cnt < 27 && EM22_FP(pEm)->Land_flg) {
    pEm->Spd_x *= 10;
    pEm->Spd_x >>= 3;
  }
  Add_speedXZ(pEm, 0);
}

void Em22_br05(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (EM22_FP(pEm)->Run_cnt < 0x20) {
    EM22_FP(pEm)->Run_cnt++;
  }
}

void Em22_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Add;
  long End;

  switch (pEm->Routine_2) {
    case 0:
      if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) && EM22_FP(pEm)->Hop_timer == 0) {
        EM22_FP(pEm)->Run_cnt = 80;
        SET_MOTION(pEm, 0x1D, 0, 0xF, 0);
        EM22_FP(pEm)->Hop_timer = (Rnd() & 31) + 120;
      } else {
        EM22_FP(pEm)->Run_cnt = 0;
        SET_MOTION(pEm, 2, 0, 0xF, 0);
      }
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      End = Joint_move(pEm, Kan, Seq, 0x100);
      if (EM22_FP(pEm)->Run_cnt <= 32) {
        if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128)) {
          EM22_FP(pEm)->Alert = 1;
          if (EM22_FP(pEm)->Kill_timer == 0) {
            EM22_FP(pEm)->Kill_timer = 50;
          }
          pEm->Timer1 = 0;
          EM22_FP(pEm)->Run_cnt = 0;
          SET_ROUTINE(pEm, RT_MOVE, 1, 1, 0);
        }
      } else {
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128)) {
          Add = 0;
        } else {
          Add = 2;
        }
        EM22_FP(pEm)->Run_cnt += Add;
        if (End) {
          EM22_FP(pEm)->Alert = 1;
          if (EM22_FP(pEm)->Kill_timer == 0) {
            EM22_FP(pEm)->Kill_timer = 50;
          }
          pEm->Timer1 = 0;
          EM22_FP(pEm)->Run_cnt = 0;
          SET_ROUTINE(pEm, RT_MOVE, 1, 1, 0);
        }
        pEm->Spd_x >>= 2;
        Add_speedXZ(pEm, 0);
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, EM22_FP(pEm)->Run_cnt);
  }
}

void Em22_br06(ENEMY_WORK *pEm) {
  if (pEm->Move_cnt > 9 && pEm->Move_cnt < 24) {
    if (pEm->Move_cnt == 10) {
      EM22_FP(pEm)->Spd_y = -250;
      EM22_FP(pEm)->Leap_ll = pEm->L_pl;
      EM22_FP(pEm)->Leap_ll = EM22_FP(pEm)->Leap_ll / 3;
    } else {
      EM22_FP(pEm)->Spd_y += 40;
    }
    if (EM22_FP(pEm)->Leap_ll < (long)pEm->L_pl && EM22_FP(pEm)->Spd_y < 0) {
      EM22_FP(pEm)->Spd_y = 0;
    }
  }
  pEm->Pos_y += EM22_FP(pEm)->Spd_y;
  if (pEm->Pos_y > pEm->nFloor * -1800) {
    pEm->Pos_y = pEm->nFloor * -1800;
    EM22_FP(pEm)->Spd_y = 0;
  }
}

void Em22_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  PARTS_W *pP2;
  PL_HIT Hit;
  SVECTOR Sz;
  SVECTOR Sv;

  Sv.vx = 800;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + ANG_90, &Sv, &Sv);
  EM22_FP(pEm)->Dest_x = pPl->Pos_x + Sv.vx;
  EM22_FP(pEm)->Dest_z = pPl->Pos_z + Sv.vz;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x10, 0, 7, 0);
    pEm->Routine_2 = 1;
    Spd_get_hokan(pEm, Kan, Seq, 0);
    EM22_FP(pEm)->Jump_flg = 1;
    Snd_se_enem(2, pEm);
    pEm->Timer1 = 0;
    pEm->Timer2 = 0;
    EM22_FP(pEm)->Atk_cnt = 0;
    EM22_FP(pEm)->Atk_r = 800;
    EM22_FP(pEm)->Spd_y = 0;
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Jump_flg = 0;
      if (EM22_FP(pEm)->Leg_dm != 0xff) {
        EM22_FP(pEm)->Wait = (Rnd() & 31) + 30;
      } else {
        EM22_FP(pEm)->Wait = (Rnd() & 31) + 15;
      }
      pEm->Timer1 = (Rnd() & 31) + 60;
      EM22_FP(pEm)->Alert = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      if (EM22_FP(pEm)->Behead_flg) {
        SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
      }
    } else {
      if (++EM22_FP(pEm)->Atk_cnt < 18 && __abs(PL->nFloor - pEm->nFloor) < 2) {
        Sz.vx = 2000;
        Sz.vy = 0;
        Sz.vz = 1000;
        Sz.pad = 1400;
        Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
        Hit.pSize = (short *)&Sz;
        Hit.Dir = pEm->Cdir_y;
        if (pEm->Water == 0) {
          Hit.Flg = 0xa3;
          if ((Rnd() & 3) == 1) {
            Hit.Flg = 0x83;
          }
        } else {
          Hit.Flg = 0x83;
        }
        Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      }
      if (EM22_FP(pEm)->Atk_cnt > 8 && EM22_FP(pEm)->Atk_cnt < 18) {
        Sz.vx = 400;
        Sz.vy = Sz.vz = 0;
        *(short *)&Sz.pad = EM22_FP(pEm)->Atk_r;
        if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sz, pPl) && pEm->Timer1++ == 0) {
          long Y0 = pPl->pSin_parts_ptr[1].Workm.t[1];
          long Y1 = pEm->pSin_parts_ptr[9].Workm.t[1];

          if (__abs(Y0 - Y1) > 600) {
            Rumble_pulse(7, 0);
            Rumble_set(3, 250, 4);
            pPl->Routine_0 = RT_DAMAGE;
            pPl->Routine_1 = Cdir_ck(pEm, pPl) + 2;
            pPl->Routine_2 = 0;
            Snd_se_enem(3, pEm);
            Sz.vx = 0;
            Sz.vy = Sz.vz = 0;
            Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr->Workm, &Sz, 0);
            {
              long Ret = Pl_life_down(25, 0);

              if (Ret & 2) {
                SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
              }
            }
          } else {
            EM22_FP(pEm)->Behead_flg = 1;
            pP = pEm->pSin_parts_ptr + 11;
            pP->Poly_rgb = 0x202070;
            pP = pEm->pSin_parts_ptr + 12;
            pP->Poly_rgb = 0x303075;
            pP = pEm->pSin_parts_ptr + 13;
            pP->Poly_rgb = 0x282875;
            Pl_life_down(70, 0);
            pPl->Routine_0 = RT_EM_DIE;
            pPl->Routine_1 = 0;
            pPl->Routine_2 = 0;
            pPl->pEnemy_ptr = pEm;
            pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
            pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
            pPl->Neck_flg |= NECK_OFF;
            pP = pPl->pSin_parts_ptr + 1;
            pP->Be_flg2 = 0;
            pP2 = pEm->pSin_parts_ptr + 20;
            pP2->pTmd = pP->pTmd;
            pP2->Be_flg2 |= 0xb;
            pP2->Be_flg = PBE_ACTIVE;
            pP2->pSuper = &pEm->pSin_parts_ptr[11].Workm;
            pP2->pOya_parts = (ulong *)(pEm->pSin_parts_ptr + 11);
            pP2->Poly_rgb = 0x101040;
            pP2->Pos_x = 63;
            pP2->Pos_y = 1040;
            pP2->Pos_z = -140;
            Snd_se_enem(3, pEm);
            pPl->Be_flg |= BE_GRAB;
            pPl->Damage_cnt |= DAMAGE_LOCK;
            pEm->Be_flg |= BE_GRAB;
            pEm->Damage_cnt |= DAMAGE_LOCK;
            G.System_flg |= SYS_PL_DEAD;
            G.System_flg |= SYS_EM_KILL;
            Rumble_pulse(8, 0);
            Sz.vx = 0;
            Sz.vy = -400;
            Sz.vz = 0;
            Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1400, pPl->Cdir_y), &pPl->pSin_parts_ptr->Workm, &Sz, 0);
          }
        }
        if (pEm->Timer1 && pEm->Timer1 < 5) {
          Sz.vx = 0;
          Sz.vy = Sz.vz = 0;
          Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sz, 0);
        }
      }
      pEm->Cdir_y += Goto00_ck(pEm, EM22_FP(pEm)->Dest_x, EM22_FP(pEm)->Dest_z, 24);
    }
    if (EM22_FP(pEm)->Atk_cnt == 24) {
      Snd_se_enem(4, pEm);
    }
    pEm->Spd_x *= 9;
    pEm->Spd_x /= 10;
  }
  Add_speedXZ(pEm, 0);
  if (pEm->Move_cnt > 8 && pEm->Water) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water && pEm->Timer2 < 3) {
      pEm->Timer2++;
      Em22_water(pEm);
    } else {
      pP = pEm->pSin_parts_ptr + 16;
      if (pP->Workm.t[1] > pEm->Water && pEm->Timer2 < 3) {
        pEm->Timer2++;
        Em22_water(pEm);
      }
    }
  }
}

/* The rectangles at G+0x23F0 (up to 30, ended by a null pointer): x0, z0, x1, z1. */
#define R22(i) (G.pSca_hit_data[i])

long Em22_wall_jump_ck(ENEMY_WORK *pEm) {
  long i;
  long Flg;
  long Dir;
  long Rev;
  VECTOR V;

  if (pEm->Id == EM_HUNTER_S) {
    return 0;
  }
  i = 0;
  Flg = 1;
  EM22_FP(pEm)->Mirror = Rnd() & 1;
  Rev = EM22_FP(pEm)->Mirror;
  Dir = pEm->Cdir_y;
  Dir += ANG_45;
  Dir &= 0xfff;
  EM22_FP(pEm)->Jump_dir = Dir & 0xc00;
  if (Rev == 0) {
    Dir = (Dir & 0x800) ? ((Dir & 0x400) ? 3 : 2) : ((Dir & 0x400) ? 1 : 0);
  } else {
    Dir = (Dir & 0x800) ? ((Dir & 0x400) ? 1 : 0) : ((Dir & 0x400) ? 3 : 2);
  }
  switch (Dir) {
  case 0:
    for (; i < 30 && Flg; i++) {
      if (R22(i) == 0) {
        i = 30;
        break;
      }
      if (pEm->Pos_x > R22(i)[0] + 3500 && pEm->Pos_x < R22(i)[2] - 3500) {
        V.vx = pEm->Pos_x - 2700;
        V.vz = R22(i)[3] + 300;
        Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
        if (__abs(pEm->Pos_z - V.vz) < 1200 && !Flg) {
          if (Rnd() & 1) {
            EM22_FP(pEm)->Wall_x = pEm->Pos_x - 1800;
            EM22_FP(pEm)->Wall_z = V.vz;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x - 3600;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z;
          } else {
            EM22_FP(pEm)->Wall_x = pEm->Pos_x + 1800;
            EM22_FP(pEm)->Wall_z = V.vz;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x + 3600;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z;
          }
        } else {
          Flg = 1;
        }
      }
    }
    break;
  case 1:
    for (; i < 30 && Flg; i++) {
      if (R22(i) == 0) {
        i = 30;
        break;
      }
      if (pEm->Pos_z > R22(i)[1] + 3500 && pEm->Pos_z < R22(i)[3] - 3500) {
        V.vx = R22(i)[2] + 300;
        V.vz = pEm->Pos_z - 2700;
        Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
        if (__abs(pEm->Pos_x - V.vx) < 1200 && !Flg) {
          if (Rnd() & 1) {
            EM22_FP(pEm)->Wall_x = V.vx;
            EM22_FP(pEm)->Wall_z = pEm->Pos_z - 1800;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z - 3600;
          } else {
            EM22_FP(pEm)->Wall_x = V.vx;
            EM22_FP(pEm)->Wall_z = pEm->Pos_z + 1800;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z + 3600;
          }
        } else {
          Flg = 1;
        }
      }
    }
    break;
  case 2:
    for (; i < 30 && Flg; i++) {
      if (R22(i) == 0) {
        i = 30;
        break;
      }
      if (pEm->Pos_x > R22(i)[0] + 3500 && pEm->Pos_x < R22(i)[2] - 3500) {
        V.vx = pEm->Pos_x - 2700;
        V.vz = R22(i)[1] - 300;
        Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
        if (__abs(pEm->Pos_z - V.vz) < 1200 && !Flg) {
          if (Rnd() & 1) {
            EM22_FP(pEm)->Wall_x = pEm->Pos_x - 1800;
            EM22_FP(pEm)->Wall_z = V.vz;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x - 3600;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z;
          } else {
            EM22_FP(pEm)->Wall_x = pEm->Pos_x + 1800;
            EM22_FP(pEm)->Wall_z = V.vz;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x + 3600;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z;
          }
        } else {
          Flg = 1;
        }
      }
    }
    break;
  case 3:
    for (; i < 30 && Flg; i++) {
      if (R22(i) == 0) {
        i = 30;
        break;
      }
      if (pEm->Pos_z > R22(i)[1] + 3500 && pEm->Pos_z < R22(i)[3] - 3500) {
        V.vx = R22(i)[0] - 300;
        V.vz = pEm->Pos_z - 2700;
        Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
        if (__abs(pEm->Pos_x - V.vx) < 1200 && !Flg) {
          if (Rnd() & 1) {
            EM22_FP(pEm)->Wall_x = V.vx;
            EM22_FP(pEm)->Wall_z = pEm->Pos_z - 1800;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z - 3600;
          } else {
            EM22_FP(pEm)->Wall_x = V.vx;
            EM22_FP(pEm)->Wall_z = pEm->Pos_z + 1800;
            EM22_FP(pEm)->Dest_x = pEm->Pos_x;
            EM22_FP(pEm)->Dest_z = pEm->Pos_z + 3600;
          }
        } else {
          Flg = 1;
        }
      }
    }
  }
  if (i == 30) {
    return 0;
  }
  return 1;
}

#undef R22

void Em22_br07(void) {
}

void Em22_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    if (EM22_FP(pEm)->Mirror) {
      SET_MOTION(pEm, 0x15, 0, 3, 0);
    } else {
      SET_MOTION(pEm, 0x13, 0, 3, 0);
    }
    pEm->Routine_2++;
    EM22_FP(pEm)->Start_x = pEm->Pos_x;
    EM22_FP(pEm)->Start_z = pEm->Pos_z;
    pEm->Be_flg |= BE_NO_PUSH;
  case 1:
    if (pEm->Move_cnt > 4) {
      if (pEm->Move_cnt < 11) {
        EM22_FP(pEm)->Jump_flg = 1;
        pEm->Pos_x = EM22_FP(pEm)->Start_x +
                     Em22_wall_jump_rate[pEm->Move_cnt - 5] * (EM22_FP(pEm)->Wall_x - EM22_FP(pEm)->Start_x) / 25;
        pEm->Pos_z = EM22_FP(pEm)->Start_z +
                     Em22_wall_jump_rate[pEm->Move_cnt - 5] * (EM22_FP(pEm)->Wall_z - EM22_FP(pEm)->Start_z) / 25;
      } else {
        pEm->Cdir_y = EM22_FP(pEm)->Jump_dir;
      }
    }
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      if (Rnd() & 3) {
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      } else {
        pEm->Routine_2++;
      }
    }
    break;
  case 2:
    if (EM22_FP(pEm)->Mirror) {
      SET_MOTION(pEm, 0x16, 0, 5, 0);
    } else {
      SET_MOTION(pEm, 0x14, 0, 5, 0);
    }
    pEm->Timer2 = 0;
    pEm->Routine_2++;
    Spd_get_hokan(pEm, Kan, Seq, 0);
  case 3:
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 64);
    if (pEm->Move_cnt == 14) {
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Be_flg &= ~BE_NO_PUSH;
    }
    if (pEm->Move_cnt > 5 && pEm->Move_cnt < 14) {
      pEm->Pos_x = EM22_FP(pEm)->Wall_x +
                   Em22_wall_jump_rate[pEm->Move_cnt - 6] * (EM22_FP(pEm)->Dest_x - EM22_FP(pEm)->Wall_x) / 31;
      pEm->Pos_z = EM22_FP(pEm)->Wall_z +
                   Em22_wall_jump_rate[pEm->Move_cnt - 6] * (EM22_FP(pEm)->Dest_z - EM22_FP(pEm)->Wall_z) / 31;
    } else {
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = pEm->Spd_z = 0;
      }
    }
    if (pEm->Move_cnt == 11) {
      EM22_FP(pEm)->Jump_flg = 0;
      Snd_se_enem(4, pEm);
    }
    EM22_FP(pEm)->Spd_x_bak = pEm->Spd_x;
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Timer1 = (Rnd() & 0x3f) + 15;
      EM22_FP(pEm)->Jump_flg = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM22_FP(pEm)->Wait = (Rnd() & 0x3f) + 20;
      EM22_FP(pEm)->Spd_x_bak = 0;
    }
    if (pEm->Move_cnt <= 5 || pEm->Move_cnt >= 15) {
      Add_speedXZ(pEm, 0);
    }
    if (pEm->Move_cnt == 5) {
      EM22_FP(pEm)->Wall_x = pEm->Pos_x;
      EM22_FP(pEm)->Wall_z = pEm->Pos_z;
    }
    if (pEm->Water) {
      pP = pEm->pSin_parts_ptr;
      if (pP->Workm.t[1] > pEm->Water && !pEm->Timer2) {
        pEm->Timer2 = 1;
        Em22_water(pEm);
      } else {
        pP = pEm->pSin_parts_ptr + 16;
        if (pP->Workm.t[1] > pEm->Water && !pEm->Timer2) {
          pEm->Timer2 = 1;
          Em22_water(pEm);
        }
      }
    }
  }
}

void Em22_br08(ENEMY_WORK *pEm) {
  pEm->Spray_no = 0;
}

void Em22_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1D, 0, 7, 0);
      EM22_FP(pEm)->Hop_timer = (Rnd() & 31) + 120;
      pEm->Routine_2++;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2++;
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      if (pEm->Move_cnt == 10) {
        Snd_se_enem(0, pEm);
      }
      break;
    case 2:
      if (Rnd() & 1) {
        pEm->Timer1 = Rnd() & 31;
      } else {
        pEm->Timer1 = 0;
      }
      EM22_FP(pEm)->Run_cnt = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      break;
  }
  Goto00(pEm, pPl->Pos_x, pPl->Pos_z, (Rnd() & 3) << 4);
  Add_speedXZ(pEm, 0);
}

void Em22_br09(void) {
}

void Em22_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->Jump_flg = 1;
      Snd_se_enem(12, pEm);
      if (EM22_FP(pEm)->Mirror) {
        SET_MOTION(pEm, 0x18, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 0x17, 0, 7, 0);
      }
      EM22_FP(pEm)->Wait = (Rnd() & 31) + 30;
      pEm->Routine_2++;
    case 1:
      EM22_FP(pEm)->Spd_x_bak = 0;
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200) || --EM22_FP(pEm)->Wait == 0) {
        if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45) && (long)pEm->L_pl > 1200 &&
            (long)pEm->L_pl < 4600 && (EM22_FP(pEm)->Pl_free || pPl->Routine_1 == PL_MV_WEAPON)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 7, 2, 0);
        }
      }
  }
  Add_speedXZ(pEm, 0);
}

void Em22_br0a(void) {
}

void Em22_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PARTS_W *pP;
  PL_HIT Hit;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
  case 0:
    if (EM22_FP(pEm)->Mirror) {
      SET_MOTION(pEm, 0x1A, 0, 7, 0);
    } else {
      SET_MOTION(pEm, 0x19, 0, 7, 0);
    }
    EM22_FP(pEm)->Dest_x = pPl->Pos_x;
    EM22_FP(pEm)->Dest_z = pPl->Pos_z;
    EM22_FP(pEm)->Jump_flg = 1;
    pEm->Timer2 = 0;
    pEm->Routine_2++;
    pEm->Timer1 = 0;
    EM22_FP(pEm)->Atk_cnt = 0;
    pEm->Be_flg &= ~BE_NO_PUSH;
    Snd_se_enem(2, pEm);
  case 1:
    if (EM22_FP(pEm)->Atk_cnt == 11) {
      Snd_se_enem(9, pEm);
    }
    if (EM22_FP(pEm)->Atk_cnt == 18) {
      EM22_FP(pEm)->Jump_flg = 0;
      Snd_se_enem(4, pEm);
    }
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Timer1 = (Rnd() & 0x1f) + 30;
      EM22_FP(pEm)->Alert = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM22_FP(pEm)->Wait = (Rnd() & 0x3f) + 150;
    }
    Add_speedXZ(pEm, 0);
    if (++EM22_FP(pEm)->Atk_cnt < 18 && __abs(PL->nFloor - pEm->nFloor) < 2) {
      Sv.vx = 1800;
      Sv.vy = 0;
      Sv.vz = 1400;
      Sv.pad = 1400;
      Hit.pPos = pEm->pSin_parts_ptr->Workm.t;
      Hit.pSize = (short *)&Sv;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = 0x82;
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    }
    EM22_FP(pEm)->Spd_x_bak = pEm->Spd_x;
    Sv.vx = 400;
    Sv.vy = 0;
    Sv.vz = 0;
    Sv.pad = 800;
    EM22_FP(pEm)->Atk_r += 5;
    if (pPl->Damage_cnt == 0 && Em_at_point_ck(&pEm->pSin_parts_ptr[9].Workm, &Sv, pPl)) {
      if (pEm->Timer1 == 0) {
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl) + 2;
        pPl->Routine_2 = 0;
        Snd_se_enem(3, pEm);
        pEm->Timer1++;
      } else if (++pEm->Timer1 < 10) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
      }
    }
  }
  if (pEm->Water) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water && !pEm->Timer2) {
      pEm->Timer2 = 1;
      Em22_water(pEm);
    } else {
      pP = pEm->pSin_parts_ptr + 16;
      if (pP->Workm.t[1] > pEm->Water && !pEm->Timer2) {
        pEm->Timer2 = 1;
        Em22_water(pEm);
      }
    }
  }
}

void Em22_br0b(void) {
}

#define R22(i) (G.pSca_hit_data[i])

void Em22_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long i;
  long Flg;
  long Dir;
  long Rev;
  VECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    i = 0;
    Flg = 1;
    Rev = EM22_FP(pEm)->Mirror;
    Dir = pEm->Cdir_y;
    Dir += ANG_45;
    Dir &= 0xfff;
    EM22_FP(pEm)->Jump_dir = Dir & 0xc00;
    if (Rev == 0) {
      Dir = (Dir & 0x800) ? ((Dir & 0x400) ? 3 : 2) : ((Dir & 0x400) ? 1 : 0);
    } else {
      Dir = (Dir & 0x800) ? ((Dir & 0x400) ? 1 : 0) : ((Dir & 0x400) ? 3 : 2);
    }
    switch (Dir) {
    case 0:
      for (; i < 30 && Flg; i++) {
        if (R22(i) == 0) {
          i = 30;
          break;
        }
        if (pEm->Pos_x > R22(i)[0] + 3500 && pEm->Pos_x < R22(i)[2] + 1900) {
          V.vx = pEm->Pos_x - 2700;
          V.vz = R22(i)[1] - 300;
          Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
          if (__abs(pEm->Pos_z - V.vz) > 4000 && __abs(pEm->Pos_z - V.vz) < 5000 && !Flg) {
            if (Rnd() & 1) {
              EM22_FP(pEm)->Wall_x = pEm->Pos_x - 1800;
              EM22_FP(pEm)->Wall_z = V.vz;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x - 3600;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z;
            } else {
              EM22_FP(pEm)->Wall_x = pEm->Pos_x + 1800;
              EM22_FP(pEm)->Wall_z = V.vz;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x + 3600;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z;
            }
            EM22_FP(pEm)->Dest_z = V.vz - 800;
          } else {
            Flg = 1;
          }
        }
      }
      break;
    case 1:
      for (; i < 30 && Flg; i++) {
        if (R22(i) == 0) {
          i = 30;
          break;
        }
        if (pEm->Pos_z > R22(i)[1] + 3500 && pEm->Pos_z < R22(i)[3] + 1900) {
          V.vx = R22(i)[0] - 300;
          V.vz = pEm->Pos_z - 2700;
          Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
          if (__abs(pEm->Pos_x - V.vx) > 4000 && __abs(pEm->Pos_x - V.vx) < 5000 && !Flg) {
            if (Rnd() & 1) {
              EM22_FP(pEm)->Wall_x = V.vx;
              EM22_FP(pEm)->Wall_z = pEm->Pos_z - 1800;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z - 3600;
            } else {
              EM22_FP(pEm)->Wall_x = V.vx;
              EM22_FP(pEm)->Wall_z = pEm->Pos_z + 1800;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z + 3600;
            }
            EM22_FP(pEm)->Dest_x = V.vx - 800;
          } else {
            Flg = 1;
          }
        }
      }
      break;
    case 2:
      for (; i < 30 && Flg; i++) {
        if (R22(i) == 0) {
          i = 30;
          break;
        }
        if (pEm->Pos_x > R22(i)[0] + 3500 && pEm->Pos_x < R22(i)[2] + 1900) {
          V.vx = pEm->Pos_x - 2700;
          V.vz = R22(i)[3] + 300;
          Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
          if (__abs(pEm->Pos_z - V.vz) > 4000 && __abs(pEm->Pos_z - V.vz) < 5000 && !Flg) {
            if (Rnd() & 1) {
              EM22_FP(pEm)->Wall_x = pEm->Pos_x - 1800;
              EM22_FP(pEm)->Wall_z = V.vz;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x - 3600;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z;
            } else {
              EM22_FP(pEm)->Wall_x = pEm->Pos_x + 1800;
              EM22_FP(pEm)->Wall_z = V.vz;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x + 3600;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z;
            }
            EM22_FP(pEm)->Dest_z = V.vz + 800;
          } else {
            Flg = 1;
          }
        }
      }
      break;
    case 3:
      for (; i < 30 && Flg; i++) {
        if (R22(i) == 0) {
          i = 30;
          break;
        }
        if (pEm->Pos_z > R22(i)[1] + 3500 && pEm->Pos_z < R22(i)[3] - 3500) {
          V.vx = R22(i)[2] + 300;
          V.vz = pEm->Pos_z - 2700;
          Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V, -1, 3);
          if (__abs(pEm->Pos_x - V.vx) > 4000 && __abs(pEm->Pos_x - V.vx) < 5000 && !Flg) {
            if (Rnd() & 1) {
              EM22_FP(pEm)->Wall_x = V.vx;
              EM22_FP(pEm)->Wall_z = pEm->Pos_z - 1800;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z - 3600;
            } else {
              EM22_FP(pEm)->Wall_x = V.vx;
              EM22_FP(pEm)->Wall_z = pEm->Pos_z + 1800;
              EM22_FP(pEm)->Dest_x = pEm->Pos_x;
              EM22_FP(pEm)->Dest_z = pEm->Pos_z + 3600;
            }
            EM22_FP(pEm)->Dest_x = V.vx + 800;
          } else {
            Flg = 1;
          }
        }
      }
    }
    if (i == 30) {
      EM22_FP(pEm)->Spd_x_bak = 0;
      Snd_se_enem(14, pEm);
      SET_ROUTINE(pEm, RT_MOVE, 7, 2, 0);
      break;
    }
    if (EM22_FP(pEm)->Mirror) {
      SET_MOTION(pEm, 0x1C, 0, 5, 0);
    } else {
      SET_MOTION(pEm, 0x1B, 0, 5, 0);
    }
    pEm->Routine_2++;
    Snd_se_enem(13, pEm);
    EM22_FP(pEm)->Start_x = pEm->Pos_x;
    EM22_FP(pEm)->Start_z = pEm->Pos_z;
    EM22_FP(pEm)->Start_y = pEm->Pos_y;
    break;
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    pEm->Cdir_y = EM22_FP(pEm)->Jump_dir;
    if (pEm->Move_cnt == 11 && (Rnd() & 3)) {
      SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
    }
    pEm->Pos_x = EM22_FP(pEm)->Start_x +
                 Em22_wall_jump_rate[pEm->Move_cnt] * (EM22_FP(pEm)->Wall_x - EM22_FP(pEm)->Start_x) / 32;
    pEm->Pos_z = EM22_FP(pEm)->Start_z +
                 Em22_wall_jump_rate[pEm->Move_cnt] * (EM22_FP(pEm)->Wall_z - EM22_FP(pEm)->Start_z) / 32;
    EM22_FP(pEm)->Spd_x_bak = pEm->Spd_x;
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Spd_x_bak = 0;
      EM22_FP(pEm)->Mirror = 1 - EM22_FP(pEm)->Mirror;
      if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45) && (long)pEm->L_pl > 1200 && (long)pEm->L_pl < 4600 &&
          (EM22_FP(pEm)->Pl_free || pPl->Routine_1 == PL_MV_WEAPON)) {
        SET_ROUTINE(pEm, RT_MOVE, 10, 0, 0);
      } else if (Rnd() & 1) {
        Snd_se_enem(14, pEm);
        SET_ROUTINE(pEm, RT_MOVE, 7, 2, 0);
      } else {
        pEm->Timer1 = (Rnd() & 0x3f) + 120;
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
        EM22_FP(pEm)->Wait = (Rnd() & 0x3f) + 150;
      }
    }
  }
}

#undef R22

void Em22_br0c(void) {
}

void Em22_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      if ((Rnd() & 31) == 0) {
        Sv.vx = Rnd() & 31;
        Sv.vy = 0;
        Sv.vz = Rnd() & 31;
        Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pPl->pSin_parts_ptr[1].Workm, &Sv, 0);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
  }
}

void Em22_br0d(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (pEm->Routine_2 == 1 && pEm->Timer1 > 15 && (long)pEm->L_pl < 3000 && pPl->Routine_0 == RT_EM_DAMAGE &&
      !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300) && Em22_ck_routine(pEm, 0xF << 8 | RT_MOVE)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
}

void Em22_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  PL_HIT Hit;
  SVECTOR Sz;
  SVECTOR Sv;

  Sv.vx = 800;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + ANG_90, &Sv, &Sv);
  EM22_FP(pEm)->Dest_x = pPl->Pos_x + Sv.vx;
  EM22_FP(pEm)->Dest_z = pPl->Pos_z + Sv.vz;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x10, 0, 7, 0);
    pEm->Routine_2 = 1;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Timer1 = 0;
    EM22_FP(pEm)->Atk_cnt = 0;
    EM22_FP(pEm)->Atk_r = 800;
    EM22_FP(pEm)->Spd_y = 0;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Jump_flg = 0;
      if (EM22_FP(pEm)->Leg_dm != 0xff) {
        EM22_FP(pEm)->Wait = (Rnd() & 0x3f) + 150;
      } else {
        EM22_FP(pEm)->Wait = (Rnd() & 0x3f) + 30;
      }
      pEm->Timer1 = (Rnd() & 0x3f) + 150;
      EM22_FP(pEm)->Kill_timer = 0;
      EM22_FP(pEm)->Alert = 0;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      break;
    }
    if (++EM22_FP(pEm)->Atk_cnt < 18 && __abs(PL->nFloor - pEm->nFloor) < 2) {
      Sz.vx = 2000;
      Sz.vy = 0;
      Sz.vz = 1000;
      Sz.pad = 1400;
      Hit.pPos = pEm->pSin_parts_ptr[8].Workm.t;
      Hit.pSize = (short *)&Sz;
      Hit.Dir = pEm->Cdir_y;
      if (pEm->Water == 0) {
        Hit.Flg = 0xa2;
        if ((Rnd() & 3) == 1) {
          Hit.Flg = 0x81;
        }
      } else {
        Hit.Flg = 0x82;
      }
      Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    }
    if (EM22_FP(pEm)->Atk_cnt > 18 && EM22_FP(pEm)->Atk_cnt < 30) {
      Sz.vx = 400;
      Sz.vy = Sz.vz = 0;
      *(short *)&Sz.pad = EM22_FP(pEm)->Atk_r;
      if (Em_at_point_ck(&pEm->pSin_parts_ptr[11].Workm, &Sz, pPl) && pPl->Damage_cnt == 0 && pEm->Timer1 == 0) {
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        Pl_life_down(15, 1);
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | RT_EM_DAMAGE);
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pEm->Timer1 = 1;
      }
    }
    if (pEm->Timer1 && ++pEm->Timer1 < 5) {
      Sz.vx = 0;
      Sz.vy = Sz.vz = 0;
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sz, 0);
    }
  }
  if (pEm->Timer1) {
    Goto00(pEm, pEm->Pos_x, pEm->Pos_z, 16);
  } else {
    Goto00(pEm, EM22_FP(pEm)->Dest_x, EM22_FP(pEm)->Dest_z, 16);
  }
  Add_speedXZ(pEm, 0);
}

void Em22_br0e(void) {
}

void Em22_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long L;
  long Ck;
  long Flg;

  L = pEm->L_pl;
  Flg = 1;
  pPl = PL;
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 384);
  Flg = Em22_leap_ok_ck(pEm);
  switch (pEm->Routine_2) {
  case 0:
    if (pEm->Routine_3 == 3) {
      pEm->Routine_3 = Rnd() & 2;
    }
    if (pEm->Routine_3 & 2) {
      SET_MOTION(pEm, 0x1F, 0, 7, 0);
    } else {
      SET_MOTION(pEm, 0x1E, 0, 7, 0);
    }
    pEm->Routine_2++;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      if (L < 3000 && Ck == 0 && (pEm->Status_flg & ACT_SEE_PL)) {
        if (Em22_leap_ck(pEm)) {
          SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        } else if (Em22_leap_ok_ck(pEm)) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
        break;
      }
      if ((pEm->Status_flg & ACT_SEE_PL) && (Rnd() & 1) && Flg && L < 5000 &&
          !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100) && Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) &&
          Em22_leap_ok_ck(pEm)) {
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        return;
      }
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      if (pEm->Status_flg & ACT_SEE_PL) {
        EM22_FP(pEm)->Kill_timer = 10;
        EM22_FP(pEm)->Run_cnt = 0;
        EM22_FP(pEm)->Alert = 1;
        if (pPl->Life <= 70 && pEm->Id == EM_HUNTER_S && L < 5400 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
        }
      }
    }
  }
  Add_speedXZ(pEm, 0);
}

long Em22_sidestep_ck(ENEMY_WORK *pEm) {
  long Flg;
  ENEMY_WORK *pPl;
  long Sh;
  VECTOR V0 = {3100, -100, 2800};
  VECTOR V1 = {-3100, -100, 2800};
  MATRIX M;

  pPl = PL;
  Sh = Rnd() & 3;
  if ((Rnd() >> Sh) & 3) {
    return 0;
  }
  if (pPl->Type == ITEM_KNIFE && (Rnd() & 3)) {
    return 0;
  }
  if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90)) {
    return 0;
  }
  RotMatrixY(pEm->Cdir_y, &M);
  ApplyMatrixLV(&M, &V1, &V1);
  ApplyMatrixLV(&M, &V0, &V0);
  V1.vx += pEm->Pos_x;
  V1.vy += pEm->Ground;
  V1.vz += pEm->Pos_z;
  V0.vx += pEm->Pos_x;
  V0.vy += pEm->Ground;
  V0.vz += pEm->Pos_z;
  Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V1, 0x200, 2);
  Flg <<= 1;
  Flg = Sca_ck_line((VECTOR *)&pEm->Pos_x, &V0, 0x200, 2);
  Flg ^= 3;
  return Flg;
}

void Em22_br0f(void) {
}

void Em22_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  short Rate;
  short X;
  short Z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x20, 0, 7, 0);
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Timer1 = 0;
    EM22_FP(pEm)->Atk_cnt = 0;
    EM22_FP(pEm)->Atk_r = 800;
    EM22_FP(pEm)->Spd_y = 0;
    Sway_set(pEm, 300, 60, pEm->Slope);
    pPl->pEnemy_ptr = pEm;
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pEm->Routine_2 = 1;
  case 1:
    if (pEm->Move_cnt > 5 && pEm->Move_cnt < 26) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 24);
    }
    if (pEm->Move_cnt == 26) {
      if (pPl->Routine_0 != RT_EM_DIE && (long)pEm->L_pl < 2600 && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100)) {
        SET_ROUTINE_W(pPl, (Cdir_ck(pEm, pPl) << 24) | RT_EM_DIE);
        pPl->pEnemy_ptr = pEm;
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pEm->Be_flg |= (BE_GRAB | BE_NO_PUSH);
        pPl->Be_flg |= (BE_GRAB | BE_NO_SCA | BE_NO_PUSH);
        Set_base_pos(pPl, Kan, Seq, 0);
      } else {
        SET_MOTION(pEm, 0x21, 0, 7, 0);
        Joint_move(pEm, Kan, Seq, 0x200);
        SET_ROUTINE_2_3(pEm, 3, 0);
        break;
      }
    }
    if (pEm->Move_cnt == 36 || pEm->Move_cnt == 50 || pEm->Move_cnt == 68) {
      Snd_se_enem(15, pEm);
    }
    if (pEm->Move_cnt >= 26) {
      Null_pos_set(pEm, Kan, Seq, 0);
      X = pEm->Pos_x;
      Z = pEm->Pos_z;
    }
    if (pEm->Move_cnt == 26) {
      Rumble_pulse(3, 4);
      Rumble_pulse(3, 16);
      Rumble_pulse(5, 26);
      Rumble_ramp(12, 188, 64, 4);
      Rumble_ramp(8, 176, 20, 16);
      Rumble_ramp(12, 152, 212, 24);
      Rumble_ramp(28, 212, 0, 36);
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2++;
    }
    if (pEm->Move_cnt > 26 && pEm->Move_cnt < 34) {
      Rate = 34 - pEm->Move_cnt;
      pEm->Pos_x -= (Rate * (pEm->Pos_x - X)) >> 3;
      pEm->Pos_z -= (Rate * (pEm->Pos_z - Z)) >> 3;
    }
    break;
  case 2:
    break;
  case 3:
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Kill_timer = 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
  }
}

void Em22_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em22_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em22_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2++;
    case 1:
      if (pEm->Type & TYPE_SCE) {
        break;
      }
      pEm->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
      pEm->Routine_2++;
      Snd_se_enem(2, pEm);
      Snd_se_stad(0x10204, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Timer1 = 0;
      pEm->Pos_y = 1800;
    case 2:
      Em22_emerge_splash(pEm);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt < 18) {
        Spd = 100;
      } else {
        Spd = 0;
      }
      pEm->Pos_y -= Spd;
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Ground = pEm->Pos_y = 0;
        pEm->Be_flg &= ~BE_NO_SCA;
        pEm->Type = 0;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Alert = 1;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em22_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Dx;
  long Dz;
  long Add;
  long Dist;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2++;
    case 1:
      if (pEm->Type & TYPE_SCE) {
        break;
      }
      pEm->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
      pEm->Type &= ~TYPE_DIRECT;
      pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
      Dx = pEm->Dest_x - pEm->Pos_x;
      Dz = pEm->Dest_z - pEm->Pos_z;
      Dist = SquareRoot0(Dx * Dx + Dz * Dz);
      pEm->Timer0 = Dist * 8 / 5000;
      pEm->Sce_free1 = (pEm->Sce_free0 - pEm->Pos_y) / 20;
      pEm->Routine_2++;
      Snd_se_enem(2, pEm);
      pEm->Timer1 = 0;
      EM22_FP(pEm)->Jump_flg = 1;
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt < 20) {
        Add = pEm->Sce_free1;
      } else {
        Add = 0;
      }
      pEm->Pos_y += Add;
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        EM22_FP(pEm)->Jump_flg = 0;
        pEm->Pos_y = pEm->Sce_free0;
        pEm->Be_flg &= ~BE_NO_SCA;
        pEm->Type = 0;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      pEm->Spd_x *= pEm->Timer0;
      pEm->Spd_x >>= 3;
      pEm->Spd_z *= pEm->Timer0;
      pEm->Spd_z >>= 3;
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 27) {
        Snd_se_enem(4, pEm);
      }
  }
}

void Em22_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Dx;
  long Dz;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0xC, 0, 0);
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_2++;
    case 1:
      if (pEm->Type & TYPE_SCE) {
        break;
      }
      pEm->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
      pEm->Be_flg |= BE_NO_PUSH;
      pEm->Type &= ~TYPE_DIRECT;
      pEm->Sce_free2 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
      pEm->Sce_free2 -= pEm->Cdir_y;
      pEm->Sce_free2 &= 0xfff;
      if (pEm->Sce_free2 > 0x800) {
        pEm->Sce_free2 -= 0x1000;
      }
      pEm->Sce_free2 /= 10;
      Dx = pEm->Dest_x - pEm->Pos_x;
      Dz = pEm->Dest_z - pEm->Pos_z;
      {
        long Dist = SquareRoot0(Dx * Dx + Dz * Dz);

        pEm->Timer0 = Dist * 8 / 5000;
      }
      pEm->Sce_free1 = (pEm->Sce_free0 - pEm->Pos_y) / 10;
      pEm->Routine_2++;
      Snd_se_enem(2, pEm);
      pEm->Timer1 = 0;
      EM22_FP(pEm)->Jump_flg = 1;
      pEm->Ground = pEm->Sce_free0;
      Spd_get_hokan(pEm, Kan, Seq, 0);
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt < 22) {
        pEm->Cdir_y += pEm->Sce_free2;
        pEm->Pos_y += pEm->Sce_free1;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Pos_y = pEm->Sce_free0;
        pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_OBA);
        pEm->Be_flg &= ~BE_NO_PUSH;
        pEm->Type = 0;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Jump_flg = 0;
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      pEm->Spd_x *= pEm->Timer0;
      pEm->Spd_x >>= 3;
      pEm->Spd_z *= pEm->Timer0;
      pEm->Spd_z >>= 3;
      Add_speedXZ(pEm, 0);
  }
}

void Em22_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short X[4] = {-14520, -13585, -13480, -10000};
  short Z[4] = {-7560, -4411, -1860, 0};
  short Y[4] = {-3600, 0, 0, -2000};
  short Jump[4] = {1, 1, 0, 1};
  short Cnt[4] = {20, 25, 10, 30};
  long Dx;
  long Dz;
  long Dist;

  switch (pEm->Routine_2) {
  case 0:
    if (pEm->Type & TYPE_SCE) {
      break;
    }
    pEm->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
    pEm->Type &= ~TYPE_DIRECT;
    pEm->Ground = -1800;
    pEm->Routine_2++;
    pEm->Timer1 = 0;
  case 1:
    pEm->Dest_x = X[pEm->Timer1];
    pEm->Dest_z = Z[pEm->Timer1];
    pEm->Sce_free0 = Y[pEm->Timer1];
    if (Jump[pEm->Timer1]) {
      SET_MOTION(pEm, 4, 0, 7, 0);
      Dx = pEm->Dest_x - pEm->Pos_x;
      Dz = pEm->Dest_z - pEm->Pos_z;
      Dist = SquareRoot0(Dx * Dx + Dz * Dz);
      pEm->Timer0 = Dist * 8 / 5000;
      pEm->Timer0 *= 35;
      pEm->Timer0 /= Cnt[pEm->Timer1];
      pEm->Sce_free1 = (pEm->Sce_free0 - pEm->Pos_y) / Cnt[pEm->Timer1];
    } else {
      SET_MOTION(pEm, 5, 0, 7, 0);
    }
    pEm->Timer2 = Cnt[pEm->Timer1];
    pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
    pEm->Routine_2++;
    if (pEm->Timer1 == 0 || pEm->Timer1 == 3) {
      Snd_se_enem(2, pEm);
    }
    EM22_FP(pEm)->Jump_flg = 1;
  case 2:
    if (pEm->Timer1 == 1 && pEm->Move_cnt == 15) {
      pEm->Ground = 0;
    }
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Jump[pEm->Timer1]) {
      pEm->Pos_y += pEm->Sce_free1;
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    }
    if (Joint_move(pEm, Kan, Seq, 0x100) || --pEm->Timer2 == 0) {
      if (pEm->Timer1 == 1) {
        Snd_se_enem(4, pEm);
      }
      pEm->Pos_y = pEm->Sce_free0;
      if (++pEm->Timer1 < 4) {
        pEm->Routine_2--;
      } else {
        pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW);
        pEm->Type |= TYPE_NO_MOVE;
      }
    }
    if (Jump[pEm->Timer1]) {
      pEm->Spd_x *= pEm->Timer0;
      pEm->Spd_x >>= 3;
      pEm->Spd_z *= pEm->Timer0;
      pEm->Spd_z >>= 3;
    }
    Add_speedXZ(pEm, 0);
    Em22_seq_sound(pEm);
  }
}

void Em22_emerge_splash(ENEMY_WORK *pEm) {
  long n;
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  if (pEm->Move_cnt <= 20) {
    n = (20 - pEm->Move_cnt) / 8;
    while (n != 0) {
      n--;
      pP = pEm->pSin_parts_ptr;
      pP += Rnd() & 15;
      Dir = ((Rnd() & 3) << 10) + ANG_360;
      Sv.vx = 0;
      Sv.vz = 0;
      Sv.vy = 0;
      Esp_call(ESP_BIT(0, 0, 9, ESP_SPLASH), ESP_MAG_DIR(Dir, Rnd() << 4), &pP->Workm, &Sv, 0);
    }
  }
}

void Em22_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long Mask;
  long Flg;

  Flg = 1;
  EM22_FP(pEm)->Wait = 0;
  EM22_FP(pEm)->Kill_timer = 1;
  EM22_FP(pEm)->Alert = 1;
  pEm->Damage_flg &= ~(DMGF_NO_SPREAD | DMGF_NO_HIGH);
  if (pEm->Damage_no >= 6 && pEm->Damage_no <= 9) {
    Flg = (Rnd() & 3) ? 1 : 0;
  }
  if (!EM22_FP(pEm)->Land_flg) {
    Flg = 0;
    EM22_FP(pEm)->Rifle_cnt = 0;
    EM22_FP(pEm)->Dm_ignore = 1;
  }
  if (pEm->Damage_no == 14 || pEm->Damage_no == 15) {
    if (++EM22_FP(pEm)->Rifle_cnt > 2) {
      EM22_FP(pEm)->Rifle_cnt = 0;
      goto damage;
    }
    if ((Swap32(pEm->Tmp_routine) & 0xf) != 1) {
      goto damage;
    }
    EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Timer0 = 1;
    Em22_set_blood(pEm);
    Em22_Move(pEm, Kan, Seq);
    return;
  }
  if (Em22_dm_mask[pEm->Damage_no - 1] && Flg) {
    Mask = pEm->Damage_flg & DMGF_RANGE_MASK;
    Mask >>= 1;
    if (Mask == 0) {
      Mask = 1;
    }
    if (Mask & Em22_dm_mask[pEm->Damage_no - 1]) {
      goto damage;
    }
    if ((Swap32(pEm->Tmp_routine) & 0xf) != 1 || !EM22_FP(pEm)->Dm_ignore) {
      goto damage;
    }
    EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Timer0 = 1;
    Em22_set_blood(pEm);
    Em22_Move(pEm, Kan, Seq);
    EM22_FP(pEm)->Dm_ignore ^= 1;
    return;
  }
  if ((Swap32(pEm->Tmp_routine) & 0xf) == 1 && EM22_FP(pEm)->Dm_ignore) {
    EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    pEm->Timer0 = 1;
    Em22_set_blood(pEm);
    Em22_Move(pEm, Kan, Seq);
    EM22_FP(pEm)->Dm_ignore ^= 1;
    return;
  }
damage:
  Em22_set_blood(pEm);
  if (!EM22_FP(pEm)->Rno2_bak) {
    Em22_sce04(pEm, Kan, Seq);
    pP = pEm->pSin_parts_ptr + 11;
    pP->Poly_rgb = 0x808080;
    pP = pEm->pSin_parts_ptr + 12;
    pP->Poly_rgb = 0x808080;
    pP = pEm->pSin_parts_ptr + 13;
    pP->Poly_rgb = 0x808080;
  }
  pEm->Routine_2 = EM22_FP(pEm)->Rno2_bak;
  pEm->Routine_3 = EM22_FP(pEm)->Rno3_bak;
  (*Em22_dm[pEm->Routine_2])(pEm, Kan, Seq);
  pEm->Tmp_routine = *(ulong *)&pEm->Routine_0;
  if (pEm->Id == EM_HUNTER_S) {
    if (Get_le16(pEm->pNow_seq) & 0x800) {
      pEm->Spray_no = 1;
    }
    Em22_head_spray(pEm);
  }
}

void Em22_set_blood(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  long Mag;
  long Flg;

  Sv.vx = (Rnd() & 0x3f) - 0x20;
  Sv.vy = (Rnd() & 0x3f) - 0x20;
  Sv.vz = (Rnd() & 0x3f) - 0x20;
  Mag = ((Rnd() & 3) << 9) + 0xe00;
  Flg = (pEm->Damage_flg & DMGF_FREEZE) ? 5 : 0;
  if (pEm->Timer0 != 0) {
    switch (pEm->Routine_1) {
    case 0:
      if (!(EM22_FP(pEm)->Limb_flg & EM22_LIMB_LEG_R)) {
        Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[17].Workm, &Sv, 0);
        Sv.vx = (Rnd() & 0x3f) - 0x20;
        Sv.vy = (Rnd() & 0x3f) - 0x20;
        Sv.vz = (Rnd() & 0x3f) - 0x20;
        Mag = ((Rnd() & 3) << 9) + 0xe00;
        Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[16].Workm, &Sv, 0);
      }
      break;
    case 1:
      Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
      Sv.vx = (Rnd() & 0x3f) - 0x20;
      Sv.vy = (Rnd() & 0x3f) - 0x20;
      Sv.vz = (Rnd() & 0x3f) - 0x20;
      Mag = ((Rnd() & 3) << 9) + 0xe00;
      Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[4].Workm, &Sv, 0);
      break;
    case 2:
      Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[3].Workm, &Sv, 0);
      Sv.vx = (Rnd() & 0x3f) - 0x20;
      Sv.vy = (Rnd() & 0x3f) - 0x20;
      Sv.vz = (Rnd() & 0x3f) - 0x20;
      Mag = ((Rnd() & 3) << 9) + 0xe00;
      Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[0].Workm, &Sv, 0);
      break;
    case 3:
      if (!(EM22_FP(pEm)->Limb_flg & EM22_LIMB_ARM_R)) {
        Esp_call(ESP_BIT((uchar)(Flg & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Mag, pEm->Cdir_y), &pEm->pSin_parts_ptr[5].Workm, &Sv, 0);
      }
      break;
    }
    pEm->Timer0--;
  }
}

void Em22_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  if (EM22_FP(pEm)->Jump_flg != 0 || Em22_dm_down[pEm->Damage_no - 1] != 0) {
    EM22_FP(pEm)->Rno2_bak = pEm->Routine_2 = 2;
    EM22_FP(pEm)->Rno3_bak = 0;
    EM22_FP(pEm)->Jump_flg = 0;
  } else {
    EM22_FP(pEm)->Rno2_bak = pEm->Routine_2 = 1;
    EM22_FP(pEm)->Rno3_bak = 0;
  }
  EM22_FP(pEm)->Dm_side = (pEm->Damage_flg >> 4) & 1;
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW && EM22_FP(pEm)->Leg_dm < 3) {
    EM22_FP(pEm)->Leg_dm++;
  }
  if (pEm->Id != EM_HUNTER_S && !(pEm->Status_flg & ACT_COATED) && (pEm->Damage_flg & DMGF_FREEZE)) {
    Em22_dm_freeze(pEm);
  }
  if (!(pEm->Status_flg & ACT_BURNING) && (pEm->Damage_flg & DMGF_FIRE)) {
    Em22_dm_fire(pEm);
  }
  if (!(pEm->Status_flg & ACT_ACID) && (pEm->Damage_flg & DMGF_ACID)) {
    Em22_dm_acid(pEm);
  }
  if (pEm->Damage_flg & DMGF_BOMB) {
    Em22_dm_bomb(pEm);
  }
  Sway_set(pEm, 400, 40, pEm->Slope);
}

void Em22_dm_freeze(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  pEm->Coat_x = 0;
  pEm->Coat_y = 0;
  pEm->Coat_z = 0x1000;
  pEm->Be_flg |= BE_COAT;
  pEm->Coat_type = 0x40;
  switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
    case DMGF_ZONE_LOW:
      pP = pEm->pSin_parts_ptr + 15;
      pP->Be_flg2 |= BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 16;
      pP->Be_flg2 |= BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 19;
      pP->Be_flg2 |= BE2_COAT_LIT;
      break;
    case DMGF_ZONE_MID:
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 |= BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 17;
      pP->Be_flg2 |= BE2_COAT_LIT;
      break;
    case DMGF_ZONE_HIGH:
      pP = pEm->pSin_parts_ptr + 1;
      pP->Be_flg2 |= BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 5;
      pP->Be_flg2 |= BE2_COAT_LIT;
      break;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
  if (EM22_FP(pEm)->Leg_dm != 0xff) {
    EM22_FP(pEm)->Leg_dm = 0xff;
  }
}

void Em22_dm_fire(ENEMY_WORK *pEm) {
  long i;
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  i = 0;
  do {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 14;
        break;
      case DMGF_ZONE_MID:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3);
        break;
      case DMGF_ZONE_HIGH:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 5;
        break;
    }
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Dir = pEm->Cdir_y + Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
    i++;
  } while (i < 3);
  for (i = 0; i < 20; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
  }
}

void Em22_dm_acid(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
    case DMGF_ZONE_LOW:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 14;
      break;
    case DMGF_ZONE_MID:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3);
      break;
    case DMGF_ZONE_HIGH:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 5;
      break;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em22_dm_bomb(ENEMY_WORK *pEm) {
  switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
    case DMGF_ZONE_LOW:
    case DMGF_ZONE_MID:
    case DMGF_ZONE_HIGH:
      break;
  }
}

void Em22_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Flg = 1;
  short Add;

  Flg = Em22_leap_ok_ck(pEm);
  switch (pEm->Routine_3) {
  case 0:
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW && EM22_FP(pEm)->Leg_dm == 3) {
      EM22_FP(pEm)->Leg_dm = 0xff;
      EM22_FP(pEm)->Kill_timer = -6;
      SET_MOTION(pEm, 0x11, 0, 7, 0);
      EM22_FP(pEm)->Spd_x_bak = 0;
    } else if (EM22_FP(pEm)->Dm_side) {
      EM22_FP(pEm)->Spd_x_bak = 200;
      SET_MOTION(pEm, 7, 0, 7, 0);
    } else {
      EM22_FP(pEm)->Spd_x_bak = -200;
      SET_MOTION(pEm, 6, 0, 7, 0);
    }
    pEm->Routine_3++;
    pEm->Timer0 = 5;
    pEm->Timer2 = 0;
    Snd_se_enem(6, pEm);
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    pEm->Spd_x += EM22_FP(pEm)->Spd_x_bak;
    if (EM22_FP(pEm)->Spd_x_bak != 0) {
      if (EM22_FP(pEm)->Spd_x_bak > 0) {
        Add = -50;
      } else {
        Add = 50;
      }
      EM22_FP(pEm)->Spd_x_bak = EM22_FP(pEm)->Spd_x_bak + Add;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Dm_ignore ^= 1;
      pEm->Be_flg |= BE_SWAY_RETURN;
      EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
      if (G.Room_player_flg & ROOM_PL_AIM && !(Rnd() & 1) && EM22_FP(pEm)->Leg_dm != 0xff) {
        if (Flg && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128) && EM22_FP(pEm)->Pl_free &&
            Em22_ck_routine(pEm, 4 << 8 | RT_MOVE) && pEm->Status_flg & ACT_SEE_PL) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        } else {
          EM22_FP(pEm)->Run_cnt = 0;
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        }
      } else if (Rnd() & 7) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM22_FP(pEm)->Wait = 0;
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        EM22_FP(pEm)->Kill_timer = 10;
        EM22_FP(pEm)->Run_cnt = 0;
        EM22_FP(pEm)->Alert = 1;
      }
    }
  }
  Add_speedXZ(pEm, 0);
  EM22_FP(pEm)->Rno3_bak = pEm->Routine_3;
}

void Em22_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_3) {
  case 0:
    if (EM22_FP(pEm)->Dm_side) {
      SET_MOTION(pEm, 9, 0, 0xF, 0);
    } else {
      SET_MOTION(pEm, 8, 0, 0xF, 0);
    }
    pEm->Routine_3++;
    pEm->Timer0 = 5;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    Snd_se_enem(6, pEm);
    EM22_FP(pEm)->Spd_y = 0;
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x100)) {
      if ((Rnd() & 3) == 0) {
        pEm->Routine_3++;
      } else {
        pEm->Routine_3 += 3;
      }
    }
    if (pEm->Move_cnt < 16) {
      pEm->Spd_x += EM22_FP(pEm)->Spd_x_bak;
      if (EM22_FP(pEm)->Spd_x_bak > 0) {
        if (EM22_FP(pEm)->Spd_x_bak == 1) {
          EM22_FP(pEm)->Spd_x_bak = 0;
        }
        EM22_FP(pEm)->Spd_x_bak >>= 1;
      } else {
        EM22_FP(pEm)->Spd_x_bak = 0;
      }
    }
    if (EM22_FP(pEm)->Spd_x_bak) {
      pEm->Spd_x = EM22_FP(pEm)->Spd_x_bak;
    } else {
      pEm->Spd_x >>= 1;
      if (pEm->Spd_x == 0) {
        pEm->Spd_x = 1;
      }
    }
    EM22_FP(pEm)->Spd_y += 75;
    pEm->Pos_y += EM22_FP(pEm)->Spd_y;
    if (pEm->Pos_y > pEm->nFloor * -1800) {
      pEm->Pos_y = pEm->nFloor * -1800;
      if ((Rnd() & 7) == 0) {
        if (EM22_FP(pEm)->Dm_side && pEm->Move_cnt == 28) {
          pEm->Routine_3 += 3;
        }
        if (!EM22_FP(pEm)->Dm_side && pEm->Move_cnt == 25) {
          pEm->Routine_3 += 3;
        }
      }
    }
    break;
  case 2:
    pEm->Timer3 = (Rnd() & 31) + 7;
    pEm->Routine_3++;
  case 3:
    pEm->Damage_flg |= DMGF_NO_SPREAD;
    if (--pEm->Timer3 == 0) {
      pEm->Routine_3++;
      break;
    }
    if ((pEm->Damage_cnt & DAMAGE_TIMER_MASK) && pEm->Timer0 == 0) {
      pEm->Timer0 = 5;
      Snd_se_enem(6, pEm);
    }
    break;
  case 4:
    if (EM22_FP(pEm)->Dm_side) {
      SET_MOTION(pEm, 0xD, 0, 7, 0);
    } else {
      SET_MOTION(pEm, 0xC, 0, 7, 0);
    }
    Spd_get_hokan(pEm, Kan, Seq, 0);
    pEm->Routine_3++;
  case 5:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (EM22_FP(pEm)->Dm_side) {
      if (pEm->Move_cnt == 27) {
        Snd_se_enem(8, pEm);
        pEm->Damage_flg &= ~DMGF_NO_SPREAD;
      }
    } else if (pEm->Move_cnt == 10) {
      Snd_se_enem(8, pEm);
      pEm->Damage_flg &= ~DMGF_NO_SPREAD;
    }
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      EM22_FP(pEm)->Dm_ignore ^= 1;
      pEm->Be_flg |= BE_SWAY_RETURN;
      EM22_FP(pEm)->Rno2_bak = EM22_FP(pEm)->Rno3_bak = 0;
      if (Rnd() & 7) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        EM22_FP(pEm)->Wait = 0;
        if (EM22_FP(pEm)->Dm_side && (Rnd() & 1)) {
          EM22_FP(pEm)->Run_cnt = 0;
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        }
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        EM22_FP(pEm)->Kill_timer = 10;
        EM22_FP(pEm)->Run_cnt = 0;
        EM22_FP(pEm)->Alert = 1;
      }
      return;
    }
    if ((pEm->Damage_cnt & DAMAGE_TIMER_MASK) && pEm->Timer0 == 0) {
      pEm->Timer0 = 5;
      Snd_se_enem(6, pEm);
    }
  }
  if (pEm->Routine_3 != 3) {
    Add_speedXZ(pEm, 0);
  }
  if (pEm->Routine_3 != 5) {
    Em22_seq_sound(pEm);
  }
  EM22_FP(pEm)->Rno3_bak = pEm->Routine_3;
  if (pEm->Water && pEm->Timer2 == 0) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water) {
      pEm->Timer2 = 1;
      Em22_water(pEm);
    } else {
      pP = pEm->pSin_parts_ptr + 16;
      if (pP->Workm.t[1] > pEm->Water) {
        pEm->Timer2 = 1;
        Em22_water(pEm);
      }
    }
  }
}

void Em22_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    Sway_set(pEm, 400, 40, pEm->Slope);
    pP = pEm->pSin_parts_ptr + 11;
    pP->Poly_rgb = 0x808080;
    pP = pEm->pSin_parts_ptr + 12;
    pP->Poly_rgb = 0x808080;
    pP = pEm->pSin_parts_ptr + 13;
    pP->Poly_rgb = 0x808080;
    if (pEm->Id != EM_HUNTER_S && !(pEm->Status_flg & ACT_COATED) && (pEm->Damage_flg & DMGF_FREEZE)) {
      Em22_die_freeze(pEm);
    }
    if (!(pEm->Status_flg & ACT_BURNING) && (pEm->Damage_flg & DMGF_FIRE)) {
      if (pEm->Id == EM_HUNTER) {
        Em22_die_fire(pEm);
      } else {
        Em22_die_fire_s(pEm);
      }
    }
    if (!(pEm->Status_flg & ACT_ACID) && (pEm->Damage_flg & DMGF_ACID)) {
      Em22_die_acid(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB) {
      if (pEm->Id == EM_HUNTER) {
        Em22_die_bomb(pEm);
      } else {
        Em22_die_bomb_s(pEm);
      }
    }
    if (EM22_FP(pEm)->Rno2_bak == 2 && EM22_FP(pEm)->Rno3_bak < 4) {
      if (EM22_FP(pEm)->Rno3_bak > 1) {
        if (EM22_FP(pEm)->Dm_side) {
          SET_MOTION(pEm, 0xF, 0, 3, 0);
        } else {
          SET_MOTION(pEm, 0xE, 0, 3, 0);
        }
      }
      EM22_FP(pEm)->Pl_free = 0;
    } else if (EM22_FP(pEm)->Jump_flg) {
      if ((pEm->Damage_flg >> 4) & 1) {
        SET_MOTION(pEm, 9, 0, 0xF, 0);
        EM22_FP(pEm)->Pl_free = 2;
      } else {
        SET_MOTION(pEm, 8, 0, 0xF, 0);
        EM22_FP(pEm)->Pl_free = 3;
      }
    } else {
      EM22_FP(pEm)->Pl_free = 1;
      SET_MOTION(pEm, 0xA, 0, 0xF, 0);
    }
    Em_dead_flg_on(pEm);
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    pEm->Routine_2++;
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    pEm->Timer0 = 1;
    pEm->Routine_1 = Rnd() & 3;
    if ((Rnd() & 3) == 0) {
      Em22_set_blood(pEm);
    }
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
    if (EM22_FP(pEm)->Jump_flg && pEm->At_w < 800) {
      pEm->At_w += 50;
      pEm->At_d = pEm->At_w;
    }
    if (++pEm->Timer3 == 5) {
      Snd_se_enem(7, pEm);
    }
    pEm->At_w -= 5;
    if (pEm->Pos_y < pEm->nFloor * -1800) {
      pEm->Pos_y += 50;
    }
    if (pEm->Pos_y > pEm->nFloor * -1800) {
      pEm->Pos_y = pEm->nFloor * -1800;
    }
    break;
  case 2:
    if (EM22_FP(pEm)->Pl_free > 1) {
      if (EM22_FP(pEm)->Pl_free == 2) {
        SET_MOTION(pEm, 0xF, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 0xE, 0, 7, 0);
      }
    }
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
  Em22_seq_sound(pEm);
  Add_speedXZ(pEm, 0);
  if (pEm->Water && pEm->Timer2 == 0) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water) {
      pEm->Timer2 = 1;
      Em22_water(pEm);
    } else {
      pP = pEm->pSin_parts_ptr + 16;
      if (pP->Workm.t[1] > pEm->Water) {
        pEm->Timer2 = 1;
        Em22_water(pEm);
      }
    }
  }
  if (pEm->Id == EM_HUNTER_S) {
    if (Get_le16(pEm->pNow_seq) & 0x800) {
      pEm->Spray_no = 1;
    }
    Em22_head_spray(pEm);
  }
}

void Em22_die_freeze(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  pEm->Coat_x = 0;
  pEm->Coat_y = 0;
  pEm->Coat_z = 0x1000;
  pEm->Be_flg |= BE_COAT;
  pEm->Coat_type = 0x60;
  switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
    case DMGF_ZONE_LOW:
      pP = pEm->pSin_parts_ptr + 15;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      pP = pEm->pSin_parts_ptr + 16;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      pP = pEm->pSin_parts_ptr + 19;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      break;
    case DMGF_ZONE_MID:
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      pP = pEm->pSin_parts_ptr + 17;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      break;
    case DMGF_ZONE_HIGH:
      pP = pEm->pSin_parts_ptr + 1;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      pP = pEm->pSin_parts_ptr + 5;
      pP->Be_flg2 |= BE2_COAT_FLAT;
      break;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em22_die_fire(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;
  long Dir;
  SVECTOR Sv;

  i = 0;
  do {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 14;
        break;
      case DMGF_ZONE_MID:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3);
        break;
      case DMGF_ZONE_HIGH:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 5;
        break;
    }
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Dir = pEm->Cdir_y + Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
    i++;
  } while (i < 3);
  for (i = 0; i < 20; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x202f2f;
  }
}

void Em22_die_fire_s(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;
  long Dir;
  SVECTOR Sv;

  i = 0;
  do {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 14;
        break;
      case DMGF_ZONE_MID:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3);
        break;
      case DMGF_ZONE_HIGH:
        pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 5;
        break;
    }
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Dir = pEm->Cdir_y + Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
    i++;
  } while (i < 3);
  for (i = 0; i < 20; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x4f4f40;
  }
}

void Em22_die_acid(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
    case DMGF_ZONE_LOW:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 14;
      break;
    case DMGF_ZONE_MID:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3);
      break;
    case DMGF_ZONE_HIGH:
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 5;
      break;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em22_die_bomb(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;

  EM22_FP(pEm)->Limb_flg = 0;
  switch ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) {
    case 0:
      pP = pEm->pSin_parts_ptr + 5;
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = -240;
      BOMB_FP(pP)->G = 15;
      BOMB_FP(pP)->Gxz = 0;
      for (i = 6; i < 8; i++) {
        pP = pEm->pSin_parts_ptr + i;
        pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
        pP->Poly_rgb = 0x2f2f2f;
        pP->Old_x = pEm->Cdir_y + ANG_180;
        pP->Timer3 = 0;
        pP->Old_z = 100;
        pP->Old_y = 0;
        pP->Timer1 = 30;
        pP->Old_x2 = 0;
        pP->Old_y2 = pEm->Cdir_y;
        pP->Old_z2 = 0x400;
      }
      EM22_FP(pEm)->Limb_flg |= EM22_LIMB_ARM_R;
    case 1:
      pP = pEm->pSin_parts_ptr + 8;
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = -240;
      BOMB_FP(pP)->G = 15;
      BOMB_FP(pP)->Gxz = 0;
      for (i = 9; i < 14; i++) {
        pP = pEm->pSin_parts_ptr + i;
        pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
        pP->Poly_rgb = 0x2f2f2f;
        pP->Old_x = pEm->Cdir_y + ANG_180;
        pP->Timer3 = 0;
        pP->Old_z = 100;
        pP->Old_y = 0;
        pP->Timer1 = 30;
        pP->Old_x2 = 0;
        pP->Old_y2 = pEm->Cdir_y;
        pP->Old_z2 = 0x400;
      }
      EM22_FP(pEm)->Limb_flg |= EM22_LIMB_ARM_L;
    case 2:
      pP = pEm->pSin_parts_ptr + 15;
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = -240;
      BOMB_FP(pP)->G = 15;
      BOMB_FP(pP)->Gxz = 0;
      pP = pEm->pSin_parts_ptr + 16;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Poly_rgb = 0x2f2f2f;
      pP->Old_x = pEm->Cdir_y + ANG_180;
      pP->Timer3 = 0;
      pP->Old_z = 100;
      pP->Old_y = 0;
      pP->Timer1 = 30;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y;
      pP->Old_z2 = 0x400;
      EM22_FP(pEm)->Limb_flg |= EM22_LIMB_LEG_R;
  }
  for (i = 0; i < 20; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x202f2f;
  }
}

void Em22_die_bomb_s(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;

  EM22_FP(pEm)->Limb_flg = 0;
  switch ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) {
    case 0:
      pP = pEm->pSin_parts_ptr + 7;
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = -240;
      BOMB_FP(pP)->G = 15;
      BOMB_FP(pP)->Gxz = 0;
      EM22_FP(pEm)->Limb_flg |= EM22_LIMB_ARM_R;
    case 1:
    case 2:
      pP = pEm->pSin_parts_ptr + 16;
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = -240;
      BOMB_FP(pP)->G = 15;
      BOMB_FP(pP)->Gxz = 0;
  }
  for (i = 0; i < 20; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x4f4f40;
  }
}

void Em22_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage = (KAGE_WORK *)pEm->pKage_work;

  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 400, 40, pEm->Slope);
      if (EM22_FP(pEm)->Pl_free > 1) {
        if (Joint_move(pEm, Kan, Seq, 0x100)) {
          EM22_FP(pEm)->Pl_free = 0;
        }
        break;
      }
      pEm->Timer3 = 30;
      if (!Blood_off_ck()) {
        pKage->Prim[0].Code &= Swap32(0xff000000);
        pKage->Prim[1].Code &= Swap32(0xff000000);
        pKage->Prim[0].Code |= Swap32(0x808010);
        pKage->Prim[1].Code |= Swap32(0x808010);
      }
      pEm->Routine_2++;
      pEm->At_no = 0;
      EM22_FP(pEm)->Twitch_cnt = 0;
      EM22_FP(pEm)->Run_cnt = (Rnd() & 63) + 30;
    case 1:
      if (--pEm->Timer3 == 0) {
        pEm->Timer3 = 120;
        pEm->Routine_2++;
      }
      break;
    case 2:
      if (!Blood_off_ck()) {
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      if (--pEm->Timer3 == 0) {
        pEm->Routine_2++;
      }
      break;
    case 3:
      if (EM22_FP(pEm)->Pl_free) {
        if (++EM22_FP(pEm)->Twitch_cnt > EM22_FP(pEm)->Run_cnt) {
          EM22_FP(pEm)->Twitch_cnt = 0;
          EM22_FP(pEm)->Run_cnt = (Rnd() & 63) + 30;
          SET_MOTION(pEm, 0xB, 0, 0xF, 0);
          pEm->Routine_2++;
        }
      }
      break;
    case 4:
      pEm->Routine_2 -= Joint_move(pEm, Kan, Seq, 0x100);
      break;
  }
}

void Pldie_Em122(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long i;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      Rumble_pulse(10, 10);
      Rumble_pulse(8, 25);
      Rumble_set(20, 200, 0);
      Rumble_ramp(90, 200, 0, 20);
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      for (i = 0; i < 4; i++) {
        pP = PL->pSin_parts_ptr + Em22_behead_parts[i];
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x20;
        COLOR_CH_FP(pP)->Color2 = 0x101030;
      }
    case 1:
      if (pEm->Timer0 == 2) {
        Sv.vx = 0;
        Sv.vy = -400;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &Sv, 0);
      }
      if (pEm->Timer0 == 8) {
        Sv.vx = 0;
        Sv.vy = -400;
        Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1800, pEm->Cdir_y), &pEm->pSin_parts_ptr->Workm, &Sv, 0);
      }
      if (pEm->Timer0 == 1) {
        pP = pEm->pSin_parts_ptr + 1;
        pP->Be_flg2 &= ~BE2_SKIN;
      }
      pEm->Timer0++;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
  Add_speedXZ(pEm, 0);
}

void Pldamege_Em124(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Spd;

  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 3, 0, 7, 0);
        Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      } else {
        SET_MOTION(pEm, 2, 0, 7, 0);
        Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      pEm->Timer0 = 200;
      pEm->Timer1 = 0;
      pEm->Routine_2++;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        pEm->Timer1 = 1;
      }
      if (Gacha_ch() && pEm->Timer1 == 0 && Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      }
      if (pEm->Routine_3) {
        Spd = -pEm->Timer0;
      } else {
        Spd = pEm->Timer0;
      }
      pEm->Spd_x += Spd;
      if (pEm->Timer0) {
        pEm->Timer0 -= 50;
      }
  }
  Add_speedXZ(pEm, 0);
}

void Pldie_Em124(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  ENEMY_WORK *pTarg;
  PARTS_W *pP;
  short Ox;
  short Oz;

  pTarg = pEm->pEnemy_ptr;
  Dir = pEm->Routine_3 ? 0 : ANG_180;
  switch (pEm->Routine_2) {
    case 0:
      G.System_flg |= SYS_PL_DEAD;
      G.System_flg |= SYS_EM_KILL;
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 1, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 0, 0, 7, 0);
      }
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Routine_2++;
      pEm->At_no = 0;
    case 1:
      while (pEm->Timer0 == Em22_swallow_time[pEm->Timer1]) {
        pP = pEm->pSin_parts_ptr + Em22_swallow_parts[pEm->Timer1];
        pP->Be_flg2 &= ~BE2_DRAW;
        pEm->Timer1++;
      }
      pEm->Timer0++;
      Ox = pEm->Pos_x;
      Oz = pEm->Pos_z;
      Goto01(pEm, pTarg->Cdir_y + Dir, 300);
      pEm->Cdir_y += Dir;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= Dir;
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2++;
      }
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Ox)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Oz)) >> 3;
      break;
    case 2:
      pEm->Routine_2++;
      pEm->Timer0 = 0;
      break;
    case 3:
      if (++pEm->Timer0 > 30) {
        pEm->Be_flg |= BE_NO_DRAW;
        pEm->Routine_2++;
      }
      break;
    case 4:
      break;
  }
}

void Em22_water(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pP = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
  Sv1.vx = pP->Workm.t[0];
  Sv1.vy = pEm->Water;
  Sv1.vz = pP->Workm.t[2];
  Sv0.vx = 500;
  Sv0.vy = 0;
  Sv0.vz = 0;
  ApplyMatrixSV((MATRIX *)pEm->M, &Sv0, &Sv0);
  Sv0.vx += Sv1.vx;
  Sv0.vy += Sv1.vy;
  Sv0.vz += Sv1.vz;
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, pEm->Cdir_y - (Rnd() << 2)),
              (MATRIX *)&IDMATRIX, &Sv0, 0);
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, pEm->Cdir_y + ANG_180 - (Rnd() << 2)),
              (MATRIX *)&IDMATRIX, &Sv1, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0xc00, Rnd() << 4),
              (MATRIX *)&IDMATRIX, &Sv1, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, Rnd() << 4),
              (MATRIX *)&IDMATRIX, &Sv1, 0);
  Sv0.vx = ANG_90;
  Sv0.vy = 0;
  Sv0.vz = 0;
  Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2800, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv1, &Sv0);
}

long Em22_pl_free_ck(void) {
  ENEMY_WORK *pPl = PL;

  return pPl->Routine_0 == RT_MOVE;
}

long Em22_ck_routine(ENEMY_WORK *pEm, ushort Routine) {
  ENEMY_WORK **pp;
  ENEMY_WORK *pE;

  for (pp = &G.pEnemy[2]; pp != G.pEnemy_end; pp++) {
    pE = *pp;
    if (pE != pEm && (pE->Id == EM_HUNTER || pE->Id == EM_HUNTER_S) && (pE->Be_flg & BE_ACTIVE) &&
        *(ushort *)&pE->Routine_0 == Swap16(Routine)) {
      return 0;
    }
  }
  return 1;
}

long Em22_kill_ck(void) {
  ENEMY_WORK *pPl = PL;
  long a = 110 - pPl->Life;
  long b = Rnd() * 100 / 255;

  return a > b;
}

/* Esp_call 0x39 at an offset from part 3, turned by Cdir_y. */
#define EM22_PART3_EFF(x)                                                    \
  Sv.vx = (x);                                                               \
  Sv.vy = 317;                                                               \
  Sv.vz = -226;                                                              \
  pP = pEm->pSin_parts_ptr;                                                  \
  pP += 3;                                                                   \
  Rot_vector(pEm->Cdir_y, &Sv, &Sv);                                         \
  Sv.vx += pP->Workm.t[0];                                                   \
  Sv.vy += pP->Workm.t[1];                                                   \
  Sv.vz += pP->Workm.t[2];                                                   \
  Esp_call(ESP_BIT(0, 0, 0, 0x39), ESP_MAG_DIR(0x1000, 0), (MATRIX *)&IDMATRIX, &Sv, 0)

long Em22_head_spray(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Sv;

  switch (pEm->Spray_no) {
  case 1:
    pEm->Spray_cnt = 0;
    pEm->Spray_no++;
    EM22_PART3_EFF(208);
    break;
  case 2:
    if (++pEm->Spray_cnt > 4) {
      pEm->Spray_no++;
      pEm->Spray_cnt = 0;
    }
    break;
  case 3:
    pEm->Spray_no++;
    EM22_PART3_EFF(258);
  case 4:
    if (++pEm->Spray_cnt > 3) {
      pEm->Spray_no++;
      pEm->Spray_cnt = 0;
    }
    break;
  case 5:
    pEm->Spray_no++;
    EM22_PART3_EFF(328);
  case 6:
    if (++pEm->Spray_cnt > 2) {
      pEm->Spray_no++;
      pEm->Spray_cnt = 0;
    }
    break;
  case 7:
    pEm->Spray_no++;
    EM22_PART3_EFF(368);
    break;
  case 8:
    pEm->Spray_no++;
    EM22_PART3_EFF(406);
    break;
  case 9:
    pEm->Spray_no = 0;
    EM22_PART3_EFF(408);
  }
  return 0;
}

#undef EM22_PART3_EFF

long Em22_seq_sound(ENEMY_WORK *pEm) {
  long Flg;
  ushort No;
  ushort Seq;
  VECTOR Pos;

  Seq = Get_le16(pEm->pNow_seq);
  Flg = 0;
  if ((Seq & 0xf000) == 0) {
    return 0;
  }
  No = Seq >> 12;
  if ((pEm->Type & EM22_TYPE_KIND_MASK) == EM22_TYPE_POOL && EM22_FP(pEm)->Land_flg == 0) {
    Flg = 1;
  }
  if (G.Stage_no == 4 && G.Room_no == 7 && pEm->Water != 0) {
    Flg = 1;
  }
  if (Flg) {
    Pos.vx = pEm->Pos_x;
    Pos.vy = pEm->Pos_y;
    Pos.vz = pEm->Pos_z;
    switch (No - 1) {
      case 0:
        Snd_se_stad(0x10203, (struct SND_POS *)&Pos, 0, 0);
        return 0;
      case 1:
        Snd_se_stad(0x10204, (struct SND_POS *)&Pos, 0, 0);
        return 0;
      case 2:
      case 11:
        Snd_se_stad(0x10201, (struct SND_POS *)&Pos, 0, 0);
        return 0;
    }
  }
  Snd_se_enem(No - 1, pEm);
  return 0;
}

long Em22_land_ck(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  VECTOR Pos;

  Sv.vx = 500;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y, &Sv, &Sv);
  Pos.vx = pEm->Pos_x + Sv.vx;
  Pos.vy = pEm->Pos_y;
  Pos.vz = pEm->Pos_z + Sv.vz;
  if (Sca_get_ground(&Pos, pEm->At_w, 0x200, 0x20)) {
    return 0;
  }
  Sv.vx = 500;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + ANG_90, &Sv, &Sv);
  Pos.vx = pEm->Pos_x + Sv.vx;
  Pos.vy = pEm->Pos_y;
  Pos.vz = pEm->Pos_z + Sv.vz;
  if (Sca_get_ground(&Pos, pEm->At_w, 0x200, 0x20)) {
    return 0;
  }
  Sv.vx = 500;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + ANG_180, &Sv, &Sv);
  Pos.vx = pEm->Pos_x + Sv.vx;
  Pos.vy = pEm->Pos_y;
  Pos.vz = pEm->Pos_z + Sv.vz;
  if (Sca_get_ground(&Pos, pEm->At_w, 0x200, 0x20)) {
    return 0;
  }
  Sv.vx = 500;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y + ANG_270, &Sv, &Sv);
  Pos.vx = pEm->Pos_x + Sv.vx;
  Pos.vy = pEm->Pos_y;
  Pos.vz = pEm->Pos_z + Sv.vz;
  if (Sca_get_ground(&Pos, pEm->At_w, 0x200, 0x20)) {
    return 0;
  }
  return 1;
}
