#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "game_data.h"
#include "sys_flg.h"
#include "esp.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "misc_bgm.h"
#include "sca.h"
#include "mojidisp.h"
#include "root_ck.h"
#include "sub_limb.h"
#include "spl_auto.h"
#include "spl_sce.h"
#include "spl.h"
#include "player.h"
#include "item_id.h"
#include "em_id.h"

/* Sub player AI: the partner following the player. */

/* The partner's Type at RT_MOVE: where the nearest enemies are (Spl_em_pos_ck). 0 none, 1-8 in front or behind,
 * odd when one is within 3000 (NEAR); BOTH: some in front and some behind */
#define AIDA_TYPE_MASK 0xF
#define AIDA_TYPE_NEAR_BOTH 9
#define AIDA_TYPE_FAR_BOTH 10
#define AIDA_TYPE_NEMESIS 11 /* the nearest enemy is Nemesis */
#define AIDA_TYPE_STAY 15    /* does not follow the player: Brad in rooms 105 and 107 */

/* The motion word of the upper body (layout as Move_no..Mplay_flg). */
#define SUB_MOTION_W(pEm) (*(ulong *)&(pEm)->Limb_no)
/* A long at an offset of ENEMY_WORK. */
#define EM_W(pEm, ofs) (*(ulong *)((uchar *)(pEm) + (ofs)))

void Aida_Move_type00(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type01(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type02(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type03(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type04(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type05(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type06(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type07(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type08(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type09(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type0a(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type0b(ENEMY_WORK *, ulong, ulong);
void Aida_Move_type0c(ENEMY_WORK *, ulong, ulong);
void Aida_at00_pl_t0(ENEMY_WORK *, ulong);
void Aida_at00_pl_t1(ENEMY_WORK *, ulong);
void Aida_at00_pl_t2(void);
void Aida_at00_pl_t3(void);
void Aida_at00_spl_t0(ENEMY_WORK *, ulong);
void Aida_at00_spl_t1(ENEMY_WORK *, ulong);
void Aida_at00_spl_t2(void);
void Aida_at00_spl_t3(void);
void Aida_at01_t0(ENEMY_WORK *);
void Aida_at01_t1(ENEMY_WORK *, ulong);
void Aida_at01_t2(void);
void Aida_at01_t3(void);
void Aida_at05_t3(ENEMY_WORK *);
void Aida_mv00(ENEMY_WORK *, ulong, ulong);
void Aida_mv00_br(ENEMY_WORK *);
void Aida_mv00_br_1(ENEMY_WORK *);
void Aida_mv00_br_2(ENEMY_WORK *);
void Aida_mv00_br_3(ENEMY_WORK *);
void Aida_mv01(ENEMY_WORK *, ulong, ulong);
void Aida_mv01_br(ENEMY_WORK *);
void Aida_mv01_br_1(ENEMY_WORK *);
void Aida_mv01_br_2(ENEMY_WORK *);
void Aida_mv02(ENEMY_WORK *, ulong, ulong);
void Aida_mv02_br(ENEMY_WORK *);
void Aida_mv02_br_1(ENEMY_WORK *);
void Aida_mv02_br_2(ENEMY_WORK *);
void Aida_mv03(ENEMY_WORK *, ulong, ulong);
void Aida_mv03_br(ENEMY_WORK *);
void Aida_mv04(ENEMY_WORK *, ulong, ulong);
void Aida_mv04_br(ENEMY_WORK *);
void Aida_mv05(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_br(ENEMY_WORK *);
void Aida_mv05_w1_t0(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t0_br(void);
void Aida_mv05_w1_t1(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t1_br(ENEMY_WORK *);
void Aida_mv05_w1_t2(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t2_br(void);
void Aida_mv05_w1_t3(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t3_br(void);
void Aida_mv05_w1_t4(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t4_br(void);
void Aida_mv05_w1_t5(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t5_br(void);
void Aida_mv05_w1_t6(ENEMY_WORK *, ulong, ulong);
void Aida_mv05_w1_t6_br(void);
void Aida_mv06(ENEMY_WORK *, ulong, ulong);
void Aida_mv06_br(void);
void Aida_mv07(ENEMY_WORK *pEm, ulong a, ulong b);
void Aida_mv07_br(void);
void Aida_mv08(ENEMY_WORK *, ulong, ulong);
void Aida_mv08_br(void);
void Aida_mv09(ENEMY_WORK *, ulong, ulong);
void Aida_mv09_br(void);
void Aida_mv0a(void);
void Aida_mv0a_br(void);
void Aida_mv0b_br(ENEMY_WORK *);
void Aida_mv0b_br_1(ENEMY_WORK *);
void Aida_mv0b_br_2(ENEMY_WORK *);
void Aida_mv0c_br(ENEMY_WORK *);
void Aida_mv0c_br_1(ENEMY_WORK *);
void Aida_mv0d_br(ENEMY_WORK *);
void Aida_mv0e_br(ENEMY_WORK *);
void Aida_mv0f_br(ENEMY_WORK *);
void Aida_mv10(ENEMY_WORK *, ulong, ulong);
void Aida_mv10_br(void);
void Aida_mv11(ENEMY_WORK *, ulong, ulong);
void Aida_mv11_br(ENEMY_WORK *);
void Aida_mv12(ENEMY_WORK *, ulong, ulong);
void Aida_mv12_br(ENEMY_WORK *);
void Aida_mv13(ENEMY_WORK *, ulong, ulong);
void Aida_mv13_br(ENEMY_WORK *);
void Aida_mv05_w1(ENEMY_WORK *, ulong, ulong);
void Em_parent_routine_set(ENEMY_WORK *);
void Spl_dam00(ENEMY_WORK *, ulong, ulong);
void Spl_dam01(ENEMY_WORK *, ulong, ulong);
void Spl_dam02(ENEMY_WORK *, ulong, ulong);
void Spl_dam03(ENEMY_WORK *, ulong, ulong);
void Spl_die00(ENEMY_WORK *, ulong, ulong);
void Aida_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
ENEMY_WORK *Spl_em_cdir_ck(ENEMY_WORK *pEm);
ENEMY_WORK *Spl_pllock_get(ENEMY_WORK *pEm, ENEMY_WORK *pYo);

ulong Spl_soba_pos_set(short X, short Dir0, short Dir1, SVECTOR *pPos);
void Spl_enemy_ck(ENEMY_WORK *);
ulong Spl_em_pos_ck(ENEMY_WORK *, ulong);
void Spl_Auto(ENEMY_WORK *, ulong, ulong);
void Spl_Root_ck_sys(ENEMY_WORK *);
void Spl_Damage(ENEMY_WORK *);
void Spl_Die(ENEMY_WORK *);
void Spl_Dead(ENEMY_WORK *);
ulong Spl_life_down(long, ulong);
void Spl_fire_handgun(ENEMY_WORK *);
void Spl_fire_rifle(ENEMY_WORK *);

short Spl_r_pos[2][6] = {{1000, 1300, -1300, 800, 1920, 1920}, {700, 1100, -1100, 600, 2176, 1920}};

void (*Aida_Move_type[16])() = {
  Aida_Move_type00, Aida_Move_type01, Aida_Move_type02, Aida_Move_type03, Aida_Move_type04, Aida_Move_type05,
  Aida_Move_type06, Aida_Move_type07, Aida_Move_type08, Aida_Move_type09, Aida_Move_type0a, Aida_Move_type0b,
  Aida_Move_type00, Aida_Move_type00, Aida_Move_type00, Aida_Move_type0c
};

uchar Aida_St_pos[16] = {0, 0, 0, 2, 2, 0, 0, 2, 2, 2, 2, 0, 0, 0, 0, 0};

void (*Aida_mv_br_type00[20])() = {
  Aida_mv00_br, Aida_mv01_br_1, Aida_mv02_br_1, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br_1, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_type00[20])() = {
  Aida_mv00, Aida_mv01, Aida_mv02, Aida_mv03, Aida_mv04, Aida_mv05, Aida_mv06, Aida_mv07, Aida_mv08,
  Aida_mv09, Aida_mv0a, Aida_mv04, Aida_mv03, Aida_mv04, Aida_mv03, Aida_mv02, Aida_mv10, Aida_mv11,
  Aida_mv12, Aida_mv13
};

void (*Aida_mv_br_type01[20])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type02[20])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type03[20])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type04[20])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type05[20])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type06[20])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type07[20])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type08[20])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type09[20])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type0a[20])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type0b[20])() = {
  Aida_mv00_br_2, Aida_mv01_br_2, Aida_mv02_br_2, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_2, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

void (*Aida_mv_br_type0c[20])() = {
  Aida_mv00_br_3, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br,
  Aida_mv0e_br, Aida_mv0f_br, Aida_mv10_br, Aida_mv11_br, Aida_mv12_br, Aida_mv13_br
};

uchar E_A_at_tbl[96] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

void (*Aida_em_at00_pl[4])() = {
  Aida_at00_pl_t0, Aida_at00_pl_t1, Aida_at00_pl_t2, Aida_at00_pl_t3
};

void (*Aida_em_at00_spl[4])() = {
  Aida_at00_spl_t0, Aida_at00_spl_t1, Aida_at00_spl_t2, Aida_at00_spl_t3
};

void (*Aida_em_at01[4])() = {
  Aida_at01_t0, Aida_at01_t1, Aida_at01_t2, Aida_at01_t3
};

void (*Aida_mv05_w1_br_tbl[7])() = {
  Aida_mv05_w1_t0_br, Aida_mv05_w1_t1_br, Aida_mv05_w1_t2_br, Aida_mv05_w1_t3_br, Aida_mv05_w1_t4_br,
  Aida_mv05_w1_t5_br, Aida_mv05_w1_t6_br
};

void (*Aida_mv05_w1_tbl[7])() = {
  Aida_mv05_w1_t0, Aida_mv05_w1_t1, Aida_mv05_w1_t2, Aida_mv05_w1_t3, Aida_mv05_w1_t4, Aida_mv05_w1_t5,
  Aida_mv05_w1_t6
};

void (*Aida_em_at05[4])() = {
  Em_parent_routine_set, Em_parent_routine_set, Em_parent_routine_set, Aida_at05_t3
};

uchar Spl_pos_ck_timer[1] = {15};
void (*Spl_die_tbl[1])() = {Spl_die00};

ENEMY_WORK *pSpl_near_em[4];
short Em_dir[4]; /* direction to each pSpl_near_em */
ushort Em_l[3]; /* distance to each pSpl_near_em */
uchar Spl_aim_dir; /* 0 level, 2 down */
uchar Spl_life_lv; /* danger level: 0 fine, 1 caution, 2 danger */

void Spl_Auto(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (SPL_FP(pEm)->Wait_timer) {
    SPL_FP(pEm)->Wait_timer--;
  }
  Aida_move(pEm, Kan, Seq);
}

void Spl_Root_ck_sys(ENEMY_WORK *pEm) {
  VECTOR Tv0;
  SVECTOR Sv0;
  long Dx;
  long Dz;
  ulong Type;
  ENEMY_WORK *pPl;

  Type = 0;
  pPl = PL;
  if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
    Tv0.vx = pEm->Sce_free2;
    Tv0.vz = pEm->Sce_free3;
    Tv0.vy = 0;
    Root_ck(pEm, &Tv0, 0, 0);
    return;
  }
  switch (SPL_FP(pEm)->Move_flg & MOVEF_ST_POS_MASK) {
    case 0:
      Spl_soba_pos_set(Spl_r_pos[Type][0], Spl_r_pos[Type][1], Spl_r_pos[Type][2], &Sv0);
      SPL_FP(pEm)->Dest_x = Tv0.vx = Sv0.vx;
      Tv0.vy = Sv0.vy;
      SPL_FP(pEm)->Dest_z = Tv0.vz = Sv0.vz;
      break;
    case 1:
      Tv0.vx = SPL_FP(pEm)->Dest_x;
      Tv0.vy = 0;
      Tv0.vz = SPL_FP(pEm)->Dest_z;
      break;
    case 2:
      Spl_soba_pos_set(Spl_r_pos[Type][3], Spl_r_pos[Type][4], Spl_r_pos[Type][5], &Sv0);
      SPL_FP(pEm)->Dest_x = Tv0.vx = Sv0.vx;
      Tv0.vy = Sv0.vy;
      SPL_FP(pEm)->Dest_z = Tv0.vz = Sv0.vz;
      break;
  }
  if (Guide_check(Tv0.vx, Tv0.vz, Tv0.vy / -1800) == 0xff) {
    SPL_FP(pEm)->Dest_x = pPl->Pos_x;
    SPL_FP(pEm)->Dest_z = pPl->Pos_z;
    Tv0.vx = pPl->Pos_x;
    Tv0.vy = pPl->Pos_y;
    Tv0.vz = pPl->Pos_z;
  }
  Root_ck(pEm, &Tv0, 0, 0);
  EM_W(pEm, 0x114) = (ulong)pPl;
  Dx = (pEm->Pos_x - SPL_FP(pEm)->Dest_x) >> 1;
  Dz = (pEm->Pos_z - SPL_FP(pEm)->Dest_z) >> 1;
  SPL_FP(pEm)->Dest_ll = SquareRoot0(Dx * Dx + Dz * Dz) << 1;
}

void Aida_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Type;

  Spl_enemy_ck(pEm);
  if (Spl_pos_ck_timer[0] == 0 && (pEm->Type & AIDA_TYPE_MASK) <= AIDA_TYPE_FAR_BOTH) {
    Type = pEm->Type & AIDA_TYPE_MASK;
    pEm->Type &= 0xFFFF & ~TYPE_KIND_MASK;
    pEm->Type |= Spl_em_pos_ck(pEm, 3000);
    SPL_FP(pEm)->Move_flg &= ~MOVEF_TYPE_CHANGED;
    if (Type != (pEm->Type & AIDA_TYPE_MASK)) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_ST_POS_MASK;
      SPL_FP(pEm)->Move_flg |= Aida_St_pos[pEm->Type & AIDA_TYPE_MASK];
      SPL_FP(pEm)->Move_flg |= MOVEF_TYPE_CHANGED;
    }
    Spl_pos_ck_timer[0] = 15;
  } else {
    Spl_pos_ck_timer[0]--;
  }
  if (pSpl_near_em[0] && pSpl_near_em[0]->Id == EM_TUISEKI) {
    pEm->Type &= 0xFFFF & ~AIDA_TYPE_MASK;
    pEm->Type |= AIDA_TYPE_NEMESIS;
    pEm->pEnemy_neck = pSpl_near_em[0];
  }
  if ((pEm->Type & AIDA_TYPE_MASK) == AIDA_TYPE_NEMESIS && pSpl_near_em[0] == 0) {
    pEm->Type &= 0xFFFF & ~AIDA_TYPE_MASK;
  }
  (*Aida_Move_type[pEm->Type & AIDA_TYPE_MASK])(pEm, Kan, Seq);
}

void Aida_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type00[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type01[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type02[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type03[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type04[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type05[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type06[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type07[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type08[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type09[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type0a[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type0b[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type0c[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_at00_pl_t0(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (!SPL_FP(pEm)->Wait_timer) {
    if ((Type & AIDA_TYPE_MASK) == AIDA_TYPE_FAR_BOTH) {
      pTa = Spl_em_cdir_ck(pEm);
      if (pTa && (pTa->Life < 0 || (pTa->Type & TYPE_NO_TARGET))) {
        pTa = Spl_pllock_get(pEm, pTa);
      }
    }
    if (pTa) {
      if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
        pEm->pEnemy_ptr = pTa;
        Spl_aim_dir = 0;
      } else if (pTa->Life >= 0 && (pTa->Type & EM10_TYPE_CRAWL) && (pTa->Type & TYPE_NO_TARGET)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
        pEm->pEnemy_ptr = pTa;
        Spl_aim_dir = 2;
      }
    }
  }
}

void Aida_at00_spl_t0(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (!SPL_FP(pEm)->Wait_timer) {
    if (pTa) {
      if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
        pEm->pEnemy_ptr = pTa;
        Spl_aim_dir = 0;
        return;
      } else if (pTa->Life >= 0 && (pTa->Type & EM10_TYPE_CRAWL) && (pTa->Type & TYPE_NO_TARGET)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
        pEm->pEnemy_ptr = pTa;
        Spl_aim_dir = 2;
      }
    }
    pTa = pSpl_near_em[1];
    L = Em_l[1];
    if (pTa && pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 3000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Spl_aim_dir = 0;
      return;
    }
  }
}

void Aida_at00_pl_t1(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  short Dy;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((Type & AIDA_TYPE_MASK) == AIDA_TYPE_FAR_BOTH) {
    pTa = Spl_em_cdir_ck(pEm);
    if (pTa) {
      if (pTa->Life < 0) {
        pTa = Spl_pllock_get(pEm, pTa);
      }
    }
  }
  if (!pTa) {
    return;
  }
  Dy = pTa->Pos_y - pEm->Pos_y;
  if (pTa->Life >= 0 && L < 1500 && Dy > -5000 && Dy < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    if (Dy < -2000 && Dy > -5000) {
    }
    if (Dy < 2000 && Dy > -500) {
    }
    return;
  }
}

void Aida_at00_spl_t1(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  short Dy;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (pTa) {
    Dy = pTa->Pos_y - pEm->Pos_y;
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && Dy > -5000 && Dy < 2000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Dy = pTa->Pos_y - pEm->Pos_y;
      if (Dy < -2000 && Dy > -5000) {
      }
      if (Dy < 2000 && Dy > -500) {
      }
      return;
    }
  }
  pTa = pSpl_near_em[1];
  L = Em_l[1];
  if (pTa) {
    Dy = pTa->Pos_y - pEm->Pos_y;
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 2000 && Dy > -5000 && Dy < 2000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      if (Dy < -2000 && Dy > -5000) {
      }
      if (Dy < 2000 && Dy > -500) {
      }
      return;
    }
  }
}

void Aida_at00_pl_t2(void) {
}

void Aida_at00_spl_t2(void) {
}

void Aida_at00_pl_t3(void) {
}

void Aida_at00_spl_t3(void) {
}

void Aida_mv00_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;
  ulong Flg;
  long Ck;

  if (!pEm->Routine_2) {
    Ck = pEm->Life;
    Spl_life_lv = 0;
    if (Ck <= 100) {
      Spl_life_lv = 1;
    }
    if (pEm->Status_flg & ACT_POISON) {
      Spl_life_lv = 1;
    }
    if (Ck <= 20) {
      Spl_life_lv = 2;
    }
  }
  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (pTa && (G.Room_player_flg & ROOM_PL_SHOT)) {
    (*Aida_em_at00_pl[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  Flg = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, ANG_90);
  if (SPL_FP(pEm)->Move_flg & MOVEF_TYPE_CHANGED) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if ((pEm->Type & AIDA_TYPE_MASK) == AIDA_TYPE_FAR_BOTH && SPL_FP(pEm)->Dest_ll > 500) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if (PL->Damage_cnt) {
    SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
    if (!pTa) {
      if (Goto00_ck(pEm, 0, 0, 1) < 0) {
        SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
      }
    } else if (Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1) < 0) {
      SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
    }
  }
  if (SPL_FP(pEm)->Dest_ll > 3000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 6000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    return;
  }
  if ((long)pEm->L_pl < 4000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL) &&
      !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, ANG_45)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
  if ((long)pEm->L_pl < 1000 && PL->Routine_1 == PL_MV_WALK && !Cdir_ck2(pEm, PL) &&
      !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, ANG_45)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
}

void Aida_mv00_br_1(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong Unused = Em_l[0];
  ulong Ck;
  long Life;

  if (!pEm->Routine_2) {
    Life = pEm->Life;
    Spl_life_lv = 0;
    if (Life <= 100) {
      Spl_life_lv = 1;
    }
    if (pEm->Status_flg & ACT_POISON) {
      Spl_life_lv = 1;
    }
    if (Life <= 20) {
      Spl_life_lv = 2;
    }
  }
  if (pTa) {
    (*Aida_em_at00_spl[E_A_at_tbl[pTa->Id - 0x10]])(pEm, pEm->Type);
  }
  Ck = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, ANG_90);
  if (SPL_FP(pEm)->Dest_ll > 3000) {
    if (!Ck) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 6000) {
    if (!Ck) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    return;
  }
}

void Aida_mv00_br_2(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];
  ulong Ck;
  long Life;

  if (!pEm->Routine_2) {
    Life = pEm->Life;
    Spl_life_lv = 0;
    if (Life <= 100) {
      Spl_life_lv = 1;
    }
    if (pEm->Status_flg & ACT_POISON) {
      Spl_life_lv = 1;
    }
    if (Life <= 20) {
      Spl_life_lv = 2;
    }
  }
  if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    pEm->pEnemy_ptr = pTa;
    return;
  }
  if (G.Room_enemy_flg & (ROOM_EM34_AIM | ROOM_EM34_SHOT)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_AVOID, 0, 0);
    SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
    if (G.Room_enemy_flg & ROOM_EM34_AIM) {
      SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
    }
    pEm->Timer0 = 20;
    pEm->Timer3 = 0;
    return;
  }
  if (pTa) {
    if (L < 2500 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_AVOID, 0, 0);
      SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
      if (Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1) < 0) {
        SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
      }
      pEm->Timer0 = 20;
      pEm->Timer3 = 0;
      return;
    }
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Spl_aim_dir = 0;
      return;
    }
  }
  Ck = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, ANG_90);
  if (SPL_FP(pEm)->Dest_ll > 1500) {
    if (!Ck) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    return;
  }
}

void Aida_mv00_br_3(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong Unused = Em_l[0];
  long Life;

  if (!pEm->Routine_2) {
    Life = pEm->Life;
    Spl_life_lv = 0;
    if (Life <= 100) {
      Spl_life_lv = 1;
    }
    if (pEm->Status_flg & ACT_POISON) {
      Spl_life_lv = 1;
    }
    if (Life <= 20) {
      Spl_life_lv = 2;
    }
  }
  if (pTa) {
    (*Aida_em_at00_spl[E_A_at_tbl[pTa->Id - 0x10]])(pEm, pEm->Type);
  }
}

void Aida_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Pl_mot_lv[0][Spl_life_lv] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (pEm->At_em_flg & 0x8000) {
        pEm->Timer0--;
        if (pEm->Timer0 == 0) {
          SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_OFF, 0, 0);
        }
      } else {
        pEm->Timer0 = 60;
      }
  }
}

void Aida_at01_t0(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L_em = Em_l[0];

  if (!SPL_FP(pEm)->Wait_timer && pTa) {
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L_em < 2500) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Spl_aim_dir = 0;
    } else if (pTa->Life >= 0 && (pTa->Type & EM10_TYPE_CRAWL) && (pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Spl_aim_dir = 2;
    }
  }
}

void Aida_at01_t1(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  short Dy;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (!pTa) {
    return;
  }
  Dy = pTa->Pos_y - pEm->Pos_y;
  if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 2500 && Dy > -5000 && Dy < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    if (Dy < -2000 && Dy > -5000) {
    }
    if (Dy < 2000 && Dy > -500) {
    }
    return;
  }
}

void Aida_at01_t2(void) {
}

void Aida_at01_t3(void) {
}

void Aida_mv01_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) &&
      (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 2176 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 30;
    return;
  }
  if (!(pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 40);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (pTa && Spl_life_lv) {
    (*Aida_em_at01[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  if (pTa && L < 2000 && pEm->L_pl > L) {
    (*Aida_em_at01[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 2, 0);
    }
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
  } else if (!pTa) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
  } else if (L < 1500 && pTa && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1200) && !(pEm->Sca_info & SCAF_HIT)) {
    Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -40);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
  }
}

void Aida_mv01_br_1(ENEMY_WORK *pEm) {
  ulong Bit;

  if ((pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer++;
    if (SPL_FP(pEm)->Sake_timer > 60) {
      SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
      Bit = Rnd() & 3;
      SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 2176 - (((Rnd() >> Bit) & 1) << 8);
      SPL_FP(pEm)->Sake_timer = 30;
      return;
    }
  }
  if (!(pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 40);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 2, 0);
    }
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
}

void Aida_mv01_br_2(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    pEm->pEnemy_ptr = pTa;
    return;
  }
  if (pTa) {
    if (L < 2500 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_AVOID, 0, 0);
      SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
      if (Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1) < 0) {
        SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
      }
      pEm->Timer0 = 20;
      pEm->Timer3 = 0;
      return;
    }
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      Spl_aim_dir = 0;
      return;
    }
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_WALK, 2, 0);
    }
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 1500) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    return;
  }
  Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
}

void Aida_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Pl_mot_lv[1][Spl_life_lv] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
      pEm->Timer1 = 60;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      if (SPL_FP(pEm)->Dest_ll < 1500 && (pEm->Sca_info & SCAF_HIT)) {
        pEm->Timer0--;
        if (pEm->Timer0 == 0) {
          SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_PLAYER, 0, 0);
        }
      } else {
        pEm->Timer0 = 60;
      }
      if ((long)pEm->L_pl < 1500 && (pEm->Sca_info & SCAF_HIT)) {
        pEm->Timer1--;
        if (pEm->Timer1 == 0) {
          SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_PLAYER, 0, 0);
        }
      } else {
        pEm->Timer1 = 60;
      }
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv02_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];
  ulong Bit;

  if ((pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer++;
    if (SPL_FP(pEm)->Sake_timer > 60) {
      SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
      Bit = Rnd() & 3;
      SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 2176 - (((Rnd() >> Bit) & 1) << 8);
      SPL_FP(pEm)->Sake_timer = 15;
      return;
    }
  }
  if (!(pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 80);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 2, 0);
    }
  }
  if (SPL_FP(pEm)->Dest_ll < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else if (!pTa) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  } else if (L < 2000 && pTa && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, ANG_90) && !(pEm->Sca_info & SCAF_HIT)) {
    Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -56);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  }
}

void Aida_mv02_br_1(ENEMY_WORK *pEm) {
  if ((pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) &&
      (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 2176 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 15;
    return;
  }
  if (!(pEm->Sca_info & SCAF_HIT) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 80);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 2, 0);
    }
  }
  if (SPL_FP(pEm)->Dest_ll < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  }
}

void Aida_mv02_br_2(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];

  if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    pEm->pEnemy_ptr = pTa;
  } else if (G.Room_enemy_flg & (ROOM_EM34_AIM | ROOM_EM34_SHOT)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_AVOID, 0, 0);
    SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
    if (G.Room_enemy_flg & ROOM_EM34_AIM) {
      SPL_FP(pEm)->Spl_flg |= SPL_FLG_LEFT;
    }
    pEm->Timer0 = 20;
    pEm->Timer3 = 0;
  } else {
    if (pEm->Sca_info & SCAF_STAIRS) {
      if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_RUN, 2, 0);
      }
    }
    if (SPL_FP(pEm)->Dest_ll < 1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 64);
    }
  }
}

void Aida_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Pl_mot_lv[2][Spl_life_lv] + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
  }
  if (pEm->Hokan_flg) {
    pEm->Spd_x >>= 1;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv03_br(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 == 0) {
    pEm->Timer1 = Goto00_ck(PL, pEm->Pos_x, pEm->Pos_z, 1) * 96;
    if (pEm->Timer1 == 0) {
      pEm->Timer1 = 96;
    }
    pEm->Timer2 = 0;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Spl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_MAKE_WAY, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_STAIRS_MAKE_WAY, 2, 0);
    }
  }
  if (Goto01_ck(pEm, PL->Cdir_y, ANG_45) == 0 && pEm->Timer2 > 5) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  if (pEm->Timer2 > 120) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  pEm->Cdir_y += pEm->Timer1;
}

void Aida_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x70009);
      if (Spl_life_lv) {
        SET_MOTION_W(pEm, 0x7000A);
      }
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer1 = Goto00_ck(PL, pEm->Pos_x, pEm->Pos_z, 1) << 7;
      if (!pEm->Timer1) {
        pEm->Timer1 = 128;
      }
      pEm->Timer0 = 60;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      pEm->Timer2++;
  }
  if (pEm->Hokan_flg) {
    pEm->Spd_x >>= 1;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv04_br(ENEMY_WORK *pEm) {
  if (!Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 80)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto00(pEm, PL->Pos_x, PL->Pos_z, 80);
  }
}

void Aida_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Pl_mot_lv[1][Spl_life_lv] + 0x70000);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    case 1:
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
  }
}

void Aida_mv05_br(ENEMY_WORK *pEm) {
  (*Aida_mv05_w1_br_tbl[pEm->Routine_2])(pEm);
}

void Aida_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa = pSpl_near_em[0];

  Aida_mv05_w1(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr);
  if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    SPL_FP(pEm)->Spl_flg &= ~SPL_FLG_LEFT;
    pEm->pEnemy_ptr = pTa;
  } else if (pEm->Routine_2 || !pEm->Hokan_flg) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Aida_mv05_w1(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv05_w1_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Aida_mv05_w1_t0_br(void) {
}

void Aida_mv05_w1_t0(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION_W(pEm, 0x70000);
      SUB_MOTION_W(pEm) = Swap32(0x70000);
      pEm->pEnemy_ptr = pSpl_near_em[0];
      if (!pEm->pEnemy_ptr) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        break;
      }
      if ((pEm->Type & AIDA_TYPE_MASK) == AIDA_TYPE_NEAR_BOTH) {
        pEm->pEnemy_ptr = Spl_em_cdir_ck(pEm);
      }
      pEm->Neck_flg |= NECK_FORWARD;
      SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
      if (pEm->Water && pEm->Water < pEm->Ground) {
      }
      SPL_FP(pEm)->unk13 = (Rnd() & 3) + 2;
    case 1:
      pTa = pEm->pEnemy_ptr;
      if (pTa != pEm) {
        Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 196);
      }
      if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
        SET_ROUTINE_2_3(pEm, 1, 0);
        pEm->Hokan_flg = 7;
      }
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
  }
}

void Em_parent_routine_set(ENEMY_WORK *pEm) {
  ENEMY_WORK *pP;

  pP = pEm->pEnemy_ptr;
  if (pP->Damage_cnt) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
  if (pP->Life >= 0 && !(pP->Type & TYPE_NO_TARGET)) {
    pEm->Timer3--;
    if (pEm->Timer3 >= 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    SET_ROUTINE_2_3(pEm, 2, 0);
    pEm->Timer3 = 13;
    return;
  }
  if (pP->Life >= 0 && (pP->Type & TYPE_NO_TARGET) && (pP->Type & EM10_TYPE_CRAWL) && Spl_aim_dir == 2) {
    pEm->Timer3--;
    if (pEm->Timer3 >= 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    SET_ROUTINE_2_3(pEm, 2, 0);
    pEm->Timer3 = 13;
    return;
  }
  if (pP->Life < 0 || (pP->Type & TYPE_NO_TARGET)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
}

void Aida_at05_t3(ENEMY_WORK *pEm) {
  ENEMY_WORK *pP = pEm->pEnemy_ptr;

  if ((long)(pP->L_spl & 0x3FFFFFFF) < 2500 && !(pEm->Sca_info & SCAF_HIT) && (long)pEm->L_pl > 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_AVOID, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    }
    pEm->Timer0 = 20;
    pEm->Timer3 = 0;
    return;
  }
  if (pP->Life >= 0 && !(pP->Type & TYPE_NO_TARGET)) {
    if ((long)(pP->L_spl & 0x3FFFFFFF) < 4000) {
      SPL_FP(pEm)->unk13--;
    }
    if (SPL_FP(pEm)->unk13) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
  if (pP->Life < 0 || (pP->Type & TYPE_NO_TARGET)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
}

void Aida_mv05_w1_t1_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong i;
  ulong n;

  if (!(SPL_FP(pEm)->Move_flg & MOVEF_KEEP_FIRING)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
  if (!pEm->Routine_3) {
    return;
  }
  if (pEm->Timer1) {
    pEm->Timer1--;
    return;
  }
  if (Spl_aim_dir != pEm->Move_no - 2 && pEm->Hokan_flg) {
    return;
  }
  pTa = pEm->pEnemy_ptr;
  if ((pEm->Type & AIDA_TYPE_MASK) == AIDA_TYPE_STAY && pTa->Damage_cnt) {
    return;
  }
  (*Aida_em_at05[E_A_at_tbl[pTa->Id - 0x10]])(pEm, pEm->Type);
  if (pTa->Id == EM_TUISEKI) {
    return;
  }
  if (pTa->Life < 0 || ((pTa->Type & TYPE_NO_TARGET) && Spl_aim_dir != 2)) {
    SET_ROUTINE_2_3(pEm, 5, 0);
    n = 3;
    i = 0;
    do {
      if (pTa == pSpl_near_em[i]) {
        break;
      }
      i++;
    } while (--n);
    i++;
    if (i > 2) {
      i = 0;
    }
    n = 3;
    do {
      pTa = pSpl_near_em[i];
      if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
        break;
      }
      i++;
      if (i > 2) {
        i = 0;
      }
    } while (--n);
    if (n == 0) {
      SET_ROUTINE_2_3(pEm, 3, 0);
      return;
    }
    pEm->pEnemy_ptr = pSpl_near_em[i];
    Spl_aim_dir = 0;
    if (pEm->pEnemy_ptr->Type & TYPE_NO_TARGET) {
      Spl_aim_dir = 2;
    }
    return;
  }
}

void Aida_mv05_w1_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, Spl_aim_dir * 2 + 0x70002);
    SUB_MOTION_W(pEm) = Swap32(Spl_aim_dir * 2 + 0x70002);
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM;
    pEm->Timer0 = 30;
    pEm->Timer1 = 0;
    if ((pEm->Type & AIDA_TYPE_MASK) == AIDA_TYPE_STAY) {
      pEm->Timer1 = 20;
    }
  }
  Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200);
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
  pEm->Timer0--;
  if (pEm->Timer0 == 0) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
}

void Aida_mv05_w1_t2_br(void) {
}

void Aida_mv05_w1_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, Spl_aim_dir * 2 + 0x30001);
    SUB_MOTION_W(pEm) = Swap32(Spl_aim_dir * 2 + 0x30001);
    SPL_FP(pEm)->Move_flg &= ~MOVEF_KEEP_FIRING;
    if (pEm->Water && pEm->Water < pEm->Ground) {
    }
    pP = &pEm->pSin_parts_ptr[4];
  }
  (*((void (**)())Spl_fire_tbl)[Spl_fire_no[pEm->Id - 0x50]])(pEm);
  if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
}

void Aida_mv05_w1_t3_br(void) {
}

void Aida_mv05_w1_t3(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70000);
    SUB_MOTION_W(pEm) = Swap32(0x70000);
  }
  if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x10200)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    pEm->Neck_flg &= ~NECK_FORWARD;
    SPL_FP(pEm)->Wait_timer = 30;
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x10200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
}

void Aida_mv05_w1_t4_br(void) {
}

void Aida_mv05_w1_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70007);
    SUB_MOTION_W(pEm) = Swap32(0x70007);
  }
  if (Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200)) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
  pEm->Be_flg |= BE_LIMB;
  Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x200);
  Limb_move((struct LIMB_WORK *)pEm, 0x200);
}

void Aida_mv05_w1_t5_br(void) {
}

void Aida_mv05_w1_t5(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
    case 1:
      pEm->Be_flg |= BE_LIMB;
      pTa = pEm->pEnemy_ptr;
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 216);
      if (Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 16) == 0) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      }
  }
}

void Aida_mv05_w1_t6_br(void) {
}

void Aida_mv05_w1_t6(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION_W(pEm, 0x70002);
      SUB_MOTION_W(pEm) = Swap32(0x70002);
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Routine_3 = 1;
      SET_MOTION_W(pEm, 0x70000);
      SUB_MOTION_W(pEm) = Swap32(0x70000);
      Spl_aim_dir = 0;
      pEm->Neck_flg |= NECK_FORWARD;
      SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
      if (pEm->Water && pEm->Water < pEm->Ground) {
      }
      SPL_FP(pEm)->unk13 = (Rnd() & 3) + 2;
    case 1:
      pTa = pEm->pEnemy_ptr;
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 196);
      Joint_move(pEm, (ulong)pEm->pWep_kan_t_ptr, (ulong)pEm->pWep_seq_t_ptr, 0x200);
      if (!pEm->Hokan_flg) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      }
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)pEm, (ulong *)((ulong)pEm->pWep_limb_kan_t_ptr), (ulong *)((ulong)pEm->pWep_limb_seq_t_ptr), 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
  }
}

void Aida_mv06_br(void) {
}

void Aida_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x70005);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
    case 1:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      pEm->Routine_2 = 4;
      break;
    case 4:
      SET_MOTION_W(pEm, 0x70005);
      pEm->Routine_2 = 5;
    case 5:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x10200);
      break;
    case 6:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
}

void Aida_mv07_br(void) {
}

void Aida_mv07(ENEMY_WORK *pEm, ulong a, ulong b) {
}

void Aida_mv08_br(void) {
}

void Aida_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP = &pEm->pSin_parts_ptr[3];

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Move_no = 0;
      if (pEm->Routine_2 & 2) {
        pEm->Move_no = 1;
      }
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 7;
      SET_MOTION_W(pEm, 0x70000);
      pEm->Spd_x = 50;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      if (pEm->Cdir_y & 0x200) {
        pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xFF;
      } else {
        pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xFF;
      }
      if (!(pEm->Cdir_y & 0x3E0)) {
        pEm->Cdir_y &= 0xFF00;
        pEm->Routine_3 = 2;
        if (pEm->Routine_2 & 2) {
          pEm->Routine_1++;
          pEm->Routine_3 = 0;
        }
        return;
      }
      return;
    case 2:
      pEm->Routine_3 = 3;
      pEm->Move_no = 0;
      pEm->Hokan_flg = 3;
    case 3:
      if (pEm->Move_cnt == 17) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
      }
      if (pEm->Id == 0x45 || pEm->Id == 0x4F) {
        if (pEm->Move_cnt == 99) {
          pEm->Hokan_flg = 0;
          Add_speedXZ(pEm, 0);
          pEm->Pos_y -= 1800;
          pEm->Ground -= 1800;
          pEm->nFloor++;
        }
        if (pEm->Move_cnt == 119) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          pEm->Be_flg &= ~BE_NO_PUSH;
        }
      } else {
        if (pEm->Move_cnt == 29) {
          Add_speedXZ(pEm, 0);
          pEm->Pos_y -= 1800;
          pEm->Ground -= 1800;
          pEm->nFloor++;
        }
        if (pEm->Move_cnt == 49) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          pEm->Be_flg &= ~BE_NO_PUSH;
        }
      }
      pEm->Routine_3 += Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      break;
    case 4:
      if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      } else {
        pEm->Routine_1 = AIDA_MV_IDLE;
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      }
      return;
  }
}

void Aida_mv09_br(void) {
}

void Aida_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Unused = 5;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Move_no = 1;
      pEm->Hokan_flg = 7;
      pEm->Move_cnt = 0;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
      if (pEm->Id == 0x45 || pEm->Id == 0x4F) {
        if (pEm->Move_cnt == 29) {
          pEm->Routine_3 = 2;
        }
      } else if (pEm->Move_cnt == 14) {
        pEm->Routine_3 = 2;
      }
      return;
    case 2:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_3 = 3;
      pEm->Move_no = 3;
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 0;
      pEm->Timer0 = 0;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      pEm->Pos_y += 550;
      pEm->nFloor--;
      pEm->Timer0 = 5;
    case 3:
      pEm->Pos_y += pEm->Timer0++ * 30;
      pEm->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, 400, 0x8000, 1);
      pEm->nFloor = pEm->Pos_y / -1800;
      Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
      if (pEm->Pos_y > pEm->Ground - 300) {
        pEm->Routine_3 = 4;
      }
      break;
    case 4:
      pEm->Routine_3 = 5;
      pEm->Move_no = 2;
      if (((pEm->Routine_2 & 0xC) >> 2) > 1) {
        pEm->Move_no = 1;
      }
      pEm->Move_cnt = 4;
      pEm->Hokan_flg = 7;
      pEm->Pos_y = pEm->Ground;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~BE_NO_PUSH;
      G.Room_player_flg |= ROOM_PL_RUN;
    case 5:
      pEm->nFloor = pEm->Pos_y / -1800;
      pEm->Routine_3 += Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
      break;
    case 6:
      if ((G.Status_flg & STAT_SUB_PLAYER) && pEm == G.pEnemy[1]) {
        pEm->Routine_1 = AIDA_MV_IDLE;
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      }
      return;
  }
}

void (*Spl_dam_tbl[24])() = {
  Spl_dam00, Spl_dam00, Spl_dam01, Spl_dam01, Spl_dam02, Spl_dam03, Spl_dam02, Spl_dam03, Spl_dam02,
  Spl_dam03, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01,
  Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01, Spl_dam01
};
char Spl_near_em_fmt[] = "%x %d %d";
void Aida_mv0a_br(void) {
}

void Aida_mv0a(void) {
}

void Aida_mv0b_br(ENEMY_WORK *pEm) {
  if (!Goto01_ck(pEm, PL->Cdir_y, 80)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto01(pEm, PL->Cdir_y, 160);
  }
}

void Aida_mv0b_br_1(ENEMY_WORK *pEm) {
  if (!Goto01_ck(pEm, PL->Cdir_y + ANG_180, 80)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto01(pEm, PL->Cdir_y + ANG_180, 160);
  }
}

void Aida_mv0b_br_2(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong Unused = Em_l[0];

  if (!pTa) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    pEm->pEnemy_ptr = pTa;
  } else if (!Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 80)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 160);
  }
}

void Aida_mv0c_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 60;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 200) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  } else {
    if (SPL_FP(pEm)->Dest_ll > 700 && PL->Spd_x > 100) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (L < 1500 && !(pEm->Sca_info & SCAF_HIT) && pTa) {
      Goto00(pEm, pTa->Pos_x, pEm->Pos_z, 48);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
    }
  }
}

void Aida_mv0c_br_1(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 60;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 200) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  } else {
    if (SPL_FP(pEm)->Dest_ll > 700 && PL->Spd_x > 100) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
  }
}

void Aida_mv0d_br(ENEMY_WORK *pEm) {
  if (!Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 80)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else {
    Goto00(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 160);
  }
}

void Aida_mv0e_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  ulong L_pl = pEm->L_pl;

  if (!pEm->Routine_2) {
    pEm->Timer0 = 45;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (!pEm->Timer0) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  if (L_pl > 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  Goto00(pEm, pPl->Pos_x, pEm->Pos_z, 48);
}

void Aida_mv0f_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];
  short Dir;

  if (!pTa) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    return;
  }
  if (pTa && (pEm->Be_flg & BE_DODGE)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_DODGE, 0, 0);
    pEm->pEnemy_ptr = pTa;
    return;
  }
  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 20;
    pEm->Timer3 = 0;
    return;
  }
  if (pEm->Timer0-- == 0) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    if (pTa && pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    }
  }
  if (pEm->Sca_info & SCAF_HIT) {
    pEm->Timer3++;
    if (pEm->Sca_info & SCAF_HIT_OBA) {
      pEm->Timer3 += 5;
    }
  } else {
    pEm->Timer3 = 0;
  }
  if (pEm->Timer3 > 10) {
    if (!(pTa->Type & TYPE_NO_TARGET) && pTa->Life >= 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    }
  }
  Dir = -ANG_90;
  if (SPL_FP(pEm)->Spl_flg & SPL_FLG_LEFT) {
    Dir = ANG_90;
  }
  if ((long)(pTa->L_spl & 0x3FFFFFFF) < 2000) {
    Goto01(pEm, pTa->Dir_spl & 0xFFF, 160);
    pEm->Timer0 += 20;
  } else {
    Goto01(pEm, (pTa->Dir_spl + Dir) & 0xFFF, 80);
  }
}

void Aida_mv10_br(void) {
}

void Aida_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[8] = {0x0F, 0x0F, 0x0E, 0x0E, 0x0E, 0x0E, 0x10, 0x10};
  uchar Mot[8];
  uchar Cand[8];
  uchar Fwd[3];
  uchar Left[2];
  uchar Right[2];
  uchar Type;
  ulong j;
  ENEMY_WORK *pTa;
  ulong d;
  short n;
  ulong k;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      n = (((pEm->Cdir_y & 0xFFF) / 0x200) + 1) & 7;
      k = 8;
      do {
        Mot[n] = Tbl[8 - k];
        n++;
        if (n > 7) {
          n = 0;
        }
      } while (--k);
      pTa = pEm->pEnemy_ptr;
      n = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTa->Pos_x, pTa->Pos_z);
      d = (((n & 0xFFF) / 0x200) + 4) & 7;
      Fwd[0] = d;
      Fwd[1] = (d - 1) & 7;
      Fwd[2] = (d + 1) & 7;
      Left[0] = (d - 2) & 7;
      Left[1] = (d - 3) & 7;
      Right[0] = (d + 2) & 7;
      Right[1] = (d + 3) & 7;
      k = 0;
      j = 0;
      Type = pEm->Dodge_flg & 0xF;
      do {
        switch (((uchar (*)[4])Dodge_order_tbl)[Type][j]) {
          case 0:
            break;
          case 1:
            Cand[k] = Fwd[0];
            Cand[k + 1] = Fwd[1];
            Cand[k + 2] = Fwd[2];
            k += 3;
            break;
          case 2:
            Cand[k] = Left[0];
            Cand[k + 1] = Left[1];
            k += 2;
            break;
          case 3:
            Cand[k] = Right[0];
            Cand[k + 1] = Right[1];
            k += 2;
            break;
        }
      } while (++j < 4);
      d = Cand[0];
      SET_MOTION_W(pEm, Mot[d] & 0x7F);
      pEm->Cdir_y = (d << 9) + ANG_180;
      pEm->Damage_cnt = 3;
      if (pEm->Move_no == 15) {
        pEm->Cdir_y += ANG_90;
      }
      if (pEm->Move_no == 16) {
        pEm->Cdir_y -= ANG_90;
      }
      Snd_se_enem(11, pEm);
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 6, 0);
        return;
      }
      if ((pEm->Sca_info & SCAF_HIT) && (pEm->Damage_cnt & DAMAGE_TIMER_MASK)) {
        pEm->Damage_cnt--;
      }
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv11_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  }
  if (!(Spl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
}

void Aida_mv11(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (!(Spl_stairs_walk_dir(pEm, 1) & 0x1000)) {
        goto turn;
      }
      pEm->Routine_2 = 1;
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0);
    case 1:
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0x200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)pEm, (ulong *)EM_W(pEm, 0x194), (ulong *)EM_W(pEm, 0x190), 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x <<= 2;
      pEm->Spd_x /= 3;
      break;
    case 2:
    turn:
      SET_MOTION_W(pEm, Pl_mot_lv[1][Spl_life_lv] + 0x70000);
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      pEm->Routine_2 = 3;
    case 3:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv12_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
  }
  if (!(Spl_stairs_run_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
      }
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (SPL_FP(pEm)->Dest_ll < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else if (!pTa) {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  } else if (L < 2000 && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, ANG_90) && !(pEm->Sca_info & SCAF_HIT)) {
    Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -56);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  }
}

void Aida_mv12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (!(Spl_stairs_run_dir(pEm, 1) & 0x1000)) {
        goto turn;
      }
      pEm->Routine_2 = 1;
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0);
    case 1:
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 30;
      }
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0x200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)pEm, (ulong *)EM_W(pEm, 0x194), (ulong *)EM_W(pEm, 0x190), 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x <<= 2;
      pEm->Spd_x /= 3;
      break;
    case 2:
    turn:
      SET_MOTION_W(pEm, Pl_mot_lv[2][Spl_life_lv] + 0x70000);
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      pEm->Routine_2 = 3;
    case 3:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_run_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_run_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv13_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa = pSpl_near_em[0];
  ulong L = Em_l[0];

  if (!(Spl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt *= 30;
        pEm->Move_cnt /= 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
  }
  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 60;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 200) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  } else {
    if (SPL_FP(pEm)->Dest_ll > 700 && PL->Spd_x > 100) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (L < 1500 && !(pEm->Sca_info & SCAF_HIT)) {
      Goto00(pEm, pTa->Pos_x, pEm->Pos_z, 48);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
    }
  }
}

void Aida_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (!(Spl_stairs_walk_dir(pEm, 1) & 0x1000)) {
        goto turn;
      }
      pEm->Routine_2 = 1;
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 1);
    case 1:
      Spd_get(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 1);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, (((Get_le16(pEm->pNow_seq) & 0x400) >> 10) ^ 1) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, EM_W(pEm, 0x19C), EM_W(pEm, 0x198), 0x10200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)pEm, (ulong *)EM_W(pEm, 0x194), (ulong *)EM_W(pEm, 0x190), 0x10200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x <<= 2;
      pEm->Spd_x /= 3;
      break;
    case 2:
    turn:
      SET_MOTION_W(pEm, 0x70009);
      if (Spl_life_lv) {
        SET_MOTION_W(pEm, 0x7000A);
      }
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      pEm->Routine_2 = 3;
    case 3:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 11, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Spl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void Spl_Damage(ENEMY_WORK *pEm) {
  (*Spl_dam_tbl[pEm->Routine_1])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

void Spl_dam00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x30004);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_enem(0, pEm);
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 1:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
  }
}

void Spl_dam01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, (pEm->Routine_1 & 1) + 0x30002);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Be_flg &= ~BE_NO_PUSH;
      *(ulong *)&pEm->Spd_x = Swap_half32((pEm->Routine_1 & 1) * 400 - 200);
      pEm->Spd_z = 0;
      Snd_se_enem(pEm->Routine_2 - 1, pEm);
    case 1:
      if (pEm->Hokan_flg) {
        Add_speedXZ(pEm, 0);
      }
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
  }
}

void Spl_dam02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x3000A);
      pEm->Routine_2 = 1;
      pEm->Spd_x = -800;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_enem(1, pEm);
      pEm->Be_flg &= ~BE_NO_PUSH;
      if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
        pP = &pEm->pSin_parts_ptr[2];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[0];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[13];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      }
    case 1:
      if (!pEm->Hokan_flg) {
        SET_MOTION_W(pEm, 0x3000C);
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      Joint_move2(pEm, Kan, Seq, 0x400);
      pEm->Spd_x += 150;
      break;
    case 2:
      Add_speedXZ(pEm, 0);
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      pEm->Spd_x += 10;
      if (pEm->Spd_x > 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 3:
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        SET_MOTION_W(pEm, 0x30009);
        pEm->Routine_2 = 4;
        pEm->Damage_cnt = 0;
      }
      break;
    case 4:
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 5;
        SET_MOTION_W(pEm, 0x30005);
      }
      break;
    case 5:
      if (Joint_move2(pEm, Kan, Seq, 0x10400)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
  }
}

void Spl_dam03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x3000B);
      pEm->Routine_2 = 1;
      pEm->Spd_x = 400;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_enem(2, pEm);
      pEm->Be_flg &= ~BE_NO_PUSH;
      if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
        pP = &pEm->pSin_parts_ptr[2];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[0];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[13];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      }
    case 1:
      Add_speedXZ(pEm, 0);
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        SET_MOTION_W(pEm, 0x30009);
        pEm->Routine_2 = 2;
        pEm->Damage_cnt = 0;
      }
      if (pEm->Hokan_flg) {
        pEm->Spd_x -= 20;
      } else {
        pEm->Spd_x -= 50;
      }
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 2:
      if (Joint_move2(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 3;
        SET_MOTION_W(pEm, 0x30005);
      }
      break;
    case 3:
      if (Joint_move2(pEm, Kan, Seq, 0x10400)) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
  }
}

void Spl_Die(ENEMY_WORK *pEm) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*Spl_die_tbl[pEm->Routine_1])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

void Spl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, 0x70001);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      Snd_se_enem(3, pEm);
      G.System_flg |= SYS_PL_DEAD;
      if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
        pP = &pEm->pSin_parts_ptr[2];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[0];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
        pP = &pEm->pSin_parts_ptr[13];
        Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      }
    case 1:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
  if (!pEm->Hokan_flg) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Spl_Dead(ENEMY_WORK *pEm) {
  short *pKage = (short *)pEm->pKage_work;

  switch (pEm->Routine_1) {
    case 0:
      pEm->Routine_1 = 1;
      Kage_work9_color_set((ulong)pKage, 0xBFBF10);
      pEm->Timer0 = 60;
    case 1:
      pKage[2] += 8;
      pKage[3] += 8;
      if (pEm->Timer0-- == 0) {
        pEm->Routine_1 = 2;
      }
      break;
    case 2:
      break;
  }
}

ulong Spl_soba_pos_set(short X, short Dir0, short Dir1, SVECTOR *pPos) {
  MATRIX Mat;
  SVECTOR Rot;
  SVECTOR Sv;
  SVECTOR Pos0;
  SVECTOR Pos1;
  GAME_WORK *pG;
  short Dx;
  short Dz;
  ulong L0;
  ulong L1;

  pG = &G;
  Rot.vy = ((ENEMY_WORK *)pG->Player)->Cdir_y + Dir0;
  Rot.vx = Rot.vz = 0;
  RotMatrix(&Rot, &Mat);
  Sv.vx = X;
  Sv.vy = Sv.vz = 0;
  ApplyMatrixSV(&Mat, &Sv, &Pos0);
  Dx = pG->pEm->Pos_x - (((ENEMY_WORK *)pG->Player)->Pos_x + Pos0.vx);
  Dz = pG->pEm->Pos_z - (((ENEMY_WORK *)pG->Player)->Pos_z + Pos0.vz);
  L0 = SquareRoot0(Dx * Dx + Dz * Dz);
  Rot.vy = ((ENEMY_WORK *)pG->Player)->Cdir_y + Dir1;
  RotMatrix(&Rot, &Mat);
  ApplyMatrixSV(&Mat, &Sv, &Pos1);
  Dx = pG->pEm->Pos_x - (((ENEMY_WORK *)pG->Player)->Pos_x + Pos1.vx);
  Dz = pG->pEm->Pos_z - (((ENEMY_WORK *)pG->Player)->Pos_z + Pos1.vz);
  L1 = SquareRoot0(Dx * Dx + Dz * Dz);
  pPos->vy = ((ENEMY_WORK *)pG->Player)->Pos_y;
  pPos->vx = ((ENEMY_WORK *)pG->Player)->Pos_x + Pos0.vx;
  pPos->vz = ((ENEMY_WORK *)pG->Player)->Pos_z + Pos0.vz;
  if (L0 > L1) {
    pPos->vx = ((ENEMY_WORK *)pG->Player)->Pos_x + Pos1.vx;
    pPos->vz = ((ENEMY_WORK *)pG->Player)->Pos_z + Pos1.vz;
    L0 = L1;
  }
  return L0;
}

void Spl_enemy_ck(ENEMY_WORK *pEm) {
  GAME_WORK *pG = &G;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  ulong L0max = 0x7fffffff;
  ulong L1max = 0x7fffffff;
  ulong L2max = 0x7fffffff;
  ulong L3max = 0x7fffffff;
  ulong Cnt = 0;
  ulong L;
  ENEMY_WORK *pAem;
  ENEMY_WORK *pNear_em[3] = {0, 0, 0};

  pSpl_near_em[0] = 0;
  pSpl_near_em[1] = 0;
  pSpl_near_em[2] = 0;
  Em_num = pG->Em_cnt;
  if (Em_num) {
    ppEm = &G.pEnemy[2];
    do {
      pAem = *ppEm;
      if (!(pAem->Be_flg & BE_ACTIVE)) {
        ppEm++;
        continue;
      }
      if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
        ppEm++;
        continue;
      }
      x = (pAem->Pos_x - pEm->Pos_x) >> 1;
      z = (pAem->Pos_z - pEm->Pos_z) >> 1;
      L = SquareRoot0(x * x + z * z) << 1;
      pAem->L_spl = L;
      if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t,
                       0x2040, 1) &&
          pAem->Life >= 0) {
        if (L0max > L) {
          L2max = L1max;
          pNear_em[2] = pNear_em[1];
          L1max = L0max;
          pNear_em[1] = pNear_em[0];
          pNear_em[0] = pAem;
          ppEm++;
          L0max = L;
          continue;
        }
        if (L1max > L) {
          L2max = L1max;
          pNear_em[2] = pNear_em[1];
          pNear_em[1] = pAem;
          ppEm++;
          L1max = L;
          continue;
        }
        if (L2max > L) {
          pNear_em[2] = pAem;
          ppEm++;
          L2max = L;
          continue;
        }
      }
      ppEm++;
    } while (ppEm != pG->pEnemy_end);
    Em_l[0] = L0max;
    Em_l[1] = L1max;
    Em_l[2] = L2max;
    pSpl_near_em[0] = pNear_em[0];
    pSpl_near_em[1] = pNear_em[1];
    pSpl_near_em[2] = pNear_em[2];
    if (pNear_em[0]) {
      Em_dir[0] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[0]->Pos_x, pNear_em[0]->Pos_z);
      pNear_em[0]->L_spl |= 0x40000000;
      pNear_em[0]->Dir_spl = (Em_dir[0] + ANG_180) & 0xfff;
    }
    if (pNear_em[1]) {
      Em_dir[1] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[1]->Pos_x, pNear_em[1]->Pos_z);
      pNear_em[1]->L_spl |= 0x80000000;
      pNear_em[1]->Dir_spl = (Em_dir[1] + ANG_180) & 0xfff;
    }
    if (pNear_em[2]) {
      Em_dir[2] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[2]->Pos_x, pNear_em[2]->Pos_z);
      pNear_em[2]->L_spl |= 0xc0000000;
      pNear_em[2]->Dir_spl = (Em_dir[2] + ANG_180) & 0xfff;
    }
    Print_mode_set(5, 0, 0);
    Print8(32, 40, Spl_near_em_fmt, pSpl_near_em[0], Em_l[0], Em_dir[0]);
    Print8(32, 48, Spl_near_em_fmt, pSpl_near_em[1], Em_l[1], Em_dir[1]);
    Print8(32, 56, Spl_near_em_fmt, pSpl_near_em[2], Em_l[2], Em_dir[2]);
  }
}

ulong Spl_em_pos_ck(ENEMY_WORK *pEm, ulong Lim) {
  ulong i;
  ulong Em_num;
  ulong Sem_num;
  ulong Pos_flg;
  ENEMY_WORK *pTa;
  ulong j;
  ENEMY_WORK *pPl;

  Pos_flg = 0;
  pPl = PL;
  Em_num = 0;
  i = 3;
  do {
    if (pSpl_near_em[i - 1]) {
      Em_num++;
    }
  } while (--i != 0);
  i = Em_num;
  j = 0;
  Sem_num = 0;
  while (i--) {
    pTa = pSpl_near_em[j];
    if (Em_l[j] < Lim) {
      if (!Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, ANG_90)) {
        Pos_flg |= 0x10000;
      } else {
        Pos_flg |= 0x20000;
      }
      Sem_num++;
    }
    if (!Goto00_ck(pPl, pTa->Pos_x, pTa->Pos_z, ANG_90)) {
      Pos_flg |= 1;
    } else {
      Pos_flg |= 2;
    }
    j++;
  }
  if (!Em_num) {
    return 0;
  }
  if (Pos_flg & 0xffff0000) {
    if (Sem_num > 1) {
      return (Pos_flg >> 15) + 3;
    }
    return (Pos_flg >> 15) - 1;
  }
  if (Em_num > 1) {
    return (Pos_flg << 1) + 4;
  }
  return Pos_flg << 1;
}

ENEMY_WORK *Spl_em_cdir_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong i;
  ENEMY_WORK *pOut;
  ulong n;
  ulong Ck;
  ENEMY_WORK *pIn;
  ulong Min_out;
  ulong Min_in;

  Min_out = 0x7FFFFFFF;
  Min_in = 0x7FFFFFFF;
  pOut = 0;
  pIn = 0;
  n = 3;
  i = 0;

  while (n--) {
    pTa = pSpl_near_em[i];
    Ck = 0;
    if (!pTa) {
      break;
    }
    Ck = Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, ANG_90);
    if (!Ck) {
      if (Min_out > Em_l[i]) {
        pOut = pTa;
      }
    } else {
      if (Min_in > Em_l[i]) {
        pIn = pTa;
      }
    }
    i++;
  }
  if (pOut) {
    return pOut;
  }
  return pIn;
}

ENEMY_WORK *Spl_pllock_get(ENEMY_WORK *pEm, ENEMY_WORK *pYo) {
  ulong j;
  ENEMY_WORK *pTa;
  ENEMY_WORK *pLm;
  ulong i;
  ulong Flg;

  Flg = 0;
  pLm = 0;
  i = 3;
  j = 0;
  while (i--) {
    pTa = pSpl_near_em[j];
    if (!pTa) {
      j++;
      continue;
    }
    if (PL->pEnemy_ptr == pTa) {
      j++;
      Flg = 1;
      continue;
    }
    if (pYo == pTa) {
      j++;
      continue;
    }
    pLm = pTa;
    j++;
  }
  if (pLm) {
    return pLm;
  }
  if (Flg) {
    return PL->pEnemy_ptr;
  }
  return 0;
}

ulong Spl_life_down(long Down_life, ulong Mode) {
  ENEMY_WORK *pSpl = G.pEnemy[1];

  if (Life_bonus_ck() && Down_life >= 10 && Down_life <= 100) {
    Down_life += 5;
  }
  pSpl->Life -= Down_life;
  G.Partner_life -= Down_life;
  if ((Mode & 1) == 1) {
    if (pSpl->Life < 0) {
      pSpl->Life = 0;
      G.Partner_life = 0;
    }
    return 0;
  }
  if (Mode == 0) {
    if (pSpl->Life < 0) {
      return 2;
    }
    return 0;
  }
  return 0;
}

void Spl_fire_handgun(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong Ck;
  SVECTOR Sv;

  if (!pEm->Move_cnt) {
    pP = &pEm->pSin_parts_ptr[4];
    Ck = Weapon_at_ck(&pP->Workm, *(void **)Aim_dat_tbl, ITEM_HANDGUN);
    if (Ck) {
      SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
    }
    Snd_se_enem(0xF, pEm);
    G.Room_player_flg |= ROOM_PL_SHOT;
    Sv.vx = 100;
    Sv.vy = 150;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Sv, 0);
    Sv.vx = 100;
    Sv.vy = 450;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Sv, 0);
    Sv.vx = 100;
    Sv.vy = 350;
    Sv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 0, ESP_SMOKE), ESP_MAG_DIR(0x1000, pEm->Cdir_y), &pP->Workm, &Sv, 0);
  }
}

void Spl_fire_rifle(ENEMY_WORK *pEm) {
  PARTS_W *pP = &pEm->pSin_parts_ptr[4];
  short *pEsp;
  ulong Ck;
  SVECTOR Sv;
  SVECTOR Dsv;

  if (pEm->Move_cnt == 0 || pEm->Move_cnt == 4 || pEm->Move_cnt == 7) {
    Sv.vx = 190;
    Sv.vy = 1300;
    Sv.vz = 20;
    Esp_call(ESP_BIT(0, 0, 0, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, 0);
    Sv.vx = 190;
    Sv.vy = 1600;
    Sv.vz = 20;
    Dsv.vx = 0;
    Dsv.vy = 0;
    Dsv.vz = -ANG_90;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0x1200, 0), &pP->Workm, &Sv, &Dsv);
    Sv.vx = 390;
    Sv.vy = 1420;
    Sv.vz = 20;
    Dsv.vx = -ANG_90;
    Dsv.vy = ANG_135;
    Dsv.vz = 0;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, &Dsv);
    Sv.vx = 100;
    Sv.vy = 1420;
    Sv.vz = -100;
    Dsv.vx = -ANG_45;
    Dsv.vy = ANG_45;
    Dsv.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, &Dsv);
    Sv.vx = 100;
    Sv.vy = 1420;
    Sv.vz = 140;
    Dsv.vx = ANG_45;
    Dsv.vy = -ANG_45;
    Dsv.vz = -0x300;
    Esp_call(ESP_BIT(0, 0, 8, ESP_MUZZLE), ESP_MAG_DIR(0xA00, 0), &pP->Workm, &Sv, &Dsv);
    Sv.vx = 218;
    Sv.vy = 389;
    Sv.vz = -38;
    Esp_call(ESP_BIT(0, 0, 1, ESP_SHELL), ESP_MAG_DIR(0x800, (ushort)pEm->Cdir_y + ANG_90), &pP->Workm, &Sv, 0);
    Sv.vx = 190;
    Sv.vy = 1300;
    Sv.vz = 20;
    Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Sv, 0);
    Sv.vx = 218;
    Sv.vy = 389;
    Sv.vz = -38;
    pEsp = (short *)Esp_call(ESP_BIT(0, 0, 6, ESP_SMOKE), ESP_MAG_DIR(0x1000, (char)Rnd()), &pP->Workm, &Sv, 0);
    if (pEsp != (short *)-1) {
      pEsp[8] = 20;
      pEsp[9] = -40;
    }
    Ck = Weapon_at_ck(&pP->Workm, *(void **)Aim_dat_tbl, ITEM_ASSAULT_RIFLE_MANUAL);
    if (Ck) {
      SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
    }
    Snd_se_enem(0xF, pEm);
    G.Room_player_flg |= ROOM_PL_SHOT;
  }
}
