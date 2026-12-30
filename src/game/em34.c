#include "types.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "byteorder.h"
#include "em_func.h"
#include "sys_flg.h"
#include "esp.h"
#include "esp_work.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sca.h"
#include "mojidisp.h"
#include "root_ck.h"
#include "md_sub.h"
#include "om.h"
#include "spl_auto.h"
#include "item_id.h"
#include "em_id.h"

/* em34: a Nemesis form (ID_TUISEKI*). */

typedef void (*EM34_FN)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
typedef void (*EM34_BR)(ENEMY_WORK *pEm);

/* ENEMY_WORK.Free of em34. Offsets are from the start of ENEMY_WORK. */
typedef struct EM34_FREE {
  uchar Punch_timer;     /* 0x1CC */
  uchar Wound_flg;       /* 0x1CD: bit 2: the life-400 knockdown has been done */
  uchar Grab_cnt;        /* 0x1CE: count-down per grab; at 0 the grab is the 1.13 variant */
  char Rocket_num;       /* 0x1CF */
  ushort Flg;            /* 0x1D0: EM34_FLG_* */
  uchar Grab_timer;      /* 0x1D2 */
  uchar Dodge_timer;     /* 0x1D3 */
  short Aim_twist;       /* 0x1D4: upper-body turn toward the target while aiming (part 1, the shot) */
  short Aim_twist_spd;   /* 0x1D6: added to Aim_twist each tick */
  uchar Head_mode;       /* 0x1D8 */
  char Head_cnt;         /* 0x1D9 */
  char Head_sign;        /* 0x1DA */
  char Head_dir;         /* 0x1DB */
  uchar Rocket_timer;    /* 0x1DC: count-down; no rocket (mv0a) while set */
  uchar Target_timer;    /* 0x1DD: count-down; at 0 the target is the player again */
  uchar Unseen_timer;    /* 0x1DE: count-down; no run at an unseen player while set */
  char Punch_cnt;        /* 0x1DF: punches left before a rocket instead */
  short Fire_timer;      /* 0x1E0: Type 3: count-down; at 0 part 6 flares up */
  uchar pad1E2[2];       /* 0x1E2 */
  ENEMY_WORK *pTarget_pl; /* 0x1E4 */
  ENEMY_WORK *pSyo;      /* 0x1E8: his tentacle (EM_TUISEKI_SYO, EM_TUISEKI12_SYO), 0 if none */
  ushort At_em_cnt;      /* 0x1EC: ticks with At_em_no set (touched); over 60 he punches */
  uchar Run_timer;       /* 0x1EE: count-down; no run (1.2) while set */
  uchar Sub_near_cnt;    /* 0x1EF: ticks the partner has been nearer than the player; past 150 he goes for the partner */
} EM34_FREE;

#define EM34_FP(pEm) ((EM34_FREE *)(pEm)->Free)

/* PARTS_W.Free of the launcher he throws away (part 17, Em34_launcher_drop). */
typedef struct EM34_LAUNCHER_FREE {
  uchar Step;            /* 0x74: 1 thrown, 2 falling, 3 sliding, 4 at rest */
  uchar pad75;           /* 0x75 */
  short Dir_y;           /* 0x76: the way it moves */
  short Cnt;             /* 0x78: bounces left, then ticks spent sliding */
  short Spd;             /* 0x7A: fall speed, then sliding speed */
} EM34_LAUNCHER_FREE;

#define EM34_LAUNCHER_FP(pP) ((EM34_LAUNCHER_FREE *)(pP)->Free)

/* EM34_FREE.Flg bits */
#define EM34_FLG_NO_FLINCH 0x1         /* in a move a hit does not stop: Em34_Damage puts the move back */
#define EM34_FLG_NO_DIE 0x2            /* a killing hit leaves him at life 0 in his move; no wound knockdown */
#define EM34_FLG_LAUNCHER_THROWN 0x4   /* the launcher has left his hand (Em34_mv0c); Em34_launcher_drop moves it */
#define EM34_FLG_AIM_TURN 0x8          /* the rocket aim twist passed its limit: he turns his whole body */
#define EM34_FLG_AIMED 0x10            /* one aim of this volley done: the next aims take the full time */
#define EM34_FLG_DOWN 0x20             /* knocked down by the wound (Em34_dm5d) until he is up again (Em34_mv0f) */
#define EM34_FLG_DODGE 0x40            /* Em34_dodge_ck saw the player fire: the br sends him to the leap (mv10) */
#define EM34_FLG_WOUNDED 0x80          /* life fell below 400 once: punches and grabs skip their wind-up, he bleeds */
#define EM34_FLG_TARGET_SUB 0x100      /* he is after the partner, until Target_timer runs out */
#define EM34_FLG_LAUNCHER_LANDED 0x200 /* the thrown launcher is on the floor */
#define EM34_FLG_RUN_GRAB 0x400        /* the grab starts mid-motion and keeps his speed */
#define EM34_FLG_BLOCKED_PUNCH 0x800   /* a punch begun after a work kept touching him (At_em_cnt); never cut short */
#define EM34_FLG_THROWING 0x1000       /* throwing the launcher away (Em34_mv0c) */

#define EM34_HIT_W (*(PL_HIT *)Em34_dodge_hit)

void Em34_dodge_ck(ENEMY_WORK *);
void Em34_head_jerk(ENEMY_WORK *);
void Em34_launcher_drop(ENEMY_WORK *);
void Em34_wound_bleed(ENEMY_WORK *);
void Em34_type3_bleed(ENEMY_WORK *);
void Em34_foot_lock(ENEMY_WORK *, ulong, long);
void Em34_dm_fire(ENEMY_WORK *);
void Em34_dm_freeze(ENEMY_WORK *);
void Em34_dm_acid(ENEMY_WORK *);
void Em34_set_blood(ENEMY_WORK *);
void Em34_Scenario(ENEMY_WORK *, ulong, ulong);
void Em34_Init(ENEMY_WORK *, ulong, ulong);
void Em34_Move(ENEMY_WORK *, ulong, ulong);
void Em34_Damage(ENEMY_WORK *, ulong, ulong);
void Em34_Die(ENEMY_WORK *, ulong, ulong);
void Em34_Dead(ENEMY_WORK *);
void Em34_move_type00(ENEMY_WORK *, ulong, ulong);
void Em34_move_type01(ENEMY_WORK *, ulong, ulong);
void Em34_move(ENEMY_WORK *, ulong, ulong);
void Em34_move_type03(ENEMY_WORK *, ulong, ulong);
void Em34_br00();
void Em34_br01();
void Em34_br02();
void Em34_br03();
void Em34_br04();
void Em34_br05();
void Em34_br06();
void Em34_br07();
void Em34_br08();
void Em34_br09();
void Em34_br0a();
void Em34_br0b();
void Em34_br0c();
void Em34_br0d();
void Em34_br0e();
void Em34_br0f();
void Em34_br10();
void Em34_br11();
void Em34_br12();
void Em34_br13();
void Em34_mv00(ENEMY_WORK *, ulong, ulong);
void Em34_mv01(ENEMY_WORK *, ulong, ulong);
void Em34_mv02(ENEMY_WORK *, ulong, ulong);
void Em34_mv03(ENEMY_WORK *, ulong, ulong);
void Em34_mv04(ENEMY_WORK *, ulong, ulong);
void Em34_mv05(ENEMY_WORK *, ulong, ulong);
void Em34_mv06(ENEMY_WORK *, ulong, ulong);
void Em34_mv07(ENEMY_WORK *, ulong, ulong);
void Em34_mv08(ENEMY_WORK *, ulong, ulong);
void Em34_mv09(ENEMY_WORK *, ulong, ulong);
void Em34_mv0a(ENEMY_WORK *, ulong, ulong);
void Em34_mv0b(ENEMY_WORK *, ulong, ulong);
void Em34_mv0c(ENEMY_WORK *, ulong, ulong);
void Em34_mv0d(ENEMY_WORK *, ulong, ulong);
void Em34_mv0e(ENEMY_WORK *, ulong, ulong);
void Em34_mv0f(ENEMY_WORK *, ulong, ulong);
void Em34_mv10(ENEMY_WORK *, ulong, ulong);
void Em34_mv11(ENEMY_WORK *, ulong, ulong);
void Em34_mv12(ENEMY_WORK *, ulong, ulong);
void Em34_mv13(ENEMY_WORK *, ulong, ulong);
void Em34_br1_01();
void Em34_br1_02();
void Em34_br1_03();
void Em34_br2_00();
void Em34_br2_01();
void Em34_br2_02();
void Em34_br2_03();
void Em34_br3_01();
void Em34_br3_02();
void Em34_br3_03();
void Em34_br4_01(ENEMY_WORK *);
void Em34_dm00(ENEMY_WORK *, ulong, ulong);
void Em34_dm0d(ENEMY_WORK *, ulong, ulong);
void Em34_dm5d(ENEMY_WORK *, ulong, ulong);
void Em34_die00(ENEMY_WORK *, ulong, ulong);
void Em34_sce00(ENEMY_WORK *, ulong, ulong);
void Em34_sce01(ENEMY_WORK *, ulong, ulong);
void Em34_sce02(ENEMY_WORK *, ulong, ulong);
void Em34_sce03(ENEMY_WORK *, ulong, ulong);
void Em34_sce04(ENEMY_WORK *, ulong, ulong);
void Em34_sce05(ENEMY_WORK *, ulong, ulong);
void Em34_sce06(ENEMY_WORK *, ulong, ulong);
void Em34_sce07(ENEMY_WORK *, ulong, ulong);
void Em34_sce08(ENEMY_WORK *, ulong, ulong);
void Em34_sce09(ENEMY_WORK *, ulong, ulong);
void Em34_sce0a(ENEMY_WORK *, ulong, ulong);
void Em34_sce0b(ENEMY_WORK *, ulong, ulong);
void Em34_sce0c(ENEMY_WORK *, ulong, ulong);
void Em34_pldm00(ENEMY_WORK *, ulong, ulong);
void Em34_pldm01(ENEMY_WORK *, ulong, ulong);
void Em34_pldm02(ENEMY_WORK *, ulong, ulong);
void Em34_pldie00();
void Pldamege_Em134(ENEMY_WORK *, ulong, ulong);
void Pldie_Em134(ENEMY_WORK *, ulong, ulong);
void Em134(ENEMY_WORK *);

uchar Em34_dodge_hit[0x10];
extern void *Em34_routine_0[9];
extern EM34_FN Em34_move_type[10];
static EM34_FN Em34_br0[20];
static EM34_FN Em34_mv[20];
static EM34_FN Em34_br1[20];
static EM34_FN Em34_br2[20];
static EM34_FN Em34_br3[20];
extern EM34_FN Em34_br[20];
extern void *Em34_br4[20];
extern OM_HIT_DAT Em34_blast_dat;
extern void *Em34_dm[96];
extern void *Em34_die[93];
extern EM34_FN Em34_sce[13];
extern EM34_FN Pldamage_Em34_tbl[4];
extern short Em34_dodge_mv05[4];
extern short Em34_dodge_mv06_0[4];
extern short Em34_dodge_mv06_1[4];
extern uchar Em34_sa_rate_tbl[0x8];
extern short Em34_dodge_mv11_0[4];
extern short Em34_dodge_mv11_1[4];
extern short Em34_dodge_mv12_0[4];
extern short Em34_dodge_mv12_1[4];
extern EM34_FN Pldie_Em34_tbl[2];
extern short Em34_ground;
extern long Em34_part8_tmd;
extern long Em34_part8_tmd_alt;
extern long Em34_part5_tmd;
extern uchar Em34_part5_tmd_alt[0x8];

void *Em34_routine_0[9] = {Em34_Init, Em34_Move, Em34_Damage, Em34_Die, Em34_Scenario, (void *)0x00000000, (void *)0x00000000, Em34_Dead, (void *)0x00000000};
EM34_FN Em34_move_type[10] = {Em34_move_type00, Em34_move_type01, Em34_move, Em34_move_type03, Em34_move_type00, Em34_move_type01, Em34_move_type00, Em34_move_type01, Em34_move_type00, Em34_move_type01};
static EM34_FN Em34_br0[20] = {Em34_br00, Em34_br01, Em34_br02, Em34_br03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
static EM34_FN Em34_mv[20] = {Em34_mv00, Em34_mv01, Em34_mv02, Em34_mv03, Em34_mv04, Em34_mv05, Em34_mv06, Em34_mv07, Em34_mv08, Em34_mv09, Em34_mv0a, Em34_mv0b, Em34_mv0c, Em34_mv0d, Em34_mv0e, Em34_mv0f, Em34_mv10, Em34_mv11, Em34_mv12, Em34_mv13};
static EM34_FN Em34_br1[20] = {Em34_br00, Em34_br1_01, Em34_br1_02, Em34_br1_03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
static EM34_FN Em34_br2[20] = {Em34_br2_00, Em34_br2_01, Em34_br2_02, Em34_br2_03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
static EM34_FN Em34_br3[20] = {Em34_br2_00, Em34_br3_01, Em34_br3_02, Em34_br3_03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
EM34_FN Em34_br[20] = {Em34_br00, Em34_br01, Em34_br02, Em34_br03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
void *Em34_br4[20] = {Em34_br00, Em34_br4_01, Em34_br1_02, Em34_br1_03, Em34_br04, Em34_br05, Em34_br06, Em34_br07, Em34_br08, Em34_br09, Em34_br0a, Em34_br0b, Em34_br0c, Em34_br0d, Em34_br0e, Em34_br0f, Em34_br10, Em34_br11, Em34_br12, Em34_br13};
OM_HIT_DAT Em34_blast_dat = {0x40, 4, 500, -500, 5, 5, 0, 0, 0, 500, 500, 60};
uchar Em34_part5_tmd_alt[0x8];
long Em34_part5_tmd;
long Em34_part8_tmd_alt;
long Em34_part8_tmd;
short Em34_ground;

void Em134(ENEMY_WORK *pEm) {
  SVECTOR Pos;
  SVECTOR Sv;
  long *pPos;
  ENEMY_WORK *pPl;
  GAME_WORK *pG;
  PARTS_W *pP;

  pG = &G;
  pPl = (ENEMY_WORK *)pG->Player;
  G.Room_enemy_flg &= ~0xff;
  pPos = &pPl->Pos_x;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    if ((long)(pEm->L_spl & 0x3fffffff) < (long)pEm->L_pl >> 1) {
      EM34_FP(pEm)->Flg |= EM34_FLG_TARGET_SUB;
      EM34_FP(pEm)->Target_timer = 60;
      EM34_FP(pEm)->pTarget_pl = pG->pEnemy[1];
    }
    if ((long)(pEm->L_spl & 0x3fffffff) < (long)pEm->L_pl) {
      EM34_FP(pEm)->Sub_near_cnt++;
      if (EM34_FP(pEm)->Sub_near_cnt > 150) {
        EM34_FP(pEm)->Flg |= EM34_FLG_TARGET_SUB;
        EM34_FP(pEm)->Target_timer = 60;
        EM34_FP(pEm)->pTarget_pl = pG->pEnemy[1];
      }
      if (EM34_FP(pEm)->Sub_near_cnt > 60 && (long)pEm->L_pl < 3500) {
        EM34_FP(pEm)->Flg |= EM34_FLG_TARGET_SUB;
        EM34_FP(pEm)->Target_timer = 90;
        EM34_FP(pEm)->pTarget_pl = pG->pEnemy[1];
      }
    } else {
      EM34_FP(pEm)->Sub_near_cnt = 0;
    }
  } else {
    EM34_FP(pEm)->pTarget_pl = PL;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_TARGET_SUB) {
    pPos = &pG->pEnemy[1]->Pos_x;
    G.Room_enemy_flg |= ROOM_EM34_TARGET_SUB;
  }
  Root_ck(pEm, (VECTOR *)pPos, 0, 0);
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  Em34_dodge_ck(pEm);
  ((EM34_FN)Em34_routine_0[pEm->Routine_0])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Em34_head_jerk(pEm);
  Em34_launcher_drop(pEm);
  Em34_wound_bleed(pEm);
  Em34_type3_bleed(pEm);
  if (pEm->Be_flg & BE_COAT) {
    if (pEm->Coat_z > 0) {
      pEm->Coat_z -= 24;
      if (pEm->Coat_z < 0) {
        pEm->Coat_z = 0;
      }
    }
    if (pEm->Coat_x > 0) {
      pEm->Coat_x -= 24;
      if (pEm->Coat_x < 0) {
        pEm->Coat_x = 0;
      }
    }
    if (pEm->Coat_z < 0) {
      pEm->Coat_z += 24;
      if (pEm->Coat_z > 0) {
        pEm->Coat_z = 0;
      }
    }
    if (pEm->Coat_x < 0) {
      pEm->Coat_x += 24;
      if (pEm->Coat_x > 0) {
        pEm->Coat_x = 0;
      }
    }
    if (pEm->Coat_x == 0 && pEm->Coat_z == 0) {
      pEm->Be_flg &= ~BE_COAT;
      pP = &pEm->pSin_parts_ptr[1];
      pP->Be_flg2 &= ~BE2_COAT_LIT;
      pP = &pEm->pSin_parts_ptr[9];
      pP->Be_flg2 &= ~BE2_COAT_LIT;
    }
  }
  if (EM34_FP(pEm)->Punch_timer) {
    EM34_FP(pEm)->Punch_timer--;
  }
  if (EM34_FP(pEm)->Grab_timer) {
    EM34_FP(pEm)->Grab_timer--;
  }
  if (EM34_FP(pEm)->Rocket_timer) {
    EM34_FP(pEm)->Rocket_timer--;
  }
  if (EM34_FP(pEm)->Unseen_timer) {
    EM34_FP(pEm)->Unseen_timer--;
  }
  if (EM34_FP(pEm)->Run_timer) {
    EM34_FP(pEm)->Run_timer--;
  }
  if (G.Status_flg & STAT_SUB_PLAYER) {
    if (EM34_FP(pEm)->Punch_timer) {
      EM34_FP(pEm)->Punch_timer--;
    }
    if (EM34_FP(pEm)->Rocket_timer) {
      EM34_FP(pEm)->Rocket_timer--;
    }
    if (EM34_FP(pEm)->Unseen_timer) {
      EM34_FP(pEm)->Unseen_timer--;
    }
  }
  if (EM34_FP(pEm)->Target_timer) {
    EM34_FP(pEm)->Target_timer--;
    if (EM34_FP(pEm)->Target_timer == 0) {
      EM34_FP(pEm)->Flg &= ~EM34_FLG_TARGET_SUB;
      EM34_FP(pEm)->pTarget_pl = PL;
    }
  }
  if (pEm->At_em_no != 0xff) {
    EM34_FP(pEm)->At_em_cnt++;
    if (pEm->At_em_no > 1) {
      EM34_FP(pEm)->At_em_cnt++;
    }
  } else {
    EM34_FP(pEm)->At_em_cnt = 0;
  }
  if (pEm->Water && (Get_le16(pEm->pNow_seq) & 0xf000) == 0x2000) {
    pP = pEm->pSin_parts_ptr;
    Pos.vx = pP->Workm.t[0];
    Pos.vy = pEm->Water;
    Pos.vz = pP->Workm.t[2];
    Sv.vx = ANG_90;
    Sv.vy = 0;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Pos, &Sv);
  }
  Em_hit_y_set(pEm, 0xfe700002, 0x190000c);
  pEm->pEnemy_ptr = pPl;
  Rot_neck_em(pEm, pEm->Cdir_y);
  Em_seq_sound(pEm);
}

void Em34_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;
  GAME_WORK *pG;
  ulong i;
  PARTS_W *pS;
  ENEMY_WORK **ppE;
  ENEMY_WORK *pE;

  pP = pEm->pSin_parts_ptr;
  pG = &G;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Damage_cnt = 0;
  pEm->Status_flg |= ACT_HALF_BLAST;
  G.Status_flg |= STAT_NO_HEAD_BOMB;
  EM34_FP(pEm)->Punch_timer = 60;
  EM34_FP(pEm)->Wound_flg = 0;
  EM34_FP(pEm)->Grab_cnt = 3;
  EM34_FP(pEm)->Flg = 0;
  EM34_FP(pEm)->Grab_timer = 60;
  EM34_FP(pEm)->Dodge_timer = 0;
  EM34_FP(pEm)->pTarget_pl = PL;
  EM34_FP(pEm)->Target_timer = 0;
  EM34_FP(pEm)->Unseen_timer = 120;
  EM34_FP(pEm)->At_em_cnt = 0;
  EM34_FP(pEm)->Punch_cnt = (Rnd() & 1) + 3;
  EM34_FP(pEm)->Fire_timer = 0;
  EM34_FP(pEm)->Head_mode = 0;
  EM34_FP(pEm)->Head_cnt = 0;
  EM34_FP(pEm)->Head_sign = 0;
  EM34_FP(pEm)->Rocket_num = 5;
  EM34_FP(pEm)->Rocket_timer = 230;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x3840320, 0, pEm->pSin_parts_ptr->Workm.t);
  ((EM_ATD *)&pEm->At_no)->pEm = pEm;
  ((EM_ATD *)&pEm->At_no)->At_d = ((EM_ATD *)&pEm->At_no)->At_w = 800;
  ((EM_ATD *)&pEm->At_no)->At_h = 3500;
  ((EM_ATD *)&pEm->At_no)->Ofs_x = 0;
  ((EM_ATD *)&pEm->At_no)->Ofs_z = 0;
  ((EM_ATD *)&pEm->At_no)->Ofs_y = 0;
  ((EM_ATD *)&pEm->At_no)->At_flg = 0;
  ((EM_ATD *)&pEm->At_no)->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 2000;
  pEm->Hit_top = -1300;
  pEm->Hit_rate0 = 120;
  pEm->Hit_rate1 = 200;
  pEm->Hit_r = 600;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr + 2;
  pEm->Neck_no = 2;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 96;
  NECK_FP(pP)->Add_dir_z = 96;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  pEm->Max_life = pEm->Life = 800;
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = 600;
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 100;
    pEm->Life += 100;
  }
  pP = pEm->pSin_parts_ptr + 16;
  pS = pEm->pSin_parts_ptr + 5;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = 11;
  pP->Pos_y = 100;
  pP->Pos_z = -20;
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  RotMatrix(&Sv, (MATRIX *)pP->M);
  pP->Be_flg = 0;
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0x1000;
  pP->Size_y = 0x1000;
  pP->Size_z = 0;
  pP->Poly_rgb = 0xa02040;
  if (G.Status_flg & STAT_TUISEKI) {
    pEm->Life = G.Tuiseki_life;
    pEm->Type |= G.Tuiseki_type;
    i = 12;
    do {
      *(ulong *)&pEm->Free[(i - 1) << 2] = G.Tuiseki_free[i - 1];
    } while (--i);
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    EM34_FP(pEm)->Run_timer = (Rnd() & 0x1f) + 30;
    if ((Rnd() >> (Rnd() & 3)) & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM34_FP(pEm)->Run_timer = (Rnd() & 0x1f) + 150;
    }
  }
  EM34_FP(pEm)->Flg &= EM34_FLG_WOUNDED;
  EM34_FP(pEm)->Dodge_timer = 0;
  EM34_FP(pEm)->pTarget_pl = PL;
  EM34_FP(pEm)->Target_timer = 0;
  EM34_FP(pEm)->At_em_cnt = 0;
  EM34_FP(pEm)->Punch_cnt = (Rnd() & 1) + 3;
  EM34_FP(pEm)->Head_mode = 0;
  EM34_FP(pEm)->Head_cnt = 0;
  EM34_FP(pEm)->Head_sign = 0;
  EM34_FP(pEm)->Rocket_timer = 30;
  EM34_FP(pEm)->Sub_near_cnt = 0;
  pP = pEm->pSin_parts_ptr + 17;
  pS = pEm->pSin_parts_ptr + 8;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = 0;
  pP->Pos_y = 0;
  pP->Pos_z = 0;
  Sv.vx = -114;
  Sv.vy = 0;
  Sv.vz = 114;
  RotMatrix(&Sv, (MATRIX *)pP->M);
  if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
    pP->Be_flg = 0;
  }
  *(ulong *)Em34_part5_tmd_alt = (ulong)pEm->pTex;
  Em34_part8_tmd_alt = (long)(pEm->pTex + 0x18);
  pP = pEm->pSin_parts_ptr + 5;
  Em34_part5_tmd = pP->pTmd;
  pP->pTmd = *(ulong *)Em34_part5_tmd_alt;
  pP = pEm->pSin_parts_ptr + 8;
  Em34_part8_tmd = pP->pTmd;
  pP->pTmd = Em34_part8_tmd_alt;
  if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER)) {
    pP->pTmd = Em34_part8_tmd;
  }
  EM34_FP(pEm)->pSyo = 0;
  ppE = &pG->pEnemy[2];
  do {
    pE = *ppE;
    if (pE->Id == EM_TUISEKI_SYO) {
      EM34_FP(pEm)->pSyo = pE;
    }
    if (pE->Id == EM_TUISEKI12_SYO) {
      EM34_FP(pEm)->pSyo = pE;
    }
    ppE++;
  } while (ppE != pG->pEnemy_end);
  if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_BURNT) {
    pP = pEm->pSin_parts_ptr + 1;
    Md_tex_change((struct MD_OBJ *)pP->pTmd, 1, 1, 0, 0);
    pP = pEm->pSin_parts_ptr + 2;
    Md_tex_change((struct MD_OBJ *)pP->pTmd, 4, 4, 0, 0);
    pP = pEm->pSin_parts_ptr + 6;
    Md_tex_change((struct MD_OBJ *)pP->pTmd, 1, 1, 0, 0);
  }
  SET_MOTION(pEm, 0, 0, 0, 0);
  if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_RECOIL) {
  }
  if ((pEm->Type & TYPE_KIND_MASK) == 4) {
  }
  if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 0x13, 0, 0);
    pEm->Type &= ~TYPE_KIND_MASK;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  G.pPldamage_Em[pEm->Id - 0x10] = (void (*)())Pldamege_Em134;
  G.pPldie_Em[pEm->Id - 0x10] = (void (*)())Pldie_Em134;
}

void Em34_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em34_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em34_move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(G.Status_flg & STAT_SUB_PLAYER)) {
    (*(EM34_BR)Em34_br0[pEm->Routine_1])(pEm);
  } else {
    (*(EM34_BR)Em34_br2[pEm->Routine_1])(pEm);
  }
  (*Em34_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em34_move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(G.Status_flg & STAT_SUB_PLAYER)) {
    (*(EM34_BR)Em34_br1[pEm->Routine_1])(pEm);
  } else {
    (*(EM34_BR)Em34_br3[pEm->Routine_1])(pEm);
  }
  (*Em34_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em34_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*(EM34_BR)Em34_br[pEm->Routine_1])(pEm);
  (*Em34_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em34_move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR Sv;

  Print_mode_set(1, 0, 0);
  Print8(64, 128, "F = %d", EM34_FP(pEm)->Fire_timer);
  if (EM34_FP(pEm)->Fire_timer != 0) {
    EM34_FP(pEm)->Fire_timer--;
    if (EM34_FP(pEm)->Fire_timer == 0) {
      pP = pEm->pSin_parts_ptr + 6;
      Esp_kill(5, &pP->Workm);
      Esp_kill(0x1203, &pP->Workm);
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      Sv.vy = 300;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 1;
      Esp_kill(5, &pP->Workm);
      Sv.vx = 100;
      Sv.vy = -400;
      Sv.vz = 300;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, 0);
      Sv.vx = -100;
      Sv.vy = -300;
      Sv.vz = 300;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, 0);
    }
  }
  (*(EM34_BR)Em34_br4[pEm->Routine_1])(pEm);
  (*Em34_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

short Em34_dodge_mv05[4] = {1500, 0, 1000, 1000};
short Em34_dodge_mv06_0[4] = {1500, 500, 800, 500};
short Em34_dodge_mv06_1[4] = {1500, -500, 800, 500};
uchar Em34_sa_rate_tbl[0x8] = {0x00, 0x40, 0x80, 0xC0, 0xFF, 0xC0, 0x80, 0x40};
short Em34_dodge_mv11_0[4] = {2000, 1000, 2000, 1000};
short Em34_dodge_mv11_1[4] = {2000, -1000, 2000, 1000};
short Em34_dodge_mv12_0[4] = {1500, 500, 1500, 500};
short Em34_dodge_mv12_1[4] = {1500, -500, 1500, 500};
EM34_FN Pldie_Em34_tbl[2] = {Em34_pldie00, Em34_pldie00};

void Em34_br00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  if (LL < 3000 && Dir) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (pEm->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em34_br2_00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  short Dir;
  ulong LL;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  if (LL < 3000 && Dir) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (!Dir && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em34_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  if (LL > 8000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Run_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    if (Rnd() & 1 && !EM34_FP(pEm)->Rocket_timer) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      return;
    }
  }
  if (!EM34_FP(pEm)->Rocket_timer && LL > 5000 && !Dir0 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
  }
  if (EM34_FP(pEm)->At_em_cnt > 60) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg |= EM34_FLG_BLOCKED_PUNCH;
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
    if (EM34_FP(pEm)->Punch_cnt < 0) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      EM34_FP(pEm)->Punch_cnt = (Rnd() & 1) + 2;
    }
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && pPl->Be_flg & BE_DODGE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (pEm->nFloor + 1 == pPl->nFloor && EM34_FP(pEm)->Punch_timer < 5 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
    EM34_FP(pEm)->Punch_cnt = (Rnd() & 1) + 2;
  }
}

void Em34_br1_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir0;
  short Dir2;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  if (LL > 8000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Run_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL > 2500 && !(pEm->Status_flg & ACT_SEE_PL) && !EM34_FP(pEm)->Unseen_timer && !EM34_FP(pEm)->Run_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if ((pPl->Type & PL_TYPE_WEAPON_MASK) < ITEM_G_LAUNCHER_GRENADE &&
      (pPl->Type & PL_TYPE_WEAPON_MASK) > ITEM_G_LAUNCHER_FREEZE && LL > 4000 &&
      !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Unseen_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (EM34_FP(pEm)->At_em_cnt > 60) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg |= EM34_FLG_BLOCKED_PUNCH;
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->Pos_y == pPl->Pos_y && !(pPl->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
    }
    if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
    }
    if (LL < 2000 && !Dir1 && pPl->Routine_0 == RT_EM_DAMAGE && pPl->Damage_no) {
      SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
  if ((!EM34_FP(pEm)->Punch_timer || !EM34_FP(pEm)->Grab_timer) && pPl->Be_flg & BE_DODGE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (pEm->nFloor + 1 == pPl->nFloor && EM34_FP(pEm)->Punch_timer < 5 && !Dir0 && LL < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br4_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir0;
  short Dir2;
  short Dir3;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 212);
  if (LL > 8000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL > 2500 && !(pEm->Status_flg & ACT_SEE_PL) && !EM34_FP(pEm)->Unseen_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if ((pPl->Type & PL_TYPE_WEAPON_MASK) < ITEM_G_LAUNCHER_GRENADE &&
      (pPl->Type & PL_TYPE_WEAPON_MASK) > ITEM_G_LAUNCHER_FREEZE && LL > 4000 &&
      !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Unseen_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->Pos_y == pPl->Pos_y && !(pPl->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (!EM34_FP(pEm)->Punch_timer && LL < 3000 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 0x11, 0, 0);
    }
    if ((!EM34_FP(pEm)->Punch_timer || pPl->Routine_1 == PL_MV_WEAPON) && LL > 3000 && !Dir3 && LL < 5500 &&
        !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
    }
    if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
    }
    if (LL < 2000 && !Dir1 && pPl->Routine_0 == RT_EM_DAMAGE) {
      SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
  if ((!EM34_FP(pEm)->Punch_timer || !EM34_FP(pEm)->Grab_timer) && pPl->Be_flg & BE_DODGE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br2_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_135);
  if (LL > 8000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Run_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    if (Rnd() & 1 && !EM34_FP(pEm)->Rocket_timer) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      return;
    }
  }
  if (!EM34_FP(pEm)->Rocket_timer && LL > 5000 && !Dir0 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && pTg->Be_flg & BE_DODGE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br3_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir1;
  short Dir0;
  short Dir2;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_135);
  if (LL > 4000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL && !EM34_FP(pEm)->Run_timer) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (pEm->Pos_y == pTg->Pos_y && !(pTg->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
    }
    if (pTg == PL) {
      if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pTg->Damage_cnt) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
      }
      if (LL < 2000 && !Dir1 && pTg->Routine_0 == RT_EM_DAMAGE && pTg->Damage_no) {
        SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
      }
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 0x10, 0, 0);
  }
  if ((!EM34_FP(pEm)->Punch_timer || !EM34_FP(pEm)->Grab_timer) && pTg->Be_flg & BE_DODGE_AIM) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer0 = 150;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= pEm->Hokan_flg * (pEm->Spd_x - Spd) >> 5;
      if (!pEm->Timer2) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
        if ((long)pEm->L_pl < 3000) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
        }
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -32);
        pEm->Timer2--;
      }
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 100) {
          pEm->Timer2 = 30;
          pEm->Cdir_y += 64 - (Rnd() & 1) * 120;
          pEm->Timer0 = 150;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
      break;
    case 2:
      SET_MOTION(pEm, 2, 0, 0x1F, 0);
      pEm->Routine_2 = 3;
    case 3:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      if ((long)pEm->L_pl < 3000) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      }
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  if (LL < 2000 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3500 && !Dir1 && !EM34_FP(pEm)->Punch_timer && pEm->Timer3) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (EM34_FP(pEm)->At_em_cnt > 60) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg |= EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br1_02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  if (LL < 1300 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3500 && !Dir1 && !EM34_FP(pEm)->Punch_timer && pEm->Timer3) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (pEm->Pos_y == pPl->Pos_y && !(pPl->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      EM34_FP(pEm)->Flg |= EM34_FLG_RUN_GRAB;
      EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
      if (pPl->Be_flg & BE_DODGE_AIM) {
        SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
      }
    }
    if (LL < 2000 && !Dir1 && pPl->Routine_0 == RT_EM_DAMAGE && pPl->Damage_no) {
      SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
  if (EM34_FP(pEm)->At_em_cnt > 60) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg |= EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br2_02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir0;
  short Dir1;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_45);
  if (LL < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3500 && !Dir1 && !EM34_FP(pEm)->Punch_timer && pEm->Timer3) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em34_br3_02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir0;
  short Dir1;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_45);
  if (LL < 1300) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3500 && !Dir1 && !EM34_FP(pEm)->Punch_timer && pEm->Timer3) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (pEm->Pos_y == pTg->Pos_y && !(pTg->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (pTg == PL) {
      if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pTg->Damage_cnt) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
      }
      if (LL < 2000 && !Dir1 && pTg->Routine_0 == RT_EM_DAMAGE && pTg->Damage_no) {
        SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
      }
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl0[8] = {0, 1, 1, 0, 1, 0, 1, 1};
  uchar Tbl1[8] = {0, 1, 0, 1, 1, 0, 1, 1};
  short Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 150;
      pEm->Timer3 = Tbl0[Rnd() & 7];
      if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
        pEm->Timer3 = Tbl1[Rnd() & 7];
      }
      EM34_FP(pEm)->Punch_timer = 15;
      EM34_FP(pEm)->Grab_timer = 15;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= pEm->Hokan_flg * (pEm->Spd_x - Spd) >> 3;
      Spd = pEm->Spd_x + 20;
      if (!pEm->Timer2) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 96);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -96);
        pEm->Timer2--;
      }
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 100) {
          pEm->Timer2 = 20;
          pEm->Cdir_y += 96 - (Rnd() & 1) * 192;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
  }
}

void Em34_br03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  if (LL > 3000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      return;
    }
  }
  if (LL > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3000 && Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
    if (EM34_FP(pEm)->Punch_cnt < 0) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      EM34_FP(pEm)->Punch_cnt = (Rnd() & 1) + 2;
    }
  }
}

void Em34_br1_03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  if (LL > 3000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3000 && Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (pEm->Pos_y == pPl->Pos_y && !(pPl->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
    }
    if (LL < 2000 && !Dir1 && pPl->Routine_0 == RT_EM_DAMAGE && pPl->Damage_no) {
      SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br2_03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir0;
  short Dir1;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  if (LL > 3000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      return;
    }
  }
  if (LL > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3000 && Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_br3_03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  ulong LL;
  short Dir0;
  short Dir1;

  pTg = EM34_FP(pEm)->pTarget_pl;
  LL = pEm->L_pl;
  if (pTg == G.pEnemy[1]) {
    LL = pEm->L_spl & 0x3FFFFFFF;
  }
  Dir0 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_90);
  if (LL > 3000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3000 && Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (pEm->Pos_y == pTg->Pos_y && !(pTg->Sca_info & SCAF_STAIRS) && !(pEm->Sca_info & SCAF_STAIRS)) {
    if (pTg == PL) {
      if (!EM34_FP(pEm)->Grab_timer && LL < 1500 && !Dir1 && !pTg->Damage_cnt) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_RUN_GRAB;
      }
      if (LL < 2000 && !Dir1 && pTg->Routine_0 == RT_EM_DAMAGE && pTg->Damage_no) {
        SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
      }
    }
    if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
    }
  } else if (!EM34_FP(pEm)->Punch_timer && LL < 1500 && !Dir0) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    EM34_FP(pEm)->Flg &= ~EM34_FLG_BLOCKED_PUNCH;
  }
}

void Em34_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 120;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 5;
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if ((Rnd() & 3) == 1) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
      }
  }
}

void Em34_br04(void) {
}

void Em34_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg = EM34_FP(pEm)->pTarget_pl;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x11, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      EM34_FP(pEm)->Flg |= (EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      Snd_se_enem(1, pEm);
    case 1:
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, -32);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Cdir_y += ANG_180;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        EM34_FP(pEm)->Flg &= ~(EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE);
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      if (pEm->Move_cnt == 10) {
        pEm->Neck_flg |= NECK_FORWARD;
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br05(void) {
}

void Em34_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Blast_at_ck_em();
  int Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
  GAME_WORK *pG = &G;
  ENEMY_WORK *pTg = EM34_FP(pEm)->pTarget_pl;
  ENEMY_WORK *pPl = (ENEMY_WORK *)pG->Player;
  ENEMY_WORK *pSpl = pG->pEnemy[1];
  MATRIX M;
  OM_ESP_SET W;
  SVECTOR Sv;
  uchar Tbl0[8] = {0, 1, 2, 3, 2, 0, 1, 3};
  uchar Tbl1[8] = {0, 1, 2, 1, 2, 0, 1, 2};
  long L;
  long Hit;
  short Dir;
  PARTS_W *pP;

  L = pEm->L_pl;
  if (pTg == pSpl) {
    L = pEm->L_spl & 0x3FFFFFFF;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 7, 0);
      pP = &pEm->pSin_parts_ptr[5];
      pP->pTmd = Em34_part5_tmd;
      pEm->Timer3 = 0;
      if (pPl->Pos_y > pEm->Pos_y || (Rnd() & 1) || pPl->Be_flg & BE_DODGE_AIM) {
        SET_MOTION(pEm, 8, 0, 7, 0);
        pEm->Timer3 = 3;
        pP = &pEm->pSin_parts_ptr[5];
        pP->pTmd = *(ulong *)Em34_part5_tmd_alt;
        if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
          pP = &pEm->pSin_parts_ptr[8];
          pP->pTmd = Em34_part8_tmd;
        }
      }
      if (pEm->nFloor + 1 == pPl->nFloor) {
        SET_MOTION(pEm, 7, 0, 7, 0);
        pP = &pEm->pSin_parts_ptr[5];
        pP->pTmd = Em34_part5_tmd;
        pEm->Timer3 = 0;
        if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
          pP = &pEm->pSin_parts_ptr[8];
          pP->pTmd = Em34_part8_tmd_alt;
        }
      }
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = &pEm->pSin_parts_ptr[2];
      NECK_FP(pP)->N_rot_y = 0;
      if (EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) {
        pEm->Move_cnt = 3;
        Spd_get_hokan(pEm, Kan, Seq, 0);
        Joint_move(pEm, Kan, Seq, 0x200);
        pEm->Move_cnt = 4;
        Spd_get_hokan(pEm, Kan, Seq, 0);
        pEm->Move_cnt = 5;
        pEm->Hokan_flg = 7;
      }
      EM34_FP(pEm)->Punch_cnt--;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM34_FP(pEm)->Punch_timer = 20;
        if (pPl->Pos_y != pEm->Pos_y) {
          EM34_FP(pEm)->Punch_timer = 10;
        }
        pP = &pEm->pSin_parts_ptr[5];
        pP->pTmd = *(ulong *)Em34_part5_tmd_alt;
        if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
          pP = &pEm->pSin_parts_ptr[8];
          pP->pTmd = Em34_part8_tmd_alt;
        }
        if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER) && (long)pEm->L_pl > 3000 && !(Rnd() & 1)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
        }
        if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER) && pPl->Life < 50) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
      }
      Add_speedXZ(pEm, 0);
      if (!(pEm->Timer3 & 0x80)) {
        Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 32);
        if (pEm->Move_cnt > 10 && !(EM34_FP(pEm)->Flg & EM34_FLG_BLOCKED_PUNCH)) {
          if (Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 800) || L > 2500) {
            SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
            EM34_FP(pEm)->Punch_timer = 30;
            EM34_FP(pEm)->Grab_timer = 15;
            if ((Rnd() & 3) == 1) {
              SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
            }
            if (pPl->Pos_y != pEm->Pos_y) {
              EM34_FP(pEm)->Punch_timer = 15;
              if ((Rnd() & 1) == 1) {
                SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
              }
            }
            pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
            EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
            pP = &pEm->pSin_parts_ptr[5];
            pP->pTmd = *(ulong *)Em34_part5_tmd_alt;
            if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
              pP = &pEm->pSin_parts_ptr[8];
              pP->pTmd = Em34_part8_tmd_alt;
            }
            return;
          }
        }
      }
      if (Get_le16(pEm->pNow_seq) & 0x800) {
        pEm->Timer3 |= 0x80;
        Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 64);
        pP = &pEm->pSin_parts_ptr[(pEm->Timer3 & 0x7F) + 5];
        if (!pPl->Damage_cnt) {
          M = pP->Workm;
          M.t[1] += 400;
          Sv.vx = 0;
          Sv.vy = 100;
          Sv.vz = 0;
          Sv.pad = 600;
          if (pEm->nFloor + 1 == pPl->nFloor) {
            Sv.vy = -400;
          }
          Hit = Em_at_point_ck(&M, (struct HIT_SV *)&Sv, pPl);
          if (Hit) {
            Dir = ANG_90;
            if (!(pEm->Timer3 & 1)) {
              Dir = -ANG_90;
            }
            Dir += Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
            Hit = 0;
            if ((pPl->Cdir_y - Dir + ANG_90 & 0xFFF) < ANG_180) {
              Hit = 1;
            }
            SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
            pPl->Damage_cnt |= DAMAGE_LOCK;
            Pl_life_down(20, 1);
            Snd_se_enem(4, pEm);
            if (pPl->Pos_y != pEm->Pos_y) {
              Hit = Pl_life_down(1, 0);
              if (Hit == 2) {
                SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
              }
            }
            Rumble_pulse(2, 0);
            Rumble_set(6, 250, 0);
          }
        }
        if (pG->Em_cnt > 1) {
          W.pPos = pP->Workm.t;
          W.Ofs_x = 0;
          W.Ofs_y = 100;
          W.Ofs_z = 0;
          W.Dir = pEm->Cdir_y;
          if (Blast_at_ck_em(pEm, &W, &Em34_blast_dat)) {
            Snd_se_enem(4, pEm);
          }
        }
        if (G.Status_flg & STAT_SUB_PLAYER && !pSpl->Damage_cnt) {
          M = pP->Workm;
          M.t[1] += 400;
          Sv.vx = 0;
          Sv.vy = 100;
          Sv.vz = 0;
          Sv.pad = 600;
          Hit = Em_at_point_ck(&M, (struct HIT_SV *)&Sv, pSpl);
          if (Hit) {
            Dir = ANG_90;
            if (!(pEm->Timer3 & 1)) {
              Dir = -ANG_90;
            }
            Dir += Direction_ck(pEm->Pos_x, pEm->Pos_z, pSpl->Pos_x, pSpl->Pos_z);
            Hit = 0;
            if ((pSpl->Cdir_y - Dir + ANG_90 & 0xFFF) < ANG_180) {
              Hit = 1;
            }
            SET_ROUTINE_W(pSpl, (Hit + 2) << 8 | RT_DAMAGE);
            pSpl->Damage_cnt |= DAMAGE_LOCK;
            Hit = Spl_life_down(15, 0);
            if (Hit == 2) {
              SET_ROUTINE(pSpl, RT_DIE, 0, 0, 0);
            }
            Snd_se_enem(4, pEm);
          }
        }
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM34_HIT_W.pPos = &pEm->Pos_x;
    EM34_HIT_W.pSize = Em34_dodge_mv05;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = Tbl0[Rnd() >> (Rnd() & 3) & 7];
    if (pPl->Pos_y < pEm->Pos_y) {
      EM34_HIT_W.Flg = Tbl1[Rnd() >> (Rnd() & 3) & 7];
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
    if (G.Status_flg & STAT_SUB_PLAYER) {
      EM34_HIT_W.pPos = &pEm->Pos_x;
      EM34_HIT_W.pSize = Em34_dodge_mv05;
      EM34_HIT_W.Dir = pEm->Cdir_y;
      EM34_HIT_W.Flg = 0;
      Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &EM34_HIT_W, G.pEnemy[1]);
    }
  }
}

void Em34_br06(void) {
}

void Em34_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Blast_at_ck_em();
  OM_ESP_SET W;
  SVECTOR Sv;
  ENEMY_WORK *pTg;
  GAME_WORK *pG;
  ENEMY_WORK *pPl;
  ENEMY_WORK *pSpl;
  long Hit;
  PARTS_W *pP;

  pG = &G;
  pTg = EM34_FP(pEm)->pTarget_pl;
  pPl = (ENEMY_WORK *)pG->Player;
  pSpl = pG->pEnemy[1];
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 9, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = pEm->Spd_x;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pP = &pEm->pSin_parts_ptr[8];
      pP->pTmd = Em34_part8_tmd;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = &pEm->pSin_parts_ptr[2];
      NECK_FP(pP)->N_rot_y = 0;
      if (Rnd() & 1) {
        Snd_se_enem(14, pEm);
      }
      if (EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) {
        pEm->Move_cnt = 8;
        Spd_get(pEm, Kan, Seq, 0);
      }
      EM34_FP(pEm)->Punch_cnt--;
    case 1:
      if (pEm->Move_cnt < 30) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 48);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Timer0 > 0) {
        pEm->Timer0 -= 20;
      }
      pEm->Spd_x += pEm->Timer0;
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pP = &pEm->pSin_parts_ptr[8];
        pP->pTmd = Em34_part8_tmd_alt;
        if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER) && (long)pEm->L_pl > 3000 && !(Rnd() & 1)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        EM34_FP(pEm)->Punch_timer = 20;
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x800) {
        pP = &pEm->pSin_parts_ptr[8];
        if (!pPl->Damage_cnt) {
          Sv.vx = 0;
          Sv.vy = 300;
          Sv.vz = 0;
          Sv.pad = 700;
          Hit = Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
          if (Hit) {
            Hit = Cdir_ck(pEm, pPl);
            SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
            pPl->Damage_cnt |= DAMAGE_LOCK;
            Snd_se_enem(4, pEm);
            Pl_life_down(25, 1);
            Rumble_pulse(3, 0);
            Rumble_set(8, 250, 0);
          }
        }
        if (pG->Em_cnt > 1) {
          W.pPos = pP->Workm.t;
          W.Ofs_x = 0;
          W.Ofs_y = 300;
          W.Ofs_z = 0;
          W.Dir = pEm->Cdir_y;
          if (Blast_at_ck_em(pEm, &W, &Em34_blast_dat)) {
            Snd_se_enem(4, pEm);
          }
        }
        if (G.Status_flg & STAT_SUB_PLAYER && !pSpl->Damage_cnt) {
          Sv.vx = 0;
          Sv.vy = 300;
          Sv.vz = 0;
          Sv.pad = 700;
          Hit = Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pSpl);
          if (Hit) {
            Hit = Cdir_ck(pEm, pSpl);
            SET_ROUTINE_W(pSpl, (Hit + 2) << 8 | RT_DAMAGE);
            pSpl->Damage_cnt |= DAMAGE_LOCK;
            Hit = Spl_life_down(15, 0);
            if (Hit == 2) {
              SET_ROUTINE(pSpl, RT_DIE, 0, 0, 0);
            }
            Snd_se_enem(4, pEm);
          }
        }
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM34_HIT_W.pPos = &pEm->Pos_x;
    EM34_HIT_W.pSize = Em34_dodge_mv06_0;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = 1;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
    EM34_HIT_W.pSize = Em34_dodge_mv06_1;
    EM34_HIT_W.Flg = 2;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
  }
}

void Em34_br07(void) {
}

void Em34_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ENEMY_WORK *pPl = PL;
  uchar Tbl0[8] = {0, 3, 2, 3, 2, 0, 2, 3};
  uchar Tbl1[8] = {0, 0, 2, 0, 2, 0, 2, 2};
  long Hit;
  long L;
  PARTS_W *pP;

  L = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xA, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pEm->Timer0 = 0;
      if (EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED || EM34_FP(pEm)->Flg & EM34_FLG_RUN_GRAB) {
        pEm->Move_cnt = 3;
        pEm->Timer0 = pEm->Spd_x >> 1;
        Spd_get(pEm, Kan, Seq, 0);
      }
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = &pEm->pSin_parts_ptr[2];
      NECK_FP(pP)->N_rot_y = 0;
      pP = &pEm->pSin_parts_ptr[8];
      pP->pTmd = Em34_part8_tmd_alt;
    case 1:
      if (pEm->Move_cnt < 21) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 48);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (EM34_FP(pEm)->Flg & EM34_FLG_RUN_GRAB && pEm->Timer0) {
        pEm->Spd_x += pEm->Timer0;
        pEm->Timer0 -= 20;
        if (pEm->Timer0 < 0) {
          pEm->Timer0 = 0;
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if ((Rnd() & 3) == 1) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        EM34_FP(pEm)->Grab_timer = 45;
      }
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer3 && pEm->Move_cnt > 10) {
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) || L > 2500 || pPl->Sca_info & SCAF_STAIRS ||
            pEm->Sca_info & SCAF_STAIRS) {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
          if ((Rnd() & 3) == 1) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
          EM34_FP(pEm)->Grab_timer = 15;
          EM34_FP(pEm)->Punch_timer = 10;
          pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
          EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
          return;
        }
      }
      if (Get_le16(pEm->pNow_seq) & 0x800 && !pPl->Damage_cnt && !(pPl->Sca_info & SCAF_STAIRS) &&
          !(pEm->Sca_info & SCAF_STAIRS)) {
        pEm->Timer3 = 1;
        pP = &pEm->pSin_parts_ptr[8];
        Sv.vx = 0;
        Sv.vy = -100;
        Sv.vz = 200;
        Sv.pad = 400;
        Hit = Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
          pEm->Damage_cnt |= DAMAGE_LOCK;
          pPl->Damage_cnt |= DAMAGE_LOCK;
          EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
          Snd_se_enem(0, pEm);
          Rumble_pulse(2, 0);
          Rumble_set(6, 150, 0);
        }
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM34_HIT_W.pPos = &pEm->Pos_x;
    EM34_HIT_W.pSize = Em34_dodge_mv05;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = Tbl0[(Rnd() >> (Rnd() & 3)) & 7] + 0x40;
    if (pPl->Pos_y < pEm->Pos_y) {
      EM34_HIT_W.Flg = Tbl1[(Rnd() >> (Rnd() & 3)) & 7] + 0x40;
    }
    if ((Rnd() & 3) == 1) {
      EM34_HIT_W.Flg = 0x62;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
  }
}

void Em34_br08(void) {
}

void Em34_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR V;
  SVECTOR Sv;
  ENEMY_WORK *pPl = PL;
  uchar Tbl0[3] = {0x0C, 0x0D, 0x0E};
  uchar Tbl1[3] = {0x21, 0x16, 0x00};

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xB, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = pEm->Cdir_y;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pEm->Cdir_y = pEm->Timer0;
      pEm->Timer0 = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)pPl->Pos_x, (short)pPl->Pos_z);
      SET_ROUTINE(pPl, RT_EM_DAMAGE, 0, 0, 0);
      pPl->Neck_flg |= NECK_FORWARD;
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      pPl->Be_flg |= BE_GRAB;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pEm->Timer0, 0x100);
      }
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      pEm->Timer1 = pEm->Cdir_y;
      pEm->Cdir_y = pEm->Timer0;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y = pEm->Timer1;
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        pPl->Timer3 = Rnd() & 1;
        Sv.vx = 2000 - pPl->Timer3 * 4000;
        Sv.vy = 0;
        Sv.vz = 0;
        ApplyMatrix((MATRIX *)pEm->M, &Sv, &V);
        V.vx += pEm->Pos_x;
        V.vy += pEm->Pos_y;
        V.vz += pEm->Pos_z;
        Em34_ground = Sca_get_ground(&V, 600, 0x2000, 0);
        if (pEm->Ground != Em34_ground) {
          pPl->Timer3--;
          pPl->Timer3 &= 1;
        }
        if (!EM34_FP(pEm)->Grab_cnt--) {
          EM34_FP(pEm)->Grab_cnt = 3;
          pPl->Timer3 = 2;
        }
        if (pPl->Timer3 != 2) {
          Pl_life_down(25, 1);
          if (pPl->Life < 2) {
            pPl->Timer3 = 2;
          }
        }
        pEm->Timer3 = pPl->Timer3;
        SET_MOTION_W(pEm, Tbl0[pPl->Timer3] + 0x70000);
        if (pEm->Timer3 == 2) {
          SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
        }
        if (Rnd() & 1) {
          Snd_se_enem(14, pEm);
        } else {
          Snd_se_enem(15, pEm);
        }
      }
      break;
    case 2:
      if (pEm->Move_cnt < Tbl1[pEm->Timer3]) {
        pEm->Base_pos_x = pPl->Base_pos_x;
        pEm->Base_pos_z = pPl->Base_pos_z;
      }
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if ((Rnd() & 7) == 2) {
          SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Punch_timer = 5;
        EM34_FP(pEm)->Grab_timer = 45;
        EM34_FP(pEm)->Unseen_timer = 45;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

void Em34_br09(void) {
}

void Em34_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  uchar Tbl[3] = {0x0C, 0x0D, 0x0E};

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x12, 0, 7, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pEm->Cdir_y += ANG_90;
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      SET_ROUTINE(pPl, RT_EM_DAMAGE, 1, 0, 0);
      pPl->Neck_flg |= NECK_FORWARD;
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      pPl->Be_flg |= BE_GRAB;
      Snd_se_enem(0, pEm);
      Rumble_pulse(2, 0);
      Rumble_set(10, 150, 0);
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
    case 1:
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 2, 0);
        pPl->Timer3 = 2;
        if (!EM34_FP(pEm)->Grab_cnt--) {
          EM34_FP(pEm)->Grab_cnt = 3;
        }
        pEm->Timer3 = pPl->Timer3;
        SET_MOTION_W(pEm, Tbl[pPl->Timer3] + 0x70000);
        if (pEm->Timer3 == 2) {
          SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
        }
        Snd_se_enem(11, pEm);
      }
  }
}

void Em34_br0a(void) {
}

void Em34_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv = {350, 1030, -26, 0};
  ENEMY_WORK *pTg;
  long n;
  ulong Hit;
  short Dd;
  PARTS_W *pP;
  short Dy;

  pTg = EM34_FP(pEm)->pTarget_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = (Rnd() & 1) + 1 + (Rnd() & 1);
      pEm->Timer3 = 0;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      EM34_FP(pEm)->Aim_twist = 0;
      EM34_FP(pEm)->Flg &= ~(EM34_FLG_AIM_TURN | EM34_FLG_AIMED);
      EM34_FP(pEm)->Aim_twist_spd = 0;
      Snd_se_enem(11, pEm);
      G.Room_enemy_flg |= ROOM_EM34_AIM;
      pEm->Spd_x = 0;
    case 1:
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 64);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 7;
      }
      break;
    case 2:
      Hit = Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, (VECTOR *)pTg->pSin_parts_ptr[pTg->Neck_no].Workm.t, 0x2040, 1);
      pEm->Cdir_y += EM34_FP(pEm)->Aim_twist;
      if (pEm->Timer1 < 0 && !Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 16) && !Hit) {
        pEm->Routine_2 = 3;
        if (!EM34_FP(pEm)->Rocket_num) {
          SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
        }
        pEm->Cdir_y -= EM34_FP(pEm)->Aim_twist;
        Joint_move(pEm, Kan, Seq, 0x400);
        break;
      }
      pEm->Cdir_y -= EM34_FP(pEm)->Aim_twist;
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 16);
      if (EM34_FP(pEm)->Flg & EM34_FLG_AIM_TURN) {
        Goto00(pEm, pTg->Pos_x, pTg->Pos_z, pEm->Timer0);
        pEm->Timer0 += 2;
        if (pEm->Timer0 > 64) {
          pEm->Timer0 = 64;
        }
        if (!Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, pEm->Timer0)) {
          EM34_FP(pEm)->Flg &= ~EM34_FLG_AIM_TURN;
          pEm->Timer0 = 8;
        }
      }
      Joint_move(pEm, Kan, Seq, 0x400);
      Dd = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTg->Pos_x, pTg->Pos_z) - (pEm->Cdir_y + EM34_FP(pEm)->Aim_twist) + 10;
      Dd = Dd & 0xFFF;
      if (Dd > 0x800) {
        Dd -= 0x1000;
      }
      if (Dd < -8) {
        EM34_FP(pEm)->Aim_twist_spd -= 8;
        if (EM34_FP(pEm)->Aim_twist_spd < -129) {
          EM34_FP(pEm)->Aim_twist_spd = -128;
        }
        if (EM34_FP(pEm)->Flg & EM34_FLG_AIM_TURN) {
          EM34_FP(pEm)->Aim_twist_spd = -pEm->Timer0;
        }
      }
      if (Dd > 8) {
        EM34_FP(pEm)->Aim_twist_spd += 8;
        if (EM34_FP(pEm)->Aim_twist_spd > 129) {
          EM34_FP(pEm)->Aim_twist_spd = 128;
        }
        if (EM34_FP(pEm)->Flg & EM34_FLG_AIM_TURN) {
          EM34_FP(pEm)->Aim_twist_spd = pEm->Timer0;
        }
      }
      if (EM34_FP(pEm)->Aim_twist_spd > 0) {
        if (Dd < EM34_FP(pEm)->Aim_twist_spd) {
          EM34_FP(pEm)->Aim_twist_spd >>= 1;
        }
      } else if (Dd > EM34_FP(pEm)->Aim_twist_spd) {
        EM34_FP(pEm)->Aim_twist_spd >>= 1;
      }
      EM34_FP(pEm)->Aim_twist += EM34_FP(pEm)->Aim_twist_spd;
      if (EM34_FP(pEm)->Aim_twist > 464) {
        EM34_FP(pEm)->Aim_twist_spd >>= 1;
        EM34_FP(pEm)->Flg |= EM34_FLG_AIM_TURN;
      }
      if (EM34_FP(pEm)->Aim_twist < -464) {
        EM34_FP(pEm)->Aim_twist_spd >>= 1;
        EM34_FP(pEm)->Flg |= EM34_FLG_AIM_TURN;
      }
      if (EM34_FP(pEm)->Aim_twist > 545) {
        EM34_FP(pEm)->Aim_twist = 544;
      }
      if (EM34_FP(pEm)->Aim_twist < -545) {
        EM34_FP(pEm)->Aim_twist = -544;
      }
      pEm->Routine_3++;
      if (Hit) {
        pEm->Routine_3 += 2;
        if (G.Status_flg & STAT_SUB_PLAYER) {
          pEm->Routine_3 += 10;
        }
      }
      if (pEm->Routine_3 > 150) {
        EM34_FP(pEm)->Rocket_timer = 90;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        break;
      }
      Dy = pEm->Pos_y - pTg->Pos_y;
      if (Dy > 6000 || Dy < -3000) {
        EM34_FP(pEm)->Rocket_timer = 90;
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        break;
      }
      if (pEm->Timer1 >= 0) {
        pEm->Timer1--;
        if (pTg->Spd_x < 20) {
          pEm->Timer1 -= 10;
        }
      }
      if (pTg->Damage_cnt && !(EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) && pTg->Damage_no) {
        pEm->Timer3 = 1;
      }
      if (pEm->Timer3) {
        pEm->Routine_2 = 5;
      }
      break;
    case 3:
      SET_MOTION(pEm, 0x19, 0, 0, 0);
      pEm->Routine_2 = 4;
      n = 6;
      if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_RECOIL) {
        n = 11;
      }
      Esp_call(ESP_BIT(1, 0, n, ESP_SHELL), ESP_MAG_DIR(0x1000, (ushort)pEm->Cdir_y + EM34_FP(pEm)->Aim_twist),
                  &pEm->pSin_parts_ptr[17].Workm, &Sv, 0);
      EM34_FP(pEm)->Rocket_num--;
      Snd_se_enem(7, pEm);
      G.Room_enemy_flg |= ROOM_EM34_SHOT;
      pEm->Spd_x = 300;
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        if (!pEm->Timer2) {
          pEm->Routine_2 = 5;
          if (!pEm->Timer3) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
        } else {
          pEm->Timer2--;
          pEm->Routine_2 = 7;
        }
      }
      if (pTg->Damage_cnt && !(EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) && pTg->Damage_no) {
        pEm->Timer3 = 1;
      }
      break;
    case 5:
      SET_MOTION(pEm, 0x18, 0, 0, 0);
      pEm->Routine_2 = 6;
    case 6:
      if (EM34_FP(pEm)->Aim_twist > 0) {
        EM34_FP(pEm)->Aim_twist -= 64;
        if (EM34_FP(pEm)->Aim_twist < 0) {
          EM34_FP(pEm)->Aim_twist = 0;
        }
      }
      if (EM34_FP(pEm)->Aim_twist < 0) {
        EM34_FP(pEm)->Aim_twist += 64;
        if (EM34_FP(pEm)->Aim_twist > 0) {
          EM34_FP(pEm)->Aim_twist = 0;
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Spd_x = 0;
        EM34_FP(pEm)->Rocket_timer = 90;
        if (pEm->Timer3) {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
          if ((long)pEm->L_pl > 5000) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
          if ((Rnd() & 3) == 2) {
            SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
          }
          if (pEm->Pos_y != pTg->Pos_y) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
        }
      }
      break;
    case 7:
      SET_MOTION(pEm, 0x1B, 0, 0, 0);
      pEm->Routine_2 = 8;
      EM34_FP(pEm)->Aim_twist_spd = 0;
      EM34_FP(pEm)->Flg &= ~EM34_FLG_AIM_TURN;
      G.Room_enemy_flg |= ROOM_EM34_AIM;
    case 8:
      if (pEm->Move_cnt == 12) {
        Sv.vx = 300;
        Sv.vy = 500;
        Sv.vz = 0;
        pP = pEm->pSin_parts_ptr + 17;
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
        Sv.vy = -1500;
        pP = pEm->pSin_parts_ptr + 17;
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
        if (!EM34_FP(pEm)->Rocket_num) {
          pP = pEm->pSin_parts_ptr + 17;
          Sv.vx = 300;
          Sv.vy = 0;
          Sv.vz = 0;
          Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
          Sv.vx = 300;
          Sv.vy = -700;
          Sv.vz = 0;
          Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        }
      }
      if (EM34_FP(pEm)->Aim_twist > 0) {
        EM34_FP(pEm)->Aim_twist -= 64;
        if (EM34_FP(pEm)->Aim_twist < 0) {
          EM34_FP(pEm)->Aim_twist = 0;
        }
      }
      if (EM34_FP(pEm)->Aim_twist < 0) {
        EM34_FP(pEm)->Aim_twist += 64;
        if (EM34_FP(pEm)->Aim_twist > 0) {
          EM34_FP(pEm)->Aim_twist = 0;
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        pEm->Routine_2 = 2;
        pEm->Timer1 = 20;
        if (!(EM34_FP(pEm)->Flg & EM34_FLG_AIMED)) {
          pEm->Timer1 = 4;
          EM34_FP(pEm)->Flg |= EM34_FLG_AIMED;
        }
        if (G.Status_flg & STAT_SUB_PLAYER) {
          pEm->Timer1 = 4;
        }
        SET_MOTION(pEm, 0x1A, 0, 0, 0);
        pEm->Timer0 = 8;
        pEm->Routine_3 = 0;
        if (!EM34_FP(pEm)->Rocket_num) {
          SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
        }
      }
  }
  pP = pEm->pSin_parts_ptr + 1;
  pP->Cdir_y += EM34_FP(pEm)->Aim_twist;
  Dy = pEm->Pos_y - pTg->Pos_y;
  if (Dy < 0) {
    if (Dy < -3000) {
      Dy = -3000;
    }
    Dy = Rot_3D(pEm->L_pl, Dy);
    pP->Cdir_z += Dy - (Dy >> 3) * pEm->Hokan_flg;
  }
  if (Dy > 3000) {
    if (Dy > 6000) {
      Dy = 6000;
    }
    Dy = Rot_3D(pEm->L_pl, 3000 - Dy);
    pP->Cdir_z -= Dy - (Dy >> 3) * pEm->Hokan_flg;
  }
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  Em34_foot_lock(pEm, 0, 1);
  if (pEm->Spd_x && (pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_RECOIL) {
    Add_speedXZ(pEm, ANG_180);
    pEm->Spd_x >>= 1;
  }
}

void Em34_br0b(void) {
}

void Em34_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1D, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      if (pEm->Type & EM34_TYPE_NO_LAUNCHER) {
        SET_MOTION(pEm, 0x1F, 0, 0xF, 0);
      }
      if (Rnd() & 1) {
        Snd_se_enem(15, pEm);
      } else {
        Snd_se_enem(14, pEm);
      }
      pP = &pEm->pSin_parts_ptr[16];
      pP->Be_flg |= PBE_ACTIVE;
      pP->Size_z = 0;
      pP->Cdir_z = 0;
      pP->Cdir_x = 0;
      SA_RATE(pP, 0) = 0;
      pEm->Timer3 = 0;
    case 1:
      if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER)) {
        if (!(pEm->Move_cnt & 3) && pEm->Move_cnt < 53) {
          Sv.vx = 11;
          Sv.vy = (Rnd() & 0xF) + 268;
          Sv.vz = 50;
          pP = &pEm->pSin_parts_ptr[5];
          Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0xC00, Rnd() << 4), &pP->Workm, &Sv, 0);
          Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
          Sv.vx = (15 - Rnd()) & 0x1F;
          Sv.vy = (Rnd() & 0xF) + 268;
          Sv.vz = (15 - Rnd()) & 0x1F;
          Esp_call(ESP_BIT(2, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0xA00, Rnd() << 4), &pP->Workm, &Sv, 0);
          pP = &pEm->pSin_parts_ptr[16];
          Sv.vx = 0;
          Sv.vy = 0;
          Sv.vz = 100;
          Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xF00, pEm->Cdir_y), &pP->Workm, &Sv, 0);
          Sv.vz = 200;
          Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, pEm->Cdir_y), &pP->Workm, &Sv, 0);
        }
        pP = &pEm->pSin_parts_ptr[16];
        if (pEm->Move_cnt > 10 && pEm->Move_cnt < 50) {
          pP->Size_z += 0x80;
          if (pP->Size_z > 0xC00) {
            pP->Size_z = 0xC00;
          }
        }
        if (pEm->Move_cnt > 50) {
          pP->Size_z -= 0x100;
          if (pP->Size_z < 0) {
            pP->Size_z = 0;
          }
        }
        SA_RATE(pP, 1) = 0x1000;
        if (pP->Size_z > 0x800) {
          SA_RATE(pP, 0) = Em34_sa_rate_tbl[pEm->Timer3] << 4;
          SA_RATE(pP, 1) = 0;
          pEm->Timer3++;
          if (pEm->Timer3 > 7) {
            pEm->Timer3 = 0;
          }
          pP->Cdir_z += 128;
          RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
        }
        Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br0c(void) {
}

void Em34_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1C, 0, 7, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= (EM34_FLG_NO_FLINCH | EM34_FLG_THROWING);
      pP = pEm->pSin_parts_ptr + 17;
      Sv.vx = 300;
      Sv.vy = 500;
      Sv.vz = 0;
      Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      Sv.vx = 300;
      Sv.vy = -1500;
      Sv.vz = 0;
      Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      pEm->Type &= ~(EM34_TYPE_NO_LAUNCHER | EM34_TYPE_RECOIL);
      pEm->Type |= EM34_TYPE_NO_LAUNCHER;
    case 1:
      if (pEm->Move_cnt < 20) {
        pP = pEm->pSin_parts_ptr + 17;
        pP->Poly_rgb += 3;
        if ((uchar)pP->Poly_rgb > 0xF0) {
          pP->Poly_rgb -= 3;
        }
      }
      if (pEm->Move_cnt == 20) {
        pP = pEm->pSin_parts_ptr + 17;
        EM34_LAUNCHER_FP(pP)->Step = 1;
        EM34_FP(pEm)->Flg |= EM34_FLG_LAUNCHER_THROWN;
        pEm->Type &= ~(EM34_TYPE_NO_LAUNCHER | EM34_TYPE_RECOIL);
        pEm->Type |= EM34_TYPE_NO_LAUNCHER;
        pP = pEm->pSin_parts_ptr + 8;
        pP->pTmd = Em34_part8_tmd_alt;
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        EM34_FP(pEm)->Flg &= ~(EM34_FLG_NO_FLINCH | EM34_FLG_THROWING);
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br0d(void) {
}

void Em34_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ENEMY_WORK *pPl;
  PARTS_W *pP;

  pPl = PL;
  pP = pEm->pSin_parts_ptr + 16;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pP->Be_flg |= PBE_ACTIVE;
      pP->Size_z = 0;
      pP->Cdir_z = 0;
      pP->Cdir_x = 0;
      SA_RATE(pP, 0) = 0;
      pEm->Timer3 = 0;
    case 1:
      if (pEm->Move_cnt == 0 || pEm->Move_cnt == 20 || pEm->Move_cnt == 30 || pEm->Move_cnt == 35 || pEm->Move_cnt == 37 ||
          pEm->Move_cnt == 39) {
        Rumble_pulse(2, 0);
        Rumble_set(3, 150, 0);
      }
      if (pEm->Move_cnt < 53) {
        pP->Size_z += 0x90;
        if (pP->Size_z > 0x1800) {
          pP->Size_z = 0x1800;
        }
      }
      if (pEm->Move_cnt > 53 && pEm->Move_cnt < 58) {
        pP->Size_z -= 0x300;
        if (pP->Size_z < 0) {
          pP->Size_z = 0;
        }
        if (pEm->Move_cnt == 54) {
          Rumble_pulse(5, 0);
          Rumble_set(10, 200, 0);
        }
        if (!(pEm->Move_cnt & 3)) {
          Rumble_pulse((Rnd() & 1) + 1, 0);
        }
      }
      if (pEm->Move_cnt > 60 && pEm->Move_cnt < 90) {
        if (!(pEm->Move_cnt & 3)) {
          Rumble_pulse((Rnd() & 1) + 1, 0);
          Rumble_set(3, 200, 0);
        }
        if (pEm->Move_cnt == 89) {
          Rumble_pulse(5, 0);
          Rumble_ramp(90, 200, 0, 0);
        }
      }
      if (pEm->Move_cnt > 90 && pEm->Move_cnt < 99) {
        pP->Size_z += 0xc0;
      }
      if (pEm->Move_cnt > 99 && pEm->Move_cnt < 104) {
        pP->Size_z -= 0x180;
      }
      SA_RATE(pP, 1) = 0x1000;
      if (pP->Size_z > 0x800 && pEm->Move_cnt < 58) {
        SA_RATE(pP, 0) = Em34_sa_rate_tbl[pEm->Timer3] << 4;
        SA_RATE(pP, 1) = 0;
        pEm->Timer3++;
        if (pEm->Timer3 > 7) {
          pEm->Timer3 = 0;
        }
        pP->Cdir_z += 128;
        pP->Cdir_x = 0x100;
        RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
      }
      Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
      if (pEm->Move_cnt < 100 && pEm->Move_cnt % 7 == 1) {
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 100;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1800, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(2, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(2, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
        if (pP->Size_z > 0x800) {
          Sv.vz = 150;
          Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1400, Rnd() << 4), &pP->Workm, &Sv, 0);
        }
      }
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Punch_timer = 60;
        pP->Be_flg &= ~PBE_ACTIVE;
      }
      break;
    case 2:
      SET_MOTION(pEm, 0xF, 0, 7, 0);
      pEm->Routine_2 = 3;
      pP->Be_flg &= ~PBE_ACTIVE;
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = 50;
      Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xf00, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      Sv.vz = 100;
      Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xa00, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      Sv.vz = 150;
      Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      pEm->At_d = pEm->At_w = 200;
      pEm->Be_flg &= ~BE_GRAB;
      pPl->Be_flg &= ~BE_GRAB;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      Snd_se_enem(2, pEm);
      pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      pEm->At_d += 25;
      pEm->At_w += 25;
      if (pEm->At_d > 800) {
        pEm->At_d = 800;
        pEm->At_w = 800;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        EM34_FP(pEm)->Punch_timer = 60;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br0e(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;

  if (pEm->Routine_2 < 2 && pPl->Routine_0 != RT_EM_DAMAGE) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    EM34_FP(pEm)->Grab_timer = (Rnd() & 15) + 10;
    EM34_FP(pEm)->Punch_timer = 15;
  }
}

void Em34_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Ofs = {500, 0, 1000, 0};
  SVECTOR Rot;
  MATRIX M;
  SVECTOR Pos;
  PARTS_W *pP;
  long Dx;
  long Dz;
  PARTS_W *pP2;
  short Spd;
  long Dist;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 5;
      Rot.vx = 0;
      Rot.vy = pPl->Cdir_y;
      Rot.vz = 0;
      RotMatrix(&Rot, &M);
      ApplyMatrixSV(&M, &Ofs, &Pos);
      Pos.vx += pPl->Pos_x;
      Pos.vz += pPl->Pos_z;
      Goto00(pEm, Pos.vx, Pos.vz, 64);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      Dx = (Pos.vx - pEm->Pos_x) >> 1;
      Dz = (Pos.vz - pEm->Pos_z) >> 1;
      Dist = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
      if (Dist < 500 && !Goto01_ck(pEm, pPl->Cdir_y + ANG_180, ANG_90)) {
        SET_MOTION(pEm, 0x10, 0, 7, 0);
        pEm->Routine_2 = 2;
        pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
        pP = pEm->pSin_parts_ptr + 2;
        NECK_FP(pP)->N_rot_y = 0;
        if (!pPl->Damage_no) {
          SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
          pEm->Spd_x = 0;
          pEm->Spd_z = 0;
          pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        }
      }
      break;
    case 2:
      Goto01(pEm, pPl->Cdir_y + ANG_180, 128);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x800 && pPl->Damage_no && !(pPl->Sca_info & SCAF_STAIRS) &&
          !(pEm->Sca_info & SCAF_STAIRS)) {
        pP2 = pPl->pSin_parts_ptr + 1;
        pP = pEm->pSin_parts_ptr + 8;
        Dx = pP2->Workm.t[1] - pP->Workm.t[1];
        if (Dx < 0) {
          Dx *= -1;
        }
        if (Dx < 300) {
          SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
          Snd_se_enem(0, pEm);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          pEm->Damage_cnt |= DAMAGE_LOCK;
        }
      }
      break;
  }
}

void Em34_br0f(void) {
}

void Em34_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      if (!pEm->Timer0--) {
        pEm->Routine_2 = 1;
      }
      if (pEm->Damage_cnt) {
        pEm->Routine_2 = 1;
      }
      EM34_FP(pEm)->Flg |= (EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE | EM34_FLG_DOWN);
      SET_MOTION(pEm, 0x16, 0, 0, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      break;
    case 1:
      SET_MOTION(pEm, 0x16, 0, 0x1F, 0);
      pEm->Routine_2 = 2;
      if (Rnd() & 1) {
        Snd_se_enem(11, pEm);
      }
    case 2:
      if (pEm->Move_cnt == 30) {
        pEm->Be_flg |= BE_SWAY_RETURN;
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM34_FP(pEm)->Flg &= ~(EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE | EM34_FLG_DOWN);
        if (EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 3, 0);
          SET_MOTION(pEm, 0x1F, 0, 0xF, 0);
          Snd_se_enem(15, pEm);
          EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 3:
      if (pEm->Move_cnt == 20) {
        Snd_se_enem(11, pEm);
      }
      if (pEm->Move_cnt == 50) {
        Snd_se_enem(11, pEm);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        pEm->Type &= ~TYPE_NO_TARGET;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt & 3) {
        Sv.vx = 128 - Rnd();
        Sv.vy = 128 - Rnd();
        Sv.vz = 128 - Rnd();
        pP = pEm->pSin_parts_ptr + 3;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0xA00, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      }
      if ((pEm->Move_cnt & 7) == 3) {
        Sv.vx = 128 - Rnd();
        Sv.vy = 128 - Rnd();
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(2, 0, 0, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, pEm->Cdir_y), &pP->Workm, &Sv, 0);
      }
      break;
  }
}

void Em34_br10(void) {
}

void Em34_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 3, 0);
      pEm->Routine_2 = 1;
      if (Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 1) > 0) {
        SET_MOTION(pEm, 4, 0, 3, 0);
      }
      pEm->Hit_r = 100;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pEm->Damage_cnt = 2;
    case 1:
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Damage_cnt = 0;
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 96);
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x <<= 1;
        pEm->Spd_z <<= 1;
      }
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Hit_r = 600;
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_br11(void) {
}

void Em34_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ENEMY_WORK *pPl = PL;
  uchar Tbl[8] = {3, 6, 3, 3, 3, 3, 7, 3};
  long Dir;
  PARTS_W *pP;
  long Hit;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x21, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 7;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
      }
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = &pEm->pSin_parts_ptr[2];
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Timer3 = 0;
      if (Rnd() & 1) {
        Snd_se_enem(14, pEm);
      } else {
        Snd_se_enem(11, pEm);
        pEm->Timer3 = 1;
      }
    case 1:
      if (pEm->Move_cnt < 20) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        EM34_FP(pEm)->Punch_timer = 15;
      }
      if (Get_le16(pEm->pNow_seq) & 0x800 && !pPl->Damage_cnt) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 800;
        pP = EM34_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          pEm->Cdir_y += ANG_90;
          Hit = Cdir_ck(pEm, pPl);
          pEm->Cdir_y -= ANG_90;
          SET_ROUTINE_W(pPl, Hit << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          Dir = (short)Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
          Dir += ANG_90;
          if (Hit) {
            Dir -= ANG_180;
          }
          Goto01(pPl, Dir, ANG_45);
          Snd_se_stad(0x1020d, (struct SND_POS *)&pEm->Pos_x, 0, 0);
          Pl_life_down(20, 1);
          Rumble_pulse(8, 0);
          Rumble_set(8, 200, 0);
          pEm->Timer3 = 1;
        }
      }
      if (pEm->Move_cnt == 30 && pEm->Timer3 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45) && (long)pEm->L_pl > 5000) {
        pEm->Timer3 = 0;
      }
      if (pEm->Move_cnt == 30 && pEm->Timer3) {
        SET_ROUTINE(pEm, RT_MOVE, 0x12, 1, 0);
        SET_MOTION(pEm, 0x22, 0x14, 0xF, 0);
        if (EM34_FP(pEm)->pSyo) {
          EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
          EM34_FP(pEm)->pSyo->Routine_1 = 8;
          EM34_FP(pEm)->pSyo->Routine_2 = 1;
          EM34_FP(pEm)->pSyo->Move_no++;
          EM34_FP(pEm)->pSyo->Move_cnt = 20;
          EM34_FP(pEm)->pSyo->Hokan_flg = 15;
          EM34_FP(pEm)->pSyo->Spd_x = 0x100;
          EM34_FP(pEm)->pSyo->Spd_y = 0x1000;
        }
      }
      if (pEm->Move_cnt == 24) {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM34_HIT_W.pPos = &pEm->Pos_x;
    EM34_HIT_W.pSize = Em34_dodge_mv11_0;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = Tbl[(Rnd() >> (Rnd() & 3)) & 7];
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
    EM34_HIT_W.pSize = Em34_dodge_mv11_1;
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
  }
}

void Em34_br12(void) {
}

void Em34_mv12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ENEMY_WORK *pPl;
  long Hit;
  PARTS_W *pP;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x22, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 8;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
        EM34_FP(pEm)->pSyo->Spd_y = 0x1400;
        EM34_FP(pEm)->pSyo->Spd_x = 0x180;
      }
      pEm->Timer3 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = &pEm->pSin_parts_ptr[2];
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Timer2 = 0;
      if (Rnd() & 1) {
        Snd_se_enem(15, pEm);
      }
    case 1:
      if (pEm->Move_cnt < 33) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 48);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Timer3) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        pEm->Timer3 = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if (!(Rnd() & 1)) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
        if (pEm->Timer2 & 0x80) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          if (!(Rnd() & 3)) {
            SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
          }
        }
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM34_FP(pEm)->Punch_timer = 15;
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x800 && !pPl->Damage_cnt) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 200;
        Sv.vz = 0;
        Sv.pad = 400;
        pP = EM34_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[5].Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          Hit = Cdir_ck(pEm, pPl);
          SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          Snd_se_stad(0x1020d, (struct SND_POS *)&pEm->Pos_x, 0, 0);
          Hit = Pl_life_down(25, 0);
          if (Hit == 2) {
            SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
          }
          Rumble_pulse(10, 0);
          Rumble_set(5, 250, 0);
          pEm->Timer2 = -0x7b;
        }
      }
      if (pEm->Timer2 & 0x7f) {
        pEm->Timer2--;
        pP = &EM34_FP(pEm)->pSyo->pSin_parts_ptr[5];
        Sv.vx = pP->Workm.t[0];
        Sv.vy = pP->Workm.t[1];
        Sv.vz = pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
      if (pEm->Move_cnt == 39) {
        Snd_se_stad(0x1020e, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    pP = &EM34_FP(pEm)->pSyo->pSin_parts_ptr[3];
    EM34_HIT_W.pPos = pP->Workm.t;
    EM34_HIT_W.pSize = Em34_dodge_mv12_0;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = 1;
    if (!(Rnd() & 3)) {
      EM34_HIT_W.Flg = 3;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
    EM34_HIT_W.pPos = pP->Workm.t;
    EM34_HIT_W.pSize = Em34_dodge_mv12_1;
    EM34_HIT_W.Dir = pEm->Cdir_y;
    EM34_HIT_W.Flg = 2;
    if (!(Rnd() & 3)) {
      EM34_HIT_W.Flg = 3;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM34_HIT_W, PL);
  }
}

void Em34_br13(void) {
}

void Em34_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  int Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
  SVECTOR Sv = {350, 1030, -26, 0};
  short Rot;
  long N;
  long Dir;
  PARTS_W *pP;
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x18, 0, 0, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 100;
      EM34_FP(pEm)->Rocket_num = 2;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      EM34_FP(pEm)->Aim_twist = 0;
      EM34_FP(pEm)->Flg &= ~(EM34_FLG_AIM_TURN | EM34_FLG_AIMED);
      EM34_FP(pEm)->Aim_twist_spd = 0;
      Snd_se_enem(11, pEm);
      G.Room_enemy_flg |= ROOM_EM34_AIM;
      pEm->Spd_x = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    case 1:
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 64);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 7;
      }
      break;
    case 2:
      Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
      Goto01(pEm, Dir + 0xc0, 0x100);
      Joint_move(pEm, Kan, Seq, 0x400);
      pEm->Routine_3++;
      if (!(pEm->Status_flg & ACT_SEE_PL)) {
        pEm->Routine_3 += 2;
      }
      if (pEm->Sce_free1 & 1) {
        pEm->Routine_2 = 3;
        pEm->Sce_free1 = 0;
      }
      break;
    case 3:
      SET_MOTION(pEm, 0x19, 0, 0, 0);
      pEm->Routine_2 = 4;
      N = 6;
      Esp_call(ESP_BIT(1, 0, N, ESP_SHELL), ESP_MAG_DIR(0x1000, (ushort)pEm->Cdir_y + EM34_FP(pEm)->Aim_twist), &pEm->pSin_parts_ptr[17].Workm, &Sv, 0);
      Snd_se_enem(7, pEm);
      G.Room_enemy_flg |= ROOM_EM34_SHOT;
      pEm->Spd_x = 300;
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        if (!pEm->Timer2) {
          pEm->Routine_2 = 5;
        } else {
          pEm->Timer2--;
          pEm->Routine_2 = 7;
        }
      }
      if (pPl->Damage_cnt && !(EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) && pPl->Damage_no) {
        pEm->Timer3 = 1;
      }
      break;
    case 5:
      SET_MOTION(pEm, 0x18, 0, 0, 0);
      pEm->Routine_2 = 6;
    case 6:
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        pEm->Spd_x = 0;
        EM34_FP(pEm)->Rocket_timer = 90;
      }
      break;
    case 7:
      SET_MOTION(pEm, 0x1B, 0, 0, 0);
      pEm->Routine_2 = 8;
      EM34_FP(pEm)->Aim_twist_spd = 0;
      EM34_FP(pEm)->Flg &= ~EM34_FLG_AIM_TURN;
      G.Room_enemy_flg |= ROOM_EM34_AIM;
    case 8:
      if (pEm->Move_cnt == 12) {
        Sv.vx = 300;
        Sv.vy = 500;
        Sv.vz = 0;
        pP = &pEm->pSin_parts_ptr[17];
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
        Sv.vy = -1500;
        pP = &pEm->pSin_parts_ptr[17];
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
        if (!EM34_FP(pEm)->Rocket_num) {
          pP = &pEm->pSin_parts_ptr[17];
          Sv.vx = 300;
          Sv.vy = 0;
          Sv.vz = 0;
          Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
          Sv.vx = 300;
          Sv.vy = -700;
          Sv.vz = 0;
          Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        pEm->Routine_2 = 2;
        pEm->Timer1 = 20;
        SET_MOTION(pEm, 0x1A, 0, 0, 0);
        pEm->Timer0 = 8;
        pEm->Routine_3 = 0;
      }
      break;
  }
  pP = &pEm->pSin_parts_ptr[1];
  Rot = Rot_3D(pEm->L_pl, pEm->Pos_y - (pPl->Pos_y + 2800));
  pP->Cdir_z += Rot;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  if (pEm->Routine_2 > 1) {
    Em34_foot_lock(pEm, 0, 1);
  }
}

void *Em34_dm[96] = {Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm00, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm0d, Em34_dm5d, Em34_dm5d, Em34_dm5d};
void *Em34_die[93] = {Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00, Em34_die00};
EM34_FN Em34_sce[13] = {Em34_sce00, Em34_sce01, Em34_sce02, Em34_sce03, Em34_sce04, Em34_sce05, Em34_sce06, Em34_sce07, Em34_sce08, Em34_sce09, Em34_sce0a, Em34_sce0b, Em34_sce0c};
void Em34_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  short Life;

  if (pEm->Routine_2 == 0) {
    if (pEm->Damage_flg & DMGF_FIRE) {
      Em34_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB) {
      Em34_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em34_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em34_dm_acid(pEm);
    }
    pP = pEm->pSin_parts_ptr + 16;
    pP->Be_flg &= ~PBE_ACTIVE;
  }
  Life = 400;
  if (G.System_flg & SYS_EASY) {
    Life = 300;
  }
  if (pEm->Life < Life && !(EM34_FP(pEm)->Wound_flg & 2) && pEm->Routine_2 == 0) {
    pEm->Damage_no = 0x20;
    pEm->Life = Life;
    EM34_FP(pEm)->Wound_flg |= 2;
    EM34_FP(pEm)->Flg |= EM34_FLG_WOUNDED;
    if (!(EM34_FP(pEm)->Flg & (EM34_FLG_NO_DIE | EM34_FLG_THROWING))) {
      EM34_FP(pEm)->Flg &= ~(EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE | EM34_FLG_THROWING);
    } else {
      EM34_FP(pEm)->Wound_flg &= ~2;
      EM34_FP(pEm)->Flg &= ~EM34_FLG_WOUNDED;
    }
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_NO_FLINCH) {
    EM34_FP(pEm)->Head_mode = 1;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em34_set_blood(pEm);
    if (pEm->Routine_0 == RT_SCE) {
      Em34_Scenario(pEm, Kan, Seq);
    } else {
      Em34_move_type[pEm->Type & TYPE_KIND_MASK](pEm, Kan, Seq);
    }
  } else {
    ((EM34_FN (*)[3])Em34_dm)[pEm->Damage_no - 1][pEm->Routine_1](pEm, Kan, Seq);
  }
}

void Em34_dm0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Rnd() & 1) + 0x70013);
      pEm->Routine_2 = 1;
      Em34_set_blood(pEm);
      Snd_se_enem(13, pEm);
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        SET_MOTION(pEm, 0x1E, 0, 7, 0);
      }
      pEm->Hit_r = 600;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if ((Rnd() & 1) == 1) {
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
        if (!(pEm->Type & EM34_TYPE_NO_LAUNCHER) && (Rnd() & 3) == 1) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_dm5d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x15, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Em34_set_blood(pEm);
      EM34_FP(pEm)->Flg |= EM34_FLG_DOWN;
      Snd_se_enem(12, pEm);
      pEm->Type |= TYPE_NO_TARGET;
      pEm->Hit_r = 600;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
      }
      Sway_set(pEm, 200, 20, pEm->Slope);
      if (G.System_flg & SYS_MERCENARIES) {
        Bonus_add(10, 10);
      }
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        pEm->Timer0 = (Rnd() & 127) + 60;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM34_FP(pEm)->Flg |= (EM34_FLG_NO_FLINCH | EM34_FLG_NO_DIE);
        pEm->Status_flg |= ACT_KNOCKED_DOWN;
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM34_FP(pEm)->Head_mode = 1;
  if (Rnd() & 1) {
    Snd_se_enem(12, pEm);
  }
  *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  Em34_set_blood(pEm);
  if (pEm->Routine_0 == RT_DAMAGE) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  (*Em34_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em34_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  if (pEm->Routine_2 == 0) {
    if (pEm->Damage_flg & DMGF_FIRE) {
      Em34_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB) {
      Em34_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em34_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em34_dm_acid(pEm);
    }
    pP = pEm->pSin_parts_ptr + 16;
    pP->Be_flg &= ~PBE_ACTIVE;
  }
  if (EM34_FP(pEm)->Flg & EM34_FLG_NO_DIE) {
    pEm->Life = 0;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em34_set_blood(pEm);
    Em34_move_type[pEm->Type & TYPE_KIND_MASK](pEm, Kan, Seq);
  } else {
    ((EM34_FN (*)[3])Em34_die)[pEm->Damage_no - 1][pEm->Routine_1](pEm, Kan, Seq);
  }
}

void Em34_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x17, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      Snd_se_enem(13, pEm);
      G.Status_flg &= ~STAT_TUISEKI;
      Em_dead_flg_on(pEm);
      if (G.Status_flg & STAT_DROP_ITEM) {
        Em_drop_item(pEm, 30);
      }
      G.Tuiseki_no = 0;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
      }
      Sway_set(pEm, 200, 20, pEm->Slope);
    case 1:
      if (pEm->Move_cnt < 104 && pEm->Move_cnt % 7 == 1) {
        pP = pEm->pSin_parts_ptr + 3;
        Sv.vx = 100 - (Rnd() & 1) * 200;
        Sv.vy = 0;
        Sv.vz = 100 - (Rnd() & 1) * 200;
        Esp_call(ESP_BIT(4, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xF00, Rnd() << 4), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 5;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x800, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em34_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em34_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
  }
}

void Em34_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
  }
}

void Em34_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      if (pEm->Sce_free1 & 0x20) {
        pEm->Hokan_flg = 15;
      }
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x100);
      if (!(pEm->Sce_free1 & 0x10)) {
        Add_speedXZ(pEm, 0);
      }
      if (pEm->Sce_free1 & 8 && G.Status_flg & STAT_DROP_ITEM) {
        Em_drop_item(pEm, 30);
      }
      break;
    case 2:
      if (pEm->Sce_free1 & 1) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      break;
  }
}

void Em34_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x11, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_SCE, 1, 0, 0);
        pEm->Cdir_y += ANG_180;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
  }
}

void Em34_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      if (pEm->Sce_free1 & 8 && G.Status_flg & STAT_DROP_ITEM) {
        Em_drop_item(pEm, 0);
      }
    case 1:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == pEm->Sce_free2) {
        pEm->Routine_2 = 2;
      }
      break;
    case 3:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      if (pEm->Sce_free1) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        if (pEm->Sce_free1 & 2) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        }
      }
      break;
    case 2:
      break;
  }
}

void Em34_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      if (pEm->Sce_free1) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      break;
  }
}

void Em34_sce06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0 + 0xF0000);
      if (pEm->Sce_free1 & 1) {
        pEm->Routine_2 = 1;
      }
      if (pEm->Sce_free1 & 0x8000) {
        pEm->Routine_2 = 2;
        SET_MOTION_W(pEm, pEm->Sce_free0 + 0x30001);
        pEm->Spd_y = 0;
        pEm->Spd_x = 0;
      }
      EM34_FP(pEm)->Flg |= EM34_FLG_NO_FLINCH;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      break;
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x100)) {
        pEm->Move_no++;
        pEm->Hokan_flg = 3;
        pEm->Routine_2 = 2;
        pEm->Spd_y = 0;
        pEm->Spd_x >>= 1;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Move_cnt++;
        pEm->Hokan_flg = 7;
        pEm->Routine_2 = 3;
      }
      Add_speedXZ(pEm, 0);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 30;
      if (pEm->Pos_y > pEm->Ground - 100) {
        pEm->Pos_y = pEm->Ground;
        pEm->Routine_2 = 4;
      }
      break;
    case 3:
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 30;
      if (pEm->Pos_y > pEm->Ground - 100) {
        pEm->Pos_y = pEm->Ground;
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      pEm->Move_no++;
      pEm->Move_cnt = 10;
      pEm->Hokan_flg = 3;
      pEm->Routine_2 = 5;
      Snd_se_enem(10, pEm);
      EM34_FP(pEm)->Flg &= ~EM34_FLG_NO_FLINCH;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Sce_free1 |= 0x40;
    case 5:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (pEm->Move_cnt == 10) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 6;
        pEm->Sce_free1 |= 0x80;
        if (pEm->Sce_free1 & 2) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      break;
  }
}

void Em34_sce07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  PARTS_W *pP;
  SVECTOR Sv;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x22, 0x14, 0xF, 0);
      pEm->Routine_2 = 1;
      if (EM34_FP(pEm)->pSyo) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 8;
        EM34_FP(pEm)->pSyo->Routine_2 = 1;
        EM34_FP(pEm)->pSyo->Move_no = 1;
        EM34_FP(pEm)->pSyo->Move_cnt = 20;
        EM34_FP(pEm)->pSyo->Hokan_flg = 15;
        EM34_FP(pEm)->pSyo->Spd_x = 0x100;
        EM34_FP(pEm)->pSyo->Spd_y = 0x1000;
      }
      Snd_se_enem(11, pEm);
    case 1:
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 20) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Sce_free1 = 0x80;
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 39) {
        Snd_se_stad(0x1020E, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      if (pEm->Sce_free0) {
        pEm->Sce_free0--;
        pP = EM34_FP(pEm)->pSyo->pSin_parts_ptr + 5;
        Sv.vx = pP->Workm.t[0];
        Sv.vy = pP->Workm.t[1];
        Sv.vz = pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 2 + 0x1800, pEm->Cdir_y), &IDMATRIX, &Sv, 0);
      }
      break;
    case 2:
      break;
  }
}

void Em34_sce09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x20, 0, 0xF, 0);
      pEm->Routine_2 = 1;
    case 1:
      if (pEm->Move_cnt == 30) {
        Snd_se_enem(15, pEm);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Sce_free1 = 0x80;
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      break;
  }
}

void Em34_sce08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
      pEm->Type &= 0xFFF0;
      pEm->Type |= EM34_TYPE_BURNT;
      pP = &pEm->pSin_parts_ptr[1];
      Md_tex_change((struct MD_OBJ *)pP->pTmd, 1, 1, 0, 0);
      pP = &pEm->pSin_parts_ptr[2];
      Md_tex_change((struct MD_OBJ *)pP->pTmd, 4, 4, 0, 0);
      pP = &pEm->pSin_parts_ptr[6];
      Md_tex_change((struct MD_OBJ *)pP->pTmd, 1, 1, 0, 0);
      pP = &pEm->pSin_parts_ptr[17];
      if (G.System_flg & SYS_EASY) {
        pEm->Max_life = pEm->Life = 600;
      }
      if (!(pEm->Sce_free1 & 8)) {
        Esp_call(ESP_BIT(1, 0, 2, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
        EM34_FP(pEm)->Flg |= EM34_FLG_LAUNCHER_LANDED;
        pP->pSuper = (MATRIX *)&IDMATRIX;
        pP->Be_flg2 |= BE2_BOMB;
        pP->Be_flg |= PBE_KEEP_WORKM;
        BOMB_FP(pP)->V0_x = 0;
        BOMB_FP(pP)->Cnt0 = 0;
        BOMB_FP(pP)->V0_z = 0;
        BOMB_FP(pP)->V0_y = -10;
        BOMB_FP(pP)->G = 0;
        BOMB_FP(pP)->Gxz = 0;
        pP->Poly_rgb = 0x202020;
        Snd_se_stad(0x1000D, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      } else {
        pP->Be_flg = 0;
        pP = &pEm->pSin_parts_ptr[1];
        RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
        EM34_FP(pEm)->Head_mode = 0;
      }
      pP = &pEm->pSin_parts_ptr[6];
      Sv.vx = 0;
      Sv.vy = 0;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      Sv.vy = 300;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      pP = &pEm->pSin_parts_ptr[1];
      Sv.vx = 100;
      Sv.vy = -400;
      Sv.vz = 300;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, 0);
      Sv.vx = -100;
      Sv.vy = -300;
      Sv.vz = 300;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FIRE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, 0);
      EM34_FP(pEm)->Fire_timer = 300;
      pP = &pEm->pSin_parts_ptr[5];
      pP->pTmd = *(ulong *)Em34_part5_tmd_alt;
      pP = &pEm->pSin_parts_ptr[8];
      pP->pTmd = Em34_part8_tmd_alt;
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 = 0x80;
        pEm->Move_no++;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      break;
    case 3:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 4;
        pEm->Sce_free1 = 0x80;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      break;
  }
}

void Em34_sce0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pW;
  SVECTOR Sv = {350, 1030, -26, 0};
  PARTS_W *pP;
  long n;

  pW = EM34_FP(pEm)->pTarget_pl;
  if (pEm->Sce_free1 & 0x4000) {
    EM34_FP(pEm)->Head_mode = 1;
    pEm->Sce_free1 &= ~0x4000;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      pEm->Routine_2 = 1;
      Snd_se_enem(11, pEm);
      pEm->Spd_x = 0;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 |= 0x80;
        SET_MOTION(pEm, 0x1A, 0, 0, 0);
      }
      break;
    case 2:
      Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 3:
      SET_MOTION(pEm, 0x19, 0, 0, 0);
      pEm->Routine_2 = 4;
      n = 6;
      if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_RECOIL) {
        n = 11;
      }
      Esp_call(ESP_BIT(1, 0, n, ESP_SHELL), ESP_MAG_DIR(0x1000, (ushort)pEm->Cdir_y + EM34_FP(pEm)->Aim_twist),
                  &pEm->pSin_parts_ptr[17].Workm, &Sv, 0);
      Snd_se_enem(7, pEm);
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 |= 0x80;
        SET_MOTION(pEm, 0x1A, 0, 0, 0);
      }
      break;
    case 5:
      SET_MOTION(pEm, 0x18, 0, 0, 0);
      pEm->Routine_2 = 6;
    case 6:
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        pEm->Routine_2 = 9;
        pEm->Sce_free1 |= 0x80;
      }
      break;
    case 7:
      SET_MOTION(pEm, 0x1B, 0, 0, 0);
      pEm->Routine_2 = 8;
    case 8:
      if (pEm->Move_cnt == 12) {
        Sv.vx = 300;
        Sv.vy = 500;
        Sv.vz = 0;
        pP = pEm->pSin_parts_ptr + 17;
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
        Sv.vy = -1500;
        pP = pEm->pSin_parts_ptr + 17;
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(1, 0, 0x13, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, &Sv, 0);
      }
      if (Joint_move(pEm, Kan, Seq, 0x10200)) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 |= 0x80;
        SET_MOTION(pEm, 0x1A, 0, 0, 0);
      }
      break;
    case 9:
      break;
  }
  if (!(pEm->Sce_free1 & 0x8000)) {
    Em34_foot_lock(pEm, 0, 1);
  }
}

void Em34_sce0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x80);
      break;
    case 2:
      SET_MOTION(pEm, 6, 0, 0x1F, 0);
      pEm->Routine_2 = 3;
    case 3:
      Joint_move(pEm, Kan, Seq, 0x80);
      break;
  }
}

void Em34_sce0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;
  long Dx;
  long Dz;
  long D;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x17, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Type |= TYPE_SCE;
      EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
      EM34_FP(pEm)->pSyo->Routine_2 = 0;
      EM34_FP(pEm)->pSyo->Routine_3 = 0;
      Snd_se_enem(2, pEm);
    case 1:
      if (pEm->Move_cnt < 104 && pEm->Move_cnt % 7 == 1) {
        pP = pEm->pSin_parts_ptr + 3;
        Sv.vx = 100 - (Rnd() & 1) * 200;
        Sv.vy = 0;
        Sv.vz = 100 - (Rnd() & 1) * 200;
        Esp_call(ESP_BIT(4, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xF00, Rnd() << 4), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 5;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x800, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 88) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 |= 1;
      }
      if (pEm->Move_cnt == 52) {
        Snd_se_enem(15, pEm);
        pP = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
      }
      if (pEm->Move_cnt == 60) {
        pP = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, 0), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, 0), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 3;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, 0), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 6;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, 0), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 1;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x40;
        COLOR_CH_FP(pP)->Color2 = 0x202030;
        pP = pEm->pSin_parts_ptr + 3;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x40;
        COLOR_CH_FP(pP)->Color2 = 0x202030;
        pP = pEm->pSin_parts_ptr + 6;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x40;
        COLOR_CH_FP(pP)->Color2 = 0x202030;
      }
      if (pEm->Move_cnt == 18 || pEm->Move_cnt == 38 || pEm->Move_cnt == 56 || pEm->Move_cnt == 82) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
        EM34_FP(pEm)->pSyo->Routine_2 = 1;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
        Snd_se_enem(2, pEm);
      }
      break;
    case 2:
      SET_MOTION(pEm, pEm->Sce_free0, 0, 0x1F, 0);
      pEm->Routine_2 = 3;
      pEm->Timer1 = (Rnd() & 0x1F) + 30;
      pEm->Timer0 = (Rnd() & 0xF) + 15;
    case 3:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x80);
      Add_speedXZ(pEm, 0);
      Dx = (pEm->Dest_x - pEm->Pos_x) >> 1;
      Dz = (pEm->Dest_z - pEm->Pos_z) >> 1;
      D = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
      if (D < 300) {
        pEm->Sce_free1 |= 2;
      }
      if (!pEm->Timer1--) {
        pEm->Timer1 = (Rnd() & 0x1F) + 60;
        Snd_se_enem(Rnd() % 3 + 13, pEm);
      }
      if (pEm->Move_cnt % 7 == 1) {
        pP = pEm->pSin_parts_ptr + 3;
        Sv.vx = 100 - (Rnd() & 1) * 200;
        Sv.vy = 0;
        Sv.vz = 100 - (Rnd() & 1) * 200;
        Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0xA00, Rnd() << 4), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 5;
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x800, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      break;
    case 4:
      SET_MOTION(pEm, 0x17, 0, 0x1F, 0);
      pEm->Routine_2 = 5;
      Snd_se_enem(11, pEm);
      EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
      EM34_FP(pEm)->pSyo->Routine_2 = 0;
      EM34_FP(pEm)->pSyo->Routine_3 = 0;
    case 5:
      if (pEm->Move_cnt == 17 || pEm->Move_cnt == 35) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
        EM34_FP(pEm)->pSyo->Routine_2 = 1;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
      }
      if (pEm->Move_cnt == 50) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
        EM34_FP(pEm)->pSyo->Routine_2 = 0;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
      }
      if (pEm->Move_cnt == 67 || pEm->Move_cnt == 90) {
        EM34_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM34_FP(pEm)->pSyo->Routine_1 = 0xB;
        EM34_FP(pEm)->pSyo->Routine_2 = 1;
        EM34_FP(pEm)->pSyo->Routine_3 = 0;
        Snd_se_enem(2, pEm);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 6;
        pEm->Sce_free1 |= 4;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      break;
  }
}

EM34_FN Pldamage_Em34_tbl[4] = {Em34_pldm00, Em34_pldm01, Em34_pldm02, Em34_pldm02};
void Em34_Dead(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage = (KAGE_WORK *)pEm->pKage_work;

  switch (pEm->Routine_1) {
    case 0:
      pEm->Neck_flg |= NECK_OFF;
      pEm->At_no = 0;
      pEm->Life = -1;
      pEm->Routine_1 = 1;
      Em_dead_flg_on(pEm);
      pEm->Timer2 = 120;
    case 1:
      if ((uchar)Get_le32(&pKage->Prim[0].Code) != 0x10) {
        pKage->Prim[0].Code -= Swap32(0x10001);
        pKage->Prim[1].Code -= Swap32(0x10001);
      }
      if ((Get_le32(&pKage->Prim[0].Code) & 0xFF00) != 0xAF00) {
        pKage->Prim[0].Code += Swap32(0x100);
        pKage->Prim[1].Code += Swap32(0x100);
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      if (!pEm->Timer2) {
        pEm->Routine_1 = 2;
      }
      break;
    case 2:
      break;
  }
}

void Pldamege_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em34_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em34_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar A[3] = {1, 2, 3};
  uchar B[3] = {0x21, 0x16, 0x00};
  short Ox;
  short Oz;
  short Dir;
  short K;
  ENEMY_WORK *pE;

  pE = pEm->pEnemy_ptr;
  pEm->Timer3 = pEm->Timer3 % 3;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Damage_no = 0x18;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pE->Cdir_y + ANG_180, 0x100);
      }
      if (pEm->Move_cnt == 0 || pEm->Move_cnt == 20 || pEm->Move_cnt == 30 || pEm->Move_cnt == 35 || pEm->Move_cnt == 37 ||
          pEm->Move_cnt == 39) {
        Rumble_pulse(2, 0);
        Rumble_set(3, 150, 0);
      }
      Ox = pEm->Pos_x;
      Oz = pEm->Pos_z;
      Dir = pEm->Cdir_y;
      pEm->Cdir_y = pE->Cdir_y + ANG_180;
      pEm->Cdir_y += ANG_180;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y = Dir;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Ox)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Oz)) >> 3;
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        SET_MOTION_W(pEm, A[pEm->Timer3]);
        Rumble_ramp(60, 150, 0, 0);
        if (pEm->Timer3 == 2) {
          SET_ROUTINE(pEm, RT_EM_DAMAGE, 2, 0, 0);
        }
      }
      break;
    case 2:
      pEm->Cdir_y += ANG_180;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x += pEm->Spd_x * 4 / 10;
      if (pEm->Move_cnt < B[pEm->Timer3]) {
        Null_pos_set(pEm, Kan, Seq, 0);
      }
      pEm->Cdir_y -= ANG_180;
      if (pEm->Move_cnt == B[pEm->Timer3]) {
        Snd_se_stad(((Rnd() & 1) + 1) | 0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      if (Get_le16(pEm->pNow_seq) & 0x800) {
        Snd_se_stad(0x10229, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Rumble_pulse(3, 0);
        Rumble_set(4, 250, 0);
        Rumble_pulse(2, 10);
        Rumble_set(6, 120, 10);
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 3;
        pEm->Timer2 = 50;
        if (pEm->Life < 100) {
          pEm->Timer2 = 80;
        }
        if (pEm->Life < 40) {
          pEm->Timer2 = 120;
        }
        SET_MOTION(pEm, 6, 0, 7, 0);
        pEm->Be_flg &= ~BE_GRAB;
        pE->Be_flg &= ~BE_GRAB;
        if (pEm->Timer3) {
          pEm->Cdir_y += ANG_180;
        }
        pEm->Timer0 = pEm->At_d;
        pEm->At_d = 50;
        pEm->At_w = 50;
      }
      if (pEm->Move_cnt >= B[pEm->Timer3] + 1) {
        Add_speedXZ(pEm, ANG_180);
      }
      break;
    case 3:
      K = Gacha_ch();
      pEm->Timer2 -= K * 2 + 1;
      if (pEm->Timer2 < 0) {
        pEm->Routine_2 = 5;
      }
      Joint_move2(pEm, Kan, Seq, 0x200);
      pEm->Move_cnt = 0;
      if (K) {
        pEm->Routine_2 = 4;
        pEm->Timer3 = (Rnd() & 3) + 1;
      }
      break;
    case 4:
      K = Gacha_ch();
      pEm->Timer2 -= K * 5 + 1;
      Joint_move2(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt > pEm->Timer3) {
        pEm->Move_cnt = 0;
        pEm->Routine_2 = 3;
        pEm->Hokan_flg = 7;
      }
      if (pEm->Timer2 < 0) {
        pEm->Routine_2 = 5;
      }
      break;
    case 5:
      pEm->Routine_2 = 6;
      pEm->Timer3 = 0;
    case 6:
      pEm->At_d += 10;
      pEm->At_w += 10;
      if (pEm->At_d > pEm->Timer0) {
        pEm->At_d = pEm->Timer0;
        pEm->At_w = pEm->Timer0;
      }
      if (Gacha_ch() && pEm->Life > 20) {
        pEm->Timer3 = 1;
      }
      if (!(pEm->Move_cnt & 1) && pEm->Timer3 && pEm->Move_cnt < 48) {
        Joint_move2(pEm, Kan, Seq, 0x200);
        pEm->Timer3 = 0;
        pEm->At_d += 10;
        pEm->At_w += 10;
      }
      if (pEm->At_d == pEm->Timer0) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        pEm->Neck_flg &= ~NECK_FORWARD;
        pEm->At_d = pEm->Timer0;
        pEm->At_w = pEm->Timer0;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

void Em34_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[3] = {1, 2, 3};
  ENEMY_WORK *pTg;
  short X;
  short Z;

  pTg = pEm->pEnemy_ptr;
  pEm->Timer3 %= 3;
  switch (pEm->Routine_2) {
    case 0:
      pEm->At_d = pEm->Timer0;
      pEm->At_w = pEm->Timer0;
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Damage_no = 0x18;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pTg->Cdir_y + ANG_180, 64);
      }
      if (pEm->Move_cnt == 0 || pEm->Move_cnt == 20 || pEm->Move_cnt == 30 || pEm->Move_cnt == 35 ||
          pEm->Move_cnt == 37 || pEm->Move_cnt == 39) {
        Rumble_pulse(2, 0);
        Rumble_set(3, 150, 0);
      }
      X = pEm->Pos_x;
      Z = pEm->Pos_z;
      pEm->Cdir_y += ANG_180;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= ANG_180;
      pEm->Pos_x -= pEm->Hokan_flg * (pEm->Pos_x - X) >> 3;
      pEm->Pos_z -= pEm->Hokan_flg * (pEm->Pos_z - Z) >> 3;
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_EM_DAMAGE, 0, 2, 0);
        SET_MOTION_W(pEm, Tbl[pEm->Timer3]);
        if (pEm->Timer3 == 2) {
          SET_ROUTINE(pEm, RT_EM_DAMAGE, 2, 0, 0);
        }
        Rumble_ramp(60, 150, 0, 0);
      }
  }
}

void Em34_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  PARTS_W *pP;

  pE = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      if (pEm->Life > 0) {
        Pl_life_down(5, 1);
      }
      pEm->Timer1 = 39;
      if (pEm->Life < 100) {
        pEm->Timer1 = 70;
      }
      if (pEm->Life < 40) {
        pEm->Timer1 = 110;
      }
      if (pEm->Life < 20) {
        pEm->Timer1 = 150;
      }
      if (pEm->Life < 0) {
        pEm->Timer1 = 10000;
      }
      Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    case 1:
      pEm->Cdir_y += ANG_180;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= ANG_180;
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Be_flg &= ~BE_GRAB;
        pE->Be_flg &= ~BE_GRAB;
      }
      if (pEm->Life >= 0) {
        pEm->Timer1 -= Gacha_ch() * 3 + 1;
        if (pEm->Move_cnt <= 40 && pEm->Timer1 < 0) {
          SET_MOTION(pEm, 4, 0, 7, 0);
          pEm->Routine_2 = 3;
          pE->Routine_2 = 2;
          Snd_se_stad(0x1000B, (struct SND_POS *)&pEm->Pos_x, 0, 0);
          break;
        }
      }
      if (pEm->Move_cnt == 40) {
        Pl_life_down(500, 0);
        G.System_flg |= SYS_EM_KILL;
      }
      if (pEm->Move_cnt == 60) {
        Snd_se_stad(0x10003, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        pEm->Neck_flg |= NECK_OFF;
        pP = pEm->pSin_parts_ptr + 1;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x302020;
        COLOR_CH_FP(pP)->Color2 = 0x403040;
        pP = pEm->pSin_parts_ptr;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x302020;
        COLOR_CH_FP(pP)->Color2 = 0x403040;
        pP = pEm->pSin_parts_ptr + 2;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x302020;
        COLOR_CH_FP(pP)->Color2 = 0x403040;
        pP = pEm->pSin_parts_ptr + 5;
        pP->Be_flg2 |= BE2_COLOR_CH;
        COLOR_CH_FP(pP)->Color1 = 0x302020;
        COLOR_CH_FP(pP)->Color2 = 0x403040;
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        pEm->Neck_flg &= ~NECK_FORWARD;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      Add_speedXZ(pEm, ANG_180);
      break;
  }
}

void Pldie_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em34_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em34_pldie00(void) {
}

void Em34_foot_lock(ENEMY_WORK *pEm, ulong Kan, long No) {
  PARTS_W *pP;
  MATRIX M;

  pP = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &M);
  CompM((MATRIX *)&M, (MATRIX *)pP[9].M, &M);
  pP += No * 3 + 12;
  CompM((MATRIX *)&M, (MATRIX *)pP[-2].M, &M);
  CompM((MATRIX *)&M, (MATRIX *)pP[-1].M, &M);
  CompM((MATRIX *)&M, (MATRIX *)pP->M, &M);
  pEm->Pos_x -= M.t[0] - pP->Workm.t[0];
  pEm->Pos_z -= M.t[2] - pP->Workm.t[2];
}

void Em34_set_blood(ENEMY_WORK *pEm) {
  int Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
  SVECTOR Sv;
  long Unused;
  long Dir;
  PARTS_W *pP;

  Unused = 0;
  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
  Dir -= pEm->Cdir_y;
  if (!(pEm->Damage_flg & (DMGF_FREEZE | DMGF_ACID))) {
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 0x40 - (Rnd() & 0x7F);
      Sv.vy = 1500;
      Sv.vz = 0x40 - (Rnd() & 0x7F);
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, Dir), &pP->Workm, &Sv, 0);
    } else if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_HIGH) {
      pP = pEm->pSin_parts_ptr + 2;
      Sv.vx = 0x40 - (Rnd() & 0x7F);
      Sv.vy = 0;
      Sv.vz = 0x40 - (Rnd() & 0x7F);
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, Dir), &pP->Workm, &Sv, 0);
    } else {
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 0x40 - (Rnd() & 0x7F);
      Sv.vy = 200;
      Sv.vz = 0x40 - (Rnd() & 0x7F);
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(Rnd() * 2 + 0x1000, Dir), &pP->Workm, &Sv, 0);
    }
    if (pEm->Damage_no == 5) {
      Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Dir + 128 - Rnd()), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Dir + 128 - Rnd()), &pP->Workm, &Sv, 0);
    }
  }
}

void Em34_head_jerk(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  uchar Tbl[8] = {8, 12, 0xF8, 0xF4, 0xFC, 0, 4, 0};
  MATRIX M;
  PARTS_W *pP;

  if (EM34_FP(pEm)->Rocket_timer) {
    EM34_FP(pEm)->Rocket_timer--;
  }
  switch (EM34_FP(pEm)->Head_mode) {
    case 1:
      EM34_FP(pEm)->Head_dir = Tbl[Rnd() & 7];
      EM34_FP(pEm)->Head_mode = 2;
      EM34_FP(pEm)->Head_cnt = 0;
      EM34_FP(pEm)->Head_sign = 1;
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        EM34_FP(pEm)->Head_sign = -1;
      }
    case 2:
      pP = pEm->pSin_parts_ptr + 1;
      Sv.vx = 0;
      Sv.vy = EM34_FP(pEm)->Head_sign * -(EM34_FP(pEm)->Head_cnt * EM34_FP(pEm)->Head_dir * 8);
      Sv.vz = EM34_FP(pEm)->Head_sign * -(EM34_FP(pEm)->Head_cnt * 8 * 8);
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP->M, &M);
      if (EM34_FP(pEm)->Head_cnt++ > 2) {
        EM34_FP(pEm)->Head_mode = 3;
        EM34_FP(pEm)->Head_cnt = 16;
      }
      break;
    case 3:
      pP = pEm->pSin_parts_ptr + 1;
      Sv.vx = 0;
      Sv.vy = EM34_FP(pEm)->Head_sign * -(EM34_FP(pEm)->Head_cnt * EM34_FP(pEm)->Head_dir);
      Sv.vz = EM34_FP(pEm)->Head_sign * -(EM34_FP(pEm)->Head_cnt * 8);
      RotMatrix(&Sv, &M);
      MulMatrix((MATRIX *)pP->M, &M);
      if (!EM34_FP(pEm)->Head_cnt--) {
        EM34_FP(pEm)->Head_mode = 0;
      }
      break;
    case 0:
      break;
  }
}

void Em34_launcher_drop(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  short Y;
  PARTS_W *pP;

  if (EM34_FP(pEm)->Flg & EM34_FLG_LAUNCHER_THROWN && !(EM34_FP(pEm)->Flg & EM34_FLG_LAUNCHER_LANDED)) {
    pP = &pEm->pSin_parts_ptr[17];
    switch (EM34_LAUNCHER_FP(pP)->Step) {
      case 0:
        break;
      case 1:
        EM34_LAUNCHER_FP(pP)->Step = 2;
        EM34_LAUNCHER_FP(pP)->Dir_y = 0;
        EM34_LAUNCHER_FP(pP)->Cnt = 2;
        pP->pSuper = (MATRIX *)&IDMATRIX;
        MulLMatrix((MATRIX *)&IDMATRIX, (MATRIX *)&pP->Workm, (MATRIX *)pP->M);
        EM34_LAUNCHER_FP(pP)->Spd = 100;
        EM34_LAUNCHER_FP(pP)->Dir_y = pEm->Cdir_y + 0x900;
        Sv.vx = 300;
        Sv.vy = 500;
        Sv.vz = 0;
        Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
        Sv.vx = 300;
        Sv.vy = -1500;
        Sv.vz = 0;
        Esp_call(ESP_BIT(1, 0, 0x12, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      case 2:
        Y = Sca_get_ground((VECTOR *)&pP->Workm.t[0], 400, 0x2000, 0);
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 68;
        RotMatrix(&Sv, &M);
        MulMatrix((MATRIX *)pP->M, &M);
        EM34_LAUNCHER_FP(pP)->Spd += 25;
        pP->Pos_y += EM34_LAUNCHER_FP(pP)->Spd;
        if (pEm->Ground - 400 < pP->Pos_y) {
          pP->Pos_y = pEm->Ground - 400;
          EM34_LAUNCHER_FP(pP)->Spd = EM34_LAUNCHER_FP(pP)->Spd >> 2;
          EM34_LAUNCHER_FP(pP)->Spd = EM34_LAUNCHER_FP(pP)->Spd * -1;
          if (--EM34_LAUNCHER_FP(pP)->Cnt == 0) {
            EM34_LAUNCHER_FP(pP)->Step = 3;
            EM34_LAUNCHER_FP(pP)->Cnt = 0;
            EM34_LAUNCHER_FP(pP)->Spd = 150;
          }
          Snd_se_enem(6, pEm);
        }
        if (Y == pEm->Ground) {
          Sv.vx = 0;
          Sv.vy = EM34_LAUNCHER_FP(pP)->Dir_y;
          Sv.vz = 0;
          RotMatrix(&Sv, &M);
          Sv.vx = 150;
          Sv.vy = 0;
          Sv.vz = 0;
          ApplyMatrixSV(&M, &Sv, &Sv);
          pP->Pos_x += Sv.vx;
          pP->Pos_z += Sv.vz;
        }
        if ((pP->Poly_rgb & 0xff) != 0x30) {
          pP->Poly_rgb -= 0x10101;
        }
        break;
      case 3:
        Sv.vx = 0;
        Sv.vy = 32;
        Sv.vz = 0;
        RotMatrix(&Sv, &M);
        MulMatrix((MATRIX *)pP->M, &M);
        Y = Sca_get_ground((VECTOR *)&pP->Workm.t[0], 400, 0x2000, 0);
        if (Y == pEm->Ground) {
          Sv.vx = 0;
          Sv.vy = EM34_LAUNCHER_FP(pP)->Dir_y;
          Sv.vz = 0;
          RotMatrix(&Sv, &M);
          Sv.vx = EM34_LAUNCHER_FP(pP)->Spd;
          Sv.vy = 0;
          Sv.vz = 0;
          ApplyMatrixSV(&M, &Sv, &Sv);
          pP->Pos_x += Sv.vx;
          pP->Pos_z += Sv.vz;
          EM34_LAUNCHER_FP(pP)->Spd -= EM34_LAUNCHER_FP(pP)->Cnt * 20;
          EM34_LAUNCHER_FP(pP)->Cnt++;
          if (EM34_LAUNCHER_FP(pP)->Spd < 0) {
            EM34_LAUNCHER_FP(pP)->Step = 4;
          }
        } else {
          EM34_LAUNCHER_FP(pP)->Step = 4;
        }
        break;
      case 4:
        Esp_call(ESP_BIT(1, 0, 2, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
        EM34_FP(pEm)->Flg |= EM34_FLG_LAUNCHER_LANDED;
        pP->Be_flg2 |= BE2_BOMB;
        pP->Be_flg |= PBE_KEEP_WORKM;
        BOMB_FP(pP)->V0_x = 0;
        BOMB_FP(pP)->Cnt0 = 0;
        BOMB_FP(pP)->V0_z = 0;
        BOMB_FP(pP)->V0_y = -10;
        BOMB_FP(pP)->G = 0;
        BOMB_FP(pP)->Gxz = 0;
        pP->Poly_rgb = 0x202020;
        Esp_kill(0x1203, &pP->Workm);
        Snd_se_stad(0x1000D, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        break;
    }
  }
}

void Em34_dm_acid(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;

  if (!(pEm->Be_flg & BE_COAT)) {
    pEm->Be_flg |= BE_COAT;
    pEm->Status_flg |= ACT_COATED;
    Sv.vx = 0;
    Sv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - pEm->Cdir_y + 0x100;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 2042;
    Sv.vy = 0;
    Sv.vz = 0;
    ApplyMatrixSV(&M, (SVECTOR *)&Sv, (SVECTOR *)&pEm->Coat_x);
    pEm->Coat_type = 0x230;
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
    } else {
      pP = pEm->pSin_parts_ptr + 9;
      Sv.vx = 128 - Rnd();
      Sv.vy = -172 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
    }
    pP = pEm->pSin_parts_ptr + 1;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 9;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
}

void Em34_dm_fire(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  pEm->Status_flg |= ACT_BURNING;
  pP = pEm->pSin_parts_ptr + 13;
  Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(Rnd() * 16 + 0x1000, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 16 + 0xA00, 0), &pP->Workm, 0, 0);
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
    pP = pEm->pSin_parts_ptr + 11;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(Rnd() * 16 + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 16 + 0xA00, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr + 14;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(Rnd() * 16 + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 16 + 0xA00, 0), &pP->Workm, 0, 0);
  } else {
    pP = pEm->pSin_parts_ptr + 9;
    Sv.vx = 128 - Rnd();
    Sv.vy = -300;
    Sv.vz = 128 - Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(Rnd() * 16 + 0x1F00, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 16 + 0x1000, 0), &pP->Workm, &Sv, 0);
    pP = pEm->pSin_parts_ptr + 3;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(Rnd() * 16 + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 16 + 0xA00, 0), &pP->Workm, 0, 0);
  }
}

void Em34_dm_freeze(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;

  if (!(pEm->Be_flg & BE_COAT)) {
    pEm->Be_flg |= BE_COAT;
    pEm->Status_flg |= ACT_COATED;
    Sv.vx = 0;
    Sv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - pEm->Cdir_y + 0x100;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 3072;
    Sv.vy = 0;
    Sv.vz = 0;
    ApplyMatrixSV(&M, (SVECTOR *)&Sv, (SVECTOR *)&pEm->Coat_x);
    pEm->Coat_type = 0x40;
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
    } else {
      pP = pEm->pSin_parts_ptr + 9;
      Sv.vx = 128 - Rnd();
      Sv.vy = -172 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 8 + 0x800, 0), &pP->Workm, 0, 0);
    }
    pP = pEm->pSin_parts_ptr + 1;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 9;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
}

void Em34_wound_bleed(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if (EM34_FP(pEm)->Flg & EM34_FLG_WOUNDED) {
    if ((pEm->Move_cnt & 7) == 1) {
      Sv.vx = 11;
      Sv.vy = (Rnd() & 15) + 268;
      Sv.vz = 50;
      pP = pEm->pSin_parts_ptr + 5;
      Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
    }
    if ((pEm->Move_cnt & 7) == 4 && Rnd() & 1) {
      Sv.vx = 11;
      Sv.vy = 300;
      Sv.vz = 50;
      pP = pEm->pSin_parts_ptr + 5;
      Esp_call(ESP_BIT(2, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(2, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
    }
  }
}

void Em34_type3_bleed(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Type & TYPE_KIND_MASK) == EM34_TYPE_BURNT) {
    if ((pEm->Move_cnt & 15) == 1) {
      Sv.vx = 64 - (Rnd() & 127);
      Sv.vy = 0;
      Sv.vz = 64 - (Rnd() & 127);
      pP = pEm->pSin_parts_ptr + 6;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Sv, 0);
    }
    if ((pEm->Move_cnt & 15) == 4 && Rnd() & 1) {
      Sv.vx = 64 - (Rnd() & 127);
      Sv.vy = 0;
      Sv.vz = 64 - (Rnd() & 127);
      pP = pEm->pSin_parts_ptr + 6;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xC00, 0), &pP->Workm, &Sv, 0);
    }
  }
}

void Em34_dodge_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  long Div;
  long N;

  pPl = PL;
  EM34_FP(pEm)->Flg &= ~EM34_FLG_DODGE;
  if (EM34_FP(pEm)->Dodge_timer & 0x7F) {
    EM34_FP(pEm)->Dodge_timer--;
  }
  if (EM34_FP(pEm)->Dodge_timer & 0x80 && !(EM34_FP(pEm)->Dodge_timer & 0x7F)) {
    EM34_FP(pEm)->Flg |= EM34_FLG_DODGE;
    EM34_FP(pEm)->Dodge_timer &= 0x7F;
  }
  if (!(EM34_FP(pEm)->Dodge_timer & 0x80) &&
      (*(ulong *)&pPl->Routine_0 & Swap32(0xFFFF)) == Swap32(PL_MV_WEAPON << 8 | RT_MOVE) &&
      !Cdir_ck(pEm, pPl) && !Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 128) && G.Room_player_flg & ROOM_PL_SHOT) {
    Div = 0;
    if ((pPl->Type & PL_TYPE_WEAPON_MASK) == ITEM_ROCKET_LAUNCHER) {
      Div = 7000;
      if (!(Rnd() & 1)) {
        Div = 760;
      }
    }
    if ((pPl->Type & PL_TYPE_WEAPON_MASK) >= ITEM_G_LAUNCHER_GRENADE &&
        (pPl->Type & PL_TYPE_WEAPON_MASK) <= ITEM_G_LAUNCHER_FREEZE) {
      Div = 7000;
      if (!(Rnd() & 1)) {
        Div = 640;
      }
    }
    if (Div != 0) {
      N = (long)pEm->L_pl / Div - 5;
      if (N >= 0) {
        EM34_FP(pEm)->Dodge_timer = N | 0x80;
      }
    }
  }
}
