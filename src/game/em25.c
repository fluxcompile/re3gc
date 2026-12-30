#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sub.h"
#include "sce_at.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "em_move.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sca.h"
#include "em_id.h"

/* Spider (enemy ID 0x25, KUMO). */

/* ENEMY_WORK.Type; from WALL to WALL + 7 it starts on a wall, two kinds to a direction */
#define EM25_TYPE_KIND_MASK 0xF
#define EM25_TYPE_KEEP_HOLD 1     /* does not drop off its wall or ceiling when it is hit */
#define EM25_TYPE_CEILING 2
#define EM25_TYPE_WALL 4
#define EM25_TYPE_LEVEL_MASK 0x70 /* how low it climbs down the wall, in floors; 0: a fixed height */
#define EM25_TYPE_NO_POISON 0x80
#define EM25_TYPE_NO_JUMP 0x100

/* Collision box the spider climbs (pSca_hit_data). */
typedef struct EM25_SCA {
  short X;               /* 0x00 */
  short Z;               /* 0x02 */
  ushort W;              /* 0x04 */
  ushort D;              /* 0x06 */
  ushort Id;             /* 0x08 */
  uchar pad0A[2];        /* 0x0A */
  ulong Floor;           /* 0x0C */
} EM25_SCA;

/* ENEMY_WORK.Free of the spider. Offsets are from the start of Free (0x1CC). */
typedef struct EM25_FREE {
  short at_cnt;          /* 0x00 */
  short Flip;            /* 0x02 */
  short sch_flg;         /* 0x04 */
  short sc_timer;        /* 0x06 */
  uchar Foot_flg;        /* 0x08 */
  uchar Foot_cnt;        /* 0x09 */
  uchar Place;           /* 0x0A */
  uchar Jump_flg;        /* 0x0B */
  uchar Die_weak;        /* 0x0C */
  uchar Kage_routine;    /* 0x0D */
  short Sc_dir;          /* 0x0E */
  struct EM25_SCA *pWall; /* 0x10 */
  long Down_point;       /* 0x14 */
  uchar Wall_pos;        /* 0x18 */
  uchar Em_next;         /* 0x19 */
  uchar Nowall_cnt;      /* 0x1A */
  uchar Rno1_bak;        /* 0x1B */
  uchar Rno2_bak;        /* 0x1C */
  uchar Rno3_bak;        /* 0x1D */
  uchar Cont_flg;        /* 0x1E */
  uchar Target_pl;       /* 0x1F */
  uchar Foot_se;         /* 0x20 */
  uchar No_redie;        /* 0x21 */
  char Hitline;          /* 0x22 */
  uchar Spark_cnt;       /* 0x23 */
  uchar Dmg_type;        /* 0x24 */
  uchar No_fire;         /* 0x25 */
  uchar Water_rno;       /* 0x26 */
  uchar Float_flg;       /* 0x27 */
  ENEMY_WORK *pPartner;  /* 0x28 */
  short Water_ofs_y;     /* 0x2C */
  char Poison_ok;        /* 0x2E: 0 (EM25_TYPE_NO_POISON): no poison (mv08, mv071, the wall moves) */
  char Jump_ok;          /* 0x2F: 0 (EM25_TYPE_NO_JUMP): no jump at the player (mv0c) */
} EM25_FREE;

#define EM25_FP(pEm) ((EM25_FREE *)(pEm)->Free)

/* Distance to the target player (the sub-player when Target_pl is set). */
#define EM25_PL_LEN(pEm) ((long)(EM25_FP(pEm)->Target_pl ? (pEm)->L_spl & 0x3fffffff : (pEm)->L_pl))

void Em25_ofs_set(ENEMY_WORK *pEm);
void Em25_kage_move(ENEMY_WORK *pEm);
static void Em25_float_move(ENEMY_WORK *pEm);
static void Die_break_set(ENEMY_WORK *pEm);
void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static void Em25_Set_child(ENEMY_WORK *pEm, ushort type, uchar cnt);

void Em125(ENEMY_WORK *pEm);
void Em25_Move_floor(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Move_walldown(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static short Get_wallshot(ENEMY_WORK *pEm);
void Em25_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Scenario(void);
static void Em25_wall_rot(ENEMY_WORK *pEm, short Dir);
static void Em25_add_speed(ENEMY_WORK *pEm, long Add_x, long Add_y, long Add_z);
static void Chg_modelcol(ENEMY_WORK *pEm, ulong Rgb);
static long Ck_land(ENEMY_WORK *pEm, long Fe, long Fg, long Fw);
ENEMY_WORK **Em25_child_search(ENEMY_WORK **ppEm);
static void Em25_Pl_to_dmg(ulong pl, uchar dir);
static void Em25_Pl_to_die(ulong Target);
static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm);

long Ck_em_id(ENEMY_WORK *pEm, ENEMY_WORK **ppOut, ulong Id, ulong Max);
long Ck_lock_wall(ENEMY_WORK *pEm);
void Em25_wall_init(ENEMY_WORK *, ulong, ulong);
short Em25_goto00(ENEMY_WORK *pEm, short Add_dir);
void Set_foot_se(ENEMY_WORK *);
void Em25_foot_set(ENEMY_WORK *pEm, uchar Flg);
ulong Em25_atck_ck(ENEMY_WORK *pEm, long R, long H);
void Set_poison(ENEMY_WORK *pEm, ulong Type, short Dir);
long Em25_mv08sp(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Ck_wall_edge(ENEMY_WORK *pEm, short Scdir);
long Ck_near_wall(ENEMY_WORK *pEm, EM25_SCA *pSc, short dir);
void Em25_Mv_wall000(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
short Ck_wall_to_pl(ENEMY_WORK *pEm, short Add_dir);
long Foot_break_set(ENEMY_WORK *pEm);
void Em25_dm_ftl12(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml30(ENEMY_WORK *, ulong, ulong);
void Em25_Die_nml1010(ENEMY_WORK *pEm);
void Em25_Die_ftl30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Sca_get_pos(long Dir, short *pSc);
void Em25_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Move_ceiling(ENEMY_WORK *, ulong, ulong);
void Em25_mv000(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv001(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv011(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv071(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_mv0c00(ENEMY_WORK *);
void Em25_dm_ftl111(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl112(ENEMY_WORK *, ulong, ulong);
void Em25_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall40(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall50(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall60(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall70(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Mv_wall001(ENEMY_WORK *, ulong, ulong);
void Em25_Mv_wall201(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl00(ENEMY_WORK *, ulong, ulong);
void Em25_dm_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl110(ENEMY_WORK *);
void Em25_dm_ftl210(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_dm_ftl211(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml(ENEMY_WORK *, ulong, ulong);
void Em25_Die_ftl(ENEMY_WORK *, ulong, ulong);
void Em25_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_freeze(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml100(ENEMY_WORK *);
void Em25_Die_nml101(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml102(ENEMY_WORK *, ulong, ulong);
void Em25_Die_nml200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_nml201(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em25_Die_ftl200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern void (*Em25_routine_0[8])();
extern void (*Em25_move_tbl[4])();
extern void (*Em25_floor_tbl[10])();
extern long Em25_mv01_tbl[3][3];
extern void (*Em25_ceiling_tbl[13])();
extern void (*Em25_mv0c_tbl[3])();
extern void (*move_wall_tbl[8])();
extern short ceil_turn_tbl[8];
extern void (*move_wallset_tbl[8])();
extern void (*Em25_dm[32])();
extern void (*dmg_nml_tbl[4])();
extern void (*dmg_ftl_tbl[4])();
extern void *dm_ftl11_tbl[3];
extern void *dm_ftl21_tbl[3];
extern void (*em25_die_tbl[31])();
extern void (*die_nml_tbl[4])();
extern void (*die_nml10_tbl[3])();
extern SVECTOR shibuki_tbl[8];
extern void (*die_nml20_tbl[3])();
extern void (*die_ftl_tbl[4])();
extern void (*die_ftl20_tbl[3])();
static uchar blood_id_tbl[0x5C];
extern uchar next_rtn_tbl[0x8];
extern uchar hitmark_tbl00[0x4];
extern uchar float_fy[0x8];
extern uchar routine_tbl[0x6];
extern uchar foot_se_tbl[0x6];

void (*Em25_routine_0[8])() = {Em25_Init, Em25_Move, Em25_Damage, Em25_Die, Em25_Scenario, 0, 0, Em25_Dead};
void (*Em25_move_tbl[4])() = {Em25_Move_floor, Em25_Move_ceiling, Em25_Move_walldown, Em25_Move_wallset};
void (*Em25_floor_tbl[10])() = {Em25_mv000, Em25_mv01, Em25_mv01, Em25_mv01, Em25_mv04, Em25_mv05, Em25_mv05, Em25_mv07, Em25_mv08, Em25_mv09};
long Em25_mv01_tbl[3][3] = {{2, 48, 100}, {3, 16, 60}, {3, 16, 20}};
uchar next_rtn_tbl[0x8] = {0x01, 0x09, 0x01, 0x09, 0x01, 0x05, 0x01, 0x05};
uchar hitmark_tbl00[0x4] = {0x00, 0x01, 0x02, 0x13};
uchar float_fy[0x8] = {0, 8, 16, 32, 32, 16, 8, 0};
uchar routine_tbl[0x6] = {0x00, 0x00, 0x01, 0x04, 0x02, 0x02};
uchar foot_se_tbl[0x6] = {0x00, 0x08, 0x09, 0x08, 0x00, 0x00};

void Em125(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM25_FP(pEm)->No_fire) {
    EM25_FP(pEm)->No_fire--;
  }
  (*Em25_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Em25_kage_move(pEm);
  if (pFp->Place == 1) {
    pEm->Be_flg |= BE_NO_GROUND;
  } else {
    pEm->Be_flg &= ~BE_NO_GROUND;
  }
  if (pFp->Place == 2 || pFp->Place == 3) {
    pEm->Be_flg |= BE_NO_PUSH;
    Em25_ofs_set(pEm);
  } else {
    pEm->Be_flg &= ~BE_NO_PUSH;
    pEm->Ofs_x = 0;
    pEm->Ofs_z = 0;
  }
}

void Em25_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;
  ulong i;
  PARTS_W *pO_ptr;
  EM_ATD *pAtd;

  pEm->Be_flg |= BE_BLOOD(1);
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  if (G.System_flg & SYS_EASY) {
    pEm->Max_life = pEm->Life = Em25_life_easy[Rnd() >> (Rnd() & 3) & 0xf];
  } else {
    pEm->Max_life = pEm->Life = Em25_life[Rnd() & 0xf] + (Rnd() & 3);
  }
  if (Life_bonus_ck()) {
    pEm->Max_life += 10;
    pEm->Life += 10;
  }
  pEm->Sce_flg = 0;
  for (i = 0; i < 12; i++) {
    *(ulong *)&pEm->Free[i * 4] = 0;
  }
  SET_MOTION(pEm, 1, 0, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x100);
  pO_ptr = pEm->pSin_parts_ptr;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 0;
  Kage_work_set(&pEm->pKage_work, 0, 0x3e803e8, 0, &pEm->Pos_x);
  pFp = EM25_FP(pEm);
  pFp->Foot_cnt = 8;
  pFp->Water_rno = 0;
  pEm->Water = 0;
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_top = -1500;
  pEm->Hit_bot = 800;
  pEm->Hit_rate0 = 0x50;
  pEm->Hit_rate1 = 0xa0;
  pEm->Hit_r = 800;
  pEm->unk140 = 0;
  pAtd = (EM_ATD *)&pEm->At_no;
  pAtd->pEm = pEm;
  pAtd->At_w = pEm->At_d = 1000;
  pAtd->At_h = 1800;
  pAtd->Ofs_x = 0;
  pAtd->Ofs_z = 0;
  pAtd->Ofs_y = 0;
  pAtd->At_flg = 0;
  pAtd->At_type = 2;
  Oba_add((OM_ATD *)&pEm->At_no, 0);
  if ((ulong)Ck_em_id(pEm, &pFp->pPartner, 0x25, 1) == 0) {
    pFp->pPartner = 0;
  }
  switch (pEm->Type & EM25_TYPE_KIND_MASK) {
    case 0:
      pFp->Place = 0;
      pFp->Flip = 0;
      break;
    case EM25_TYPE_CEILING:
    case EM25_TYPE_CEILING | EM25_TYPE_KEEP_HOLD:
      pFp->Place = 1;
      pFp->Flip = ANG_180;
      pEm->Cdir_z = ANG_180;
      pEm->Be_flg |= BE_NO_GROUND;
      pEm->Ofs_y = -1990;
      pFp->Down_point = pEm->Pos_y + 1250;
      break;
    case EM25_TYPE_WALL:
    case EM25_TYPE_WALL + 1:
    case EM25_TYPE_WALL + 2:
    case EM25_TYPE_WALL + 3:
    case EM25_TYPE_WALL + 4:
    case EM25_TYPE_WALL + 5:
    case EM25_TYPE_WALL + 6:
    case EM25_TYPE_WALL + 7:
      pFp->Place = 3;
      pFp->Flip = ANG_180;
      pFp->Wall_pos = ((pEm->Type & (EM25_TYPE_LEVEL_MASK | EM25_TYPE_KIND_MASK)) - EM25_TYPE_WALL) >> 1;
      pEm->Cdir_y = pFp->Wall_pos << 10;
      pEm->At_w = pEm->At_d = 600;
      pEm->Ofs_y = -600;
      pEm->Be_flg |= BE_NO_GROUND;
      Ck_lock_wall(pEm);
      if (!(pEm->Type & EM25_TYPE_LEVEL_MASK)) {
        pFp->Down_point = -3960;
      } else {
        pFp->Down_point = ((pEm->Type & EM25_TYPE_LEVEL_MASK) >> 4) * -1800 + 1250;
      }
      pFp->Kage_routine = 1;
      Em25_wall_init(pEm, Kan, Seq);
      Oba_pos_reset((OM_ATD *)&pEm->At_no);
      break;
  }
  if (pEm->Type & EM25_TYPE_NO_JUMP) {
    EM25_FP(pEm)->Jump_ok = 0;
  } else {
    EM25_FP(pEm)->Jump_ok = 1;
  }
  if (pEm->Type & EM25_TYPE_NO_POISON) {
    EM25_FP(pEm)->Poison_ok = 0;
  } else {
    EM25_FP(pEm)->Poison_ok = 1;
  }
  for (i = 0; i < 20; i++) {
    pO_ptr = &pEm->pSin_parts_ptr[i];
    pO_ptr->Be_flg |= PBE_CUT_CK;
  }
}

void Em25_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Get_target_pl(pEm);
  (*Em25_move_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  if (pFp->at_cnt) {
    pFp->at_cnt--;
  }
  if (pFp->Nowall_cnt) {
    pFp->Nowall_cnt--;
  }
  if (pFp->sch_flg) {
    pFp->sc_timer++;
  } else {
    pFp->sc_timer = 0;
    pFp->Rno1_bak = pEm->Routine_1;
    pFp->Rno2_bak = pEm->Routine_2;
    pFp->Rno3_bak = pEm->Routine_3;
  }
}

void Em25_Move_floor(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em25_floor_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em25_mv000(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort len;
  short ck80;
  short ck100;
  short ck400;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() + 15) & 0x1f;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
      }
      break;
  }
  len = EM25_PL_LEN(pEm);
  ck80 = Em25_goto00(pEm, 0x80);
  ck100 = Em25_goto00(pEm, 0x100);
  ck400 = Em25_goto00(pEm, ANG_90);
  if (ck400 && len < 8000) {
    SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
  }
  if (G.Room_player_flg & ROOM_PL_SHOT) {
    SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    }
  }
  if (EM25_FP(pEm)->at_cnt == 0) {
    if (len < 7500 && !ck80 && len > 3000) {
      SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
    }
    if (len < 6000 && !ck80 && len > 1000 && EM25_FP(pEm)->Poison_ok) {
      if ((1 << (Rnd() & 0xf)) & 0x340) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    }
  }
}

void Em25_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Em25_mv01_tbl[pEm->Routine_1 - 1][0] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
      pEm->Timer0 = Rnd() & 0x3d;
    case 1:
      pEm->Cdir_y += Em25_goto00(pEm, Em25_mv01_tbl[pEm->Routine_1 - 1][1]);
      Joint_move(pEm, Kan, Seq, 0x200);
      Set_foot_se(pEm);
      Em25_foot_set(pEm, 1);
      pEm->Timer1 = pEm->Spd_x;
      pEm->Spd_x += Em25_mv01_tbl[pEm->Routine_1 - 1][2];
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      }
      break;
  }
  Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
}

void Em25_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = Rnd() + 10 & 0x3f;
      pEm->Timer1 = 24;
      if (Rnd() & 1) {
        pEm->Timer1 = -24;
      }
      if (EM25_FP(pEm)->Place) {
        pEm->Timer1 = -pEm->Timer1;
      }
    case 1:
      pEm->Cdir_y += pEm->Timer1;
      Joint_move(pEm, Kan, Seq, 0x200);
      Set_foot_se(pEm);
      if (!pEm->Timer0--) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      }
      break;
  }
}

void Em25_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tbl[2][2] = {{2, 128}, {3, 32}};
  short Dir;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Tbl[pEm->Routine_1 - 5][0] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer1 = (Rnd() & 0x1f) + 60;
    case 1:
      Dir = Em25_goto00(pEm, Tbl[pEm->Routine_1 - 5][1]);
      pEm->Cdir_y += Dir;
      if (!pEm->Timer1-- || !Dir) {
        pEm->Routine_2 = 2;
      }
      Joint_move(pEm, Kan, Seq, 0x200);
      Set_foot_se(pEm);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      break;
  }
}

void Em25_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long hit;
  short Dir;
  PL_HIT h;
  short sz[4];

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Spd_x = 100;
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Timer0 = (Rnd() & 0x1f) + 20;
      pEm->Routine_2 = 3;
    case 3:
      Dir = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 64);
      pEm->Cdir_y += Dir;
      sz[0] = 2000;
      sz[1] = 0;
      sz[2] = 2200;
      sz[3] = 1200;
      h.pPos = pEm->pSin_parts_ptr->Workm.t;
      h.pSize = sz;
      h.Dir = pEm->Cdir_y;
      h.Flg = 0x81;
      hit = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &h, pTg);
      Joint_move(pEm, Kan, Seq, 0x200);
      if (!Dir) {
        pEm->Routine_2 = 4;
      }
      if (!pEm->Timer0-- || pTg->Routine_1 == 7) {
        pEm->Routine_2 = 6;
      }
      break;
    case 4:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 5;
      pEm->Timer0 = (Rnd() & 0x1f) + 10;
      pEm->Spd_x = 300;
    case 5:
      sz[0] = 2000;
      sz[1] = 0;
      sz[2] = 2200;
      sz[3] = 1200;
      h.pPos = pEm->pSin_parts_ptr->Workm.t;
      h.pSize = sz;
      h.Dir = pEm->Cdir_y;
      h.Flg = 0x81;
      hit = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &h, pTg);
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 16);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      Joint_move(pEm, Kan, Seq, 0x200);
      if (pTg->Routine_1 == 7 || !pEm->Timer0-- || pEm->At_em_no != 255 || (pEm->Sca_info & SCAF_HIT_WALL) ||
          Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, ANG_45)) {
        pEm->Routine_2 = 6;
      }
      if (Em25_atck_ck(pEm, 1500, 4300)) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      SET_MOTION(pEm, 7, 0, 7, 0);
      pEm->Spd_x = 100;
      pEm->Routine_2 = 7;
    case 7:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM25_FP(pEm)->at_cnt = (Rnd() & 0x1f) + 60;
      break;
  }
  Set_foot_se(pEm);
}

void (*Em25_ceiling_tbl[13])() = {Em25_mv001, Em25_mv011, Em25_mv011, Em25_mv011, Em25_mv04, Em25_mv05, Em25_mv05, Em25_mv071, Em25_mv08, Em25_mv09, Em25_mv0a, Em25_mv0b, Em25_mv0c};

void Em25_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long hit;
  short sz[4];
  PL_HIT h;
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0xB, 0, 7, 0);
      pEm->Routine_2 = 1;
      Set_poison(pEm, EM25_FP(pEm)->Place, pEm->Cdir_y + EM25_FP(pEm)->Flip);
    case 1:
      if (EM25_FP(pEm)->Place == 0) {
        sz[0] = 3500;
        sz[1] = 0;
        sz[2] = 1800;
        sz[3] = 1200;
        h.pPos = pEm->pSin_parts_ptr->Workm.t;
        h.pSize = sz;
        h.Dir = pEm->Cdir_y;
        h.Flg = 0x81;
        hit = Pl_dodge_ck(&pEm->Pos_x, &pEm->Pos_x, &h, pPl);
      }
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM25_FP(pEm)->at_cnt = 15;
      break;
    case 3:
      if (Em25_mv08sp(pEm, Kan, Seq)) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        EM25_FP(pEm)->at_cnt = 15;
      }
      break;
  }
  Set_foot_se(pEm);
  Em_seq_sound(pEm);
}

long Em25_mv08sp(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong type;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, 0xA, 0, 7, 0);
    case 1:
      Joint_move(pEm, Kan, Seq, 0x200);
      if (Get_le16(pEm->pNow_seq) & 0x10000) {
        pEm->Routine_3 = 2;
        Snd_se_enem(3, pEm);
        if (EM25_FP(pEm)->Place < 2) {
          Set_poison(pEm, EM25_FP(pEm)->Place, pEm->Cdir_y + EM25_FP(pEm)->Flip);
          break;
        }
        type = EM25_PL_LEN(pEm) < 3000 ? 0x81 : 0x80;
        Set_poison(pEm, type, Get_wallshot(pEm));
        break;
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_3 = 3;
      }
      break;
    case 3:
      return 1;
  }
  return 0;
}

void Em25_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX Tm;
  SVECTOR Tsv;
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 8, 0, 3, 0);
      pEm->Routine_2 = 1;
      Tsv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTg->Pos_x, pTg->Pos_z);
      Tsv.vx = 0;
      Tsv.vy += Rnd() + 896 + (Rnd() & 1) * ANG_180;
      Tsv.vz = 0;
      pEm->Timer0 = Tsv.vy;
      RotMatrix(&Tsv, &Tm);
      Tsv.vx = (Rnd() & 0x3f) + 400;
      Tsv.vy = 0;
      Tsv.vz = 0;
      ApplyMatrixSV(&Tm, &Tsv, (SVECTOR *)&pEm->Spd_x);
    case 1:
      pEm->Cdir_y += Em25_goto00(pEm, 96);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip + pEm->Timer0);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM25_FP(pEm)->sc_timer = 0;
      break;
  }
}

void Em25_Move_ceiling(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em25_ceiling_tbl[pEm->Routine_1])(pEm, Kan, Seq);
  if (pEm->Routine_1 != 10 && pEm->At_d < 1000) {
    pEm->At_w += 100;
    pEm->At_d = pEm->At_w;
  }
}

void Em25_mv001(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort len;
  short ck80;
  short ck100;
  short ck400;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() + 15) & 0x1f;
    case 1:
      Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 3, 0, 0);
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
        }
      }
      break;
  }
  len = EM25_PL_LEN(pEm);
  ck80 = Em25_goto00(pEm, 0x80);
  ck100 = Em25_goto00(pEm, 0x100);
  ck400 = Em25_goto00(pEm, ANG_90);
  if (G.Room_player_flg & ROOM_PL_SHOT) {
    SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, 5, 0, 0);
    }
  }
  if (EM25_FP(pEm)->at_cnt == 0) {
    if (len < 7500 && len > 3000) {
      if (!ck80 && ((1 << (Rnd() & 0xf)) & 0x340) && EM25_FP(pEm)->Poison_ok) {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 1, 0, 0);
      }
    }
    if (len < 3000 && !ck80) {
      if (((1 << (Rnd() & 0xf)) & 0x340) && EM25_FP(pEm)->Poison_ok) {
        SET_ROUTINE(pEm, RT_MOVE, 8, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, 7, 0, 0);
      }
    }
  }
}

void Em25_mv011(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dist;

  Dist = 9999;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION_W(pEm, Em25_mv01_tbl[pEm->Routine_1 - 1][0] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
      pEm->Timer0 = Rnd() & 0x3d;
    case 1:
      pEm->Cdir_y += Em25_goto00(pEm, Em25_mv01_tbl[pEm->Routine_1 - 1][1]);
      Joint_move(pEm, Kan, Seq, 0x200);
      Set_foot_se(pEm);
      Em25_foot_set(pEm, 1);
      pEm->Timer1 = pEm->Spd_x;
      pEm->Spd_x += Em25_mv01_tbl[pEm->Routine_1 - 1][2];
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      }
      break;
  }
  Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
  pTg = EM25_FP(pEm)->pPartner;
  if (pTg && pTg->Routine_0 != RT_DEAD) {
    Dist = SquareRoot0((pEm->Pos_x - pTg->Pos_x) * (pEm->Pos_x - pTg->Pos_x) +
                       (pEm->Pos_z - pTg->Pos_z) * (pEm->Pos_z - pTg->Pos_z));
    if (EM25_FP(pTg)->Place <= 1) {
      Dist = 9999;
    }
  }
  if (pEm->pSca_hit_data) {
    if (((EM25_SCA *)pEm->pSca_hit_data)->Id & 0x100) {
      if (Dist < 2500) {
        pEm->Routine_1 = pTg ? 11 : 4;
        SET_ROUTINE_2_3(pEm, 0, 0);
        return;
      }
      if (!EM25_FP(pEm)->Nowall_cnt) {
        if ((EM25_FP(pEm)->Wall_pos = Ck_lock_wall(pEm))) {
          EM25_FP(pEm)->Wall_pos--;
          if (!Ck_wall_edge(pEm, ANG_90) && !Ck_wall_edge(pEm, -ANG_90) &&
              Ck_near_wall(pEm, EM25_FP(pEm)->pWall, EM25_FP(pEm)->Wall_pos)) {
            pEm->Routine_1 = 10;
            SET_ROUTINE_2_3(pEm, 0, 0);
            EM25_FP(pEm)->Cont_flg = 1;
          }
        }
      } else {
        pEm->Routine_1 = 4;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
    }
    if (EM25_FP(pEm)->Jump_ok && (long)pEm->L_pl < 3500 && !(Rnd() & 3)) {
      SET_ROUTINE(pEm, RT_MOVE, 0xC, 0, 0);
    }
  }
}

void Em25_mv071(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Spd_x = 100;
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      break;
    case 2:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Timer0 = (Rnd() & 0x1f) + 45;
      pEm->Routine_2 = 3;
    case 3:
      Dir = Em25_goto00(pEm, 64);
      pEm->Cdir_y += Dir;
      Joint_move(pEm, Kan, Seq, 0x200);
      if (!Dir) {
        pEm->Routine_2 = 4;
      }
      if (!pEm->Timer0--) {
        pEm->Routine_2 = 6;
      }
      break;
    case 4:
      SET_MOTION(pEm, 5, 0, 7, 0);
      pEm->Routine_2 = 5;
      pEm->Timer0 = (Rnd() & 0x1f) + 10;
      pEm->Timer2 = 1;
      pEm->Spd_x = 300;
    case 5:
      pEm->Cdir_y += Em25_goto00(pEm, 16);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      Joint_move(pEm, Kan, Seq, 0x200);
      if (!--pEm->Timer2 && EM25_FP(pEm)->Poison_ok) {
        Snd_se_enem(3, pEm);
        Set_poison(pEm, 2, pEm->Cdir_y + EM25_FP(pEm)->Flip);
        pEm->Timer2 = 12;
      }
      if (!pEm->Timer0-- || Em25_goto00(pEm, ANG_45) || (pEm->Sca_info & SCAF_HIT_WALL) || pEm->At_em_no != 255) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      SET_MOTION(pEm, 7, 0, 7, 0);
      pEm->Spd_x = 100;
      pEm->Routine_2 = 7;
    case 7:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      EM25_FP(pEm)->at_cnt = 60;
      break;
  }
  Set_foot_se(pEm);
}

void (*Em25_mv0c_tbl[3])() = {Em25_mv0c00, Em25_dm_ftl111, Em25_dm_ftl112};

void (*move_wall_tbl[8])() = {Em25_Mv_wall000, Em25_Mv_wall10, Em25_Mv_wall200, Em25_Mv_wall30, Em25_Mv_wall40, Em25_Mv_wall50, Em25_Mv_wall60, Em25_Mv_wall70};

short ceil_turn_tbl[8] = {64, -64, 64, -64, 32, -64, 64, -32};

void (*move_wallset_tbl[8])() = {Em25_Mv_wall001, Em25_Mv_wall10, Em25_Mv_wall201, Em25_Mv_wall30, Em25_Mv_wall40, Em25_Mv_wall50, Em25_Mv_wall60, Em25_Mv_wall70};

void (*Em25_dm[32])() = {Em25_dm_nml, Em25_dm_nml, Em25_dm_nml, Em25_dm_ftl, Em25_dm_ftl, Em25_dm05, Em25_dm06, Em25_dm07, Em25_dm08, Em25_dm_ftl, Em25_dm0a, Em25_dm_nml, Em25_dm_nml, Em25_dm0a, Em25_dm0a, Em25_dm_ftl, Em25_dm_nml, Em25_dm_nml, Em25_dm_ftl, Em25_dm_nml, Em25_dm_ftl, Em25_dm05, Em25_dm06, Em25_dm05, Em25_dm08, Em25_dm_ftl, Em25_dm05, Em25_dm_nml, Em25_dm05, Em25_dm05, Em25_dm05, Em25_dm05};

void (*dmg_nml_tbl[4])() = {Em25_dm_nml00, Em25_dm_nml10, Em25_dm_nml20, Em25_dm_nml20};

void (*dmg_ftl_tbl[4])() = {Em25_dm_ftl00, Em25_dm_ftl10, Em25_dm_ftl20, Em25_dm_ftl20};

void *dm_ftl11_tbl[3] = {Em25_dm_ftl110, Em25_dm_ftl111, Em25_dm_ftl112};

void *dm_ftl21_tbl[3] = {Em25_dm_ftl210, Em25_dm_ftl211, Em25_dm_ftl112};

void (*em25_die_tbl[31])() = {Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_ftl, Em25_Die_ftl, Em25_Die_gnml, Em25_Die_fire, Em25_Die_H2SO4, Em25_Die_freeze, Em25_Die_ftl, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_ftl, Em25_Die_nml, Em25_Die_nml, Em25_Die_ftl, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_gnml, Em25_Die_freeze, Em25_Die_nml, Em25_Die_gnml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml};

void (*die_nml_tbl[4])() = {Em25_Die_nml00, Em25_Die_nml10, Em25_Die_nml20, Em25_Die_nml20};

void (*die_nml10_tbl[3])() = {Em25_Die_nml100, Em25_Die_nml101, Em25_Die_nml102};

SVECTOR shibuki_tbl[8] = {{0, 0, 0, 0}, {250, 0, 500, 0}, {250, 0, -500, 0}, {500, 0, 1000, 0}, {500, 0, -1000, 0}, {750, 0, 500, 0}, {750, 0, -500, 0}, {1000, 0, 0, 0}};

void (*die_nml20_tbl[3])() = {Em25_Die_nml200, Em25_Die_nml201, Em25_Die_nml102};

void (*die_ftl_tbl[4])() = {Em25_Die_ftl00, Em25_Die_ftl10, Em25_Die_ftl20, Em25_Die_ftl20};

void (*die_ftl20_tbl[3])() = {Em25_Die_ftl200, Em25_Die_nml201, Em25_Die_nml102};

static uchar blood_id_tbl[0x5C] = {0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0xFF, 0x09, 0x01, 0x02, 0x00, 0x08, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0xFF, 0x85, 0x02, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x85, 0x02, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x83, 0x15, 0x00, 0x00, 0x0C, 0x00, 0x00, 0x00, 0x83, 0x15, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x1A, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x86, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x83, 0x13, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

void Em25_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Cdir_y &= 0xfff;
      pEm->Timer0 = (EM25_FP(pEm)->Sc_dir - pEm->Cdir_y) & 0xfff;
      pEm->Timer1 = 24;
      if (pEm->Timer0 & 0x800) {
        pEm->Timer0 = (pEm->Cdir_y - EM25_FP(pEm)->Sc_dir) & 0xfff;
        pEm->Timer1 = -pEm->Timer1;
      }
      SET_MOTION(pEm, 3, 0, 7, 0);
    case 1:
      if (pEm->Timer0 > 0) {
        pEm->Cdir_y += pEm->Timer1;
        pEm->Timer0 -= 24;
      } else {
        pEm->Routine_2 = 2;
        pEm->Cdir_y = EM25_FP(pEm)->Sc_dir;
      }
      Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      pEm->Routine_2 = 3;
      pEm->Spd_x = 25;
      pEm->Spd_z = 0;
      SET_MOTION(pEm, 0xE, 0, 7, 0);
    case 3:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        EM25_FP(pEm)->Place = 2;
        pEm->Spd_x = 450;
        Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
        pEm->Pos_y += 1250;
        pEm->At_w = pEm->At_d = 600;
        pEm->Ofs_y = -600;
        EM25_FP(pEm)->Down_point = pEm->Pos_y;
        EM25_FP(pEm)->Cont_flg = 0;
        Em25_Mv_wall000(pEm, Kan, Seq);
      } else {
        if (pEm->At_w > 200) {
          pEm->At_w -= 100;
          pEm->At_d = pEm->At_w;
        }
        if (pEm->Ofs_y > -1800) {
          pEm->Ofs_y -= 50;
        }
      }
      break;
  }
  Set_foot_se(pEm);
}

void Em25_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->pPartner;
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 2, 0, 7, 0);
    pEm->Timer0 = 60;
    pEm->Timer1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 64);
  }
  pEm->Cdir_y += pEm->Timer1;
  Joint_move(pEm, Kan, Seq, 0x200);
  Set_foot_se(pEm);
  Em25_foot_set(pEm, 1);
  pEm->Spd_x += Em25_mv01_tbl[0][2];
  if (!--pEm->Timer0) {
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  }
  if (!(pEm->Sca_info & SCAF_HIT_WALL)) {
    Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
  }
}

void Em25_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em25_mv0c_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Em25_mv0c00(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, 1, 0, 3, 0);
  pFp->Jump_flg = 1;
  pFp->Flip = 0;
  pEm->Damage_cnt |= DAMAGE_LOCK;
}

static void Em25_Move_walldown(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  (*move_wall_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em25_wall_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Cdir_x = pEm->Cdir_y;
    pEm->Cdir_z = 0;
  } else {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = ANG_90;
  }
  pEm->At_w = pEm->At_d = 600;
  pEm->Ofs_y = -600;
  EM25_FP(pEm)->Sc_dir = 0;
  EM25_FP(pEm)->Kage_routine = 1;
  SET_MOTION(pEm, 0, 0, 3, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
}

void Em25_Mv_wall000(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long dist;
  long water;
  ENEMY_WORK *pTg;

  Em25_wall_init(pEm, Kan, Seq);
  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  dist = pTg->Pos_y - pEm->Pos_y;
  if (dist > 3500) {
    water = Water_ck(pEm->Pos_x, pEm->Pos_z);
    if (water >= pEm->Ground) {
      pEm->Timer0 = (dist - 3500) / 100;
    } else {
      if ((pEm->Timer0 = (water - 2200 - pEm->Pos_y) / 100) < 0) {
        pEm->Timer0 = 0;
      }
    }
    if (pEm->Timer0) {
      pEm->Timer0 += Rnd() & 3;
      pEm->Routine_1 = 1;
      SET_ROUTINE_2_3(pEm, 0, 0);
      EM25_FP(pEm)->Em_next = 2;
      return;
    }
  }
  pEm->Routine_1 = 2;
  SET_ROUTINE_2_3(pEm, 1, 0);
  pEm->Timer0 = (Rnd() & 0xf) + 30;
}

void Em25_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = 100;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    SET_MOTION(pEm, 2, 0, 3, 0);
  }
  if (pEm->Timer0) {
    Em25_add_speed(pEm, 0, 0, 0);
    pEm->Timer0--;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  Set_foot_se(pEm);
  if (!pEm->Timer0) {
    pEm->Routine_1 = EM25_FP(pEm)->Em_next;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Timer0 = (Rnd() & 0xf) + 15;
  }
}

void Em25_Mv_wall200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 0, 0, 3, 0);
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  if (!--pEm->Timer0) {
    if (EM25_PL_LEN(pEm) < 3000 && (1 << (Rnd() & 0xf) & 0x340) && EM25_FP(pEm)->Poison_ok) {
      pEm->Routine_1 = 7;
    } else {
      pEm->Routine_1 = 3;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

void Em25_Mv_wall30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer1 = Ck_wall_to_pl(pEm, 32);
      if (!pEm->Timer1 && EM25_FP(pEm)->Poison_ok) {
        pEm->Routine_1 = 7;
        SET_ROUTINE_2_3(pEm, 0, 0);
        break;
      }
      pEm->Timer0 = pEm->Timer1 > 0 ? ANG_90 : -ANG_90;
      if (!EM25_FP(pEm)->Wall_pos) {
        pEm->Timer0 = -pEm->Timer0;
      }
    case 1:
      pEm->Routine_2 = 2;
      pEm->Timer2 = (Rnd() & 0xf) + 15;
      SET_MOTION(pEm, 2, 0, 3, 0);
    case 2:
      Em25_wall_rot(pEm, pEm->Timer1);
      if ((EM25_FP(pEm)->Sc_dir & 0xfff) == (pEm->Timer0 & 0xfff)) {
        pEm->Routine_1 = 6;
        SET_ROUTINE_2_3(pEm, 0, 0);
        break;
      }
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 3;
        pEm->Timer2 = (Rnd() & 0xf) + 1;
        SET_MOTION(pEm, 0, 0, 3, 0);
      }
      break;
    case 3:
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 1;
      }
      break;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  Set_foot_se(pEm);
}

void Em25_Mv_wall40(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort dd;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer1 = !EM25_FP(pEm)->Em_next ? ceil_turn_tbl[Rnd() & 7] : 64;
      EM25_FP(pEm)->Cont_flg = 1;
    case 1:
      pEm->Routine_2 = 2;
      if (!EM25_FP(pEm)->Em_next) {
        pEm->Timer2 = (Rnd() & 0xf) + 15;
      } else {
        pEm->Timer2 = -1;
      }
      if (__abs(pEm->Timer1) == 32) {
        SET_MOTION(pEm, 2, 0, 3, 0);
      } else {
        SET_MOTION(pEm, 1, 0, 3, 0);
      }
    case 2:
      Em25_wall_rot(pEm, pEm->Timer1);
      dd = __abs(pEm->Timer1);
      if (((EM25_FP(pEm)->Sc_dir & 0xfff) - ANG_180 + dd & 0xfff) <= dd + dd) {
        pEm->Routine_2 = 5;
      }
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 3;
        pEm->Timer2 = (Rnd() & 0xf) + 15;
        SET_MOTION(pEm, 0, 0, 3, 0);
      }
      break;
    case 3:
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 1;
      }
      break;
    case 4:
    case 5:
      pEm->Routine_2 = 6;
      EM25_FP(pEm)->Sc_dir = ANG_180;
      EM25_FP(pEm)->Cont_flg = 1;
      pEm->Spd_x = 100;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      SET_MOTION(pEm, 2, 0, 3, 0);
      break;
    case 6:
      Em25_add_speed(pEm, 0, 0, 0);
      if (pEm->Pos_y <= EM25_FP(pEm)->Down_point) {
        pEm->Pos_y = EM25_FP(pEm)->Down_point;
        pEm->Routine_1 = 5;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      break;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
  Set_foot_se(pEm);
}

void Em25_Mv_wall50(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dist;

  Dist = 9999;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      if (EM25_FP(pEm)->Wall_pos & 1) {
        pEm->Spd_x = 0;
        pEm->Spd_y = 25;
      } else {
        pEm->Spd_x = 25;
        pEm->Spd_y = 0;
      }
      pEm->Spd_z = 0;
      pEm->At_w = pEm->At_d = 600;
      pEm->Ofs_y = -600;
      SET_MOTION(pEm, 0, 0, 3, 0);
    case 1:
      pTg = EM25_FP(pEm)->pPartner;
      if (pTg && pTg->Routine_0 != RT_DEAD) {
        Dist = SquareRoot0((pEm->Pos_x - pTg->Pos_x) * (pEm->Pos_x - pTg->Pos_x) +
                           (pEm->Pos_z - pTg->Pos_z) * (pEm->Pos_z - pTg->Pos_z));
        if (EM25_FP(pTg)->Place != 1) {
          Dist = 9999;
        }
      }
      if (Dist > 2500) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 0xE, 0, 3, 0);
      }
      Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      Add_speedXYZ(pEm, 0, EM25_FP(pEm)->Sc_dir);
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        EM25_FP(pEm)->Place = 1;
        EM25_FP(pEm)->Flip = ANG_180;
        if (EM25_FP(pEm)->Wall_pos & 1) {
          pEm->Cdir_y = pEm->Cdir_x + ANG_180;
        } else {
          pEm->Cdir_y += ANG_180;
        }
        pEm->Cdir_x = 0;
        pEm->Cdir_z = ANG_180;
        EM25_FP(pEm)->Nowall_cnt = 150;
        pEm->Pos_y -= 475;
        pEm->Spd_x = 1225;
        Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
        pEm->At_w = pEm->At_d = 500;
        pEm->Ofs_y = -1910;
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        EM25_FP(pEm)->Cont_flg = 0;
        EM25_FP(pEm)->Kage_routine = 0;
      } else if (pEm->At_w > 500) {
        pEm->At_w -= 100;
        pEm->At_d = pEm->At_w;
      }
      break;
  }
  Set_foot_se(pEm);
}

void Em25_Mv_wall60(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0xf) + 30;
      pEm->Spd_x = 300;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      SET_MOTION(pEm, 4, 0, 3, 0);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 5, 0, 3, 0);
      }
      break;
    case 2:
      Em25_add_speed(pEm, 0, 0, 0);
      Joint_move(pEm, Kan, Seq, 0x400);
      if (Ck_wall_edge(pEm, EM25_FP(pEm)->Sc_dir) || pEm->At_em_no != 0xff || (pEm->Sca_info & SCAF_HIT_WALL)) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 7, 0, 3, 0);
      }
      if (Em25_atck_ck(pEm, 2000, 4300)) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 7, 0, 3, 0);
      }
      break;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_1 = 4;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
  }
  Set_foot_se(pEm);
}

void Em25_Mv_wall70(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short type;
  short ptype;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = 16;
      SET_MOTION(pEm, 1, 0, 3, 0);
    case 1:
      type = Ck_wall_to_pl(pEm, 64);
      Em25_wall_rot(pEm, type);
      if (!type || !--pEm->Timer0) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 0xB, 0, 3, 0);
        ptype = EM25_PL_LEN(pEm) < 3000 ? 0x81 : 0x80;
        Set_poison(pEm, ptype, Get_wallshot(pEm));
      }
      Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_1 = 4;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
    case 3:
      if (Em25_mv08sp(pEm, Kan, Seq)) {
        pEm->Routine_1 = 4;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
  }
  Em_seq_sound(pEm);
}

static short Get_wallshot(ENEMY_WORK *pEm) {
  short dir;

  dir = EM25_FP(pEm)->Sc_dir;
  if (EM25_FP(pEm)->Wall_pos == 0) {
    dir = -dir;
  }
  return (EM25_FP(pEm)->Wall_pos * ANG_90 + (dir - (dir >> 2))) & 0xfff;
}

void Em25_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*move_wallset_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

void Em25_Mv_wall001(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Cdir_x = pEm->Cdir_y;
    pEm->Cdir_z = 0;
  } else {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = ANG_90;
  }
  pEm->At_w = pEm->At_d = 600;
  pEm->Ofs_y = -600;
  EM25_FP(pEm)->Sc_dir = 0;
  EM25_FP(pEm)->Kage_routine = 1;
  SET_MOTION(pEm, 0, 0, 3, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  pEm->Routine_1 = 2;
  SET_ROUTINE_2_3(pEm, 0, 0);
}

void Em25_Mv_wall201(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Joint_move(pEm, Kan, Seq, 0x400);
  if (EM25_PL_LEN(pEm) < 7200 ||
      Ck_near_wall(pEm, EM25_FP(pEm)->pWall, EM25_FP(pEm)->Wall_pos)) {
    if (EM25_PL_LEN(pEm) < 3000 && EM25_FP(pEm)->Poison_ok) {
      pEm->Routine_1 = 7;
    } else {
      pEm->Routine_1 = 3;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

void Em25_ofs_set(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  short Dir;

  Sv.vx = 1400;
  Sv.vz = 0;
  Dir = EM25_FP(pEm)->Sc_dir;
  if (EM25_FP(pEm)->Wall_pos) {
    Dir = -Dir;
  }
  Rot_vector(Dir, &Sv, &Sv);
  pEm->Ofs_x = Sv.vx;
  pEm->Ofs_z = Sv.vz;
}

static void Em25_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    EM25_FP(pEm)->Dmg_type = pEm->Damage_no;
  }
  if (!pEm->Water) {
    pEm->Water = Water_ck(pEm->Pos_x, pEm->Pos_z);
  }
  Em25_dm[pEm->Damage_no - 1](pEm, Kan, Seq);
}

void Em25_dm_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*dmg_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

void Em25_dm_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 1, 0, 3, 0);
      if (EM25_FP(pEm)->Dmg_type != 1) {
        Set_blood(pEm, 0, 0);
      }
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      if (!(pEm->Damage_no - 1) || !(pEm->Damage_flg & DMGF_RANGE_MASK)) {
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      } else {
        SET_ROUTINE_W(pEm, (next_rtn_tbl[Rnd() & 7] << 8) + RT_MOVE);
      }
      break;
  }
}

void Em25_dm_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    SET_ROUTINE_W(pEm, (pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + RT_MOVE + (pFp->Rno3_bak << 24));
    if (EM25_FP(pEm)->Dmg_type != 1) {
      Set_blood(pEm, 0, 0);
    }
    Em25_Move(pEm, Kan, Seq);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 1, 0, 3, 0);
      if (EM25_FP(pEm)->Dmg_type != 1) {
        Set_blood(pEm, 0, 0);
      }
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      if (!(pEm->Damage_no - 1) || !(pEm->Damage_flg & DMGF_RANGE_MASK)) {
        SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      } else {
        SET_ROUTINE_W(pEm, (next_rtn_tbl[Rnd() & 7] << 8) + RT_MOVE);
      }
      break;
  }
}

void Em25_dm_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 1, 0);
  }
  if (pFp->Cont_flg) {
    SET_ROUTINE_W(pEm, (pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + RT_MOVE + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
  } else {
    pFp->Em_next = 1;
    SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
  }
}

void Em25_dm_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*dmg_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

void Em25_dm_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 1, 0, 3, 0);
    Foot_break_set(pEm);
  case 1:
    pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
    break;
  case 2:
    SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
    break;
  }
}

void Em25_dm_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    Foot_break_set(pEm);
    SET_ROUTINE_W(pEm, (pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + RT_MOVE + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
    return;
  }
  if (!(pEm->Type & EM25_TYPE_KEEP_HOLD)) {
    (*(void (**)())&dm_ftl11_tbl[pEm->Routine_2])(pEm, Kan, Seq);
  } else {
    Em25_dm_ftl12(pEm, Kan, Seq);
  }
}

void Em25_dm_ftl110(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Timer0 = ANG_180;
  SET_MOTION(pEm, 1, 0, 3, 0);
  pFp->Jump_flg = 1;
  pFp->Flip = 0;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  Foot_break_set(pEm);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 1) + 1);
}

void Em25_dm_ftl111(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Add_speedXYZ(pEm, 0, pEm->Timer0);
  pEm->Spd_y += 40;
  if (pEm->Timer0) {
    pEm->Cdir_z += ANG_45;
    pEm->Timer0 -= ANG_45;
    pEm->Ofs_y = 0;
  }
  if (pEm->Pos_y >= pEm->Ground) {
    pEm->At_w = pEm->At_d = 1000;
    pEm->Pos_y = pEm->Ground;
    if (!pEm->Timer0) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 9, 0, 3, 0);
    }
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? 6 : 5, pEm);
  } else if (pEm->At_w < 1000) {
    pEm->At_w += 50;
    if (pEm->At_w >= 1000) {
      pEm->At_w = 1000;
    }
    pEm->At_d = pEm->At_w;
  }
  Joint_move(pEm, Kan, Seq, 0x400);
}

void Em25_dm_ftl112(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (Joint_move(pEm, Kan, Seq, 0x400)) {
    pFp->Jump_flg = 0;
    pFp->Place = 0;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  }
}

void Em25_dm_ftl12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  if (!pEm->Routine_2) {
    Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 1) + 1);
  }
  pFp = EM25_FP(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 1, 0, 3, 0);
      Foot_break_set(pEm);
    case 1:
      pEm->Routine_2 += Joint_move(pEm, Kan, Seq, 0x400);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, 9, 0, 0);
      break;
  }
}

void Em25_dm_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    Foot_break_set(pEm);
    SET_ROUTINE_W(pEm, (pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + RT_MOVE + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
    return;
  }
  if (!(pEm->Type & EM25_TYPE_KEEP_HOLD)) {
    (*(void (**)())&dm_ftl21_tbl[pEm->Routine_2])(pEm, Kan, Seq);
    return;
  }
  Foot_break_set(pEm);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 1) + 1);
  pFp->Em_next = 1;
  SET_ROUTINE(pEm, RT_MOVE, 4, 0, 0);
}

void Em25_dm_ftl210(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, 1, 0, 3, 0);
  pFp->Jump_flg = 1;
  pFp->Flip = 0;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  Foot_break_set(pEm);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 1) + 1);
  Joint_move(pEm, Kan, Seq, 0x400);
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->Pos_x = pEm->At_pos_x;
  pEm->Pos_z = pEm->At_pos_z;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  pEm->Damage_cnt |= DAMAGE_LOCK;
}

void Em25_dm_ftl211(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Em25_add_speed(pEm, pEm->Timer0, pEm->Timer1, 0);
  pEm->Spd_x += 40;
  if (pEm->Pos_y + 400 >= pEm->Ground) {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = 0;
    pEm->Cdir_y = -(EM25_FP(pEm)->Sc_dir + (EM25_FP(pEm)->Wall_pos << 10) * (EM25_FP(pEm)->Wall_pos & 1));
    pEm->Pos_y = pEm->Ground;
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, 9, 0, 3, 0);
    Joint_move(pEm, Kan, Seq, 0x400);
    pEm->At_w = pEm->At_d = 1000;
    pEm->Ofs_y = 0;
    EM25_FP(pEm)->Kage_routine = 0;
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? 6 : 5, pEm);
  }
}

void Em25_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;

  if (!pEm->Routine_2) {
    Set_blood(pEm, hitmark_tbl00[Rnd() & 3], 3);
    i = Rnd() & 7;
    if (!(EM25_FP(pEm)->Foot_flg & 1 << i)) {
      Set_blood(pEm, i * 2 + 3, 3);
    }
  }
  (*dmg_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

void Em25_dm05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ulong i;
  ulong n;

  pEm->Routine_1 = 7;
  (*dmg_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  for (i = 0; i < 2 - ((pEm->Damage_flg & DMGF_RANGE_MASK) >> 2); i++) {
    n = (Rnd() & 0xf) + 3;
    pP = &pEm->pSin_parts_ptr[n];
    if ((pP->Be_flg & PBE_ACTIVE) && !(pP->Be_flg2 & BE2_BOMB)) {
      Set_blood(pEm, n, 5);
    }
  }
}

void Em25_dm06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;
  PARTS_W *pP;
  ulong i;
  ulong n;

  if (!(pEm->Status_flg & ACT_BURNING)) {
    pFp = EM25_FP(pEm);
    for (i = 0; i < 5; i++) {
      n = (Rnd() & 0xf) + 3;
      pP = &pEm->pSin_parts_ptr[n];
      if ((pP->Be_flg & PBE_ACTIVE) && !(pP->Be_flg2 & BE2_BOMB)) {
        Set_blood(pEm, n, 5);
      }
    }
  }
  pEm->Status_flg |= ACT_BURNING;
  for (i = 0; i < 20; i++) {
    pP = &pEm->pSin_parts_ptr[i];
    pP->Be_flg2 &= ~BE2_COAT_LIT;
  }
  pEm->Routine_1 = 2;
  (*dmg_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

void Em25_dm07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong base;
  ulong no;
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  no = Rnd() & 7;
  base = no * 2 + 3;
  if (pFp->Foot_cnt > 2 && !(pFp->Foot_flg & 1 << no)) {
    pFp->Foot_flg |= 1 << no;
    pFp->Foot_cnt--;
    pP_ptr = &pEm->pSin_parts_ptr[base] + 1;
    pP_ptr->Poly_rgb = 0x101f3f;
    pP_ptr->Old_x = pEm->Cdir_y + ANG_180;
    pP_ptr->Timer3 = 0;
    pP_ptr->Old_z = 100;
    pP_ptr->Old_y = 0;
    pP_ptr->Timer1 = 30;
  }
  pP_ptr = &pEm->pSin_parts_ptr[base];
  pP_ptr->Poly_rgb = 0x102f4f;
  if ((pP_ptr->Be_flg & PBE_ACTIVE) && !(pP_ptr->Be_flg2 & BE2_BOMB)) {
    Set_blood(pEm, base, 7);
  }
  pEm->Routine_1 = 2;
  (*dmg_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

void Em25_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong base;
  ulong no;

  if (!(pEm->Status_flg & ACT_COATED)) {
    pEm->Be_flg |= BE_COAT;
    pEm->Coat_x = 0;
    pEm->Coat_y = 0;
    pEm->Coat_z = -0x1000;
    pEm->Coat_type = 0x40;
    pP_ptr = &pEm->pSin_parts_ptr[0];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[1];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[2];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[3];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[4];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[5];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[6];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[11];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[12];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
    pP_ptr = &pEm->pSin_parts_ptr[13];
    pP_ptr->Be_flg2 |= BE2_COAT_LIT;
  }
  no = Rnd() & 7;
  base = no * 2 + 3;
  pP_ptr = &pEm->pSin_parts_ptr[base];
  if ((pP_ptr->Be_flg & PBE_ACTIVE) && !(pP_ptr->Be_flg2 & BE2_BOMB)) {
    Set_blood(pEm, base, 7);
  }
  pEm->Status_flg |= ACT_COATED;
  pEm->Routine_1 = 7;
  (*dmg_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

static void Em25_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    EM25_FP(pEm)->Dmg_type = pEm->Damage_no;
  }
  if (!pEm->Water) {
    pEm->Water = Water_ck(pEm->Pos_x, pEm->Pos_z);
  }
  em25_die_tbl[pEm->Damage_no - 1](pEm, Kan, Seq);
  Em25_float_move(pEm);
  Em_dead_flg_on(pEm);
}

void Em25_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM25_FP(pEm)->Die_weak) {
    (*die_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  } else {
    Em25_Die_nml30(pEm, Kan, Seq);
  }
}

void Em25_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 0xC, 0, 7, 0);
    if (EM25_FP(pEm)->Dmg_type != 1) {
      Set_blood(pEm, 0, 0);
    }
    pEm->At_no = 0;
  }
  Joint_move(pEm, Kan, Seq, 0x200);
  if (Get_le16(pEm->pNow_seq) & 0x100) {
    if (pEm->Water) {
      switch (EM25_FP(pEm)->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
      EM25_FP(pEm)->Hitline = -1;
      if (!EM25_FP(pEm)->Water_rno) {
        EM25_FP(pEm)->Water_rno = 3;
        EM25_FP(pEm)->Float_flg = 1;
      }
    }
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    if (!pFp->No_redie) {
      pEm->Life = 1;
      pFp->Die_weak = 1;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
  }
}

void Em25_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_nml10_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Em25_Die_nml100(ENEMY_WORK *pEm) {
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Cdir_z = 0;
  pEm->Ofs_x = 0;
  pEm->Ofs_y = 0;
  pEm->Ofs_z = 0;
  pEm->Pos_y += 800;
  SET_MOTION(pEm, 0xC, 9, 0, 0);
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 0, 0);
  }
}

void Em25_Die_nml101(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Joint_move(pEm, Kan, Seq, 0x200);
  Add_speedXYZ(pEm, 0, 0);
  pEm->Spd_y += 40;
  if (Ck_land(pEm, 0, 0, 0)) {
    pEm->Routine_2 = 2;
    pFp->Place = 0;
    pEm->At_no = 0;
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? 6 : 5, pEm);
    Em25_Die_nml1010(pEm);
    if (pFp->Hitline < 0) {
      switch (pFp->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
    }
  } else if (pEm->At_w < 1000) {
    pEm->At_w += 50;
    if (pEm->At_w >= 1000) {
      pEm->At_w = 1000;
    }
    pEm->At_d = pEm->At_w;
  }
}

void Em25_Die_nml1010(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  ulong i;

  if (EM25_FP(pEm)->Cont_flg) {
    0;
  }
  if (EM25_FP(pEm)->Hitline <= 0) {
    pP_ptr = pEm->pSin_parts_ptr;
    for (i = 0; i < 8; i++) {
      Sv.vx = pP_ptr->Workm.t[0] + shibuki_tbl[i].vx;
      Sv.vy = pEm->Water;
      Sv.vz = pP_ptr->Workm.t[2] + shibuki_tbl[i].vz;
    }
    EM25_FP(pEm)->Water_rno = 1;
    EM25_FP(pEm)->Float_flg = 1;
  }
}

void Em25_Die_nml102(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Joint_move(pEm, Kan, Seq, 0x400);
  if (Get_le16(pEm->pNow_seq) & 0x100) {
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    if (!EM25_FP(pEm)->No_redie) {
      pEm->Life = 1;
      EM25_FP(pEm)->Die_weak = 1;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
  }
}

void Em25_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_nml20_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Em25_Die_nml200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2 = 1;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, 1, 9, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  EM25_FP(pEm)->Jump_flg = 1;
  EM25_FP(pEm)->Flip = 0;
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->Pos_x = pEm->At_pos_x;
  pEm->Pos_z = pEm->At_pos_z;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 0, 0);
  }
}

void Em25_Die_nml201(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Em25_add_speed(pEm, pEm->Timer0, pEm->Timer1, 0);
  pEm->Spd_x += 40;
  if (Ck_land(pEm, 400, 0, 0)) {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = 0;
    pEm->Cdir_y = -(EM25_FP(pEm)->Sc_dir + (EM25_FP(pEm)->Wall_pos << 10) * (EM25_FP(pEm)->Wall_pos & 1));
    pEm->Routine_2 = 2;
    pFp->Place = 0;
    pEm->At_no = 0;
    SET_MOTION(pEm, 0xC, 9, 0, 0);
    Joint_move(pEm, Kan, Seq, 0x200);
    pEm->At_w = pEm->At_d = 1000;
    pEm->Ofs_y = 0;
    pFp->Kage_routine = 0;
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? 6 : 5, pEm);
    Em25_Die_nml1010(pEm);
    if (pFp->Hitline < 0) {
      switch (pFp->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
    }
  }
}

void Em25_Die_nml30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_MOTION(pEm, 0xD, 0, 7, 0);
  Joint_move(pEm, Kan, Seq, 0x200);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_WALK, (Rnd() & 3) + 1);
  Set_blood(pEm, 0, 0);
  SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  pEm->At_no = 0;
  if (EM25_FP(pEm)->Hitline < 0) {
    pEm->Pos_y = pEm->Water + 800;
  }
}

void Em25_Die_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM25_FP(pEm)->Die_weak) {
    (*die_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  } else {
    Em25_Die_ftl30(pEm, Kan, Seq);
  }
}

void Em25_Die_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->At_no = 0;
    EM25_FP(pEm)->Hitline = 1;
    SET_MOTION(pEm, 0xC, 0, 7, 0);
    Set_blood(pEm, 19, 1);
    Die_break_set(pEm);
    Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_WALK, (Rnd() & 3) + 6);
  }
  Joint_move(pEm, Kan, Seq, 0x200);
  if (Get_le16(pEm->pNow_seq) & 0x100) {
    if (pEm->Water) {
      switch (EM25_FP(pEm)->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
      EM25_FP(pEm)->Hitline = -1;
      if (!EM25_FP(pEm)->Water_rno) {
        EM25_FP(pEm)->Water_rno = 3;
        EM25_FP(pEm)->Float_flg = 1;
      }
    }
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
}

static void Em25_Die_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Set_blood(pEm, 19, 1);
    Die_break_set(pEm);
    Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 3) + 6);
  }
  Em25_Die_nml10(pEm, Kan, Seq);
}

void Em25_Die_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_ftl20_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Em25_Die_ftl200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2 = 1;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, 1, 9, 0, 0);
  Joint_move(pEm, Kan, Seq, 0x400);
  EM25_FP(pEm)->Jump_flg = 1;
  EM25_FP(pEm)->Flip = 0;
  pEm->Pos_x = pEm->At_pos_x;
  pEm->Pos_z = pEm->At_pos_z;
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  Die_break_set(pEm);
  Set_blood(pEm, 19, 1);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_FALL, (Rnd() & 3) + 6);
}

void Em25_Die_ftl30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_MOTION(pEm, 0xD, 0, 7, 0);
  Joint_move(pEm, Kan, Seq, 0x200);
  Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_WALK, (Rnd() & 3) + 6);
  Set_blood(pEm, 0x13, 1);
  Die_break_set(pEm);
  pEm->At_no = 0;
  SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  if (EM25_FP(pEm)->Hitline < 0) {
    pEm->Pos_y = pEm->Water + 800;
  }
}

static void Die_break_set(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong i;

  pEm->Neck_flg |= NECK_OFF;
  pP = &pEm->pSin_parts_ptr[19];
  pP->Be_flg2 |= BE2_BOMB;
  pP->Be_flg |= PBE_KEEP_WORKM;
  BOMB_FP(pP)->V0_x = pEm->Cdir_y + ANG_180;
  BOMB_FP(pP)->Cnt0 = 0;
  BOMB_FP(pP)->V0_z = 0;
  BOMB_FP(pP)->V0_y = -240;
  BOMB_FP(pP)->G = 15;
  BOMB_FP(pP)->Gxz = 0;
  pP->Poly_rgb = 0x2f2f2f;
  Set_blood(pEm, 19, 1);
  for (i = 0; i < 4; i++) {
    Set_blood(pEm, 19, 2);
  }
}

void Em25_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;
  ulong d1;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    d1 = pEm->Water ? 5 : 4;
    Set_blood(pEm, 0, d1);
    for (i = 0; i < 3; i++) {
      d0 = (Rnd() & 0xf) + 3;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if ((pP_ptr->Be_flg & PBE_ACTIVE) && !(pP_ptr->Be_flg2 & BE2_BOMB)) {
        Set_blood(pEm, d0, d1);
        Set_blood(pEm, d0, 5);
      }
    }
  }
  Em25_Die_ftl(pEm, Kan, Seq);
}

void Em25_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;
  ulong d1;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    d1 = pEm->Water ? 5 : 4;
    Set_blood(pEm, 0, d1);
    for (i = 0; i < 4; i++) {
      d0 = (Rnd() & 0xf) + 3;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if ((pP_ptr->Be_flg & PBE_ACTIVE) && !(pP_ptr->Be_flg2 & BE2_BOMB)) {
        Set_blood(pEm, d0, d1);
        Set_blood(pEm, d0, 5);
      }
    }
    Chg_modelcol(pEm, 0x202f2f);
  }
  for (i = 0; i < 20; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Be_flg2 &= ~BE2_COAT_LIT;
  }
  Em25_Die_nml(pEm, Kan, Seq);
}

void Em25_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    pP_ptr = &pEm->pSin_parts_ptr[19];
    Chg_modelcol(pEm, 0x101f3f);
    Set_blood(pEm, 19, 7);
    Set_blood(pEm, 0, 6);
    Set_blood(pEm, 1, 6);
    EM25_FP(pEm)->No_redie = 1;
  }
  if (!EM25_FP(pEm)->Die_weak) {
    (*die_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  } else {
    SET_MOTION(pEm, 0xD, 0, 7, 0);
    Joint_move(pEm, Kan, Seq, 0x200);
    Em25_Set_child(pEm, TYPE_NO_TARGET | EM26_TYPE_WALK, (Rnd() & 3) + 1);
    Set_blood(pEm, 0, 0);
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    pEm->At_no = 0;
    if (EM25_FP(pEm)->Hitline < 0) {
      pEm->Pos_y = pEm->Water + 800;
    }
  }
}

void Em25_Die_freeze(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong base;
  ulong no;

  pEm->Be_flg |= BE_COAT;
  pEm->Coat_type = 0x40;
  pP_ptr = &pEm->pSin_parts_ptr[0];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[4];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[6];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[10];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[12];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[14];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[15];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[17];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[18];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  pP_ptr = &pEm->pSin_parts_ptr[19];
  pP_ptr->Be_flg2 |= BE2_COAT_FLAT;
  no = Rnd() & 7;
  base = no * 2 + 3;
  pP_ptr = &pEm->pSin_parts_ptr[base];
  if ((pP_ptr->Be_flg & PBE_ACTIVE) && !(pP_ptr->Be_flg2 & BE2_BOMB)) {
    Set_blood(pEm, base, 7);
  }
  Em25_Die_nml(pEm, Kan, Seq);
}

void Em25_Scenario(void) {
}

void Em25_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 == 0) {
    if (Joint_move(pEm, Kan, Seq, 0x200)) {
      pEm->Routine_1 = 1;
      pEm->Timer2 = (Rnd() & 0x1f) + 30;
    }
  } else if (--pEm->Timer2 == 0) {
    SET_MOTION(pEm, 0xD, 0, 7, 0);
    pEm->Routine_1 = 0;
  }
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    EM25_FP(pEm)->Kage_routine = 2;
    pEm->Timer1 = 0;
  }
  if (EM25_FP(pEm)->Hitline < 0) {
    Em25_float_move(pEm);
    switch (pEm->Routine_3) {
      case 0:
        pEm->Routine_3 = 1;
        pEm->Spd_y = 160;
      case 1:
        pEm->Pos_y += pEm->Spd_y;
        pEm->Spd_y -= 40;
        if (pEm->Spd_y < -160) {
          pEm->Routine_3 = 2;
        }
        break;
      case 2:
        pEm->Pos_y = pEm->Water + 800 + float_fy[(pEm->Timer1++ & 0x3f) >> 3];
        break;
    }
  }
  pEm->Pos_y < PL->Pos_y;
}

void Em25_kage_move(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  switch (EM25_FP(pEm)->Kage_routine) {
    case 0:
      if (!Water_ck(pEm->Pos_x, pEm->Pos_z)) {
        pEm->Be_flg &= ~BE_NO_SHADOW;
        pEm->Ground = Sca_get_ground((VECTOR *)&pEm->At_pos_x, 800, 0x200, 8);
        break;
      }
    case 1:
      pEm->Be_flg |= BE_NO_SHADOW;
      break;
    case 2:
      if (Water_ck(pEm->Pos_x, pEm->Pos_z)) {
        break;
      }
      EM25_FP(pEm)->Kage_routine = 3;
      pKage->Prim[0].Code &= Swap32(0xff000000);
      pKage->Prim[0].Code |= Swap32(0xbf407f);
      pKage->Prim[1].Code &= Swap32(0xff000000);
      pKage->Prim[1].Code |= Swap32(0xbf407f);
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Timer3 = 90;
    case 3:
      pKage->Half_x += 8;
      pKage->Half_z += 8;
      if (!--pEm->Timer3) {
        EM25_FP(pEm)->Kage_routine = 4;
      }
      break;
    case 4:
      break;
  }
}

static void Em25_float_move(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (!pFp->Water_rno) {
    return;
  }
  if (!pEm->Water) {
    pFp->Hitline = 1;
    pFp->Float_flg = 0;
    pEm->Pos_y = pEm->Ground;
    return;
  }
  switch (pFp->Water_rno) {
    case 1:
      pFp->Water_rno = 2;
      pEm->Spd_y = 140;
      pFp->Water_ofs_y = 0;
    case 2:
      pFp->Water_ofs_y += pEm->Spd_y;
      pEm->Pos_y = pEm->Water + 800 + pFp->Water_ofs_y;
      pEm->Spd_y -= 15;
      if (pEm->Spd_y <= 0) {
        if (pEm->Spd_y < -70) {
          pEm->Spd_y = -70;
        }
        if (pEm->Pos_y <= pEm->Water + 800) {
          pEm->Pos_y = pEm->Water + 800;
          pFp->Water_rno = 3;
        }
      } else if (pEm->Pos_y >= pEm->Water) {
        pEm->Pos_y = pEm->Water;
        pEm->Spd_y = 0;
      }
      break;
    case 3:
      pEm->Pos_y = pEm->Water + 800 + float_fy[(pEm->Timer1++ & 0x3f) >> 3];
      break;
  }
}

void Em25_foot_set(ENEMY_WORK *pEm, uchar Flg) {
  PARTS_W *pP_ptr;
  uchar no;
  MATRIX Tm;
  short dx;
  short dz;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &Tm);
  pP_ptr = &pP_ptr[(Flg << 3) + 4];
  no = Flg << 2;
  if (EM25_FP(pEm)->Foot_flg & 1 << no) {
    pEm->Spd_x = 0;
  } else {
    CompM(&Tm, (MATRIX *)pP_ptr[-1].M, &Tm);
    CompM(&Tm, (MATRIX *)pP_ptr->M, &Tm);
    dx = Tm.t[0] - pP_ptr->Workm.t[0];
    dz = Tm.t[2] - pP_ptr->Workm.t[2];
    pEm->Spd_x = SquareRoot0(dx * dx + dz * dz);
  }
}

short Em25_goto00(ENEMY_WORK *pEm, short Add_dir) {
  ENEMY_WORK *pPl;
  long dx;
  long dz;

  pPl = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (!EM25_FP(pEm)->Place || (EM25_FP(pEm)->Place == 1 && pPl->nFloor != pEm->nFloor)) {
    return Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, Add_dir);
  }
  dx = pPl->Pos_x - pEm->Pos_x;
  dz = pPl->Pos_z - pEm->Pos_z;
  return Goto00_ck(pEm, pEm->Pos_x - dx, pEm->Pos_z - dz, Add_dir);
}

long Ck_lock_wall(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;
  EM25_SCA *pSc;
  ushort Ck;
  ushort Dir;

  pSc = pEm->pSca_hit_data;
  pFp = EM25_FP(pEm);
  if (pSc) {
    Ck = Sca_get_dir((VECTOR *)&pEm->Pos_x, (SCA_DATA *)pSc);
    pFp->pWall = pSc;
    pFp->Sc_dir = Ck << 10;
    Dir = pEm->Cdir_y + ANG_45 & 0xfff;
    if (pFp->Sc_dir == (Dir & 0xc00) && pFp->pWall->Floor >= -pEm->Pos_y / 1800) {
      return Ck + 1;
    }
  }
  return 0;
}

static void Em25_wall_rot(ENEMY_WORK *pEm, short Dir) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Wall_pos & 1) {
    pEm->Cdir_y += Dir;
  } else {
    if (!(pFp->Wall_pos & 2)) {
      Dir = -Dir;
    }
    pEm->Cdir_x += Dir;
  }
  pFp->Sc_dir += Dir;
}

static void Em25_add_speed(ENEMY_WORK *pEm, long Add_x, long Add_y, long Add_z) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = pEm->Cdir_x + Add_x;
  Sv.vy = pEm->Cdir_y + Add_y;
  Sv.vz = pEm->Cdir_z + Add_z;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_y += Sv.vy;
  pEm->Pos_z += Sv.vz;
}

long Ck_wall_edge(ENEMY_WORK *pEm, short Scdir) {
  EM25_SCA *pSc;
  short wall;
  long edge;

  pSc = EM25_FP(pEm)->pWall;
  wall = EM25_FP(pEm)->Wall_pos;
  if (wall & 1) {
    Scdir = (wall << 10) - ANG_90 + Scdir;
    if (Scdir == ANG_90) {
      edge = Sca_get_pos(2, (short *)pSc);
      return pEm->Pos_x < edge + 2500 ? 1 : 0;
    } else {
      edge = Sca_get_pos(0, (short *)pSc);
      return pEm->Pos_x > edge - 2500 ? 1 : 0;
    }
  }
  if (Scdir == ANG_90) {
    edge = Sca_get_pos(3, (short *)pSc);
    return pEm->Pos_z > edge - 2500 ? 1 : 0;
  } else {
    edge = Sca_get_pos(1, (short *)pSc);
    return pEm->Pos_z < edge + 2500 ? 1 : 0;
  }
}

long Ck_near_wall(ENEMY_WORK *pEm, EM25_SCA *pSc, short dir) {
  long edge;
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  edge = Sca_get_pos(dir, (short *)pSc);
  if (dir & 1) {
    if (__abs(pTg->Pos_z - edge) < 3000) {
      return 1;
    }
  } else if (__abs(pTg->Pos_x - edge) < 3000) {
    return 1;
  }
  return 0;
}

short Ck_wall_to_pl(ENEMY_WORK *pEm, short Add_dir) {
  ENEMY_WORK *pPl;
  short Ck;
  short Cdir_x;
  short Cdir_y;
  short Cdir_z;

  pPl = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  Cdir_x = pEm->Cdir_x;
  Cdir_y = pEm->Cdir_y;
  Cdir_z = pEm->Cdir_z;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = EM25_FP(pEm)->Wall_pos << 10 & 0xfff;
  pEm->Cdir_z = 0;
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, Add_dir);
  pEm->Cdir_x = Cdir_x;
  pEm->Cdir_y = Cdir_y;
  pEm->Cdir_z = Cdir_z;
  return Ck;
}

void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type) {
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Sv2;
  ENEMY_WORK *pTg;
  BLOOD_TBL *tbl;
  PARTS_W *pP_ptr;
  ENEMY_WORK *pWk;
  long dir;
  long Id;
  long zoom;

  tbl = &((BLOOD_TBL *)blood_id_tbl)[type & 0x7f];
  pWk = pEm;
  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pWk->Pos_x, pWk->Pos_z);
  pP_ptr = pWk->pSin_parts_ptr;
  pP_ptr += parts;
  Id = tbl->Id & 0x7f;
  zoom = tbl->Zoom;
  if (zoom == 0xff) {
    zoom = (pEm->Damage_flg & DMGF_FREEZE) ? 6 : 1;
  }
  if (tbl->Id & 0x80) {
    Sv.vx = 0;
    Sv.vy = -100;
    Sv.vz = 0;
    Esp_call(ESP_BIT((uchar)(tbl->Zoom & 0xf), 0, tbl->Type, Id), ESP_MAG_DIR(tbl->Ofs, dir), &pP_ptr->Workm, &Sv, 0);
  } else {
    Sv.vx = 0;
    Sv.vy = dir;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv2.vx = Sv2.vy = Sv2.vz = 0;
    switch (EM25_FP(pEm)->Place) {
      case 1:
        Sv2.vy = 800;
        break;
      case 2:
      case 3:
        Sv2.vx = 400;
        break;
    }
    ApplyMatrixSV(&M, &Sv2, &Sv);
    Sv.vx += pP_ptr->Workm.t[0];
    Sv.vy += pP_ptr->Workm.t[1];
    Sv.vz += pP_ptr->Workm.t[2];
    if (type & 0x80) {
      Sv.vy = pEm->Water;
    }
    Esp_call(ESP_BIT((uchar)(zoom & 0xf), 0, tbl->Type, Id), ESP_MAG_DIR(tbl->Ofs, dir), &IDMATRIX, &Sv, 0);
  }
}

void Set_poison(ENEMY_WORK *pEm, ulong Type, short Dir) {
  MATRIX M;
  SVECTOR sv;
  SVECTOR sv2;
  PARTS_W *pP_ptr;

  Type &= 0xf2;
  pP_ptr = pEm->pSin_parts_ptr;
  if (!(Type & 0x80)) {
    pP_ptr++;
    sv.vx = 200;
    sv.vy = 0;
    sv.vz = -100;
    Esp_call(ESP_BIT(0, 0, Type, ESP_POISON), ESP_MAG_DIR(0x1000, Dir), &pP_ptr->Workm, &sv, 0);
  } else {
    sv.vx = pEm->Cdir_x;
    sv.vy = pEm->Cdir_y;
    sv.vz = pEm->Cdir_z;
    RotMatrix(&sv, &M);
    sv2.vx = 1000;
    sv2.vy = 0;
    sv2.vz = -100;
    ApplyMatrixSV(&M, &sv2, &sv);
    sv.vx += pP_ptr->Workm.t[0];
    sv.vy += pP_ptr->Workm.t[1];
    sv.vz += pP_ptr->Workm.t[2];
    Esp_call(ESP_BIT(0, 0, Type & 0x7f, ESP_POISON), ESP_MAG_DIR(0x1000, Dir), &IDMATRIX, &sv, 0);
  }
}

static inline ulong atck_ck_main(ENEMY_WORK *pEm, ulong pl, long R) {
  ENEMY_WORK *pTg;
  long dist;
  long ck;

  if (pl) {
    pTg = G.pEnemy[1];
  } else {
    pTg = PL;
    dist = pEm->L_pl;
  }
  if (dist < R && !(pTg->Damage_cnt & DAMAGE_LOCK)) {
    ck = Pl_life_down(20, 0);
    if (ck != 2) {
      Em25_Pl_to_dmg(pl, Cdir_ck(pEm, pTg));
    } else {
      Em25_Pl_to_die(pl);
    }
    return 1;
  }
  return 0;
}

ulong Em25_atck_ck(ENEMY_WORK *pEm, long R, long H) {
  if (__abs(pEm->Pos_y - PL->Pos_y) < H && atck_ck_main(pEm, 0, R)) {
    Snd_se_enem(1, pEm);
    Rumble_pulse(2, 0);
    Rumble_set(8, 200, 0);
    return 1;
  }
  if ((G.Status_flg & STAT_SUB_PLAYER) && __abs(pEm->Pos_y - G.pEnemy[1]->Pos_y) < H && atck_ck_main(pEm, 1, R)) {
    Snd_se_enem(1, pEm);
    return 1;
  }
  return 0;
}

long Foot_break_set(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong base;
  ulong no;
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Dmg_type == 14) {
    return 1;
  }
  no = Rnd() & 7;
  if (pFp->Foot_cnt > 2 && !(pFp->Foot_flg & 1 << no)) {
    pFp->Foot_flg |= 1 << no;
    pFp->Foot_cnt--;
    base = no * 2 + 3;
    for (i = base; i <= base + 1; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Be_flg2 |= BE2_BOMB;
      pP_ptr->Be_flg |= PBE_KEEP_WORKM;
      BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + ANG_180;
      BOMB_FP(pP_ptr)->Cnt0 = 0;
      BOMB_FP(pP_ptr)->V0_z = 600;
      BOMB_FP(pP_ptr)->V0_y = -120;
      BOMB_FP(pP_ptr)->G = 10;
      BOMB_FP(pP_ptr)->Gxz = -100;
      pP_ptr->Poly_rgb = 0x2f2f2f;
    }
    Set_blood(pEm, base, 1);
    return 0;
  }
  Set_blood(pEm, 19, 1);
  return 1;
}

static void Em25_Set_child(ENEMY_WORK *pEm, ushort type, uchar cnt) {
  ENEMY_WORK *pWk;
  ENEMY_WORK **ppEm;

  ppEm = &G.pEnemy[0];
  while (cnt--) {
    ppEm = Em25_child_search(ppEm);
    if (ppEm != NULL) {
      pWk = *ppEm;
      pWk->Type = type | (pEm->Water ? EM26_TYPE_WATER : 0);
      pWk->Pos_x = pWk->Old_x = pEm->At_pos_x;
      pWk->Pos_y = pWk->Old_x = pEm->At_pos_y;
      pWk->Pos_z = pWk->Old_x = pEm->At_pos_z;
      pWk->nFloor = pEm->nFloor;
      pWk->Life = 1;
      if (EM25_FP(pEm)->Place <= 1) {
        pWk->Cdir_y = Rnd() << 4;
      } else {
        pWk->Cdir_y = (Rnd() << 2) - ANG_45 + (EM25_FP(pEm)->Wall_pos << 10);
      }
      SET_ROUTINE_W(pWk, routine_tbl[(uchar)pWk->Type] << 8 | RT_MOVE);
      switch ((uchar)pWk->Type) {
      case EM26_TYPE_WALK:
      case EM26_TYPE_SWIM:
        pWk->Be_flg = BE_BLOOD(1) | BE_NO_OBA | BE_NO_OMA | BE_ACTIVE;
        pWk->nFloor = pWk->Pos_y / -1800;
        break;
      case EM26_TYPE_FALL:
      case EM26_TYPE_FALL_WATER:
        pWk->Be_flg = BE_BLOOD(1) | BE_NO_OBA | BE_NO_OMA | BE_ACTIVE;
        pWk->Spd_x = 200;
        break;
      }
      if (Water_ck(pWk->Pos_x, pWk->Pos_z)) {
        pWk->Be_flg |= BE_NO_SHADOW;
      }
    } else {
      return;
    }
  }
}

ENEMY_WORK **Em25_child_search(ENEMY_WORK **ppEm) {
  ENEMY_WORK *pWk;

  do {
    ppEm++;
    pWk = *ppEm;
    if (pWk->Id == EM_KOKUMO && pWk->Type == (TYPE_SCE | TYPE_NO_TARGET)) {
      return ppEm;
    }
  } while (ppEm != G.pEnemy_end);
  return 0;
}

static void Em25_Pl_to_dmg(ulong pl, uchar dir) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DAMAGE;
  pPl->Routine_1 = dir + 2;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static void Em25_Pl_to_die(ulong Target) {
  ENEMY_WORK *pPl;

  pPl = Target ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DIE;
  pPl->Routine_1 = 0;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;

  pTg = PL;
  EM25_FP(pEm)->Target_pl = 0;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    pTg = G.pEnemy[1];
    EM25_FP(pEm)->Target_pl = 1;
  }
  return pTg;
}

void Set_foot_se(ENEMY_WORK *pEm) {
  if (Get_le16(pEm->pNow_seq) & 0x200) {
    if (pEm->Water == 0) {
      Snd_se_enem(foot_se_tbl[EM25_FP(pEm)->Foot_se], pEm);
    } else {
      Snd_se_enem(10, pEm);
    }
    EM25_FP(pEm)->Foot_se = (EM25_FP(pEm)->Foot_se + 1) % 3;
  }
}

static void Chg_modelcol(ENEMY_WORK *pEm, ulong Rgb) {
  PARTS_W *pP_ptr;
  ulong i;

  for (i = 0; i < 20; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Poly_rgb = Rgb;
  }
}

static long Ck_land(ENEMY_WORK *pEm, long Fe, long Fg, long Fw) {
  if (pEm->Water < pEm->Ground) {
    if (pEm->Pos_y + Fe >= pEm->Water) {
      pEm->Pos_y = pEm->Water + Fw;
      EM25_FP(pEm)->Hitline = -1;
      return -1;
    }
    return 0;
  }
  if (pEm->Pos_y + Fe >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground + Fg;
    EM25_FP(pEm)->Hitline = 1;
    return 1;
  }
  return 0;
}

long Ck_em_id(ENEMY_WORK *pEm, ENEMY_WORK **ppOut, ulong Id, ulong Max) {
  ENEMY_WORK *pWk;
  ENEMY_WORK **ppEm;
  long Cnt;

  Cnt = 0;
  for (ppEm = G.pEnemy; ppEm != G.pEnemy_end; ppEm++) {
    pWk = *ppEm;
    if ((pWk->Be_flg & BE_ACTIVE) && pWk->Id == Id && pWk != pEm) {
      Cnt++;
      if (ppOut && Max) {
        *ppOut++ = pWk;
        Max--;
      }
    }
  }
  return Cnt;
}

long Sca_get_pos(long Dir, short *pSc) {
  if (pSc == 0) {
    switch (Dir) {
      case 0:
        return 0;
      case 1:
        return 0;
      case 2:
        return 3;
      case 3:
        return 0;
    }
    return 0;
  }
  switch (Dir) {
    case 0:
      return pSc[2];
    case 1:
      return pSc[1];
    case 2:
      return pSc[0];
    case 3:
      return pSc[3];
  }
  return 0;
}
