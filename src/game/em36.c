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
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sca.h"
#include "root_ck.h"
#include "om.h"
#include "pl_wep.h"
#include "item_id.h"
#include "em_id.h"

#define EM36_HIT_W (*(PL_HIT *)Em36_hit_w)

/* ENEMY_WORK.Type; bit 0 is set in MUTATE and HEAD_OFF */
#define EM36_TYPE_MUTATE 1      /* mutates: loses an arm, then his head */
#define EM36_TYPE_HIDDEN 2      /* dead and not drawn */
#define EM36_TYPE_HEAD_OFF 3    /* his head is off: goes by noise */
#define EM36_TYPE_IDLE 4        /* starts in move 0x10, which does nothing; cleared at once */
#define EM36_TYPE_CHASE 6       /* goes for the player until Goal_timer ends, then GOAL */
#define EM36_TYPE_GOAL 8        /* walks to Em36_goal_tbl[Goal_no], then CHASE */
#define EM36_TYPE_CHASE_R316 10 /* room 316: as CHASE, but does not change */
#define EM36_TYPE_GOAL_R316 12  /* room 316: as GOAL, but does not change */

/* ENEMY_WORK.Free of em36. Offsets are from the start of ENEMY_WORK. */
typedef struct EM36_FREE {
  ENEMY_WORK *pSyo;      /* 0x1CC: his tentacle (EM_TUISEKI_SYO), 0 if none */
  ushort Flg;            /* 0x1D0: EM36_FLG_* */
  uchar Reach_timer;     /* 0x1D2: count-down; no long reach (mv0c) while set */
  uchar Dodge_timer;     /* 0x1D3: 0x80 with a count-down; at 0 EM36_FLG_DODGE is set */
  uchar Atk_timer;       /* 0x1D4: count-down; no close attack (mv05) while set */
  uchar unk1D5;          /* 0x1D5 */
  short Goal_timer;      /* 0x1D6: count-down; at 0 Type 6 (after the player) and 8 (to the goal) swap */
  uchar Head_mode;       /* 0x1D8: hit jerk of the head */
  char Head_cnt;         /* 0x1D9 */
  char Head_sign;        /* 0x1DA */
  char Head_dir;         /* 0x1DB */
  uchar Head_morph_mode; /* 0x1DC: 1: the head takes its other shape */
  uchar unk1DD;          /* 0x1DD */
  uchar pad1DE[2];       /* 0x1DE */
  uchar Grab_timer;      /* 0x1E0: count-down to the next grab (mv0a) */
  uchar Mutate_no;       /* 0x1E1: stage 0-3, one per Em36_dm_mutate; 2: arm off, 3: head off */
  short Body_rate_spd;   /* 0x1E2: added to the shape rate of part 1 each tick */
  short Next_life;       /* 0x1E4: Type 1: a hit that leaves less starts the hurt state */
  short Hurt_timer;      /* 0x1E6: count-down of the hurt state; at 0 he falls */
  uchar Noise_timer;     /* 0x1E8: Type 3: count-down; he goes to Em36_noise_pos while set */
  uchar Atk_step;        /* 0x1E9: Type 3: next column of Em36_attack_tbl */
  short Blind_dir;       /* 0x1EA: where he strikes without his head */
  uchar Atk_row;         /* 0x1EC: Type 3: row of Em36_attack_tbl */
  uchar Goal_no;         /* 0x1ED: Em36_goal_tbl entry */
  short Evade_cnt;       /* 0x1EE: attacks the player got out of; past 10 the grab starts further into its motion */
  short Goal_ll;         /* 0x1F0: distance to the goal */
  short Area_ll;         /* 0x1F2: distance to the area point that starts the walk */
  uchar Area_pos_no;     /* 0x1F4: area point walked to, 1 or 2 */
  uchar Near_timer;      /* 0x1F5: count-down while the player is within 3000; at 0 mv0f */
  uchar Run_timer;       /* 0x1F6: count-down; no run (mv02) while set */
} EM36_FREE;

#define EM36_FP(pEm) ((EM36_FREE *)(pEm)->Free)

/* EM36_FREE.Flg bits */
#define EM36_FLG_NO_FLINCH 0x1     /* in a move a hit does not stop: Em36_Damage puts the move back */
#define EM36_FLG_NO_DIE 0x2        /* a killing hit leaves him at life 0 in his move; no wound knockdown */
#define EM36_FLG_DOWN 0x8          /* knocked down (Em36_dm5d, Em36_dm_mutate) until he is up again (Em36_mv08) */
#define EM36_FLG_DODGE 0x10        /* Em36_dodge_ck saw the player fire: the br sends him to the leap (mv09) */
#define EM36_FLG_WOUNDED 0x20      /* life fell below 400 once (Type 0) */
#define EM36_FLG_HURT 0x40         /* badly hurt (mv06), until he falls */
#define EM36_FLG_HEAD_OFF 0x80     /* his head is off (Em36_head_off, Type 3) */
#define EM36_FLG_ATK_SEQ 0x100     /* a row of Em36_attack_tbl is being played (Type 3) */
#define EM36_FLG_RUN_GRAB 0x200    /* the grab starts mid-motion and keeps his speed */
#define EM36_FLG_REACH_GRAB 0x400  /* the grab comes straight after the long reach (mv0d) */
#define EM36_FLG_SEE_PL 0x800      /* no wall between him and the player (Sca_ck_line), or the player is in routine 7.1 */
#define EM36_FLG_AREA_WALK 0x1000  /* walking to an Em36_r509_goal_tbl point: Root_ck aims there, not at the player */
#define EM36_FLG_MUTATE_WAIT 0x2000 /* Em36_dm_mutate waits for the end of his move */

/* em36: a Nemesis form (ID_TUISEKI*). */

void Em36_dodge_ck(ENEMY_WORK *);
void Em36_tentacle_move(ENEMY_WORK *);
void Em36_head_morph(ENEMY_WORK *);
void Em36_head_jerk(ENEMY_WORK *);
void Em36_bleed_0(ENEMY_WORK *);
void Em36_bleed_1(ENEMY_WORK *);
void Em36_bleed_2(ENEMY_WORK *);
void Em36_wound_bleed(ENEMY_WORK *);
void Em36_dm_fire(ENEMY_WORK *);
void Em36_dm_freeze(ENEMY_WORK *);
void Em36_dm_acid(ENEMY_WORK *);
void Em36_set_blood(ENEMY_WORK *);
void Em36_Scenario(ENEMY_WORK *, ulong, ulong);
void Em36_mutate_smoke(ENEMY_WORK *);
void Em36_arm_off(ENEMY_WORK *);
void Em36_head_off(ENEMY_WORK *);
void Em36_die00(ENEMY_WORK *, ulong, ulong);
void Em36_parts_off(ENEMY_WORK *);
void Em36_Init(ENEMY_WORK *, ulong, ulong);
void Em36_Move(ENEMY_WORK *, ulong, ulong);
void Em36_Damage(ENEMY_WORK *, ulong, ulong);
void Em36_Die(ENEMY_WORK *, ulong, ulong);
void Em36_Dead();
void Em36_move(ENEMY_WORK *, ulong, ulong);
void Em36_move_type01(ENEMY_WORK *, ulong, ulong);
void Em36_move_type02(ENEMY_WORK *, ulong, ulong);
void Em36_move_type03(ENEMY_WORK *, ulong, ulong);
void Em36_move_type06(ENEMY_WORK *, ulong, ulong);
void Em36_move_type08(ENEMY_WORK *, ulong, ulong);
void Em36_move_type0a(ENEMY_WORK *, ulong, ulong);
void Em36_move_type0c(ENEMY_WORK *, ulong, ulong);
void Em36_br00(ENEMY_WORK *);
void Em36_br01(ENEMY_WORK *);
void Em36_br02(ENEMY_WORK *);
void Em36_br03(ENEMY_WORK *);
void Em36_br04();
void Em36_br05();
void Em36_br06(ENEMY_WORK *);
void Em36_br07();
void Em36_br08();
void Em36_br09();
void Em36_br0a();
void Em36_br0b();
void Em36_br0c();
void Em36_br0d();
void Em36_br0e();
void Em36_br0f();
void Em36_br10();
void Em36_br11();
void Em36_br12();
void Em36_br13();
void Em36_br14(ENEMY_WORK *);
void Em36_mv00(ENEMY_WORK *, ulong, ulong);
void Em36_mv01(ENEMY_WORK *, ulong, ulong);
void Em36_mv02(ENEMY_WORK *, ulong, ulong);
void Em36_mv03(ENEMY_WORK *, ulong, ulong);
void Em36_mv04(ENEMY_WORK *, ulong, ulong);
void Em36_mv05(ENEMY_WORK *, ulong, ulong);
void Em36_mv06(ENEMY_WORK *, ulong, ulong);
void Em36_mv07(ENEMY_WORK *, ulong, ulong);
void Em36_mv08(ENEMY_WORK *, ulong, ulong);
void Em36_mv09(ENEMY_WORK *, ulong, ulong);
void Em36_mv0a(ENEMY_WORK *, ulong, ulong);
void Em36_mv0b(ENEMY_WORK *, ulong, ulong);
void Em36_mv0c(ENEMY_WORK *, ulong, ulong);
void Em36_mv0d(ENEMY_WORK *, ulong, ulong);
void Em36_mv0e();
void Em36_mv0f(ENEMY_WORK *, ulong, ulong);
void Em36_mv10();
void Em36_mv11(ENEMY_WORK *, ulong, ulong);
void Em36_mv12(ENEMY_WORK *, ulong, ulong);
void Em36_mv13(ENEMY_WORK *, ulong, ulong);
void Em36_br1_01(ENEMY_WORK *);
void Em36_mv1_01(ENEMY_WORK *, ulong, ulong);
void Em36_mv1_14(ENEMY_WORK *, ulong, ulong);
void Em36_br2_01(ENEMY_WORK *);
void Em36_br2_02(ENEMY_WORK *);
void Em36_br3_01(ENEMY_WORK *);
void Em36_mv3_01(ENEMY_WORK *, ulong, ulong);
void Em36_br4_01(ENEMY_WORK *pEm);
void Em36_br4_02(ENEMY_WORK *);
void Em36_br4_03(ENEMY_WORK *);
void Em36_br5_01(ENEMY_WORK *);
void Em36_dm00(ENEMY_WORK *, ulong, ulong);
void Em36_dm0c(ENEMY_WORK *, ulong, ulong);
void Em36_dm54(ENEMY_WORK *, ulong, ulong);
void Em36_dm5d(ENEMY_WORK *, ulong, ulong);
void Em36_dm_mutate(ENEMY_WORK *, ulong, ulong);
void Em36_sce00(ENEMY_WORK *, ulong, ulong);
void Em36_sce01(ENEMY_WORK *, ulong, ulong);
void Em36_sce02(ENEMY_WORK *, ulong, ulong);
void Em36_sce03(ENEMY_WORK *, ulong, ulong);
void Em36_sce04(ENEMY_WORK *, ulong, ulong);
void Em36_sce05(ENEMY_WORK *, ulong, ulong);
void Em36_sce06();
void Em36_sce07();
void Em36_sce08();
void Em36_sce09();
void Em36_sce0a();
void Em36_sce0b(ENEMY_WORK *, ulong, ulong);
void Em36_pldm00(ENEMY_WORK *, ulong, ulong);
void Em36_pldm02(ENEMY_WORK *, ulong, ulong);
void Pldamege_Em136(ENEMY_WORK *, ulong, ulong);
void Pldie_Em136(ENEMY_WORK *, ulong, ulong);
void Em136(ENEMY_WORK *);

uchar Em36_hit_w[0x10];
extern long Em36_goal_tbl[2][4];
extern VECTOR Em36_r509_goal_tbl[5][3];
extern void (*Em36_routine_0[9])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern long Em36_noise_pos[4];
extern void (*Em36_move_type[14])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Em36_br[21])(ENEMY_WORK *pEm);
extern void (*Em36_mv[20])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void *Em36_br1[21];
extern void *Em36_mv1[21];
extern void (*Em36_br2[21])(ENEMY_WORK *pEm);
extern void (*Em36_br3[21])(ENEMY_WORK *pEm);
extern void (*Em36_mv3[21])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Em36_br4[21])(ENEMY_WORK *pEm);
extern void (*Em36_br5[21])(ENEMY_WORK *pEm);
extern uchar Em36_attack_tbl[8][8];
extern void *Em36_dm[32][3];
extern void *Em36_dm_type1[33];
extern void (*Em36_sce[12])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Pldamage_Em36_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern uchar lbl_80201888[0xC];
extern short Em36_dodge_mv05_0[4];
extern short Em36_dodge_mv05_1[4];
extern short Em36_dodge_mv0a_0[4];
extern short Em36_dodge_mv0a_1[4];
extern short Em36_dodge_mv0c_0[4];
extern short Em36_dodge_mv0c_1[4];
extern short Em36_dodge_mv0f_0[4];
extern short Em36_dodge_mv0f_1[4];
extern short Em36_dodge_mv0f_2[4];
extern short Em36_dodge_mv0f_3[4];
extern short Em36_dodge_mv12_0[4];
extern short Em36_dodge_mv12_1[4];
extern void (*Pldie_Em36_tbl[2])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

long Em36_goal_tbl[2][4] = {{-8200, 0, -26600, 0}, {-17000, 0, -12000, 0}};
/* Per area: [0] starts it within 3000, then he heads for the nearer of [1] and [2]. */
VECTOR Em36_r509_goal_tbl[5][3] = {
  {{-12070, 0, -22500, 0}, {-12000, 0, -24900, 0}, {-12000, 0, -17800, 0}},
  {{-12070, 0, -17370, 0}, {-12000, 0, -21700, 0}, {-12000, 0, -13300, 0}},
  {{-12070, 0, -11660, 0}, {-11900, 0, -16800, 0}, {-16800, 0, -11900, 0}},
  {{-23580, 0, -11660, 0}, {-18700, 0, -11800, 0}, {-20000, 0, -18100, 0}},
  {{-23580, 0, -22500, 0}, {-20000, 0, -18100, 0}, {-20000, 0, -18100, 0}},
};
void (*Em36_routine_0[9])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {(void *)Em36_Init, Em36_Move, Em36_Damage, Em36_Die, Em36_Scenario, (void *)0x00000000, (void *)0x00000000, Em36_Dead};
long Em36_noise_pos[4] = {0, 0, 0, 0}; /* where Jill last ran or fired (Type 3) */
void (*Em36_move_type[14])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_move, Em36_move_type01, Em36_move_type02, Em36_move_type03, Em36_move, Em36_move_type01, Em36_move_type06, Em36_move_type01, Em36_move_type08, Em36_move_type01, Em36_move_type0a, Em36_move_type01, Em36_move_type0c, Em36_move_type01};
void (*Em36_br[21])(ENEMY_WORK *pEm) = {Em36_br00, Em36_br01, Em36_br02, Em36_br03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
void (*Em36_mv[20])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_mv00, Em36_mv01, Em36_mv02, Em36_mv03, Em36_mv04, Em36_mv05, Em36_mv06, Em36_mv07, Em36_mv08, Em36_mv09, Em36_mv0a, Em36_mv0b, Em36_mv0c, Em36_mv0d, Em36_mv0e, Em36_mv0f, Em36_mv10, Em36_mv11, Em36_mv12, Em36_mv13};
void *Em36_br1[21] = {Em36_br00, Em36_br1_01, Em36_br02, Em36_br03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
void *Em36_mv1[21] = {Em36_mv00, Em36_mv1_01, Em36_mv02, Em36_mv03, Em36_mv04, Em36_mv05, Em36_mv06, Em36_mv07, Em36_mv08, Em36_mv09, Em36_mv0a, Em36_mv0b, Em36_mv0c, Em36_mv0d, Em36_mv0e, Em36_mv0f, Em36_mv10, Em36_mv11, Em36_mv12, Em36_mv13, Em36_mv1_14};
void (*Em36_br2[21])(ENEMY_WORK *pEm) = {Em36_br00, Em36_br2_01, Em36_br2_02, Em36_br03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
void (*Em36_br3[21])(ENEMY_WORK *pEm) = {Em36_br00, Em36_br3_01, Em36_br02, Em36_br03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
void (*Em36_mv3[21])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_mv00, Em36_mv3_01, Em36_mv02, Em36_mv03, Em36_mv04, Em36_mv05, Em36_mv06, Em36_mv07, Em36_mv08, Em36_mv09, Em36_mv0a, Em36_mv0b, Em36_mv0c, Em36_mv0d, Em36_mv0e, Em36_mv0f, Em36_mv10, Em36_mv11, Em36_mv12, Em36_mv13, Em36_mv1_14};
void (*Em36_br4[21])(ENEMY_WORK *pEm) = {Em36_br00, Em36_br4_01, Em36_br4_02, Em36_br4_03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
void (*Em36_br5[21])(ENEMY_WORK *pEm) = {Em36_br00, Em36_br5_01, Em36_br4_02, Em36_br4_03, Em36_br04, Em36_br05, Em36_br06, Em36_br07, Em36_br08, Em36_br09, Em36_br0a, Em36_br0b, Em36_br0c, Em36_br0d, Em36_br0e, Em36_br0f, Em36_br10, Em36_br11, Em36_br12, Em36_br13, Em36_br14};
uchar Em36_attack_tbl[8][8] = {{0x05, 0x0F, 0x0A, 0x0C, 0x12, 0x0F, 0x0A, 0x80}, {0x0A, 0x12, 0x0C, 0x05, 0x0F, 0x80, 0x80, 0x80}, {0x0F, 0x0F, 0x0F, 0x05, 0x0A, 0x12, 0x80, 0x80}, {0x0C, 0x0F, 0x05, 0x0A, 0x0F, 0x0F, 0x0A, 0x80}, {0x05, 0x12, 0x0A, 0x12, 0x0F, 0x80, 0x80, 0x80}, {0x0A, 0x12, 0x05, 0x0A, 0x0F, 0x0A, 0x80, 0x80}, {0x0F, 0x12, 0x0F, 0x0A, 0x05, 0x0F, 0x0A, 0x80}, {0x12, 0x0F, 0x12, 0x0C, 0x80, 0x80, 0x80, 0x80}};
short Em36_dodge_mv05_0[4] = {2000, 500, 2000, 500};
short Em36_dodge_mv05_1[4] = {2000, -500, 2000, 500};
short Em36_dodge_mv0a_0[4] = {2500, 500, 2500, 500};
short Em36_dodge_mv0a_1[4] = {2500, -500, 2500, 500};
short Em36_dodge_mv0c_0[4] = {1000, 800, 1000, 800};
short Em36_dodge_mv0c_1[4] = {1000, -800, 1000, 800};
short Em36_dodge_mv0f_0[4] = {1800, 0, 1000, 2500};
short Em36_dodge_mv0f_1[4] = {500, -2000, 2000, 2000};
short Em36_dodge_mv0f_2[4] = {-1500, -1500, 1500, 2000};
short Em36_dodge_mv0f_3[4] = {-1800, 0, 1500, 1500};
short Em36_dodge_mv12_0[4] = {1500, 500, 1500, 500};
short Em36_dodge_mv12_1[4] = {1500, -500, 1500, 500};
void (*Pldie_Em36_tbl[2])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_pldm00, 0};

void Em136(ENEMY_WORK *pEm) {
  long L0;
  ushort Seq;
  short Spd;
  long Area;
  ushort Snd;
  ENEMY_WORK *pPl;
  PARTS_W *pP;
  long *pPos;

  pPl = PL;
  pPos = &pPl->Pos_x;
  if (EM36_FP(pEm)->Noise_timer) {
    pPos = Em36_noise_pos;
  }
  if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_GOAL || (pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_GOAL_R316) {
    pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_AREA_WALK && *(short *)&pEm->Routine_0 != Swap16(6 << 8 | RT_MOVE) &&
      EM36_FP(pEm)->Mutate_no < 3) {
    Area = pEm->Sce_free3 & 0xf;
    pPos = ((long (*)[3][4])Em36_r509_goal_tbl)[Area][EM36_FP(pEm)->Area_pos_no];
  }
  Root_ck(pEm, (VECTOR *)pPos, 0, 0);
  EM36_FP(pEm)->Flg &= ~EM36_FLG_SEE_PL;
  pEm->Pos_y -= 400;
  pPl->Pos_y -= 400;
  if (!Sca_ck_line((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, 0x40, 1)) {
    EM36_FP(pEm)->Flg |= EM36_FLG_SEE_PL;
  }
  pEm->Pos_y += 400;
  pPl->Pos_y += 400;
  if (*(short *)&pPl->Routine_0 == Swap16(7 << 8 | RT_MOVE)) {
    EM36_FP(pEm)->Flg |= EM36_FLG_SEE_PL;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (!(pEm->Type & EM36_TYPE_MUTATE)) {
    Em36_dodge_ck(pEm);
  }
  (*Em36_routine_0[pEm->Routine_0])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  if (G.Stage_no == 4 && G.Room_no == 9) {
    if (pEm->Sce_free3 & 0x80) {
      Area = pEm->Sce_free3 & 0xf;
      if (!(EM36_FP(pEm)->Flg & EM36_FLG_AREA_WALK)) {
        pPos = ((long (*)[3][4])Em36_r509_goal_tbl)[Area][0];
        EM36_FP(pEm)->Area_ll = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
        if (EM36_FP(pEm)->Area_ll < 3000) {
          EM36_FP(pEm)->Flg |= EM36_FLG_AREA_WALK;
          EM36_FP(pEm)->Area_pos_no = 1;
          pPos = ((long (*)[3][4])Em36_r509_goal_tbl)[Area][1];
          L0 = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
          pPos = ((long (*)[3][4])Em36_r509_goal_tbl)[Area][2];
          if (L0 > SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z))) {
            EM36_FP(pEm)->Area_pos_no = 2;
          }
        }
      }
    } else {
      EM36_FP(pEm)->Flg &= ~EM36_FLG_AREA_WALK;
    }
  }
  Em36_tentacle_move(pEm);
  Em36_head_morph(pEm);
  Em36_head_jerk(pEm);
  if (pEm->Type & EM36_TYPE_MUTATE) {
    Em36_bleed_0(pEm);
    if (EM36_FP(pEm)->Mutate_no > 1) {
      Em36_bleed_1(pEm);
    }
    if (EM36_FP(pEm)->Mutate_no > 2) {
      Em36_bleed_2(pEm);
    }
  }
  if ((long)pEm->L_pl < 3000) {
    if (EM36_FP(pEm)->Near_timer) {
      EM36_FP(pEm)->Near_timer--;
    }
  } else {
    EM36_FP(pEm)->Near_timer = 120;
  }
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
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 &= ~BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 9;
      pP->Be_flg2 &= ~BE2_COAT_LIT;
    }
  }
  if (EM36_FP(pEm)->Atk_timer) {
    EM36_FP(pEm)->Atk_timer--;
  }
  if (EM36_FP(pEm)->Reach_timer) {
    EM36_FP(pEm)->Reach_timer--;
  }
  if (EM36_FP(pEm)->unk1D5) {
    EM36_FP(pEm)->unk1D5--;
  }
  if (EM36_FP(pEm)->Grab_timer) {
    EM36_FP(pEm)->Grab_timer--;
  }
  if (EM36_FP(pEm)->Run_timer) {
    EM36_FP(pEm)->Run_timer--;
  }
  Em_hit_y_set(pEm, 0xfe700002, 0x190000c);
  pEm->pEnemy_ptr = pPl;
  Rot_neck_em(pEm, pEm->Cdir_y);
  Spd = 0x200;
  if (pEm->Routine_0 == RT_DEAD || *(ulong *)&pEm->Routine_0 == Swap32(ROUTINE(RT_MOVE, 8, 3, 0))) {
    Spd = 0;
  }
  pP = pEm->pSin_parts_ptr + 1;
  SA_RATE(pP, 0) += EM36_FP(pEm)->Body_rate_spd;
  if (SA_RATE(pP, 0) >= 0x1000) {
    EM36_FP(pEm)->Body_rate_spd = -Spd;
  }
  if (SA_RATE(pP, 0) <= 0) {
    EM36_FP(pEm)->Body_rate_spd = Spd;
  }
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  Seq = Get_le16(pEm->pNow_seq);
  if (Seq & 0xf000) {
    Snd = (ushort)(Seq >> 12) - 1;
    if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_HEAD_OFF) {
      if (Snd != 11 && Snd != 12 && Snd != 13 && Snd != 14) {
        Snd_se_enem(Snd, pEm);
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    } else {
      Snd_se_enem(Snd, pEm);
    }
  }
}

void Em36_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  GAME_WORK *pG;
  ENEMY_WORK **ppE;
  ENEMY_WORK *pE;
  PARTS_W *pS;
  PARTS_W *pP;
  long R;

  pG = &G;
  R = Swap32(1);
  *(ulong *)&pEm->Routine_0 = R;
  pEm->Damage_cnt = 0;
  pEm->Status_flg |= ACT_HALF_BLAST;
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  EM36_FP(pEm)->Flg = 0;
  if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HIDDEN) {
    Kage_work_set(&pEm->pKage_work, 0, 0x3e80384, 0, pEm->pSin_parts_ptr->Workm.t);
  }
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
  if (pEm->Type & EM36_TYPE_MUTATE) {
    EM36_FP(pEm)->Next_life = pEm->Life - 250;
    pEm->Max_life = EM36_FP(pEm)->Next_life + 200;
  }
  pP = pEm->pSin_parts_ptr + 2;
  pP->Free[0] = 0;
  pP->Free[1] = 0;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  i = 6;
  pP = pEm->pSin_parts_ptr + 16;
  do {
    SA_RATE(pP, 0) = 0;
    SA_RATE(pP, 1) = 0;
    SA_RATE(pP, 2) = 0;
    SA_RATE(pP, 3) = 0;
    SA_RATE(pP, 4) = 0;
    SA_RATE(pP, 5) = 0;
    SA_RATE(pP, 6) = 0;
    pP++;
  } while (--i);
  pP = pEm->pSin_parts_ptr + 16;
  pS = pEm->pSin_parts_ptr + 4;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = 7;
  pP->Pos_y = 380;
  pP->Pos_z = 138;
  pP->Cdir_z = -100;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 2;
  SA_RATE(pP, 1) = 0x800;
  SA_RATE(pP, 2) = 0x800;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0xd9a;
  pP->Size_y = 0xc00;
  pP->Size_z = 0xd9a;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 17;
  pS = pEm->pSin_parts_ptr + 4;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = 162;
  pP->Pos_y = 230;
  pP->Pos_z = 8;
  pP->Cdir_z = -284;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 0;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0xd9a;
  pP->Size_y = 0x1000;
  pP->Size_z = 0xd9a;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 18;
  pS = pEm->pSin_parts_ptr + 4;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = -143;
  pP->Pos_y = 340;
  pP->Pos_z = -2;
  pP->Cdir_z = 284;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 4;
  SA_RATE(pP, 3) = 0xc00;
  SA_RATE(pP, 4) = 0x400;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0xd9a;
  pP->Size_y = 0x1000;
  pP->Size_z = 0xd9a;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 19;
  pS = pEm->pSin_parts_ptr + 1;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = -315;
  pP->Pos_y = -65;
  pP->Pos_z = 260;
  pP->Cdir_x = 150;
  pP->Cdir_y = 100;
  pP->Cdir_z = 200;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 6;
  SA_RATE(pP, 5) = 0x400;
  SA_RATE(pP, 6) = 0xc00;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0x1000;
  pP->Size_y = 0x1000;
  pP->Size_z = 0x1000;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 20;
  pS = pEm->pSin_parts_ptr + 1;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = -288;
  pP->Pos_y = -510;
  pP->Pos_z = -320;
  pP->Cdir_x = -200;
  pP->Cdir_y = 160;
  pP->Cdir_z = 400;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 0;
  SA_RATE(pP, 6) = 0x400;
  SA_RATE(pP, 0) = 0xc00;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0xe66;
  pP->Size_y = 0x119a;
  pP->Size_z = 0xe66;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 21;
  pS = pEm->pSin_parts_ptr + 1;
  pP->pSuper = &pS->Workm;
  pP->pOya_parts = (ulong *)pS;
  pP->Pos_x = -269;
  pP->Pos_y = 64;
  pP->Pos_z = -90;
  pP->Cdir_x = -80;
  pP->Cdir_y = -60;
  pP->Cdir_z = 400;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  MORPH_FP(pP)->Morph_no = 2;
  SA_RATE(pP, 1) = 0x800;
  SA_RATE(pP, 2) = 0x800;
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0xb33;
  pP->Size_y = 0x800;
  pP->Size_z = 0xb33;
  MORPH_FP(pP)->unk76 = 0;
  MORPH_FP(pP)->unk78 = 0;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg2 &= ~BE2_DRAW;
  pP = pEm->pSin_parts_ptr + 23;
  pP->Be_flg2 &= ~BE2_DRAW;
  if (G.Status_flg & STAT_TUISEKI) {
    pEm->Life = G.Tuiseki_life;
    i = 12;
    do {
      *(ulong *)&pEm->Free[(i - 1) << 2] = G.Tuiseki_free[i - 1];
    } while (--i);
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    EM36_FP(pEm)->Run_timer = (Rnd() & 0x1f) + 30;
    if ((Rnd() >> (Rnd() & 3)) & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM36_FP(pEm)->Run_timer = (Rnd() & 0x1f) + 150;
    }
  }
  EM36_FP(pEm)->Flg &= EM36_FLG_WOUNDED;
  EM36_FP(pEm)->Head_morph_mode = 0;
  EM36_FP(pEm)->unk1DD = 0;
  EM36_FP(pEm)->Grab_timer = 250;
  EM36_FP(pEm)->Body_rate_spd = 0x200;
  EM36_FP(pEm)->Atk_timer = 30;
  EM36_FP(pEm)->Reach_timer = 30;
  EM36_FP(pEm)->Dodge_timer = 0;
  EM36_FP(pEm)->unk1D5 = 0;
  EM36_FP(pEm)->Head_mode = 0;
  EM36_FP(pEm)->Head_cnt = 0;
  EM36_FP(pEm)->Head_sign = 0;
  EM36_FP(pEm)->Head_dir = 0;
  EM36_FP(pEm)->Blind_dir = 0;
  EM36_FP(pEm)->Atk_step = 0x80;
  EM36_FP(pEm)->Noise_timer = 0;
  EM36_FP(pEm)->Goal_timer = 300;
  EM36_FP(pEm)->Evade_cnt = 0;
  EM36_FP(pEm)->Hurt_timer = 0;
  G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em136;
  G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em136;
  ppE = &pG->pEnemy[2];
  EM36_FP(pEm)->pSyo = 0;
  do {
    pE = *ppE;
    if (pE->Id == EM_TUISEKI_SYO) {
      EM36_FP(pEm)->pSyo = pE;
      break;
    }
    ppE++;
  } while (ppE != pG->pEnemy_end);
  if (EM36_FP(pEm)->pSyo && (pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_MUTATE) {
    EM36_FP(pEm)->pSyo->Type = EM37_TYPE_MUTATE;
  }
  SET_MOTION(pEm, 1, 0, 0, 0);
  if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_HIDDEN) {
    i = pEm->Parts_num;
    pP = pEm->pSin_parts_ptr;
    do {
      pP->Be_flg2 &= ~BE2_DRAW;
      pP++;
    } while (--i);
    if (EM36_FP(pEm)->pSyo) {
      EM36_FP(pEm)->pSyo->Be_flg |= BE_NO_DRAW;
    }
    pEm->Life = -1;
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_IDLE) {
    pEm->Routine_1 = 0x10;
    pEm->Type &= ~EM36_TYPE_IDLE;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  EM36_FP(pEm)->Goal_no = 0;
  if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_CHASE_R316) {
    EM36_FP(pEm)->Goal_no = 1;
  }
  if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_GOAL_R316) {
    EM36_FP(pEm)->Goal_no = 1;
  }
}

void Em36_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em36_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em36_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em36_br[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*(void (**)(ENEMY_WORK *))&Em36_br1[pEm->Routine_1])(pEm);
  (*(void (**)(ENEMY_WORK *, ulong, ulong))&Em36_mv1[pEm->Routine_1])(pEm, Kan, Seq);
  if (EM36_FP(pEm)->Flg & EM36_FLG_MUTATE_WAIT && !(EM36_FP(pEm)->Flg & EM36_FLG_NO_FLINCH) &&
      !(pEm->Damage_cnt & DAMAGE_LOCK)) {
    pEm->Damage_no = 30;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    SET_ROUTINE(pEm, RT_DAMAGE, 0, 0, 0);
  }
}

void Em36_move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Damage_cnt |= DAMAGE_LOCK;
  pEm->Status_flg &= ~ACT_SEE_PL;
  (*Em36_br2[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  (*Em36_br3[pEm->Routine_1])(pEm);
  (*Em36_mv3[pEm->Routine_1])(pEm, Kan, Seq);
  if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
    if (EM36_FP(pEm)->Noise_timer == 0) {
      EM36_FP(pEm)->Noise_timer = 240;
    }
    Em36_noise_pos[0] = pPl->Pos_x;
    Em36_noise_pos[1] = pPl->Pos_y;
    Em36_noise_pos[2] = pPl->Pos_z;
  }
  pEm->Type &= ~TYPE_SEE_PL;
  if (EM36_FP(pEm)->Noise_timer) {
    pEm->Type |= TYPE_SEE_PL;
    EM36_FP(pEm)->Blind_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Dest_x, pEm->Dest_z);
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_MUTATE_WAIT && !(EM36_FP(pEm)->Flg & EM36_FLG_NO_FLINCH) &&
      !(pEm->Damage_cnt & DAMAGE_LOCK)) {
    pEm->Damage_no = 30;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    SET_ROUTINE(pEm, RT_SCE, 0xA, 0, 0);
    pEm->Life = -1;
    Em_dead_flg_on(pEm);
  }
}

void Em36_move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long *pPos;

  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  EM36_FP(pEm)->Goal_ll = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
  (*Em36_br[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
  if (EM36_FP(pEm)->Goal_timer) {
    EM36_FP(pEm)->Goal_timer--;
    if (EM36_FP(pEm)->Goal_timer == 0) {
      pEm->Type += EM36_TYPE_GOAL - EM36_TYPE_CHASE;
      EM36_FP(pEm)->Goal_timer = 450;
    }
    if ((long)pEm->L_pl < 4000) {
      EM36_FP(pEm)->Goal_timer++;
    }
  }
}

void Em36_move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long *pPos;

  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  EM36_FP(pEm)->Goal_ll = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
  (*Em36_br4[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
  if (EM36_FP(pEm)->Goal_timer) {
    EM36_FP(pEm)->Goal_timer--;
    if ((long)pEm->L_pl < 3000) {
      EM36_FP(pEm)->Goal_timer -= 3;
    }
    if (pEm->Damage_cnt == 1) {
      EM36_FP(pEm)->Goal_timer -= 10;
    }
    if ((long)pEm->L_pl > 5000) {
      EM36_FP(pEm)->Goal_timer++;
    }
    if (EM36_FP(pEm)->Goal_timer <= 0) {
      pEm->Type -= EM36_TYPE_GOAL - EM36_TYPE_CHASE;
      EM36_FP(pEm)->Goal_timer = 300;
    }
  }
}

void Em36_move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long *pPos;

  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  EM36_FP(pEm)->Goal_ll = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
  (*Em36_br[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_move_type0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long *pPos;

  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  EM36_FP(pEm)->Goal_ll = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
  (*Em36_br5[pEm->Routine_1])(pEm);
  (*Em36_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_br00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Dir;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  Dir = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  if (LL < 3000 && Dir) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (!Dir && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em36_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_br01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir4;
  short Dir2;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x500);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (LL > 8000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL && EM36_FP(pEm)->Run_timer == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL < 5000 && Dir2 && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    if (LL < 3500 && !Dir4 && (Rnd() & 3) == 1 && !Flg_ck(G.Room_flg, 0x1f)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
    }
  }
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir1 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    if (pPl->Life < 40 && pPl->Damage_no != 0x80 && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL &&
        !Flg_ck(G.Room_flg, 0x1e)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
    }
  }
  if (EM36_FP(pEm)->Atk_timer < 5 && LL < 3000 && !Dir4 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1f)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
    if (EM36_FP(pEm)->Grab_timer == 0 && LL < 4500 && LL > 2000 && !Dir1 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1e)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
    }
    if (EM36_FP(pEm)->Reach_timer == 0 && LL > 4500 && LL < 5500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
    }
  }
  if (EM36_FP(pEm)->Near_timer == 0 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1f)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_DODGE) {
    SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
  }
}

void Em36_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd;

  EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer0 = 300;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 5;
      if (!pEm->Timer2) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
        if ((long)pEm->L_pl < 3000) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
        }
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -40);
        pEm->Timer2--;
      }
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 100) {
          pEm->Timer2 = 30;
          pEm->Cdir_y += 64 - (Rnd() & 1) * 120;
          pEm->Timer0 = 300;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
      }
      break;
  }
}

void Em36_br1_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;
  long *pPos;
  short Dir2;
  short Dir4;
  short Dir3;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x500);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (LL < 1300 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (LL < 6000 && Dir2 && pEm->Hokan_flg == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir1 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3500 && !Dir4 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1f)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
    if (EM36_FP(pEm)->Grab_timer == 0 && LL < 3500 && !Dir1 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1e)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
    }
    if (EM36_FP(pEm)->Reach_timer == 0 && LL > 3500 && LL < 4500 && !Dir1 && !pPl->Damage_cnt) {
      SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
    }
  }
  if (EM36_FP(pEm)->Near_timer == 0 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1f)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 9000 && LL > 6000 && !Dir3 && !pPl->Damage_cnt && EM36_FP(pEm)->Mutate_no > 1) {
    SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_AREA_WALK) {
    SET_ROUTINE(pEm, RT_MOVE, 0x14, 0, 0);
    pPos = (long *)((uchar *)Em36_r509_goal_tbl + (pEm->Sce_free3 & 0xf) * 0x30 + (EM36_FP(pEm)->Area_pos_no << 4));
    if (Goto00_ck(pEm, pPos[0], pPos[2], ANG_90)) {
      pEm->Routine_2 = 2;
    }
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_HURT) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em36_mv1_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  short Spd;
  PARTS_W *pP;
  long Add;

  EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x21, 0, 0x3F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 6;
      if (pEm->Spd_x > 50) {
        if (!pEm->Timer2) {
          Add = 24;
          if (Rnd() & 1) {
            Add += 16;
          }
          if ((long)pEm->L_pl < 3000) {
            Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
            Add += 16;
          }
        } else {
          Add = -32;
          pEm->Timer2--;
        }
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
      }
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 150) {
          pEm->Timer2 = 60;
          pEm->Cdir_y += 64 - (Rnd() & 1) * 120;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      break;
  }
}

void Em36_br2_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir2;
  short Dir0;
  short Dir3;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir3 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + ANG_90, 612);
  if (LL > 11000 && !Dir1 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (LL < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
  if (LL < 1300) {
    (void)0;
  }
}

void Em36_br3_01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  uchar Next;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;
  short Dir4;
  short Dir3;

  pPl = PL;
  pPl = pPl;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x500);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  EM36_FP(pEm)->Flg & EM36_FLG_HURT;
  if (EM36_FP(pEm)->Flg & EM36_FLG_ATK_SEQ) {
    Next = Em36_attack_tbl[EM36_FP(pEm)->Atk_row][EM36_FP(pEm)->Atk_step];
    EM36_FP(pEm)->Atk_step++;
    if (!(Next & 0x80)) {
      SET_ROUTINE_W(pEm, (Next << 8) + RT_MOVE);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
    } else {
      EM36_FP(pEm)->Flg &= ~EM36_FLG_ATK_SEQ;
    }
  }
}

void Em36_mv3_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  short Spd;
  PARTS_W *pP;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x21, 0, 0x3F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      if (EM36_FP(pEm)->Noise_timer == 0) {
        EM36_FP(pEm)->Noise_timer = 1;
      }
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 6;
      if (pEm->Spd_x > 50) {
        Goto01(pEm, EM36_FP(pEm)->Blind_dir, 24);
      }
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & SCAF_HIT_WALL && EM36_FP(pEm)->Noise_timer == 0) {
        pEm->Timer1++;
        if (pEm->Timer1 > 150) {
          pEm->Timer1 = 0;
          EM36_FP(pEm)->Blind_dir = EM36_FP(pEm)->Blind_dir + 0x800 + (0x200 - (Rnd() << 2));
          EM36_FP(pEm)->Flg |= EM36_FLG_ATK_SEQ;
          EM36_FP(pEm)->Atk_step = 0;
          EM36_FP(pEm)->Atk_row = Rnd() & 7;
        }
      }
      if (pEm->Sca_info & SCAF_HIT_OBA && EM36_FP(pEm)->Noise_timer == 0) {
        pEm->Timer1 += 20;
        if (pEm->Timer1 > 150) {
          pEm->Timer1 = 0;
          EM36_FP(pEm)->Blind_dir = EM36_FP(pEm)->Blind_dir + 0x800 + (0x200 - (Rnd() << 2));
          EM36_FP(pEm)->Flg |= EM36_FLG_ATK_SEQ;
          EM36_FP(pEm)->Atk_step = 0;
          EM36_FP(pEm)->Atk_row = Rnd() & 7;
        }
      }
      if (EM36_FP(pEm)->Noise_timer) {
        EM36_FP(pEm)->Noise_timer--;
        if (pEm->Sca_info & SCAF_HIT_OBA || EM36_FP(pEm)->Noise_timer == 0) {
          EM36_FP(pEm)->Flg |= EM36_FLG_ATK_SEQ;
          EM36_FP(pEm)->Atk_step = 0;
          EM36_FP(pEm)->Atk_row = Rnd() & 7;
        }
      }
      break;
  }
}

void Em36_br4_01(ENEMY_WORK *pEm) {
  long *pPos;
  ulong Len;
  short Dir1;
  short Dir2;
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir3;

  pPl = PL;
  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  Len = EM36_FP(pEm)->Goal_ll;
  Dir0 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_90);
  Dir1 = Goto00_ck(pEm, pPos[0], pPos[2], 0x100);
  Dir2 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_135);
  Dir3 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (Len > 9000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (Len < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    pPos = pPos;
  }
  if (!EM36_FP(pEm)->Atk_timer && Len < 2500 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 0x13, 0, 0);
  }
}

void Em36_br5_01(ENEMY_WORK *pEm) {
  long *pPos;
  ulong Len;
  short Dir1;
  short Dir2;
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir3;

  pPl = PL;
  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  Len = EM36_FP(pEm)->Goal_ll;
  Dir0 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_90);
  Dir1 = Goto00_ck(pEm, pPos[0], pPos[2], 0x100);
  Dir2 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_135);
  Dir3 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (Len > 9000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
  }
  if (Len < 5000 && Dir2) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
}

void Em36_br02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir0;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  if (LL < 3000 && pEm->Status_flg & ACT_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 5000 && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL && !Dir1 && !Flg_ck(G.Room_flg, 0x1e)) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
    EM36_FP(pEm)->Flg |= EM36_FLG_RUN_GRAB;
  }
}

void Em36_br2_02(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  if (LL < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em36_br4_02(ENEMY_WORK *pEm) {
  ulong LL;
  long *pPos;
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir1;
  long Len;

  pPl = PL;
  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  Len = EM36_FP(pEm)->Goal_ll;
  Dir0 = Goto00_ck(pEm, pPos[0], pPos[2], 800);
  Dir1 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_45);
  LL = pEm->L_pl;
  if (Len < 6000u) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em36_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  short Spd;
  long Add;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 130;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 4;
      Spd = pEm->Spd_x + 20;
      if (!pEm->Timer2) {
        Add = 96;
      } else {
        Add = -96;
        pEm->Timer2--;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 90) {
          pEm->Timer2 = 10;
          pEm->Cdir_y += 96 - (Rnd() & 1) * 192;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      break;
  }
}

void Em36_br03(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;
  short Dir4;

  pPl = pPl;
  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (LL > 3000 && !Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 4000 && Dir1) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    if (LL < 3000 && !Dir4 && (Rnd() & 3) == 1 && !Flg_ck(G.Room_flg, 0x1f)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
    }
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir2 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
  if (EM36_FP(pEm)->Grab_timer == 0 && LL < 4500 && !Dir2 && !pPl->Damage_cnt && !Flg_ck(G.Room_flg, 0x1e) &&
      EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
    EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
  }
}

void Em36_br4_03(ENEMY_WORK *pEm) {
  ulong LL;
  long *pPos;
  ENEMY_WORK *pPl;
  short Dir0;
  short Dir1;
  long Len;

  pPl = PL;
  pPos = Em36_goal_tbl[EM36_FP(pEm)->Goal_no];
  Len = EM36_FP(pEm)->Goal_ll;
  Dir0 = Goto00_ck(pEm, pPos[0], pPos[2], 800);
  Dir1 = Goto00_ck(pEm, pPos[0], pPos[2], ANG_45);
  LL = pEm->L_pl;
  if (Len > 3000u) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em36_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 90;
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 5;
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
      break;
  }
}

void Em36_br04(void) {
}

void Em36_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 7, 0);
      if (pEm->Type & EM36_TYPE_MUTATE) {
        SET_MOTION(pEm, 0x24, 0, 7, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    case 1:
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_GOAL || (pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_GOAL_R316) {
        Goto00(pEm, pPl->Pos_x, pPl->Pos_z, -32);
      }
      Spd_get(pEm, Kan, Seq, 0);
      Add_speedXZ(pEm, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Cdir_y += ANG_180;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      if (pEm->Move_cnt == 10) {
        pEm->Neck_flg |= NECK_FORWARD;
      }
      break;
  }
}

void Em36_br05(void) {
}

void Em36_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ulong L;
  short Spx;
  short Spz;
  PARTS_W *pP;
  ulong Hit;
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 0x1F, 0);
      if (pEm->Type & EM36_TYPE_MUTATE) {
        pEm->Move_no++;
      }
      pEm->Routine_2 = 1;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 1;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      EM36_FP(pEm)->pSyo->Move_cnt = 0;
      EM36_FP(pEm)->pSyo->Timer0 = 0x1000;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      if (Rnd() & 1) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(14, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
    case 1:
      if (pEm->Move_cnt < 15) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 24);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 24);
        }
      }
      if (pEm->Move_cnt > 20 && pEm->Move_cnt < 30) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 32);
        }
      }
      Spx = pEm->Spd_x;
      Spz = pEm->Spd_z;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spx)) >> 5;
      pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spz)) >> 5;
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Atk_timer = 30;
        EM36_FP(pEm)->Grab_timer += 5;
        EM36_FP(pEm)->Reach_timer += 10;
        if (pEm->Type & EM36_TYPE_MUTATE) {
          EM36_FP(pEm)->Atk_timer += 10;
          EM36_FP(pEm)->Reach_timer += 10;
        }
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        if (pEm->Timer2 && !(pEm->Type & EM36_TYPE_MUTATE)) {
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 &&
            !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        if (!(pEm->Timer3 & 0x80)) {
          EM36_FP(pEm)->Evade_cnt += 1;
        }
      }
      Add_speedXZ(pEm, 0);
      if (!(pEm->Timer3 & 0x80)) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 16);
        }
        L = pEm->L_pl;
        if (pEm->Move_cnt > 10 && pEm->Move_cnt < 20 && (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) || L > 4500) &&
            !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
          EM36_FP(pEm)->Atk_timer = 30;
          EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
          EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
          EM36_FP(pEm)->pSyo->Routine_1 = 0;
          EM36_FP(pEm)->pSyo->Routine_2 = 0;
          pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
          if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 &&
              !(Rnd() & 3) && !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF) && !Flg_ck(G.Room_flg, 0x1f)) {
            SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
          }
          EM36_FP(pEm)->Evade_cnt += 1;
          return;
        }
      }
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt) {
        pEm->Timer3 = -0x80;
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 400;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        pP = pEm->pSin_parts_ptr + 4;
        Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          Hit = Cdir_ck(pEm, pPl);
          SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          if (pPl->Damage_no == 0x80) {
            SET_ROUTINE(pPl, RT_EM_DAMAGE, 0, 8, 0);
            pPl->pEnemy_ptr = pEm;
            pPl->Neck_flg |= NECK_FORWARD;
            pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
            pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
            pPl->Damage_cnt |= DAMAGE_LOCK;
            pEm->Timer2 = 1;
          }
          Snd_se_enem(4, pEm);
          Hit = Pl_life_down(15, 1);
          Rumble_pulse(8, 0);
          Rumble_set(4, 200, 2);
        }
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM36_HIT_W.pPos = &pEm->Pos_x;
    EM36_HIT_W.pSize = Em36_dodge_mv05_0;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 1;
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
    EM36_HIT_W.pSize = Em36_dodge_mv05_1;
    EM36_HIT_W.Flg = 2;
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
}

void Em36_br06(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir4;
  short Dir3;
  short Dir0;
  short Dir2;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir1 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir4 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer < 10 && LL < 9000 && !Dir3 && !pPl->Damage_cnt && EM36_FP(pEm)->Mutate_no > 1 && LL > 3500) {
    SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
  }
}

void Em36_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  short Spd;
  long Add;
  PARTS_W *pP;

  EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1C, 0, 0x3F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Timer3 = (Rnd() & 0x1f) + 45;
      EM36_FP(pEm)->Flg |= EM36_FLG_HURT;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      if (!pEm->Timer3--) {
        pEm->Timer3 = (Rnd() & 0x3f) + 90;
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(14, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 6;
      if (pEm->Spd_x > 50) {
        if (!pEm->Timer2) {
          Add = 32;
        } else {
          Add = -32;
          pEm->Timer2--;
        }
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
      }
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Timer1++;
        if (pEm->Timer1 > 150) {
          pEm->Timer2 = 60;
          pEm->Cdir_y += 64 - (Rnd() & 1) * 120;
          pEm->Timer1 = 0;
        }
      } else {
        pEm->Timer1 = 0;
      }
      if (!EM36_FP(pEm)->Hurt_timer) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_MOTION(pEm, 0x1E, 0x1E, 0x1F, 0);
      pEm->Routine_2 = 3;
      EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_DOWN);
      pEm->Type |= TYPE_NO_TARGET;
      pEm->Hit_r = 600;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      EM36_FP(pEm)->Flg &= ~EM36_FLG_HURT;
      pEm->Life = EM36_FP(pEm)->Next_life;
      EM36_FP(pEm)->Next_life -= 250;
      pEm->Max_life = EM36_FP(pEm)->Next_life + 200;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    case 3:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 30) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        pEm->Timer0 = (Rnd() & 0x7f) + 150;
        SET_MOTION(pEm, 0x20, 0, 0x1F, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
        pEm->Status_flg |= ACT_KNOCKED_DOWN;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
  if (EM36_FP(pEm)->Hurt_timer) {
    EM36_FP(pEm)->Hurt_timer--;
  }
  Em36_wound_bleed(pEm);
}

void Em36_wound_bleed(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Move_cnt & 7) == 1) {
    Sv.vx = 11;
    Sv.vy = (Rnd() & 0xf) + 268;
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

void Em36_br07(void) {
}

void Em36_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 0x10, 0, 0xF, 0);
      if (Rnd() & 1) {
        Snd_se_enem(0xf, pEm);
      } else {
        Snd_se_enem(0xe, pEm);
      }
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_br08(void) {
}

void Em36_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (!pEm->Timer0--) {
        pEm->Routine_2 = 1;
      }
      if (pEm->Damage_cnt) {
        pEm->Timer0 -= 30;
        if (pEm->Timer0 < 0) {
          pEm->Routine_2 = 1;
        }
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_HURT;
      break;
    case 1:
      SET_MOTION(pEm, 0x23, 0, 0x1F, 0);
      pEm->Routine_2 = 2;
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 2:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE | EM36_FLG_DOWN);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 3:
      break;
  }
}

void Em36_br09(void) {
}

void Em36_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 9, 0, 3, 0);
      pEm->Routine_2 = 1;
      if (Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 1) > 0) {
        SET_MOTION(pEm, 0xA, 0, 3, 0);
      }
      pEm->Hit_r = 100;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Damage_cnt = 2;
    case 1:
      if (pEm->Sca_info & SCAF_HIT) {
        pEm->Damage_cnt = 0;
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 96);
      Spd_get(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Spd_x <<= 1;
        pEm->Spd_z <<= 1;
      }
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Hit_r = 600;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_br0a(void) {
}

void Em36_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long Pl_dodge_ck(long *pPos, long *pOld, void *pHit, ENEMY_WORK *pPl);
  ulong L;
  SVECTOR Sv;
  short Spx;
  short Spz;
  PARTS_W *pP;
  long Hit;
  ENEMY_WORK *pPl;

  pPl = PL;
  L = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x11, 0, 0xF, 0);
      if (pEm->Type & EM36_TYPE_MUTATE) {
        pEm->Move_no++;
      }
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 3;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      EM36_FP(pEm)->pSyo->Move_cnt = 0;
      pEm->Move_cnt = 0;
      EM36_FP(pEm)->pSyo->Move_cnt = 0;
      pEm->Timer0 = 0;
      if (EM36_FP(pEm)->Flg & EM36_FLG_RUN_GRAB) {
        pEm->Move_cnt = 13;
        EM36_FP(pEm)->pSyo->Move_cnt = 13;
        pEm->Timer2 = -0x80;
        pEm->Timer0 = pEm->Spd_x >> 1;
      } else {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        if ((Rnd() & 3) == 2) {
          pEm->Spd_x = 5;
          pEm->Spd_z = 5;
        }
      }
      if (EM36_FP(pEm)->Flg & EM36_FLG_WOUNDED) {
        pEm->Move_cnt = 10;
        EM36_FP(pEm)->pSyo->Move_cnt = 10;
      }
      if (EM36_FP(pEm)->Evade_cnt > 10) {
        pEm->Move_cnt = 15;
        EM36_FP(pEm)->pSyo->Move_cnt = 15;
        pEm->Timer2 = -0x80;
      }
      if (EM36_FP(pEm)->Flg & EM36_FLG_REACH_GRAB) {
        pEm->Move_cnt = 0;
        EM36_FP(pEm)->pSyo->Move_cnt = 0;
        EM36_FP(pEm)->Flg &= ~EM36_FLG_REACH_GRAB;
        pEm->Timer2 = -0x80;
      }
      pEm->Type & EM36_TYPE_MUTATE;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        if ((Rnd() & 3) == 1) {
          Snd_se_enem(15, pEm);
        } else if ((Rnd() & 3) == 2) {
          Snd_se_enem(11, pEm);
        }
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    case 1:
      if (pEm->Move_cnt > 8 && pEm->Move_cnt < 30) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 24);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 24);
        }
        EM36_FP(pEm)->pSyo->Timer0 = pEm->L_pl;
      }
      Spx = pEm->Spd_x;
      Spz = pEm->Spd_z;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spx)) >> 4;
      pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spz)) >> 4;
      if (pEm->Timer0 > 0) {
        pEm->Timer0 -= 10;
        if (pEm->Timer0 < 0) {
          pEm->Timer0 = 0;
        }
        pEm->Spd_x += pEm->Timer0;
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF) && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
          Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 40);
        }
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        Rnd() & 1;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        EM36_FP(pEm)->Grab_timer = (Rnd() & 0x1f) + 150;
        EM36_FP(pEm)->Atk_timer += 10;
        EM36_FP(pEm)->Reach_timer += 10;
        if (pEm->Type & EM36_TYPE_MUTATE) {
          EM36_FP(pEm)->Atk_timer += 10;
          EM36_FP(pEm)->Reach_timer += 10;
          EM36_FP(pEm)->Grab_timer = (Rnd() & 0xf) + 90;
        }
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 && Rnd() & 1 &&
            !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF) && !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        if (!(pEm->Timer3 & 0x80)) {
          EM36_FP(pEm)->Evade_cnt += 2;
        }
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt && !(pPl->Sca_info & SCAF_STAIRS) &&
          !(pEm->Sca_info & SCAF_STAIRS) &&
          EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
        pEm->Timer3 = -0x7f;
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 500;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        pP = pEm->pSin_parts_ptr + 4;
        Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
          pEm->Damage_cnt |= DAMAGE_LOCK;
          pPl->Damage_cnt |= DAMAGE_LOCK;
          EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
          Snd_se_enem(0, pEm);
          Rumble_pulse(2, 0);
          Rumble_set(6, 150, 0);
        }
      }
      if (pEm->Move_cnt > 10 && pEm->Move_cnt < 25 && !(EM36_FP(pEm)->Flg & EM36_FLG_RUN_GRAB) &&
          (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) || (long)pEm->L_pl > 5500) && !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Grab_timer = 10;
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 && Rnd() & 1 &&
            !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        EM36_FP(pEm)->Evade_cnt += 3;
        return;
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    EM36_HIT_W.pPos = &pEm->Pos_x;
    EM36_HIT_W.pSize = Em36_dodge_mv0a_0;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 1;
    if (!(Rnd() & 1)) {
      EM36_HIT_W.Flg = 6;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
    EM36_HIT_W.pSize = Em36_dodge_mv0a_1;
    EM36_HIT_W.Flg = 2;
    if (!(Rnd() & 1)) {
      EM36_HIT_W.Flg = 7;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
}

void Em36_br0b(void) {
}

void Em36_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  short Ret;
  short Ox;
  short Oz;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x13, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = pEm->Cdir_y;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pEm->Cdir_y = pEm->Timer0;
      pEm->Timer0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
      SET_ROUTINE(pPl, RT_EM_DAMAGE, 0, 0, 0);
      pPl->Neck_flg |= NECK_FORWARD;
      pPl->Timer1 = pEm->L_pl;
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      pPl->Be_flg |= BE_GRAB;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 4;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      EM36_FP(pEm)->Evade_cnt = 0;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pEm->Timer0, 0x100);
      }
      pEm->Base_pos_x = pPl->Base_pos_x - ((pEm->Hokan_flg * (pPl->Base_pos_x - pEm->Base_pos_x)) >> 3);
      pEm->Base_pos_z = pPl->Base_pos_z - ((pEm->Hokan_flg * (pPl->Base_pos_z - pEm->Base_pos_z)) >> 3);
      pEm->Timer1 = pEm->Cdir_y;
      pEm->Cdir_y = pEm->Timer0;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y = pEm->Timer1;
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 0x14, 0, 0, 0);
        pEm->Timer3 = 1;
        if (pPl->Life > 130 && !(pEm->Timer2 & 0x80)) {
          pEm->Timer3 = 2;
        }
        pPl->Timer3 = pEm->Timer3;
        Ret = Pl_life_down(51, 0);
        if (pPl->Timer3 == 2) {
          Ret = Pl_life_down(51, 0);
        }
        if (Ret == 2) {
          pEm->Timer3 = 4;
          pPl->Timer3 = pEm->Timer3;
          pPl->Routine_0 = RT_EM_DIE;
          G.System_flg |= SYS_EM_KILL;
        }
      }
      break;
    case 2:
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      Spd_get(pEm, Kan, Seq, 0);
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200) && --pEm->Timer3 == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 0x15, 0, 0, 0);
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 4;
        EM36_FP(pEm)->pSyo->Routine_2 = 3;
      }
      break;
    case 3:
      if (pEm->Move_cnt == 0) {
        Ox = pEm->Spd_base_x;
        Oz = pEm->Spd_base_z;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x -= Ox;
        pEm->Spd_z -= Oz;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM36_FP(pEm)->Atk_timer = 5;
        EM36_FP(pEm)->Reach_timer = 45;
        EM36_FP(pEm)->unk1D5 = 45;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        EM36_FP(pEm)->Grab_timer = 250;
        if (pPl->Life < 50) {
          EM36_FP(pEm)->Grab_timer = 60;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_br0c(void) {
}

void Em36_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong L;
  SVECTOR Sv;
  long Dir;
  PARTS_W *pP;
  long Hit;
  ENEMY_WORK *pPl;

  pPl = PL;
  L = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x16, 0, 0xF, 0);
      if (pEm->Type & EM36_TYPE_MUTATE) {
        pEm->Move_no++;
      }
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 5;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        if ((Rnd() & 3) == 1) {
          Snd_se_enem(14, pEm);
        } else {
          (Rnd() & 3) == 2;
        }
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    case 1:
      if (pEm->Move_cnt < 46) {
        EM36_FP(pEm)->pSyo->Timer0 = pEm->L_pl - 2753;
      }
      if (pEm->Move_cnt < 30) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 32);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_y = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        Rnd() & 1;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        EM36_FP(pEm)->Reach_timer = 45;
        EM36_FP(pEm)->Grab_timer += 5;
        EM36_FP(pEm)->Atk_timer += 20;
        if (pEm->Type & EM36_TYPE_MUTATE) {
          EM36_FP(pEm)->Atk_timer += 10;
          EM36_FP(pEm)->Reach_timer += 10;
        }
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 && Rnd() & 1 &&
            !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF) && !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        if (!(pEm->Timer3 & 0x80)) {
          EM36_FP(pEm)->Evade_cnt += 1;
        }
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt && !(pPl->Sca_info & SCAF_STAIRS) &&
          !(pEm->Sca_info & SCAF_STAIRS)) {
        pEm->Timer3 = -0x7f;
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 400;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
          pEm->Damage_cnt |= DAMAGE_LOCK;
          pPl->Damage_cnt |= DAMAGE_LOCK;
          EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
          Snd_se_enem(0, pEm);
          Rumble_pulse(2, 0);
          Rumble_set(6, 150, 0);
        }
      }
      if (pEm->Move_cnt > 31 && pEm->Move_cnt < 35 && !pPl->Damage_cnt && !(pPl->Sca_info & SCAF_STAIRS) &&
          !(pEm->Sca_info & SCAF_STAIRS)) {
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 800;
        pP = pEm->pSin_parts_ptr + 5;
        Hit = Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          pEm->Cdir_y += ANG_90;
          Hit = Cdir_ck(pEm, pPl);
          pEm->Cdir_y -= ANG_90;
          SET_ROUTINE_W(pPl, Hit << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          Dir = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
          Dir += ANG_90;
          if (Hit) {
            Dir -= ANG_180;
          }
          Goto01(pPl, Dir, ANG_45);
          Snd_se_enem(4, pEm);
          Pl_life_down(5, 1);
          Rumble_pulse(2, 0);
          Rumble_set(4, 150, 0);
        }
      }
      if (pEm->Move_cnt > 9 && pEm->Move_cnt < 18 && (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 712) || (long)pEm->L_pl > 7000) &&
          !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Reach_timer = 10;
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 && Rnd() & 1 &&
            !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        EM36_FP(pEm)->Evade_cnt += 2;
        return;
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr + 2;
    EM36_HIT_W.pPos = pP->Workm.t;
    EM36_HIT_W.pSize = Em36_dodge_mv0c_0;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 0;
    if (Rnd() & 1) {
      EM36_HIT_W.Flg = 5;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
    EM36_HIT_W.pSize = Em36_dodge_mv0c_1;
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
}

void Em36_br0d(void) {
}

void Em36_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long *pPos;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x18, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = pEm->Cdir_y;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, ANG_180);
      pPl->pEnemy_ptr = pEm;
      Set_base_pos(pPl, Kan, Seq, 0);
      pEm->Cdir_y = pEm->Timer0;
      pEm->Timer0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
      SET_ROUTINE(pPl, RT_EM_DAMAGE, 2, 0, 0);
      pPl->Neck_flg |= NECK_FORWARD;
      pPl->Timer0 = pEm->L_pl;
      pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 6;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
    case 1:
      if (pEm->Move_cnt < 8) {
        Goto01(pEm, pEm->Timer0, 0x100);
      }
      pEm->Base_pos_x = pPl->Base_pos_x;
      pEm->Base_pos_z = pPl->Base_pos_z;
      pEm->Timer1 = pEm->Cdir_y;
      pEm->Cdir_y = pEm->Timer0;
      Spd_get(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      pEm->Cdir_y = pEm->Timer1;
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Cdir_y -= ANG_90;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        SET_MOTION(pEm, 4, 0, 0x1F, 0);
        pEm->Routine_2 = 2;
        pEm->Timer0 = 8;
        if (pPl->Life > 180 && !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
          EM36_FP(pEm)->Atk_timer = 5;
          EM36_FP(pEm)->Reach_timer = 45;
          EM36_FP(pEm)->unk1D5 = 45;
        }
        if (((Rnd() & 7) == 1 | pPl->Life < 0) && !Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 700) && !Flg_ck(G.Room_flg, 0x1e) && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
          SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
          EM36_FP(pEm)->Flg &= ~EM36_FLG_RUN_GRAB;
          EM36_FP(pEm)->Flg |= EM36_FLG_REACH_GRAB;
        }
        if (EM36_FP(pEm)->Flg & EM36_FLG_AREA_WALK) {
          SET_ROUTINE(pEm, RT_MOVE, 0x14, 0, 0);
          pPos = (long *)((uchar *)Em36_r509_goal_tbl + (pEm->Sce_free3 & 0xf) * 0x30 + (EM36_FP(pEm)->Area_pos_no << 4));
          if (Goto00_ck(pEm, pPos[0], pPos[2], ANG_90)) {
            pEm->Routine_2 = 2;
          }
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        if (Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
        }
        EM36_FP(pEm)->Atk_timer = 5;
        EM36_FP(pEm)->Reach_timer = 45;
        EM36_FP(pEm)->unk1D5 = 45;
      }
      break;
  }
}

void Em36_br0e(void) {
}

void Em36_mv0e(void) {
}

void Em36_br0f(void) {
}

void Em36_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong L;
  SVECTOR Sv;
  long Dir0;
  long Dir;
  long Hit;
  short Y;
  PARTS_W *pP;
  ENEMY_WORK *pPl;

  pPl = PL;
  L = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1A, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 9;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      EM36_FP(pEm)->pSyo->Routine_3 = 0;
      EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        if ((Rnd() & 3) == 1) {
          Snd_se_enem(15, pEm);
        } else if ((Rnd() & 3) == 2) {
          Snd_se_enem(14, pEm);
        }
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      if (((Rnd() >> (Rnd() & 3)) & 1) == 1) {
        pEm->Move_cnt = 10;
        pEm->Timer0 = 1;
        EM36_FP(pEm)->pSyo->Routine_3 = 1;
      }
      pEm->Routine_3 = 0;
      if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + ANG_135, 1224)) {
        pEm->Routine_3 = 0x60;
      }
    case 1:
      if (pEm->Hokan_flg) {
        pEm->Cdir_y -= 16;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Timer0) {
        pEm->Timer0 = 0;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if (!(Rnd() & 3) && !(pEm->Type & EM36_TYPE_MUTATE)) {
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        pEm->Cdir_y += ANG_90;
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        EM36_FP(pEm)->Atk_timer = 30;
        EM36_FP(pEm)->Reach_timer += 10;
        EM36_FP(pEm)->Grab_timer += 5;
        EM36_FP(pEm)->Near_timer = 180;
        if (!(pEm->Timer2 & 0x80)) {
          EM36_FP(pEm)->Evade_cnt += 2;
          pEm->Type & EM36_TYPE_MUTATE;
          if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 800) && (long)pEm->L_pl < 4000) {
            SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
            if ((Rnd() & 1) == 1 && !Flg_ck(G.Room_flg, 0x1e) && EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
              SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
            }
          }
        }
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt) {
        pEm->Timer3 = -0x80;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Y = Sca_get_ground((VECTOR *)pP[1].Workm.t, 200, 0x2000, 0);
        if (pEm->Move_cnt < 30 && Y < pP[1].Workm.t[1]) {
          SET_ROUTINE(pEm, RT_MOVE, 0x11, 0, 0);
          return;
        }
        pEm->Cdir_y += pEm->Routine_3;
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 900;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        pP = pEm->pSin_parts_ptr + 4;
        Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          Dir0 = pEm->Cdir_y;
          pEm->Cdir_y = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
          pEm->Cdir_y -= ANG_90;
          Dir = pEm->Cdir_y;
          Hit = Cdir_ck(pEm, pPl);
          pEm->Cdir_y = Dir0;
          SET_ROUTINE_W(pPl, (Hit + 4) << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          Dir -= ANG_180;
          if (Hit) {
            Dir += ANG_180;
          }
          Goto01(pPl, Dir, 0x100);
          Snd_se_enem(4, pEm);
          Hit = Pl_life_down(30, 1);
          Rumble_pulse(10, 0);
          Rumble_set(5, 250, 0);
          pEm->Timer2 = -0x7b;
        }
      }
  }
  if (pEm->Move_cnt > 21 && pEm->Move_cnt < 28) {
    EM36_HIT_W.pPos = &pEm->Pos_x;
    EM36_HIT_W.pSize = Em36_dodge_mv0f_0;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 3;
    if (!(Rnd() & 3)) {
      EM36_HIT_W.Flg = 6;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
  if (pEm->Move_cnt > 23 && pEm->Move_cnt < 29) {
    EM36_HIT_W.pPos = &pEm->Pos_x;
    EM36_HIT_W.pSize = Em36_dodge_mv0f_1;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 3;
    if (!(Rnd() & 3)) {
      EM36_HIT_W.Flg = 6;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
  if (pEm->Move_cnt > 25 && pEm->Move_cnt < 32) {
    EM36_HIT_W.pPos = &pEm->Pos_x;
    EM36_HIT_W.pSize = Em36_dodge_mv0f_2;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 3;
    if (Rnd() & 1) {
      EM36_HIT_W.Flg = 6;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
    EM36_HIT_W.pSize = Em36_dodge_mv0f_3;
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
}

void Em36_br10(void) {
}

void Em36_mv10(void) {
}

void Em36_br11(void) {
}

void Em36_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  PARTS_W *pP;
  ulong LL;

  pPl = PL;
  LL = pEm->L_pl;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1B, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 10;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      Snd_se_enem(4, pEm);
      if (Rnd() & 1) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xc, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if (Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90)) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
        if (pEm->Type & EM36_TYPE_MUTATE && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300)) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        EM36_FP(pEm)->Atk_timer = 20;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_br12(void) {
}

void Em36_mv12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ENEMY_WORK *pPl;
  long Hit;
  PARTS_W *pP;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1D, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 8;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1800;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
        if (pEm->Type & EM36_TYPE_MUTATE) {
          EM36_FP(pEm)->pSyo->Spd_y = 0x2400;
          EM36_FP(pEm)->pSyo->Spd_x = 0x400;
        }
      }
      pEm->Timer3 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      pEm->Timer2 = 0;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        if (Rnd() & 1) {
          Snd_se_enem(15, pEm);
        } else {
          Snd_se_enem(14, pEm);
        }
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    case 1:
      if (pEm->Move_cnt > 8 && pEm->Move_cnt < 40) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 48);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 48);
        }
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_y = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        EM36_FP(pEm)->Atk_timer = 15;
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000 && !(Rnd() & 1) &&
            !(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF) && !Flg_ck(G.Room_flg, 0x1f)) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
        EM36_FP(pEm)->Evade_cnt += 3;
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt) {
        if (!(EM36_FP(pEm)->Flg & EM36_FLG_HEAD_OFF)) {
          if (EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) {
            Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
          }
        } else {
          Goto01(pEm, EM36_FP(pEm)->Blind_dir, 8);
        }
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 200;
        Sv.vz = 0;
        Sv.pad = 600;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[5].Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          Hit = Cdir_ck(pEm, pPl);
          SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          Snd_se_enem(4, pEm);
          Hit = Pl_life_down(40, 0);
          if (Hit == 2) {
            SET_ROUTINE(pPl, RT_DIE, 0, 0, 0);
          }
          Rumble_pulse(10, 0);
          Rumble_set(5, 250, 0);
          pEm->Timer2 = -0x71;
        }
      }
      if (pEm->Timer2 & 0x7f) {
        pEm->Timer2--;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr + 5;
        Sv.vx = pP->Workm.t[0];
        Sv.vy = pP->Workm.t[1];
        Sv.vz = pP->Workm.t[2];
        Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, pEm->Cdir_y), (MATRIX *)&IDMATRIX, &Sv, 0);
      }
  }
  if (Get_le16(pEm->pNow_seq) & 0x400) {
    pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr + 3;
    EM36_HIT_W.pPos = pP->Workm.t;
    EM36_HIT_W.pSize = Em36_dodge_mv12_0;
    EM36_HIT_W.Dir = pEm->Cdir_y;
    EM36_HIT_W.Flg = 1;
    if (Rnd() & 1) {
      EM36_HIT_W.Flg = 3;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
    EM36_HIT_W.pSize = Em36_dodge_mv12_1;
    EM36_HIT_W.Flg = 2;
    if (Rnd() & 1) {
      EM36_HIT_W.Flg = 3;
    }
    Pl_dodge_ck(pEm->pSin_parts_ptr[5].Workm.t, &pEm->Pos_x, &EM36_HIT_W, PL);
  }
}

void Em36_br13(void) {
}

void Em36_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;
  ulong Hit;
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 1;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
      EM36_FP(pEm)->pSyo->Move_cnt = 0;
      EM36_FP(pEm)->pSyo->Timer0 = 0x400;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->Goal_timer -= 50;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        if (Rnd() & 1) {
          Snd_se_enem(15, pEm);
        } else {
          Snd_se_enem(11, pEm);
        }
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    case 1:
      if (pEm->Move_cnt < 15) {
        Goto00(pEm, Em36_goal_tbl[EM36_FP(pEm)->Goal_no][0], Em36_goal_tbl[EM36_FP(pEm)->Goal_no][2], 24);
      }
      if (pEm->Move_cnt == 25) {
        Flg_on(G.Room_flg, 0x20);
        if ((long)pEm->L_pl > 6000) {
          Flg_on(G.Room_flg, 0x21);
        }
        if ((long)pEm->L_pl > 10000) {
          Flg_on(G.Room_flg, 0x22);
        }
        Snd_se_enem(4, pEm);
      }
      if (pEm->Move_cnt == 28) {
        Snd_se_enem(4, pEm);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_y = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Atk_timer = 30;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        pEm->Neck_flg &= ~(NECK_OFF | NECK_NO_YAW);
        if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996) && (long)pEm->L_pl < 3000) {
          SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200 && !pPl->Damage_cnt) {
        pEm->Timer3 = -0x80;
        Hit = 0;
        Sv.vx = 0;
        Sv.vy = 0;
        Sv.vz = 0;
        Sv.pad = 400;
        pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
        Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)&Sv, pPl);
        Hit |= Em_at_point_ck(&pP[4].Workm, (struct HIT_SV *)&Sv, pPl);
        pP = pEm->pSin_parts_ptr + 4;
        Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&Sv, pPl);
        if (Hit) {
          Hit = Cdir_ck(pEm, pPl);
          SET_ROUTINE_W(pPl, (Hit + 2) << 8 | RT_DAMAGE);
          pPl->Damage_cnt |= DAMAGE_LOCK;
          if (pPl->Damage_no == 0x80) {
            SET_ROUTINE(pPl, RT_EM_DAMAGE, 0, 8, 0);
            pPl->pEnemy_ptr = pEm;
            pPl->Neck_flg |= NECK_FORWARD;
            pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
            pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
            pPl->Damage_cnt |= DAMAGE_LOCK;
            pEm->Timer2 = 1;
          }
          Snd_se_enem(4, pEm);
          Hit = Pl_life_down(15, 1);
          Rumble_pulse(8, 0);
          Rumble_set(4, 200, 2);
        }
      }
      break;
  }
}

void Em36_br14(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir3;
  short Dir2;
  short Dir4;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x500);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, pEm->Cdir_y + 0x500, 996);
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && !Dir1 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 3000 && Dir0 && !pPl->Damage_cnt) {
    SET_ROUTINE(pEm, RT_MOVE, 0xF, 0, 0);
  }
  if (EM36_FP(pEm)->Atk_timer == 0 && LL < 9000 && LL > 6000 && !Dir3 && !pPl->Damage_cnt && EM36_FP(pEm)->Mutate_no > 1) {
    SET_ROUTINE(pEm, RT_MOVE, 0x12, 0, 0);
  }
  if (!(EM36_FP(pEm)->Flg & EM36_FLG_AREA_WALK)) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em36_mv1_14(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  short Spd;
  ENEMY_WORK *pPl;
  short Len;
  long *pPos;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x21, 0, 0x3F, 0);
      pEm->Routine_2 = 1;
      if (pEm->Spd_x > 100) {
        pEm->Spd_x = 100;
      }
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
      pP = pEm->pSin_parts_ptr + 2;
      NECK_FP(pP)->N_rot_y = 0;
      EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    case 1:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 6;
      if (pEm->Spd_x > 50) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
        if (Rnd() & 1) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
        }
      }
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      pPos = (long *)((uchar *)Em36_r509_goal_tbl + (pEm->Sce_free3 & 0xf) * 0x30 + (EM36_FP(pEm)->Area_pos_no << 4));
      Len = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
      if (Len < 500 && Goto00_ck(pEm, pPos[0], pPos[2], ANG_45)) {
        pEm->Routine_2 = 4;
      }
      break;
    case 2:
      SET_MOTION(pEm, 4, 0, 0x3F, 0);
      pEm->Routine_2 = 3;
      EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    case 3:
      Spd = pEm->Spd_x;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd)) >> 6;
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -32);
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      pPos = (long *)((uchar *)Em36_r509_goal_tbl + (pEm->Sce_free3 & 0xf) * 0x30 + (EM36_FP(pEm)->Area_pos_no << 4));
      Len = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
      if (Len < 500 && !Goto00_ck(pEm, pPos[0], pPos[2], ANG_45)) {
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      pEm->Routine_2 = 5;
      EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      pPos = (long *)((uchar *)Em36_r509_goal_tbl + (pEm->Sce_free3 & 0xf) * 0x30 + (EM36_FP(pEm)->Area_pos_no << 4));
      Len = SquareRoot0((pPos[0] - pEm->Pos_x) * (pPos[0] - pEm->Pos_x) + (pPos[2] - pEm->Pos_z) * (pPos[2] - pEm->Pos_z));
      if (Len > 1500 && (long)pEm->L_pl > 7000) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void *Em36_dm[32][3] = {Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm54, Em36_dm54, Em36_dm54, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm0c, Em36_dm5d, Em36_dm5d, Em36_dm5d};
void *Em36_dm_type1[33] = {Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm00, Em36_dm_mutate, Em36_dm00, Em36_dm5d, Em36_dm0c};
void (*Em36_sce[12])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_sce00, Em36_sce01, Em36_sce02, Em36_sce03, Em36_sce04, Em36_sce05, Em36_sce06, Em36_sce07, Em36_sce08, Em36_sce09, Em36_sce0a, Em36_sce0b};
void Em36_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Life;

  if (pEm->Routine_2 == 0) {
    if (pEm->Damage_flg & DMGF_FIRE) {
      Em36_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB) {
      Em36_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em36_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em36_dm_acid(pEm);
    }
  }
  Life = 400;
  if (G.System_flg & SYS_EASY) {
    Life = 300;
  }
  if (!(pEm->Type & EM36_TYPE_MUTATE)) {
    if (pEm->Life < Life && !(EM36_FP(pEm)->Flg & EM36_FLG_WOUNDED) && pEm->Routine_2 == 0) {
      pEm->Damage_no = 0x20;
      pEm->Life = Life;
      EM36_FP(pEm)->Flg |= EM36_FLG_WOUNDED;
      if (!(EM36_FP(pEm)->Flg & EM36_FLG_NO_DIE)) {
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
      } else {
        EM36_FP(pEm)->Flg &= ~EM36_FLG_WOUNDED;
      }
    }
    if (EM36_FP(pEm)->Flg & EM36_FLG_NO_FLINCH) {
      EM36_FP(pEm)->Head_mode = 1;
      *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
      Em36_set_blood(pEm);
      if (pEm->Routine_0 == RT_SCE) {
        Em36_Scenario(pEm, Kan, Seq);
      } else {
        (*Em36_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
      }
    } else {
      ((void (*)(ENEMY_WORK *, ulong, ulong))Em36_dm[pEm->Damage_no - 1][pEm->Routine_1])(pEm, Kan, Seq);
    }
  } else {
    if (EM36_FP(pEm)->Flg & EM36_FLG_HURT && pEm->Routine_2 == 0 && pEm->Damage_no != 30) {
      pEm->Damage_no = 0x20;
      pEm->Life = EM36_FP(pEm)->Next_life;
      if (!(EM36_FP(pEm)->Flg & EM36_FLG_NO_DIE)) {
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
      }
      pEm->Be_flg |= BE_NO_PUSH;
    }
    if (EM36_FP(pEm)->Next_life > pEm->Life && pEm->Routine_2 == 0) {
      pEm->Life = EM36_FP(pEm)->Next_life;
      EM36_FP(pEm)->Flg |= EM36_FLG_HURT;
      EM36_FP(pEm)->Hurt_timer = 450;
      if (!(EM36_FP(pEm)->Flg & EM36_FLG_NO_DIE)) {
        EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
      }
      pEm->Damage_no = 0x21;
    }
    if (!(EM36_FP(pEm)->Flg & EM36_FLG_NO_DIE) && pEm->Damage_no == 30) {
      EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    }
    if (EM36_FP(pEm)->Flg & EM36_FLG_DOWN && pEm->Damage_no == 30) {
      EM36_FP(pEm)->Flg &= ~(EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
    }
    if (EM36_FP(pEm)->Flg & EM36_FLG_NO_FLINCH && pEm->Damage_no == 30) {
      EM36_FP(pEm)->Flg |= EM36_FLG_MUTATE_WAIT;
    }
    if (EM36_FP(pEm)->Flg & EM36_FLG_NO_FLINCH) {
      EM36_FP(pEm)->Head_mode = 1;
      *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
      Em36_set_blood(pEm);
      if (pEm->Routine_0 == RT_SCE) {
        Em36_Scenario(pEm, Kan, Seq);
      } else {
        (*Em36_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
      }
    } else {
      ((void (*)(ENEMY_WORK *, ulong, ulong))Em36_dm_type1[pEm->Damage_no - 1])(pEm, Kan, Seq);
    }
  }
}

void Em36_dm0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (Rnd() & 1) + 0x7000b);
      pEm->Routine_2 = 1;
      Em36_set_blood(pEm);
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        SET_MOTION(pEm, 0xF, 0, 7, 0);
      }
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_GOAL) {
        EM36_FP(pEm)->Goal_timer -= 60;
      }
      pEm->Hit_r = 600;
      if (pEm->Type & EM36_TYPE_MUTATE) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xf, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      } else {
        Snd_se_enem(0xd, pEm);
      }
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        if ((long)pEm->L_pl > 7000 || (Rnd() & 3) == 1) {
          if (!(pEm->Type & EM36_TYPE_MUTATE)) {
            SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
          }
        }
        if ((pEm->Type & TYPE_KIND_MASK) == EM36_TYPE_GOAL && (Rnd() & 3) == 0) {
          if (EM36_FP(pEm)->Goal_timer < 150) {
            pEm->Type -= EM36_TYPE_GOAL - EM36_TYPE_CHASE;
            EM36_FP(pEm)->Goal_timer = 300;
          }
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
        if (pEm->Type & EM36_TYPE_MUTATE) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_dm5d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ulong Flg;

  Flg = 0;
  if (PL->Id > 7 && !(G.System_flg & SYS_MERCENARIES)) {
    Flg = 1;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1E, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      if (Flg) {
        SET_MOTION(pEm, 0xD, 0, 0x1F, 0);
        Em_dead_flg_on(pEm);
        G.Status_flg &= ~STAT_TUISEKI;
        G.Tuiseki_no = 0;
        pEm->Type |= TYPE_SCE;
      }
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Em36_set_blood(pEm);
      EM36_FP(pEm)->Flg |= EM36_FLG_DOWN;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        Snd_se_enem(0xc, pEm);
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      pEm->Type |= TYPE_NO_TARGET;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      if (pEm->Type & EM36_TYPE_MUTATE) {
        EM36_FP(pEm)->Flg &= ~EM36_FLG_HURT;
        pEm->Life = EM36_FP(pEm)->Next_life;
        EM36_FP(pEm)->Next_life -= 250;
        pEm->Max_life = EM36_FP(pEm)->Next_life + 200;
      }
      EM36_FP(pEm)->Hurt_timer = 0;
      pEm->Hit_r = 600;
    case 1:
      if (pEm->Move_cnt == 40) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xd, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        pEm->Timer0 = (Rnd() & 0x7f) + 150;
        SET_MOTION(pEm, 0x20, 0, 0x1F, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
        pEm->Status_flg |= ACT_KNOCKED_DOWN;
        if (Flg) {
          SET_ROUTINE(pEm, RT_MOVE, 8, 3, 0);
          pEm->Damage_cnt |= DAMAGE_LOCK;
          pEm->At_no = 0;
          pEm->Neck_flg |= (NECK_OFF | NECK_NO_YAW);
          pP = pEm->pSin_parts_ptr + 2;
          NECK_FP(pP)->N_rot_y = 0;
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM36_FP(pEm)->Head_mode = 1;
  if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
    if (Rnd() & 1) {
      Snd_se_enem(0xc, pEm);
    }
  } else {
    Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
  }
  *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  Em36_set_blood(pEm);
  if (pEm->Routine_0 == RT_DAMAGE) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    if (!(EM36_FP(pEm)->Flg & EM36_FLG_SEE_PL) && Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
    }
    if (EM36_FP(pEm)->Flg & EM36_FLG_HURT) {
      SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
    }
  }
  (*Em36_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
}

void Em36_dm_mutate(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x22, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM36_FP(pEm)->Flg |= EM36_FLG_DOWN;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        Snd_se_enem(0xd, pEm);
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      EM36_FP(pEm)->Hurt_timer = 0;
      pEm->Hit_r = 600;
      Flg_on(G.Room_flg, 0x1d);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_HURT;
      EM36_FP(pEm)->Next_life = pEm->Life - 250;
      if (EM36_FP(pEm)->Next_life < 0) {
        EM36_FP(pEm)->Next_life = 0;
      }
      pEm->Max_life = EM36_FP(pEm)->Next_life + 200;
      pP = pEm->pSin_parts_ptr + 1;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 3;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 12;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_MUTATE_WAIT;
      Snd_se_stad(0x10204, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    case 1:
      switch (EM36_FP(pEm)->Mutate_no) {
        case 0:
          Em36_mutate_smoke(pEm);
          EM36_FP(pEm)->Mutate_no = 1;
          break;
        case 1:
          if (pEm->Move_cnt == 15) {
            Em36_arm_off(pEm);
            EM36_FP(pEm)->Mutate_no = 2;
          }
          break;
        case 2:
          if (pEm->Move_cnt == 15) {
            Em36_head_off(pEm);
            pEm->Type &= 0xfff0;
            pEm->Type |= EM36_TYPE_HEAD_OFF;
            EM36_FP(pEm)->Mutate_no = 3;
            EM36_FP(pEm)->Flg |= EM36_FLG_HEAD_OFF;
            EM36_FP(pEm)->Noise_timer = 60;
          }
          break;
        case 3:
          if (pEm->Move_cnt == 0) {
            Em_dead_flg_on(pEm);
            SET_ROUTINE(pEm, RT_SCE, 0xA, 0, 0);
            pEm->Life = -1;
            return;
          }
          break;
      }
      if (pEm->Move_cnt == 15 || pEm->Move_cnt == 65) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xc, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
      if (pEm->Move_cnt == 45) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xd, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 1, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE | EM36_FLG_DOWN);
        pEm->Be_flg &= ~BE_NO_PUSH;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_dm54(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x1F, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Em36_set_blood(pEm);
      EM36_FP(pEm)->Flg |= EM36_FLG_DOWN;
      Snd_se_enem(0xc, pEm);
      pEm->Type |= TYPE_NO_TARGET;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      EM36_FP(pEm)->Hurt_timer = 0;
      pEm->Hit_r = 600;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
        pEm->Timer0 = (Rnd() & 0x7f) + 150;
        SET_MOTION(pEm, 0x20, 0, 0x1F, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM36_FP(pEm)->Flg |= (EM36_FLG_NO_FLINCH | EM36_FLG_NO_DIE);
        pEm->Status_flg |= ACT_KNOCKED_DOWN;
        pEm->Be_flg &= ~BE_NO_PUSH;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_mutate_smoke(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;
  ulong i;

  pP = pEm->pSin_parts_ptr + 16;
  i = 6;
  do {
    Sv.vx = pP->Pos_x;
    Sv.vy = pP->Pos_y;
    Sv.vz = pP->Pos_z;
    Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), pP->pSuper, &Sv, 0);
    pP++;
  } while (--i);
}

void Em36_arm_off(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr + 6;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 40;
  pP->Timer1 = 9;
  pP->Old_x2 = 0;
  pP->Old_y2 = pEm->Cdir_y;
  pP->Old_z2 = 0;
  Sv.vx = pP->Pos_x;
  Sv.vy = pP->Pos_y;
  Sv.vz = pP->Pos_z;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  pP = pEm->pSin_parts_ptr + 1;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
  Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
  Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Sv, 0);
  Sv.vx -= 20;
  Sv.vy += 50;
  Sv.vz -= 20;
  Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr + 8;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 0;
  pP->Timer1 = 9;
  pP->Old_x2 = 0;
  pP->Old_y2 = pEm->Cdir_y;
  pP->Old_z2 = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
}

void Em36_head_off(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;
  PARTS_W *pS;

  pS = pEm->pSin_parts_ptr + 2;
  pP = pEm->pSin_parts_ptr + 22;
  pP->Be_flg2 |= BE2_DRAW;
  Sv.vx = pS->Pos_x;
  Sv.vy = pS->Pos_y;
  Sv.vz = pS->Pos_z;
  pP->pSuper = pS->pSuper;
  pP->pOya_parts = pS->pOya_parts;
  *(MATRIX *)pP->M = *(MATRIX *)pS->M;
  CompM(pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
  pS->Be_flg2 &= ~BE2_DRAW;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = -20;
  pP->Timer1 = 9;
  pP->Old_x2 = 0;
  pP->Old_y2 = pEm->Cdir_y;
  pP->Old_z2 = 0x338;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  pP = pEm->pSin_parts_ptr + 1;
  Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &Sv, 0);
  Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Sv, 0);
  Sv.vx += 10;
  Sv.vy += 50;
  Sv.vz -= 20;
  Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x600, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr;
  Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
}

void Em36_parts_off(ENEMY_WORK *pEm) {
  PARTS_W *pS;
  PARTS_W *pP;

  pS = pEm->pSin_parts_ptr + 4;
  pP = pEm->pSin_parts_ptr + 23;
  pP->Be_flg2 |= BE2_DRAW;
  pP->pSuper = pS->pSuper;
  pP->pOya_parts = pS->pOya_parts;
  *(MATRIX *)pP->M = *(MATRIX *)pS->M;
  CompM(pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
  pS->Be_flg2 &= ~BE2_DRAW;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 0;
  pP->Timer1 = 15;
  pP->Old_x2 = 0;
  pP->Old_y2 = 0;
  pP->Old_z2 = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  pP = pEm->pSin_parts_ptr + 5;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 0;
  pP->Timer1 = 15;
  pP->Old_x2 = 0;
  pP->Old_y2 = 0;
  pP->Old_z2 = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 0;
  pP->Timer1 = 15;
  pP->Old_x2 = 0;
  pP->Old_y2 = 0;
  pP->Old_z2 = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  pP = EM36_FP(pEm)->pSyo->pSin_parts_ptr + 3;
  pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP->Be_flg2 |= BE2_FLOOR_CLIP;
  pP->Old_x = 0;
  pP->Timer3 = 0;
  pP->Old_z = 0;
  pP->Old_y = 0;
  pP->Timer1 = 15;
  pP->Old_x2 = 0;
  pP->Old_y2 = 0;
  pP->Old_z2 = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
}

void Em36_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    if (pEm->Damage_flg & DMGF_FIRE) {
      Em36_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_BOMB) {
      Em36_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em36_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em36_dm_acid(pEm);
    }
  }
  if (EM36_FP(pEm)->Flg & EM36_FLG_NO_DIE) {
    if (pEm->Damage_no == 30) {
      Em_dead_flg_on(pEm);
      SET_ROUTINE(pEm, RT_SCE, 0xA, 0, 0);
      pEm->Life = -1;
    } else {
      pEm->Life = 0;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
      Em36_set_blood(pEm);
      (*Em36_move_type[(uchar)pEm->Type])(pEm, Kan, Seq);
    }
  } else {
    Em36_die00(pEm, Kan, Seq);
  }
}

void Em36_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xD, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
      if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
        Snd_se_enem(0xd, pEm);
      } else {
        Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      G.Status_flg &= ~STAT_TUISEKI;
      G.Tuiseki_no = 0;
      if (G.Status_flg & STAT_DROP_ITEM) {
        Em_drop_item(pEm, 10);
      }
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      Em_dead_flg_on(pEm);
      if (pEm->Type & EM36_TYPE_MUTATE) {
        SET_ROUTINE(pEm, RT_SCE, 0xA, 0, 0);
        pEm->Life = -1;
        break;
      }
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      if (pEm->Move_cnt == 45) {
        if ((pEm->Type & TYPE_KIND_MASK) != EM36_TYPE_HEAD_OFF) {
          Snd_se_enem(0xb, pEm);
        } else {
          Snd_se_stad(0x1020f, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        }
      }
      if (pEm->Move_cnt < 104 && pEm->Move_cnt % 7 == 1) {
        pP = pEm->pSin_parts_ptr + 3;
        Sv.vx = 100 - (Rnd() & 1) * 200;
        Sv.vy = 0;
        Sv.vz = 100 - (Rnd() & 1) * 200;
        Esp_call(ESP_BIT(4, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &Sv, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xf00, Rnd() << 4), &pP->Workm, 0, 0);
        pP = pEm->pSin_parts_ptr + 5;
        Esp_call(ESP_BIT(4, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x800, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(4, 0, 5, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      Spd_get_hokan(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
        pEm->Be_flg &= ~BE_NO_PUSH;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Type & TYPE_PLC) {
    Em_Scenario(pEm, Kan, Seq);
  } else {
    (*Em36_sce[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Em36_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 0x1F, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get_hokan(pEm, Kan, Seq, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
    case 1:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      Add_speedXZ(pEm, 0);
      if (pEm->Sce_free1 & 8 && G.Status_flg & STAT_DROP_ITEM) {
        Em_drop_item(pEm, 0x1e);
      }
      break;
    case 2:
      if (pEm->Sce_free1) {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      break;
  }
}

void Em36_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_SCE, 0, 0, 0);
        pEm->Cdir_y += ANG_180;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em36_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      pEm->Routine_2 = 1;
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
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
        EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      break;
  }
}

void Em36_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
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

void Em36_sce06(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0 + 0x700);
      Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      pEm->Move_cnt--;
      pEm->Spd_x = 600;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      if (pEm->Sce_free1 & 1) {
        pEm->Routine_2 = 1;
      }
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      break;
    case 1:
      Add_speedXZ(pEm, 0);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 30;
      if (pEm->Pos_y > -100) {
        pEm->Pos_y = 0;
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      pEm->Move_no++;
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 3;
      pEm->Routine_2 = 3;
      EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Sce_free1 |= 0x40;
      pEm->Timer0 = pEm->Spd_x;
    case 3:
      pEm->Timer0 -= 50;
      if (pEm->Timer0 < 0) {
        pEm->Timer0 = 0;
      }
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Spd_x += pEm->Timer0;
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 4;
        pEm->Sce_free1 |= 0x80;
        pEm->Cdir_y += ANG_180;
        if (pEm->Sce_free1 & 2) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      break;
    case 5:
      pEm->Move_no++;
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 0;
      pEm->Routine_2 = 6;
      pEm->Timer0 = 600;
    case 6:
      pEm->Timer0 -= 50;
      if (pEm->Timer0 < 0) {
        pEm->Timer0 = 0;
      }
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Spd_x += pEm->Timer0;
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 7;
        pEm->Sce_free1 |= 0x80;
        pEm->Cdir_y += ANG_180;
        if (pEm->Sce_free1 & 2) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 7:
      break;
  }
}

void Em36_sce07(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0);
      Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      pEm->Move_cnt--;
      pEm->Spd_x = 0;
      pEm->Spd_y = pEm->Sce_free2;
      pEm->Spd_z = 0;
      if (pEm->Sce_free1 & 1) {
        pEm->Routine_2 = 1;
      }
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      break;
    case 1:
      pEm->Routine_2 += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x10400);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += pEm->Sce_free3;
      if (pEm->Spd_y > 0) {
        pEm->Sce_free1 |= 0x20;
      }
      if (pEm->Pos_y > pEm->Ground - 100 && pEm->Spd_y > 0) {
        pEm->Routine_2 = 3;
        pEm->Pos_y = pEm->Ground;
      }
      break;
    case 2:
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += pEm->Sce_free3;
      if (pEm->Spd_y > 0) {
        pEm->Sce_free1 |= 0x20;
      }
      if (pEm->Pos_y > pEm->Ground - 100 && pEm->Spd_y > 0) {
        pEm->Routine_2 = 3;
        pEm->Pos_y = pEm->Ground;
      }
      break;
    case 3:
      pEm->Move_no++;
      pEm->Move_cnt = 10;
      pEm->Hokan_flg = 3;
      pEm->Routine_2 = 4;
      Snd_se_enem(10, pEm);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Sce_free1 |= 0x40;
    case 4:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
        pEm->Routine_2 = 5;
        pEm->Sce_free1 |= 0x80;
        if (pEm->Sce_free1 & 2) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
        if (pEm->Sce_free1 & 4) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          SET_ROUTINE(pEm, RT_MOVE, 2, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 5:
      break;
  }
}

void Em36_sce08(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0 + 0xf0000);
      if (pEm->Sce_free1 & 1) {
        pEm->Routine_2 = 1;
      }
      EM36_FP(pEm)->Flg |= EM36_FLG_NO_FLINCH;
      break;
    case 1:
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x100)) {
        pEm->Move_no++;
        pEm->Hokan_flg = 3;
        pEm->Routine_2 = 2;
        pEm->Spd_y = 0;
        pEm->Spd_x += 120;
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
      if (pEm->Pos_y > -100) {
        pEm->Pos_y = 0;
        pEm->Routine_2 = 4;
      }
      break;
    case 3:
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 30;
      if (pEm->Pos_y > -100) {
        pEm->Pos_y = 0;
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      pEm->Move_no++;
      pEm->Move_cnt = 10;
      pEm->Hokan_flg = 3;
      pEm->Routine_2 = 5;
      Snd_se_enem(10, pEm);
      EM36_FP(pEm)->Flg &= ~EM36_FLG_NO_FLINCH;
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
          SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      break;
  }
}

void (*Pldamage_Em36_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em36_pldm00, Em36_pldm00, Em36_pldm02, Em36_pldm02};
void Em36_sce09(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;
  PARTS_W *pQ;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, pEm->Sce_free0 + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(13, pEm);
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      EM36_FP(pEm)->Mutate_no = 1;
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 9;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      Snd_se_stad(0x10204, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    case 1:
      if (pEm->Move_cnt % 60 == 0) {
        pQ = pEm->pSin_parts_ptr + 16;
        i = 6;
        do {
          Sv.vx = pQ->Pos_x;
          Sv.vy = pQ->Pos_y;
          Sv.vz = pQ->Pos_z;
          Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), pQ->pSuper, &Sv, 0);
          pQ++;
        } while (--i);
      }
      if (pEm->Move_cnt == 30) {
      pP = pEm->pSin_parts_ptr + 21;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 0;
      pP->Timer1 = 5;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y + ANG_180;
      pP->Old_z2 = -900;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      }
      if (pEm->Move_cnt == 60) {
      pP = pEm->pSin_parts_ptr + 20;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 0;
      pP->Timer1 = 5;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y + ANG_135;
      pP->Old_z2 = -724;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 19;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 0;
      pP->Timer1 = 5;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y + ANG_135;
      pP->Old_z2 = -824;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      }
      if (pEm->Move_cnt == 80) {
      pP = pEm->pSin_parts_ptr + 16;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 20;
      pP->Timer1 = 9;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y - 812;
      pP->Old_z2 = -624;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      if (pEm->Move_cnt == 85) {
      pP = pEm->pSin_parts_ptr + 17;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 30;
      pP->Timer1 = 9;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y - ANG_45;
      pP->Old_z2 = -524;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, ANG_180), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      if (pEm->Move_cnt == 99) {
      pP = pEm->pSin_parts_ptr + 18;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
      pP->Old_x = 0;
      pP->Timer3 = 0;
      pP->Old_z = 0;
      pP->Old_y = 40;
      pP->Timer1 = 9;
      pP->Old_x2 = 0;
      pP->Old_y2 = pEm->Cdir_y;
      pP->Old_z2 = -424;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, 0), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x800, ANG_180), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      }
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Sce_free1 |= 0x80;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      break;
  }
}

void Em36_sce0a(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pS;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2 = 1;
      Em_dead_flg_on(pEm);
      pEm->Damage_cnt |= DAMAGE_LOCK;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0x1000;
        EM36_FP(pEm)->pSyo->Spd_x = 0x200;
      }
      pS = pEm->pSin_parts_ptr + 9;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pS->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 1;
      pS = pEm->pSin_parts_ptr + 2;
      Sv.vx = pS->Pos_x;
      Sv.vy = pS->Pos_y;
      Sv.vz = pS->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, ANG_180), &pP->Workm, &Sv, 0);
      pS = pEm->pSin_parts_ptr + 6;
      Sv.vx = pS->Pos_x;
      Sv.vy = pS->Pos_y;
      Sv.vz = pS->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, ANG_180), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 3;
      pS = pEm->pSin_parts_ptr + 4;
      Sv.vx = pS->Pos_x;
      Sv.vy = pS->Pos_y;
      Sv.vz = pS->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pS->Workm, &Sv, 0);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pS->Workm, &Sv, 0);
    case 1:
      if (pEm->Move_cnt == 18) {
        if (EM36_FP(pEm)->Mutate_no <= 1) {
          Em36_arm_off(pEm);
        }
        if (EM36_FP(pEm)->Mutate_no <= 2) {
          Em36_head_off(pEm);
          pEm->Type &= 0xfff0;
          pEm->Type |= EM36_TYPE_HEAD_OFF;
        }
      }
      if (pEm->Move_cnt == 90) {
        Em36_parts_off(pEm);
      }
      if (pEm->Move_cnt == 25) {
        Snd_se_stad(0x1020d, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
      Spd_get_hokan(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Sce_free1 |= 0x80;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
}

void Em36_sce0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  short Ox;
  short Oz;

  pE = G.pEnemy[pEm->Sce_free0];
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0x13, 0, 0xF, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, pE->Pos_x, pE->Pos_z, ANG_180);
      pE->pEnemy_ptr = pEm;
      Set_base_pos(pE, Kan, Seq, 0);
      pE->Neck_flg |= NECK_FORWARD;
      pE->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      pE->Be_flg |= BE_GRAB;
      EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
      EM36_FP(pEm)->pSyo->Routine_1 = 4;
      EM36_FP(pEm)->pSyo->Routine_2 = 0;
    case 1:
      pEm->Base_pos_x = pE->Base_pos_x;
      pEm->Base_pos_z = pE->Base_pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 0x14, 0, 0, 0);
        pEm->Timer3 = 4;
      }
      break;
    case 2:
      pEm->Base_pos_x = pE->Base_pos_x;
      pEm->Base_pos_z = pE->Base_pos_z;
      Spd_get(pEm, Kan, Seq, 0);
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200) && --pEm->Timer3 == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 0x15, 0, 0, 0);
        EM36_FP(pEm)->pSyo->Routine_0 = RT_MOVE;
        EM36_FP(pEm)->pSyo->Routine_1 = 4;
        EM36_FP(pEm)->pSyo->Routine_2 = 3;
      }
      break;
    case 3:
      if (pEm->Move_cnt == 0) {
        Ox = pEm->Spd_base_x;
        Oz = pEm->Spd_base_z;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x -= Ox;
        pEm->Spd_z -= Oz;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 4;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      break;
  }
}

void Em36_Dead(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage = (KAGE_WORK *)pEm->pKage_work;

  switch (pEm->Routine_1) {
    case 0:
      pEm->Neck_flg |= NECK_OFF;
      pEm->At_no = 0;
      pEm->Life = -1;
      pEm->Routine_1 = 1;
      Em_dead_flg_on(pEm);
      pEm->Timer2 = 120;
      if (EM36_FP(pEm)->pSyo) {
        EM36_FP(pEm)->pSyo->Routine_0 = RT_DEAD;
        EM36_FP(pEm)->pSyo->Routine_1 = 0;
        EM36_FP(pEm)->pSyo->Routine_2 = 0;
        EM36_FP(pEm)->pSyo->Spd_y = 0;
        EM36_FP(pEm)->pSyo->Spd_x = 0;
      }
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

void Pldamege_Em136(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em36_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ox;
  short Oz;
  short Dir;
  long Cnt;
  ENEMY_WORK *pE;

  pE = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Damage_no = 0x18;
      pEm->Timer0 = pEm->At_d;
      pEm->At_w = 0;
      pEm->At_d = 0;
      pEm->Timer2 = 8;
      if (pEm->Timer1 > 2000) {
        pEm->Timer2 = 5;
      }
      if (pEm->Timer1 > 3000) {
        pEm->Timer2 = 3;
      }
      if (pEm->Timer1 > 3500) {
        pEm->Timer2 = 0;
      }
      pEm->Damage_no = 0;
      pEm->Be_flg |= BE_NO_SCA;
    case 1:
      if (pEm->Move_cnt < 10) {
        Goto01(pEm, pE->Cdir_y + ANG_180, 0x100);
      }
      Ox = pEm->Pos_x;
      Oz = pEm->Pos_z;
      Dir = pEm->Cdir_y;
      pEm->Cdir_y = pE->Cdir_y + ANG_180;
      pEm->Cdir_y += ANG_180;
      Cnt = pEm->Move_cnt;
      if (pEm->Move_cnt < pEm->Timer2) {
        pEm->Move_cnt = pEm->Timer2;
      }
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y = Dir;
      pEm->Move_cnt = Cnt;
      pEm->Pos_x -= (pEm->Hokan_flg * (pEm->Pos_x - Ox)) >> 3;
      pEm->Pos_z -= (pEm->Hokan_flg * (pEm->Pos_z - Oz)) >> 3;
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 1, 0, 0, 0);
        pEm->Be_flg |= BE_NO_SCA;
        Goto01(pEm, pE->Cdir_y + ANG_180, ANG_180);
        pEm->Base_pos_x = pE->Base_pos_x;
        pEm->Base_pos_z = pE->Base_pos_z;
      }
      break;
    case 2:
      G.Status_flg |= STAT_PL_BUSY;
      pEm->Cdir_y += ANG_180;
      Spd_get(pEm, Kan, Seq, 0);
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= ANG_180;
      if (Joint_move2(pEm, Kan, Seq, 0x200) && --pEm->Timer3 == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 2, 0, 0, 0);
        pEm->Be_flg &= ~BE_NO_SCA;
        pEm->At_w = pEm->Timer0;
        pEm->At_d = pEm->Timer0;
        Rumble_pulse(2, 0);
        Rumble_ramp(45, 150, 0, 0);
        G.Status_flg &= ~STAT_PL_BUSY;
      }
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Rumble_pulse(4, 0);
        Rumble_set(6, 250, 0);
        Rumble_ramp(25, 150, 40, 6);
      }
      break;
    case 3:
      if (pEm->Move_cnt == 0) {
        Ox = pEm->Spd_base_x;
        Oz = pEm->Spd_base_z;
      }
      pEm->Cdir_y += ANG_180;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= ANG_180;
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x -= Ox;
        pEm->Spd_z -= Oz;
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        if (pEm->Routine_0 != RT_EM_DIE) {
          pEm->Routine_2 = 4;
          pEm->Be_flg &= ~BE_GRAB;
          pE->Be_flg &= ~BE_GRAB;
          SET_MOTION(pEm, 6, 0, 7, 0);
          pEm->Timer3 = 0;
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          pEm->Damage_no = 0x80;
        } else {
          SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
        }
      }
      Add_speedXZ(pEm, ANG_180);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Snd_se_stad(0x10229, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Rumble_pulse(3, 0);
        Rumble_set(6, 200, 0);
        Rumble_pulse(2, 8);
        Rumble_set(4, 200, 8);
      }
      break;
    case 4:
      Spd_get(pEm, Kan, Seq, 0);
      if (Gacha_ch() && pEm->Life > 50) {
        pEm->Timer3 = 1;
      }
      if (!(pEm->Move_cnt & 1) && pEm->Timer3 && pEm->Move_cnt < 55) {
        Joint_move2(pEm, Kan, Seq, 0x200);
        pEm->Timer3 = 0;
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 5;
        SET_MOTION(pEm, 5, 0, 0xF, 0);
        pEm->Timer3 = 45;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 5:
      Joint_move2(pEm, Kan, Seq, 0x100);
      pEm->Timer3 -= Gacha_ch() * 15 + 1;
      if (pEm->Timer3 < 0) {
        pEm->Routine_2 = 6;
        SET_MOTION(pEm, 9, 0, 7, 0);
      }
      break;
    case 6:
      if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
        pEm->Routine_2 = 7;
        SET_MOTION(pEm, 5, 0, 3, 0);
        pEm->Timer3 = 0;
      }
      break;
    case 7:
      if (Gacha_ch() && pEm->Life > 20) {
        pEm->Timer3 = 1;
      }
      if (!(pEm->Move_cnt & 1) && pEm->Timer3 && pEm->Move_cnt < 15) {
        Joint_move2(pEm, Kan, Seq, 0x10400);
        pEm->Timer3 = 0;
      }
      if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        pEm->Neck_flg &= ~NECK_FORWARD;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      if (pEm->Move_cnt == 15 || pEm->Move_cnt == 16) {
        pEm->Damage_no = 0;
      }
      break;
    case 8:
      SET_MOTION(pEm, 7, 0, 3, 0);
      pEm->Routine_2 = 9;
      Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    case 9:
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Timer3 = 5;
        pEm->Routine_2 = 6;
        SET_MOTION(pEm, 9, 7, 7, 0);
      }
      break;
  }
}

uchar lbl_80201888[0xC] = {0x0C, 0x00, 0x10, 0x00, 0x10, 0x00, 0x10, 0x00, 0x11, 0x9A, 0x08, 0x00};
void Em36_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  short X;
  short Z;
  short Dir;

  pE = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      pEm->Damage_no = 24;
    case 1:
      if (pEm->Move_cnt < 10) {
        Goto01(pEm, pE->Cdir_y + ANG_180, 0x100);
      }
      X = pEm->Pos_x;
      Z = pEm->Pos_z;
      Dir = pEm->Cdir_y;
      pEm->Cdir_y = pE->Cdir_y + ANG_180;
      pEm->Cdir_y += ANG_180;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Cdir_y = Dir;
      if (pEm->Move_cnt > 12) {
        pEm->Spd_x = pEm->Timer0 * pEm->Spd_x / 4413;
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 4, 0, 7, 0);
        pEm->Timer3 = 0;
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, ANG_180);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_stad(0x10000, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Rumble_pulse(3, 0);
        Rumble_set(15, 150, 0);
        Rumble_ramp(30, 150, 0, 15);
      }
      if (pEm->Move_cnt > 15 && pEm->Move_cnt < 35 && pEm->Move_cnt & 3) {
        Rumble_pulse((Rnd() + 1) & 1, 0);
      }
      break;
    case 2:
      if (Gacha_ch() && pEm->Life > 70) {
        pEm->Timer3 = 1;
      }
      if (pEm->Id < 8) {
        if (!(pEm->Move_cnt & 1) && pEm->Timer3 && pEm->Move_cnt < 45) {
          Joint_move2(pEm, Kan, Seq, 0x200);
          pEm->Timer3 = 0;
        }
        if (pEm->Move_cnt == 50) {
          pEm->Neck_flg &= ~NECK_FORWARD;
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
        }
      } else {
        Spd_get(pEm, Kan, Seq, 0);
        if (pEm->Move_cnt == 35) {
          pEm->Neck_flg &= ~NECK_FORWARD;
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
        }
      }
      if (Joint_move2(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Pldie_Em136(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em36_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em36_dodge_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  long Div;
  long N;

  pPl = PL;
  EM36_FP(pEm)->Flg &= ~EM36_FLG_DODGE;
  if (EM36_FP(pEm)->Dodge_timer & 0x7f) {
    EM36_FP(pEm)->Dodge_timer--;
  }
  if (EM36_FP(pEm)->Dodge_timer & 0x80 && !(EM36_FP(pEm)->Dodge_timer & 0x7f)) {
    EM36_FP(pEm)->Flg |= EM36_FLG_DODGE;
    EM36_FP(pEm)->Dodge_timer &= 0x7f;
  }
  if (!(EM36_FP(pEm)->Dodge_timer & 0x80) && (ushort)Get_le32(&pPl->Routine_0) == (5 << 8 | RT_MOVE) &&
      !Cdir_ck(pEm, pPl) &&
      !Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 128) && G.Room_player_flg & ROOM_PL_SHOT) {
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
    if (Div) {
      N = (long)pEm->L_pl / Div - 5;
      if (N >= 0) {
        EM36_FP(pEm)->Dodge_timer = N | 0x80;
      }
    }
  }
}

void Em36_head_jerk(ENEMY_WORK *pEm) {
  MATRIX M;
  SVECTOR Rot;
  char Tbl[8] = {8, 12, -8, -12, -4, 0, 4, 0};
  PARTS_W *pP;

  switch (EM36_FP(pEm)->Head_mode) {
    case 0:
      break;
    case 1:
      EM36_FP(pEm)->Head_dir = (char)Tbl[Rnd() & 7];
      EM36_FP(pEm)->Head_mode = 2;
      EM36_FP(pEm)->Head_cnt = 0;
      EM36_FP(pEm)->Head_sign = 1;
      if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
        EM36_FP(pEm)->Head_sign = -1;
      }
    case 2:
      pP = pEm->pSin_parts_ptr + 1;
      Rot.vx = 0;
      Rot.vy = EM36_FP(pEm)->Head_sign * -(EM36_FP(pEm)->Head_cnt * EM36_FP(pEm)->Head_dir * 8);
      Rot.vz = EM36_FP(pEm)->Head_sign * -(EM36_FP(pEm)->Head_cnt * 8 * 8);
      RotMatrix(&Rot, &M);
      MulMatrix((MATRIX *)pP->M, &M);
      if (EM36_FP(pEm)->Head_cnt++ > 2) {
        EM36_FP(pEm)->Head_mode = 3;
        EM36_FP(pEm)->Head_cnt = 16;
      }
      break;
    case 3:
      pP = pEm->pSin_parts_ptr + 1;
      Rot.vx = 0;
      Rot.vy = EM36_FP(pEm)->Head_sign * -(EM36_FP(pEm)->Head_cnt * EM36_FP(pEm)->Head_dir);
      Rot.vz = EM36_FP(pEm)->Head_sign * -(EM36_FP(pEm)->Head_cnt * 8);
      RotMatrix(&Rot, &M);
      MulMatrix((MATRIX *)pP->M, &M);
      if (!EM36_FP(pEm)->Head_cnt--) {
        EM36_FP(pEm)->Head_mode = 0;
      }
      break;
  }
}

void Em36_set_blood(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  long Unused;
  long Dir;
  PARTS_W *pP;
  long Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);

  Unused = 0;
  Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
  Dir -= pEm->Cdir_y;
  if (pEm->Damage_flg & (DMGF_FREEZE | DMGF_ACID)) {
    return;
  }
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
    pP = pEm->pSin_parts_ptr;
    Sv.vx = 0x40 - (Rnd() & 0x7f);
    Sv.vy = 1500;
    Sv.vz = 0x40 - (Rnd() & 0x7f);
    Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, Dir), &pP->Workm, &Sv, 0);
  } else if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_HIGH) {
    pP = pEm->pSin_parts_ptr + 2;
    Sv.vx = 0x40 - (Rnd() & 0x7f);
    Sv.vy = 0;
    Sv.vz = 0x40 - (Rnd() & 0x7f);
    Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR(0x1000, Dir), &pP->Workm, &Sv, 0);
  } else {
    pP = pEm->pSin_parts_ptr;
    Sv.vx = 0x40 - (Rnd() & 0x7f);
    Sv.vy = 200;
    Sv.vz = 0x40 - (Rnd() & 0x7f);
    Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, Dir), &pP->Workm, &Sv, 0);
  }
  if (pEm->Damage_no == 5) {
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Dir + 0x80 - Rnd()), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Dir + 0x80 - Rnd()), &pP->Workm, &Sv, 0);
  }
}

void Em36_dm_acid(ENEMY_WORK *pEm) {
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
    ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pEm->Coat_x);
    pEm->Coat_type = 0x230;
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
    } else {
      pP = pEm->pSin_parts_ptr + 9;
      Sv.vx = 128 - Rnd();
      Sv.vy = -172 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
    }
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 9;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
}

void Em36_dm_fire(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  pEm->Status_flg |= ACT_BURNING;
  pP = pEm->pSin_parts_ptr + 13;
  Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0xa00, 0), &pP->Workm, 0, 0);
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
    pP = pEm->pSin_parts_ptr + 11;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0xa00, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr + 14;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0xa00, 0), &pP->Workm, 0, 0);
  } else {
    pP = pEm->pSin_parts_ptr + 9;
    Sv.vx = 128 - Rnd();
    Sv.vy = -300;
    Sv.vz = 128 - Rnd();
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1f00, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, &Sv, 0);
    pP = pEm->pSin_parts_ptr + 3;
    Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0xa00, 0), &pP->Workm, 0, 0);
  }
}

void Em36_dm_freeze(ENEMY_WORK *pEm) {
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
    ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pEm->Coat_x);
    pEm->Coat_type = 0x40;
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
    } else {
      pP = pEm->pSin_parts_ptr + 9;
      Sv.vx = 128 - Rnd();
      Sv.vy = -172 - Rnd();
      Sv.vz = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, &Sv, 0);
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 3) + 0x800, 0), &pP->Workm, 0, 0);
    }
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg2 |= BE2_COAT_LIT;
    pP = pEm->pSin_parts_ptr + 9;
    pP->Be_flg2 |= BE2_COAT_LIT;
  }
}

void Em36_head_morph(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  pP = pP = pP = pP = pP;
  pP = pEm->pSin_parts_ptr + 2;
  EM36_FP(pEm)->Head_morph_mode = 0;
  if (Get_le16(pEm->pNow_seq) & 0x800) {
    EM36_FP(pEm)->Head_morph_mode = 1;
  }
  switch (EM36_FP(pEm)->Head_morph_mode) {
  case 0:
    SA_RATE(pP, 0) -= 0x100;
    if (SA_RATE(pP, 0) <= 0) {
      SA_RATE(pP, 0) = 0;
    }
    break;
  case 1:
    SA_RATE(pP, 0) += 0x100;
    if (SA_RATE(pP, 0) >= 0x1000) {
      SA_RATE(pP, 0) = 0x1000;
      EM36_FP(pEm)->Head_morph_mode = 1;
    }
    break;
  }
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
}

void Em36_tentacle_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short Spd;
  ulong i;

  pP = pEm->pSin_parts_ptr + 16;
  i = 6;
  Spd = 0x400;
  if (pEm->Routine_0 == RT_DAMAGE || pEm->Routine_0 == RT_DIE) {
    Spd = 0x800;
  }
  if (pEm->Routine_0 == RT_DEAD || *(short *)&pEm->Routine_0 == Swap16(8 << 8 | RT_MOVE)) {
    Spd = 0x80;
  }
  do {
    if (pEm->Routine_0 == RT_DEAD) {
      pP->Size_y -= 8;
      if (pP->Size_y < 0x600) {
        pP->Size_y = 0x600;
      }
    }
    switch (MORPH_FP(pP)->Morph_no) {
    case 0:
      SA_RATE(pP, 4) -= Spd;
      if (SA_RATE(pP, 4) <= 0) {
        SA_RATE(pP, 4) = 0;
      }
      SA_RATE(pP, 6) -= Spd;
      if (SA_RATE(pP, 6) <= 0) {
        SA_RATE(pP, 6) = 0;
      }
      SA_RATE(pP, 0) += Spd;
      if (SA_RATE(pP, 0) >= 0x1000) {
        SA_RATE(pP, 0) = 0x1000;
        MORPH_FP(pP)->Morph_no = 1;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 3;
        }
      }
      break;
    case 1:
      SA_RATE(pP, 5) -= Spd;
      if (SA_RATE(pP, 5) <= 0) {
        SA_RATE(pP, 5) = 0;
      }
      SA_RATE(pP, 0) -= Spd;
      if (SA_RATE(pP, 0) <= 0) {
        SA_RATE(pP, 0) = 0;
      }
      SA_RATE(pP, 1) += Spd;
      if (SA_RATE(pP, 1) >= 0x1000) {
        SA_RATE(pP, 1) = 0x1000;
        MORPH_FP(pP)->Morph_no = 2;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 4;
        }
      }
      break;
    case 2:
      SA_RATE(pP, 6) -= Spd;
      if (SA_RATE(pP, 6) <= 0) {
        SA_RATE(pP, 6) = 0;
      }
      SA_RATE(pP, 1) -= Spd;
      if (SA_RATE(pP, 1) <= 0) {
        SA_RATE(pP, 1) = 0;
      }
      SA_RATE(pP, 2) += Spd;
      if (SA_RATE(pP, 2) >= 0x1000) {
        SA_RATE(pP, 2) = 0x1000;
        MORPH_FP(pP)->Morph_no = 3;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 5;
        }
      }
      break;
    case 3:
      SA_RATE(pP, 0) -= Spd;
      if (SA_RATE(pP, 0) <= 0) {
        SA_RATE(pP, 0) = 0;
      }
      SA_RATE(pP, 2) -= Spd;
      if (SA_RATE(pP, 2) <= 0) {
        SA_RATE(pP, 2) = 0;
      }
      SA_RATE(pP, 3) += Spd;
      if (SA_RATE(pP, 3) >= 0x1000) {
        SA_RATE(pP, 3) = 0x1000;
        MORPH_FP(pP)->Morph_no = 4;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 6;
        }
      }
      break;
    case 4:
      SA_RATE(pP, 1) -= Spd;
      if (SA_RATE(pP, 1) <= 0) {
        SA_RATE(pP, 1) = 0;
      }
      SA_RATE(pP, 3) -= Spd;
      if (SA_RATE(pP, 3) <= 0) {
        SA_RATE(pP, 3) = 0;
      }
      SA_RATE(pP, 4) += Spd;
      if (SA_RATE(pP, 4) >= 0x1000) {
        SA_RATE(pP, 4) = 0x1000;
        MORPH_FP(pP)->Morph_no = 5;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 0;
        }
      }
      break;
    case 5:
      SA_RATE(pP, 2) -= Spd;
      if (SA_RATE(pP, 2) <= 0) {
        SA_RATE(pP, 2) = 0;
      }
      SA_RATE(pP, 4) -= Spd;
      if (SA_RATE(pP, 4) <= 0) {
        SA_RATE(pP, 4) = 0;
      }
      SA_RATE(pP, 5) += Spd;
      if (SA_RATE(pP, 5) >= 0x1000) {
        SA_RATE(pP, 5) = 0x1000;
        MORPH_FP(pP)->Morph_no = 6;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 1;
        }
      }
      break;
    case 6:
      SA_RATE(pP, 3) -= Spd;
      if (SA_RATE(pP, 3) <= 0) {
        SA_RATE(pP, 3) = 0;
      }
      SA_RATE(pP, 5) -= Spd;
      if (SA_RATE(pP, 5) <= 0) {
        SA_RATE(pP, 5) = 0;
      }
      SA_RATE(pP, 6) += Spd;
      if (SA_RATE(pP, 6) >= 0x1000) {
        SA_RATE(pP, 6) = 0x1000;
        MORPH_FP(pP)->Morph_no = 0;
        if (Rnd() & 1) {
          MORPH_FP(pP)->Morph_no = 2;
        }
      }
    }
    Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    pP++;
  } while (--i);
}

void Em36_bleed_0(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Move_cnt & 7) == 1 && Rnd() & 1) {
    Sv.vx = -295;
    Sv.vy = -65;
    Sv.vz = 240;
    pP = pEm->pSin_parts_ptr + 1;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
    Sv.vx = 7;
    Sv.vy = 380;
    Sv.vz = 118;
    pP = pEm->pSin_parts_ptr + 4;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
  if ((pEm->Move_cnt & 7) == 4 && Rnd() & 1) {
    Sv.vx = -143;
    Sv.vy = 340;
    Sv.vz = -2;
    pP = pEm->pSin_parts_ptr + 4;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
    Sv.vx = -268;
    Sv.vy = -510;
    Sv.vz = -300;
    pP = pEm->pSin_parts_ptr + 1;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x800, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
}

void Em36_bleed_1(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Move_cnt & 7) == 2 && Rnd() & 1) {
    Sv.vx = 0;
    Sv.vy = -450;
    Sv.vz = 400;
    pP = pEm->pSin_parts_ptr + 1;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x1000, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
}

void Em36_bleed_2(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  if ((pEm->Move_cnt & 7) == 5 && Rnd() & 1) {
    Sv.vx = 20;
    Sv.vy = -700;
    Sv.vz = 0;
    pP = pEm->pSin_parts_ptr + 1;
    Esp_call(ESP_BIT(0, 0, 0x17, ESP_BLOOD), ESP_MAG_DIR(Rnd() + 0x1400, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(0, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, 0);
  }
}
