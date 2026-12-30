#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "om_work.h"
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
#include "root_ck.h"
#include "md_sub.h"
#include "sub_limb.h"
#include "em_id.h"

/* ENEMY_WORK.Type, bits */
#define EM38_TYPE_KIND_MASK 3
#define EM38_TYPE_CRAWL 1 /* the death hit dropped him (Em38_die00): crawls to Em38_crawl_goal */
#define EM38_TYPE_LIMP 2  /* arms and head are not moved any more */

/* ENEMY_WORK.Free as em38 uses it (offsets in ENEMY_WORK). */
typedef struct EM38_FREE {
  struct ENEMY_WORK *pEm39_0; /* 0x1CC: the first em39 in the room */
  struct ENEMY_WORK *pEm39_1; /* 0x1D0: the second em39 in the room */
  ushort Flg;            /* 0x1D4: EM38_FLG_* */
  uchar Atk_timer;       /* 0x1D6: count-down; no close attack (mv05/mv09) while set */
  uchar Turn_timer;      /* 0x1D7: count-down; no turn (mv04) while set */
  short Head_aim;        /* 0x1D8: head turn wanted, toward the player */
  short Head_turn;       /* 0x1DA: head turn applied to parts 1 and 2 */
  uchar Head_mode;       /* 0x1DC: hit jerk of the head */
  char Head_cnt;         /* 0x1DD */
  char Head_sign;        /* 0x1DE */
  char Head_dir;         /* 0x1DF */
  short Turn_y;          /* 0x1E0: Cdir_y at the start of the tick, then the turn made in it; 0: head to the front */
  uchar Area_no;         /* 0x1E2: Em38_area_tbl entry walked to */
  uchar High_atk_cnt;    /* 0x1E3: attacks left on the raised level before he climbs down (mv0b) */
  uchar Spray_no;        /* 0x1E4: as ENEMY_WORK.Spray_no */
  char Spray_cnt;        /* 0x1E5 */
  short Spray_dir;       /* 0x1E6 */
  uchar Back_atk_timer;  /* 0x1E8: count-down; no attack to the back (mv06) while set */
  uchar Far_atk_timer;   /* 0x1E9: count-down; no far attack (mv07/mv08) while set */
  short Area_timer;      /* 0x1EA: count-down; no area walk while set */
  short Unseen_cnt;      /* 0x1EC: ticks the player has been out of sight */
  uchar pad1EE[0x1FC - 0x1EE];
} EM38_FREE;

#define EM38_FP(pEm) ((EM38_FREE *)(pEm)->Free)

/* PARTS_W.Free of a dragging arm part (16-19). */
typedef struct EM38_ARM_FREE {
  uchar pad74[0x38];     /* 0x74 */
  short Tip_x;           /* 0xAC: the part's far end at the last tick, in the room */
  short Tip_y;           /* 0xAE */
  short Tip_z;           /* 0xB0 */
  uchar padB2[2];        /* 0xB2 */
  short Bend;            /* 0xB4: the last turn, changed by 32 a tick past the limit */
  short Dir_y;           /* 0xB6: direction from the far end back to the joint */
} EM38_ARM_FREE;

#define EM38_ARM_FP(pP) ((EM38_ARM_FREE *)(pP)->Free)

/* PARTS_W.Free of the worms (23-26) and their pods (27-30). */
typedef struct EM38_POD_FREE {
  uchar pad74[0x38];     /* 0x74 */
  short Timer;           /* 0xAC */
  short Spd_z;           /* 0xAE */
  short unkB0;           /* 0xB0 */
  short Spd_y;           /* 0xB2 */
  short Step;            /* 0xB4: Em38_pod_move, Em38_worm_move; 0 at rest */
  short Spd_x;           /* 0xB6 */
} EM38_POD_FREE;

#define EM38_POD_FP(pP) ((EM38_POD_FREE *)(pP)->Free)

/* EM38_FREE.Flg bits */
#define EM38_FLG_AREA_WALK 0x2  /* walking to an Em38_area_tbl entry (mv0a): Root_ck aims there, not at the player */
#define EM38_FLG_INTRO 0x10     /* from Init until the growth scene ends (Em38_sce01): no arm and foot code */
#define EM38_FLG_SEE_PL 0x20    /* no wall between his head and the player (Sca_ck_line); else Unseen_cnt counts */
#define EM38_FLG_COLLAPSED 0x40 /* the death hit has dropped him (Em38_die00); he crawls from then on */

/* An extra collision block (0x40 bytes, as OM_ATD). */
typedef struct EM38_ATD_W {
  uchar No;              /* 0x00 */
  uchar At_flg;          /* 0x01 */
  uchar At_type;         /* 0x02 */
  uchar At_em_no;        /* 0x03 */
  struct ENEMY_WORK *pEm; /* 0x04 */
  uchar pad8[0x12];
  ushort At_w;           /* 0x1A */
  ushort At_d;           /* 0x1C */
  short At_h;            /* 0x1E */
  uchar pad20[0x4];
  short Ofs_x;           /* 0x24 */
  short Ofs_y;           /* 0x26 */
  short Ofs_z;           /* 0x28 */
  uchar pad2A[0x6];
  MATRIX *pSuper;        /* 0x30 */
  uchar pad34[0xC];
} EM38_ATD_W;

#define EM38_ATD(n) (&((EM38_ATD_W *)Em38_atd)[n])

/* em38: a Nemesis form (ID_TUISEKI*). */

extern void (*Em38_br[])(ENEMY_WORK *pEm);
extern void (*Em38_move_type[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Em38_mv[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Em38_sce[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Pldamage_Em38_tbl[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Pldie_Em38_tbl[2])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em38_tentacle_move(ENEMY_WORK *);
void Em38_worm_move(ENEMY_WORK *pEm);
void Em38_bleed(ENEMY_WORK *);
void Em38_puff_set(ENEMY_WORK *pEm);
void Em38_pod_move(ENEMY_WORK *);
void Em38_arm_move(ENEMY_WORK *);
void Em38_arm_bend(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB, short Lim);
void Em38_head_move(ENEMY_WORK *);
void Em38_part_scale(ENEMY_WORK *, PARTS_W *, long);
void Em38_dm_fire(ENEMY_WORK *);
void Em38_dm_freeze(ENEMY_WORK *);
void Em38_dm_acid(ENEMY_WORK *);
void Em38_set_blood(ENEMY_WORK *);
void Em38_die00(ENEMY_WORK *, ulong, ulong);
void Em38_arm_set(ENEMY_WORK *, PARTS_W *, PARTS_W *);
void Em38_arm_dir(ENEMY_WORK *, PARTS_W *, PARTS_W *);
void Em38_Init(ENEMY_WORK *, ulong, ulong);
void Em38_Move(ENEMY_WORK *, ulong, ulong);
void Em38_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em38_Die(ENEMY_WORK *, ulong, ulong);
void Em38_Scenario(ENEMY_WORK *, ulong, ulong);
void Em38_Dead(void);
void Em38_move(ENEMY_WORK *, ulong, ulong);
void Em38_br00(ENEMY_WORK *);
void Em38_br01(ENEMY_WORK *);
void Em38_br03(ENEMY_WORK *);
void Em38_br04(void);
void Em38_br05(void);
void Em38_br06(void);
void Em38_br07(void);
void Em38_br08(void);
void Em38_br09(void);
void Em38_br0a(ENEMY_WORK *);
void Em38_br0b(void);
void Em38_br0c(ENEMY_WORK *);
void Em38_br0d(ENEMY_WORK *);
void Em38_br0e(void);
void Em38_mv00(ENEMY_WORK *, ulong, ulong);
void Em38_mv01(ENEMY_WORK *, ulong, ulong);
void Em38_mv03(ENEMY_WORK *, ulong, ulong);
void Em38_mv04(ENEMY_WORK *, ulong, ulong);
void Em38_mv05(ENEMY_WORK *, ulong, ulong);
void Em38_mv06(ENEMY_WORK *, ulong, ulong);
void Em38_mv07(ENEMY_WORK *, ulong, ulong);
void Em38_mv08(ENEMY_WORK *, ulong, ulong);
void Em38_mv09(ENEMY_WORK *, ulong, ulong);
void Em38_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em38_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em38_mv0c(ENEMY_WORK *, ulong, ulong);
void Em38_mv0d(ENEMY_WORK *, ulong, ulong);
void Em38_mv0e(ENEMY_WORK *, ulong, ulong);
void Em38_dm00(ENEMY_WORK *, ulong, ulong);
void Em38_dm17(ENEMY_WORK *, ulong, ulong);
void Em38_dm1f(ENEMY_WORK *, ulong, ulong);
void Em38_sce00(ENEMY_WORK *, ulong, ulong);
void Em38_sce01();
void Em38_sce02(ENEMY_WORK *, ulong, ulong);
void Em38_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em38_sce04(ENEMY_WORK *, ulong, ulong);
void Em38_sce05(ENEMY_WORK *, ulong, ulong);
void Em38_pldm00(ENEMY_WORK *, ulong, ulong);
void Em38_pldm01(ENEMY_WORK *, ulong, ulong);
void Em38_pldm02(ENEMY_WORK *, ulong, ulong);
void Em38_pldm04(ENEMY_WORK *, ulong, ulong);
void Em38_pldie00(ENEMY_WORK *, ulong, ulong);
void Em38_pldie01(ENEMY_WORK *, ulong, ulong);
void Pldamege_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em138(ENEMY_WORK *pEm);

uchar Em38_kage[0x2C];
uchar Em38_atd[0x140];
uchar Em38_esp_mtx[0x24];
/* An area of the room: a point to walk to, the quad around it (read by Hit_ck_point4 from Pos_z, as a VCUT
   whose first word is Pos_z) and the direction to face. */
typedef struct EM38_AREA {
  long Pos_x;       /* 0x00 */
  long Pos_y;       /* 0x04 */
  long Pos_z;       /* 0x08 */
  short Xz[4][2];   /* 0x0C */
  short Dir;        /* 0x1C */
} EM38_AREA;

static EM38_AREA Em38_area_tbl[16];
static VECTOR Em38_crawl_goal;
static VECTOR Em38_crawl_goal_east;
static EM38_AREA Em38_cannon_area;
static void (*Em38_routine_0[9])();
extern void *Em38_dm[32];
extern uchar Em38_grow_parts[0x10];
extern uchar Em38_pulse_tbl[0x40];
extern short Em38_dodge_mv05_0[4];
extern short Em38_dodge_mv05_1[4];
extern short Em38_dodge_mv05_2[4];
extern short Em38_dodge_mv05_3[4];
extern short Em38_dodge_mv09_0[4];
extern short Em38_dodge_mv09_1[4];
extern short Em38_dodge_mv06_0[4];
extern short Em38_dodge_mv06_1[4];
extern short Em38_dodge_mv0e_0[4];
extern short Em38_dodge_mv0e_1[4];
extern short lbl_805D9280;
extern uchar Em38_pulse_no[0x6];

static EM38_AREA Em38_area_tbl[16] = {
    {-14200, 0, -23300, {{-17800, -25100}, {-17800, -21700}, {-10400, -21700}, {-10400, -25100}}, 0xC00},
    {-7200, 0, -19100, {{-8800, -20400}, {-8800, -17900}, {-5800, -18000}, {-5800, -20400}}, 0x800},
    {-11900, 0, -13300, {{-15500, -13500}, {-13900, -10400}, {-8300, -13200}, {-9900, -16100}}, 1296},
    {-21800, 0, -19000, {{-23800, -20400}, {-23800, -17400}, {-19900, -17400}, {-19900, -20500}}, 0x0},
    {-14200, 0, -23300, {{-17800, -25100}, {-17800, -21700}, {-10400, -21700}, {-10400, -25100}}, 0xC00},
    {-21800, 0, -19000, {{-23800, -20400}, {-23800, -17400}, {-19900, -17400}, {-19900, -20500}}, 0x0},
    {-7500, 0, -14000, {{-8900, -19100}, {-8900, -9300}, {-6800, -9300}, {-6800, -19100}}, 0x800},
    {-20100, 0, -11000, {{-21300, -13700}, {-21300, -9000}, {-18500, -9100}, {-18500, -13700}}, 0x0},
    {-14100, 0, -20100, {{-18100, -21500}, {-18100, -19000}, {-10800, -19000}, {-10800, -21500}}, 0x400},
    {-13800, 0, -16000, {{-16100, -16600}, {-16200, -13400}, {-10100, -16500}, {-10900, -19000}}, 3344},
    {-10500, 0, -19000, {{-11700, -20300}, {-11700, -17800}, {-9200, -17800}, {-9200, -20300}}, 0x0},
    {-18300, 0, -20200, {{-19800, -21300}, {-19800, -18700}, {-17200, -18700}, {-17200, -21100}}, 0x800},
    {-14100, 0, -20100, {{-18100, -21500}, {-18100, -19000}, {-10800, -19000}, {-10800, -21500}}, 0x400},
    {-18300, 0, -20200, {{-19800, -21300}, {-19800, -18700}, {-17200, -18700}, {-17200, -21100}}, 0x800},
    {-10700, 0, -15100, {{-11800, -20000}, {-11800, -8100}, {-9100, -8100}, {-8900, -20000}}, 0x0},
    {-16100, 0, -9500, {{-18100, -12500}, {-18000, -7500}, {-14300, -7500}, {-14300, -12500}}, 0x800},
};
static VECTOR Em38_crawl_goal = {-19700, 0, -9500, 0};
static VECTOR Em38_crawl_goal_east = {-15400, 0, -23700, 0};
static EM38_AREA Em38_cannon_area = {0, 0, 0, {{-29000, -11000}, {-25300, -3200}, {2400, -15300}, {-4300, -18900}}, 0xC00};
static void (*Em38_routine_0[9])() = {Em38_Init, Em38_Move, Em38_Damage, Em38_Die, Em38_Scenario, 0, 0, Em38_Dead, 0};
void (*Em38_move_type[4])() = {Em38_move, Em38_move, Em38_move, Em38_move};
void (*Em38_br[16])() = {Em38_br00, Em38_br01, Em38_br01, Em38_br03, Em38_br04, Em38_br05, Em38_br06, Em38_br07, Em38_br08, Em38_br09, Em38_br0a, Em38_br0b, Em38_br0c, Em38_br0d, Em38_br0e, Em38_br00};
void (*Em38_mv[16])() = {Em38_mv00, Em38_mv01, Em38_mv01, Em38_mv03, Em38_mv04, Em38_mv05, Em38_mv06, Em38_mv07, Em38_mv08, Em38_mv09, Em38_mv0a, Em38_mv0b, Em38_mv0c, Em38_mv0d, Em38_mv0e, Em38_mv00};
void *Em38_dm[32] = {Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm17, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm00, Em38_dm1f};
void (*Em38_sce[6])() = {Em38_sce00, Em38_sce01, Em38_sce02, Em38_sce03, Em38_sce04, Em38_sce05};
uchar Em38_grow_parts[0x10] = {0x0E, 0x09, 0x00, 0x01, 0x0C, 0x09, 0x0A, 0x0B, 0x0D, 0x0E, 0x0F, 0x10, 0x14, 0x15, 0x04, 0x02};
uchar Em38_pulse_tbl[0x40] = {0x02, 0x04, 0x05, 0x06, 0x05, 0x08, 0x08, 0x09, 0x09, 0x0A, 0x0A, 0x0B, 0x0B, 0x0B, 0x0C, 0x0C, 0x0D, 0x0A, 0x05, 0x04, 0x02, 0x01, 0x00, 0xFE, 0xFE, 0xFC, 0xFB, 0xFB, 0xFB, 0xFB, 0xFD, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
short Em38_dodge_mv05_0[4] = {-800, -3700, 3400, 1800};
short Em38_dodge_mv05_1[4] = {3000, -2000, 3500, 2500};
short Em38_dodge_mv05_2[4] = {4500, 0, 2500, 2000};
short Em38_dodge_mv05_3[4] = {4000, 2000, 1500, 1500};
short Em38_dodge_mv09_0[4] = {4700, -800, 2500, 800};
short Em38_dodge_mv09_1[4] = {4700, 800, 2500, 800};
short Em38_dodge_mv06_0[4] = {-1700, -1000, 1500, 1000};
short Em38_dodge_mv06_1[4] = {-1700, 1000, 1500, 1000};
short Em38_dodge_mv0e_0[4] = {4500, 0, 1000, 3000};
short Em38_dodge_mv0e_1[4] = {2500, 0, 1000, 3000};
void (*Pldie_Em38_tbl[2])() = {Em38_pldie00, Em38_pldie01};
uchar Em38_pulse_no[0x6];
short lbl_805D9280;

void Em138(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short N;
  PARTS_W *pB;
  ENEMY_WORK *pPl = PL;
  short H;
  long *pPos;
  short Add;
  ulong i;
  ulong Cnt;

  EM38_FP(pEm)->Flg &= ~EM38_FLG_SEE_PL;
  if (pPl->pSin_parts_ptr == 0 ||
      Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[2].Workm.t, (VECTOR *)pPl->pSin_parts_ptr[1].Workm.t, 0x40, 1) == 0) {
    EM38_FP(pEm)->Flg |= EM38_FLG_SEE_PL;
    EM38_FP(pEm)->Unseen_cnt = 0;
  } else {
    EM38_FP(pEm)->Unseen_cnt++;
  }
  pPos = &pPl->Pos_x;
  if (EM38_FP(pEm)->Flg & EM38_FLG_AREA_WALK) {
    pPos = &Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_x;
  }
  if (pEm->Type & EM38_TYPE_CRAWL) {
    pPos = &Em38_crawl_goal.vx;
    if (pEm->Pos_x > -12000 && Flg_ck(G.Room_flg, 0x1D) == 0) {
      pPos = &Em38_crawl_goal_east.vx;
    }
  }
  Root_ck(pEm, (VECTOR *)pPos, 0, 0);
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  EM38_FP(pEm)->Turn_y = pEm->Cdir_y;
  (*Em38_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  EM38_FP(pEm)->Flg &= ~0x80;
  if (G.Cccut && Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut) == 0) {
    EM38_FP(pEm)->Flg |= 0x80;
  }
  Flg_off(G.Room_flg, 0x1B);
  if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_cannon_area.Pos_z) &&
      (pEm->Life < 203 || pEm->Type & EM38_TYPE_CRAWL)) {
    Flg_on(G.Room_flg, 0x1B);
  }
  if (EM38_FP(pEm)->Atk_timer) {
    EM38_FP(pEm)->Atk_timer--;
  }
  if (EM38_FP(pEm)->Turn_timer) {
    EM38_FP(pEm)->Turn_timer--;
  }
  if (EM38_FP(pEm)->Back_atk_timer) {
    EM38_FP(pEm)->Back_atk_timer--;
  }
  if (EM38_FP(pEm)->Far_atk_timer) {
    EM38_FP(pEm)->Far_atk_timer--;
  }
  if (EM38_FP(pEm)->Area_timer) {
    EM38_FP(pEm)->Area_timer--;
  }
  Em_seq_sound(pEm);
  Em38_tentacle_move(pEm);
  Em38_worm_move(pEm);
  Em38_bleed(pEm);
  Em38_puff_set(pEm);
  Em38_pod_move(pEm);
  if (pEm->Be_flg & BE_COAT) {
    if (pEm->Coat_z) {
      pEm->Coat_z -= 16;
      if (pEm->Coat_z < 0) {
        pEm->Coat_z = 0;
      }
    }
    if (pEm->Coat_x) {
      pEm->Coat_x -= 16;
      if (pEm->Coat_x < 0) {
        pEm->Coat_x = 0;
      }
    }
    if (pEm->Coat_x == 0 && pEm->Coat_z == 0) {
      pEm->Be_flg &= ~BE_COAT;
      pP = pEm->pSin_parts_ptr;
      pP->Be_flg2 &= ~BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 12;
      pP->Be_flg2 &= ~BE2_COAT_LIT;
      pP = pEm->pSin_parts_ptr + 2;
      pP->Be_flg2 &= ~BE2_COAT_LIT;
    }
  }
  if (!(EM38_FP(pEm)->Flg & EM38_FLG_INTRO) && !(pEm->Type & EM38_TYPE_LIMP)) {
    Em38_arm_move(pEm);
    pP = pEm->pSin_parts_ptr + 16;
    pB = pEm->pSin_parts_ptr + 17;
    Em38_arm_bend(pEm, pP, pB, 0x200);
    pP = pEm->pSin_parts_ptr + 17;
    pB = pEm->pSin_parts_ptr + 18;
    Em38_arm_bend(pEm, pP, pB, 0x2D4);
    pP = pEm->pSin_parts_ptr + 18;
    pB = pEm->pSin_parts_ptr + 19;
    Em38_arm_bend(pEm, pP, pB, 0x2D4);
  }
  if (!(pEm->Type & EM38_TYPE_LIMP)) {
    Em38_head_move(pEm);
  }
  if (!(EM38_FP(pEm)->Flg & EM38_FLG_INTRO)) {
    N = 0;
    Add = 0;
    if (*(ushort *)&pEm->Routine_0 == Swap16(5 << 8 | RT_MOVE) ||
        *(ushort *)&pEm->Routine_0 == Swap16(9 << 8 | RT_MOVE)) {
      Add = 1;
    }
    pP = pEm->pSin_parts_ptr + 6;
    H = Sca_get_ground((VECTOR *)pP->Workm.t, 500, 0x2000, 0);
    if (H < pEm->Pos_y) {
      N++;
      N += Add;
    }
    H = Sca_get_ground((VECTOR *)pP[1].Workm.t, 500, 0x2000, 0);
    if (H < pEm->Pos_y) {
      N++;
      N += Add;
    }
    H = Sca_get_ground((VECTOR *)pP[2].Workm.t, 500, 0x2000, 0);
    if (H < pEm->Pos_y) {
      N++;
      N += Add;
    }
    if (pEm->Pos_y) {
      N = 0;
    }
    pP->Size_y += 0x80;
    pP->Size_y -= N * 128;
    if (pP->Size_y > 0x1000) {
      pP->Size_y = 0x1000;
    }
    if (pP->Size_y < 0x200) {
      pP->Size_y = 0x200;
    }
    *(short *)((uchar *)&pP[1] + 0x9E) = N = pP->Size_y;
    pP[1].Pos_y = N * 0x465 / 4096;
    *(short *)((uchar *)&pP[2] + 0x9E) = N;
    pP[2].Pos_y = N * 0x464 / 4096;
  }
  Cnt = 8;
  i = 0;
  do {
    MulKage((KAGE_WORK *)(((ulong *)Em38_kage)[i]), pEm->Ground, 0, pEm->Be_flg & (BE_NO_DRAW | BE_NO_SHADOW));
    i++;
  } while (--Cnt);
}

void Em38_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Oba_add();
  PARTS_W *pP;
  PARTS_W *pOya;
  ENEMY_WORK *pE;
  uchar c;
  ENEMY_WORK **ppEm;
  GAME_WORK *pG;

  pP = pEm->pSin_parts_ptr;
  pG = &G;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  pEm->Damage_cnt = 0;
  EM38_FP(pEm)->Atk_timer = 0;
  EM38_FP(pEm)->Turn_timer = 0;
  EM38_FP(pEm)->Back_atk_timer = 0;
  EM38_FP(pEm)->Far_atk_timer = 0;
  EM38_FP(pEm)->Flg = 0;
  EM38_FP(pEm)->Area_no = 0;
  EM38_FP(pEm)->Area_timer = 90;
  EM38_FP(pEm)->Unseen_cnt = 0;
  pEm->Spd_x = 0;
  pEm->Spd_z = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x6A406A4, 0, pEm->pSin_parts_ptr[1].Workm.t);
  ((uchar *)pEm->pKage_work)[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[0]), 0, 0x4B004B0, 0, pEm->pSin_parts_ptr[2].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[0])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[1]), 0, 0x4B004B0, 0, pEm->pSin_parts_ptr[16].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[1])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[2]), 0, 0x4B004B0, 0, pEm->pSin_parts_ptr[13].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[2])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[3]), 0, 0x3840384, 0, pEm->pSin_parts_ptr[9].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[3])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[4]), 0, 0x3840384, 0, pEm->pSin_parts_ptr[4].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[4])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[5]), 0, 0x3E803E8, 0, pEm->pSin_parts_ptr[17].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[5])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[6]), 0, 0x2BC02BC, 0, pEm->pSin_parts_ptr[18].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[6])[0xE] |= 0x40;
  Kage_work_set((ulong **)(&((ulong *)Em38_kage)[7]), 0, 0x3200320, 0, pEm->pSin_parts_ptr[14].Workm.t);
  ((uchar *)((ulong *)Em38_kage)[7])[0xE] |= 0x40;
  pEm->Be_flg |= BE_NO_PUSH;
  pEm->At_pEm = pEm;
  pEm->At_w = 1800;
  pEm->At_d = 1800;
  pEm->At_h = 2500;
  pEm->Ofs_x = 0;
  pEm->Ofs_z = 0;
  pEm->Ofs_y = 0;
  pEm->At_flg = 0;
  pEm->At_type = 2;
  c = Oba_add(&pEm->At_no, 0);
  EM38_ATD(3)->pEm = pEm;
  EM38_ATD(3)->At_w = 900;
  EM38_ATD(3)->At_d = 900;
  EM38_ATD(3)->At_h = 200;
  EM38_ATD(3)->Ofs_x = 0;
  EM38_ATD(3)->Ofs_z = 0;
  EM38_ATD(3)->Ofs_y = 0;
  EM38_ATD(3)->At_flg = ATF_NO_SCA;
  EM38_ATD(3)->At_type = 2;
  Oba_add(EM38_ATD(3), c);
  pP = &pEm->pSin_parts_ptr[4];
  EM38_ATD(3)->pSuper = &pP->Workm;
  EM38_ATD(4)->pEm = pEm;
  EM38_ATD(4)->At_w = 900;
  EM38_ATD(4)->At_d = 900;
  EM38_ATD(4)->At_h = 800;
  EM38_ATD(4)->Ofs_x = 0;
  EM38_ATD(4)->Ofs_z = 0;
  EM38_ATD(4)->Ofs_y = 0;
  EM38_ATD(4)->At_flg = ATF_NO_SCA;
  EM38_ATD(4)->At_type = 2;
  Oba_add(EM38_ATD(4), c);
  pP = &pEm->pSin_parts_ptr[2];
  EM38_ATD(4)->pSuper = &pP->Workm;
  pEm->pHit_m = &pEm->pSin_parts_ptr[1].Workm;
  pEm->Hit_bot = 1800;
  pEm->Hit_top = -800;
  pEm->Hit_rate0 = 100;
  pEm->Hit_rate1 = 230;
  pEm->Hit_r = 1600;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = &pEm->pSin_parts_ptr[1];
  pEm->Neck_no = 1;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 48;
  NECK_FP(pP)->Add_dir_z = 48;
  NECK_FP(pP)->L_rot_y = 412;
  NECK_FP(pP)->L_rot_z = 312;
  pEm->Max_life = pEm->Life = 800;
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = 600;
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 100;
    pEm->Life += 100;
  }
  SET_MOTION(pEm, 0, 0, 0, 0);
  pP = &pEm->pSin_parts_ptr[22];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Pos_x = -240;
  pP->Pos_y = -415;
  pP->Pos_z = -930;
  pP->Cdir_x = -682;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  SA_RATE(pP, 0) = 0;
  SA_RATE(pP, 1) = 0;
  SA_RATE(pP, 2) = 0;
  SA_RATE(pP, 3) = 0;
  SA_RATE(pP, 4) = 0;
  SA_RATE(pP, 5) = 0;
  SA_RATE(pP, 6) = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP->Be_flg |= PBE_SCALE;
  pP->Size_x = 0x1000;
  pP->Size_y = 0;
  pP->Size_z = 0x1000;
  pP = &pEm->pSin_parts_ptr[23];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Pos_x = -3;
  pP->Pos_y = -1644;
  pP->Pos_z = -543;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[24];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Pos_x = 194;
  pP->Pos_y = -982;
  pP->Pos_z = -1029;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[25];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Pos_x = -853;
  pP->Pos_y = -897;
  pP->Pos_z = -847;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[26];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Pos_x = -861;
  pP->Pos_y = -1312;
  pP->Pos_z = -55;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[27];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Be_flg2 |= BE2_SEMI_TRANS;
  pP->Pos_x = 0;
  pP->Pos_y = 0;
  pP->Pos_z = 0;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  Md_abr_set((struct MD_OBJ *)pP->pTmd, 1);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[28];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Be_flg2 |= BE2_SEMI_TRANS;
  pP->Pos_x = 0;
  pP->Pos_y = 0;
  pP->Pos_z = 0;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  Md_abr_set((struct MD_OBJ *)pP->pTmd, 1);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[29];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Be_flg2 |= BE2_SEMI_TRANS;
  pP->Pos_x = 0;
  pP->Pos_y = 0;
  pP->Pos_z = 0;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  Md_abr_set((struct MD_OBJ *)pP->pTmd, 1);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pP = &pEm->pSin_parts_ptr[30];
  pOya = &pEm->pSin_parts_ptr[1];
  pP->pSuper = &pOya->Workm;
  pP->pOya_parts = (ulong *)pOya;
  pP->Be_flg2 |= BE2_SEMI_TRANS;
  pP->Pos_x = 0;
  pP->Pos_y = 0;
  pP->Pos_z = 0;
  RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
  Md_abr_set((struct MD_OBJ *)pP->pTmd, 1);
  EM38_POD_FP(pP)->Step = 0;
  pP->Be_flg &= ~PBE_ACTIVE;
  pEm->Be_flg |= BE_PARTS_SCALE;
  G.pPldamage_Em[pEm->Id - 0x10] = Pldamege_Em138;
  G.pPldie_Em[pEm->Id - 0x10] = Pldie_Em138;
  EM38_FP(pEm)->pEm39_0 = 0;
  ppEm = &pG->pEnemy[2];
  pEm->Timer0 = 0;
  do {
    pE = *ppEm;
    if (pEm->Timer0 == 1 && pE->Id == EM_TUISEKI3_SYO) {
      EM38_FP(pEm)->pEm39_1 = pE;
      pEm->Timer0 = 2;
    }
    if (pEm->Timer0 == 0 && pE->Id == EM_TUISEKI3_SYO) {
      EM38_FP(pEm)->pEm39_0 = pE;
      pEm->Timer0 = 1;
    }
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  pEm->Timer0 = 0;
  SET_ROUTINE(pEm, RT_SCE, 0, 0, 0);
  EM38_FP(pEm)->Flg |= EM38_FLG_INTRO;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  pEm->Be_flg |= BE_NO_SHADOW;
  EM38_FP(pEm)->pEm39_0->Be_flg |= BE_NO_DRAW;
  EM38_FP(pEm)->pEm39_1->Be_flg |= BE_NO_DRAW;
  c = 22;
  pP = pEm->pSin_parts_ptr;
  do {
    pP->Be_flg |= PBE_SCALE;
    pP->Size_x = 0x999;
    pP->Size_y = 0x999;
    pP->Size_z = 0x999;
    Em38_part_scale(pEm, pP, 0x999);
    pP++;
  } while (--c != 0);
  pP = &pEm->pSin_parts_ptr[4];
  pP->Size_x = 0x999;
  pP->Size_y = 0x400;
  pP->Size_z = 0x999;
  pP = &pEm->pSin_parts_ptr[5];
  pP->Size_x = 0x999;
  pP->Size_y = 0x400;
  pP->Size_z = 0x999;
  Em38_part_scale(pEm, pP, 0x400);
  pP = &pEm->pSin_parts_ptr[6];
  pP->Size_x = 0x999;
  pP->Size_y = 0x400;
  pP->Size_z = 0x999;
  Em38_part_scale(pEm, pP, 0x400);
  pP = &pEm->pSin_parts_ptr[7];
  pP->Size_x = 0x999;
  pP->Size_y = 0x400;
  pP->Size_z = 0x999;
  Em38_part_scale(pEm, pP, 0x400);
  pP = &pEm->pSin_parts_ptr[8];
  pP->Size_x = 0x999;
  pP->Size_y = 0x400;
  pP->Size_z = 0x999;
  Em38_part_scale(pEm, pP, 0x400);
  pP = &pEm->pSin_parts_ptr[16];
  pP->Size_x = 0x0;
  pP->Size_y = 0x0;
  pP->Size_z = 0x0;
  pP = &pEm->pSin_parts_ptr[17];
  pP->Size_x = 0x0;
  pP->Size_y = 0x0;
  pP->Size_z = 0x0;
  Em38_part_scale(pEm, pP, 0x0);
  pP = &pEm->pSin_parts_ptr[18];
  pP->Size_x = 0x0;
  pP->Size_y = 0x0;
  pP->Size_z = 0x0;
  Em38_part_scale(pEm, pP, 0x0);
  pP = &pEm->pSin_parts_ptr[19];
  pP->Size_x = 0x0;
  pP->Size_y = 0x0;
  pP->Size_z = 0x0;
  Em38_part_scale(pEm, pP, 0x0);
  pEm->Parts0_pos_y = 0x999;
  SET_MOTION(pEm, 0x18, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x80);
  pP = pEm->pSin_parts_ptr;
  SA_RATE(pP, 0) = 0x1000;
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP = &pEm->pSin_parts_ptr[12];
  SA_RATE(pP, 0) = 0x1000;
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP, 0) = 0x1000;
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  pP = &pEm->pSin_parts_ptr[20];
  SA_RATE(pP, 0) = 0;
  SA_RATE(pP, 1) = 0;
  Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
}

void Em38_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_move_type[pEm->Type & EM38_TYPE_KIND_MASK])(pEm, Kan, Seq);
}

void Em38_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_br[pEm->Routine_1])(pEm);
  (*Em38_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em38_br00(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong L;
  short Dir0;
  short Dir1;
  short Dir2;

  pPl = PL;
  if (pEm->Routine_2 == 0) {
    pEm->Be_flg &= ~BE_NO_SCA;
    EM38_FP(pEm)->Flg &= ~0xC;
    pEm->At_w = 1800;
    pEm->At_d = 1800;
    pEm->Be_flg &= ~BE_NO_SHADOW;
    pEm->Hit_bot = 1800;
  }
  L = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  if (L < 5000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
}

void Em38_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
  case 1:
    Joint_move(pEm, Kan, Seq, 0x80);
  }
}

void Em38_br01(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong L;
  short Dir1;
  short Dir0;
  short Dir2;
  short Dir3;
  short Dir4;
  short Dir5;

  pPl = PL;
  if (pEm->Routine_2 == 0) {
    pEm->Be_flg &= ~BE_NO_SCA;
    EM38_FP(pEm)->Flg &= ~0xC;
    pEm->At_w = 1800;
    pEm->At_d = 1800;
    pEm->Be_flg &= ~BE_NO_SHADOW;
    pEm->Hit_bot = 1800;
  }
  L = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 640);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir3 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, (short)(pEm->Cdir_y + ANG_135), ANG_45);
  Dir4 = Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pPl->Pos_x, (short)(pEm->Cdir_y - ANG_135), ANG_45);
  Dir5 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_90);
  if (L < 2500 && Dir1 == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
  }
  if (Dir3 == 0 && EM38_FP(pEm)->Turn_timer == 0 && EM38_FP(pEm)->Unseen_cnt == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    pEm->Timer3 = 1;
  }
  if (Dir4 == 0 && EM38_FP(pEm)->Turn_timer == 0 && EM38_FP(pEm)->Unseen_cnt == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
    pEm->Timer3 = 0;
  }
  if (L < 4000 && Dir1 == 0 && EM38_FP(pEm)->Atk_timer == 0 && pEm->Move_cnt > 20) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    if ((Rnd() & 3) == 0 || (pPl->Life < 20 && (Rnd() & 3) != 0)) {
      SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
    }
  }
  if (L < 3000 && Dir5 == 0 && EM38_FP(pEm)->Atk_timer == 0 && pEm->Move_cnt > 20) {
    SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
  }
  if (L > 6000 && Dir0 == 0 && EM38_FP(pEm)->Far_atk_timer == 0 && EM38_FP(pEm)->Unseen_cnt == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
  }
  if (L < 5000 && Dir2 != 0 && EM38_FP(pEm)->Back_atk_timer == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
  if (EM38_FP(pEm)->Unseen_cnt > 60 && EM38_FP(pEm)->Area_timer == 0 && L > 5000 &&
      Flg_ck(G.Room_flg, 0x1C) == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0xA, 0, 0);
  }
}

void Em38_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  long Add;
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0x7F, 0);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 7;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 7;
    Joint_move(pEm, Kan, Seq, 0x20);
  }
  Add = 2;
  if (pEm->Spd_x > 30) {
    Add += 4;
  }
  if (pEm->Spd_x > 20) {
    Add += 4;
  }
  if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 16) == 0) {
    Add = 16;
  }
  if (EM38_FP(pEm)->Flg & 0x80) {
    Add += 64;
    pEm->Spd_x += 30;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
  Add_speedXZ(pEm, 0);
}

void Em38_br03(ENEMY_WORK *pEm) {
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
  if (LL > 4000) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  if (LL < 3000 && Dir2 && EM38_FP(pEm)->Atk_timer == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
  }
}

void Em38_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  long Add;
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 2, 0, 0x7F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer0 = 90;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 7;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 7;
    Joint_move(pEm, Kan, Seq, 0x20);
    if (!pEm->Timer0--) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
    }
  }
  Add = 0;
  if (pEm->Spd_x < -10) {
    Add += 2;
  }
  if (pEm->Spd_x < -20) {
    Add += 2;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
  Add_speedXZ(pEm, 0);
}

void Em38_br04(void) {
}

void Em38_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, pEm->Timer3 + 0x1F0003);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg |= 8;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Cdir_y -= ANG_90;
      if (pEm->Timer3) {
        pEm->Cdir_y += ANG_180;
      }
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM38_FP(pEm)->Turn_timer = 60;
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 4);
      EM38_FP(pEm)->Flg &= ~0xC;
    }
  }
  Add_speedXZ(pEm, 0);
}

void Em38_br05(void) {
}

void Em38_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long Hit;
  long Dir;
  PARTS_W *pP;
  short Spd_x;
  short Spd_z;
  long Cdir_y;
  short Size[4];
  PL_HIT H;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 5, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer3 = 0;
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
    if (Rnd() & 1) {
      Snd_se_enem(10, pEm);
    } else {
      Snd_se_enem(9, pEm);
    }
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Atk_timer = 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (pEm->Move_cnt < 16) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
    }
    if ((Get_le16(pEm->pNow_seq) & 0x200) && pPl->Damage_cnt == 0) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      Hit = 0;
      pP = pEm->pSin_parts_ptr + 5;
      Size[0] = 0;
      Size[1] = 0;
      Size[2] = 0;
      Size[3] = 1300;
      Hit |= Em_at_point_ck(&pP[0].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)Size, pPl);
      if (Hit) {
        pEm->Timer3 = -0x80;
        Cdir_y = pEm->Cdir_y;
        pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
        pEm->Cdir_y -= ANG_90;
        Dir = pEm->Cdir_y;
        Hit = Cdir_ck(pEm, pPl);
        pEm->Cdir_y = Cdir_y;
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE_W(pPl, Hit << 8 | RT_EM_DAMAGE);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        Dir -= ANG_180;
        if (Hit) {
          Dir += ANG_180;
        }
        Goto01(pPl, (short)Dir, ANG_45);
        Snd_se_stad(0x1020D, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Hit = Pl_life_down(30, 1);
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
      }
    }
  }
  Add_speedXZ(pEm, 0);
  if (pEm->Move_cnt > 29 && pEm->Move_cnt < 35) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv05_0;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x67;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
  if (pEm->Move_cnt > 33 && pEm->Move_cnt < 36) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv05_1;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x67;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
  if (pEm->Move_cnt > 35 && pEm->Move_cnt < 37) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv05_2;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x67;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
  if (pEm->Move_cnt > 35 && pEm->Move_cnt < 39) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv05_3;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x41;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
}

void Em38_br06(void) {
}

void Em38_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK *pPl;
  long Hit;
  long Dir;
  short Spd_x;
  short Spd_z;
  long Cdir_y;
  SVECTOR V;
  PL_HIT H;

  pP = pP = pP = pP = pP = pP = pP = pP;
  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 6, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg |= 0xC;
    pEm->At_w = 1000;
    pEm->At_d = 1000;
    pEm->Timer3 = 0;
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
    Snd_se_enem(8, pEm);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Back_atk_timer = 30;
      if (pPl->Life < 20) {
        EM38_FP(pEm)->Back_atk_timer = 5;
      }
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      EM38_FP(pEm)->Flg &= ~0xC;
      pEm->At_w = 1800;
      pEm->At_d = 1800;
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if ((Get_le16(pEm->pNow_seq) & 0x200) && pPl->Damage_cnt == 0) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, -16);
      Hit = 0;
      pP = pEm->pSin_parts_ptr;
      V.vx = -1800;
      V.vy = 0;
      V.vz = 0;
      V.pad = 1300;
      Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&V, pPl);
      V.vx = -2200;
      V.vy = 0;
      V.vz = 0;
      V.pad = 800;
      Hit |= Em_at_point_ck(&pP->Workm, (struct HIT_SV *)&V, pPl);
      if (Hit) {
        pEm->Timer3 = -0x58;
        Cdir_y = pEm->Cdir_y;
        pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
        pEm->Cdir_y -= ANG_180;
        Dir = pEm->Cdir_y;
        Hit = Cdir_ck(pEm, pPl);
        pEm->Cdir_y = Cdir_y;
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE_W(pPl, (Hit + 4) << 8 | RT_EM_DAMAGE);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Dir -= ANG_180;
        if (Hit) {
          Dir += ANG_180;
        }
        Goto01(pPl, (short)Dir, ANG_45);
        Snd_se_enem(2, pEm);
        Hit = Pl_life_down(101, 0);
        if (Hit == 2) {
          SET_ROUTINE(pPl, RT_EM_DIE, 1, 0, 0);
          G.System_flg |= SYS_EM_KILL;
        }
        Rumble_pulse(4, 0);
        Rumble_pulse(2, 8);
        Rumble_set(5, 250, 0);
        Rumble_ramp(30, 250, 40, 5);
        Rumble_pulse(2, 12);
        Rumble_pulse(3, 15);
        Rumble_pulse(2, 20);
        pP = pPl->pSin_parts_ptr;
        V.vx = 0;
        V.vy = -700;
        V.vz = 0;
        Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 3, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0xBD0, Rnd() << 4), &pP->Workm, 0, 0);
      }
    }
    if (pEm->Timer3 & 0x7F) {
      pEm->Timer3--;
      pP = &pEm->pSin_parts_ptr[20];
      V.vx = -872 - Rnd();
      V.vy = 128 - Rnd();
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &V, 0);
      V.vy = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x800, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[21];
      V.vx = -872 - Rnd();
      V.vy = 128 - Rnd();
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x1000, Rnd() << 4), &pP->Workm, &V, 0);
      V.vy = 128 - Rnd();
      Esp_call(ESP_BIT(0, 0, 0x16, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 3) + 0x800, Rnd() << 4), &pP->Workm, &V, 0);
    }
    pP = &pEm->pSin_parts_ptr[20];
    if (pEm->Move_cnt < 33) {
      if (pEm->Move_cnt == 20) {
        Snd_se_enem(11, pEm);
      }
      SA_RATE(pP, 0) += 0x48;
      if (pEm->Move_cnt & 1) {
        SA_RATE(pP, 0) += 0x36;
      } else {
        SA_RATE(pP, 0) -= 0x36;
      }
      if (SA_RATE(pP, 0) > 0x800) {
        SA_RATE(pP, 0) = 0x800;
      }
    }
    if (pEm->Move_cnt > 39 && pEm->Move_cnt < 45) {
      SA_RATE(pP, 0) += 0x140;
      if (SA_RATE(pP, 0) > 0x1000) {
        SA_RATE(pP, 0) = 0x1000;
      }
    }
    if (pEm->Move_cnt > 33 && pEm->Move_cnt < 48) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, -32);
    }
    if (pEm->Move_cnt < 40 && Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1436)) {
      EM38_FP(pEm)->pEm39_0->Spd_z = 30;
      EM38_FP(pEm)->pEm39_1->Spd_z = 30;
    }
    if (pEm->Move_cnt > 75) {
      SA_RATE(pP, 0) -= 0x100;
      if (SA_RATE(pP, 0) < 0) {
        SA_RATE(pP, 0) = 0;
      }
    }
    if (pEm->Move_cnt > 65) {
      pEm->At_w += 50;
      if (pEm->At_w > 1800) {
        pEm->At_w = 1800;
      }
      pEm->At_d = pEm->At_w;
    }
    Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
  }
  Add_speedXZ(pEm, 0);
  if (pEm->Move_cnt > 38 && pEm->Move_cnt < 48) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv06_0;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x42;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
    H.pSize = Em38_dodge_mv06_1;
    H.Flg = 0x41;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
}

void Em38_br07(void) {
}

void Em38_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  PARTS_W *pQ;
  ENEMY_WORK *pPl;
  short Spd_x;
  short Spd_z;
  SVECTOR V;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 7, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    Snd_se_enem(10, pEm);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (pEm->Move_cnt < 48) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Far_atk_timer = (Rnd() & 0xF) + 15;
      SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      if (EM38_FP(pEm)->High_atk_cnt) {
        EM38_FP(pEm)->High_atk_cnt--;
      }
    }
    if (pEm->Move_cnt == 48) {
      pP = pEm->pSin_parts_ptr + 1;
      pQ = pEm->pSin_parts_ptr + 2;
      V.vx = pQ->Pos_x + 900;
      V.vy = pQ->Pos_y - 400;
      V.vz = pQ->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xD, 0x40), ESP_MAG_DIR(0x1000, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0xA00, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xF, 0x40), ESP_MAG_DIR(0x1000, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xD, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xE00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xE00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x364 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + -0x100 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xE00, pEm->Cdir_y + -0x100 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xE00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x364 - (Rnd() << 1)), &pP->Workm, &V, 0);
      Snd_se_enem(6, pEm);
    }
  }
  Add_speedXZ(pEm, 0);
}

void Em38_br08(void) {
}

void Em38_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK *pPl;
  PARTS_W *pB;
  short Spd_x;
  short Spd_z;
  SVECTOR V;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 8, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer2 = 0;
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
    Snd_se_enem(10, pEm);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (pEm->Move_cnt < 16) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
    }
    if (pEm->Move_cnt > 19 && pEm->Move_cnt < 31) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 12);
    }
    if (pEm->Move_cnt == 49) {
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = 0;
      V.vy = pEm->Cdir_y;
      V.vz = 0;
      RotMatrix(&V, (MATRIX *)Em38_esp_mtx);
      ((MATRIX *)Em38_esp_mtx)->t[0] = pP->Workm.t[0];
      ((MATRIX *)Em38_esp_mtx)->t[1] = pP->Workm.t[1];
      ((MATRIX *)Em38_esp_mtx)->t[2] = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 4, 0x40), ESP_MAG_DIR(0x1800, pEm->Cdir_y), (MATRIX *)Em38_esp_mtx, 0, 0);
      Snd_se_enem(6, pEm);
    }
    if (pEm->Move_cnt == 50) {
      pB = pEm->pSin_parts_ptr + 1;
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = pP->Pos_x + 900;
      V.vy = pP->Pos_y - 400;
      V.vz = pP->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + ANG_45 - (Rnd() << 2)), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + ANG_45 - (Rnd() << 2)), &pB->Workm, &V, 0);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Far_atk_timer = 90;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (pEm->Move_cnt == 55 && (Rnd() & 1) == 0 && EM38_FP(pEm)->Unseen_cnt == 0) {
      pEm->Move_cnt = 20;
      pEm->Routine_2 = 2;
      pEm->Hokan_flg = 31;
    }
    break;
  case 2:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 20) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (pEm->Timer2 == 1 && pEm->Move_cnt == 30) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    pEm->Spd_x -= pEm->Spd_x >> 2;
    if (pEm->Move_cnt > 19 && pEm->Move_cnt < 45) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 12);
    }
    if (pEm->Move_cnt == 49) {
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = 0;
      V.vy = pEm->Cdir_y;
      V.vz = 0;
      RotMatrix(&V, (MATRIX *)Em38_esp_mtx);
      ((MATRIX *)Em38_esp_mtx)->t[0] = pP->Workm.t[0];
      ((MATRIX *)Em38_esp_mtx)->t[1] = pP->Workm.t[1];
      ((MATRIX *)Em38_esp_mtx)->t[2] = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 4, 0x40), ESP_MAG_DIR(0x1800, pEm->Cdir_y), (MATRIX *)Em38_esp_mtx, 0, 0);
      Snd_se_enem(6, pEm);
    }
    if (pEm->Move_cnt == 50) {
      pB = pEm->pSin_parts_ptr + 1;
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = pP->Pos_x + 900;
      V.vy = pP->Pos_y - 400;
      V.vz = pP->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0xC, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + ANG_45 - (Rnd() << 2)), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xC, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + ANG_45 - (Rnd() << 2)), &pB->Workm, &V, 0);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Far_atk_timer = 120;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (pEm->Timer2 == 0 && pEm->Move_cnt == 55 && (Rnd() & 7) == 0 && EM38_FP(pEm)->Unseen_cnt == 0) {
      pEm->Move_cnt = 30;
      pEm->Hokan_flg = 31;
      pEm->Timer2 = 1;
    }
  }
  Add_speedXZ(pEm, 0);
}

void Em38_br09(void) {
}

void Em38_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long Hit;
  PARTS_W *pP;
  short Spd_x;
  short Spd_z;
  short Size[4];
  PL_HIT H;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 9, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer3 = 0;
    Snd_se_enem(9, pEm);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (pEm->Move_cnt < 20) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 32);
    }
    if (pEm->Move_cnt > 40 && pEm->Move_cnt < 50) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 64);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Atk_timer = 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      if (pEm->Timer3 & 0x80) {
        EM38_FP(pEm)->Atk_timer = 80;
      }
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if ((Get_le16(pEm->pNow_seq) & 0x200) && pPl->Damage_cnt == 0) {
      Hit = 0;
      pP = pEm->pSin_parts_ptr + 5;
      Size[0] = 0;
      Size[1] = 0;
      Size[2] = 0;
      Size[3] = 800;
      Hit |= Em_at_point_ck(&pP[0].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)Size, pPl);
      Size[3] = 1000;
      pP = pEm->pSin_parts_ptr + 2;
      Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)Size, pPl);
      if (Hit) {
        pEm->Timer3 = -0x80;
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE(pPl, RT_EM_DAMAGE, 2, 0, 0);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Snd_se_stad(0x1020D, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Rumble_pulse(4, 0);
        Rumble_set(10, 250, 0);
        Hit = Pl_life_down(50, 0);
        if (Hit == 2) {
          SET_ROUTINE(pPl, RT_EM_DIE, 0, 0, 0);
          G.System_flg |= SYS_EM_KILL;
          Rumble_ramp(45, 250, 40, 10);
        }
      }
    }
  }
  Add_speedXZ(pEm, 0);
  if (pEm->Move_cnt > 47 && pEm->Move_cnt < 55) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv09_0;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x42;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
    H.pSize = Em38_dodge_mv09_1;
    H.Flg = 0x41;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
}

void Em38_br0a(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir2;
  short Dir0;

  pPl = PL;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  if (pEm->Routine_2 < 2) {
    if (LL < 4000 && !Dir1 && EM38_FP(pEm)->Atk_timer == 0) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
      if ((Rnd() & 3) == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      }
    }
    if (LL < 5000 && Dir2 && EM38_FP(pEm)->Back_atk_timer == 0) {
      SET_ROUTINE(pEm, RT_MOVE, 6, 0, 0);
    }
  }
}

void Em38_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  void Goto01();
  short H;
  SVECTOR In = {2200, 0, 0};
  SVECTOR Out;
  VECTOR Pos;
  MATRIX M;
  long i;
  long Add;
  long n;
  long Start;
  long L;
  long Dx;
  long Dz;
  long Min;
  long Best;
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0x7F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer0 = 0;
    EM38_FP(pEm)->Flg |= EM38_FLG_AREA_WALK;
    Start = 4;
    if (Flg_ck(G.Room_flg, 0x1D)) {
      Start = 0;
    }
    n = 4;
    i = Start;
    do {
      if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[i].Pos_z)) {
        i |= 0x80;
        break;
      }
      i++;
    } while (--n != 0);
    if (i & 0x80) {
      EM38_FP(pEm)->Area_no = i & 0x7F;
    } else {
      n = 4;
      i = Start;
      Min = 0x7FFFFFFF;
      do {
        Dx = (pEm->Pos_x - Em38_area_tbl[i].Pos_x) >> 1;
        Dz = (pEm->Pos_z - Em38_area_tbl[i].Pos_z) >> 1;
        L = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
        if (Min > L) {
          Best = i;
          Min = L;
        }
        i++;
      } while (--n != 0);
      EM38_FP(pEm)->Area_no = Best;
    }
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x += 5;
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 7;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 7;
    Joint_move(pEm, Kan, Seq, 0x20);
    Add = 8;
    if (pEm->Spd_x > 30) {
      Add += 8;
    }
    if (pEm->Spd_x > 20) {
      Add += 8;
    }
    if (EM38_FP(pEm)->Flg & 0x80) {
      Add += 64;
      pEm->Spd_x += 30;
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
    Add_speedXZ(pEm, 0);
    if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z)) {
      pEm->Routine_2 = 2;
    }
    if (pEm->Timer0) {
      pEm->Timer0--;
    }
    if (EM38_FP(pEm)->Unseen_cnt == 0 && (long)pEm->L_pl < 8000 && pEm->Timer0 == 0) {
      EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Timer0 = 30;
    }
    break;
  case 2:
    Spd_get(pEm, Kan, Seq, 0);
    Joint_move(pEm, Kan, Seq, 0x20);
    Add = 8;
    if (pEm->Spd_x > 30) {
      Add += 8;
    }
    if (pEm->Spd_x > 20) {
      Add += 8;
    }
    if (EM38_FP(pEm)->Flg & 0x80) {
      Add += 64;
    }
    Goto01(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, Add);
    Add_speedXZ(pEm, 0);
    if (pEm->Timer0) {
      pEm->Timer0--;
    }
    if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z) == 0 && pEm->Timer0 == 0) {
      pEm->Routine_2 = 1;
      pEm->Timer0 = 30;
      Start = 4;
      if (Flg_ck(G.Room_flg, 0x1D)) {
        Start = 0;
      }
      n = 4;
      i = Start;
      do {
        if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[i].Pos_z)) {
          i |= 0x80;
          break;
        }
        i++;
      } while (--n != 0);
      if (i & 0x80) {
        EM38_FP(pEm)->Area_no = i & 0x7F;
      } else {
        n = 4;
        i = Start;
        Min = 0x7FFFFFFF;
        do {
          Dx = (pEm->Pos_x - Em38_area_tbl[i].Pos_x) >> 1;
          Dz = (pEm->Pos_z - Em38_area_tbl[i].Pos_z) >> 1;
          L = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
          if (Min > L) {
            Best = i;
            Min = L;
          }
          i++;
        } while (--n != 0);
        EM38_FP(pEm)->Area_no = Best;
      }
      return;
    }
    RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
    ApplyMatrixSV(&M, &In, &Out);
    Pos.vx = pEm->Pos_x + Out.vx;
    Pos.vy = pEm->Pos_y;
    Pos.vz = pEm->Pos_z + Out.vz;
    H = Sca_get_ground(&Pos, 1, 0x200, 0);
    if (Goto01_ck(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, 64) == 0 &&
        (pEm->Sca_info & SCAF_HIT_WALL) &&
        Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z)) {
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 0xC, 0, 0x1F, 0);
      pEm->Be_flg |= BE_NO_SCA;
      pEm->nFloor = 2;
      EM38_FP(pEm)->Flg |= 0xC;
    }
    break;
  case 3:
    if (pEm->Move_cnt < 16) {
      Goto01(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, 16);
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
      pEm->Be_flg &= ~BE_NO_SCA;
      EM38_FP(pEm)->Area_timer = 90;
      EM38_FP(pEm)->Flg &= ~0xC;
      EM38_FP(pEm)->High_atk_cnt = (Rnd() & 3) + 1;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 46) {
      pEm->Pos_y = -3600;
      pEm->At_w = 2000;
      pEm->At_d = 2000;
      pEm->Ground = -3600;
      pEm->Hit_bot = 0;
      pEm->Be_flg |= BE_NO_SHADOW;
    }
    break;
  case 4:
    break;
  }
}

void Em38_br0b(void) {
}

void Em38_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  void Goto01();
  ENEMY_WORK *pPl = PL;
  SVECTOR In = {2400, 0, 0};
  SVECTOR Out;
  VECTOR Pos;
  MATRIX M;
  long i;
  long Add;
  long n;
  long Start;
  long L;
  long Dx;
  long Dz;
  long Min;
  long *pPos;
  long Best;
  short Spd_x;
  short Spd_z;
  short H;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0x7F, 0);
    pEm->Routine_2 = 1;
    pEm->Timer0 = 0;
    EM38_FP(pEm)->Flg |= EM38_FLG_AREA_WALK;
    Start = 4;
    if (Flg_ck(G.Room_flg, 0x1D)) {
      Start = 0;
    }
    n = 4;
    i = Start;
    do {
      if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[i + 8].Pos_z)) {
        i |= 0x80;
        break;
      }
      i++;
    } while (--n != 0);
    if (i & 0x80) {
      EM38_FP(pEm)->Area_no = (i & 0x7F) + 8;
    } else {
      n = 4;
      i = Start;
      Min = 0x7FFFFFFF;
      do {
        Dx = (pPl->Pos_x - Em38_area_tbl[i + 8].Pos_x) >> 1;
        Dz = (pPl->Pos_z - Em38_area_tbl[i + 8].Pos_z) >> 1;
        L = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
        if (Min > L) {
          Best = i + 8;
          Min = L;
        }
        i++;
      } while (--n != 0);
      EM38_FP(pEm)->Area_no = Best;
    }
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 7;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 7;
    if (pEm->Timer0) {
      pEm->Timer0--;
    }
    pEm->Spd_x += 20;
    Joint_move(pEm, Kan, Seq, 0x20);
    pPos = &Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_x;
    Add = 16;
    if (pEm->Spd_x > 30) {
      Add += 8;
    }
    if (pEm->Spd_x > 20) {
      Add += 8;
    }
    Goto00(pEm, pPos[0], pPos[2], Add);
    Add_speedXZ(pEm, 0);
    if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z) && pEm->Timer0 == 0) {
      pEm->Routine_2 = 2;
      pEm->Timer0 = 30;
    }
    break;
  case 2:
    Spd_get(pEm, Kan, Seq, 0);
    Joint_move(pEm, Kan, Seq, 0x20);
    if (pEm->Timer0) {
      pEm->Timer0--;
    }
    Add = 16;
    if (pEm->Spd_x > 30) {
      Add += 8;
    }
    if (pEm->Spd_x > 20) {
      Add += 16;
    }
    if (pEm->Spd_x > 10) {
      Add += 8;
    }
    Goto01(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, Add);
    Add_speedXZ(pEm, 0);
    if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z) == 0 && pEm->Timer0 == 0) {
      pEm->Routine_2 = 1;
      pEm->Timer0 = 30;
      Start = 4;
      if (Flg_ck(G.Room_flg, 0x1D)) {
        Start = 0;
      }
      n = 4;
      i = Start;
      do {
        if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[i + 8].Pos_z)) {
          i |= 0x80;
          break;
        }
        i++;
      } while (--n != 0);
      if (i & 0x80) {
        EM38_FP(pEm)->Area_no = (i & 0x7F) + 8;
      } else {
        n = 4;
        i = Start;
        Min = 0x7FFFFFFF;
        do {
          Dx = (pPl->Pos_x - Em38_area_tbl[i + 8].Pos_x) >> 1;
          Dz = (pPl->Pos_z - Em38_area_tbl[i + 8].Pos_z) >> 1;
          L = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
          if (Min > L) {
            Best = i + 8;
            Min = L;
          }
          i++;
        } while (--n != 0);
        EM38_FP(pEm)->Area_no = Best;
      }
      return;
    }
    RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
    ApplyMatrixSV(&M, &In, &Out);
    Pos.vx = pEm->Pos_x + Out.vx;
    Pos.vy = pEm->Pos_y;
    Pos.vz = pEm->Pos_z + Out.vz;
    H = Sca_get_ground(&Pos, 1, 0x200, 0);
    if (Goto01_ck(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, 128) == 0 &&
        (pEm->Sca_info & SCAF_HIT_WALL) &&
        Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)&Em38_area_tbl[EM38_FP(pEm)->Area_no].Pos_z)) {
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 0xD, 0, 0x1F, 0);
      pEm->Be_flg |= BE_NO_SCA;
      EM38_FP(pEm)->Flg |= 0xC;
      Snd_se_enem(9, pEm);
    }
    break;
  case 3:
    if (pEm->Move_cnt < 16) {
      Goto01(pEm, Em38_area_tbl[EM38_FP(pEm)->Area_no].Dir, 16);
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Be_flg &= ~BE_NO_SCA;
      EM38_FP(pEm)->Area_timer = 90;
      EM38_FP(pEm)->Flg &= ~0xC;
    }
    if (pEm->Move_cnt > 38 && pEm->Spd_x > 30) {
      Goto00(pEm, pEm->Pos_x, pEm->Pos_z, 16);
    }
    if (pEm->Move_cnt == 38) {
      pEm->Be_flg &= ~BE_NO_SCA;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 37) {
      pEm->Pos_y = 0;
      pEm->At_w = 1800;
      pEm->At_d = 1800;
      pEm->Ground = 0;
      pEm->nFloor = 0;
      pEm->Hit_bot = 1800;
      pEm->Be_flg &= ~BE_NO_SHADOW;
    }
    break;
  case 4:
    break;
  }
}

void Em38_br0c(ENEMY_WORK *pEm) {
  long *pPos;
  long Dx;
  long Dz;
  long Len;

  pPos = &Em38_crawl_goal.vx;
  pEm->Life = 10000;
  if (pEm->Routine_2 == 1) {
    Dx = (pPos[0] - pEm->Pos_x) >> 1;
    Dz = (pPos[2] - pEm->Pos_z) >> 1;
    Len = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
    if (Len <= 900) {
      Flg_on(G.Room_flg, 0x1F);
      pEm->Routine_2 = 2;
    }
  }
  if (pEm->Routine_2 == 4) {
    Dx = (pPos[0] - pEm->Pos_x) >> 1;
    Dz = (pPos[2] - pEm->Pos_z) >> 1;
    Len = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
    if (Len >= 2500) {
      Flg_off(G.Room_flg, 0x1F);
      pEm->Routine_2 = 0;
    }
  }
}

void Em38_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  void Goto01();
  PARTS_W *pP;
  long Add;
  PARTS_W *pB;
  short Spd_x;
  short Spd_z;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x19, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    Add = 4;
    if (pEm->Spd_x > 30) {
      Add += 4;
    }
    if (pEm->Spd_x > 20) {
      Add += 4;
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_MOTION(pEm, 0x19, 0, 0x1F, 0);
      if (Rnd() & 3) {
        SET_MOTION(pEm, 0xE, 0, 0x1F, 0);
      }
    }
    if ((pEm->Move_cnt & 0x1F) == 0) {
      pB = pEm->pSin_parts_ptr + 1;
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = pP->Pos_x + 200;
      V.vy = pP->Pos_y - 200;
      V.vz = pP->Pos_z;
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xD, 0x40), ESP_MAG_DIR(0x1000, pEm->Cdir_y + 0x300 - (Rnd() << 2) - (Rnd() << 1)), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0xC00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xE, 0x40), ESP_MAG_DIR(0xE00, pEm->Cdir_y + 0x300 - (Rnd() << 1)), &pB->Workm, &V, 0);
      if ((Rnd() & 3) == 1) {
        Snd_se_enem(6, pEm);
      }
    }
    break;
  case 2:
    Spd_get(pEm, Kan, Seq, 0);
    Add = 2;
    if (pEm->Spd_x > 30) {
      Add += 4;
    }
    if (pEm->Spd_x > 20) {
      Add += 4;
    }
    Goto01(pEm, 0xAA0, Add);
    pEm->Spd_x >>= 1;
    pEm->Spd_z >>= 1;
    if (Goto01_ck(pEm, 2720, 8) == 0) {
      pEm->Routine_2 = 3;
    }
    Joint_move(pEm, Kan, Seq, 0x80);
    break;
  case 3:
    SET_MOTION(pEm, 0x1D, 0, 0x1F, 0);
    pEm->Routine_2 = 4;
    pEm->Timer3 = 0;
    pEm->Timer2 = 0;
  case 4:
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Timer2) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Timer2 = 0;
    }
    if (Joint_move(pEm, Kan, Seq, 0x80) && (Rnd() & 3) == 1) {
      SET_MOTION(pEm, 0x1D, 0x2D, 0x1F, 0);
      pEm->Timer2 = 1;
    }
    if (Get_le16(pEm->pNow_seq) & 0xF000) {
      pEm->Timer3 = 15;
      if (Rnd() & 1) {
        V.vx = 928 - Rnd();
        V.vy = 0;
        V.vz = 128 - Rnd();
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 1, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
      }
    }
    if (pEm->Timer3) {
      pEm->Timer3--;
      if (pEm->Timer3 & 1) {
        V.vx = 928 - Rnd();
        V.vy = 0;
        V.vz = 128 - Rnd();
        pP = pEm->pSin_parts_ptr + 2;
        Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1800, pEm->Cdir_y), &pP->Workm, &V, 0);
        V.vx = 928 - Rnd();
        V.vz = 128 - Rnd();
        pP = pEm->pSin_parts_ptr + 3;
        Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1400, pEm->Cdir_y), &pP->Workm, &V, 0);
      }
    }
  }
  Add_speedXZ(pEm, 0);
}

void Em38_br0d(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  ulong LL;
  short Dir1;
  short Dir3;
  short Dir0;
  short Dir2;

  pPl = PL;
  if (pEm->Routine_2 == 0) {
    pEm->Be_flg &= ~BE_NO_SCA;
    pEm->At_w = 2000;
    pEm->At_d = 2000;
    pEm->Be_flg |= BE_NO_SHADOW;
    pEm->Hit_bot = 0;
  }
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Dir1 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_45);
  Dir2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, ANG_135);
  Dir3 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 128);
  if (LL < 9000 && !Dir1 && EM38_FP(pEm)->Far_atk_timer == 0 && pEm->Sca_info & SCAF_HIT_WALL) {
    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
  }
  if (LL < 15000 && !Dir3 && EM38_FP(pEm)->Far_atk_timer == 0 && pEm->Sca_info & SCAF_HIT_WALL) {
    SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
  }
  if (LL < 6000 && !Dir1 && EM38_FP(pEm)->Atk_timer == 0 && pEm->Sca_info & SCAF_HIT_WALL) {
    SET_ROUTINE(pEm, RT_MOVE, 0xE, 0, 0);
  }
  if (EM38_FP(pEm)->Area_timer == 0 && EM38_FP(pEm)->High_atk_cnt == 0) {
    SET_ROUTINE(pEm, RT_MOVE, 0xB, 0, 0);
  }
}

void Em38_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  ENEMY_WORK *pPl;
  long Add;
  short Spd_x;
  short Spd_z;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 0x7F, 0);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg |= EM38_FLG_AREA_WALK;
    pEm->Timer0 = 150;
    EM38_FP(pEm)->Flg |= 0xC;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x += 40;
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 7;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 7;
    Joint_move(pEm, Kan, Seq, 0x20);
    Add = 8;
    if (pEm->Spd_x > 30) {
      Add += 8;
    }
    if (pEm->Spd_x > 20) {
      Add += 8;
    }
    Goto00(pEm, pPl->Pos_x, pPl->Pos_z, Add);
    Add_speedXZ(pEm, 0);
    pEm->Timer0--;
  }
}

void Em38_br0e(void) {
}

void Em38_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long Hit;
  long Dir;
  PARTS_W *pP;
  short Spd_x;
  short Spd_z;
  long Cdir_y;
  short Size[4];
  PL_HIT H;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xF, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    Snd_se_enem(9, pEm);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Atk_timer = (Rnd() & 0xF) + 20;
      SET_ROUTINE(pEm, RT_MOVE, 0xD, 0, 0);
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      if (EM38_FP(pEm)->High_atk_cnt) {
        EM38_FP(pEm)->High_atk_cnt--;
      }
    }
    if (pEm->Move_cnt < 32) {
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 16);
    }
    if ((Get_le16(pEm->pNow_seq) & 0x200) && pPl->Damage_cnt == 0) {
      pEm->Timer3 = -0x80;
      Hit = 0;
      pP = pEm->pSin_parts_ptr + 5;
      Size[0] = 0;
      Size[1] = 0;
      Size[2] = 0;
      Size[3] = 1400;
      Hit |= Em_at_point_ck(&pP[1].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[2].Workm, (struct HIT_SV *)Size, pPl);
      Hit |= Em_at_point_ck(&pP[3].Workm, (struct HIT_SV *)Size, pPl);
      if (Hit) {
        Cdir_y = pEm->Cdir_y;
        pEm->Cdir_y = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
        pEm->Cdir_y -= ANG_90;
        Dir = pEm->Cdir_y;
        Hit = Cdir_ck(pEm, pPl);
        pEm->Cdir_y = Cdir_y;
        pPl->pEnemy_ptr = pEm;
        SET_ROUTINE_W(pPl, (Hit + 4) << 8 | RT_DAMAGE);
        pPl->Damage_cnt |= DAMAGE_LOCK;
        Dir -= ANG_180;
        if (Hit) {
          Dir += ANG_180;
        }
        Goto01(pPl, (short)Dir, ANG_45);
        Snd_se_stad(0x1020D, (struct SND_POS *)&pEm->Pos_x, 0, 0);
        Hit = Pl_life_down(30, 1);
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
      }
    }
  }
  Add_speedXZ(pEm, 0);
  if (pEm->Move_cnt > 22 && pEm->Move_cnt < 29) {
    H.pPos = &pEm->Pos_x;
    H.pSize = Em38_dodge_mv0e_0;
    H.Dir = pEm->Cdir_y;
    H.Flg = 0x40;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
    H.pSize = Em38_dodge_mv0e_1;
    H.Flg = 0x45;
    Pl_dodge_ck(pEm->pSin_parts_ptr[8].Workm.t, &pEm->Pos_x, &H, PL);
  }
}

void Em38_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK *pPl;

  pP = pP;
  pPl = PL;
  if (pEm->Routine_2 == 0 && pEm->Pos_y == 0) {
    pP = pEm->pSin_parts_ptr + 20;
    if (SA_RATE(pP, 0)) {
      SA_RATE(pP, 0) = 0;
      Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    }
    if (pEm->Type & EM38_TYPE_CRAWL && pEm->Damage_no == 0x18) {
      pEm->Damage_no = 3;
    }
    if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
      Em38_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em38_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em38_dm_acid(pEm);
    }
    if (pEm->Damage_no == 5) {
      EM38_FP(pEm)->Spray_no = 1;
    }
    if (!(EM38_FP(pEm)->Flg & 8) && !(pEm->Type & EM38_TYPE_CRAWL) &&
        Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1836)) {
      pEm->Damage_no = 0x20;
    }
  }
  if (pEm->Routine_2 == 0 && pEm->Damage_no == 0x18 && (pEm->nFloor || pEm->Be_flg & BE_NO_SCA)) {
    pEm->Damage_no = 3;
  }
  ((void (*)(ENEMY_WORK *, ulong, ulong))Em38_dm[pEm->Damage_no - 1])(pEm, Kan, Seq);
}

void Em38_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  EM38_FP(pEm)->Head_mode = 1;
  if (pEm->Type & EM38_TYPE_CRAWL) {
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em38_set_blood(pEm);
    if (pEm->Routine_0 == RT_DAMAGE) {
      SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
    }
    (*Em38_move_type[pEm->Type & EM38_TYPE_KIND_MASK])(pEm, Kan, Seq);
    if (pEm->Pos_y == 0) {
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 27;
      if (EM38_POD_FP(pP)->Step == 0) {
        EM38_POD_FP(pP)->Step = 1;
        Snd_se_enem(0, pEm);
      }
    }
    return;
  }
  *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
  Em38_set_blood(pEm);
  if (pEm->Routine_0 == RT_DAMAGE) {
    SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
  }
  (*Em38_move_type[pEm->Type & EM38_TYPE_KIND_MASK])(pEm, Kan, Seq);
  if (pEm->Pos_y == 0) {
    pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 27;
    if (EM38_POD_FP(pP)->Step == 0) {
      EM38_POD_FP(pP)->Step = 1;
      Snd_se_enem(0, pEm);
    }
    if ((Rnd() & 3) == 1) {
      Snd_se_enem(8, pEm);
    }
  } else {
    Snd_se_enem(8, pEm);
  }
}

void Em38_dm1f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  SVECTOR Sv;
  PARTS_W *pP;
  long Add;
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xA, 3, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    EM38_FP(pEm)->Flg &= 0xD;
    pP = EM38_FP(pEm)->pEm39_0->pSin_parts_ptr;
    Sv.vx = 0;
    Sv.vy = -800;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Sv, 0);
    Esp_call(ESP_BIT(2, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, ANG_180), &pP->Workm, &Sv, 0);
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
    Snd_se_enem(8, pEm);
    if (pEm->Life > 50) {
      pEm->Life -= 40;
    }
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (pEm->Move_cnt == 20) {
      pP = EM38_FP(pEm)->pEm39_0->pSin_parts_ptr;
      Sv.vx = 0;
      Sv.vy = -800;
      Sv.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &Sv, 0);
      Esp_call(ESP_BIT(2, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, ANG_180), &pP->Workm, &Sv, 0);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Atk_timer = 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
  }
  Add = 2;
  if (pEm->Spd_x > 30) {
    Add += 4;
  }
  if (pEm->Spd_x > 20) {
    Add += 4;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
  Add_speedXZ(pEm, 0);
}

void Em38_dm17(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  PARTS_W *pP;
  long Add;
  short Spd_x;
  short Spd_z;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xB, 3, 0x1F, 0);
    pEm->Routine_2 = 1;
    EM38_FP(pEm)->Flg &= 0xD;
    pP = EM38_FP(pEm)->pEm39_0->pSin_parts_ptr;
    V.vx = 0;
    V.vy = -800;
    V.vz = 0;
    Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &V, 0);
    Esp_call(ESP_BIT(2, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, ANG_180), &pP->Workm, &V, 0);
    EM38_FP(pEm)->Flg &= ~EM38_FLG_AREA_WALK;
    Snd_se_enem(8, pEm);
    pP = pEm->pSin_parts_ptr;
    Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 1, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 2, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 1, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 2, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (pEm->Move_cnt == 20) {
      pP = EM38_FP(pEm)->pEm39_0->pSin_parts_ptr;
      V.vx = 0;
      V.vy = -800;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(2, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, ANG_180), &pP->Workm, &V, 0);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      EM38_FP(pEm)->Atk_timer = 30;
      SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      if (pEm->Type & EM38_TYPE_CRAWL) {
        SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
      }
    }
  }
  Add = 2;
  if (pEm->Spd_x > 30) {
    Add += 4;
  }
  if (pEm->Spd_x > 20) {
    Add += 4;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
  Add_speedXZ(pEm, 0);
}

void Em38_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  if (pEm->Routine_2 == 0 && pEm->Pos_y == 0) {
    pP = pEm->pSin_parts_ptr + 20;
    if (SA_RATE(pP, 0)) {
      SA_RATE(pP, 0) = 0;
      Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    }
    if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
      Em38_dm_fire(pEm);
    }
    if (pEm->Damage_flg & DMGF_FREEZE) {
      Em38_dm_freeze(pEm);
    }
    if (pEm->Damage_flg & DMGF_ACID) {
      Em38_dm_acid(pEm);
    }
    if (pEm->Damage_no == 5) {
      EM38_FP(pEm)->Spray_no = 1;
    }
  }
  if ((pEm->nFloor || pEm->Be_flg & BE_NO_SCA) && pEm->Routine_2 == 0) {
    pEm->Life = 0;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    *(ulong *)&pEm->Routine_0 = pEm->Tmp_routine;
    Em38_set_blood(pEm);
    (*Em38_move_type[pEm->Type & EM38_TYPE_KIND_MASK])(pEm, Kan, Seq);
    if (pEm->Pos_y == 0) {
      pP = pEm->pSin_parts_ptr + (Rnd() & 3) + 27;
      if (EM38_POD_FP(pP)->Step == 0) {
        EM38_POD_FP(pP)->Step = 1;
        Snd_se_enem(0, pEm);
      }
    }
    return;
  }
  Em38_die00(pEm, Kan, Seq);
}

void Em38_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  void Goto00();
  long Add;
  short Spd_x;
  short Spd_z;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xA, 3, 0x1F, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    EM38_FP(pEm)->Flg |= EM38_FLG_COLLAPSED;
    Snd_se_enem(9, pEm);
    pEm->Type |= EM38_TYPE_CRAWL;
  case 1:
    Spd_x = pEm->Spd_x;
    Spd_z = pEm->Spd_z;
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x -= (pEm->Hokan_flg * (pEm->Spd_x - Spd_x)) >> 5;
    pEm->Spd_z -= (pEm->Hokan_flg * (pEm->Spd_z - Spd_z)) >> 5;
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Type |= EM38_TYPE_CRAWL;
      pEm->Life = 10000;
    }
  }
  Add = 2;
  if (pEm->Spd_x > 30) {
    Add += 4;
  }
  if (pEm->Spd_x > 20) {
    Add += 4;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, Add);
  Add_speedXZ(pEm, 0);
}

void Em38_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_sce[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em38_sce00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Move_cnt++;
    pEm->Timer3 = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    if (!(pEm->Sce_free1 & 1)) {
      break;
    }
    pEm->Move_cnt = 0;
    pEm->Routine_2 = 1;
    Snd_se_enem(10, pEm);
  case 1:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_MOTION(pEm, 0x10, 0, 0x1F, 0);
      pEm->Routine_2 = 2;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Timer2 = 2;
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Timer2--;
      if (pEm->Timer2 == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 0x14, 0, 0x1F, 0);
      }
    }
    Add_speedXZ(pEm, 0);
    if (Get_le16(pEm->pNow_seq) & 0xF000) {
      pEm->Timer3 = 5;
      V.vx = 928 - Rnd();
      V.vy = 0;
      V.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 1, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
    }
    break;
  case 3:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, RT_SCE, 1, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    if (Get_le16(pEm->pNow_seq) & 0xF000) {
      pEm->Timer3 = 15;
      V.vx = 928 - Rnd();
      V.vy = 0;
      V.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 1, ESP_FLESH), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, &V, 0);
    }
  }
  if (pEm->Timer3) {
    pEm->Timer3--;
    if (pEm->Timer3 & 1) {
      V.vx = 928 - Rnd();
      V.vy = 0;
      V.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1800, pEm->Cdir_y), &pP->Workm, &V, 0);
      V.vx = 928 - Rnd();
      V.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 3;
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1400, pEm->Cdir_y), &pP->Workm, &V, 0);
      V.vx = 928 - Rnd();
      V.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 2) + 0x1400, pEm->Cdir_y), &pP->Workm, &V, 0);
    }
  }
}

void Em38_sce01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  PARTS_W *pP2;
  long S;
  ulong i;
  ulong j;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x12, 0, 0x1F, 0);
    pEm->Routine_2 = 1;
    Em38_pulse_no[0] = 0;
  case 1:
    pEm->Move_cnt == 120;
    if ((pEm->Move_cnt > 5 && pEm->Move_cnt < 75) || (pEm->Move_cnt > 100 && pEm->Move_cnt < 170)) {
      pP = pEm->pSin_parts_ptr;
      S = pP->Size_x;
      if (S < 0x400 || S > 0xC00) {
        if (pEm->Move_cnt & 1) {
          S += 42;
        } else {
          S -= 40;
        }
      } else {
        if (pEm->Move_cnt & 1) {
          S += 52;
        } else {
          S -= 50;
        }
      }
      if (pEm->Move_cnt > 20 && pEm->Move_cnt < 45) {
        S += 8;
      }
      if (pEm->Move_cnt > 130 && pEm->Move_cnt < 160) {
        S += 24;
      }
      S += ((char *)Em38_pulse_tbl)[Em38_pulse_no[0]];
      Em38_pulse_no[0]++;
      Em38_pulse_no[0] = Em38_pulse_no[0] & 0x1F;
      if (S > 0x1000) {
        S = 0x1000;
      }
      i = Em38_grow_parts[0];
      j = 0;
      do {
        Em38_part_scale(pEm, &pP[Em38_grow_parts[j + 2]], S);
        j++;
      } while (--i != 0);
      i = Em38_grow_parts[1];
      j = 0;
      do {
        pP2 = &pP[Em38_grow_parts[j + 2]];
        pP2->Size_x = S;
        pP2->Size_y = S;
        pP2->Size_z = S;
        j++;
      } while (--i != 0);
      pEm->Parts0_pos_y = S;
    }
    if (pEm->Move_cnt > 130 && pEm->Move_cnt < 164) {
      pP = pEm->pSin_parts_ptr;
      S = SA_RATE(pP, 0);
      S -= 0xC0 - ((pEm->Move_cnt & 1) << 7);
      if (S < 0) {
        S = 0;
      }
      if (pEm->Move_cnt == 163) {
        S = 0;
      }
      SA_RATE(pP, 0) = S;
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
      pP = &pEm->pSin_parts_ptr[12];
      SA_RATE(pP, 0) = S;
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
      pP = &pEm->pSin_parts_ptr[2];
      SA_RATE(pP, 0) = S;
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
      pP = &pEm->pSin_parts_ptr[20];
      SA_RATE(pP, 1) = S;
      Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    }
    if (pEm->Move_cnt > 70 && pEm->Move_cnt < 90) {
      pP = &pEm->pSin_parts_ptr[2];
      S = pP->Size_x;
      S += 0x5C;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_x = S;
      pP->Size_y = S;
      pP->Size_z = S;
      pP[1].Size_x = S;
      pP[1].Size_y = S;
      pP[1].Size_z = S;
      Em38_part_scale(pEm, &pP[1], S);
    }
    if (pEm->Move_cnt > 90 && pEm->Move_cnt < 110) {
      pP = &pEm->pSin_parts_ptr[4];
      S = pP->Size_x;
      S += 0x3C;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_x = S;
      pP->Size_z = S;
      pP[1].Size_x = S;
      pP[1].Size_z = S;
      pP[2].Size_x = S;
      pP[2].Size_z = S;
      pP[3].Size_x = S;
      pP[3].Size_z = S;
      pP[4].Size_x = S;
      pP[4].Size_z = S;
      Em38_part_scale(pEm, &pP[4], S);
      if (pEm->Move_cnt == 109 || pEm->Move_cnt == 99 || pEm->Move_cnt == 95) {
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP[2].Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP[3].Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP[4].Workm, 0, 0);
      }
    }
    if (pEm->Move_cnt > 80 && pEm->Move_cnt < 110) {
      pP = &pEm->pSin_parts_ptr[4];
      S = pP->Size_y;
      S += 0x80;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_y = S;
      pP[1].Size_y = S;
      Em38_part_scale(pEm, &pP[1], S);
      pP[2].Size_y = S;
      Em38_part_scale(pEm, &pP[2], S);
      pP[3].Size_y = S;
      Em38_part_scale(pEm, &pP[3], S);
      pP[4].Size_y = S;
      Em38_part_scale(pEm, &pP[4], S);
      if (pEm->Move_cnt == 81 || pEm->Move_cnt == 88) {
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP[2].Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP[3].Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP[4].Workm, 0, 0);
      }
    }
    if (pEm->Move_cnt == 29) {
      pP = &pEm->pSin_parts_ptr[16];
      pP->Poly_rgb = 0x404020;
    }
    if (pEm->Move_cnt > 30 && pEm->Move_cnt < 160 && (pEm->Move_cnt & 3) == 0) {
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0x18, 0), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1900, ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1800, ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + Rnd() % 3 + 17;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1900, ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + Rnd() % 3 + 17;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1900, ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP->Workm, &V, 0);
    }
    if (pEm->Move_cnt > 30 && pEm->Move_cnt < 100) {
      pP = &pEm->pSin_parts_ptr[16];
      S = pP->Size_x;
      S += 0x40;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_x = S;
      pP->Size_z = S;
      pP[1].Size_x = S;
      pP[1].Size_z = S;
      pP[2].Size_x = S;
      pP[2].Size_z = S;
      pP[3].Size_x = S;
      pP[3].Size_z = S;
    }
    if (pEm->Move_cnt > 90 && pEm->Move_cnt < 180) {
      pP = &pEm->pSin_parts_ptr[16];
      S = pP->Size_y;
      S += 0x80;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_y = S;
      pP[1].Size_y = S;
      Em38_part_scale(pEm, &pP[1], S);
    }
    if (pEm->Move_cnt > 70 && pEm->Move_cnt < 180) {
      pP = &pEm->pSin_parts_ptr[18];
      S = pP->Size_y;
      S += 0x80;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_y = S;
      Em38_part_scale(pEm, pP, S);
    }
    if (pEm->Move_cnt > 50 && pEm->Move_cnt < 180) {
      pP = &pEm->pSin_parts_ptr[19];
      S = pP->Size_y;
      S += 0x40;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_y = S;
      Em38_part_scale(pEm, pP, S);
    }
    if (pEm->Move_cnt > 120 && pEm->Move_cnt < 190) {
      pP = &pEm->pSin_parts_ptr[16];
      if ((pP->Poly_rgb & 0xFF0000) != 0x800000) {
        pP->Poly_rgb += 0x10100;
      }
    }
    if (pEm->Move_cnt > 90 && pEm->Move_cnt < 190) {
      pP = &pEm->pSin_parts_ptr[16];
      if ((pP->Poly_rgb & 0xFF) != 0x80) {
        pP->Poly_rgb += 1;
      }
    }
    if (pEm->Move_cnt > 150 && pEm->Move_cnt < 180) {
      pP = &pEm->pSin_parts_ptr[20];
      S = pP->Size_x;
      S += 0x40;
      if (S > 0x1000) {
        S = 0x1000;
      }
      pP->Size_x = S;
      pP->Size_y = S;
      pP->Size_z = S;
      pP[1].Size_x = S;
      pP[1].Size_y = S;
      pP[1].Size_z = S;
      if ((pEm->Move_cnt & 3) == 0) {
        V.vx = 256 - (Rnd() << 1);
        V.vy = 256 - (Rnd() << 1);
        V.vz = 256 - (Rnd() << 1);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
        V.vx = 256 - (Rnd() << 1);
        V.vy = 256 - (Rnd() << 1);
        V.vz = 256 - (Rnd() << 1);
        Esp_call(ESP_BIT(0, 0, 0x16, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      }
    }
    if (pEm->Move_cnt > 90 && pEm->Move_cnt < 180) {
      pP = &pEm->pSin_parts_ptr[22];
      if (pEm->Move_cnt == 91) {
        pP->Poly_rgb = 0x505030;
      }
      if ((pP->Poly_rgb & 0xFF0000) != 0x800000) {
        pP->Poly_rgb += 0x10100;
      }
      if ((pP->Poly_rgb & 0xFF) != 0x80) {
        pP->Poly_rgb += 1;
      }
      pP->Be_flg |= PBE_ACTIVE;
      pP->Size_y += 0x40;
      if (pP->Size_y > 0x1000) {
        pP->Size_y = 0x1000;
      }
      if ((pEm->Move_cnt & 3) == 0) {
        V.vx = 256 - (Rnd() << 1);
        V.vy = 256 - (Rnd() << 1);
        V.vz = 256 - (Rnd() << 1);
        Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
        V.vx = 256 - (Rnd() << 1);
        V.vy = 256 - (Rnd() << 1);
        V.vz = 256 - (Rnd() << 1);
        Esp_call((uchar)(((Rnd() & 1) + 1) & 0xF) << 24 | 0x1900, ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      }
    }
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 2;
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    SET_MOTION(pEm, 0x17, 0, 3, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (pEm->Move_cnt == 0) {
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      EM38_FP(pEm)->pEm39_0->Be_flg &= ~BE_NO_DRAW;
      EM38_FP(pEm)->pEm39_0->Routine_1 = 3;
    }
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2 = 4;
      pP = &pEm->pSin_parts_ptr[22];
      pP->Be_flg &= ~PBE_SCALE;
      EM38_FP(pEm)->pEm39_1->Be_flg &= ~BE_NO_DRAW;
      EM38_FP(pEm)->pEm39_1->Routine_1 = 3;
      i = 22;
      pP = pEm->pSin_parts_ptr;
      do {
        pP->Be_flg &= ~PBE_SCALE;
        pP->Size_x = 0x1000;
        pP->Size_y = 0x1000;
        pP->Size_z = 0x1000;
        if (i != 22) {
          Em38_part_scale(pEm, pP, 0x1000);
        }
        pP++;
      } while (--i != 0);
      pP = &pEm->pSin_parts_ptr[6];
      pP->Be_flg |= PBE_SCALE;
      pP[1].Be_flg |= PBE_SCALE;
      pP[2].Be_flg |= PBE_SCALE;
      Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
      EM38_FP(pEm)->Flg &= ~EM38_FLG_INTRO;
      pP = &pEm->pSin_parts_ptr[12];
      pP2 = &pEm->pSin_parts_ptr[16];
      Em38_arm_set(pEm, pP, pP2);
      pP = &pEm->pSin_parts_ptr[16];
      pP2 = &pEm->pSin_parts_ptr[17];
      Em38_arm_set(pEm, pP, pP2);
      pP = &pEm->pSin_parts_ptr[17];
      pP2 = &pEm->pSin_parts_ptr[18];
      Em38_arm_set(pEm, pP, pP2);
      pP = &pEm->pSin_parts_ptr[18];
      pP2 = &pEm->pSin_parts_ptr[19];
      Em38_arm_set(pEm, pP, pP2);
      pEm->Parts0_pos_y = 0x1000;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 30) {
      pP = &pEm->pSin_parts_ptr[23];
      pP->Be_flg |= PBE_ACTIVE;
      pP = &pEm->pSin_parts_ptr[24];
      pP->Be_flg |= PBE_ACTIVE;
      pP = &pEm->pSin_parts_ptr[25];
      pP->Be_flg |= PBE_ACTIVE;
      pP = &pEm->pSin_parts_ptr[26];
      pP->Be_flg |= PBE_ACTIVE;
      pP = &pEm->pSin_parts_ptr[27];
      pP->Be_flg |= PBE_ACTIVE;
      EM38_POD_FP(pP)->Step = 3;
      pP = &pEm->pSin_parts_ptr[28];
      pP->Be_flg |= PBE_ACTIVE;
      EM38_POD_FP(pP)->Step = 3;
      pP = &pEm->pSin_parts_ptr[29];
      pP->Be_flg |= PBE_ACTIVE;
      EM38_POD_FP(pP)->Step = 3;
      pP = &pEm->pSin_parts_ptr[30];
      pP->Be_flg |= PBE_ACTIVE;
      EM38_POD_FP(pP)->Step = 3;
    }
    break;
  case 4:
    SET_MOTION(pEm, 0, 0, 0x40, 0);
    pEm->Routine_2 = 5;
    pEm->Timer0 = 150;
    EM38_FP(pEm)->Far_atk_timer = 120;
  case 5:
    Spd_get(pEm, Kan, Seq, 0);
    Joint_move(pEm, Kan, Seq, 0x3F);
    if (pEm->Timer0-- == 0) {
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
    if (pEm->Timer0 == 100) {
      Snd_se_enem(9, pEm);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}
#undef PS

void Em38_sce02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ulong i;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0x13, 0, 3, 0);
    pEm->Routine_2 = 1;
    Snd_se_enem(8, pEm);
    pEm->Life = -1;
    SET_ROUTINE(EM38_FP(pEm)->pEm39_0, RT_DIE, 0, 0, 0);
    SET_ROUTINE(EM38_FP(pEm)->pEm39_1, RT_DIE, 0, 0, 0);
    EM38_FP(pEm)->pEm39_0->Be_flg |= BE_NO_DRAW;
    EM38_FP(pEm)->pEm39_1->Be_flg |= BE_NO_DRAW;
    pEm->Type |= EM38_TYPE_CRAWL | EM38_TYPE_LIMP;
    pP = &pEm->pSin_parts_ptr[16];
    pP->Be_flg &= ~PBE_KEEP_WORKM;
    pP = &pEm->pSin_parts_ptr[17];
    pP->Be_flg &= ~PBE_KEEP_WORKM;
    pP = &pEm->pSin_parts_ptr[18];
    pP->Be_flg &= ~PBE_KEEP_WORKM;
    pP = &pEm->pSin_parts_ptr[19];
    pP->Be_flg &= ~PBE_KEEP_WORKM;
    i = 4;
    pP = &pEm->pSin_parts_ptr[27];
    do {
      if (EM38_POD_FP(pP)->Step == 0) {
        EM38_POD_FP(pP)->Step = 1;
        Snd_se_enem(0, pEm);
      }
      pP++;
    } while (--i != 0);
    pP = &pEm->pSin_parts_ptr[4];
    pP->Be_flg2 |= BE2_BOMB;
    pP->Be_flg |= PBE_KEEP_WORKM;
    BOMB_FP(pP)->V0_x = 0;
    BOMB_FP(pP)->Cnt0 = 0;
    BOMB_FP(pP)->V0_z = 0;
    BOMB_FP(pP)->V0_y = 0;
    BOMB_FP(pP)->G = 3;
    BOMB_FP(pP)->Gxz = 0;
    pP->Poly_rgb = 0x101030;
    pP = &pEm->pSin_parts_ptr[22];
    pP->Be_flg2 |= BE2_BOMB;
    pP->Be_flg |= PBE_KEEP_WORKM;
    BOMB_FP(pP)->V0_x = 0;
    BOMB_FP(pP)->Cnt0 = 0;
    BOMB_FP(pP)->V0_z = 0;
    BOMB_FP(pP)->V0_y = 0;
    BOMB_FP(pP)->G = 3;
    BOMB_FP(pP)->Gxz = 0;
    pP->Poly_rgb = 0x101030;
    Em38_dm_fire(pEm);
    pP = &pEm->pSin_parts_ptr[20];
    SA_RATE(pP, 0) = 0;
    SA_RATE(pP, 1) = 0x1000;
    Sa_parts_vtx_morph((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    i = 8;
    do {
      ((uchar *)((ulong *)Em38_kage)[i - 1])[0xE] = 0;
    } while (--i != 0);
    pEm->At_w = 900;
    pEm->At_d = 900;
    pEm->At_h = 1000;
    Em38_atd[0x40] = 0;
    Em38_atd[0xC0] = 0;
    Em38_atd[0x100] = 0;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 0x15, 0, 3, 0);
      pEm->Routine_2 = 2;
      Snd_se_enem(9, pEm);
      pP = &pEm->pSin_parts_ptr[20];
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x2000, 0), &pP->Workm, 0, 0);
      pP = &pEm->pSin_parts_ptr[21];
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
      pP = &pEm->pSin_parts_ptr[2];
      V.vx = 400;
      V.vy = -400;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x2000, 0), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 0;
      V.vy = 400;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x2000, 0), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr;
      V.vx = -500;
      V.vy = -400;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 2, ESP_FIRE), ESP_MAG_DIR(0x2800, 0), &pP->Workm, &V, 0);
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2 = 3;
      pEm->Timer0 = 150;
      pEm->Timer1 = 0;
      i = 22;
      pP = pEm->pSin_parts_ptr;
      do {
        pP->Be_flg |= PBE_SCALE;
        pP->Size_x = 0x1000;
        pP->Size_y = 0x1000;
        pP->Size_z = 0x1000;
        pP++;
      } while (--i != 0);
      pEm->Timer2 = 5;
      SET_MOTION(pEm, 0x16, 0, 0xF, 0);
      pP = &pEm->pSin_parts_ptr[23];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[24];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[25];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[26];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[27];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[28];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[29];
      pP->Be_flg2 &= ~BE2_DRAW;
      pP = &pEm->pSin_parts_ptr[30];
      pP->Be_flg2 &= ~BE2_DRAW;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 5) {
      pP = &pEm->pSin_parts_ptr[9];
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = 0;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = 0;
      BOMB_FP(pP)->G = 3;
      BOMB_FP(pP)->Gxz = 0;
      pP->Poly_rgb = 0x101030;
      pP = &pEm->pSin_parts_ptr[13];
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = 0;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = 0;
      BOMB_FP(pP)->G = 3;
      BOMB_FP(pP)->Gxz = 0;
      pP->Poly_rgb = 0x101030;
    }
    if (pEm->Move_cnt == 30) {
      pP = pEm->pSin_parts_ptr;
      V.vx = 0;
      V.vy = -800;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[12];
      V.vx = 0;
      V.vy = 0;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 128;
      V.vy = 200;
      V.vz = 64;
      Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[3];
      Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[17];
      V.vx = 34;
      V.vy = 65;
      V.vz = 0x100;
      Esp_call(ESP_BIT(0, 0, 0x14, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
    }
    if (pEm->Move_cnt == 18) {
      Rumble_pulse(4, 0);
      Rumble_set(6, 250, 0);
    }
    if (pEm->Move_cnt == 33) {
      Rumble_pulse(3, 0);
      Rumble_set(5, 200, 0);
    }
    if (pEm->Move_cnt == 42) {
      Rumble_pulse(3, 0);
      Rumble_ramp(45, 200, 0, 0);
    }
    break;
  case 3:
    if (!(pEm->Timer2 & 0x80) && Joint_move(pEm, Kan, Seq, 0x100)) {
      pEm->Timer2 |= 0x80;
    }
    pEm->Timer2--;
    if (!(pEm->Timer2 & 0x7F)) {
      pEm->Timer2 = (Rnd() & 0xF) + 3;
      SET_MOTION(pEm, 0x16, 0, 0xF, 0);
    }
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 4;
    }
    if (pEm->Timer0 % 45 == 0) {
      pP = pEm->pSin_parts_ptr;
      V.vx = 512 - (Rnd() << 2);
      V.vy = 512 - (Rnd() << 2);
      V.vz = 512 - (Rnd() << 2);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[12];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[3];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[17];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[18];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      Snd_se_stad(0x10214, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    }
    i = 22;
    pP = pEm->pSin_parts_ptr;
    if ((pP->Poly_rgb & 0xFFFFFF) != 0x505050) {
      do {
        pP->Poly_rgb -= 0x10101;
        pP++;
      } while (--i != 0);
    }
    i = 22;
    pP = pEm->pSin_parts_ptr;
    if (pP->Size_x > 0xC00) {
      do {
        pP->Size_x -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
        pP->Size_y -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
        pP->Size_z -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
        if (i != 22) {
          Em38_part_scale(pEm, pP, pP->Size_x);
        }
        pP++;
      } while (--i != 0);
      pEm->Timer1++;
    }
    break;
  case 4:
    if (!(pEm->Timer2 & 0x80) && Joint_move(pEm, Kan, Seq, 0x100)) {
      pEm->Timer2 |= 0x80;
    }
    pEm->Timer2--;
    if (!(pEm->Timer2 & 0x7F)) {
      pEm->Timer2 = (Rnd() & 0x1F) + 3;
      SET_MOTION(pEm, 0x16, 0, 0xF, 0);
    }
    if (pEm->Timer0 % 45 == 0) {
      Snd_se_stad(0x10214, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    }
    pEm->Timer0++;
    break;
  }
}

void Em38_sce03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ulong i;
  KAGE_WORK *pK;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, 0x1A, 0, 0, 0);
    break;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 0x1A, 0, 7, 0);
      pEm->Timer0 = 600;
      pEm->Cdir_y += ANG_90;
    }
    Add_speedXZ(pEm, 0);
    break;
  case 2:
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
    Spd_get(pEm, Kan, Seq, 0);
    pEm->Spd_x = pEm->Spd_x >> 1;
    pEm->Spd_z = pEm->Spd_z >> 1;
    Joint_move(pEm, Kan, Seq, 0x200);
    Add_speedXZ(pEm, 0);
    break;
  case 3:
    pEm->Routine_2 = 4;
    SET_MOTION(pEm, 0x1B, 0, 3, 0);
    Snd_se_enem(8, pEm);
  case 4:
    Spd_get_hokan(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2 = 5;
      pEm->At_no = 0;
      pEm->Life = -1;
      pEm->Timer0 = 500;
    }
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt == 60 || pEm->Move_cnt == 110) {
      pP = pEm->pSin_parts_ptr;
      V.vx = 512 - (Rnd() << 2);
      V.vy = 512 - (Rnd() << 2);
      V.vz = 512 - (Rnd() << 2);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[12];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[3];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[17];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[18];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
    }
    if (pEm->Move_cnt == 3 || pEm->Move_cnt == 30 || pEm->Move_cnt == 99 || pEm->Move_cnt == 110 ||
        pEm->Move_cnt == 130) {
      pP = &pEm->pSin_parts_ptr[1];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP->Workm, &V, 0);
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 7, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[2];
      Esp_call(ESP_BIT(0, 0, 2, 0), ESP_MAG_DIR((Rnd() << 1) + 0x2000, Rnd() << 4), &pP->Workm, 0, 0);
      Esp_call(ESP_BIT(0, 0, 2, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, 0, 0);
      if (pEm->Move_cnt == 3 || pEm->Move_cnt == 99 || pEm->Move_cnt == 130) {
        Snd_se_stad(0x10214, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      }
    }
    if (pEm->Move_cnt >= 100) {
      i = 22;
      pP = pEm->pSin_parts_ptr;
      do {
        pP->Size_x -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 2;
        pP->Size_y -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 2;
        pP->Size_z -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 2;
        if (i != 22) {
          Em38_part_scale(pEm, pP, pP->Size_x);
        }
        pP++;
      } while (--i != 0);
      pP = pEm->pSin_parts_ptr;
      pEm->Parts0_pos_y = pP->Size_x;
    }
    if (pEm->Move_cnt > 60 && (pEm->Move_cnt & 3) == 0) {
      pP = &pEm->pSin_parts_ptr[1];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1A00, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[2];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1A00, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[21];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1A00, Rnd() << 4), &pP->Workm, &V, 0);
    }
    if (pEm->Move_cnt > 30 && (pEm->Move_cnt & 3) == 0) {
      i = 22;
      pP = pEm->pSin_parts_ptr;
      if ((pP->Poly_rgb & 0xFF0000) != 0x280000) {
        do {
          pP->Poly_rgb -= 0x10000;
          pP++;
        } while (--i != 0);
      }
      i = 22;
      pP = pEm->pSin_parts_ptr;
      if ((pP->Poly_rgb & 0xFF00) != 0x1000) {
        do {
          pP->Poly_rgb -= 0x101;
          pP++;
        } while (--i != 0);
      }
    }
    break;
  case 5:
    i = 22;
    pP = pEm->pSin_parts_ptr;
    if (pP->Size_x <= 0x400) {
      pEm->Routine_2 = 6;
      break;
    }
    do {
      pP->Size_x -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
      pP->Size_y -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
      pP->Size_z -= (((char *)Em38_pulse_tbl)[pEm->Timer1 & 0x3F] >> 1) + 4;
      if (i != 22) {
        Em38_part_scale(pEm, pP, pP->Size_x);
      }
      pP++;
    } while (--i != 0);
    pP = pEm->pSin_parts_ptr;
    pEm->Parts0_pos_y = pP->Size_x;
    if (pEm->Timer0 % 45 == 0 && pP->Size_x > 0x800) {
      pP = pEm->pSin_parts_ptr;
      V.vx = 0;
      V.vy = 0;
      V.vz = 0;
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[12];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      pP = &pEm->pSin_parts_ptr[3];
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
    }
  case 6:
    pK = (KAGE_WORK *)pEm->pKage_work;
    if ((uchar)Get_le32(&pK->Prim[0].Code) != 0x10) {
      pK->Prim[0].Code -= Swap32(0x10001);
      pK->Prim[1].Code -= Swap32(0x10001);
    }
    if ((Get_le32(&pK->Prim[0].Code) & 0xFF00) != 0xAF00) {
      pK->Prim[0].Code += Swap32(0x100);
      pK->Prim[1].Code += Swap32(0x100);
    }
    if (pEm->Timer0 & 0x7FFF) {
      pEm->Timer0--;
      pK->Half_x++;
      pK->Half_z++;
    }
    if (pEm->Timer0 % 45 == 0 && pP->Size_x > 0x5F4) {
      Snd_se_stad(0x10214, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    }
    pP = pEm->pSin_parts_ptr;
    if (!(pEm->Timer0 & 0x8000) && pP->Size_x < 0x5F4) {
      pEm->Timer0 |= 0x8000;
      pP = pEm->pSin_parts_ptr;
      V.vx = 0;
      V.vy = -800;
      V.vz = 0;
      Esp_kill(ESP_BIT(0, 0, 0x14, ESP_SMOKE), &pP->Workm);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[12];
      V.vx = 0;
      V.vy = 0;
      V.vz = 0;
      Esp_kill(ESP_BIT(0, 0, 0x14, ESP_SMOKE), &pP->Workm);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[16];
      V.vx = 128;
      V.vy = 200;
      V.vz = 64;
      Esp_kill(ESP_BIT(0, 0, 0x14, ESP_SMOKE), &pP->Workm);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1400, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[3];
      Esp_kill(ESP_BIT(0, 0, 0x14, ESP_SMOKE), &pP->Workm);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[17];
      V.vx = 34;
      V.vy = 65;
      V.vz = 0x100;
      Esp_kill(ESP_BIT(0, 0, 0x14, ESP_SMOKE), &pP->Workm);
      Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &V, 0);
    }
    if (pP->Size_x > 0x5F4 && (pEm->Timer0 & 7) == 0) {
      pP = &pEm->pSin_parts_ptr[1];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[2];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      pP = &pEm->pSin_parts_ptr[21];
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, 0), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
    }
    if ((pEm->Timer0 & 3) == 0) {
      i = 22;
      pP = pEm->pSin_parts_ptr;
      if ((pP->Poly_rgb & 0xFF0000) != 0x200000) {
        do {
          pP->Poly_rgb -= 0x10000;
          pP++;
        } while (--i != 0);
      }
      i = 22;
      pP = pEm->pSin_parts_ptr;
      if ((pP->Poly_rgb & 0xFF00) != 0x1000) {
        do {
          pP->Poly_rgb -= 0x101;
          pP++;
        } while (--i != 0);
      }
    }
    break;
  }
}

void Em38_sce04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  PARTS_W *pP;
  SVECTOR V;

  pPl = PL;
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION_W(pEm, ((Rnd() & 0x1F) << 8) + 0x7001A);
  case 1:
    Joint_move(pEm, Kan, Seq, 0x200);
    if (Rnd() & 3) {
      Joint_move(pEm, Kan, Seq, 0x200);
    }
    break;
  case 2:
    SET_MOTION(pEm, 7, 0, 0x1F, 0);
    pEm->Routine_2 = 3;
    pEm->Timer2 = 0;
    Snd_se_enem(10, pEm);
    pEm->Pos_y += 800;
  case 3:
    if (pEm->Move_cnt == 49) {
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = 0;
      V.vy = pEm->Cdir_y;
      V.vz = 0;
      RotMatrix(&V, (MATRIX *)Em38_esp_mtx);
      ((MATRIX *)Em38_esp_mtx)->t[0] = pP->Workm.t[0];
      ((MATRIX *)Em38_esp_mtx)->t[1] = pP->Workm.t[1];
      ((MATRIX *)Em38_esp_mtx)->t[2] = pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 4, 0x40), ESP_MAG_DIR(0x1800, pEm->Cdir_y), (MATRIX *)Em38_esp_mtx, 0, 0);
      Snd_se_enem(6, pEm);
    }
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 4;
    }
    if ((pEm->Move_cnt & 3) == 0) {
      pP = pEm->pSin_parts_ptr + 1;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + 2;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1500, Rnd() << 4), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + 21;
      V.vx = 256 - (Rnd() << 1);
      V.vy = 256 - (Rnd() << 1);
      V.vz = 256 - (Rnd() << 1);
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), &pP->Workm, &V, 0);
    }
    break;
  case 4:
    break;
  case 5:
    pEm->Routine_2 = 6;
    SET_MOTION(pEm, 0x1C, 0, 0x1F, 0);
    pEm->Timer0 = 3;
    EM38_FP(pEm)->Spray_no = 1;
    pP = pEm->pSin_parts_ptr;
    V.vx = pP->Workm.t[0];
    V.vy = pP->Workm.t[1];
    V.vz = pP->Workm.t[2];
    Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &IDMATRIX, &V, 0);
    Snd_se_enem(8, pEm);
  case 6:
    Joint_move(pEm, Kan, Seq, 0x80);
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 0;
    }
  }
}

void (*Pldamage_Em38_tbl[9])() = {Em38_pldm00, Em38_pldm01, Em38_pldm02, Em38_pldm02, Em38_pldm04, Em38_pldm04, (void *)0x0C001000, (void *)0x10001000, (void *)0x119A0800};
void Em38_sce05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xA, 3, 0x1F, 0);
    pEm->Routine_2 = 1;
    Snd_se_enem(8, pEm);
    if (pEm->nFloor == 0) {
      pEm->Be_flg &= ~BE_NO_SCA;
      EM38_FP(pEm)->Flg &= ~0xC;
      pEm->At_w = 1800;
      pEm->At_d = 1800;
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Hit_bot = 1800;
    } else {
      pEm->Be_flg &= ~BE_NO_SCA;
      pEm->At_w = 2000;
      pEm->At_d = 2000;
      pEm->Be_flg |= BE_NO_SHADOW;
      pEm->Hit_bot = 0;
      EM38_FP(pEm)->Area_timer = 90;
      EM38_FP(pEm)->High_atk_cnt = (Rnd() & 3) + 1;
    }
    pP = pEm->pSin_parts_ptr + 20;
    if (SA_RATE(pP, 0)) {
      SA_RATE(pP, 0) = 0;
      Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
    }
    pEm->Damage_cnt |= DAMAGE_LOCK;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 2;
    }
    Add_speedXZ(pEm, 0);
    pEm->Spd_x = 0;
    break;
  case 2:
    SET_MOTION(pEm, 0, 0, 0x1F, 0);
    pEm->Routine_2 = 3;
  case 3:
    Joint_move(pEm, Kan, Seq, 0x80);
  }
}

void Em38_Dead(void) {
}

void Pldamege_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em38_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em38_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR V;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xA, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Spd_x = -1000;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10001, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    if (pEm->Move_cnt == 7) {
      SET_MOTION(pEm, 0xC, 0, 3, 0);
      pEm->Routine_2 = 2;
    }
    Add_speedXZ(pEm, 0);
    Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400);
    pEm->Spd_x += 70;
    if ((pEm->Sca_info & SCAF_HIT_WALL) && pEm->Hokan_flg == 0) {
      SET_MOTION(pEm, 8, 0, 3, 0);
      pEm->Routine_2 = 3;
      Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
      Rumble_pulse(1, 0);
      Rumble_set(5, 250, 0);
      V.vx = -300;
      V.vy = -600;
      V.vz = 0;
      pP = pEm->pSin_parts_ptr + 8;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1400, 0), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + 9;
      V.vy = 0;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1400, 0), &pP->Workm, &V, 0);
      pP = pEm->pSin_parts_ptr + 12;
      V.vy = 500;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1400, 0), &pP->Workm, &V, 0);
    }
    break;
  case 2:
    Add_speedXZ(pEm, 0);
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
    pEm->Spd_x += 30;
    if (pEm->Spd_x > 0) {
      pEm->Spd_x = 0;
    }
    if (pEm->Hokan_flg == 0 && pEm->Spd_x < -50 && (pEm->Move_cnt & 1) == 0) {
      pP = pEm->pSin_parts_ptr + 11;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR(Rnd() + 0xA00, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 14;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR(Rnd() + 0xA00, 0), &pP->Workm, 0, 0);
    }
    break;
  case 3:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400)) {
      SET_MOTION(pEm, 9, 0, 3, 0);
      pEm->Routine_2 = 4;
      pEm->Damage_cnt = 0;
    }
    break;
  case 4:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400)) {
      pEm->Routine_2 = 5;
      SET_MOTION(pEm, 5, 0, 3, 0);
    }
    break;
  case 5:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
}

void Em38_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0xB, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Spd_x = 700;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    Add_speedXZ(pEm, 0);
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400)) {
      SET_MOTION(pEm, 9, 0, 3, 0);
      pEm->Routine_2 = 2;
      pEm->Damage_cnt = 0;
    }
    if (pEm->Hokan_flg) {
      pEm->Spd_x -= 30;
    } else {
      pEm->Spd_x -= 60;
    }
    if (pEm->Spd_x < 0) {
      pEm->Spd_x = 0;
    }
    if (pEm->Move_cnt == 7) {
      pP = pEm->pSin_parts_ptr + 13;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    if (pEm->Move_cnt == 11) {
      pP = pEm->pSin_parts_ptr + 4;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 7;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    break;
  case 2:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x400)) {
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 5, 0, 3, 0);
    }
    break;
  case 3:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
}

void Em38_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 9, 7, 7, 0);
      pEm->Routine_2 = 2;
      pEm->Damage_cnt = 0;
    }
    if (pEm->Move_cnt == 4) {
      pP = pEm->pSin_parts_ptr + 13;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    if (pEm->Move_cnt == 5) {
      pP = pEm->pSin_parts_ptr + 8;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    break;
  case 2:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 5, 0, 3, 0);
    }
    break;
  case 3:
    if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
}

void Em38_pldm04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pP = pEm->pSin_parts_ptr + 1;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr;
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
    Add_speedXZ(pEm, 0);
  }
}

void Pldie_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em38_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em38_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
    pP = pEm->pSin_parts_ptr + 1;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR(0x1800, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr + 2;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    pP = pEm->pSin_parts_ptr + 5;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    pP = pEm->pSin_parts_ptr + 8;
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  case 1:
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 9, 0, 3, 0);
      pEm->Routine_2 = 2;
      pEm->Damage_cnt = 0;
    }
    if (pEm->Move_cnt == 4) {
      pP = pEm->pSin_parts_ptr + 13;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 10;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    if (pEm->Move_cnt == 5) {
      pP = pEm->pSin_parts_ptr + 8;
      Esp_call(ESP_BIT(1, 0, 0x36, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0), &pP->Workm, 0, 0);
    }
    if (pEm->Move_cnt == 12) {
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    }
  }
}

void Em38_pldie01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 1, 0, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x10002, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pP = pEm->pSin_parts_ptr + 1;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    Esp_call(ESP_BIT(0, 0, 0, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR(0x1800, 0), &pP->Workm, 0, 0);
    Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1800, 0), &pP->Workm, 0, 0);
    pP = pEm->pSin_parts_ptr + 2;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    pP = pEm->pSin_parts_ptr + 5;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    pP = pEm->pSin_parts_ptr + 8;
    pP->Be_flg2 |= BE2_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x20;
    COLOR_CH_FP(pP)->Color2 = 0x101030;
    Esp_call(ESP_BIT(0, 0, 1, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
  case 1:
    Add_speedXZ(pEm, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2 = 2;
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, 0, 0);
    }
    break;
  case 2:
    SET_MOTION(pEm, 1, 6, 7, 0);
    pEm->Routine_2 = 3;
    *(long *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    Snd_se_stad(0x10003, (struct SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Neck_flg = NECK_OFF;
  case 3:
    Spd_get_hokan(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
    pEm->Routine_2 += Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
    Add_speedXZ(pEm, 0);
    break;
  case 4:
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
}

void Em38_arm_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pA;

  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  pP = pEm->pSin_parts_ptr;
  CompM(pP[0].pSuper, (MATRIX *)pP[0].M, &pP[0].Workm);
  CompM(pP[12].pSuper, (MATRIX *)pP[12].M, &pP[12].Workm);
  CompM(pP[16].pSuper, (MATRIX *)pP[16].M, &pP[16].Workm);
  CompM(pP[17].pSuper, (MATRIX *)pP[17].M, &pP[17].Workm);
  CompM(pP[18].pSuper, (MATRIX *)pP[18].M, &pP[18].Workm);
  CompM(pP[19].pSuper, (MATRIX *)pP[19].M, &pP[19].Workm);
  pA = pEm->pSin_parts_ptr + 12;
  pP = pEm->pSin_parts_ptr + 16;
  Em38_arm_dir(pEm, pA, pP);
  Em38_arm_dir(pEm, pA + 4, pP + 1);
  Em38_arm_dir(pEm, pA + 5, pP + 2);
  Em38_arm_dir(pEm, pA + 6, pP + 3);
}

void Em38_arm_bend(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB, short Lim) {
  MATRIX M;
  VECTOR V0;
  VECTOR V1;
  SVECTOR R;
  long Dx;
  long Dz;
  long Ang;
  ushort D;

  ApplyMatrixLV(&pA->Workm, (VECTOR *)&pB->Pos_x, &V0);
  V0.vx = pA->Workm.t[0] + V0.vx;
  V0.vy = pA->Workm.t[1] + V0.vy;
  V0.vz = pA->Workm.t[2] + V0.vz;
  V1.vx = EM38_ARM_FP(pB)->Tip_x;
  V1.vy = EM38_ARM_FP(pB)->Tip_y;
  V1.vz = EM38_ARM_FP(pB)->Tip_z;
  Dx = V0.vx - V1.vx;
  Dz = V0.vz - V1.vz;
  if (Dx != 0) {
    Ang = ANG_360 - ((Dx < 0) << 11) - catan((Dz << 12) / Dx);
  } else {
    Ang = ((Dz > 0) << 11) + ANG_90;
  }
  D = (Lim + (Ang - EM38_ARM_FP(pA)->Dir_y)) & 0xFFF;
  if (D < Lim + Lim) {
    R.vx = 0;
    R.vy = Ang - EM38_ARM_FP(pB)->Dir_y;
    R.vz = 0;
  } else {
    Ang = EM38_ARM_FP(pA)->Dir_y - Lim;
    if (D <= ANG_180) {
      Ang += Lim + Lim;
    }
    R.vx = 0;
    R.vy = Ang - EM38_ARM_FP(pB)->Dir_y;
    R.vz = 0;
    D = (R.vy - EM38_ARM_FP(pB)->Bend + 32) & 0xFFF;
    if (D >= 64) {
      R.vy = EM38_ARM_FP(pB)->Bend - 32;
      if (D <= ANG_180) {
        R.vy = EM38_ARM_FP(pB)->Bend + 32;
      }
    }
  }
  EM38_ARM_FP(pB)->Bend = R.vy;
  RotMatrix(&R, &M);
  MulMatrix0(&M, &pB->Workm, &M);
  Limb_rot_copy(&M, &pB->Workm);
  pB->Workm.t[0] = V0.vx;
  pB->Workm.t[1] = V0.vy;
  pB->Workm.t[2] = V0.vz;
  V1.vx = 0;
  V1.vy = 1000;
  V1.vz = 0;
  ApplyMatrixLV(&pB->Workm, &V1, &V1);
  EM38_ARM_FP(pB)->Tip_x = pB->Workm.t[0] + V1.vx;
  EM38_ARM_FP(pB)->Tip_y = pB->Workm.t[1] + V1.vy;
  EM38_ARM_FP(pB)->Tip_z = pB->Workm.t[2] + V1.vz;
  Em38_arm_dir(pEm, pA, pB);
}

void Em38_arm_set(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB) {
  VECTOR V0;
  VECTOR V1;
  long Dx;
  long Dz;

  pB->Be_flg |= PBE_KEEP_WORKM;
  ApplyMatrixLV(&pA->Workm, (VECTOR *)&pB->Pos_x, &V0);
  V0.vx = pA->Workm.t[0] + V0.vx;
  V0.vy = pA->Workm.t[1] + V0.vy;
  V0.vz = pA->Workm.t[2] + V0.vz;
  V1.vx = 0;
  V1.vy = 1000;
  V1.vz = 0;
  ApplyMatrixLV(&pB->Workm, &V1, &V1);
  V1.vx = pB->Workm.t[0] + V1.vx;
  V1.vy = pB->Workm.t[1] + V1.vy;
  V1.vz = pB->Workm.t[2] + V1.vz;
  EM38_ARM_FP(pB)->Tip_x = V1.vx;
  EM38_ARM_FP(pB)->Tip_y = V1.vy;
  EM38_ARM_FP(pB)->Tip_z = V1.vz;
  Dx = V0.vx - V1.vx;
  Dz = V0.vz - V1.vz;
  if (Dx != 0) {
    EM38_ARM_FP(pB)->Dir_y = ANG_360 - ((Dx < 0) << 11) - catan((Dz << 12) / Dx);
  } else {
    EM38_ARM_FP(pB)->Dir_y = ((Dz > 0) << 11) + ANG_90;
  }
}

void Em38_arm_dir(ENEMY_WORK *pEm, PARTS_W *pA, PARTS_W *pB) {
  VECTOR V0;
  VECTOR V1;
  long Dx;
  long Dz;

  ApplyMatrixLV(&pA->Workm, (VECTOR *)&pB->Pos_x, &V0);
  V0.vx = pA->Workm.t[0] + V0.vx;
  V0.vy = pA->Workm.t[1] + V0.vy;
  V0.vz = pA->Workm.t[2] + V0.vz;
  V1.vx = 0;
  V1.vy = 1000;
  V1.vz = 0;
  ApplyMatrixLV(&pB->Workm, &V1, &V1);
  V1.vx = pB->Workm.t[0] + V1.vx;
  V1.vy = pB->Workm.t[1] + V1.vy;
  V1.vz = pB->Workm.t[2] + V1.vz;
  Dx = V0.vx - V1.vx;
  Dz = V0.vz - V1.vz;
  if (Dx != 0) {
    EM38_ARM_FP(pB)->Dir_y = ANG_360 - ((Dx < 0) << 11) - catan((Dz << 12) / Dx);
  } else {
    EM38_ARM_FP(pB)->Dir_y = ((Dz > 0) << 11) + ANG_90;
  }
}

void Em38_tentacle_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  short Spd;

  pP = pEm->pSin_parts_ptr + 22;
  Spd = 0x200;
  if (pEm->Routine_0 == RT_DAMAGE || pEm->Routine_0 == RT_DIE) {
    Spd = 0x400;
  }
  if (pEm->Routine_0 == RT_DEAD) {
    Spd = 0x40;
  }
  pP->Cdir_y += 64;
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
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
      if (Rnd() & 3) {
        MORPH_FP(pP)->Morph_no = 2;
      }
    }
  }
  Sa_parts_allmv((struct ROOT_EM *)pEm, (struct ROOT_PARTS *)pP);
}

void Em38_bleed(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  Sv.vy = 0;
  if ((pEm->Move_cnt & 0xF) == 1) {
    Sv.vx = 928 - Rnd();
    Sv.vz = 128 - Rnd();
    pP = pEm->pSin_parts_ptr + 2;
    Esp_call(ESP_BIT(2, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
  }
  if ((pEm->Move_cnt & 0xF) == 4 && Rnd() & 1) {
    Sv.vx = 928 - Rnd();
    Sv.vz = 128 - Rnd();
    pP = pEm->pSin_parts_ptr + 3;
    Esp_call(ESP_BIT(2, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
  }
  if (pEm->Routine_0 != RT_SCE) {
    if ((pEm->Move_cnt & 0xF) == 6) {
      Sv.vx = 928 - Rnd();
      Sv.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 3;
      Esp_call(ESP_BIT(2, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
    }
    if ((pEm->Move_cnt & 0xF) == 0xC && Rnd() & 1) {
      Sv.vx = 928 - Rnd();
      Sv.vz = 128 - Rnd();
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(2, 0, 0x18, ESP_BLOOD), ESP_MAG_DIR(0x1000, 0), &pP->Workm, &Sv, 0);
    }
  }
}

void Em38_head_move(ENEMY_WORK *pEm) {
  MATRIX M;
  SVECTOR R;
  uchar Tbl[8] = {4, 6, 0xFC, 0xFA, 0xFE, 0, 2, 0};
  PARTS_W *pP;
  ushort D;
  ENEMY_WORK *pPl;
  ulong Flg;
  short Dir;

  pPl = PL;
  Flg = 0;
  switch (EM38_FP(pEm)->Head_mode) {
  case 0:
    break;
  case 1:
    EM38_FP(pEm)->Head_dir = Tbl[Rnd() & 7];
    EM38_FP(pEm)->Head_mode = 2;
    EM38_FP(pEm)->Head_cnt = 0;
    EM38_FP(pEm)->Head_sign = 1;
    if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
      EM38_FP(pEm)->Head_sign = -1;
    }
  case 2:
    pP = pEm->pSin_parts_ptr + 1;
    R.vx = 0;
    R.vy = EM38_FP(pEm)->Head_sign * -((EM38_FP(pEm)->Head_cnt * EM38_FP(pEm)->Head_dir) << 3);
    R.vz = EM38_FP(pEm)->Head_sign * -((EM38_FP(pEm)->Head_cnt << 2) << 3);
    RotMatrix(&R, &M);
    if (EM38_FP(pEm)->Head_cnt++ > 2) {
      EM38_FP(pEm)->Head_mode = 3;
      EM38_FP(pEm)->Head_cnt = 16;
    }
    Flg = 1;
    break;
  case 3:
    pP = pEm->pSin_parts_ptr + 1;
    R.vx = 0;
    R.vy = EM38_FP(pEm)->Head_sign * -(EM38_FP(pEm)->Head_cnt * EM38_FP(pEm)->Head_dir);
    R.vz = EM38_FP(pEm)->Head_sign * -(EM38_FP(pEm)->Head_cnt << 2);
    RotMatrix(&R, &M);
    if (EM38_FP(pEm)->Head_cnt-- == 0) {
      EM38_FP(pEm)->Head_mode = 0;
    }
    Flg = 1;
  }
  EM38_FP(pEm)->Turn_y -= pEm->Cdir_y;
  EM38_FP(pEm)->Turn_y &= 0xFFF;
  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  D = (Dir - pEm->Cdir_y + 412) & 0xFFF;
  if (D < 824) {
    EM38_FP(pEm)->Head_aim = (Dir - pEm->Cdir_y) & 0xFFF;
    if (EM38_FP(pEm)->Head_aim > ANG_180) {
      EM38_FP(pEm)->Head_aim = ANG_360 - EM38_FP(pEm)->Head_aim;
    }
    if (EM38_FP(pEm)->Turn_y == 0) {
      EM38_FP(pEm)->Head_aim = 0;
    }
  } else {
    EM38_FP(pEm)->Head_aim = 412;
    if (D > ANG_180) {
      EM38_FP(pEm)->Head_aim = -412;
    }
    if (EM38_FP(pEm)->Turn_y == 0) {
      EM38_FP(pEm)->Head_aim = 0;
    }
  }
  D = (EM38_FP(pEm)->Head_aim - EM38_FP(pEm)->Head_turn + 8) & 0xFFF;
  if (D < 16) {
    EM38_FP(pEm)->Head_turn = EM38_FP(pEm)->Head_aim;
  } else {
    EM38_FP(pEm)->Head_turn -= 8;
    if (D <= ANG_180) {
      EM38_FP(pEm)->Head_turn += 16;
    }
  }
  if ((pEm->Type & EM38_TYPE_KIND_MASK) == 0) {
    pP = pEm->pSin_parts_ptr + 1;
    lbl_805D9280 += 0x40;
    pP->Cdir_x += EM38_FP(pEm)->Head_turn;
    RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    pP->Cdir_x -= EM38_FP(pEm)->Head_turn;
    pP = pEm->pSin_parts_ptr + 2;
    pP->Cdir_y += EM38_FP(pEm)->Head_turn >> 1;
    RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
    pP->Cdir_y -= EM38_FP(pEm)->Head_turn >> 1;
  }
  if (Flg) {
    pP = pEm->pSin_parts_ptr + 1;
    MulMatrix((MATRIX *)pP->M, &M);
  }
}

void Em38_set_blood(ENEMY_WORK *pEm) {
  MATRIX M;
  SVECTOR Pos;
  SVECTOR Rot;
  long Unk;
  PARTS_W *pP;
  short Dir;

  Unk = 0;
  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
  if (!(pEm->Damage_flg & (DMGF_FREEZE | DMGF_ACID))) {
    if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
      pP = pEm->pSin_parts_ptr + 1;
      Pos.vx = 1400;
      Pos.vy = 500;
      Pos.vz = 0;
      Rot.vx = 0;
      Rot.vy = Dir;
      Rot.vz = 0;
      RotMatrix(&Rot, &M);
      ApplyMatrixSV(&M, &Pos, &Pos);
      Pos.vx += pP->Workm.t[0];
      Pos.vy += pP->Workm.t[1];
      Pos.vz += pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x2000, 0), (MATRIX *)&IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), (MATRIX *)&IDMATRIX, &Pos, 0);
    } else {
      pP = pEm->pSin_parts_ptr + 1;
      Pos.vx = 1400;
      Pos.vy = -700;
      Pos.vz = 0;
      Rot.vx = 0;
      Rot.vy = Dir;
      Rot.vz = 0;
      RotMatrix(&Rot, &M);
      ApplyMatrixSV(&M, &Pos, &Pos);
      Pos.vx += pP->Workm.t[0];
      Pos.vy += pP->Workm.t[1];
      Pos.vz += pP->Workm.t[2];
      Esp_call(ESP_BIT(0, 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x2000, 0), (MATRIX *)&IDMATRIX, &Pos, 0);
      Esp_call(ESP_BIT(0, 0, 7, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1800, Rnd() << 4), (MATRIX *)&IDMATRIX, &Pos, 0);
    }
  }
}

void Em38_dm_acid(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;

  pEm->Be_flg |= BE_COAT;
  pEm->Status_flg |= ACT_COATED;
  Sv.vy = 0;
  Sv.vx = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - pEm->Cdir_y + 0x100;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  Sv.vx = 3834;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pEm->Coat_x);
  pEm->Coat_type = 0x230;
  pP = pEm->pSin_parts_ptr + 20;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
  }
  pP = pEm->pSin_parts_ptr + 2;
  Sv.vx = 400;
  Sv.vy = -400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr + 9;
  Sv.vx = 0;
  Sv.vy = 400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0x1C, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr;
  pP->Be_flg2 |= BE2_COAT_LIT;
  pP = pEm->pSin_parts_ptr + 2;
  pP->Be_flg2 |= BE2_COAT_LIT;
}

void Em38_dm_fire(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  pEm->Status_flg |= ACT_BURNING;
  pP = pEm->pSin_parts_ptr + 20;
  Esp_call(ESP_BIT(0, 0, 0xB, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
  Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0xA00, 0), &pP->Workm, 0, 0);
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
  }
  pP = pEm->pSin_parts_ptr + 2;
  Sv.vx = 400;
  Sv.vy = -400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0xB, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x1800, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr + 9;
  Sv.vx = 0;
  Sv.vy = 400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0xB, ESP_FIRE), ESP_MAG_DIR((Rnd() << 4) + 0x2000, 0), &pP->Workm, &Sv, 0);
}

void Em38_dm_freeze(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;

  pEm->Be_flg |= BE_COAT;
  pEm->Status_flg |= ACT_COATED;
  Sv.vy = 0;
  Sv.vx = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - pEm->Cdir_y + 0x100;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  Sv.vx = 0xF00;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pEm->Coat_x);
  pEm->Coat_type = 0x40;
  pP = pEm->pSin_parts_ptr + 20;
  Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, 0, 0);
  if ((pEm->Damage_flg & DMGF_ZONE_MASK) == DMGF_ZONE_LOW) {
  }
  pP = pEm->pSin_parts_ptr + 2;
  Sv.vx = 400;
  Sv.vy = -400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr + 9;
  Sv.vx = 0;
  Sv.vy = 400;
  Sv.vz = 0;
  Esp_call(ESP_BIT(0, 0, 0x18, ESP_SMOKE), ESP_MAG_DIR((Rnd() << 4) + 0x1000, 0), &pP->Workm, &Sv, 0);
  pP = pEm->pSin_parts_ptr;
  pP->Be_flg2 |= BE2_COAT_LIT;
  pP = pEm->pSin_parts_ptr + 2;
  pP->Be_flg2 |= BE2_COAT_LIT;
}

void Em38_puff_set(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  MATRIX M;
  SVECTOR R;
  SVECTOR B;
  SVECTOR A;
  short Dir;

  switch (EM38_FP(pEm)->Spray_no) {
  case 0:
    break;
  case 1:
    EM38_FP(pEm)->Spray_no = 2;
    EM38_FP(pEm)->Spray_cnt = 0;
    EM38_FP(pEm)->Spray_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
  case 2:
    R.vx = 0;
    Dir = R.vy = EM38_FP(pEm)->Spray_dir;
    R.vz = 0;
    RotMatrix(&R, &M);
    R.vx = EM38_FP(pEm)->Spray_cnt * -120;
    R.vy = -600;
    ApplyMatrixSV(&M, &R, &B);
    R.vx = -120;
    R.vy = -600;
    R.vz = 0;
    ApplyMatrixSV(&M, &R, &A);
    pP = &pEm->pSin_parts_ptr[1];
    R.vx = pP->Workm.t[0] + B.vx;
    R.vy = pP->Workm.t[1] + B.vy;
    R.vz = pP->Workm.t[2] + B.vz;
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 70 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + A.vx + 0x80 - Rnd();
    R.vz = pP->Workm.t[2] + B.vz + A.vz + 0x80 - Rnd();
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 70 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt == 1;
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + (A.vx << 1);
    R.vz = pP->Workm.t[2] + B.vz + (A.vz << 1);
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + A.vx * 3 + 0x80 - Rnd();
    R.vz = pP->Workm.t[2] + B.vz + A.vz * 3 + 0x80 - Rnd();
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + (A.vx << 2);
    R.vz = pP->Workm.t[2] + B.vz + (A.vz << 2);
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + A.vx * 5 + 0x80 - Rnd();
    R.vz = pP->Workm.t[2] + B.vz + A.vz * 5 + 0x80 - Rnd();
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + A.vx * 6;
    R.vz = pP->Workm.t[2] + B.vz + A.vz * 6;
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    EM38_FP(pEm)->Spray_cnt++;
    R.vx = pP->Workm.t[0] + B.vx + A.vx * 7 + 0x80 - Rnd();
    R.vz = pP->Workm.t[2] + B.vz + A.vz * 7 + 0x80 - Rnd();
    Esp_call(0x1900, (0x1280 - EM38_FP(pEm)->Spray_cnt * 128 - Rnd()) << 16, &IDMATRIX, &R, 0);
    if (EM38_FP(pEm)->Spray_cnt++ > 16) {
      EM38_FP(pEm)->Spray_no = 0;
    }
  }
}

void Em38_pod_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pB;
  ulong i;
  SVECTOR V;

  pP = pEm->pSin_parts_ptr + 27;
  pB = pEm->pSin_parts_ptr + 1;
  i = 4;
  do {
    switch (EM38_POD_FP(pP)->Step) {
    case 0:
      break;
    case 1:
      pP->Be_flg2 |= BE2_BOMB;
      pP->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP)->V0_x = 0;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 0;
      BOMB_FP(pP)->V0_y = 0;
      BOMB_FP(pP)->G = 3;
      BOMB_FP(pP)->Gxz = 0;
      pP->Poly_rgb = 0x808080;
      EM38_POD_FP(pP)->Step = 2;
      EM38_POD_FP(pP)->Timer = 90;
      V.vx = pP[-4].Pos_x;
      V.vy = pP[-4].Pos_y;
      V.vz = pP[-4].Pos_z;
      Esp_call(ESP_BIT(2, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, 0), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(1, 0, 2, ESP_BLOOD), ESP_MAG_DIR(0x2000, ANG_180), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xB, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pB->Workm, &V, 0);
      Esp_call(ESP_BIT(0, 0, 0xF, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pB->Workm, &V, 0);
      pP -= 4;
      if (EM38_POD_FP(pP)->Step == 0) {
        EM38_POD_FP(pP)->Step = 1;
      }
      pP += 4;
      break;
    case 2:
      if ((EM38_POD_FP(pP)->Timer)-- == 0) {
        EM38_POD_FP(pP)->Step = 3;
      }
      break;
    case 3:
      EM38_POD_FP(pP)->Step = 4;
      pP->Poly_rgb = 0;
      if ((pEm->Type & EM38_TYPE_KIND_MASK) == 0) {
        pP->Be_flg2 &= ~BE2_BOMB;
        pP->Be_flg |= PBE_ACTIVE;
        pP->Be_flg &= ~PBE_KEEP_WORKM;
        V.vx = pP[-4].Pos_x;
        V.vy = pP[-4].Pos_y;
        V.vz = pP[-4].Pos_z;
        Esp_call(ESP_BIT(0, 0, 0x19, ESP_SMOKE), ESP_MAG_DIR(0x1800, 0), &pB->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 0x2D, ESP_SMOKE), ESP_MAG_DIR(0x1400, Rnd() << 4), &pB->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 0x2D, ESP_SMOKE), ESP_MAG_DIR(0x1400, Rnd() << 4), &pB->Workm, &V, 0);
        Esp_call(ESP_BIT(0, 0, 0x2D, ESP_SMOKE), ESP_MAG_DIR(0x1400, Rnd() << 4), &pB->Workm, &V, 0);
        EM38_POD_FP(pP)->Timer = 0;
      }
    case 4:
      pP->Poly_rgb += 0x10101;
      if (pP->Poly_rgb == 0x808080) {
        EM38_POD_FP(pP)->Step = 0;
        Snd_se_enem(12, pEm);
      }
      (EM38_POD_FP(pP)->Timer)++;
      if ((EM38_POD_FP(pP)->Timer & 3) == 0 && EM38_POD_FP(pP)->Timer < 15) {
        V.vx = pP[-4].Pos_x;
        V.vy = pP[-4].Pos_y;
        V.vz = pP[-4].Pos_z;
        Esp_call(ESP_BIT(0, 0, 0x2D, ESP_SMOKE), ESP_MAG_DIR(0x1400, Rnd() << 4), &pB->Workm, &V, 0);
      }
    }
    pP++;
  } while (--i != 0);
}

void Em38_worm_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ENEMY_WORK *pPl;
  ulong i;
  short Dir;
  MATRIX M;
  SVECTOR V;
  SVECTOR R;

  pPl = PL;
  pP = pEm->pSin_parts_ptr + 23;
  i = 4;
  do {
    switch (EM38_POD_FP(pP)->Step) {
    case 0:
      pP->Cdir_y += 32;
      pP->Cdir_z += 16;
      RotMatrix((SVECTOR *)&pP->Cdir_x, (MATRIX *)pP->M);
      break;
    case 1:
      EM38_POD_FP(pP)->Spd_y = -200;
      EM38_POD_FP(pP)->Step = 2;
      pP->Be_flg |= (PBE_KEEP_WORKM | PBE_SCALE);
      pP->Size_x = 0x1C00;
      pP->Size_y = 0x1C00;
      pP->Size_z = 0x1C00;
      V.vx = 250;
      V.vy = 0;
      V.vz = 0;
      Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
      R.vx = 0;
      R.vy = Dir;
      R.vz = 0;
      RotMatrix(&R, &M);
      ApplyMatrixSV(&M, &V, &V);
      EM38_POD_FP(pP)->Spd_x = V.vx;
      EM38_POD_FP(pP)->Spd_z = V.vz;
      EM38_POD_FP(pP)->unkB0 = 0;
      EM38_POD_FP(pP)->Timer = 0;
      if (pEm->Type & EM38_TYPE_CRAWL) {
        EM38_POD_FP(pP)->Step = 5;
        break;
      }
    case 2:
      pP->Workm.t[1] += EM38_POD_FP(pP)->Spd_y;
      EM38_POD_FP(pP)->Spd_y += 30;
      if (pP->Workm.t[1] > -100) {
        pP->Workm.t[1] = -100;
        EM38_POD_FP(pP)->Step = 3;
        Snd_se_enem(15, pEm);
      }
      pP->Workm.t[0] += EM38_POD_FP(pP)->Spd_x;
      pP->Workm.t[2] += EM38_POD_FP(pP)->Spd_z;
      if (Sca_get_ground((VECTOR *)pP->Workm.t, 1, 0x2000, 0)) {
        pP->Workm.t[0] -= EM38_POD_FP(pP)->Spd_x;
        pP->Workm.t[2] -= EM38_POD_FP(pP)->Spd_z;
        EM38_POD_FP(pP)->Spd_x = 0;
        EM38_POD_FP(pP)->Spd_z = 0;
      }
      EM38_POD_FP(pP)->Timer++;
      if (EM38_POD_FP(pP)->Timer & 1) {
        Esp_call(ESP_BIT((uchar)(((Rnd() & 1) + 1) & 0xF), 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1400, 0),
                    &pP->Workm, 0, 0);
      }
      R.vx = 0;
      R.vy = 32;
      R.vz = 16;
      RotMatrix(&R, &M);
      MulMatrix(&pP->Workm, &M);
      if ((EM38_POD_FP(pP)->Timer & 15) <= 7) {
        pP->Size_x -= 0x100;
        pP->Size_y -= 0x100;
        pP->Size_z -= 0x100;
      } else {
        pP->Size_x += 0x100;
        pP->Size_y += 0x100;
        pP->Size_z += 0x100;
      }
      break;
    case 3:
      EM38_POD_FP(pP)->Step = 4;
      EM38_POD_FP(pP)->Timer = 30;
    case 4:
      if (EM38_POD_FP(pP)->Timer-- == 0) {
        EM38_POD_FP(pP)->Step = 5;
        Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
        Esp_call(ESP_BIT(0, 0, 0x12, 0x40), ESP_MAG_DIR(0x1000, Rnd() << 4), &pP->Workm, 0, 0);
        Snd_se_enem(12, pEm);
      }
      if ((EM38_POD_FP(pP)->Timer & 7) == 0) {
        Esp_call(ESP_BIT((uchar)(((Rnd() & 1) + 1) & 0xF), 0, 0x19, ESP_BLOOD), ESP_MAG_DIR((Rnd() << 1) + 0x1000, 0),
                    &pP->Workm, 0, 0);
      }
      if (EM38_POD_FP(pP)->Spd_x || EM38_POD_FP(pP)->Spd_z) {
        R.vx = 0;
        R.vy = 96;
        R.vz = 32;
        RotMatrix(&R, &M);
        MulMatrix(&pP->Workm, &M);
      }
      EM38_POD_FP(pP)->Spd_x -= EM38_POD_FP(pP)->Spd_x >> 3;
      EM38_POD_FP(pP)->Spd_z -= EM38_POD_FP(pP)->Spd_z >> 3;
      pP->Workm.t[0] += EM38_POD_FP(pP)->Spd_x;
      pP->Workm.t[2] += EM38_POD_FP(pP)->Spd_z;
      if (Sca_get_ground((VECTOR *)pP->Workm.t, 1, 0x2000, 0)) {
        pP->Workm.t[0] -= EM38_POD_FP(pP)->Spd_x;
        pP->Workm.t[2] -= EM38_POD_FP(pP)->Spd_z;
        EM38_POD_FP(pP)->Spd_x = 0;
        EM38_POD_FP(pP)->Spd_z = 0;
      }
      if ((EM38_POD_FP(pP)->Timer & 15) <= 7) {
        pP->Size_x -= 0x100;
        pP->Size_y -= 0x100;
        pP->Size_z -= 0x100;
      } else {
        pP->Size_x += 0x100;
        pP->Size_y += 0x100;
        pP->Size_z += 0x100;
      }
      break;
    case 5:
      EM38_POD_FP(pP)->Step = 0;
      pP->Be_flg &= ~(PBE_KEEP_WORKM | PBE_SCALE);
      pP->Poly_rgb = 0x808080;
      pP->Be_flg &= ~PBE_ACTIVE;
      if ((pEm->Type & EM38_TYPE_KIND_MASK) == 0) {
        pP->Be_flg2 &= ~BE2_BOMB;
        pP->Be_flg |= PBE_ACTIVE;
      }
    }
    pP++;
  } while (--i != 0);
}

#undef PS

void Em38_part_scale(ENEMY_WORK *pEm, PARTS_W *pP, long Scale) {
  long No;
  uchar *pKan;

  No = pP->Parts_no;
  pKan = (uchar *)pEm->pKan_t_ptr + 8;
  pKan += No * 3 * 2;
  pP->Pos_x = (Scale * (short)Get_le16(pKan)) >> 12;
  pP->Pos_y = (Scale * (short)Get_le16(pKan + 2)) >> 12;
  pP->Pos_z = (Scale * (short)Get_le16(pKan + 4)) >> 12;
}
