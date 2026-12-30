#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sub.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sca.h"
#include "msl_func.h"
#include "root_ck.h"
#include "player.h"
#include "em_id.h"

/* NEW_ENEMY (0x23) and DD2 (0x28). */

/* ENEMY_WORK.Type; a kind from WALL to 0xF starts on a wall, each 90 degrees further round */
#define EM23_TYPE_KIND_MASK 0xF
#define EM23_TYPE_R203_SCE 1  /* room 203's scene */
#define EM23_TYPE_R203_WALL 2 /* room 203's scene, the one on the wall */
#define EM23_TYPE_R21A_SCE 3  /* room 21A's scene: hangs upside down, unseen at first */
#define EM23_TYPE_CEILING 0xB
#define EM23_TYPE_WALL 0xC

/* Limb_flg bits: what is blown off */
#define EM23_LIMB_FRONT_R 0x1
#define EM23_LIMB_FRONT_L 0x2
#define EM23_LIMB_MID_L 0x4
#define EM23_LIMB_HIND_R 0x8

/* ENEMY_WORK as this enemy uses it. */
typedef struct EM23_WORK {
  uchar pad0[0x88];
  long At_pos_x;         /* 0x088 */
  long At_pos_y;         /* 0x08C */
  uchar pad090[0xBC - 0x90];
  ulong pSca_hit_data;   /* 0x0BC: the wall entry last tested (SCA_DATA *) */
  uchar pad0C0[0x1A4 - 0x0C0];
  short Fall_mot_end;    /* 0x1A4: the fall motion has ended (Em23_dm00) */
  short Fall_flg;        /* 0x1A6: falling off the wall after a hit (Em23_dm00) */
  short Fall_land;       /* 0x1A8: on the ground, the get-up motion follows */
  uchar pad1AA[2];
  short Fall2_mot_end;   /* 0x1AC: the fall motion has ended (Em23_dm0a) */
  short Fall2_flg;       /* 0x1AE: falling off the wall after a hit (Em23_dm0a) */
  short Fall2_land;      /* 0x1B0 */
  uchar pad1B2[0x1C4 - 0x1B2];
  ulong Tmp_routine;     /* 0x1C4: Routine_0-3 saved by Em23_Damage */
  uchar pad1C8[4];
  char Side;             /* 0x1CC: bit 0 and bit 1 pick the wall */
  char Jump_flg;         /* 0x1CD: set while in the air in a leap */
  char Wall_st;          /* 0x1CE: 0 floor, 1 climbing up, 2 climbing down, 3 on the wall facing the player, 4 ceiling */
  char Stand_flg;        /* 0x1CF: 1: upright (run-up in mv08, grab in mv09) */
  short Dir;             /* 0x1D0 */
  short Cdir_keep_x;     /* 0x1D2 */
  short Cdir_keep_y;     /* 0x1D4 */
  short Cdir_keep_z;     /* 0x1D6 */
  short Ceiling;         /* 0x1D8: ceiling height, from the room's wall list */
  short Ground;          /* 0x1DA: ground height */
  char Mode;             /* 0x1DC: bit 3 set: no player in reach */
  uchar Atk_timer;       /* 0x1DD: count-down; no attack from the wall (mv0d) while set */
  short Wall_x;          /* 0x1DE: foot of the wall to climb */
  short Wall_z;          /* 0x1E0 */
  short Jump_spd;        /* 0x1E2: vertical speed in a leap */
  short Wait;            /* 0x1E4 */
  short Dir_to;          /* 0x1E6: Dir to turn to: 0 up, 0x800 down */
  SCA_DATA *pArea;       /* 0x1E8: the wall area */
  char No_turn;          /* 0x1EC: set by the ceiling walk: no turn to the wall in mv03 */
  char Bump_cnt;         /* 0x1ED: ticks touching an enemy (Mode 1) or a wall (Mode 2), up to 10 */
  short Goal_x;          /* 0x1EE */
  short Goal_z;          /* 0x1F0 */
  short Step_x;          /* 0x1F2 */
  short Step_z;          /* 0x1F4 */
  short Wall_top;        /* 0x1F6: top of the wall area */
  short Limb_flg;        /* 0x1F8: limbs blown off, EM23_LIMB_* */
  short Dm_timer;        /* 0x1FA: counts down after a hit */
} EM23_WORK;

#define EW(pEm) ((EM23_WORK *)(pEm))

/* The room's wall list (word 0x20 of the room header): entry 0 holds the count in X. A wall has
   Id 0x100 and type 1, Type 0x500/0xA00 for the sides it can climb, the top in the high half of Floor. */
#define ROOM_SCA ((SCA_DATA *)((ulong *)G.pRoom)[8])

/* PARTS_W as this enemy uses it. */
typedef struct EM23_PARTS {
  uchar pad00[0x40];
  MATRIX Workm;          /* 0x40 */
  uchar pad60[0xBC - 0x60];
} EM23_PARTS;

#define PARTS(pEm) ((EM23_PARTS *)(pEm)->pSin_parts_ptr)

ulong Em23_wall_ck(ENEMY_WORK *pEm, long Len);
long Em23_climb_ck(ENEMY_WORK *pEm, SCA_DATA *pA);
void Em23_wake_ck(ENEMY_WORK *pEm);
void Em23_climb_idle(ENEMY_WORK *pEm);
void Em23_climb_alert(ENEMY_WORK *pEm);
void Em23_limb_off(ENEMY_WORK *pEm);
void Em23_turn_down_idle(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_turn_down_alert(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_ofs_set(ENEMY_WORK *pEm);
void Em23_walk_end_ck(ENEMY_WORK *pEm);
void Em23_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern void (*Em23_br01_tbl[2])();
extern void (*Em23_br02_tbl[2])();
extern void (*Em23_sce[2])();
extern void (*Pldie_Em23_tbl[2])();

void Em123(ENEMY_WORK *pEm);
void Em23_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_blood_drip(ENEMY_WORK *pEm);
void Em23_seq_sound(ENEMY_WORK *pEm);
void Em23_kage_set(ENEMY_WORK *pEm);
void Em23_br00(ENEMY_WORK *pEm);
void Em23_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br01(ENEMY_WORK *pEm);
void Em23_walk_end_ck(ENEMY_WORK *pEm);
void Em23_br01_tbl00(ENEMY_WORK *);
void Em23_br01_tbl01(ENEMY_WORK *);
void Em23_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br02(ENEMY_WORK *pEm);
void Em23_br02_tbl00(ENEMY_WORK *);
void Em23_br02_tbl01(ENEMY_WORK *);
void Em23_mv02(ENEMY_WORK *, ulong, ulong);
long Em23_climb_ck(ENEMY_WORK *pEm, SCA_DATA *pA);
ulong Em23_climb_on_ck(ENEMY_WORK *pEm, long Len, long Len2, long Len3);
ulong Em23_corner_ck(ENEMY_WORK *pEm, long Len, long Len2);
long Em23_wall_leap_ck(ENEMY_WORK *pEm, long Len, long Dir, long Ofs);
long Em23_start_wall_ck(ENEMY_WORK *pEm, long Len, long Dir);
ulong Em23_climb_stop_ck(ENEMY_WORK *pEm, long Len);
ulong Em23_ceil_stop_ck(ENEMY_WORK *pEm, long Len);
ulong Em23_wall_ck(ENEMY_WORK *pEm, long Len);
void Em23_wall_dir_set(ENEMY_WORK *pEm);
void Em23_wall_land(ENEMY_WORK *pEm);
void Em23_wall_start_set(ENEMY_WORK *pEm, long Dir);
void Em23_wall_pos_set(ENEMY_WORK *pEm);
void Em23_br03(ENEMY_WORK *pEm);
void Em23_climb_idle(ENEMY_WORK *pEm);
void Em23_climb_alert(ENEMY_WORK *pEm);
void Em23_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_ceil_dir_set(ENEMY_WORK *pEm);
void Em23_br04(ENEMY_WORK *pEm);
void Em23_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br05(ENEMY_WORK *pEm);
void Em23_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br06(ENEMY_WORK *pEm);
void Em23_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br07(ENEMY_WORK *pEm);
void Em23_mv07(ENEMY_WORK *, ulong, ulong);
void Em23_br08(ENEMY_WORK *pEm);
void Em23_mv08(ENEMY_WORK *, ulong, ulong);
void Em23_br09(ENEMY_WORK *pEm);
void Em23_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br0a(ENEMY_WORK *pEm);
void Em23_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br0b(ENEMY_WORK *pEm);
void Em23_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br0c(ENEMY_WORK *pEm);
void Em23_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_leap_goal_set(ENEMY_WORK *pEm);
void Em23_br0d(ENEMY_WORK *pEm);
void Em23_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br0e(ENEMY_WORK *pEm);
void Em23_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_turn_down_idle(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_turn_down_alert(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br0f(ENEMY_WORK *pEm);
void Em23_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br10(ENEMY_WORK *pEm);
void Em23_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br11(ENEMY_WORK *pEm);
void Em23_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br12(ENEMY_WORK *pEm);
void Em23_mv12(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br13(ENEMY_WORK *pEm);
void Em23_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br14(ENEMY_WORK *pEm);
void Em23_mv14(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_br15(ENEMY_WORK *pEm);
void Em23_mv15(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_spit_set(ENEMY_WORK *pEm, short Dir);
long Em23_grab_ok_ck(ENEMY_WORK *pEm, ushort Id0, ushort Id1);
void Em23_wake_all(ENEMY_WORK *pEm);
void Em23_wake_ck(ENEMY_WORK *pEm);
void Em23_water(ENEMY_WORK *pEm);
void Em23_ofs_set(ENEMY_WORK *pEm);
void Em23_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_dm_effect(ENEMY_WORK *pEm);
void Em23_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_dm_freeze(ENEMY_WORK *pEm);
void Em23_dm_fire(ENEMY_WORK *pEm);
void Em23_dm_acid(ENEMY_WORK *pEm);
void Em23_dm_bomb(ENEMY_WORK *pEm);
void Em23_set_blood(ENEMY_WORK *pEm);
void Em23_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_die_freeze(ENEMY_WORK *pEm);
void Em23_die_fire(ENEMY_WORK *pEm);
void Em23_die_acid(ENEMY_WORK *pEm);
void Em23_die_bomb(ENEMY_WORK *pEm);
void Em23_die54(ENEMY_WORK *, ulong, ulong);
void Em23_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_sce01(ENEMY_WORK *, ulong, ulong);
void Em23_Dead(ENEMY_WORK *, ulong, ulong);
void Pldamege_Em123(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_pldm02(ENEMY_WORK *pEm);
void Pldie_Em123(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em23_egg_lay(ENEMY_WORK *pEm);
ENEMY_WORK **Em23_egg_search(ENEMY_WORK **ppE);

ushort Em23_life[16] = {91, 84, 74, 74, 91, 130, 84, 91, 130, 115, 74, 84, 115, 84, 84, 91}; /* Life, by a random index */
ushort Em23_life_easy[16] = {61, 47, 47, 61, 61, 86, 47, 61, 47, 86, 47, 61, 86, 86, 61, 47}; /* Life with SYS_EASY */
void (*Em23_routine_0[9])() = {Em23_Init, Em23_Move, Em23_Damage, Em23_Die, Em23_Scenario, 0, 0, Em23_Dead, 0};
void (*Em23_br[22])() = {Em23_br00, Em23_br01, Em23_br02, Em23_br03, Em23_br04, Em23_br05, Em23_br06, Em23_br07, Em23_br08, Em23_br09, Em23_br0a, Em23_br0b, Em23_br0c, Em23_br0d, Em23_br0e, Em23_br0f, Em23_br10, Em23_br11, Em23_br12, Em23_br13, Em23_br14, Em23_br15};
void (*Em23_mv[22])() = {Em23_mv00, Em23_mv01, Em23_mv02, Em23_mv03, Em23_mv04, Em23_mv05, Em23_mv06, Em23_mv07, Em23_mv08, Em23_mv09, Em23_mv0a, Em23_mv0b, Em23_mv0c, Em23_mv0d, Em23_mv0e, Em23_mv0f, Em23_mv10, Em23_mv11, Em23_mv12, Em23_mv13, Em23_mv14, Em23_mv15};
extern void (*Em23_dm[93])();
extern void (*Em23_die[93])();
extern void (*Pldamage_Em23_tbl[5])();
extern ushort Em25_life[16];
extern ushort Em25_life_easy[16];
void (*Em23_br01_tbl[2])() = {Em23_br01_tbl00, Em23_br01_tbl01};
void (*Em23_br02_tbl[2])() = {Em23_br02_tbl00, Em23_br02_tbl01};
void (*Em23_sce[2])() = {Em23_sce00, Em23_sce01};
void (*Pldie_Em23_tbl[2])() = {Em23_pldie00, Em23_pldie00};

void Em123(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  VECTOR *pTarg;
  ENEMY_WORK *pPl;

  pPl = PL;
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  pTarg = (VECTOR *)&pPl->Pos_x;
  if (EW(pEm)->Mode & 8) {
    if (EW(pEm)->Wait == 0 && Guide_check(pEm->Pos_x, pEm->Pos_z, pEm->nFloor) != 0xff) {
      Root_ck(pEm, pTarg, Rnd_area(), 1);
    }
  } else {
    Root_ck(pEm, pTarg, 0, 0);
  }
  if ((pEm->Sca_info & SCAF_GROUND) && EW(pEm)->Wall_st != 4) {
    EW(pEm)->Ground = pEm->Ground;
  }
  (*Em23_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  pEm->pEnemy_ptr = pPl;
  pEm->Neck_flg &= ~NECK_NO_YAW;
  if (pEm->Type & TYPE_SCE) {
    pEm->Neck_flg |= NECK_NO_YAW;
  }
  if (EW(pEm)->Wall_st != 0 && EW(pEm)->Wall_st != 4) {
    pEm->Be_flg |= BE_NO_PUSH;
  } else {
    pEm->Be_flg &= ~BE_NO_PUSH;
  }
  if (EW(pEm)->Wall_st != 0 || EW(pEm)->Jump_flg != 0) {
    pEm->Be_flg |= BE_NO_GROUND;
  } else {
    pEm->Be_flg &= ~BE_NO_GROUND;
  }
  if (pEm->Water != 0) {
    pP = pEm->pSin_parts_ptr;
    if (pP->Workm.t[1] > pEm->Water && (pEm->Move_cnt & 0xf) == 1 && pEm->Spd_x > 10) {
      Em23_water(pEm);
    }
  }
}

void Em23_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  uchar i;
  long Dir;

  pP = pEm->pSin_parts_ptr;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Damage_cnt = 0;
  EW(pEm)->Limb_flg = 0;
  EW(pEm)->Side = 0;
  EW(pEm)->Jump_flg = 0;
  EW(pEm)->Wall_st = 0;
  EW(pEm)->Stand_flg = 0;
  EW(pEm)->Fall_flg = 0;
  EW(pEm)->Fall2_flg = 0;
  EW(pEm)->Ceiling = *(short *)&ROOM_SCA->Floor;
  EW(pEm)->Wait = 0;
  EW(pEm)->Bump_cnt = 0;
  EW(pEm)->Mode = 8;
  EW(pEm)->Goal_x = EW(pEm)->Goal_z = 0;
  EW(pEm)->Step_x = EW(pEm)->Step_z = 0;
  pEm->Cdir_z = pEm->Cdir_x = 0;
  EW(pEm)->pSca_hit_data = 0;
  EW(pEm)->Atk_timer = 0;
  EW(pEm)->Dm_timer = 0;
  EW(pEm)->Dir = 0;
  EW(pEm)->Dir_to = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x4b004b0, 0, pEm->pSin_parts_ptr->Workm.t);
  pEm->Be_flg |= BE_BLOOD(1);
  ((EM_ATD *)&pEm->At_no)->pEm = pEm;
  ((EM_ATD *)&pEm->At_no)->At_d = ((EM_ATD *)&pEm->At_no)->At_w = 800;
  ((EM_ATD *)&pEm->At_no)->At_h = 1800;
  ((EM_ATD *)&pEm->At_no)->Ofs_x = 0;
  ((EM_ATD *)&pEm->At_no)->Ofs_z = 0;
  ((EM_ATD *)&pEm->At_no)->Ofs_y = 0;
  ((EM_ATD *)&pEm->At_no)->At_flg = 0;
  ((EM_ATD *)&pEm->At_no)->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_top = -1000;
  pEm->Hit_bot = 600;
  pEm->Hit_rate0 = 80;
  pEm->Hit_rate1 = 160;
  pEm->Hit_r = 800;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr + 14;
  pEm->Neck_no = 14;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 96;
  NECK_FP(pP)->Add_dir_z = 96;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  EW(pEm)->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, 0, -1, 8);
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = Em23_life_easy[(Rnd() >> (Rnd() & 3)) & 0xf];
  } else {
    pEm->Max_life = pEm->Life = Em23_life[(Rnd() >> (Rnd() & 3)) & 0xf];
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 10;
    pEm->Life += 10;
  }
  SET_MOTION(pEm, 3, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  if (pEm->Type == (TYPE_SCE | EM23_TYPE_R203_SCE)) {
    pEm->Pos_x = -2622;
    pEm->Pos_y = pEm->Ground = -6500;
    pEm->Pos_z = 6000;
    pEm->Cdir_y = ANG_90;
    pEm->Sce_flg = SCEF_LOOP;
    pEm->Be_flg |= (BE_NO_SCA | BE_NO_GROUND | BE_NO_SHADOW);
    pEm->Type |= (TYPE_NO_MOVE | TYPE_PLC);
    EW(pEm)->Jump_flg = 1;
    Oba_pos_reset((OM_ATD *)&pEm->At_no);
    SET_MOTION(pEm, 0, 0, 7, 0);
    Joint_move(pEm, Kan, Seq, 0x100);
    SET_ROUTINE(pEm, RT_SCE, 0x14, 0, 0);
    EW(pEm)->Mode = 1;
  }
  if (pEm->Type == (TYPE_NO_MOVE | EM23_TYPE_R203_WALL)) {
    EW(pEm)->Ground = pEm->Ground = 0;
    pEm->Cdir_y = ANG_90;
    SET_MOTION(pEm, 5, 0, 1, 0);
    Joint_move(pEm, Kan, Seq, 0x10000);
    pEm->At_w = pEm->At_d = 400;
    EW(pEm)->Side = 1;
    EW(pEm)->Wall_top = -8000;
    EW(pEm)->Wall_st = 4;
    Em23_wall_dir_set(pEm);
    Em23_wall_land(pEm);
    pEm->Pos_x = 3454;
    pEm->Pos_y = -7500;
    pEm->Pos_z = -6255;
    Oba_pos_reset((OM_ATD *)&pEm->At_no);
    SET_MOTION(pEm, 1, 0, 7, 0);
    Spd_get(pEm, Kan, Seq, 0);
    Joint_move(pEm, Kan, Seq, 0x100);
    SET_ROUTINE(pEm, RT_MOVE, 3, 3, 0);
    EW(pEm)->Mode = 2;
  }
  if (pEm->Type == (TYPE_SCE | EM23_TYPE_R21A_SCE)) {
    pEm->Be_flg |= BE_NO_SCA;
    pEm->Type |= TYPE_NO_MOVE;
    SET_MOTION(pEm, 6, 0, 7, 0);
    pEm->Pos_x = 13100;
    pEm->Pos_y = -4000;
    pEm->Pos_z = 2500;
    pEm->Cdir_x = 0;
    pEm->Cdir_y = ANG_180;
    pEm->Cdir_z = ANG_180;
    SET_ROUTINE(pEm, RT_SCE, 1, 0, 0);
    EW(pEm)->Mode = 1;
    i = 0;
    do {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Poly_rgb = 0;
      pP->Be_flg2 &= ~BE2_DRAW;
      i++;
    } while (i < 21);
  }
  if (pEm->Type == EM23_TYPE_CEILING) {
    EW(pEm)->Side = 0;
    Em23_ceil_dir_set(pEm);
    pEm->Ofs_y = -2000;
    pEm->Pos_y = EW(pEm)->Ceiling;
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    SET_MOTION(pEm, 2, 0, 0, 0);
  }
  if ((pEm->Type & EM23_TYPE_KIND_MASK) >= EM23_TYPE_WALL) {
    Dir = pEm->Cdir_y;
    pEm->Cdir_y = 0;
    i = Em23_start_wall_ck(pEm, 3000, ((pEm->Type - EM23_TYPE_WALL) << 10) + ANG_180);
    EW(pEm)->Wall_st = 0;
    pEm->Timer0 = 0;
    Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data);
    pEm->At_w = pEm->At_d = 400;
    Em23_wall_pos_set(pEm);
    pEm->Dest_x = EW(pEm)->Wall_x;
    pEm->Dest_z = EW(pEm)->Wall_z;
    Em23_wall_dir_set(pEm);
    Em23_wall_start_set(pEm, Dir & 0xff0);
    SET_MOTION(pEm, 2, 0, 0, 0);
    Spd_get(pEm, Kan, Seq, 0);
    Joint_move(pEm, Kan, Seq, 0x200);
    pEm->Move_cnt = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 3, 0);
  }
  if (pEm->Model_type & 1) {
    pP = pEm->pSin_parts_ptr;
    pP[14].pTmd = (ulong)pEm->pTex;
  }
  G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em123;
  G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em123;
  pP = pEm->pSin_parts_ptr + 1;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 2;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 5;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 8;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 11;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 14;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 15;
  pP->Be_flg |= PBE_CUT_CK;
  pP = pEm->pSin_parts_ptr + 18;
  pP->Be_flg |= PBE_CUT_CK;
  pEm->Spray_no = 0;
}

void Em23_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EW(pEm)->Dm_timer != 0) {
    EW(pEm)->Dm_timer--;
  }
  Em23_kage_set(pEm);
  Em23_br[pEm->Routine_1](pEm);
  if ((pEm->Sca_info & SCAF_STAIRS) && EW(pEm)->Jump_flg == 0 && !(pEm->Be_flg & BE_NO_GROUND) &&
      EW(pEm)->Stand_flg != 1 &&
      pEm->Routine_1 != 9 && pEm->Routine_1 != 10) {
    Sway_set(pEm, 400, 80, pEm->Slope);
  } else {
    pEm->Be_flg |= BE_SWAY_RETURN;
  }
  Em23_mv[pEm->Routine_1](pEm, Kan, Seq);
  Em23_blood_drip(pEm);
  Em23_seq_sound(pEm);
}

void Em23_blood_drip(ENEMY_WORK *pEm) {
  EM23_PARTS *pP;
  SVECTOR Sv;

  if ((pEm->Move_cnt & 7) == 0 && (Rnd() & 1)) {
    pP = PARTS(pEm);
    pP++;
    Sv.vx = Sv.vy = Sv.vz = 0;
    Esp_call(ESP_BIT(2, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
  }
}

void Em23_seq_sound(ENEMY_WORK *pEm) {
  ushort No;
  ushort Seq;
  VECTOR Pos;

  Seq = Get_le16(pEm->pNow_seq);
  if (Seq & 0xf000) {
    No = (ushort)(Seq >> 12) - 1;
    if (No == 10 && (Rnd() & 3)) {
      return;
    }
    if (No == 11) {
      Pos.vx = pEm->Pos_x;
      Pos.vy = pEm->Pos_y;
      Pos.vz = pEm->Pos_z;
      if (G.Stage_no == 4 && G.Room_no == 7 && pEm->Water != 0) {
        Snd_se_stad(0x10208, (struct SND_POS *)&Pos, 0, 0);
      }
    }
    Snd_se_enem(No, pEm);
  }
}

void Em23_kage_set(ENEMY_WORK *pEm) {
  long n;
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  n = pEm->Ground - pEm->Pos_y;
  n >>= 4;
  if (n > 800) {
    n = 800;
  }
  if (n < 0) {
    n = 0;
  }
  pKage->Half_x = 1200 - n;
  pKage->Half_z = 1200 - n;
  n >>= 2;
  n = 0x80 - n;
  if (n < 16) {
    n = 16;
  }
  n |= n << 16 | n << 8;
  pKage->Prim[0].Code &= Swap32(0xff000000);
  pKage->Prim[1].Code &= Swap32(0xff000000);
  pKage->Prim[0].Code |= Swap32(n);
  pKage->Prim[1].Code |= Swap32(n);
}

void Em23_br00(ENEMY_WORK *pEm) {
  long Add;

  Em23_wake_ck(pEm);
  if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK | ROOM_PL_SHOT)) {
    EW(pEm)->Wait = 90;
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (pEm->Routine_2) {
    if ((long)pEm->L_pl < 2000) {
      Add = 10;
    } else {
      Add = 1;
    }
    pEm->Timer0 += Add;
    if (pEm->Timer0 > 30) {
      pEm->Timer0 = 0;
      if (++pEm->Timer1 > pEm->Timer2) {
        EW(pEm)->Wait = 90;
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
    }
  }
  if (!(EW(pEm)->Mode & 8)) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
}

void Em23_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (Rnd() & 1) {
        SET_MOTION(pEm, 3, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 4, 0, 7, 0);
      }
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Timer2 = (Rnd() & 1) ? 15 : 20;
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_no == 4) {
        Add_speedXZ(pEm, 0);
      }
  }
}

void Em23_br01(ENEMY_WORK *pEm) {
  if (EW(pEm)->Mode & 8) {
    Em23_wake_ck(pEm);
    Em23_walk_end_ck(pEm);
  } else {
    (*Em23_br01_tbl[(EW(pEm)->Mode - 1) & 1])(pEm);
  }
}

void Em23_walk_end_ck(ENEMY_WORK *pEm) {
  if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK | ROOM_PL_SHOT)) {
    EW(pEm)->Wait = 90;
  } else if (--EW(pEm)->Wait == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  }
  if (Em23_wall_ck(pEm, 0x640) && (pEm->Sca_info & SCAF_STAIRS) == 0 &&
      Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data) &&
      pEm->Timer1 == 0) {
    pEm->Timer0 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
}

void Em23_br01_tbl00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Ck0;
  long Ck;
  short Ck2;
  short Ck1;
  long Ret;
  long Hit;
  VECTOR Pos;

  pPl = PL;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  pEm->Ofs_y = 0;
  if (pEm->Timer1) {
    pEm->Timer1--;
  }
  if ((long)pEm->L_pl > 4000) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (Em23_wall_ck(pEm, 0x640) && (pEm->Sca_info & SCAF_STAIRS) == 0 &&
      Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data) &&
      pEm->Timer1 == 0) {
    pEm->Timer0 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
  Ck2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  if (pEm->Id == EM_NEW_ENEMY) {
    if ((long)pEm->L_pl < 3000 && Ck2 == 0 && pPl->Routine_0 == RT_MOVE) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      if ((Rnd() & 0xf) == 0 && Ck) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
      }
    }
  } else if ((long)pEm->L_pl < 6000 && pPl->Routine_0 == RT_MOVE && Ck) {
    SET_ROUTINE(pEm, RT_MOVE, 8, 2, 0);
  }
  if (pEm->At_em_flg & 0x3fff) {
    Ret = Em23_wall_leap_ck(pEm, 3000, ANG_45, -0x200);
    if (Ret && Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data)) {
      Em23_wall_pos_set(pEm);
      EW(pEm)->Goal_x = EW(pEm)->Wall_x;
      EW(pEm)->Goal_z = EW(pEm)->Wall_z;
      Pos.vx = EW(pEm)->Wall_x;
      Pos.vz = EW(pEm)->Wall_z;
      Pos.vy = pEm->Pos_y;
      Hit = Oma_obj_ck_all(&Pos, pEm);
      if ((pEm->Status_flg & ACT_COATED) == 0 && Hit == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
      }
    }
  }
  if ((Rnd() & 0x1f) == 1 && Em23_egg_search(&G.pEnemy[1]) && (long)pEm->L_pl > 8000 &&
      (pEm->Sca_info & SCAF_HIT_WALL) == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0x15, 0, 0);
  }
  if (EW(pEm)->Dm_timer && pEm->Id == EM_DD2 && (long)pEm->L_pl < 6000 && Ck1 == 0 && (long)pEm->L_pl > 1000 && (Rnd() & 1)) {
    SET_ROUTINE(pEm, RT_MOVE, 0x14, 0, 0);
  }
  if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, ANG_90)) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em23_br01_tbl01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Ck0;
  long Ck;
  short Ck1;
  long Ret;
  long Hit;
  VECTOR Pos;

  pPl = PL;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  pEm->Ofs_y = 0;
  if (pEm->Timer1) {
    pEm->Timer1--;
  }
  if ((long)pEm->L_pl > 6000 || (long)pEm->L_pl < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (Em23_wall_ck(pEm, 0x640) && (pEm->Sca_info & SCAF_STAIRS) == 0 &&
      Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data) &&
      pEm->Timer1 == 0) {
    pEm->Timer0 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
  if (pEm->At_em_flg & 0x3fff) {
    Ret = Em23_wall_leap_ck(pEm, 3000, ANG_45, -0x200);
    if (Ret && Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data)) {
      Em23_wall_pos_set(pEm);
      EW(pEm)->Goal_x = EW(pEm)->Wall_x;
      EW(pEm)->Goal_z = EW(pEm)->Wall_z;
      Pos.vx = EW(pEm)->Wall_x;
      Pos.vz = EW(pEm)->Wall_z;
      Pos.vy = pEm->Pos_y;
      Hit = Oma_obj_ck_all(&Pos, pEm);
      if ((pEm->Status_flg & ACT_COATED) == 0 && Hit == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
      }
    }
  }
  if ((Rnd() & 0xf) == 1 && Em23_egg_search(&G.pEnemy[1]) && (long)pEm->L_pl > 8000 &&
      (pEm->Sca_info & SCAF_HIT_WALL) == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0x15, 0, 0);
  }
  if (EW(pEm)->Dm_timer && pEm->Id == EM_DD2 && (long)pEm->L_pl < 6000 && Ck1 == 0 && (long)pEm->L_pl > 1000 && (Rnd() & 1)) {
    SET_ROUTINE(pEm, RT_MOVE, 0x14, 0, 0);
  }
  if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_x, ANG_270)) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em23_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (!(Rnd() & 3) && EW(pEm)->Dm_timer == 0) {
        SET_MOTION(pEm, 0, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 1, 0, 7, 0);
      }
      EW(pEm)->No_turn = 0;
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        if (Rnd() & 1) {
          SET_MOTION(pEm, 0, 0, 7, 0);
        } else {
          SET_MOTION(pEm, 1, 0, 7, 0);
        }
      }
      Add_speedXZ(pEm, 0);
  }
  if (pEm->Spd_x > 12) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Spd_x - 12);
  }
}

void Em23_br02(ENEMY_WORK *pEm) {
  (*Em23_br02_tbl[(EW(pEm)->Mode - 1) & 1])(pEm);
}

void Em23_br02_tbl00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Ck0;
  short Ck1;
  short Ck2;
  long Ck;
  long Ret;

  pPl = PL;
  pEm->Ofs_y = 0;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600);
  Ck2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128);
  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  if (pEm->Timer1) {
    pEm->Timer1--;
  }
  if ((long)pEm->L_pl < 7000 && (long)pEm->L_pl > 6000 && Ck0 == 0 && (pEm->Sca_info & SCAF_STAIRS) == 0 && Ck &&
      (Rnd() & 7) == 0 && (pEm->Status_flg & ACT_COATED) == 0 && (pEm->Status_flg & ACT_SEE_PL)) {
    pEm->Timer2 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
  }
  if (pEm->Id == EM_NEW_ENEMY) {
    if ((long)pEm->L_pl < 2000 && (Rnd() & 7) == 0 && Ck) {
      SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
    }
  } else if ((long)pEm->L_pl < 5000 && Ck) {
    SET_ROUTINE(pEm, RT_MOVE, 8, 2, 0);
  }
  if (Em23_wall_ck(pEm, 0x640) && (pEm->Sca_info & SCAF_STAIRS) == 0 &&
      Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data) &&
      pEm->Timer1 == 0) {
    pEm->Timer0 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600);
  if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90)) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  EW(pEm)->Goal_x = pEm->Dest_x;
  EW(pEm)->Goal_z = pEm->Dest_z;
  if (pEm->At_em_flg || (long)pEm->L_pl > 8000) {
    Ret = Em23_wall_leap_ck(pEm, 2000, ANG_45, -0x200);
    if (Ret && Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data)) {
      EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
      EW(pEm)->Goal_x = (EW(pEm)->pArea->X + EW(pEm)->pArea->X2) >> 2;
      EW(pEm)->Goal_z = (EW(pEm)->pArea->Z + EW(pEm)->pArea->Z2) >> 2;
    }
  }
  if ((Rnd() & 0x3f) == 1 && Em23_egg_search(&G.pEnemy[1]) && (long)pEm->L_pl > 8000 &&
      (pEm->Sca_info & SCAF_HIT_WALL) == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0x15, 0, 0);
  }
  if (EW(pEm)->Dm_timer && pEm->Id == EM_DD2 && (long)pEm->L_pl < 6000 && (long)pEm->L_pl > 1000 && (Rnd() & 1)) {
    SET_ROUTINE(pEm, RT_MOVE, 0x14, 0, 0);
  }
  if ((pEm->At_em_flg & 0x3fff) && ++EW(pEm)->Bump_cnt > 10) {
    EW(pEm)->Bump_cnt = 0;
    if ((long)pEm->L_pl < 5000 && Ck0 == 0 && (pEm->Sca_info & SCAF_STAIRS) == 0 && Ck &&
        (pEm->Status_flg & ACT_COATED) == 0 &&
        (pEm->Status_flg & ACT_SEE_PL)) {
      EW(pEm)->Dm_timer = 0;
      pEm->Timer2 = 0;
      SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 0xf, 0, 0);
    }
  }
}

void Em23_br02_tbl01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Ck0;
  short Ck1;
  long Ck;
  long Ret;

  pPl = PL;
  pEm->Ofs_y = 0;
  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1000);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600);
  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  if (EW(pEm)->Wait) {
    EW(pEm)->Wait--;
  }
  if (pEm->Timer1) {
    pEm->Timer1--;
  }
  if (EW(pEm)->Wait == 0) {
    if ((long)pEm->L_pl < 4000 && Ck0 == 0 && (pEm->Sca_info & SCAF_STAIRS) == 0 && Ck &&
        (pEm->Status_flg & ACT_COATED) == 0 &&
        (pEm->Status_flg & ACT_SEE_PL)) {
      EW(pEm)->Dm_timer = 0;
      pEm->Timer2 = 0;
      SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
    }
  } else if ((long)pEm->L_pl < 2000 && Ck1 == 0 && pPl->Routine_0 == RT_MOVE) {
    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
  }
  if (Em23_wall_ck(pEm, 0x640) && (pEm->Sca_info & SCAF_STAIRS) == 0 &&
      Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data) &&
      pEm->Timer1 == 0) {
    pEm->Timer0 = 0;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
  if ((long)pEm->L_pl < 5000 && (pEm->Status_flg & ACT_SEE_PL)) {
    if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, ANG_270)) {
      SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
    }
  } else if ((Rnd() & 0x17) == 1 && Em23_egg_search(&G.pEnemy[1]) && (pEm->Sca_info & SCAF_HIT_WALL) == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0x15, 0, 0);
  }
  EW(pEm)->Goal_x = pEm->Dest_x;
  EW(pEm)->Goal_z = pEm->Dest_z;
  if (pEm->At_em_flg || (long)pEm->L_pl > 10000) {
    Ret = Em23_wall_leap_ck(pEm, 2000, ANG_45, -0x200);
    if (Ret && Em23_climb_ck(pEm, (SCA_DATA *)EW(pEm)->pSca_hit_data)) {
      EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
      EW(pEm)->Goal_x = (EW(pEm)->pArea->X + EW(pEm)->pArea->X2) >> 2;
      EW(pEm)->Goal_z = (EW(pEm)->pArea->Z + EW(pEm)->pArea->Z2) >> 2;
    }
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    if (++EW(pEm)->Bump_cnt > 10) {
      EW(pEm)->Bump_cnt = 0;
      EW(pEm)->Wait = 0;
    }
  }
  if ((pEm->At_em_flg & 0x8000) && pPl->Damage_cnt == 0 && Ck1 == 0 && pPl->Routine_0 == RT_MOVE) {
    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
  }
}

void Em23_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_3 = Rnd() & 7;
      if (EW(pEm)->Mode != 3) {
        SET_MOTION(pEm, 2, 0, 7, 0);
      } else if (Rnd() & 1) {
        SET_MOTION(pEm, 2, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 1, 0, 7, 0);
      }
      if (pEm->Status_flg & ACT_COATED) {
        SET_MOTION(pEm, 1, 0, 7, 0);
      }
      EW(pEm)->No_turn = 0;
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (EW(pEm)->Mode == 1) {
        pEm->Spd_x = pEm->Spd_x * 5;
        pEm->Spd_x = pEm->Spd_x >> 2;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        if (EW(pEm)->Mode == 3) {
          if (Rnd() & 1) {
            SET_MOTION(pEm, 2, 0, 7, 0);
          } else {
            SET_MOTION(pEm, 1, 0, 7, 0);
          }
        }
        if (pEm->Routine_3 > 3) {
          pEm->Routine_3 -= 2;
        } else {
          pEm->Routine_3 = Rnd() & 7;
        }
        if (pEm->Status_flg & ACT_COATED) {
          SET_MOTION(pEm, 1, 0, 7, 0);
        }
      }
      Add_speedXZ(pEm, 0);
  }
  if (EW(pEm)->Mode == 1) {
    if (pEm->Move_no == 2 && pEm->Spd_x > 120) {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Spd_x - 120);
    }
  } else if (pEm->Move_no == 2 && pEm->Spd_x > 100) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Spd_x - 100);
  }
  if (pEm->Move_no == 1 && pEm->Spd_x > 30) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Spd_x - 30);
  }
}

long Em23_climb_ck(ENEMY_WORK *pEm, SCA_DATA *pA) {
  long Ck;

  Ck = Sca_get_dir((VECTOR *)&pEm->Pos_x, (SCA_DATA *)pA);
  EW(pEm)->Side = Ck;
  if (Ck & 1) {
    if (pA->X + 800 < pEm->Pos_x && pA->X2 - 800 > pEm->Pos_x && (pA->Type & (SCAT_SIDE_X | SCAT_SIDE_X2))) {
      EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
      return 1;
    }
    return 0;
  }
  if (pA->Z + 800 < pEm->Pos_z && pA->Z2 - 800 > pEm->Pos_z && (pA->Type & (SCAT_SIDE_Z2 | SCAT_SIDE_Z))) {
    EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
    return 1;
  }
  return 0;
}

ulong Em23_climb_on_ck(ENEMY_WORK *pEm, long Len, long Len2, long Len3) {
  SCA_DATA *pA;
  long Ret;
  long *pPos;
  SCA_DATA *pEnd;
  long A;
  long B;
  MATRIX M;
  MATRIX M2;
  VECTOR Pos;
  VECTOR P2;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->pSin_parts_ptr->Workm.t[0];
  Pos.vy = Sv1.vy += pEm->pSin_parts_ptr->Workm.t[1];
  Pos.vz = Sv1.vz += pEm->pSin_parts_ptr->Workm.t[2];
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
      B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  if (Len2 == 0 || Ret != 0) {
    return Ret;
  }
  P2.vx = Pos.vx;
  P2.vy = Pos.vy;
  P2.vz = Pos.vz;
  Sv1.vx = 0;
  Sv1.vz = 800;
  Sv1.vy = 0;
  RotMatrix(&Sv1, &M2);
  MulMatrix2(&M, &M2);
  Sv0.vx = Len2;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M2, &Sv0, &Sv1);
  P2.vx += Sv1.vx;
  P2.vy += Sv1.vy;
  P2.vz += Sv1.vz;
  pA = ROOM_SCA;
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      B = (P2.vx >> 1) << 16 | (ushort)(P2.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  if (Len3 == 0 || Ret != 0) {
    return Ret;
  }
  Pos.vx = P2.vx;
  Pos.vy = P2.vy;
  Pos.vz = P2.vz;
  Sv0.vx = -Len3;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  P2.vx += Sv1.vx;
  P2.vy += Sv1.vy;
  P2.vz += Sv1.vz;
  pA = ROOM_SCA;
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      B = (P2.vx >> 1) << 16 | (ushort)(P2.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  return 1 - Ret;
}

ulong Em23_corner_ck(ENEMY_WORK *pEm, long Len, long Len2) {
  SCA_DATA *pA;
  long Ret;
  long *pPos;
  SCA_DATA *pEnd;
  long A;
  long B;
  MATRIX M;
  MATRIX M2;
  VECTOR Pos;
  VECTOR Pos2;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->pSin_parts_ptr->Workm.t[0];
  Pos.vy = Sv1.vy += pEm->pSin_parts_ptr->Workm.t[1];
  Pos.vz = Sv1.vz += pEm->pSin_parts_ptr->Workm.t[2];
  Pos2.vx = Pos.vx;
  Pos2.vy = Pos.vy;
  Pos2.vz = Pos.vz;
  Sv1.vx = 0;
  Sv1.vz = 800;
  Sv1.vy = 0;
  RotMatrix(&Sv1, &M2);
  MulMatrix2(&M, &M2);
  Sv0.vx = Len2;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M2, &Sv0, &Sv1);
  Pos2.vx += Sv1.vx;
  Pos2.vy += Sv1.vy;
  Pos2.vz += Sv1.vz;
  pA = ROOM_SCA;
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x200) && (pA->Id & 0xf) == 1) {
      A = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      B = (Pos2.vx >> 1) << 16 | (ushort)(Pos2.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  return Ret;
}

long Em23_wall_leap_ck(ENEMY_WORK *pEm, long Len, long Dir, long Ofs) {
  SCA_DATA *pA;
  long Ret;
  long *pPos;
  SCA_DATA *pEnd;
  long A;
  long B;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y + Dir;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->Pos_x;
  Pos.vy = Sv1.vy += pEm->Pos_y;
  Pos.vz = Sv1.vz += pEm->Pos_z;
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
      B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  Ret <<= 1;
  if (Ofs == 0) {
    return Ret;
  }
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y + Dir;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->Pos_x;
  Pos.vy = Sv1.vy += pEm->Pos_y;
  Pos.vz = Sv1.vz += pEm->Pos_z;
  pEnd = pA + ROOM_SCA->X;
  while (!(Ret & 1) && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
      B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      Ret |= Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  if (Ret & 1) {
    if (!(Ret & 2) || (Rnd() & 1)) {
      EW(pEm)->pSca_hit_data = (ulong)pA;
    }
  }
  return Ret;
}

long Em23_start_wall_ck(ENEMY_WORK *pEm, long Len, long Dir) {
  SCA_DATA *pA;
  long Ret;
  long *pPos;
  SCA_DATA *pEnd;
  long A;
  long B;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = &pEm->Pos_x;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y + Dir;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->Pos_x;
  Pos.vy = Sv1.vy += pEm->Pos_y;
  Pos.vz = Sv1.vz += pEm->Pos_z;
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if ((pA->Id & 0x100) && (pA->Id & 0xf) == 1) {
      A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
      B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
      Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  Ret <<= 1;
  return Ret;
}

ulong Em23_climb_stop_ck(ENEMY_WORK *pEm, long Len) {
  SCA_DATA *pA;
  long *pPos;
  long A;
  long B;
  SCA_DATA *pEnd;
  long Ret;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->pSin_parts_ptr->Workm.t[0];
  Pos.vy = Sv1.vy += pEm->pSin_parts_ptr->Workm.t[1];
  Pos.vz = Sv1.vz += pEm->pSin_parts_ptr->Workm.t[2];
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if (pA->Id & 0x200) {
      if ((pA->Id & 0xf) == 1) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
      }
      if ((pA->Id & 0xf) == 0) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_circle(A, B, (SCA_DATA *)pA);
      }
      if ((pA->Id & 0xf) == 2) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_koban_x(A, B, (SCA_DATA *)pA);
      }
      if ((pA->Id & 0xf) == 3) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_koban_z(A, B, (SCA_DATA *)pA);
      }
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  return Ret;
}

ulong Em23_ceil_stop_ck(ENEMY_WORK *pEm, long Len) {
  SCA_DATA *pA;
  long *pPos;
  long Ret;
  long A;
  long B;
  SCA_DATA *pEnd;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->pSin_parts_ptr->Workm.t[0];
  Pos.vy = Sv1.vy += pEm->pSin_parts_ptr->Workm.t[1];
  Pos.vz = Sv1.vz += pEm->pSin_parts_ptr->Workm.t[2];
  pEnd = pA + ROOM_SCA->X;
  while (Ret == 0 && ++pA != pEnd) {
    if (pA->Id & 0x200) {
      if ((pA->Id & 0xf) == 0) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_circle(A, B, (SCA_DATA *)pA);
      }
      if ((pA->Id & 0xf) == 2) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_koban_x(A, B, (SCA_DATA *)pA);
      }
      if ((pA->Id & 0xf) == 3) {
        A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
        B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
        Ret = Sca_ck_line_koban_z(A, B, (SCA_DATA *)pA);
      }
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pA;
  return Ret;
}

ulong Em23_wall_ck(ENEMY_WORK *pEm, long Len) {
  SCA_DATA *pA;
  long Rt;
  long *pPos;
  long A;
  long B;
  SCA_DATA *pEnd;
  long Ret;
  SCA_DATA *pHit;
  MATRIX M;
  VECTOR Pos;
  SVECTOR Sv1;
  SVECTOR Sv0;

  pA = ROOM_SCA;
  pHit = 0;
  Ret = 0;
  pPos = pEm->pSin_parts_ptr->Workm.t;
  Sv1.vx = pEm->Cdir_x;
  Sv1.vz = pEm->Cdir_z;
  Sv1.vy = pEm->Cdir_y;
  RotMatrix(&Sv1, &M);
  Sv0.vx = Len;
  Sv0.vy = Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv1);
  Pos.vx = Sv1.vx += pEm->pSin_parts_ptr->Workm.t[0];
  Pos.vy = Sv1.vy += pEm->pSin_parts_ptr->Workm.t[1];
  Pos.vz = Sv1.vz += pEm->pSin_parts_ptr->Workm.t[2];
  pEnd = pA + ROOM_SCA->X;
  A = (pPos[0] >> 1) << 16 | (ushort)(pPos[2] >> 1);
  B = (Pos.vx >> 1) << 16 | (ushort)(Pos.vz >> 1);
  while (Ret != 2 && ++pA != pEnd) {
    if (pA->Id & 0x300) {
      Rt = 0;
      if (pA->Id & 0x100) {
        if ((pA->Id & 0xf) == 1) {
          Rt = Sca_ck_line_slope(A, B, (SCA_DATA *)pA);
        }
      } else {
        if ((pA->Id & 0xf) == 0) {
          Rt = Sca_ck_line_circle(A, B, (SCA_DATA *)pA);
          Rt <<= 1;
        }
        if ((pA->Id & 0xf) == 2) {
          Rt = Sca_ck_line_koban_x(A, B, (SCA_DATA *)pA);
          Rt <<= 1;
        }
        if ((pA->Id & 0xf) == 3) {
          Rt = Sca_ck_line_koban_z(A, B, (SCA_DATA *)pA);
          Rt <<= 1;
        }
      }
      if (Rt != 0) {
        Ret = Rt;
        pHit = pA;
      }
    }
  }
  EW(pEm)->pSca_hit_data = (ulong)pHit;
  return Ret & 1;
}

void Em23_wall_dir_set(ENEMY_WORK *pEm) {
  long Side;

  Side = EW(pEm)->Side;
  if (Side & 1) {
    pEm->Cdir_z = 0;
    if (Side & 2) {
      pEm->Cdir_y = ANG_90;
      pEm->Cdir_x = ANG_270;
    } else {
      pEm->Cdir_y = ANG_270;
      pEm->Cdir_x = ANG_90;
    }
  } else {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = ANG_270;
    if (Side & 2) {
      pEm->Cdir_y = 0;
    } else {
      pEm->Cdir_y = ANG_180;
    }
  }
  EW(pEm)->Cdir_keep_x = pEm->Cdir_x;
  EW(pEm)->Cdir_keep_y = pEm->Cdir_y;
  EW(pEm)->Cdir_keep_z = pEm->Cdir_z;
}

void Em23_wall_land(ENEMY_WORK *pEm) {
  MATRIX Mat;
  SVECTOR Sv;

  Sv.vx = 0;
  Sv.vy = 758;
  Sv.vz = 0;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, &Mat);
  ApplyMatrixSV(&Mat, &Sv, &Sv);
  pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0] + Sv.vx;
  pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2] + Sv.vz;
  pEm->Pos_y = pEm->pSin_parts_ptr->Workm.t[1] + Sv.vy;
  pEm->Ofs_y = -900;
  Oba_pos_reset((OM_ATD *)&pEm->At_no);
  if (EW(pEm)->Wall_st == 4) {
    EW(pEm)->Wall_st = 2;
    EW(pEm)->Dir = ANG_180;
    EW(pEm)->Dir_to = ANG_180;
  } else {
    EW(pEm)->Wall_st = 1;
    EW(pEm)->Dir = 0;
    EW(pEm)->Dir_to = 0;
  }
  pEm->Timer0 = 0;
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
}

void Em23_wall_start_set(ENEMY_WORK *pEm, long Dir) {
  pEm->Pos_x = pEm->Old_x = EW(pEm)->Wall_x;
  pEm->Pos_z = pEm->Old_z = EW(pEm)->Wall_z;
  pEm->Ofs_y = -900;
  Oba_pos_reset((OM_ATD *)&pEm->At_no);
  EW(pEm)->Dir = Dir;
  EW(pEm)->Dir &= 0xfff;
  if (EW(pEm)->Dir > ANG_90 && EW(pEm)->Dir < ANG_270) {
    EW(pEm)->Wall_st = 2;
    EW(pEm)->Dir_to = ANG_180;
  } else {
    EW(pEm)->Wall_st = 1;
    EW(pEm)->Dir_to = 0;
  }
  pEm->Timer0 = 0;
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
}

void Em23_wall_pos_set(ENEMY_WORK *pEm) {
  SCA_DATA *pA;
  long Side;

  pA = EW(pEm)->pArea;
  EW(pEm)->Wall_top = EW(pEm)->pArea->Floor >> 16;
  Side = EW(pEm)->Side;
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      EW(pEm)->Wall_z = pA->Z2 + 10;
      EW(pEm)->Wall_x = pEm->Pos_x;
    } else {
      EW(pEm)->Wall_z = pA->Z - 10;
      EW(pEm)->Wall_x = pEm->Pos_x;
    }
  } else if (EW(pEm)->Side & 2) {
    EW(pEm)->Wall_z = pEm->Pos_z;
    EW(pEm)->Wall_x = pA->X - 10;
  } else {
    EW(pEm)->Wall_z = pEm->Pos_z;
    EW(pEm)->Wall_x = pA->X2 + 10;
  }
}

void Em23_br03(ENEMY_WORK *pEm) {
  if (EW(pEm)->Mode & 8) {
    Em23_wake_ck(pEm);
    Em23_climb_idle(pEm);
  } else {
    Em23_climb_alert(pEm);
  }
}

void Em23_climb_idle(ENEMY_WORK *pEm) {
  SCA_DATA *pA;
  long Old;

  pA = EW(pEm)->pArea;
  if (EW(pEm)->Wait) {
    EW(pEm)->Wait--;
  }
  EW(pEm)->Dir &= 0xfff;
  Old = EW(pEm)->Ground;
  EW(pEm)->Ground = Sca_get_ground((VECTOR *)&EW(pEm)->At_pos_x, 0, -1, 8);
  if (EW(pEm)->Ground < EW(pEm)->At_pos_y) {
    EW(pEm)->Ground = Old;
  }
  if (pEm->Routine_2 == 3 || pEm->Routine_2 == 5) {
    if (EW(pEm)->Dir_to == 0) {
      if (EW(pEm)->Dir) {
        if (EW(pEm)->Dir < ANG_180) {
          EW(pEm)->Dir -= 16;
        } else {
          EW(pEm)->Dir += 16;
        }
      }
    } else if (EW(pEm)->Dir != ANG_180) {
      if (EW(pEm)->Dir < ANG_180) {
        EW(pEm)->Dir += 16;
      } else {
        EW(pEm)->Dir -= 16;
      }
    }
    if (EW(pEm)->Side & 1) {
      if (EW(pEm)->Side & 2) {
        pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
      } else {
        pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
      }
    } else {
      pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
    }
  }
  if (pEm->Routine_2 == 3) {
    pEm->Timer0++;
    if (EW(pEm)->Ceiling > EW(pEm)->Wall_top) {
      if (pEm->Pos_y - 1600 < EW(pEm)->Ceiling && EW(pEm)->Wall_st == 1) {
        pEm->Timer0 = 0;
        SET_ROUTINE_2_3(pEm, 0xB, 0);
      }
    } else if (pEm->Pos_y - 1600 < EW(pEm)->Wall_top && EW(pEm)->Wall_st == 1) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (pEm->Pos_y > EW(pEm)->Ground - 1600 && EW(pEm)->Wall_st == 2) {
      SET_ROUTINE(pEm, RT_MOVE, 3, 4, 0);
    }
    if ((EW(pEm)->Wall_st == 1 || EW(pEm)->Wall_st == 2) &&
        ((EW(pEm)->Dir < 3456 && EW(pEm)->Dir > 2688) || (EW(pEm)->Dir < 1408 && EW(pEm)->Dir > 640)) &&
        Em23_wall_ck(pEm, 1600)) {
      SET_ROUTINE(pEm, RT_MOVE, 3, 9, 0);
      pEm->Timer0 = 0;
    }
    if (Old != EW(pEm)->Ground && pEm->Pos_y > EW(pEm)->Ground - 600 && EW(pEm)->Wall_st != 2 && pEm->Routine_1 != 0xe) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
  }
}

void Em23_climb_alert(ENEMY_WORK *pEm) {
  SCA_DATA *pA;
  long Old;

  pA = EW(pEm)->pArea;
  EW(pEm)->Dir &= 0xfff;
  Old = EW(pEm)->Ground;
  EW(pEm)->Ground = Sca_get_ground((VECTOR *)&EW(pEm)->At_pos_x, 0, -1, 8);
  if (EW(pEm)->Ground < EW(pEm)->At_pos_y) {
    EW(pEm)->Ground = Old;
  }
  if (pEm->Routine_2 == 3 || pEm->Routine_2 == 5) {
    if (EW(pEm)->Dir_to == 0) {
      if (EW(pEm)->Dir) {
        if (EW(pEm)->Dir < ANG_180) {
          EW(pEm)->Dir -= 16;
        } else {
          EW(pEm)->Dir += 16;
        }
      }
    } else if (EW(pEm)->Dir != ANG_180) {
      if (EW(pEm)->Dir < ANG_180) {
        EW(pEm)->Dir += 16;
      } else {
        EW(pEm)->Dir -= 16;
      }
    }
    if (EW(pEm)->Side & 1) {
      if (EW(pEm)->Side & 2) {
        pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
      } else {
        pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
      }
    } else {
      pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
    }
  }
  if (pEm->Routine_2 == 3) {
    pEm->Timer0++;
    if (EW(pEm)->Ceiling > EW(pEm)->Wall_top) {
      if (pEm->Pos_y - 1600 < EW(pEm)->Ceiling && EW(pEm)->Wall_st == 1) {
        pEm->Timer0 = 0;
        SET_ROUTINE_2_3(pEm, 0xB, 0);
      }
    } else if (pEm->Pos_y - 1600 < EW(pEm)->Wall_top && EW(pEm)->Wall_st == 1) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (pEm->Pos_y > EW(pEm)->Ground - 1600 && EW(pEm)->Wall_st == 2) {
      SET_ROUTINE(pEm, RT_MOVE, 3, 4, 0);
    }
    if ((EW(pEm)->Wall_st == 1 || EW(pEm)->Wall_st == 2) &&
        ((EW(pEm)->Dir < 3456 && EW(pEm)->Dir > 2688) || (EW(pEm)->Dir < 1408 && EW(pEm)->Dir > 640))) {
      if (Em23_wall_ck(pEm, 1600)) {
        SET_ROUTINE(pEm, RT_MOVE, 3, 9, 0);
        pEm->Timer0 = 0;
      }
      if (EW(pEm)->Ceiling > EW(pEm)->Wall_top) {
        if (pEm->Pos_y - 1600 > EW(pEm)->Ceiling && EW(pEm)->Wall_st == 1) {
          EW(pEm)->Wall_st = 3;
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        }
      } else if (pEm->Pos_y - 1600 > EW(pEm)->Wall_top && EW(pEm)->Wall_st == 1) {
        EW(pEm)->Wall_st = 3;
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      }
      if (pEm->Pos_y < EW(pEm)->Ground - 1600 && EW(pEm)->Wall_st == 2) {
        EW(pEm)->Wall_st = 3;
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      }
    }
    if (Old != EW(pEm)->Ground && pEm->Pos_y > EW(pEm)->Ground - 600 && EW(pEm)->Wall_st != 2 && pEm->Routine_1 != 0xe) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
  }
}

void Em23_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long i;

  i = (EW(pEm)->Mode & 8) ? 1 : 2;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->At_w = pEm->At_d = 400;
      Em23_wall_pos_set(pEm);
      EW(pEm)->Wall_st = 1;
      pEm->Timer0 = 0;
    case 1:
      pEm->Dest_x = EW(pEm)->Wall_x;
      pEm->Dest_z = EW(pEm)->Wall_z;
      Spd_get(pEm, Kan, Seq, 0);
      do {
        if (pEm->Move_cnt == 45) {
          SVECTOR Sv;
          MATRIX Mat;

          Em23_wall_dir_set(pEm);
          Sv.vx = 0;
          Sv.vy = 758;
          Sv.vz = 0;
          RotMatrix((SVECTOR *)&pEm->Cdir_x, &Mat);
          ApplyMatrixSV(&Mat, &Sv, &Sv);
          pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0] + Sv.vx;
          pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2] + Sv.vz;
          pEm->Pos_y = pEm->pSin_parts_ptr->Workm.t[1] + Sv.vy;
          pEm->Ofs_y = -900;
          Oba_pos_reset((OM_ATD *)&pEm->At_no);
          if (EW(pEm)->Wall_st == 4) {
            EW(pEm)->Wall_st = 2;
            EW(pEm)->Dir = ANG_180;
            EW(pEm)->Dir_to = ANG_180;
          } else {
            EW(pEm)->Wall_st = 1;
            EW(pEm)->Dir = 0;
            EW(pEm)->Dir_to = 0;
          }
          pEm->Timer0 = 0;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
            } else {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
            }
          } else {
            pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
          }
        }
        if (Joint_move(pEm, Kan, Seq, 0x200)) {
          i = 1;
          pEm->Routine_2++;
        } else if (pEm->Move_cnt > 9 && pEm->Move_cnt < 21) {
          pEm->Pos_x += (EW(pEm)->Wall_x - pEm->Pos_x) / 10;
          pEm->Pos_z += (EW(pEm)->Wall_z - pEm->Pos_z) / 10;
        }
      } while (--i);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = pEm->Spd_z = pEm->Spd_y = 0;
      }
      Add_speedXZ(pEm, 0);
      if (!EW(pEm)->No_turn) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      }
      break;
    case 2:
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Routine_2 = 3;
    case 3: {
      SVECTOR Sv;
      MATRIX Mat;

      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x200);
      Sv.vx = Sv.vz = 0;
      Sv.vy = (short)EW(pEm)->Dir;
      RotMatrix(&Sv, &Mat);
      ApplyMatrixSV(&Mat, (SVECTOR *)&pEm->Spd_x, &Sv);
      pEm->Pos_y -= Sv.vx;
      if (EW(pEm)->Side & 1) {
        pEm->Pos_x += Sv.vz;
      } else {
        pEm->Pos_z += Sv.vz;
      }
      if (EW(pEm)->Wall_st == 1 && pEm->Timer0 > 10 && EW(pEm)->Dir_to == EW(pEm)->Dir) {
        EW(pEm)->Wall_st = 3;
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      }
      Em23_ofs_set(pEm);
      break;
    }
    case 4:
      EW(pEm)->Dir_to = ANG_180;
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 5;
    case 5: {
      SVECTOR Sv;
      MATRIX Mat;

      Spd_get(pEm, Kan, Seq, 0);
      do {
        if (pEm->Routine_2 == 5) {
          pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
        }
      } while (--i);
      if (pEm->Move_cnt > 9 && pEm->Move_cnt < 21) {
        pEm->Pos_y += (EW(pEm)->Ground - 1600 - pEm->Pos_y) / 10;
      }
      if (pEm->Routine_2 == 6) {
        SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
        pEm->Pos_y = EW(pEm)->Ground;
        pEm->Cdir_x = pEm->Cdir_z = 0;
        pEm->Cdir_y = EW(pEm)->Dir - ANG_180 + (EW(pEm)->Side << 10);
        pEm->Cdir_y &= 0xfff;
        pEm->Pos_x = ((KAGE_WORK *)pEm->pKage_work)->Pos_x;
        pEm->Pos_z = ((KAGE_WORK *)pEm->pKage_work)->Pos_z;
        pEm->Ofs_x = pEm->Ofs_z = 0;
        EW(pEm)->Wall_st = 0;
        break;
      }
      Sv.vx = Sv.vz = 0;
      Sv.vy = (short)EW(pEm)->Dir;
      RotMatrix(&Sv, &Mat);
      ApplyMatrixSV(&Mat, (SVECTOR *)&pEm->Spd_x, &Sv);
      pEm->Pos_y -= Sv.vx;
      if (EW(pEm)->Side & 1) {
        pEm->Pos_x += Sv.vz;
      } else {
        pEm->Pos_z += Sv.vz;
      }
      break;
    }
    case 7:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 8;
      pEm->Be_flg |= BE_NO_SCA;
    case 8:
      do {
        SVECTOR Sv;
        MATRIX Mat;

        Spd_get(pEm, Kan, Seq, 0);
        if (Joint_move(pEm, Kan, Seq, 0x200)) {
          i = 1;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_x = 0;
              pEm->Cdir_z = ANG_270;
              if (EW(pEm)->Dir > ANG_180) {
                EW(pEm)->Side = 0;
                EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
                pEm->Cdir_y = ANG_180;
              } else {
                EW(pEm)->Side = 2;
                pEm->Cdir_y = 0;
              }
            } else {
              pEm->Cdir_x = 0;
              pEm->Cdir_z = ANG_270;
              if (EW(pEm)->Dir > ANG_180) {
                EW(pEm)->Side = 0;
                pEm->Cdir_y = ANG_180;
              } else {
                EW(pEm)->Side = 2;
                EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
                pEm->Cdir_y = 0;
              }
            }
          } else {
            pEm->Cdir_z = 0;
            if (EW(pEm)->Side & 2) {
              if (EW(pEm)->Dir > ANG_180) {
                EW(pEm)->Side = 3;
                pEm->Cdir_y = ANG_90;
                pEm->Cdir_x = ANG_270;
              } else {
                EW(pEm)->Side = 1;
                EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
                pEm->Cdir_y = ANG_270;
                pEm->Cdir_x = ANG_90;
              }
            } else if (EW(pEm)->Dir > ANG_180) {
              EW(pEm)->Side = 3;
              EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
              pEm->Cdir_y = ANG_90;
              pEm->Cdir_x = ANG_270;
            } else {
              EW(pEm)->Side = 1;
              pEm->Cdir_y = ANG_270;
              pEm->Cdir_x = ANG_90;
            }
          }
          if (Rnd() & 1) {
            EW(pEm)->Dir_to = 0;
            EW(pEm)->Wall_st = 1;
            pEm->Timer0 = 0;
          } else {
            EW(pEm)->Dir_to = ANG_180;
            EW(pEm)->Wall_st = 2;
          }
          EW(pEm)->Cdir_keep_x = pEm->Cdir_x;
          EW(pEm)->Cdir_keep_y = pEm->Cdir_y;
          EW(pEm)->Cdir_keep_z = pEm->Cdir_z;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
            } else {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
            }
          } else {
            pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
          }
          SET_MOTION(pEm, 2, 0, 7, 0);
          EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
          Em23_wall_pos_set(pEm);
          pEm->Pos_x = ((KAGE_WORK *)pEm->pKage_work)->Pos_x;
          pEm->Pos_z = ((KAGE_WORK *)pEm->pKage_work)->Pos_z;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Pos_z -= 758;
            } else {
              pEm->Pos_z += 758;
            }
          } else if (EW(pEm)->Side & 2) {
            pEm->Pos_x += 758;
          } else {
            pEm->Pos_x -= 758;
          }
          pEm->Timer0 = 0;
          pEm->Be_flg &= ~BE_NO_SCA;
          EW(pEm)->Wall_st = 3;
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        } else {
          Sv.vx = Sv.vz = 0;
          Sv.vy = (short)EW(pEm)->Dir;
          RotMatrix(&Sv, &Mat);
          ApplyMatrixSV(&Mat, (SVECTOR *)&pEm->Spd_x, &Sv);
          pEm->Pos_y -= Sv.vx;
          if (EW(pEm)->Side & 1) {
            pEm->Pos_x += Sv.vz;
          } else {
            pEm->Pos_z += Sv.vz;
          }
          if (EW(pEm)->Dir > ANG_180) {
            EW(pEm)->Dir = EW(pEm)->Dir + (EW(pEm)->Dir == ANG_270 ? 0 : EW(pEm)->Dir > ANG_270 ? -16 : 16);
          } else {
            EW(pEm)->Dir = EW(pEm)->Dir + (EW(pEm)->Dir == ANG_90 ? 0 : EW(pEm)->Dir > ANG_90 ? -16 : 16);
          }
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
            } else {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
            }
          } else {
            pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
          }
        }
        Em23_ofs_set(pEm);
      } while (--i);
      break;
    case 9:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 10;
      pEm->Be_flg |= BE_NO_SCA;
    case 10:
      Spd_get(pEm, Kan, Seq, 0);
      do {
        SVECTOR Sv;
        MATRIX Mat;

        if (Joint_move(pEm, Kan, Seq, 0x200)) {
          i = 1;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              if (EW(pEm)->Dir > ANG_180) {
                EW(pEm)->Side = 2;
                pEm->Cdir_y = 0;
              } else {
                EW(pEm)->Side = 0;
                EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
                pEm->Cdir_y = ANG_180;
              }
            } else if (EW(pEm)->Dir > ANG_180) {
              EW(pEm)->Side = 2;
              EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
              pEm->Cdir_y = 0;
            } else {
              EW(pEm)->Side = 0;
              pEm->Cdir_y = ANG_180;
            }
            pEm->Cdir_x = 0;
            pEm->Cdir_z = ANG_270;
          } else {
            if (EW(pEm)->Side & 2) {
              if (EW(pEm)->Dir > ANG_180) {
                EW(pEm)->Side = 1;
                EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
                pEm->Cdir_y = ANG_270;
                pEm->Cdir_x = ANG_90;
              } else {
                EW(pEm)->Side = 3;
                pEm->Cdir_y = ANG_90;
                pEm->Cdir_x = ANG_270;
              }
            } else if (EW(pEm)->Dir > ANG_180) {
              EW(pEm)->Side = 1;
              pEm->Cdir_y = ANG_270;
              pEm->Cdir_x = ANG_90;
            } else {
              EW(pEm)->Side = 3;
              EW(pEm)->Dir = ANG_360 - EW(pEm)->Dir;
              pEm->Cdir_y = ANG_90;
              pEm->Cdir_x = ANG_270;
            }
            pEm->Cdir_z = 0;
          }
          EW(pEm)->Cdir_keep_x = pEm->Cdir_x;
          EW(pEm)->Cdir_keep_y = pEm->Cdir_y;
          EW(pEm)->Cdir_keep_z = pEm->Cdir_z;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
            } else {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
            }
          } else {
            pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
          }
          EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
          Em23_wall_pos_set(pEm);
          pEm->Pos_x = ((KAGE_WORK *)pEm->pKage_work)->Pos_x;
          pEm->Pos_z = ((KAGE_WORK *)pEm->pKage_work)->Pos_z;
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Pos_z -= 758;
            } else {
              pEm->Pos_z += 758;
            }
          } else if (EW(pEm)->Side & 2) {
            pEm->Pos_x += 758;
          } else {
            pEm->Pos_x -= 758;
          }
          pEm->Be_flg &= ~BE_NO_SCA;
          SET_MOTION(pEm, 2, 0, 0, 0);
          EW(pEm)->Wall_st = 3;
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        } else {
          Sv.vx = Sv.vz = 0;
          Sv.vy = (short)EW(pEm)->Dir;
          RotMatrix(&Sv, &Mat);
          ApplyMatrixSV(&Mat, (SVECTOR *)&pEm->Spd_x, &Sv);
          pEm->Pos_y -= Sv.vx;
          if (EW(pEm)->Side & 1) {
            pEm->Pos_x += Sv.vz;
          } else {
            pEm->Pos_z += Sv.vz;
          }
          if (EW(pEm)->Dir > ANG_180) {
            EW(pEm)->Dir = EW(pEm)->Dir + (EW(pEm)->Dir == ANG_270 ? 0 : EW(pEm)->Dir > ANG_270 ? -16 : 16);
          } else {
            EW(pEm)->Dir = EW(pEm)->Dir + (EW(pEm)->Dir == ANG_90 ? 0 : EW(pEm)->Dir > ANG_90 ? -16 : 16);
          }
          if (EW(pEm)->Side & 1) {
            if (EW(pEm)->Side & 2) {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
            } else {
              pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
            }
          } else {
            pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
          }
        }
        Em23_ofs_set(pEm);
      } while (--i);
      break;
    case 11:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 12;
      EW(pEm)->Wall_st = 4;
    case 12: {
      SVECTOR Sv;
      MATRIX Mat;

      Spd_get(pEm, Kan, Seq, 0);
      do {
        if (pEm->Routine_2 == 12) {
          pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
        }
      } while (--i);
      if (pEm->Routine_2 == 13) {
        Em23_ceil_dir_set(pEm);
        pEm->Pos_y = EW(pEm)->Ceiling;
        pEm->Pos_x = ((KAGE_WORK *)pEm->pKage_work)->Pos_x;
        pEm->Pos_z = ((KAGE_WORK *)pEm->pKage_work)->Pos_z;
        pEm->Ofs_x = pEm->Ofs_z = 0;
        SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
      } else {
        Sv.vx = Sv.vz = 0;
        Sv.vy = (short)EW(pEm)->Dir;
        RotMatrix(&Sv, &Mat);
        ApplyMatrixSV(&Mat, (SVECTOR *)&pEm->Spd_x, &Sv);
        pEm->Pos_y -= Sv.vx;
        if (EW(pEm)->Side & 1) {
          pEm->Pos_x += Sv.vz;
        } else {
          pEm->Pos_z += Sv.vz;
        }
        if (EW(pEm)->Dir > ANG_180) {
          EW(pEm)->Dir = EW(pEm)->Dir + (EW(pEm)->Dir == ANG_360 ? 0 : 16);
        } else {
          EW(pEm)->Dir = EW(pEm)->Dir - (EW(pEm)->Dir == 0 ? 0 : 16);
        }
        if (EW(pEm)->Side & 1) {
          if (EW(pEm)->Side & 2) {
            pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
          } else {
            pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
          }
        } else {
          pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
        }
      }
      if (pEm->Move_cnt > 9 && pEm->Move_cnt < 21) {
        pEm->Pos_y += (EW(pEm)->Ceiling - pEm->Pos_y) / 10;
      }
      break;
    }
    case 13:
      break;
  }
}

void Em23_ceil_dir_set(ENEMY_WORK *pEm) {
  long Side;

  Side = EW(pEm)->Side;
  pEm->Cdir_z = ANG_180;
  pEm->Cdir_x = 0;
  switch (Side) {
    case 0:
      pEm->Cdir_y = ANG_180;
      break;
    case 1:
      pEm->Cdir_y = ANG_270;
      break;
    case 2:
      pEm->Cdir_y = 0;
      break;
    case 3:
      pEm->Cdir_y = ANG_90;
      break;
  }
  EW(pEm)->Dir = 0;
  EW(pEm)->Cdir_keep_x = pEm->Cdir_x;
  EW(pEm)->Cdir_keep_y = pEm->Cdir_y;
  EW(pEm)->Cdir_keep_z = pEm->Cdir_z;
  EW(pEm)->Wall_st = 4;
  pEm->Timer0 = 0;
}

void Em23_br04(ENEMY_WORK *pEm) {
  SCA_DATA *pA;
  long Ret;
  long Ck;

  if (EW(pEm)->Mode & 8) {
    Em23_wake_ck(pEm);
  }
  if (pEm->Routine_2 == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0x11, 0, 0);
  } else {
    if (pEm->Timer0 < 20) {
      pEm->Timer0++;
    }
    if (pEm->Routine_2 < 3) {
      if (Em23_wall_ck(pEm, 1600) && pEm->Timer0 > 10) {
        pA = (SCA_DATA *)EW(pEm)->pSca_hit_data;
        Ck = Sca_get_dir((VECTOR *)&pEm->Pos_x, (SCA_DATA *)pA);
        EW(pEm)->Side = Ck;
        if (Ck & 1) {
          if (pA->X + 800 < pEm->Pos_x && pA->X2 - 800 > pEm->Pos_x && (pA->Type & (SCAT_SIDE_X | SCAT_SIDE_X2))) {
            EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
            Ret = 1;
          } else {
            Ret = 0;
          }
        } else if (pA->Z + 800 < pEm->Pos_z && pA->Z2 - 800 > pEm->Pos_z && (pA->Type & (SCAT_SIDE_Z2 | SCAT_SIDE_Z))) {
          EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
          Ret = 1;
        } else {
          Ret = 0;
        }
        if (Ret) {
          pEm->Timer0 = 0;
          SET_ROUTINE_2_3(pEm, 3, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
        }
      }
      if ((pEm->At_em_flg & 0x3fff) && (Rnd() & 3) == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
      }
      if (Em23_ceil_stop_ck(pEm, 1600)) {
        SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
      }
      if ((long)pEm->L_pl < 3500 && pEm->Timer0 > 10) {
        SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
      }
    }
    if (pEm->At_w < 800 && pEm->Routine_2 < 3) {
      pEm->Ofs_x = pEm->Ofs_z = 0;
      pEm->Ofs_y = -1910;
      pEm->At_w += 100;
      pEm->At_d = pEm->At_w;
    }
  }
}

void Em23_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Spd;

  switch (pEm->Routine_2) {
    case 0:
      break;
    case 1:
      pEm->Routine_2 = 2;
      pEm->Pos_y -= 1358;
      EW(pEm)->No_turn = 4;
      pEm->Timer0 = 0;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0);
      pEm->Spd_x = -pEm->Spd_x;
      pEm->Spd_z = -pEm->Spd_z;
      Spd = pEm->Spd_x;
      pEm->Spd_x *= 14;
      pEm->Spd_x /= 5;
      pEm->Spd_z *= 14;
      pEm->Spd_z /= 5;
      Add_speedXZ(pEm, 0);
      if (Spd > 60) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -Spd + 60);
      }
      break;
    case 3:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 4;
      pEm->At_w = pEm->At_d = 400;
      Em23_wall_pos_set(pEm);
    case 4:
      pEm->Dest_x = EW(pEm)->Wall_x;
      pEm->Dest_z = EW(pEm)->Wall_z;
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 45) {
        Em23_wall_dir_set(pEm);
        Em23_wall_land(pEm);
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        Em23_ofs_set(pEm);
        SET_ROUTINE(pEm, RT_MOVE, 3, 2, 0);
      } else if (pEm->Move_cnt > 9 && pEm->Move_cnt < 21) {
        pEm->Pos_x += (EW(pEm)->Wall_x - pEm->Pos_x) / 10;
        pEm->Pos_z += (EW(pEm)->Wall_z - pEm->Pos_z) / 10;
      }
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = pEm->Spd_z = pEm->Spd_y = 0;
      }
      pEm->Spd_x = -pEm->Spd_x;
      pEm->Spd_z = -pEm->Spd_z;
      Add_speedXZ(pEm, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -32);
      break;
  }
}

void Em23_br05(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long X;
  long Z;
  long Dy;
  long Old;

  Old = EW(pEm)->Ground;
  EW(pEm)->Ground = Sca_get_ground((VECTOR *)&EW(pEm)->At_pos_x, 0, -1, 8);
  if (EW(pEm)->Ground < EW(pEm)->At_pos_y) {
    EW(pEm)->Ground = Old;
  }
  if (EW(pEm)->Atk_timer) {
    EW(pEm)->Atk_timer--;
  }
  Dy = __abs(pEm->Pos_y - pPl->Pos_y);
  X = pEm->Dest_x = PL->Pos_x;
  Z = pEm->Dest_z = PL->Pos_z;
  EW(pEm)->Dir &= 0xfff;
  if (EW(pEm)->Side & 1) {
    if (pEm->Pos_x < X) {
      if (((EW(pEm)->Dir + ANG_90) & 0xfff) < ANG_180) {
        EW(pEm)->Dir -= 32;
      } else {
        EW(pEm)->Dir += 32;
      }
      if (__abs(EW(pEm)->Dir - ANG_270) < 48) {
        EW(pEm)->Dir = ANG_270;
      }
    } else {
      if (EW(pEm)->Dir < ANG_90) {
        EW(pEm)->Dir += 32;
      } else {
        EW(pEm)->Dir -= 32;
      }
      if (__abs(EW(pEm)->Dir - ANG_90) < 48) {
        EW(pEm)->Dir = ANG_90;
      }
    }
    if (!(EW(pEm)->Mode & 8) && (long)pEm->L_pl < 2000 && Dy < 3000 && pPl->Routine_0 == RT_MOVE &&
        EW(pEm)->Atk_timer == 0) {
      SET_ROUTINE(pEm, RT_MOVE, 0xd, 0, 0);
    }
    if (((EW(pEm)->Dir + ANG_135) & 0xfff) < ANG_90 && pEm->Pos_x > X) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (((EW(pEm)->Dir - ANG_45) & 0xfff) < ANG_90 && pEm->Pos_x < X) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (!Em23_climb_on_ck(pEm, 1500, 1500, 0)) {
      if (!Em23_climb_on_ck(pEm, 1500, 1500, 1200) && !Em23_corner_ck(pEm, 1500, 1500)) {
        if (EW(pEm)->Dir < 3300 && EW(pEm)->Dir > 2800) {
          SET_ROUTINE(pEm, RT_MOVE, 3, 7, 0);
          pEm->Timer0 = 0;
          return;
        } else {
          EW(pEm)->Dir_to = ANG_180;
          EW(pEm)->Wall_st = 2;
          SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
          return;
        }
      }
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
  } else {
    if (pEm->Pos_z < Z) {
      if (((EW(pEm)->Dir + ANG_90) & 0xfff) < ANG_180) {
        EW(pEm)->Dir -= 32;
      } else {
        EW(pEm)->Dir += 32;
      }
      if (__abs(EW(pEm)->Dir - ANG_270) < 48) {
        EW(pEm)->Dir = ANG_270;
      }
    } else {
      if (EW(pEm)->Dir < ANG_90) {
        EW(pEm)->Dir += 32;
      } else {
        EW(pEm)->Dir -= 32;
      }
      if (__abs(EW(pEm)->Dir - ANG_90) < 48) {
        EW(pEm)->Dir = ANG_90;
      }
    }
    if (!(EW(pEm)->Mode & 8) && (long)pEm->L_pl < 2000 && Dy < 3000 && pPl->Routine_0 == RT_MOVE &&
        EW(pEm)->Atk_timer == 0) {
      SET_ROUTINE(pEm, RT_MOVE, 0xd, 0, 0);
    }
    if (((EW(pEm)->Dir + ANG_135) & 0xfff) < ANG_90 && pEm->Pos_z > Z) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (((EW(pEm)->Dir - ANG_45) & 0xfff) < ANG_90 && pEm->Pos_z < Z) {
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
    if (!Em23_climb_on_ck(pEm, 1500, 1500, 0)) {
      if (!Em23_climb_on_ck(pEm, 1500, 1500, 1200) && !Em23_corner_ck(pEm, 1500, 1500)) {
        if (EW(pEm)->Dir < ANG_315 && EW(pEm)->Dir > ANG_225) {
          SET_ROUTINE(pEm, RT_MOVE, 3, 7, 0);
          pEm->Timer0 = 0;
          return;
        } else {
          EW(pEm)->Dir_to = ANG_180;
          EW(pEm)->Wall_st = 2;
          SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
          return;
        }
      }
      EW(pEm)->Dir_to = ANG_180;
      EW(pEm)->Wall_st = 2;
      SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    }
  }
  if (pEm->Pos_y - 1600 < EW(pEm)->Wall_top) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
  }
  if (pEm->Pos_y - 1600 < EW(pEm)->Ceiling) {
    pEm->Timer0 = 0;
    EW(pEm)->Wall_st = 1;
    SET_ROUTINE(pEm, RT_MOVE, 3, 0xb, 0);
  }
  if (pEm->Pos_y < EW(pEm)->Ground - 1100 && ++pEm->Timer0 > 10 && pEm->Routine_2 != 0) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
  }
  if (Em23_climb_stop_ck(pEm, 1600)) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    pEm->Timer0 = 0;
  }
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
}

void Em23_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv;

  Spd_get(pEm, Kan, Seq, 0);
  Joint_move(pEm, Kan, Seq, 0);
  Sv.vx = Sv.vz = 0;
  Sv.vy = (short)EW(pEm)->Dir;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_y -= Sv.vx;
  if (EW(pEm)->Side & 1) {
    pEm->Pos_x += Sv.vz;
  } else {
    pEm->Pos_z += Sv.vz;
  }
  Em23_ofs_set(pEm);
}

void Em23_br06(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if (pEm->At_w < 800) {
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
}

void Em23_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long Ck;
  long Ret;
  SCA_DATA *pA;
  long Side;
  long Ret2;
  SCA_DATA *pA2;
  long Side2;
  long Hit;
  VECTOR Pos;

  Hit = Hit;
  Ret = Ret;
  pPl = PL;
  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600) == 0) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          if (!(EW(pEm)->Mode & 1)) {
            if (Rnd() & 1) {
              EW(pEm)->Wait = 250;
            } else {
              EW(pEm)->Wait = 25;
            }
          } else if (!Rnd() & 3) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
          break;
        }
        if ((pEm->Status_flg & ACT_SEE_PL) && Ck) {
          SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 6, 1, 0);
        }
        if (!Rnd() & 3) {
          SET_ROUTINE(pEm, RT_MOVE, 0xf, 0, 0);
        }
        Ret = Em23_wall_leap_ck(pEm, 3000, ANG_45, -0x200);
        if (Ret) {
          pA = (SCA_DATA *)EW(pEm)->pSca_hit_data;
          Side = Sca_get_dir((VECTOR *)&pEm->Pos_x, (SCA_DATA *)pA);
          EW(pEm)->Side = Side;
          if (Side & 1) {
            if (pA->X + 800 < pEm->Pos_x && pA->X2 - 800 > pEm->Pos_x && (pA->Type & (SCAT_SIDE_X | SCAT_SIDE_X2))) {
              EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
              Ret2 = 1;
            } else {
              Ret2 = 0;
            }
          } else if (pA->Z + 800 < pEm->Pos_z && pA->Z2 - 800 > pEm->Pos_z &&
                     (pA->Type & (SCAT_SIDE_Z2 | SCAT_SIDE_Z))) {
            EW(pEm)->pArea = (SCA_DATA *)EW(pEm)->pSca_hit_data;
            Ret2 = 1;
          } else {
            Ret2 = 0;
          }
          if (Ret2) {
            pA2 = EW(pEm)->pArea;
            EW(pEm)->Wall_top = EW(pEm)->pArea->Floor >> 16;
            Side2 = EW(pEm)->Side;
            if (EW(pEm)->Side & 1) {
              if (EW(pEm)->Side & 2) {
                EW(pEm)->Wall_z = pA2->Z2 + 10;
                EW(pEm)->Wall_x = pEm->Pos_x;
              } else {
                EW(pEm)->Wall_z = pA2->Z - 10;
                EW(pEm)->Wall_x = pEm->Pos_x;
              }
            } else if (EW(pEm)->Side & 2) {
              EW(pEm)->Wall_z = pEm->Pos_z;
              EW(pEm)->Wall_x = pA2->X - 10;
            } else {
              EW(pEm)->Wall_z = pEm->Pos_z;
              EW(pEm)->Wall_x = pA2->X2 + 10;
            }
            EW(pEm)->Goal_x = EW(pEm)->Wall_x;
            EW(pEm)->Goal_z = EW(pEm)->Wall_z;
            Pos.vx = EW(pEm)->Wall_x;
            Pos.vz = EW(pEm)->Wall_z;
            Pos.vy = pEm->Pos_y;
            Hit = Oma_obj_ck_all(&Pos, pEm);
            if ((pEm->Status_flg & ACT_COATED) == 0 && Hit == 0) {
              SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
            }
          }
        }
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 6, 1, 0);
        }
      }
      break;
  }
  if (pEm->Spd_x > 60) {
    pEm->Spd_x -= 60;
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, pEm->Spd_x);
    Add_speedXZ(pEm, 0);
  } else if (pEm->Spd_x > 30) {
    pEm->Spd_x -= 20;
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, pEm->Spd_x);
    Add_speedXZ(pEm, 0);
  }
}

void Em23_br07(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Ck0;
  long Ck1;

  Ck0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Ck1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 400);
  if (pEm->Move_cnt < 30) {
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
  }
  if (Ck1 || (long)pEm->L_pl > 2500) {
    if (Ck1) {
      SET_ROUTINE(pEm, RT_MOVE, 0x13, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
    }
  }
}

void Em23_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  long Dm;
  PL_HIT Hit;
  SVECTOR Sv;
  long Ret;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xB, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = pEm->Timer3 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
        Sv.vx = 1500;
        Sv.vy = 0;
        Sv.vz = 1200;
        Sv.pad = 1200;
        Hit.pPos = pEm->pSin_parts_ptr->Workm.t;
        Hit.pSize = &Sv.vx;
        Hit.Dir = pEm->Cdir_y;
        Hit.Flg = 0x80;
        Ret = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      }
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Sv.pad = 600;
      if (((Get_le16(pEm->pNow_seq) >> 11) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[10].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer2 == 0) {
        pEm->Timer2++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        if (!(pPl->Damage_cnt & DAMAGE_LOCK)) {
          pPl->Routine_0 = RT_DAMAGE;
          pPl->Routine_1 = Cdir_ck(pEm, pPl);
          pPl->Routine_2 = 0;
          Dm = Pl_life_down(10, 0);
          if (Dm & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        Snd_se_enem(4, pEm);
      }
      if (((Get_le16(pEm->pNow_seq) >> 10) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[13].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer3 == 0) {
        pEm->Timer3++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        if (!(pPl->Damage_cnt & DAMAGE_LOCK)) {
          pPl->Routine_0 = RT_DAMAGE;
          pPl->Routine_1 = Cdir_ck(pEm, pPl);
          pPl->Routine_2 = 0;
          Dm = Pl_life_down(15, 0);
          if (Dm & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        Snd_se_enem(4, pEm);
      }
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      if (pEm->Timer2 && ++pEm->Timer2 < 10) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
      }
      if (pEm->Timer3 && ++pEm->Timer3 < 10) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[13].Workm, &Sv, 0);
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        if ((long)pEm->L_pl < 1800) {
          SET_ROUTINE(pEm, RT_MOVE, 0xf, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em23_br08(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Ck;

  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 500);
  if (!Ck && (pEm->At_em_flg & 0x8000) && pPl->Routine_0 == RT_MOVE &&
      !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS) &&
      pPl->Damage_cnt == 0) {
    if (pEm->Id == EM_DD2) {
      if (pEm->Routine_2 == 5 && pPl->Routine_0 == RT_MOVE) {
        pPl->Damage_cnt |= DAMAGE_LOCK;
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
        EW(pEm)->Stand_flg = 1;
        pEm->At_h = 3000;
      } else {
        EW(pEm)->Stand_flg = 0;
        pEm->At_h = 1800;
      }
    } else if (pEm->Move_cnt >= 15 && pEm->Move_cnt <= 26 && pPl->Routine_0 == RT_MOVE) {
      pPl->Damage_cnt |= DAMAGE_LOCK;
      SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      EW(pEm)->Stand_flg = 1;
      pEm->At_h = 3000;
    } else {
      EW(pEm)->Stand_flg = 0;
      pEm->At_h = 1800;
    }
  }
}

void Em23_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  PL_HIT Hit;
  short Size[4];
  long Ret;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xC, 0, 7, 0);
      Snd_se_enem(0xd, pEm);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->At_h = 1800;
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      pEm->Spd_x = pEm->Spd_x * 5;
      pEm->Spd_x = pEm->Spd_x >> 2;
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_MOTION(pEm, 0x21, 0, 7, 0);
      Snd_se_enem(0xd, pEm);
      pEm->Timer0 = Rnd() & 7;
      pEm->Routine_2++;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      SET_MOTION(pEm, 0x22, 0, 7, 0);
      EW(pEm)->Stand_flg = 1;
      pEm->Routine_2++;
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 177;
        pEm->Spd_z = 6;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        if (pEm->Timer0 == 0) {
          pEm->Routine_2++;
        } else {
          pEm->Timer0--;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      SET_MOTION(pEm, 0x23, 0, 7, 0);
      EW(pEm)->Stand_flg = 0;
      pEm->At_h = 1800;
      pEm->Routine_2++;
    case 7:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 175;
        pEm->Spd_z = -6;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
  if (*(short *)&pPl->Routine_0 != Swap16(7 << 8 | RT_MOVE)) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 10);
  }
  Size[0] = 1400;
  Size[1] = 200;
  Size[2] = 1200;
  Size[3] = 1200;
  Hit.pPos = pEm->pSin_parts_ptr[14].Workm.t;
  Hit.pSize = Size;
  Hit.Dir = pEm->Cdir_y;
  Hit.Flg = 0x81;
  Ret = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
}

void Em23_br09(ENEMY_WORK *pEm) {
}

void Em23_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Ox;
  long Oz;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xE, 0, 3, 0);
      pEm->Routine_2++;
      pEm->At_h = 4000;
      SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | ROUTINE(RT_EM_DAMAGE, 0, 0, 0));
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pEm->Be_flg |= (BE_GRAB | BE_NO_PUSH);
      pPl->Be_flg |= (BE_GRAB | BE_NO_PUSH);
      Snd_se_enem(5, pEm);
    case 1:
      Sway_set(pEm, 300, 60, pEm->Slope);
      Ox = pEm->Pos_x;
      Oz = pEm->Pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
      }
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Ox)) >> 2;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Oz)) >> 2;
      break;
    case 2:
      SET_MOTION(pEm, 0xF, 0, 7, 0);
      Set_base_pos(pPl, Kan, Seq, 0);
      pEm->Routine_2++;
    case 3:
      Sway_set(pEm, 300, 60, pEm->Slope);
      Ox = pEm->Pos_x;
      Oz = pEm->Pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
        if (Pl_life_down(30, 0) & 2) {
          SET_ROUTINE(pEm, RT_MOVE, 0xa, 0, 0);
        }
      }
      if (pEm->Move_cnt == 22 || pEm->Move_cnt == 30 || pEm->Move_cnt == 60) {
        Sv.vx = 100;
        Sv.vy = Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
        Sv.vx = 0;
        Sv.vy = Sv.vz = 0;
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
      }
      if (Gacha_ch()) {
        Em23_seq_sound(pEm);
        if (Joint_move(pEm, Kan, Seq, 0x100)) {
          pEm->Routine_2++;
          if (Pl_life_down(30, 0) & 2) {
            SET_ROUTINE(pEm, RT_MOVE, 0xa, 0, 0);
          }
        }
        if (pEm->Move_cnt == 22 || pEm->Move_cnt == 30 || pEm->Move_cnt == 60) {
          Sv.vx = 100;
          Sv.vy = Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
          Sv.vx = 0;
          Sv.vy = Sv.vz = 0;
          Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
        }
      }
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Ox)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Oz)) >> 3;
      break;
    case 4:
      SET_MOTION(pEm, 0x10, 0, 7, 0);
      pEm->Routine_2++;
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 33;
        pEm->Spd_z = -7;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        EW(pEm)->Stand_flg = 0;
        pEm->At_h = 1800;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em23_br0a(ENEMY_WORK *pEm) {
}

void Em23_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  Sway_set(pEm, 300, 60, pEm->Slope);
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x11, 0, 7, 0);
      pEm->Routine_2++;
      SET_ROUTINE(pPl, RT_EM_DIE, 0, 0, 0);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pEm->Be_flg |= (BE_GRAB | BE_NO_PUSH);
      pPl->Be_flg |= (BE_GRAB | BE_NO_PUSH);
    case 1:
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
      }
  }
}

void Em23_br0b(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Ck;

  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck &= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  if (pEm->Routine_2 == 1 && (!Ck || (pEm->Sca_info & SCAF_UNDO)) && !(pEm->Type & TYPE_SCE)) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (pEm->Routine_2 == 6 && pEm->Timer2 == 2 && (long)pEm->L_pl < 1600 && pPl->Routine_0 == RT_MOVE &&
      !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) && pPl->Damage_cnt == 0) {
    pPl->Damage_cnt |= DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, 0xc, 0, 0);
  }
}

void Em23_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  VECTOR Pos;
  VECTOR Pos2;
  PL_HIT Hit;
  short Size[4];
  long Ret;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 7, 0);
      EW(pEm)->Jump_spd = -800;
      pEm->Routine_2++;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2++;
      } else {
        pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Snd_se_enem(0, pEm);
      if (!(pEm->Type & TYPE_SCE)) {
        Em23_leap_goal_set(pEm);
      }
      SET_MOTION(pEm, 8, 0, 7, 0);
      pEm->Routine_2++;
    case 3:
      Goto00(pEm, EW(pEm)->Goal_x, EW(pEm)->Goal_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      SET_MOTION(pEm, 9, 0, 0xF, 0);
      EW(pEm)->Jump_flg = 1;
      pEm->Timer0 = pEm->Timer1 = pEm->Timer2 = 0;
      pEm->Routine_2++;
    case 5:
      if (EW(pEm)->Mode & 1) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 60);
      } else {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 120);
      }
      Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Move_cnt == 10 && pEm->Timer2 != 2) {
        if ((pEm->At_em_flg & 0x8000) && pPl->Routine_0 == RT_MOVE &&
            !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS) &&
            !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 300)) {
          pEm->Timer2 = 2;
        } else {
          pEm->Timer2 = 1;
        }
      }
      if (pEm->Timer2 == 2) {
        pEm->Timer0 = pEm->Timer1 > 31;
      }
      if (pEm->Timer2 == 1) {
        pEm->Timer0 = pEm->Timer1 > 9;
        if (pEm->Move_cnt > 9) {
          pEm->Move_cnt = 9;
        }
      }
      pEm->Timer1++;
      Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Move_cnt == 10 && pEm->Timer2 != 2) {
        if ((pEm->At_em_flg & 0x8000) && pPl->Routine_0 == RT_MOVE &&
            !((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS) &&
            !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 300)) {
          pEm->Timer2 = 2;
        } else {
          pEm->Timer2 = 1;
        }
      }
      if (pEm->Timer2 == 2) {
        pEm->Timer0 = pEm->Timer1 > 31;
      }
      if (pEm->Timer2 == 1) {
        pEm->Timer0 = pEm->Timer1 > 9;
        if (pEm->Move_cnt > 9) {
          pEm->Move_cnt = 9;
        }
      }
      pEm->Timer1++;
      pEm->Pos_y += EW(pEm)->Jump_spd;
      if (pEm->Pos_y >= pEm->Ground) {
        pEm->Pos_x += EW(pEm)->Step_x >> 2;
        pEm->Pos_z += EW(pEm)->Step_z >> 2;
        EW(pEm)->Jump_spd = 0;
        pEm->Pos_y = pEm->Ground;
        if (pEm->Timer0) {
          pEm->Routine_2++;
        }
      } else {
        pEm->Pos_x += EW(pEm)->Step_x;
        pEm->Pos_z += EW(pEm)->Step_z;
        EW(pEm)->Jump_spd += 120;
        if (EW(pEm)->Jump_spd > 800) {
          EW(pEm)->Jump_spd = 800;
        }
      }
      break;
    case 6:
      SET_MOTION(pEm, 0xA, 0, 7, 0);
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Water != 0 && G.Stage_no == 4 && G.Room_no == 7) {
        Pos.vx = pEm->Pos_x;
        Pos.vy = pEm->Pos_y;
        Pos.vz = pEm->Pos_z;
        Snd_se_stad(0x10209, (struct SND_POS *)&Pos, 0, 0);
      } else {
        Snd_se_enem(1, pEm);
      }
      EW(pEm)->Jump_flg = 0;
      pEm->Routine_2++;
      pEm->Type = 0;
    case 7:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        if (EW(pEm)->Mode & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
  if (pEm->Routine_2 == 5) {
    Pos2.vx = EW(pEm)->Goal_x;
    Pos2.vz = EW(pEm)->Goal_z;
    Pos2.vy = pEm->Ground;
    Hit.pPos = &Pos2.vx;
    Size[0] = 0;
    Size[1] = 0;
    Size[2] = 800;
    Size[3] = 800;
    Hit.pSize = Size;
    Hit.Dir = pEm->Cdir_y;
    Hit.Flg = 0x81;
    Ret = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
    if (pEm->Move_cnt < 10 && !(pEm->Type & TYPE_SCE)) {
      Size[0] = pPl->Spd_x;
      Size[2] = pPl->Spd_z;
      Rot_vector(pPl->Cdir_y, (SVECTOR *)Size, (SVECTOR *)Size);
      EW(pEm)->Goal_x += Size[0];
      EW(pEm)->Goal_z += Size[2];
      EW(pEm)->Step_x = (EW(pEm)->Goal_x - pEm->Pos_x) / (12 - pEm->Move_cnt);
      EW(pEm)->Step_z = (EW(pEm)->Goal_z - pEm->Pos_z) / (12 - pEm->Move_cnt);
      if (__abs(EW(pEm)->Step_x) < 4) {
        EW(pEm)->Step_x <<= 2;
      }
      if (__abs(EW(pEm)->Step_z) < 4) {
        EW(pEm)->Step_z <<= 2;
      }
    }
  }
}

void Em23_br0c(ENEMY_WORK *pEm) {
}

void Em23_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  ENEMY_WORK *pTarg = pEm->pEnemy_ptr;

  switch (pEm->Routine_2) {
    case 0:
      EW(pEm)->Jump_flg = 0;
      SET_MOTION(pEm, 0x16, 0, 7, 0);
      Sway_set(pEm, 300, 60, pEm->Slope);
      pEm->At_h = 4000;
      pEm->Routine_2++;
      SET_ROUTINE_W(pPl, Cdir_ck(pEm, pPl) << 24 | ROUTINE(RT_EM_DAMAGE, 1, 0, 0));
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pEm->Be_flg |= BE_GRAB;
      pPl->Be_flg |= BE_GRAB;
      SET_ROUTINE(pEm, RT_MOVE, 9, 1, 0);
      Snd_se_enem(5, pEm);
  }
}

void Em23_leap_goal_set(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Lpl = pEm->L_pl;
  long Dir;
  SVECTOR Sv = {0, 0, 0, 0};

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  Sv.vx = 2000;
  Sv.vz = Sv.vy;
  Rot_vector(Dir, &Sv, &Sv);
  if (Lpl > 4000) {
    if (Rnd() & 3) {
      EW(pEm)->Goal_x = pPl->Pos_x + Sv.vx;
      EW(pEm)->Goal_z = pPl->Pos_z + Sv.vz;
    } else {
      EW(pEm)->Goal_x = pPl->Pos_x - Sv.vx;
      EW(pEm)->Goal_z = pPl->Pos_z - Sv.vz;
    }
  } else if (EW(pEm)->Mode & 1) {
    EW(pEm)->Goal_x = pPl->Pos_x;
    EW(pEm)->Goal_z = pPl->Pos_z;
  } else {
    EW(pEm)->Goal_x = pPl->Pos_x + Sv.vx;
    EW(pEm)->Goal_z = pPl->Pos_z + Sv.vz;
  }
  EW(pEm)->Step_x = (EW(pEm)->Goal_x - pEm->Pos_x) / 12;
  EW(pEm)->Step_z = (EW(pEm)->Goal_z - pEm->Pos_z) / 12;
}

void Em23_br0d(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  long Old;

  Old = EW(pEm)->Ground;
  EW(pEm)->Ground = Sca_get_ground((VECTOR *)&EW(pEm)->At_pos_x, 0, -1, 8);
  if (EW(pEm)->Ground < EW(pEm)->At_pos_y) {
    EW(pEm)->Ground = Old;
  }
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
  if (pEm->Pos_y < EW(pEm)->Ground - 1100 && ++pEm->Timer0 > 10 && pEm->Routine_2 != 0) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
  }
  if (Em23_climb_stop_ck(pEm, 1600)) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
    pEm->Timer0 = 0;
  }
}

void Em23_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl = PL;
  long Dm;
  long Ret;
  PL_HIT Hit;
  SVECTOR Sv;
  SVECTOR Sv2;
  MATRIX M;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xB, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = pEm->Timer3 = 0;
    case 1:
      if ((Get_le16(pEm->pNow_seq) >> 9) & 1) {
        Sv.vx = 1500;
        Sv.vy = 0;
        Sv.vz = 1200;
        Sv.pad = 1200;
        Hit.pPos = pEm->pSin_parts_ptr->Workm.t;
        Hit.pSize = &Sv.vx;
        Hit.Dir = pEm->Cdir_y;
        Hit.Flg = (Rnd() & 1) + 0x81;
        Ret = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      }
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Sv.pad = 600;
      if (((Get_le16(pEm->pNow_seq) >> 11) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[10].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer2 == 0) {
        pEm->Timer2++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Dm = Pl_life_down(10, 0);
        if (Dm & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
      }
      if (((Get_le16(pEm->pNow_seq) >> 10) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[13].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer3 == 0) {
        pEm->Timer3++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        pPl->Routine_0 = RT_DAMAGE;
        pPl->Routine_1 = Cdir_ck(pEm, pPl);
        pPl->Routine_2 = 0;
        Dm = Pl_life_down(15, 0);
        if (Dm & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
      }
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      if (pEm->Timer2 && ++pEm->Timer2 < 10) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[10].Workm, &Sv, 0);
      }
      if (pEm->Timer3 && ++pEm->Timer3 < 10) {
        Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[13].Workm, &Sv, 0);
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        EW(pEm)->Atk_timer = (Rnd() + 30) & 0x3f;
        SET_MOTION_W(pEm, (EW(pEm)->Mode & 1) ? 1 : 2);
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 7);
      }
      Sv2.vx = Sv2.vz = 0;
      Sv2.vy = (short)EW(pEm)->Dir;
      RotMatrix(&Sv2, &M);
      ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv2);
      pEm->Pos_y -= Sv2.vx;
      if (EW(pEm)->Side & 1) {
        pEm->Pos_x += Sv2.vz;
      } else {
        pEm->Pos_z += Sv2.vz;
      }
  }
  if (EW(pEm)->Ceiling > EW(pEm)->Wall_top) {
    if (pEm->Pos_y - 1600 < EW(pEm)->Ceiling) {
      pEm->Timer0 = 0;
      SET_ROUTINE(pEm, RT_MOVE, 3, 0xb, 0);
    }
  } else if (pEm->Pos_y - 1600 < EW(pEm)->Wall_top && EW(pEm)->Wall_st == 1) {
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 0xe, 0, 0);
  }
  Em23_ofs_set(pEm);
}

void Em23_br0e(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  EW(pEm)->Dir &= 0xfff;
  if (__abs(EW(pEm)->Dir - ANG_180) < 64) {
    EW(pEm)->Dir = ANG_180;
    EW(pEm)->Dir_to = ANG_180;
    EW(pEm)->Wall_st = 2;
    SET_ROUTINE(pEm, RT_MOVE, 3, 3, 0);
    pEm->Be_flg &= ~BE_NO_SCA;
  }
}

void Em23_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EW(pEm)->Mode & 8) {
    Em23_turn_down_idle(pEm, Kan, Seq);
  } else {
    Em23_turn_down_alert(pEm, Kan, Seq);
  }
  Em23_ofs_set(pEm);
}

void Em23_turn_down_idle(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
  }
  if (pEm->Spd_x > 10 && EW(pEm)->Dir != ANG_180) {
    if (EW(pEm)->Dir < ANG_180) {
      EW(pEm)->Dir += pEm->Spd_x - 10;
    } else {
      EW(pEm)->Dir -= pEm->Spd_x - 10;
    }
  }
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
}

void Em23_turn_down_alert(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x100);
  }
  if (pEm->Spd_x > 60 && EW(pEm)->Dir != ANG_180) {
    if (EW(pEm)->Dir < ANG_180) {
      EW(pEm)->Dir += pEm->Spd_x - 60;
    } else {
      EW(pEm)->Dir -= pEm->Spd_x - 60;
    }
  }
  if (EW(pEm)->Side & 1) {
    if (EW(pEm)->Side & 2) {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y + EW(pEm)->Dir;
    } else {
      pEm->Cdir_y = EW(pEm)->Cdir_keep_y - EW(pEm)->Dir;
    }
  } else {
    pEm->Cdir_x = EW(pEm)->Cdir_keep_x + EW(pEm)->Dir;
  }
}

void Em23_br0f(ENEMY_WORK *pEm) {
}

void Em23_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 1);
      if (Joint_move(pEm, Kan, Seq, 0x10100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
  Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
}

void Em23_br10(ENEMY_WORK *pEm) {
}

void Em23_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl;
  long Ret;
  SVECTOR Sv;
  VECTOR Pos;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xB, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = ANG_180;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EW(pEm)->Jump_spd = 2;
    case 1:
      pEm->Pos_y += EW(pEm)->Jump_spd;
      if (pEm->Move_cnt & 1) {
        EW(pEm)->Jump_spd += EW(pEm)->Jump_spd;
        if (EW(pEm)->Jump_spd > 800) {
          EW(pEm)->Jump_spd = 800;
        }
      }
      if (EW(pEm)->Jump_spd > 128 && pEm->Timer0) {
        pEm->Cdir_z += 0x100;
        pEm->Timer0 -= 0x100;
        pEm->Ofs_y += 250;
      }
      if (pEm->Timer1 == 0) {
        pEm->Timer1 = Joint_move(pEm, Kan, Seq, 0x100);
      }
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Sv.pad = 600;
      if (((Get_le16(pEm->pNow_seq) >> 11) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[10].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer2 == 0) {
        pEm->Timer2++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        if (!(pPl->Damage_cnt & DAMAGE_LOCK)) {
          pPl->Routine_0 = RT_DAMAGE;
          pPl->Routine_1 = Cdir_ck(pEm, pPl);
          pPl->Routine_2 = 0;
          Ret = Pl_life_down(10, 0);
          if (Ret & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        Snd_se_enem(4, pEm);
      }
      if (((Get_le16(pEm->pNow_seq) >> 10) & 1) && Em_at_point_ck(&pEm->pSin_parts_ptr[13].Workm, &Sv, pPl) &&
          pPl->Damage_cnt == 0 && pEm->Timer3 == 0) {
        pEm->Timer3++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        if (!(pPl->Damage_cnt & DAMAGE_LOCK)) {
          pPl->Routine_0 = RT_DAMAGE;
          pPl->Routine_1 = Cdir_ck(pEm, pPl);
          pPl->Routine_2 = 0;
          Ret = Pl_life_down(15, 0);
          if (Ret & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        Snd_se_enem(4, pEm);
      }
      if (pEm->Pos_y > pEm->Ground) {
        EW(pEm)->Jump_spd = 0;
        EW(pEm)->Wall_st = 0;
        pEm->Pos_y = pEm->Ground;
        if (pEm->Water && G.Stage_no == 4 && G.Room_no == 7) {
          Pos.vx = pEm->Pos_x;
          Pos.vy = pEm->Pos_y;
          Pos.vz = pEm->Pos_z;
          Snd_se_stad(0x10209, (struct SND_POS *)&Pos, 0, 0);
        } else {
          Snd_se_enem(1, pEm);
        }
        SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
      }
      if (pEm->At_w < 800) {
        pEm->At_w += 100;
        pEm->At_d = pEm->At_w;
      }
  }
}

void Em23_br11(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if (EW(pEm)->Mode & 8) {
    Em23_wake_ck(pEm);
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->Ofs_y = -2000;
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
  if ((long)pEm->L_pl < 3500) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
}

void Em23_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        if (EW(pEm)->Mode & 8) {
          if (!Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 600)) {
            SET_ROUTINE(pEm, RT_MOVE, 4, 2, 0);
          }
        } else if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 600)) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 2, 0);
        }
      }
  }
  if (pEm->Spd_x > 60) {
    if (EW(pEm)->Mode & 8) {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -pEm->Spd_x + 60);
    } else {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, -pEm->Spd_x + 60);
    }
    pEm->Spd_x = -pEm->Spd_x;
    Add_speedXZ(pEm, 0);
  }
}

void Em23_br12(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
}

void Em23_mv12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  VECTOR Pos;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 7, 0);
      EW(pEm)->Jump_spd = -800;
      pEm->Routine_2++;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2++;
      } else {
        pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Snd_se_enem(0, pEm);
      SET_MOTION(pEm, 8, 0, 7, 0);
      pEm->Routine_2++;
    case 3:
      Goto00(pEm, EW(pEm)->Goal_x, EW(pEm)->Goal_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        EW(pEm)->Step_x = (EW(pEm)->Wall_x - pEm->Pos_x) / 9;
        EW(pEm)->Step_z = (EW(pEm)->Wall_z - pEm->Pos_z) / 9;
        if (EW(pEm)->Side != 2) {
          EW(pEm)->Cdir_keep_y = pEm->Cdir_y & 0xfff;
          if (EW(pEm)->Cdir_keep_y > ANG_180) {
            EW(pEm)->Cdir_keep_y = ANG_360 - EW(pEm)->Cdir_keep_y;
          } else {
            EW(pEm)->Cdir_keep_y = -EW(pEm)->Cdir_keep_y;
          }
        } else {
          EW(pEm)->Cdir_keep_y = pEm->Cdir_y & 0xfff;
          EW(pEm)->Cdir_keep_y = ANG_180 - EW(pEm)->Cdir_keep_y;
        }
        EW(pEm)->Cdir_keep_y /= 9;
        pEm->Routine_2++;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      SET_MOTION(pEm, 9, 0, 0xF, 0);
      pEm->Timer0 = pEm->Timer1 = pEm->Timer2 = 0;
      pEm->Routine_2++;
      EW(pEm)->Jump_flg = 1;
    case 5:
      Goto00(pEm, EW(pEm)->Goal_x, EW(pEm)->Goal_z, 16);
      Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer0 = pEm->Timer1 > 9;
      if (pEm->Move_cnt > 9) {
        pEm->Move_cnt = 9;
      }
      pEm->Timer1++;
      Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer0 = pEm->Timer1 > 9;
      if (pEm->Move_cnt > 9) {
        pEm->Move_cnt = 9;
      }
      pEm->Timer1++;
      pEm->Pos_y += EW(pEm)->Jump_spd;
      if (pEm->Timer0) {
        EW(pEm)->Jump_spd = 0;
        pEm->Routine_2++;
      }
      pEm->Pos_x += EW(pEm)->Step_x;
      pEm->Pos_z += EW(pEm)->Step_z;
      pEm->Cdir_y += EW(pEm)->Cdir_keep_y;
      if (pEm->At_w > 100) {
        pEm->At_w -= 100;
        pEm->At_d = pEm->At_w;
      }
      EW(pEm)->Jump_spd += 100;
      break;
    case 6:
      SET_MOTION(pEm, 0xA, 0, 7, 0);
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Water != 0 && G.Stage_no == 4 && G.Room_no == 7) {
        Pos.vx = pEm->Pos_x;
        Pos.vy = pEm->Pos_y;
        Pos.vz = pEm->Pos_z;
        Snd_se_stad(0x10209, (struct SND_POS *)&Pos, 0, 0);
      } else {
        Snd_se_enem(1, pEm);
      }
      EW(pEm)->Jump_flg = 0;
      EW(pEm)->Wall_st = 1;
      pEm->Routine_2++;
      pEm->Type = 0;
      pEm->Timer0 = 0;
    case 7:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        Em23_wall_dir_set(pEm);
        Em23_wall_land(pEm);
        pEm->Pos_x = pEm->Old_x = EW(pEm)->Wall_x;
        pEm->Pos_z = pEm->Old_z = EW(pEm)->Wall_z;
        SET_MOTION(pEm, 2, 0, 7, 0);
        SET_ROUTINE(pEm, RT_MOVE, 3, 3, 0);
        Em23_ofs_set(pEm);
        break;
      }
      if (pEm->Move_cnt < 8) {
        if (EW(pEm)->Side & 1) {
          pEm->Cdir_z = 0;
          if (EW(pEm)->Side & 2) {
            pEm->Cdir_y += 128;
            pEm->Cdir_x = ANG_270;
          } else {
            pEm->Cdir_y = ANG_270;
            pEm->Cdir_x += 128;
          }
        } else {
          pEm->Cdir_x = 0;
          pEm->Cdir_z -= 128;
          if (EW(pEm)->Side & 2) {
            pEm->Cdir_y = 0;
          } else {
            pEm->Cdir_y = ANG_180;
          }
        }
      } else {
        pEm->At_w = pEm->At_d = 400;
        pEm->Ofs_y = -900;
        Em23_ofs_set(pEm);
      }
      pEm->Pos_x += (EW(pEm)->Wall_x - pEm->Pos_x) / (21 - pEm->Move_cnt);
      pEm->Pos_z += (EW(pEm)->Wall_z - pEm->Pos_z) / (21 - pEm->Move_cnt);
      break;
  }
}

/* Not referenced by name. */
void (*Em23_dm[93])() = {Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm09, Em23_dm0a, Em23_dm00, Em23_dm09, Em23_dm0a, Em23_dm0a, Em23_dm0a, Em23_dm0a, Em23_dm00, Em23_dm0a, Em23_dm0a, Em23_dm00, Em23_dm0a, Em23_dm0a, Em23_dm00, Em23_dm0a, Em23_dm0a, Em23_dm00, Em23_dm09, Em23_dm09, Em23_dm09, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm09, Em23_dm0a, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm09, Em23_dm0a, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm0a, Em23_dm0a, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00, Em23_dm00};
void (*Em23_die[93])() = {Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die54, Em23_die54, Em23_die54, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00, Em23_die00};
void (*Pldamage_Em23_tbl[5])() = {Em23_pldm00, Em23_pldm01, Em23_pldm02, Em23_pldm02, 0};
ushort Em25_life[16] = {73, 99, 88, 88, 99, 88, 88, 106, 99, 88, 73, 106, 88, 73, 88, 73};
ushort Em25_life_easy[16] = {55, 88, 73, 73, 73, 55, 99, 88, 55, 99, 55, 88, 88, 73, 55, 73};

void Em23_br13(ENEMY_WORK *pEm) {
}

void Em23_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Em_at_point_ck(MATRIX *pM, SVECTOR *pSv, ENEMY_WORK *pPl);
  ENEMY_WORK *pPl;
  long Side;
  long Ret;
  SVECTOR Sv;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      Side = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z) - pEm->Cdir_y;
      Side = ((Side & 0x800) >> 11) ^ 1;
      SET_MOTION_W(pEm, Side + 0x7001c);
      pEm->Timer0 = Side ? 10 : 13;
      pEm->Timer1 = 0;
      pEm->Routine_2++;
    case 1:
      Sv.vx = 400;
      Sv.vy = Sv.vz = 0;
      Sv.pad = 600;
      if (((Get_le16(pEm->pNow_seq) >> 10) & 1) &&
          Em_at_point_ck(&pEm->pSin_parts_ptr[pEm->Timer0].Workm, &Sv, pPl) && pPl->Damage_cnt == 0 &&
          pEm->Timer1 == 0) {
        pEm->Timer1++;
        Rumble_pulse(7, 0);
        Rumble_set(3, 250, 4);
        if (!(pPl->Damage_cnt & DAMAGE_LOCK)) {
          pPl->Routine_0 = RT_DAMAGE;
          pPl->Routine_1 = Cdir_ck(pEm, pPl);
          pPl->Routine_2 = 0;
          Ret = Pl_life_down(10, 0);
          if (Ret & 2) {
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          }
        }
        Snd_se_enem(4, pEm);
      }
      if (pEm->Timer1) {
        if (pEm->Timer1 < 4) {
          pPl->Spd_x = (pEm->Timer1 - 1) * 100 - 400;
          Add_speedXZ(pPl, 0);
        }
        if (++pEm->Timer1 < 10) {
          Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pEm->pSin_parts_ptr[pEm->Timer0].Workm, &Sv, 0);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 0xf, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em23_br14(ENEMY_WORK *pEm) {
}

void Em23_mv14(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  PL_HIT Hit;
  short Size[4];
  long Ret;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x20, 0, 7, 0);
      pEm->Routine_2 = 1;
      Em23_spit_set(pEm, pEm->Cdir_y);
      Snd_se_enem(7, pEm);
    case 1:
      Size[0] = 3500;
      Size[1] = 0;
      Size[2] = 1800;
      Size[3] = 1200;
      Hit.pPos = pEm->pSin_parts_ptr->Workm.t;
      Hit.pSize = Size;
      Hit.Dir = pEm->Cdir_y;
      Hit.Flg = (Rnd() & 1) + 0x81;
      Ret = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &Hit, pPl);
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      EW(pEm)->Dm_timer = 0;
  }
}

void Em23_br15(ENEMY_WORK *pEm) {
}

void Em23_mv15(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1F, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 12) {
        Em23_egg_lay(pEm);
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      break;
  }
}

void Em23_spit_set(ENEMY_WORK *pEm, short Dir) {
  EM23_PARTS *pP = PARTS(pEm);
  MATRIX M;
  SVECTOR Sv2;
  SVECTOR Sv1;

  Sv2.vx = pEm->Cdir_x;
  Sv2.vy = pEm->Cdir_y;
  Sv2.vz = pEm->Cdir_z;
  RotMatrix(&Sv2, &M);
  Sv1.vx = 1000;
  Sv1.vy = 0;
  Sv1.vz = -100;
  ApplyMatrixSV(&M, &Sv1, &Sv2);
  Sv2.vx += pP->Workm.t[0];
  Sv2.vy += pP->Workm.t[1];
  Sv2.vz += pP->Workm.t[2];
  Esp_call(ESP_BIT(0, 0, 0, ESP_POISON), ESP_MAG_DIR(0x1000, Dir), (MATRIX *)&IDMATRIX, &Sv2, 0);
}

long Em23_grab_ok_ck(ENEMY_WORK *pEm, ushort Id0, ushort Id1) {
  ENEMY_WORK **ppE;
  ENEMY_WORK *pE;
  ENEMY_WORK *pPl;

  pPl = PL;
  for (ppE = &G.pEnemy[2]; ppE != G.pEnemy_end; ppE++) {
    pE = *ppE;
    if (pE != pEm && (pE->Be_flg & BE_ACTIVE) &&
        (*(ushort *)&pE->Routine_0 == Swap16(Id0) || *(ushort *)&pE->Routine_0 == Swap16(Id1))) {
      return 0;
    }
  }
  if (((pEm->Sca_info ^ pPl->Sca_info) & SCAF_STAIRS) == 0) {
    return 1;
  }
  return 0;
}

void Em23_wake_all(ENEMY_WORK *pEm) {
  ENEMY_WORK **ppE;
  ENEMY_WORK *pE;
  ENEMY_WORK *pNear;
  long Min;
  long Len;

  pNear = pEm;
  Min = 0x7fffffff;
  Len = 0;
  EW(pEm)->Mode = 0;
  for (ppE = &G.pEnemy[2]; ppE != G.pEnemy_end; ppE++) {
    pE = *ppE;
    if ((pE->Be_flg & BE_ACTIVE) && (pE->Id == EM_NEW_ENEMY || pE->Id == EM_DD2) && pE->Routine_0 != RT_DEAD) {
      if (Min > (long)pE->L_pl) {
        Min = pE->L_pl;
        pNear = pE;
      }
      EW(pE)->Mode &= 8;
      EW(pE)->Mode |= 1;
      EW(pE)->Wait = 0;
    }
  }
  if (pE->Routine_0 != RT_DEAD && pE->Routine_0 != RT_DIE && (EW(pNear)->Mode & 8) == 0) {
    Snd_se_enem(0xd, pNear);
  }
  for (ppE = &G.pEnemy[2]; ppE != G.pEnemy_end; ppE++) {
    pE = *ppE;
    if ((pE->Be_flg & BE_ACTIVE) && pE != pNear && (pE->Id == EM_NEW_ENEMY || pE->Id == EM_DD2) &&
        pE->Routine_0 != RT_DEAD) {
      if (Len == 0) {
        EW(pE)->Mode &= 8;
        EW(pE)->Mode |= 2;
        Len = pE->L_pl;
        pEm = pE;
      } else if (Len > (long)pE->L_pl) {
        EW(pE)->Mode &= 8;
        EW(pE)->Mode |= 2;
        Len = pE->L_pl;
        EW(pEm)->Mode &= 8;
        EW(pEm)->Mode |= 3;
      }
    }
  }
}

void Em23_wake_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (((long)pEm->L_pl < 3000 &&
       ((G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK)) || Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100))) ||
      ((long)pEm->L_pl < 5000 && (G.Room_player_flg & ROOM_PL_RUN))) {
    if (EW(pEm)->Mode & 8) {
      if (EW(pEm)->Mode & 7) {
        EW(pEm)->Mode &= 7;
      } else {
        Em23_wake_all(pEm);
      }
    }
  }
}

void Em23_water(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Pos;
  SVECTOR Sv;

  pP = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
  Pos.vx = pP->Workm.t[0];
  Pos.vy = pEm->Water;
  Pos.vz = pP->Workm.t[2];
  Sv.vx = 500;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrixSV((MATRIX *)pEm->M, &Sv, &Sv);
  Sv.vx += Pos.vx;
  Sv.vy += Pos.vy;
  Sv.vz += Pos.vz;
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, pEm->Cdir_y - (Rnd() << 2)), (MATRIX *)&IDMATRIX, &Sv, 0);
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, pEm->Cdir_y + ANG_180 - (Rnd() << 2)), (MATRIX *)&IDMATRIX, &Pos, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0xc00, Rnd() << 4), (MATRIX *)&IDMATRIX, &Pos, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR((Rnd() << 2) + 0x1000, Rnd() << 4), (MATRIX *)&IDMATRIX, &Pos, 0);
  Sv.vx = ANG_90;
  Sv.vy = 0;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2800, pEm->Cdir_y), (void *)&IDMATRIX, &Pos, (void *)((long)&Sv));
}

void Em23_ofs_set(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  short Dir;

  Sv.vx = -800;
  Sv.vz = 0;
  Dir = EW(pEm)->Dir;
  if (EW(pEm)->Side & 1) {
    Dir = -Dir;
  }
  Rot_vector(Dir, &Sv, &Sv);
  pEm->Ofs_x = Sv.vx;
  pEm->Ofs_z = Sv.vz;
}

void Em23_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long n;
  KAGE_WORK *pKage;
  EM23_PARTS *pP;
  ushort No;
  ushort SeqW;
  SVECTOR Sv;
  VECTOR Pos;

  if (EW(pEm)->Mode & 8) {
    if (EW(pEm)->Mode & 7) {
      EW(pEm)->Mode &= 7;
    } else {
      Em23_wake_all(pEm);
    }
  }
  if (pEm->Routine_2 == 0) {
    Em23_dm_effect(pEm);
  }
  Em23_set_blood(pEm);
  if (EW(pEm)->Fall_flg == 0 && EW(pEm)->Fall2_flg == 0 && pEm->Damage_no != 0x18 && (Swap32(EW(pEm)->Tmp_routine) & 0xf) == 1 &&
      EW(pEm)->Dm_timer != 0) {
    *(ulong *)&pEm->Routine_0 = EW(pEm)->Tmp_routine;
    if (EW(pEm)->Dm_timer != 0) {
      EW(pEm)->Dm_timer--;
    }
    pKage = (KAGE_WORK *)pEm->pKage_work;
    n = pEm->Ground - pEm->Pos_y;
    n >>= 4;
    if (n > 800) {
      n = 800;
    }
    if (n < 0) {
      n = 0;
    }
    pKage->Half_x = 1200 - n;
    pKage->Half_z = 1200 - n;
    n >>= 2;
    n = 0x80 - n;
    if (n < 16) {
      n = 16;
    }
    n |= n << 16 | n << 8;
    pKage->Prim[0].Code &= Swap32(0xff000000);
    pKage->Prim[1].Code &= Swap32(0xff000000);
    pKage->Prim[0].Code |= Swap32(n);
    pKage->Prim[1].Code |= Swap32(n);
    Em23_br[pEm->Routine_1](pEm);
    if ((pEm->Sca_info & SCAF_STAIRS) && EW(pEm)->Jump_flg == 0 && !(pEm->Be_flg & BE_NO_GROUND) &&
        EW(pEm)->Stand_flg != 1 &&
        pEm->Routine_1 != 9 && pEm->Routine_1 != 10) {
      Sway_set(pEm, 400, 80, pEm->Slope);
    } else {
      pEm->Be_flg |= BE_SWAY_RETURN;
    }
    Em23_mv[pEm->Routine_1](pEm, Kan, Seq);
    if ((pEm->Move_cnt & 7) == 0 && (Rnd() & 1)) {
      pP = PARTS(pEm);
      pP++;
      Sv.vx = Sv.vy = Sv.vz = 0;
      Esp_call(ESP_BIT(2, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
    }
    SeqW = Get_le16(pEm->pNow_seq);
    if (SeqW & 0xf000) {
      No = (ushort)(SeqW >> 12) - 1;
      if (No != 10 || !(Rnd() & 3)) {
        if (No == 11) {
          Pos.vx = pEm->Pos_x;
          Pos.vy = pEm->Pos_y;
          Pos.vz = pEm->Pos_z;
          if (G.Stage_no == 4 && G.Room_no == 7 && pEm->Water != 0) {
            Snd_se_stad(0x10208, (struct SND_POS *)&Pos, 0, 0);
          }
        }
        Snd_se_enem(No, pEm);
      }
    }
    return;
  }
  pEm->Be_flg &= ~BE_NO_SCA;
  ((void (*(*)[3])())Em23_dm)[pEm->Damage_no - 1][pEm->Routine_1](pEm, Kan, Seq);
  if (pEm->Ofs_y) {
    pEm->Ofs_y = 0;
  }
  if (pEm->At_w < 800) {
    pEm->Ofs_x = pEm->Ofs_z = 0;
    pEm->At_w += 20;
    pEm->At_d = pEm->At_w;
  }
  Em_seq_sound(pEm);
  EW(pEm)->Tmp_routine = *(ulong *)&pEm->Routine_0;
}

void Em23_dm_effect(ENEMY_WORK *pEm) {
  if (!(pEm->Status_flg & ACT_COATED) && (pEm->Damage_flg & DMGF_FREEZE)) {
    Em23_dm_freeze(pEm);
  }
  if (!(pEm->Status_flg & ACT_BURNING) && (pEm->Damage_flg & DMGF_FIRE)) {
    Em23_dm_fire(pEm);
  }
  if (!(pEm->Status_flg & ACT_ACID) && (pEm->Damage_flg & DMGF_ACID)) {
    Em23_dm_acid(pEm);
  }
  if (pEm->Damage_flg & DMGF_BOMB) {
    Em23_dm_bomb(pEm);
  }
  pEm->Spray_no = 4;
  if (pEm->Damage_no == 11 || pEm->Damage_no == 14 || pEm->Damage_no == 15) {
    pEm->Spray_no = 1;
  }
  Snd_se_enem(8, pEm);
}

void Em23_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE0;
  ENEMY_WORK **ppE0;
  ENEMY_WORK *pE1;
  ENEMY_WORK **ppE1;
  long Ck;
  long Ret0;
  long Ret1;
  ENEMY_WORK *pPl0;
  ENEMY_WORK *pPl1;

  pPl0 = PL;
  for (ppE0 = &G.pEnemy[2]; ppE0 != G.pEnemy_end; ppE0++) {
    pE0 = *ppE0;
    if (pE0 != pEm && (pE0->Be_flg & BE_ACTIVE) &&
        (*(ushort *)&pE0->Routine_0 == Swap16(9 << 8 | RT_MOVE) ||
         *(ushort *)&pE0->Routine_0 == Swap16(8 << 8 | RT_MOVE))) {
      Ret0 = 0;
      goto ck0;
    }
  }
  if (((pEm->Sca_info ^ pPl0->Sca_info) & SCAF_STAIRS) == 0) {
    Ret0 = 1;
  } else {
    Ret0 = 0;
  }
ck0:
  Ck = Ret0;
  pPl1 = PL;
  for (ppE1 = &G.pEnemy[2]; ppE1 != G.pEnemy_end; ppE1++) {
    pE1 = *ppE1;
    if (pE1 != pEm && (pE1->Be_flg & BE_ACTIVE) &&
        (*(ushort *)&pE1->Routine_0 == Swap16(0xB << 8 | RT_MOVE) ||
         *(ushort *)&pE1->Routine_0 == Swap16(0xC << 8 | RT_MOVE))) {
      Ret1 = 0;
      goto ck1;
    }
  }
  if (((pEm->Sca_info ^ pPl1->Sca_info) & SCAF_STAIRS) == 0) {
    Ret1 = 1;
  } else {
    Ret1 = 0;
  }
ck1:
  Ck |= Ret1;
  switch (pEm->Routine_2) {
    case 0:
      if (EW(pEm)->Wall_st == 0 && EW(pEm)->Jump_flg == 0) {
        pEm->Routine_2 = 2;
        if (EW(pEm)->Stand_flg == 1) {
          pEm->At_h = 1500;
          EW(pEm)->Stand_flg = 0;
          SET_MOTION(pEm, 0x17, 0, 0, 0);
          EW(pEm)->Fall_land = 1;
        } else {
          SET_MOTION(pEm, 0xD, 0, 0, 0);
          EW(pEm)->Fall_land = 0;
        }
        goto next;
      }
      if (EW(pEm)->Fall_flg == 0) {
        pEm->Be_flg &= ~BE_NO_GROUND;
        EW(pEm)->Jump_spd = 2;
        pEm->Ofs_x = pEm->Ofs_y = pEm->Ofs_z = 0;
        pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0];
        pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2];
        SET_MOTION(pEm, 0x18, 0, 7, 0);
        pEm->Cdir_x = pEm->Cdir_z = 0;
        if (EW(pEm)->Wall_st == 4) {
          pEm->Cdir_y = pEm->Cdir_y - ANG_180;
        } else {
          pEm->Cdir_y = EW(pEm)->Side << 10;
        }
        EW(pEm)->Fall_flg = 1;
        EW(pEm)->Fall_mot_end = 0;
        EW(pEm)->Fall_land = 0;
      }
      pEm->Routine_2 = 1;
    case 1:
      if (pEm->At_w < 800) {
        pEm->At_w++;
        pEm->At_d = pEm->At_w;
      }
      if (EW(pEm)->Fall_mot_end == 0) {
        EW(pEm)->Fall_mot_end = Joint_move(pEm, Kan, Seq, 0x200);
      }
      if (EW(pEm)->Fall_land == 0) {
        pEm->Pos_y += EW(pEm)->Jump_spd;
        EW(pEm)->Jump_spd += EW(pEm)->Jump_spd;
        if (pEm->Pos_y > pEm->Ground) {
          EW(pEm)->Jump_spd = 0;
          pEm->Pos_y = pEm->Ground;
          pEm->At_w = pEm->At_d = 800;
          Snd_se_enem(1, pEm);
          EW(pEm)->Fall_land = 1;
        }
      }
      if (EW(pEm)->Fall_mot_end && EW(pEm)->Fall_land) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EW(pEm)->Jump_flg = 0;
        EW(pEm)->Wall_st = 0;
        EW(pEm)->Fall_flg = 0;
        SET_MOTION(pEm, 0x15, 0, 0, 0);
        pEm->Routine_2++;
        EW(pEm)->Fall_land = 0;
      }
      break;
    case 2:
    next:
      pEm->Routine_2++;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0)) {
        if (EW(pEm)->Fall_land == 0) {
          pEm->Routine_2++;
        } else {
          pEm->Damage_cnt |= DAMAGE_LOCK;
          SET_MOTION(pEm, 0x15, 0, 0, 0);
          EW(pEm)->Fall_land = 0;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      EW(pEm)->Wall_st = 0;
      EW(pEm)->Jump_flg = 0;
      pEm->Timer1 = (Rnd() & 0x1f) + 30;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      if (EW(pEm)->Dm_timer == 0) {
        EW(pEm)->Dm_timer = (Rnd() & 0x1f) + 15;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      if ((Rnd() & 3) == 0 && Ck) {
        pEm->Timer2 = 0;
        SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
      }
      break;
  }
}

void Em23_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  long Ck;
  SVECTOR Sv;

  Ck = Em23_grab_ok_ck(pEm, 9 << 8 | RT_MOVE, 8 << 8 | RT_MOVE);
  Ck |= Em23_grab_ok_ck(pEm, 0xB << 8 | RT_MOVE, 0xC << 8 | RT_MOVE);
  switch (pEm->Routine_2) {
    case 0:
      if (!EW(pEm)->Wall_st && !EW(pEm)->Jump_flg) {
        pEm->Routine_2 = 2;
        if (EW(pEm)->Stand_flg == 1) {
          SET_MOTION(pEm, 0x17, 0, 7, 0);
          pEm->At_h = 1500;
        } else {
          if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
            SET_MOTION(pEm, 0x1B, 0, 0, 0);
            Sv.vx = 200;
          } else {
            SET_MOTION(pEm, 0x1A, 0, 0, 0);
            Sv.vx = -200;
          }
          Sv.vz = 0;
          EW(pEm)->Step_x = Sv.vx;
          EW(pEm)->Step_z = Sv.vz;
        }
        goto next;
      }
      if (EW(pEm)->Fall2_flg == 0) {
        pEm->Be_flg &= ~BE_NO_GROUND;
        EW(pEm)->Jump_spd = 2;
        pEm->Ofs_x = pEm->Ofs_y = pEm->Ofs_z = 0;
        pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0];
        pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2];
        pEm->Cdir_x = pEm->Cdir_z = 0;
        if (EW(pEm)->Wall_st == 4) {
          pEm->Cdir_y = pEm->Cdir_y - ANG_180;
        } else {
          pEm->Cdir_y = EW(pEm)->Side << 10;
        }
        SET_MOTION(pEm, 0x18, 0, 7, 0);
        EW(pEm)->Fall2_mot_end = 0;
        EW(pEm)->Fall2_land = 0;
        EW(pEm)->Fall2_flg = 1;
      }
      pEm->Routine_2 = 1;
    case 1:
      pEm->Pos_y += EW(pEm)->Jump_spd;
      EW(pEm)->Jump_spd += EW(pEm)->Jump_spd;
      if (pEm->At_w < 800) {
        pEm->At_w++;
        pEm->At_d = pEm->At_w;
      }
      if (EW(pEm)->Fall2_mot_end == 0) {
        EW(pEm)->Fall2_mot_end = Joint_move(pEm, Kan, Seq, 0x200);
      }
      if (EW(pEm)->Fall2_land == 0 && pEm->Pos_y >= pEm->Ground) {
        EW(pEm)->Jump_spd = 0;
        pEm->Pos_y = pEm->Ground;
        pEm->Cdir_x = pEm->Cdir_z = 0;
        if (EW(pEm)->Wall_st == 4) {
          pEm->Cdir_y = pEm->Cdir_y - ANG_180;
        } else {
          pEm->Cdir_y = EW(pEm)->Side << 10;
        }
        pEm->At_w = pEm->At_d = 800;
        EW(pEm)->Fall2_land = 1;
      }
      if (EW(pEm)->Fall2_mot_end && EW(pEm)->Fall2_land) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EW(pEm)->Wall_st = 0;
        EW(pEm)->Jump_flg = 0;
        SET_MOTION(pEm, 0x15, 0, 7, 0);
        EW(pEm)->Fall2_flg = 0;
        pEm->Routine_2 = 4;
      }
      break;
    case 2:
    next:
      pEm->Routine_2++;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        EW(pEm)->Wall_st = 0;
        EW(pEm)->Jump_flg = 0;
        SET_MOTION(pEm, 0x15, 0, 7, 0);
        pEm->Routine_2++;
      }
      pEm->Spd_x = EW(pEm)->Step_x;
      pEm->Spd_z = EW(pEm)->Step_z;
      if (EW(pEm)->Step_x) {
        if (__abs(EW(pEm)->Step_x) > 10) {
          EW(pEm)->Step_x -= EW(pEm)->Step_x > 0 ? 10 : -10;
        } else {
          EW(pEm)->Step_x = 0;
        }
      }
      if (EW(pEm)->Step_z) {
        if (__abs(EW(pEm)->Step_z) > 10) {
          EW(pEm)->Step_z -= EW(pEm)->Step_z > 0 ? 10 : -10;
        } else {
          EW(pEm)->Step_z = 0;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      break;
    case 5:
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Timer1 = (Rnd() & 0x1f) + 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      if (!(Rnd() & 3) && Ck) {
        pEm->Timer2 = 0;
        SET_ROUTINE(pEm, RT_MOVE, 0xb, 0, 0);
      }
      break;
  }
}

void Em23_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0 && ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) == 0) {
    Em23_limb_off(pEm);
  }
  Em23_dm0a(pEm, Kan, Seq);
}

void Em23_dm_freeze(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  pEm->Coat_x = 0;
  pEm->Coat_y = 0;
  pEm->Coat_z = 0x1000;
  pEm->Be_flg |= BE_COAT;
  pEm->Coat_type = 0x40;
  if (EW(pEm)->Stand_flg == 1) {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = pEm->pSin_parts_ptr + 15;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 18;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
      case DMGF_ZONE_MID:
        pP = pEm->pSin_parts_ptr + 8;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 14;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
      case DMGF_ZONE_HIGH:
        pP = pEm->pSin_parts_ptr + 1;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 2;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
    }
  } else {
    pP = pEm->pSin_parts_ptr + 8;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 11;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 14;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em23_dm_fire(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;
  long Dir;
  SVECTOR Sv;

  i = 0;
  do {
    if (EW(pEm)->Stand_flg == 1) {
      switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
        case DMGF_ZONE_LOW:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 15;
          break;
        case DMGF_ZONE_MID:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 10;
          break;
        case DMGF_ZONE_HIGH:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3);
          break;
      }
    } else {
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 10;
    }
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Dir = pEm->Cdir_y + Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
    i++;
  } while (i < 3);
  for (i = 0; i < 21; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 = pP->Be_flg2 & ~BE2_COAT_LIT;
  }
}

void Em23_dm_acid(ENEMY_WORK *pEm) {
  EM23_PARTS *pP;
  long Dir;
  SVECTOR Sv;

  if (EW(pEm)->Stand_flg == 1) {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = PARTS(pEm) + (Rnd() & 3) + 15;
        break;
      case DMGF_ZONE_MID:
        pP = PARTS(pEm) + (Rnd() & 3) + 10;
        break;
      case DMGF_ZONE_HIGH:
        pP = PARTS(pEm) + (Rnd() & 3);
        break;
    }
  } else {
    pP = PARTS(pEm) + (Rnd() & 3) + 10;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em23_dm_bomb(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;

  EW(pEm)->Limb_flg = 0;
  switch ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) {
    case 0:
      if (Rnd() & 1) {
        if (!(EW(pEm)->Limb_flg & EM23_LIMB_FRONT_R)) {
          pP = pEm->pSin_parts_ptr + 2;
          pP->Be_flg2 |= BE2_BOMB;
          pP->Be_flg |= PBE_KEEP_WORKM;
          pP->Be_flg &= ~PBE_CUT_CK;
          BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
          BOMB_FP(pP)->Cnt0 = 0;
          BOMB_FP(pP)->V0_z = 0;
          BOMB_FP(pP)->V0_y = -240;
          BOMB_FP(pP)->G = 15;
          BOMB_FP(pP)->Gxz = 0;
          for (i = 2; i < 5; i++) {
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
          EW(pEm)->Limb_flg |= EM23_LIMB_FRONT_R;
        }
      } else {
        if (!(EW(pEm)->Limb_flg & EM23_LIMB_FRONT_L)) {
          pP = pEm->pSin_parts_ptr + 5;
          pP->Be_flg2 |= BE2_BOMB;
          pP->Be_flg |= PBE_KEEP_WORKM;
          pP->Be_flg &= ~PBE_CUT_CK;
          BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
          BOMB_FP(pP)->Cnt0 = 0;
          BOMB_FP(pP)->V0_z = 0;
          BOMB_FP(pP)->V0_y = -240;
          BOMB_FP(pP)->G = 15;
          BOMB_FP(pP)->Gxz = 0;
          for (i = 5; i < 8; i++) {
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
          EW(pEm)->Limb_flg |= EM23_LIMB_FRONT_L;
        }
      }
  }
  for (i = 0; i < 21; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
  }
}

void Em23_limb_off(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  switch ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) {
    case 0:
      if (Rnd() & 1) {
        if (!(EW(pEm)->Limb_flg & EM23_LIMB_FRONT_R)) {
          pP = pEm->pSin_parts_ptr + 2;
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = pEm->Cdir_y + ANG_180;
          pP->Timer3 = 0;
          pP->Old_z = 100;
          pP->Old_y = -300;
          pP->Timer1 = 30;
          pP->Old_x2 = 0;
          pP->Old_y2 = pEm->Cdir_y;
          pP->Old_z2 = 0x400;
          EW(pEm)->Limb_flg |= EM23_LIMB_FRONT_R;
        }
      } else {
        if (!(EW(pEm)->Limb_flg & EM23_LIMB_FRONT_L)) {
          pP = pEm->pSin_parts_ptr + 5;
          pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
          pP->Old_x = pEm->Cdir_y + ANG_180;
          pP->Timer3 = 0;
          pP->Old_z = 100;
          pP->Old_y = -300;
          pP->Timer1 = 30;
          pP->Old_x2 = 0;
          pP->Old_y2 = pEm->Cdir_y;
          pP->Old_z2 = 0x400;
          EW(pEm)->Limb_flg |= EM23_LIMB_FRONT_L;
        }
      }
  }
}

void Em23_set_blood(ENEMY_WORK *pEm) {
  long Col;
  long Spd;
  SVECTOR Sv;

  Sv.vx = (Rnd() & 0x3f) - 0x20;
  Sv.vy = (Rnd() & 0x3f) - 0x20;
  Sv.vz = (Rnd() & 0x3f) - 0x20;
  Spd = ((Rnd() & 3) << 9) + 0xe00;
  Col = (pEm->Damage_flg & DMGF_FREEZE) ? 6 : 1;
  if (pEm->Spray_no) {
    switch (pEm->Routine_1) {
      case 0:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[18].Workm, &Sv, 0);
        break;
      case 1:
      case 3:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
        break;
      case 2:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
        break;
    }
    Sv.vx = (Rnd() & 0x3f) - 0x20;
    Sv.vy = (Rnd() & 0x3f) - 0x20;
    Sv.vz = (Rnd() & 0x3f) - 0x20;
    Spd = ((Rnd() & 3) << 9) + 0xe00;
    Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
             &pEm->pSin_parts_ptr[14].Workm, &Sv, 0);
    pEm->Spray_no--;
  }
}

void Em23_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Col;
  long Spd;
  SVECTOR Sv;

  ((void (*(*)[3])())Em23_die)[pEm->Damage_no - 1][(pEm->Damage_flg & DMGF_RANGE_MASK) >> 2](pEm, Kan, Seq);
  Sv.vx = (Rnd() & 0x3f) - 0x20;
  Sv.vy = (Rnd() & 0x3f) - 0x20;
  Sv.vz = (Rnd() & 0x3f) - 0x20;
  Spd = ((Rnd() & 3) << 9) + 0xe00;
  Col = (pEm->Damage_flg & DMGF_FREEZE) ? 6 : 1;
  if (pEm->Spray_no) {
    switch (pEm->Routine_1) {
      case 0:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[18].Workm, &Sv, 0);
        break;
      case 1:
      case 3:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[8].Workm, &Sv, 0);
        break;
      case 2:
        Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 7, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
                 &pEm->pSin_parts_ptr[1].Workm, &Sv, 0);
        break;
    }
    Sv.vx = (Rnd() & 0x3f) - 0x20;
    Sv.vy = (Rnd() & 0x3f) - 0x20;
    Sv.vz = (Rnd() & 0x3f) - 0x20;
    Spd = ((Rnd() & 3) << 9) + 0xe00;
    Esp_call(ESP_BIT((uchar)(Col & 0xf), 0, 0, ESP_BLOOD), ESP_MAG_DIR(Spd, pEm->Cdir_y),
             &pEm->pSin_parts_ptr[14].Workm, &Sv, 0);
    pEm->Spray_no--;
  }
  Em_seq_sound(pEm);
}

void Em23_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      Em_dead_flg_on(pEm);
      if (!(pEm->Status_flg & ACT_COATED) && (pEm->Damage_flg & DMGF_FREEZE)) {
        Em23_die_freeze(pEm);
      }
      if (!(pEm->Status_flg & ACT_BURNING) && (pEm->Damage_flg & DMGF_FIRE)) {
        Em23_die_fire(pEm);
      }
      if (!(pEm->Status_flg & ACT_ACID) && (pEm->Damage_flg & DMGF_ACID)) {
        Em23_die_acid(pEm);
      }
      if (pEm->Damage_flg & DMGF_BOMB) {
        Em23_die_bomb(pEm);
      }
      pEm->Spray_no = 7;
      if (pEm->Damage_no == 11 || pEm->Damage_no == 14 || pEm->Damage_no == 15) {
        pEm->Spray_no = 3;
      }
      if (EW(pEm)->Wall_st == 0 && EW(pEm)->Jump_flg == 0) {
        pEm->Routine_2 = 2;
        if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
          SET_MOTION(pEm, 0x1B, 0, 0, 0);
          Sv.vx = 200;
        } else {
          SET_MOTION(pEm, 0x1A, 0, 0, 0);
          Sv.vx = -200;
        }
        Sv.vz = 0;
        EW(pEm)->Step_x = Sv.vx;
        EW(pEm)->Step_z = Sv.vz;
        pEm->Routine_3 = 1;
        goto snd;
      }
      pEm->Ofs_x = pEm->Ofs_y = pEm->Ofs_z = 0;
      pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0];
      pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2];
      pEm->Routine_2 = 1;
      EW(pEm)->Jump_spd = 2;
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      pEm->Cdir_x = pEm->Cdir_z = 0;
      if (EW(pEm)->Wall_st == 4) {
        pEm->Cdir_y = pEm->Cdir_y - ANG_180;
      } else {
        pEm->Cdir_y = EW(pEm)->Side << 10;
      }
      pEm->Timer0 = 0;
      EW(pEm)->Step_x = 0;
      EW(pEm)->Step_z = 0;
      pEm->Routine_3 = 0;
    case 1:
      if (pEm->Timer0 == 0) {
        pEm->Timer0 = Joint_move(pEm, Kan, Seq, 0x200);
      }
      pEm->Pos_y += EW(pEm)->Jump_spd;
      EW(pEm)->Jump_spd += EW(pEm)->Jump_spd;
      if (pEm->Pos_y > pEm->Ground) {
        EW(pEm)->Jump_spd = 0;
        EW(pEm)->Wall_st = 0;
        pEm->Pos_y = pEm->Ground;
        pEm->At_w = pEm->At_d = 800;
        Snd_se_enem(1, pEm);
      }
      if (pEm->Timer0 && pEm->Pos_y == pEm->Ground) {
        Snd_se_enem(9, pEm);
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      }
      break;
    case 2:
    snd:
      Snd_se_enem(9, pEm);
      pEm->Routine_2++;
      break;
    case 3:
      if (pEm->Routine_3 == 0) {
        Spd_get(pEm, Kan, Seq, 0);
      } else {
        pEm->Spd_x = EW(pEm)->Step_x;
        pEm->Spd_z = EW(pEm)->Step_z;
        if (EW(pEm)->Step_x) {
          if (__abs(EW(pEm)->Step_x) > 10) {
            EW(pEm)->Step_x = EW(pEm)->Step_x - (EW(pEm)->Step_x > 0 ? 10 : -10);
          } else {
            EW(pEm)->Step_x = 0;
          }
        }
        if (EW(pEm)->Step_z) {
          if (__abs(EW(pEm)->Step_z) > 10) {
            EW(pEm)->Step_z = EW(pEm)->Step_z - (EW(pEm)->Step_z > 0 ? 10 : -10);
          } else {
            EW(pEm)->Step_z = 0;
          }
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0)) {
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      break;
  }
}

void Em23_die_freeze(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long Dir;
  SVECTOR Sv;

  pEm->Coat_x = 0;
  pEm->Coat_y = 0;
  pEm->Coat_z = 0x1000;
  pEm->Be_flg |= BE_COAT;
  pEm->Coat_type = 0x40;
  if (EW(pEm)->Stand_flg == 1) {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = pEm->pSin_parts_ptr + 15;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 18;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
      case DMGF_ZONE_MID:
        pP = pEm->pSin_parts_ptr + 8;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 14;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
      case DMGF_ZONE_HIGH:
        pP = pEm->pSin_parts_ptr + 1;
        pP->Be_flg2 |= BE2_COAT_LIT;
        pP = pEm->pSin_parts_ptr + 2;
        pP->Be_flg2 |= BE2_COAT_LIT;
        break;
    }
  } else {
    pP = pEm->pSin_parts_ptr + 11;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 14;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em23_die_fire(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;
  long Dir;
  SVECTOR Sv;

  i = 0;
  do {
    if (EW(pEm)->Stand_flg == 1) {
      switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
        case DMGF_ZONE_LOW:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 15;
          break;
        case DMGF_ZONE_MID:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 10;
          break;
        case DMGF_ZONE_HIGH:
          pP = pEm->pSin_parts_ptr + (Rnd() & 3);
          break;
      }
    } else {
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 10;
    }
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Dir = pEm->Cdir_y + Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
    i++;
  } while (i < 3);
  for (i = 0; i < 21; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x202f2f;
  }
}

void Em23_die_acid(ENEMY_WORK *pEm) {
  EM23_PARTS *pP;
  long Dir;
  SVECTOR Sv;

  if (EW(pEm)->Stand_flg == 1) {
    switch (pEm->Damage_flg & DMGF_ZONE_MASK) {
      case DMGF_ZONE_LOW:
        pP = PARTS(pEm) + (Rnd() & 3) + 15;
        break;
      case DMGF_ZONE_MID:
        pP = PARTS(pEm) + (Rnd() & 3) + 10;
        break;
      case DMGF_ZONE_HIGH:
        pP = PARTS(pEm) + (Rnd() & 3);
        break;
    }
  } else {
    pP = PARTS(pEm) + (Rnd() & 3) + 10;
  }
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Dir = pEm->Cdir_y + Rnd();
  Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x1400, Dir), &pP->Workm, &Sv, 0);
}

void Em23_die_bomb(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  long i;

  switch ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2) {
    case 0:
      if (!(EW(pEm)->Limb_flg & EM23_LIMB_FRONT_R)) {
        pP = pEm->pSin_parts_ptr + 2;
        pP->Be_flg2 |= BE2_BOMB;
        pP->Be_flg |= PBE_KEEP_WORKM;
        pP->Be_flg &= ~PBE_CUT_CK;
        BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
        BOMB_FP(pP)->Cnt0 = 0;
        BOMB_FP(pP)->V0_z = 0;
        BOMB_FP(pP)->V0_y = -240;
        BOMB_FP(pP)->G = 15;
        BOMB_FP(pP)->Gxz = 0;
        for (i = 2; i < 5; i++) {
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
        EW(pEm)->Limb_flg |= EM23_LIMB_FRONT_R;
      }
    case 1:
      if (!(EW(pEm)->Limb_flg & EM23_LIMB_MID_L)) {
        pP = pEm->pSin_parts_ptr + 11;
        pP->Be_flg2 |= BE2_BOMB;
        pP->Be_flg |= PBE_KEEP_WORKM;
        pP->Be_flg &= ~PBE_CUT_CK;
        BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
        BOMB_FP(pP)->Cnt0 = 0;
        BOMB_FP(pP)->V0_z = 0;
        BOMB_FP(pP)->V0_y = -240;
        BOMB_FP(pP)->G = 15;
        BOMB_FP(pP)->Gxz = 0;
        for (i = 11; i < 14; i++) {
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
        EW(pEm)->Limb_flg |= EM23_LIMB_MID_L;
      }
    case 2:
      if (!(EW(pEm)->Limb_flg & EM23_LIMB_HIND_R)) {
        pP = pEm->pSin_parts_ptr + 15;
        pP->Be_flg2 |= BE2_BOMB;
        pP->Be_flg |= PBE_KEEP_WORKM;
        pP->Be_flg &= ~PBE_CUT_CK;
        BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
        BOMB_FP(pP)->Cnt0 = 0;
        BOMB_FP(pP)->V0_z = 0;
        BOMB_FP(pP)->V0_y = -240;
        BOMB_FP(pP)->G = 15;
        BOMB_FP(pP)->Gxz = 0;
        for (i = 15; i < 17; i++) {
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
        EW(pEm)->Limb_flg |= EM23_LIMB_HIND_R;
      }
  }
  for (i = 0; i < 21; i++) {
    pP = pEm->pSin_parts_ptr + i;
    pP->Be_flg2 &= ~BE2_COAT_LIT;
    pP->Poly_rgb = 0x202f2f;
  }
}

void Em23_die54(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong *pKage;

  if (pEm->Routine_2 == 0) {
    Em_dead_flg_on(pEm);
    if (EW(pEm)->Wall_st || EW(pEm)->Jump_flg) {
      pEm->Routine_2 = 2;
    }
  }
  switch (pEm->Routine_2) {
    case 0:
      pEm->Spray_no = 7;
      if (pEm->Damage_no == 11 || pEm->Damage_no == 14 || pEm->Damage_no == 15) {
        pEm->Spray_no = 3;
      }
      SET_MOTION(pEm, 0x1E, 0, 0, 0);
      Snd_se_enem(9, pEm);
      pEm->Routine_2++;
      break;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0)) {
        pKage = pEm->pKage_work;
        pKage[7] &= Swap32(0xff000000);
        pKage[7] |= Swap32(0xef409f);
        pKage[17] &= Swap32(0xff000000);
        pKage[17] |= Swap32(0xef409f);
        pEm->Timer0 = 90;
        pEm->Timer1 = 1;
        pEm->Spray_no = 10;
        SET_ROUTINE(pEm, RT_DEAD, 0, 3, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      pEm->Ofs_x = pEm->Ofs_y = pEm->Ofs_z = 0;
      pEm->Pos_x = pEm->pSin_parts_ptr->Workm.t[0];
      pEm->Pos_z = pEm->pSin_parts_ptr->Workm.t[2];
      pEm->Routine_2 = 3;
      EW(pEm)->Jump_spd = 2;
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      pEm->Cdir_x = pEm->Cdir_z = 0;
      if (EW(pEm)->Wall_st == 4) {
        pEm->Cdir_y = pEm->Cdir_y - ANG_180;
      } else {
        pEm->Cdir_y = EW(pEm)->Side << 10;
      }
      pEm->Timer0 = 0;
      EW(pEm)->Step_x = 0;
      EW(pEm)->Step_z = 0;
      pEm->Routine_3 = 0;
    case 3:
      if (pEm->Timer0 == 0) {
        pEm->Timer0 = Joint_move(pEm, Kan, Seq, 0x200);
      }
      pEm->Pos_y += EW(pEm)->Jump_spd;
      EW(pEm)->Jump_spd += EW(pEm)->Jump_spd;
      if (pEm->Pos_y > pEm->Ground) {
        EW(pEm)->Jump_spd = 0;
        EW(pEm)->Wall_st = 0;
        pEm->Pos_y = pEm->Ground;
        pEm->At_w = pEm->At_d = 800;
        Snd_se_enem(1, pEm);
      }
      if (pEm->Timer0 && pEm->Pos_y == pEm->Ground) {
        Snd_se_enem(9, pEm);
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      }
      break;
  }
}

void Em23_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em23_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
  Em_seq_sound(pEm);
}

void Em23_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EW(pEm)->Goal_x = -2400;
  EW(pEm)->Goal_z = -1300;
  EW(pEm)->Step_x = (EW(pEm)->Goal_x - pEm->Pos_x) / 16;
  EW(pEm)->Step_z = (EW(pEm)->Goal_z - pEm->Pos_z) / 16;
  EW(pEm)->Jump_spd = -200;
  SET_ROUTINE(pEm, RT_MOVE, 0xb, 1, 0);
  pEm->Be_flg &= ~(BE_NO_SHADOW | BE_NO_SCA);
  pEm->Type = TYPE_SCE;
  SET_MOTION(pEm, 7, 0, 7, 0);
  Em23_mv0b(pEm, Kan, Seq);
}

void Em23_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long i;
  ulong Col;
  ulong *pKage;

  Col = Col;
  pKage = pEm->pKage_work;
  switch (pEm->Routine_2) {
    case 0:
      if ((pEm->Type & TYPE_NO_MOVE) == 0) {
        pEm->Routine_2++;
      }
      break;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Routine_2 != 2) {
        pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x100);
      }
      pEm->Spd_x = -pEm->Spd_x;
      pEm->Spd_z = -pEm->Spd_z;
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 10) {
        pP = &pEm->pSin_parts_ptr[14];
        pP->Be_flg2 |= BE2_DRAW;
        pP->Poly_rgb = 0;
      }
      if (pEm->Move_cnt == 14) {
        i = 8;
        do {
          pP = &pEm->pSin_parts_ptr[i];
          pP->Be_flg2 |= BE2_DRAW;
          pP->Poly_rgb = 0;
          i++;
        } while (i < 14);
      }
      if (pEm->Move_cnt == 28) {
        i = 15;
        do {
          pP = &pEm->pSin_parts_ptr[i];
          pP->Be_flg2 |= BE2_DRAW;
          pP->Poly_rgb = 0;
          i++;
        } while (i < 21);
      }
      i = 0;
      do {
        pP = &pEm->pSin_parts_ptr[i];
        if (pP->Poly_rgb != 0x808080) {
          pP->Poly_rgb += 0x101010;
        }
        i++;
      } while (i < 21);
      break;
    case 2:
      pEm->Timer0 = 10;
      pEm->Routine_2++;
    case 3:
      if (--pEm->Timer0) {
        pEm->Pos_y -= 100;
      } else {
        pEm->Routine_2++;
      }
      if (pEm->Timer0 < 8) {
        Col = pEm->Timer0 << 4;
        Col |= Col << 16 | Col << 8;
        pKage[7] &= Swap32(0xff000000);
        pKage[17] &= Swap32(0xff000000);
        pKage[7] |= Swap32(Col);
        pKage[17] |= Swap32(Col);
      }
      break;
    case 4:
      pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW);
      break;
  }
}

void Em23_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  switch (pEm->Routine_2) {
    case 0:
      Em23_wake_all(pEm);
      if (Rnd() & 1) {
        SET_MOTION(pEm, 0x13, 0, 7, 0);
        pEm->Timer1 = 0;
      } else {
        SET_MOTION(pEm, 0x19, 0, 7, 0);
        pEm->Timer1 = 2;
      }
      pEm->Routine_2++;
      pKage->Prim[0].Code &= Swap32(0xff000000);
      pKage->Prim[0].Code |= Swap32(0xef409f);
      pKage->Prim[1].Code &= Swap32(0xff000000);
      pKage->Prim[1].Code |= Swap32(0xef409f);
      pEm->Timer0 = 90;
    case 1:
      if ((pEm->Timer1 & 1) == 0) {
        pEm->Timer1 |= Joint_move(pEm, Kan, Seq, 0x200);
      }
      if (pEm->At_w) {
        pEm->At_w -= 20;
      }
      if (pEm->At_d) {
        pEm->At_d -= 20;
      }
      if ((pEm->At_w | pEm->At_d) == 0) {
        pEm->At_no = 0;
      }
      if (pEm->At_no == 0 && (pEm->Timer1 & 1) && (pEm->Timer1 & 2) == 0) {
        pEm->Routine_2++;
        SET_MOTION(pEm, 0x14, 0, 7, 0);
        pEm->Timer2 = 1;
        pEm->Timer1 = Rnd();
      }
      break;
    case 2:
      if (pEm->Timer2) {
        if (pEm->Timer1) {
          pEm->Timer1--;
        } else {
          pEm->Timer1 = Rnd() & 0x7f;
          pEm->Timer2 = (Rnd() & 3) ? 1 : 0;
        }
      } else {
        pEm->Timer2 = Joint_move(pEm, Kan, Seq, 0x100);
      }
      break;
    case 3:
      if (pEm->Timer1 == 0) {
        pEm->Timer1 = Joint_move(pEm, Kan, Seq, 0x200);
      }
      if (pEm->At_w) {
        pEm->At_w -= 20;
      }
      if (pEm->At_d) {
        pEm->At_d -= 20;
      }
      if ((pEm->At_w | pEm->At_d) == 0) {
        pEm->At_no = 0;
      }
      break;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
    pKage->Half_x += 8;
    pKage->Half_z += 8;
  }
}

void Pldamege_Em123(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTarg = pEm->pEnemy_ptr;

  if (pTarg->Routine_0 != RT_MOVE) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    pEm->Be_flg |= BE_SWAY_RETURN;
    pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pTarg->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    Player_move(pEm);
  } else {
    (*Pldamage_Em23_tbl[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em23_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ofs;
  ENEMY_WORK *pTarg;
  short Px;
  short Pz;

  pTarg = pEm->pEnemy_ptr;
  Ofs = pEm->Routine_3 ? 0 : ANG_180;
  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 4, 0, 3, 0);
        Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      } else {
        SET_MOTION(pEm, 0, 0, 3, 0);
        Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      Sway_set(pEm, 300, 60, pEm->Slope);
      pEm->Routine_2++;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      Px = pEm->Pos_x;
      Pz = pEm->Pos_z;
      Goto01(pEm, pTarg->Cdir_y + Ofs, 300);
      pEm->Cdir_y += Ofs;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= Ofs;
      if (Joint_move2(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
      }
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Px)) >> 2;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Pz)) >> 2;
      break;
    case 2:
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 5, 0, 7, 0);
      } else {
        SET_MOTION(pEm, 1, 0, 7, 0);
      }
      Rumble_pulse(3, 10);
      Rumble_set(3, 200, 14);
      Rumble_pulse(7, 15);
      Rumble_set(3, 250, 19);
      Rumble_pulse(3, 20);
      Rumble_set(3, 210, 24);
      Rumble_pulse(3, 25);
      Rumble_set(3, 150, 29);
      pEm->Routine_2++;
    case 3:
      Px = pEm->Pos_x;
      Pz = pEm->Pos_z;
      pEm->Cdir_y += Ofs;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= Ofs;
      if (Joint_move2(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
        Rumble_pulse(3, 10);
        Rumble_set(3, 200, 14);
        Rumble_pulse(7, 15);
        Rumble_set(3, 150, 19);
        Rumble_pulse(3, 20);
      }
      if (Gacha_ch() && Joint_move2(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
        Rumble_pulse(3, 10);
        Rumble_set(3, 200, 14);
        Rumble_pulse(7, 15);
        Rumble_set(3, 150, 19);
        Rumble_pulse(3, 20);
      }
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Px)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Pz)) >> 3;
      break;
    case 4:
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 6, 0, 7, 0);
        pEm->Be_flg |= BE_SWAY_RETURN;
      } else {
        SET_MOTION(pEm, 2, 0, 7, 0);
        pEm->Be_flg |= BE_SWAY_RETURN;
      }
      pEm->Neck_flg &= ~NECK_FORWARD;
      pEm->Routine_2++;
    case 5:
      if (pEm->Move_cnt == 24) {
        pEm->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
        pTarg->Be_flg &= ~(BE_GRAB | BE_NO_PUSH);
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

void Em23_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ofs;
  ENEMY_WORK *pTarg;

  pTarg = pEm->pEnemy_ptr;
  Ofs = pEm->Routine_3 ? 0 : ANG_180;
  switch (pEm->Routine_2) {
    case 0:
      Sway_set(pEm, 300, 60, pEm->Slope);
      if (pEm->Routine_3) {
        SET_MOTION(pEm, 9, 0, 7, 0);
        Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      } else {
        SET_MOTION(pEm, 8, 0, 7, 0);
        Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Routine_2++;
    case 1:
      Goto01(pEm, pTarg->Cdir_y + Ofs, 300);
      pEm->Cdir_y += Ofs;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= Ofs;
      if (Joint_move2(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_EM_DAMAGE, 0, 2, pEm->Routine_3);
      }
  }
}

void Em23_pldm02(ENEMY_WORK *pEm) {
}

void Pldie_Em123(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em23_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em23_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ofs;
  ENEMY_WORK *pTarg;

  pTarg = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      G.System_flg |= SYS_PL_DEAD;
      G.System_flg |= SYS_EM_KILL;
      if (Cdir_ck(pEm, pTarg)) {
        SET_MOTION(pEm, 7, 0, 0xF, 0);
        pEm->Routine_3 = 1;
      } else {
        SET_MOTION(pEm, 3, 0, 0xF, 0);
        pEm->Routine_3 = 0;
      }
      Rumble_pulse(5, 12);
      Rumble_set(3, 250, 14);
      Rumble_pulse(7, 25);
      Rumble_set(3, 250, 29);
      Rumble_pulse(3, 30);
      Rumble_set(3, 210, 34);
      Rumble_pulse(3, 35);
      Rumble_set(3, 150, 39);
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Routine_2++;
    case 1:
      Ofs = pEm->Routine_3 ? 0 : ANG_180;
      pEm->Cdir_y += Ofs;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= Ofs;
      if (Joint_move2(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2++;
      }
      if (pEm->Move_cnt == 55) {
        Snd_se_stad(0x10003, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em23_egg_lay(ENEMY_WORK *pEm) {
  ENEMY_WORK *pE;
  ENEMY_WORK **ppE;
  SVECTOR Sv;

  ppE = G.pEnemy;
  ppE = Em23_egg_search(ppE);
  if (ppE != NULL) {
    pE = *ppE;
    Sv.vx = -250;
    Sv.vz = 0;
    Rot_vector(pEm->Cdir_y, &Sv, &Sv);
    pE->Pos_x = pE->Old_x = pEm->Pos_x + Sv.vx;
    pE->Pos_y = pE->Old_x = pEm->Pos_y;
    pE->Pos_z = pE->Old_x = pEm->Pos_z + Sv.vz;
    pE->Ground = pEm->Ground;
    pE->nFloor = pEm->nFloor;
    pE->Type = TYPE_SCE | TYPE_NO_TARGET | EM27_TYPE_EGG;
    SET_ROUTINE(pE, EM27_RT_EGG, 0, 0, 0);
    pE->Be_flg = BE_BLOOD(1) | BE_NO_OBA | BE_NO_OMA | BE_ACTIVE;
  }
}

ENEMY_WORK **Em23_egg_search(ENEMY_WORK **ppE) {
  ENEMY_WORK *pE;

  do {
    ppE++;
    pE = *ppE;
    if (pE->Id == EM_DD_EGG && pE->Type == (TYPE_SCE | TYPE_NO_TARGET)) {
      return ppE;
    }
  } while (ppE != G.pEnemy_end);
  return 0;
}
