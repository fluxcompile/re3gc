#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "pad_key.h"
#include "sce.h"
#include "st_work.h"
#include "game_data.h"
#include "sys_flg.h"
#include "esp.h"
#include "debug_print.h"
#include "oba.h"
#include "screens.h"
#include "sub.h"
#include "em_sub.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pl_mv05.h"
#include "sca.h"
#include "shi_tsk.h"
#include "tmd.h"
#include "gxt.h"
#include "md_sub.h"
#include "SND.h"
#include "os_func.h"
#include "status.h"
#include "libgte.h"
#include "angle.h"
#include "sub_limb.h"
#include "em_func.h"
#include "spl_sce.h"
#include "pl_wep.h"
#include "pad.h"
#include "item_id.h"

/* The player: the move, damage and die routines. pl_mv05.c, included at the end, is the weapon move. */

/* The player model file's load area in Free_work_buf. */
#define PLD_DATA(Ofs) ((ulong)((uchar *)((ulong)(WORK_TOP + 0x4000) - 0x30000 + 0x7200) + (Ofs)))

void Pl_neck(ENEMY_WORK *pEm, ulong Lim, short Dir);
long Pl_stairs_walk_dir(ENEMY_WORK *pEm, long Flg);
ulong Lim_dir_ck(ENEMY_WORK *pEm, ulong Lim, short Dir);
long Pl_stairs_run_dir(ENEMY_WORK *pEm, long Flg);
void Pl_water(ENEMY_WORK *);
void Pl_init(ENEMY_WORK *, ulong, ulong);
void Pl_move(ENEMY_WORK *, ulong, ulong);
void Pl_damage(ENEMY_WORK *, ulong, ulong);
void Pl_die(ENEMY_WORK *, ulong, ulong);
void Pl_Em_damage(ENEMY_WORK *, ulong, ulong);
void Pl_Em_die(ENEMY_WORK *, ulong, ulong);
void Pl_dead(ENEMY_WORK *, ulong, ulong);
void pl_mv00_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv01_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv02_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv03_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv04_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv06_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv07_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv08_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv09_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0a_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0b_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0c_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0d_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0e_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv0f_pad(ENEMY_WORK *, ulong, ulong);
void pl_mv00(ENEMY_WORK *, ulong, ulong);
void pl_mv01(ENEMY_WORK *, ulong, ulong);
void pl_mv02(ENEMY_WORK *, ulong, ulong);
void pl_mv03(ENEMY_WORK *, ulong, ulong);
void pl_mv04(ENEMY_WORK *, ulong, ulong);
void pl_mv06(ENEMY_WORK *, ulong, ulong);
void pl_mv07();
void pl_mv08(ENEMY_WORK *, ulong, ulong);
void pl_mv09(ENEMY_WORK *, ulong, ulong);
void pl_mv0a(ENEMY_WORK *, ulong, ulong);
void pl_mv0b(ENEMY_WORK *, ulong, ulong);
void pl_mv0c(ENEMY_WORK *, ulong, ulong);
void pl_mv0d(ENEMY_WORK *, ulong, ulong);
void pl_mv0e(ENEMY_WORK *, ulong, ulong);
void pl_mv0f(ENEMY_WORK *, ulong, ulong);
void pl_dm00(ENEMY_WORK *, ulong, ulong);
void pl_dm01(ENEMY_WORK *, ulong, ulong);
void pl_dm02(ENEMY_WORK *, ulong, ulong);
void pl_dm03(ENEMY_WORK *, ulong, ulong);
void pl_die00(ENEMY_WORK *, ulong, ulong);
void Player_set();
void Player_move(ENEMY_WORK *);
void Pl_room_init(ENEMY_WORK *pEm);
ulong Pl_life_down(long Dm, ulong Mode);

extern long Rumble_cont[];
extern char Pl_file_name[0x28];
extern void *Pl_routine_0[8];
extern void (*Pl_mv_pad[16])();
extern void (*Pl_mv[16])();
extern uchar Pl_mot_lv[4][3];
extern short Pl_stairs_dir_tbl[8];
extern OM_HIT_DAT Pl_push_hit_dat;
extern void (*Pl_dm[24])();
extern uchar Pl_walk_rot[0x3];
extern uchar Pl_run_rot[0x3];
extern uchar Pl_back_rot[0x3];
extern uchar Pl_turn_rot[0x3];
extern void (*Pl_die_t[1])();
extern PARTS_W *pPl_emd_top;
extern ulong gpPl_tmd_ptr;

char Pl_file_name[0x28] = "bio19/data/pld/pl00.pld";
void *Pl_routine_0[8] = {Pl_init, Pl_move, Pl_damage, Pl_die, Spl_Scenario, Pl_Em_damage, Pl_Em_die, Pl_dead};
void (*Pl_mv_pad[16])() = {pl_mv00_pad, pl_mv01_pad, pl_mv02_pad, pl_mv03_pad, pl_mv04_pad, pl_mv05_pad, pl_mv06_pad, pl_mv07_pad, pl_mv08_pad, pl_mv09_pad, pl_mv0a_pad, pl_mv0b_pad, pl_mv0c_pad, pl_mv0d_pad, pl_mv0e_pad, pl_mv0f_pad};
void (*Pl_mv[16])() = {pl_mv00, pl_mv01, pl_mv02, pl_mv03, pl_mv04, pl_mv05, pl_mv06, pl_mv07, pl_mv08, pl_mv09, pl_mv0a, pl_mv0b, pl_mv0c, pl_mv0d, pl_mv0e, pl_mv0f};
/* Motion numbers by move and life level. */
uchar Pl_mot_lv[4][3] = {{0x02, 0x05, 0x08}, {0x00, 0x03, 0x06}, {0x01, 0x04, 0x07}, {0x00, 0x00, 0x00}};
uchar Pl_walk_rot[0x3] = {40, 32, 16};
uchar Pl_run_rot[0x3] = {0x38, 0x30, 0x18};
uchar Pl_back_rot[0x3] = {0x28, 0x10, 0x10};
uchar Pl_turn_rot[0x3] = {0x50, 0x30, 0x20};
void (*Pl_die_t[1])() = {pl_die00};
ulong gpPl_tmd_ptr;
PARTS_W *pPl_emd_top;

void Player_set(ENEMY_WORK *pEm) {
  long X;
  long Y;
  uchar Cclut;
  uchar Ctpage;
  ulong Sa;
  ulong *pHead;
  ulong pBuf;
  GAME_WORK *pG;

  pG = &G;
  pBuf = PLD_DATA(-0x18620);
  Pl_file_name[0x11] = '0';
  Pl_file_name[0x12] = '0';
  Pl_file_name[0x12] += pEm->Id;
  if (pEm->Id > 9) {
    Pl_file_name[0x12] = pEm->Id + 0x57;
  }
  File_load(Pl_file_name, (void *)pBuf);
  pHead = (ulong *)(pBuf + Get_le32((void *)pBuf));
  pEm->pSeq_t_ptr = (ulong *)(PLD_DATA(Get_le32(pHead)));
  pEm->pKan_t_ptr = (ulong *)(PLD_DATA(Get_le32(pHead + 1)));
  pEm->Clut = 1;
  pEm->Tpage = 0x17;
  pEm->pTmd = PLD_DATA(Get_le32(pHead + 2));
  Cclut = G.Cclut;
  Ctpage = G.Ctpage;
  G.Cclut = 1;
  G.Ctpage = 0x17;
  Gxt_tpage_pos_get(pEm->Tpage, &X, &Y);
  Gxt_vram_load_ofs(pBuf + Get_le32(pHead + 4), 0, 0, X, Y, 1, 1, pEm->Clut << 6);
  Mapping_tim((uchar *)(pBuf + Get_le32(pHead + 4)));
  G.Cclut = Cclut;
  G.Ctpage = Ctpage;
  DrawSync(0);
  Mem_copy((void *)PLD_DATA(0), (void *)pBuf, Get_le32(pHead + 4));
  Tmd_swap(pEm->pTmd);
  Mapping_tmd(pEm->pTmd, 0x17, 1);
  pEm->pTmd += 8;
  Sa = Get_le32(pHead + 3);
  pBuf = PLD_DATA(Get_le32(pHead + 4));
  pBuf = PartsWork_set(pEm, pBuf);
  pPl_emd_top = (PARTS_W *)pBuf;
  pBuf = PartsWork_link(pEm, pBuf, pEm->pKan_t_ptr);
  if (*(ulong *)PLD_DATA(Sa) != 0) {
    Parts_sa_set(pEm, (uchar *)PLD_DATA(Sa));
  }
  pG->pEnemy[0] = (ENEMY_WORK *)pG->Player;
  pEm->Be_flg = BE_ACTIVE;
  pEm->Parts0_pos_y = 0x1000;
  gpPl_tmd_ptr = pEm->pSin_parts_ptr[4].pTmd;
  pEm->Type = G.pItem->Equip_id;
  Plw_load(pEm);
  pl_bow_reset(pEm);
  DCStoreRange((void *)PLD_DATA(0), Get_le32(pHead + 4));
}

void Player_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Pos;
  SVECTOR Spd;

  if (G.Stop_flg & STOP_PLAYER) {
    return;
  }
  G.Status_flg &= ~STAT_PL_BUSY;
  G.Room_player_flg &= ~(ROOM_PL_AIM_GUN | ROOM_PL_AIM | ROOM_PL_RUN | ROOM_PL_WALK | ROOM_PL_SHOT);
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
    pEm->Be_flg |= BE_SHOVE;
  }
  if (pEm->Damage_cnt & DAMAGE_LOCK) {
    pEm->Damage_flg &= ~DMGF_NO_HIGH;
  }
  ((void (*)(ENEMY_WORK *, ulong *, ulong *))Pl_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Mag_down(pEm);
  pl_bow(pEm);
  G_rot(pEm);
  Plw10_rot(pEm);
  Gat_rot(pEm);
  if (pEm->Water && pEm->Water < pEm->Ground - 500) {
    pP = pEm->pSin_parts_ptr;
    Pos.vx = pP->Workm.t[0];
    Pos.vy = pEm->Water;
    Pos.vz = pP->Workm.t[2];
    Spd.vx = ANG_90;
    Spd.vy = 0;
    Spd.vz = 0;
    if ((pEm->Move_cnt & 3) == 2 && (pEm->Spd_x > 20 || pEm->Spd_x < -20)) {
      Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(Rnd() * 8 + 0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
    }
  }
  Pl_neck(pEm, 7000, 1500);
  Rot_neck(pEm, pEm->Cdir_y);
}

void Pl_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  long W;
  long H;
  short N;

  W = 450;
  H = 550;
  N = 400;
  if (pEm->Id > 7) {
    W = 500;
    H = 600;
    N = 450;
  }
  SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
  pEm->Damage_cnt = 0;
  pEm->pEnemy_ptr = pEm;
  pEm->pEnemy_neck = pEm;
  pEm->Ground = pEm->nFloor * -1800;
  pEm->Status_flg |= ACT_MAG_LOADED;
  pEm->pHit_m = &pEm->pSin_parts_ptr->Workm;
  pEm->Hit_bot = 1500;
  pEm->Hit_top = -1000;
  pEm->Hit_rate0 = 0x55;
  pEm->Hit_rate1 = 0xAA;
  pEm->Hit_r = N;
  pEm->unk140 = 0;
  pEm->Neck_flg = 0;
  pP = pEm->pSin_parts_ptr + 1;
  pEm->Neck_no = 1;
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 96;
  NECK_FP(pP)->Add_dir_z = 64;
  NECK_FP(pP)->L_rot_y = ANG_45;
  NECK_FP(pP)->L_rot_z = 312;
  if (!(G.Kage_sub[0][0xE] & 1)) {
    Kage_work_set9(&pEm->pKage_work, 0, (short)W | (short)H << 16, 0, &pEm->Pos_x);
  }
  SET_MOTION_W(pEm, 2);
  Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
}

void Pl_room_init(ENEMY_WORK *pEm) {
  long W;
  long H;

  if (!(G.Kage_sub[0][0xE] & 1)) {
    W = 450;
    H = 550;
    Kage_work_set9(&pEm->pKage_work, 0, (short)W | (short)H << 16, 0, &pEm->Pos_x);
  }
  pEm->Water = 0;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Sce_kan_sel = 0;
  pEm->Sce_mot = 0;
  pEm->Foot_ofs = 0;
  pEm->Sway_max = 0;
  pEm->Sway_x = 0;
  pEm->Sway_z = 0;
  pEm->unk1C0 = 0;
  pEm->Sway_flg = 0;
  pEm->Sway_spd = 0;
  pEm->Climb_step_flg = pEm->Step_se_flg = 0;
}

void Pl_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pl_mv_pad[pEm->Routine_1])(pEm, G.Key, G.Key_trg);
  (*Pl_mv[pEm->Routine_1])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  if ((pEm->Status_flg & ACT_POISON) && !(G.Stop_flg & STOP_PAD)) {
    if (PL_FP(PL)->Poison_down-- == 0) {
      PL_FP(PL)->Poison_down = 30;
      if (pEm->Life > 1) {
        pEm->Life--;
      }
    }
  }
}

void pl_mv00_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = Pl_life_lv;
    Pl_life_lv = 0;
    if (Ck <= 100) {
      Pl_life_lv = 1;
    }
    if (pEm->Status_flg & (ACT_VIRUS | ACT_POISON)) {
      Pl_life_lv = 1;
    }
    if (Ck <= 20) {
      Pl_life_lv = 2;
    }
    if (Tmp != Pl_life_lv) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
  }
  if (Key & KEY_BACK) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
    if (Key_trg & KEY_RUN) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_QUICK_TURN, 0, 0);
    }
  }
  if (Key & KEY_FORWARD) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
    if (Key & KEY_RUN) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_RUN, 0, 0);
    }
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Pl_mot_lv[0][Pl_life_lv] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Timer0 = 240;
  case 1:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (Pl_life_lv == 0 && (pEm->Type & PL_TYPE_WEAPON_MASK) != ITEM_ROCKET_LAUNCHER &&
        (pEm->Type & PL_TYPE_WEAPON_MASK) != ITEM_GATLING_GUN) {
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 2;
      }
    }
    break;
  case 2:
    SET_MOTION_W(pEm, 0x7000B);
    pEm->Routine_2 = 3;
    pEm->Timer0 = ((Rnd() & 7) + 8) * 30;
    if ((Rnd() & 0x1F) == 2 && G.Em_cnt == 0) {
      pEm->Timer0 |= 0x8000;
    }
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      SET_MOTION_W(pEm, 0x7000C);
      pEm->Routine_2 = 3;
    }
    if (Pl_life_lv == 0 && (pEm->Timer0 & 0x8000)) {
      if ((pEm->Timer0-- & 0x7FFF) == 0) {
        pEm->Routine_2 = 7;
      }
    }
    break;
  case 4:
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    break;
  case 5:
    SET_MOTION_W(pEm, 0x7000B);
    pEm->Routine_2 = 6;
  case 6:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      pEm->Routine_2 = 0;
    }
    break;
  case 7:
    SET_MOTION_W(pEm, 0xF0015);
    pEm->Routine_2 = 8;
    pEm->Neck_flg |= NECK_FORWARD;
  case 8:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x100)) {
      pEm->Routine_2 = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
    Add_speedXZ(pEm, 0);
  }
}

void pl_mv01_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = Pl_life_lv;
    Pl_life_lv = 0;
    if (Ck <= 100) {
      Pl_life_lv = 1;
    }
    if (pEm->Status_flg & (ACT_VIRUS | ACT_POISON)) {
      Pl_life_lv = 1;
    }
    if (Ck <= 20) {
      Pl_life_lv = 2;
    }
    if (Tmp != Pl_life_lv) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (!(Key & KEY_FORWARD)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
      if (Key_trg & KEY_RUN) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_QUICK_TURN, 0, 0);
      }
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Pl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_WALK, 2, 0);
    }
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_walk_rot[Pl_life_lv];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_walk_rot[Pl_life_lv];
  }
  if (Key & KEY_RUN) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_RUN, 0, 0);
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if (G.Status_flg & STAT_PUSHING) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_PUSH, 0, 0);
  }
}

void pl_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Pl_mot_lv[1][Pl_life_lv] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
  case 1:
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(0, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv02_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = Pl_life_lv;
    Pl_life_lv = 0;
    if (Ck <= 100) {
      Pl_life_lv = 1;
    }
    if (pEm->Status_flg & (ACT_VIRUS | ACT_POISON)) {
      Pl_life_lv = 1;
    }
    if (Ck <= 20) {
      Pl_life_lv = 2;
    }
    if (Tmp != Pl_life_lv) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (!(Key & KEY_RUN) || !(Key & KEY_FORWARD)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Pl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_RUN, 2, 0);
    }
  }
  if (pEm->Spd_x > 50) {
    if (Key & KEY_TURN_RIGHT) {
      pEm->Cdir_y += Pl_run_rot[Pl_life_lv];
    }
    if (Key & KEY_TURN_LEFT) {
      pEm->Cdir_y -= Pl_run_rot[Pl_life_lv];
    }
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 0, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 0, 0);
    }
  }
  if (G.Status_flg & STAT_PUSHING) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_PUSH, 0, 0);
  }
}

void pl_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Pl_mot_lv[2][Pl_life_lv] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
  case 1:
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv03_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = Pl_life_lv;
    Pl_life_lv = 0;
    if (Ck <= 100) {
      Pl_life_lv = 1;
    }
    if (pEm->Status_flg & (ACT_VIRUS | ACT_POISON)) {
      Pl_life_lv = 1;
    }
    if (Ck <= 20) {
      Pl_life_lv = 2;
    }
    if (Tmp != Pl_life_lv) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (!(Key & KEY_BACK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
    }
    return;
  }
  if (pEm->Sca_info & SCAF_STAIRS) {
    if (Pl_stairs_walk_dir(pEm, 0) & 0x1000) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_BACK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_BACK, 2, 0);
    }
  }
  if (Key_trg & KEY_RUN) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_QUICK_TURN, 0, 0);
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_back_rot[Pl_life_lv];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_back_rot[Pl_life_lv];
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Back_mot[3] = {9, 10, 10};
  uchar Tmp;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70009);
    if (Pl_life_lv) {
      SET_MOTION_W(pEm, 0x7000A);
    }
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Timer2 = 9;
    pEm->Timer3 = 0;
  case 1:
    if (!pEm->Timer3 && !Pl_life_lv) {
      if (Lim_dir_ck(pEm, 5000, 800)) {
        if (pEm->Timer2 == 9) {
          pEm->Timer2 = pEm->Move_no = 0;
          pEm->Hokan_flg = 7;
          Tmp = pEm->Move_cnt;
          pEm->Move_cnt = 0;
          Spd_get(pEm, Kan, Seq, 0);
          pEm->Move_cnt = Tmp;
          Spd_get(pEm, Kan, Seq, 0);
        }
      } else if (pEm->Timer2 != 9) {
        pEm->Timer2 = pEm->Move_no = 9;
        pEm->Hokan_flg = 7;
        pEm->Move_cnt /= 7;
        pEm->Move_cnt *= 7;
        Tmp = pEm->Move_cnt;
        pEm->Move_cnt = 0;
        Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
        pEm->Move_cnt = Tmp;
        Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      }
      pEm->Timer3 = 15;
    }
    pEm->Timer3--;
    if (pEm->Move_no) {
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    } else {
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move2(pEm, Kan, Seq, 0x200);
    }
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(0, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

ulong Lim_dir_ck(ENEMY_WORK *pEm, ulong Lim, short Dir) {
  GAME_WORK *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7FFFFFFF;
  pLm = 0;
  DL_max = 0x7FFFFFFF;
  pDLm = 0;
  Em_num = pG->Em_cnt;
  if (!Em_num) {
    pEm->pEnemy_ptr = pEm;
    return 0;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[2];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE | TYPE_NO_TARGET)) {
      ppEm++;
      continue;
    }
    x = pEm->Pos_x - pAem->Pos_x;
    z = pEm->Pos_z - pAem->Pos_z;
    L = SquareRoot0(x * x + z * z);
    if (pAem->Life >= 0 &&
        !Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t, 0x2040,
                     1) &&
        !Goto00_ck(pEm, pAem->Pos_x, pAem->Pos_z, Dir) && !Cdir_ck(pEm, pAem) && L_max > L) {
      L_max = L;
      pLm = pAem;
    }
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  if (pLm) {
    pEm->pEnemy_ptr = pLm;
    return 1;
  }
  pEm->pEnemy_ptr = pEm;
  return 0;
}

void pl_mv04_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = Pl_life_lv;
    Pl_life_lv = 0;
    if (Ck <= 100) {
      Pl_life_lv = 1;
    }
    if (pEm->Status_flg & (ACT_VIRUS | ACT_POISON)) {
      Pl_life_lv = 1;
    }
    if (Ck <= 20) {
      Pl_life_lv = 2;
    }
    if (Tmp != Pl_life_lv) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (!(Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT))) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
  }
  if (Key & KEY_BACK) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
  }
  if (Key & KEY_FORWARD) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
    if (Key & KEY_RUN) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_RUN, 0, 0);
    }
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_turn_rot[Pl_life_lv];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_turn_rot[Pl_life_lv];
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Pl_mot_lv[1][Pl_life_lv] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Spd_x = 21;
  case 1:
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(0, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
}

void pl_mv06_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if (G.Stop_flg & STOP_PAD) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
  }
}

void pl_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Pl_mot_lv[2][Pl_life_lv] + 0xF0000);
    pEm->Routine_2 = 1;
    pEm->Timer2 = 8;
    pEm->Spd_x = 50;
    pEm->Spd_z = 0;
    Rot_speedXZ(pEm, 0x700, &pEm->Spd_x, &pEm->Spd_z);
    G.Status_flg &= ~STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_RUN;
    Snd_se_walk(0, 0xB, pEm);
  case 1:
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
    pEm->Cdir_y += 0x100;
    if (--pEm->Timer2 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      G.Room_player_flg |= ROOM_PL_RUN;
      Snd_se_walk(0, 0xB, pEm);
    }
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
  }
}

void pl_mv07_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tbl[16] = {0x0F, 0x0F, 0x0E, 0x0E, 0x0E, 0x0E, 0x10, 0x10, 0x13, 0x13, 0x13, 0x13, 0x14, 0x14, 0x14, 0x14};
  uchar Dir[8];
  uchar Res[8];
  uchar Near[3];
  uchar Mid[2];
  uchar Far[2];
  short Dir_no;
  short Dir1;
  short Ofs;
  uchar Type;
  ulong Sa;
  ulong i;
  ulong j;
  ulong k;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x3000D);
    pEm->Routine_2 = 1;
    G.Status_flg |= STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM | ROOM_PL_RUN;
    Snd_se_walk(1, 0xB, pEm);
  case 1:
    pEm->Spd_x -= 40;
    if (pEm->Spd_x < 0) {
      pEm->Spd_x = 0;
    }
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      pEm->Routine_2 = 2;
    }
    break;
  case 2:
    SET_MOTION_W(pEm, 0x3000E);
    pEm->Routine_2 = 3;
    pEm->Timer0 = pEm->pDodge_em_pos[0];
    pEm->Timer1 = pEm->pDodge_em_pos[2];
    pEm->pFace_pos = pEm->pDodge_em_pos;
    Dir_no = ((pEm->Cdir_y & 0xFFF) / 512 + 1) & 7;
    k = 8;
    Ofs = 0;
    Type = pEm->Dodge_flg & 0xF;
    if (Type > 4 && Type < 8) {
      Ofs = 8;
    }
    do {
      Dir[Dir_no] = Tbl[8 - k + Ofs];
      if (++Dir_no > 7) {
        Dir_no = 0;
      }
    } while (--k);
    Dir_no = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->Timer0, pEm->Timer1);
    Dir1 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pEm->pDodge_pos[0], pEm->pDodge_pos[2]);
    i = ((Dir_no & 0xFFF) / 512) & 7;
    Dir[i] |= 0x80;
    i = (i + 1) & 7;
    Dir[i] |= 0x80;
    i = ((Dir1 & 0xFFF) / 512) & 7;
    Dir[i] |= 0x80;
    i = (i + 1) & 7;
    Dir[i] |= 0x80;
    Type = pEm->Dodge_flg & 0xC0;
    if (Type == 0xC0) {
      Sa = Dir1 - Dir_no + ANG_180;
      if (Sa > ANG_360) {
        Dir1 += ANG_360 - (((Sa & 0x80000000) == 0) << 13);
      }
      Dir_no = (Dir_no + Dir1) >> 1;
    } else if (Type == 0x80) {
      Dir_no = Dir1;
    }
    i = ((Dir_no & 0xFFF) / 512 + 4) & 7;
    Near[0] = i;
    Near[1] = (i - 1) & 7;
    Near[2] = (i + 1) & 7;
    Mid[0] = (i - 2) & 7;
    Mid[1] = (i - 3) & 7;
    Far[0] = (i + 2) & 7;
    Far[1] = (i + 3) & 7;
    k = 0;
    j = 0;
    Type = pEm->Dodge_flg & 0xF;
    do {
      switch (((uchar (*)[4])Dodge_order_tbl)[Type][j]) {
      case 1:
        Res[k] = Near[0];
        Res[k + 1] = Near[1];
        Res[k + 2] = Near[2];
        k += 3;
        break;
      case 2:
        Res[k] = Mid[0];
        Res[k + 1] = Mid[1];
        k += 2;
        break;
      case 3:
        Res[k] = Far[0];
        Res[k + 1] = Far[1];
        k += 2;
        break;
      case 6:
        Res[k] = Near[0];
        Res[k + 1] = Near[1];
        Res[k + 2] = Near[2];
        k += 3;
        break;
      case 7:
        Res[k] = Mid[0];
        Res[k + 1] = Mid[1];
        k += 2;
        break;
      case 8:
        Res[k] = Far[0];
        Res[k + 1] = Far[1];
        k += 2;
        break;
      }
    } while (++j < 4);
    i = Res[0];
    if (Type != 3) {
      SET_MOTION_W(pEm, Dir[i] & 0x7F);
      pEm->Cdir_y = (i << 9) + ANG_180;
      pEm->Damage_cnt = 3;
    } else {
      SET_MOTION_W(pEm, 0x11);
      pEm->Damage_cnt = 1;
      pEm->Damage_flg |= DMGF_NO_HIGH;
    }
    if (pEm->Dodge_flg & 0x20) {
      if (pEm->Move_no == 0xF) {
        pEm->Move_no = 0x13;
      }
      if (pEm->Move_no == 0x10) {
        pEm->Move_no = 0x14;
      }
    }
    if (pEm->Move_no == 0xF) {
      pEm->Cdir_y += ANG_90;
    }
    if (pEm->Move_no == 0x10) {
      pEm->Cdir_y -= ANG_90;
    }
    if (pEm->Move_no == 0x13) {
      pEm->Cdir_y += ANG_90;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    }
    if (pEm->Move_no == 0x14) {
      pEm->Cdir_y -= ANG_90;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    }
    Snd_se_stad(0x1000B, (SND_POS *)&pEm->Pos_x, 0, 0);
    G.Status_flg |= STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM | ROOM_PL_RUN;
    G.Dodge_cnt++;
    pEm->Timer3 = 0;
    if (G.System_flg & SYS_MERCENARIES) {
      Bonus_add(1, 1);
    }
  case 3:
    Spd_get(pEm, Kan, Seq, 0);
    if (pEm->Timer3 == 3 && (G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
      pEm->Timer3 = 4;
    }
    if (pEm->Timer3 == 2 && !(G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
      pEm->Timer3 = 3;
    }
    if (pEm->Timer3 == 1 && (G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
      pEm->Timer3 = 2;
    }
    if (pEm->Timer3 == 0 && !(G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
      pEm->Timer3 = 1;
    }
    if ((pEm->Sca_info & SCAF_HIT) && (pEm->Damage_cnt & DAMAGE_TIMER_MASK)) {
      pEm->Damage_cnt--;
    }
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      if (G.System_flg & SYS_MERCENARIES) {
        Bonus_add(2, 1);
      }
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 6, 0);
      pEm->Damage_flg &= ~DMGF_NO_HIGH;
      if (pEm->Move_no == 0x13 || pEm->Move_no == 0x14) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 8, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Cdir_y += ANG_90;
        if (pEm->Move_no == 0x14) {
          pEm->Cdir_y += ANG_180;
        }
      } else if (pEm->Timer3 == 3) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
        if (G.System_flg & SYS_MERCENARIES) {
          Bonus_add(1, 1);
        }
      }
      return;
    }
    if ((pEm->Damage_cnt & DAMAGE_LOCK) && pEm->Move_cnt > 14) {
      pEm->Cdir_y += ANG_90;
      if (pEm->Move_no == 0x14) {
        pEm->Cdir_y += ANG_180;
      }
      Goto00(pEm, pEm->pFace_pos[0], pEm->pFace_pos[2], 128);
      pEm->Cdir_y -= ANG_90;
      if (pEm->Move_no == 0x14) {
        pEm->Cdir_y += ANG_180;
      }
    }
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv08_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70005);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    G.Status_flg |= STAT_PL_BUSY;
    G.Status_flg |= STAT_STATUS_LOCK;
  case 1:
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
    break;
  case 2:
    if (!(G.System_flg & SYS_DIE_DEMO)) {
      St.St_type = 1;
      G.Status_flg |= STAT_STATUS_SCREEN;
      Game.Status_on = 1;
      Game.Stop_bak = G.Stop_flg;
    }
    pEm->Routine_2 = 3;
    break;
  case 4:
    SET_MOTION_W(pEm, 0x70005);
    pEm->Routine_2 = 5;
  case 5:
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x10200);
    break;
  case 6:
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
  }
}

void pl_mv09_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if (!(Key & KEY_FORWARD) || !(G.Status_flg & STAT_PUSHING)) {
    if (pEm->Routine_2 == 5) {
      pEm->Routine_2 = 6;
      pEm->Move_no = 6;
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 7;
      Snd_se_stad(0x10200, (SND_POS *)&pEm->Pos_x, 0, 0);
      Rumble_clear();
    }
  }
}

void pl_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION_W(pEm, Pl_mot_lv[1][Pl_life_lv] + 0x70000);
    G.Status_flg |= STAT_STATUS_LOCK;
  case 1:
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (pEm->Cdir_y & 0x200) {
      pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xFF;
    } else {
      pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xFF;
    }
    if ((pEm->Cdir_y & 0x3E0) == 0) {
      pEm->Cdir_y &= 0xFF00;
      pEm->Routine_2 = 2;
    }
    break;
  case 2:
    pEm->Routine_2 = 3;
    SET_MOTION_W(pEm, 0x70006);
  case 3:
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
    break;
  case 4:
    pEm->Routine_2 = 5;
    SET_MOTION_W(pEm, 0x70007);
  case 5:
    if (pEm->Move_cnt == 1) {
      Snd_se_stad(0x1022C, (SND_POS *)&pEm->Pos_x, 0, 0);
      Rumble_pulse(2, 0);
      Rumble_set(3, 150, 0);
      Rumble_ramp(20, 150, 0, 3);
    }
    Joint_move2(pEm, Kan, Seq, 0x200);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      if (pEm->Id != 15) {
        Foot_set_pl(pEm, 1, 0);
      } else {
        Foot_set_pl(pEm, 1, 1);
      }
    }
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    break;
  case 6:
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x10200);
    break;
  case 7:
    G.Status_flg &= ~STAT_STATUS_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
  }
}

short Pl_stairs_dir_tbl[8] = {0x0, 0x800, 0xC00, 0x400, 0x200, 0xA00, 0xE00, 0x600};
void pl_mv0a_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if (!(Key & KEY_FORWARD)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_BACK, 0, 0);
      if (Key_trg & KEY_RUN) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_QUICK_TURN, 0, 0);
      }
    }
    return;
  }
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_walk_rot[Pl_life_lv];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_walk_rot[Pl_life_lv];
  }
  if (!(Pl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt = pEm->Move_cnt * 30;
        pEm->Move_cnt = pEm->Move_cnt / 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt = pEm->Move_cnt * 30;
        pEm->Move_cnt = pEm->Move_cnt / 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3_W(pEm, 2);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3_W(pEm, 0);
  }
  if (Key & KEY_RUN) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_RUN, 0, 0);
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    if (Pl_stairs_walk_dir(pEm, 1) & 0x1000) {
      pEm->Routine_2 = 1;
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0);
    case 1:
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0x200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)PL, PL->pStairs_limb_kan_t_ptr, PL->pStairs_limb_seq_t_ptr, 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x = pEm->Spd_x << 2;
      pEm->Spd_x = pEm->Spd_x / 3;
      break;
    }
  case 2:
    SET_MOTION_W(pEm, Pl_mot_lv[1][Pl_life_lv] + 0x70000);
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Pl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Pl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv0e_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
    return;
  }
  if (!(Key & KEY_BACK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_STAIRS_WALK, 0, 0);
    }
    return;
  }
  if (!(Pl_stairs_walk_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      if (pEm->Move_no == 0) {
        pEm->Move_cnt = pEm->Move_cnt * 30;
        pEm->Move_cnt = pEm->Move_cnt / 34;
        pEm->Move_cnt += 7;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      } else {
        pEm->Move_cnt = pEm->Move_cnt * 30;
        pEm->Move_cnt = pEm->Move_cnt / 34;
        pEm->Move_cnt += 3;
        if (pEm->Move_cnt > 29) {
          pEm->Move_cnt -= 30;
        }
      }
      SET_ROUTINE_2_3_W(pEm, 2);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3_W(pEm, 0);
  }
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
  }
  if (Key_trg & KEY_RUN) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_QUICK_TURN, 0, 0);
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Pl_back_rot[Pl_life_lv];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Pl_back_rot[Pl_life_lv];
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    if (Pl_stairs_walk_dir(pEm, 1) & 0x1000) {
      pEm->Routine_2 = 1;
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 1);
    case 1:
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 1);
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, (((Get_le16(pEm->pNow_seq) & 0x400) >> 10) ^ 1) * 3 + 0xB, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0x10200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)PL, PL->pStairs_limb_kan_t_ptr, PL->pStairs_limb_seq_t_ptr, 0x10200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x = pEm->Spd_x << 2;
      pEm->Spd_x = pEm->Spd_x / 3;
      break;
    }
  case 2:
    SET_MOTION_W(pEm, 0x70009);
    if (Pl_life_lv) {
      SET_MOTION_W(pEm, 0x7000A);
    }
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Pl_stairs_walk_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Pl_stairs_walk_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv0f_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if (!(Key & KEY_RUN) || !(Key & KEY_FORWARD)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    if (Key & (KEY_TURN_RIGHT | KEY_TURN_LEFT)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_TURN, 0, 0);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_BACK, 0, 0);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_WALK, 0, 0);
    }
    return;
  }
  if (!(pEm->Sca_info & SCAF_STAIRS)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_RUN, 0, 0);
  }
  if (pEm->Spd_x > 50) {
    if (Key & KEY_TURN_RIGHT) {
      pEm->Cdir_y += Pl_run_rot[Pl_life_lv];
    }
    if (Key & KEY_TURN_LEFT) {
      pEm->Cdir_y -= Pl_run_rot[Pl_life_lv];
    }
  }
  if (!(Pl_stairs_run_dir(pEm, 0) & 0x1000)) {
    if (pEm->Routine_2 == 1) {
      pEm->Move_no == 0;
      SET_ROUTINE_2_3_W(pEm, 2);
    }
  } else if (pEm->Routine_2 == 3) {
    SET_ROUTINE_2_3_W(pEm, 0);
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
  if ((Key & KEY_AIM_OBJ) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 0, 0);
    if ((pEm->Be_flg & BE_DODGE) && pEm->Life > 20) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_DODGE, 2, 0);
    }
  }
}

void pl_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    if (Pl_stairs_run_dir(pEm, 1) & 0x1000) {
      pEm->Routine_2 = 1;
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0);
    case 1:
      Spd_get(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0);
      if (pEm->Move_cnt == 0) {
        pEm->Spd_x = 30;
      }
      if (Get_le16(pEm->pNow_seq) & 0x200) {
        Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
        G.Room_player_flg |= ROOM_PL_RUN;
      }
      Joint_move(pEm, (ulong)PL->pStairs_kan_t_ptr, (ulong)PL->pStairs_seq_t_ptr, 0x200);
      pEm->Be_flg |= BE_LIMB;
      Limb_seq((struct LIMB_WORK *)PL, PL->pStairs_limb_kan_t_ptr, PL->pStairs_limb_seq_t_ptr, 0x200);
      Limb_move((struct LIMB_WORK *)pEm, 0x200);
      pEm->Spd_x = pEm->Spd_x << 2;
      pEm->Spd_x = pEm->Spd_x / 3;
      break;
    }
  case 2:
    SET_MOTION_W(pEm, Pl_mot_lv[2][Pl_life_lv] + 0x70000);
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    pEm->Routine_2 = 3;
  case 3:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
  }
  if (pEm->Sca_info & SCAF_HIT_WALL) {
    Goto01(pEm, Pl_stairs_run_dir(pEm, 0), 16);
  } else {
    Goto01(pEm, Pl_stairs_run_dir(pEm, 0), 4);
  }
  Add_speedXZ(pEm, 0);
}

long Pl_stairs_walk_dir(ENEMY_WORK *pEm, long Flg) {
  short Dir_d;
  short Dir;
  short Mot;

  Dir = Dir_d = Pl_stairs_dir_tbl[pEm->Slope & 7];
  Dir_d -= pEm->Cdir_y;
  Dir_d &= 0xFFF;
  if (Dir_d < ANG_90 || Dir_d > ANG_270) {
    if (Dir_d < 600 || Dir_d > 3496) {
      if (Flg) {
        pEm->Move_cnt *= 34;
        pEm->Move_cnt /= 30;
        if (pEm->Move_cnt > 2) {
          pEm->Move_cnt -= 3;
        } else {
          pEm->Move_cnt += 31;
        }
        Mot = Pl_life_lv ? 12 : (Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 3) * 4;
        SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
        *(ulong *)&pEm->Limb_no = Swap32((pEm->Move_cnt << 8) + 0x70000);
      }
      return Dir + 0x1000;
    }
    return Dir;
  }
  if (Dir_d < 2648 && Dir_d > 1448) {
    if (Flg) {
      pEm->Move_cnt *= 34;
      pEm->Move_cnt /= 30;
      if (pEm->Move_cnt > 3) {
        pEm->Move_cnt -= 2;
      } else {
        pEm->Move_cnt += 30;
      }
      Mot = Pl_life_lv ? 13 : (Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 3) * 4 + 1;
      SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
      *(ulong *)&pEm->Limb_no = Swap32((pEm->Move_cnt << 8) + 0x70001);
    }
    return ((Dir + ANG_180) & 0xFFF) + 0x1000;
  }
  return (Dir + ANG_180) & 0xFFF;
}

long Pl_stairs_run_dir(ENEMY_WORK *pEm, long Flg) {
  short Dir_d;
  short Dir;
  short Mot;

  Dir = Dir_d = Pl_stairs_dir_tbl[pEm->Slope & 7];
  Dir_d -= pEm->Cdir_y;
  Dir_d &= 0xFFF;
  if (Dir_d < ANG_90 || Dir_d > ANG_270) {
    if (Dir_d < 600 || Dir_d > 3496) {
      if (Flg) {
        Mot = Pl_life_lv ? 14 : (Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 3) * 4 + 2;
        SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
        *(ulong *)&pEm->Limb_no = Swap32((pEm->Move_cnt << 8) + 0x70002);
      }
      return Dir + 0x1000;
    }
    return Dir;
  }
  if (Dir_d < 2648 && Dir_d > 1448) {
    if (Flg) {
      Mot = Pl_life_lv ? 15 : (Pl_weapon_mot_type[pEm->Type & PL_TYPE_WEAPON_MASK] & 3) * 4 + 3;
      SET_MOTION_W(pEm, (pEm->Move_cnt << 8) + 0x70000 + Mot);
      *(ulong *)&pEm->Limb_no = Swap32((pEm->Move_cnt << 8) + 0x70003);
    }
    return ((Dir + ANG_180) & 0xFFF) + 0x1000;
  }
  return (Dir + ANG_180) & 0xFFF;
}

void pl_mv0b_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar *pParts = (uchar *)pEm->pSin_parts_ptr + 0x234;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pEm->Move_no = 0;
    if (pEm->Routine_2 & 2) {
      pEm->Move_no = 0;
    }
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = 7;
    SET_MOTION_W(pEm, 0x70000);
    G.Status_flg |= STAT_STATUS_LOCK;
    pEm->Be_flg |= BE_NO_PUSH;
  case 1:
    Joint_move2(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Oba_pos_reset((OM_ATD *)&PL->At_no);
    if (pEm->Cdir_y & 0x200) {
      pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xFF;
    } else {
      pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xFF;
    }
    if ((pEm->Cdir_y & 0x3E0) == 0) {
      pEm->Cdir_y &= 0xFF00;
      pEm->Routine_3 = 2;
      if (pEm->Routine_2 & 2) {
        pEm->Routine_1 = PL_MV_JUMP_DOWN;
        pEm->Routine_3 = 0;
      }
      return;
    }
    return;
  case 2:
    pEm->Routine_3 = 3;
    SET_MOTION_W(pEm, 0x30000);
  case 3:
    if (pEm->Move_cnt == 17) {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->nFloor++;
      pEm->Step_se_flg = pEm->Climb_step_flg;
      if (pEm->Water && pEm->Water < pEm->Ground - 500) {
        Pl_water(pEm);
      }
    }
    if (pEm->Move_cnt == 49) {
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~BE_NO_PUSH;
    }
    Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
    if (pEm->Move_cnt == 29) {
      pEm->Pos_y -= 1800;
      pEm->Ground -= 1800;
      if (pEm->Water && pEm->Water < pEm->Ground - 500) {
        Pl_water(pEm);
      }
    }
    pEm->Routine_3 += Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Add_speedXZ(pEm, 0);
    Oba_pos_reset((OM_ATD *)&PL->At_no);
    break;
  case 4:
    pEm->Routine_1 = PL_MV_IDLE;
    pEm->Routine_2 = 0;
    pEm->Routine_3 = 0;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Sca_info &= ~SCAF_JUMP_DOWN;
    return;
  }
}

void pl_mv0c_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  char Cnt = 5;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70001);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Be_flg |= (BE_NO_SCA | BE_NO_PUSH);
  case 1:
    Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
    pEm->Routine_3 += Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    Add_speedXZ(pEm, 0);
    Oba_pos_reset((OM_ATD *)&PL->At_no);
    if (pEm->Move_cnt == 14) {
      pEm->Routine_3 = 2;
    }
    return;
  case 2:
    pEm->Routine_3 = 3;
    SET_MOTION_W(pEm, 3);
    pEm->Timer0 = 0;
    pEm->Spd_x = 150;
    pEm->Pos_y += 550;
    pEm->Timer0 = 5;
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    pEm->nFloor--;
    pEm->Step_se_flg = 0;
    Oba_pos_reset((OM_ATD *)&PL->At_no);
    pEm->Timer3 = 0;
    pEm->Be_flg &= ~BE_NO_SCA;
  case 3:
    pEm->Pos_y += pEm->Timer0++ * 30;
    pEm->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, 400, 0x8000, 0);
    pEm->nFloor = pEm->Pos_y / -1800;
    Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 3 + 0xB, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    if (pEm->Pos_y > pEm->Ground - 300) {
      pEm->Routine_3 = 4;
      Rumble_pulse(1, 0);
      Rumble_set(6, 150, 0);
    }
    if (pEm->Water && pEm->Water < pEm->Ground - 500) {
      Pl_water(pEm);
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
    Snd_se_walk(1, 0xB, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  case 5:
    if (pEm->Move_cnt == 6) {
      Snd_se_walk(1, 0xE, pEm);
    }
    pEm->nFloor = pEm->Pos_y / -1800;
    pEm->Routine_3 += Joint_move2(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    Oba_pos_reset((OM_ATD *)&PL->At_no);
    break;
  case 6:
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Sca_info &= ~SCAF_JUMP_DOWN;
    pEm->Routine_1 = PL_MV_IDLE;
    pEm->Routine_2 = 0;
    pEm->Routine_3 = 0;
    return;
  }
}

OM_HIT_DAT Pl_push_hit_dat = {0x40, 0x1A, 500, -500, 10, 10, 800, 1000, 0, 0, 0, 0};
void pl_mv0d_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  OM_ESP_SET Set;
  PARTS_W *pP;
  ulong Hit;
  ulong Se;
  ENEMY_WORK *pT;

  pT = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x30012);
    pEm->Routine_2 = 1;
    Snd_se_stad(0x1000B, (SND_POS *)&pEm->Pos_x, 0, 0);
    G.Status_flg |= STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM | ROOM_PL_RUN;
    G.Dodge_cnt++;
    Goto00(pEm, pT->Pos_x, pT->Pos_z, 0x100);
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Timer3 = 0;
    if (!(G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
      pEm->Timer3 = 1;
    }
    if (G.System_flg & SYS_MERCENARIES) {
      Bonus_add(2, 1);
    }
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      if (G.System_flg & SYS_MERCENARIES) {
        Bonus_add(2, 1);
      }
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_WEAPON, 6, 0);
      pEm->pDodge_pos = &pT->Pos_x;
      pEm->pDodge_em_pos = &pT->Pos_x;
      pEm->pFace_pos = pEm->pDodge_em_pos;
      if (pEm->Timer3 && !(G.Key & (KEY_AIM | KEY_AIM_OBJ))) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      }
      if (!(pEm->Type & PL_TYPE_WEAPON_MASK)) {
        SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      }
      return;
    }
    pEm->Damage_cnt = 0;
    if (Get_le16(pEm->pNow_seq) & 0x400) {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Goto00(pEm, pT->Pos_x, pT->Pos_z, 0x100);
    }
    Hit = 0;
    if (Get_le16(pEm->pNow_seq) & 0x200) {
      pP = pEm->pSin_parts_ptr;
      Set.pPos = pP->Workm.t;
      Set.Ofs_x = 1000;
      Set.Ofs_y = 0;
      Set.Ofs_z = 0;
      Set.Dir = pEm->Cdir_y;
      Hit = Blast_at_ck(&Set, &Pl_push_hit_dat);
      pEm->Damage_cnt |= DAMAGE_LOCK;
    }
    if (Hit) {
      Se = 3;
      if (Cd.pSed[3] >= 1 && Cd.pSed[3] <= 30) {
        DPRINTF("change se no!!!!!!!! player mv0d!\n");
        Se = 0x13;
      }
      Snd_se_stad(Se | 0x10300, (SND_POS *)&pEm->Pos_x, 0, 0);
    }
  }
  Add_speedXZ(pEm, 0);
}

void (*Pl_dm[24])() = {pl_dm00, pl_dm00, pl_dm01, pl_dm01, pl_dm02, pl_dm03, pl_dm02, pl_dm03, pl_dm02, pl_dm03, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01, pl_dm01};
/* The weapon move's steps, by weapon (read by pl_mv05 off the file's data base). */
void (*Pl_wep_proc_tbl[20])() = {pl_mv05_w0, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w5, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w2, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1, pl_mv05_w1};

void Pl_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*Pl_dm[pEm->Routine_1])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

void pl_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x30004);
    pEm->Routine_2 = 1;
    Snd_se_stad(0x10000, (SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Damage_cnt = DAMAGE_LOCK;
    Rumble_pulse(5, 0);
    Rumble_set(8, 150, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
    Add_speedXZ(pEm, 0);
  }
}

void pl_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, (pEm->Routine_1 & 1) + 0x30002);
    pEm->Routine_2 = 1;
    Snd_se_stad(((pEm->Routine_1 & 1) + 1) | 0x10000, (SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Damage_cnt = DAMAGE_LOCK;
    Rumble_pulse(5, 0);
    Rumble_set(8, 200, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
    *(ulong *)&pEm->Spd_x = Swap_half32((pEm->Routine_1 & 1) * 400 - 200);
    if (pEm->Routine_1 > 7) {
      *(ulong *)&pEm->Spd_x = Swap_half32((pEm->Routine_1 & 1) * 600 - 300);
    }
    pEm->Spd_z = 0;
    pEm->Neck_flg |= NECK_FORWARD;
  case 1:
    if (pEm->Hokan_flg) {
      Add_speedXZ(pEm, 0);
    }
    if (Joint_move2(pEm, Kan, Seq, 0x400)) {
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
  if (Get_le16(pEm->pNow_seq) & 0x200) {
    Snd_se_walk(1, ((Get_le16(pEm->pNow_seq) & 0x400) >> 10) * 14, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  }
}

void pl_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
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
    Snd_se_stad(0x10001, (SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
    if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 13;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
    }
  case 1:
    if (pEm->Hokan_flg == 0) {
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
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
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
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
}

void pl_dm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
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
    Snd_se_stad(0x10002, (SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Be_flg &= ~BE_NO_PUSH;
    if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 13;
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
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
  }
}

void Pl_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*Pl_die_t[pEm->Routine_1])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
}

void pl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70001);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(0x10003, (SND_POS *)&pEm->Pos_x, 0, 0);
    pEm->Neck_flg = NECK_OFF;
    Rumble_pulse(3, 0);
    Rumble_set(8, 200, 0);
    Rumble_ramp(90, 200, 0, 8);
    if (pEm->Damage_flg & (DMGF_FIRE | DMGF_BOMB)) {
      pP = pEm->pSin_parts_ptr + 2;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x800, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
      pP = pEm->pSin_parts_ptr + 13;
      Esp_call(ESP_BIT(1, 0, 0x1B, ESP_SMOKE), ESP_MAG_DIR(Rnd() * 2 + 0x1000, 0), &pP->Workm, 0, 0);
    }
  case 1:
    pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, 0x200);
    break;
  case 2:
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
  if (pEm->Hokan_flg == 0) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Pl_Em_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  pEm->Be_flg &= ~BE_NO_PUSH;
  (*G.pPldamage_Em[pEm->pEnemy_ptr->Id - 0x10])(pEm, pEm->pSub1_kan_t_ptr, pEm->pSub1_seq_t_ptr);
}

void Pl_Em_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*G.pPldie_Em[pEm->pEnemy_ptr->Id - 0x10])(pEm, pEm->pSub1_kan_t_ptr, pEm->pSub1_seq_t_ptr);
}

void Pl_dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  switch (pEm->Routine_1) {
  case 0:
    pEm->Routine_1 = 1;
    Kage_work9_color_set((ulong)pKage, RGB24(0x10, 0xBF, 0xBF));
    pEm->Timer0 = 60;
  case 1:
    pKage->Half_x += 8;
    pKage->Half_z += 8;
    if (pEm->Timer0-- == 0) {
      pEm->Routine_1 = 2;
    }
    break;
  case 2:
    break;
  }
}

ulong Pl_life_down(long Dm, ulong Mode) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if (Life_bonus_ck() && Dm >= 10 && Dm <= 100) {
    Dm += 10;
  }
  pPl->Life -= Dm;
  pPl->Damage_flg &= ~DMGF_KIND_MASK;
  if (Mode == 1) {
    if (pPl->Life < 0) {
      pPl->Life = 0;
      pPl->Status_flg |= ACT_LAST_HIT;
      return 1;
    }
    return 0;
  }
  if (Mode == 0) {
    if (pPl->Life < 0) {
      if (pPl->Life >= -10 && !(pPl->Status_flg & ACT_LAST_HIT)) {
        pPl->Life = 0;
        pPl->Status_flg |= ACT_LAST_HIT;
        return 1;
      }
      pPl->Damage_cnt |= DAMAGE_LOCK;
      G.System_flg |= SYS_PL_DEAD;
      return 2;
    }
    return 0;
  }
  return 0;
}

void Pl_neck(ENEMY_WORK *pEm, ulong Lim, short Dir) {
  GAME_WORK *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7FFFFFFF;
  pLm = 0;
  DL_max = 0x7FFFFFFF;
  pDLm = 0;
  if (pEm->Neck_flg & NECK_OFF) {
    return;
  }
  if (Pl_neck_timer-- != 0) {
    return;
  }
  Pl_neck_timer = 45;
  Em_num = pG->Em_cnt;
  if (!Em_num) {
    pEm->pEnemy_neck = pEm;
    return;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[1];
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
    if (Blood_off_ck() && (pAem->Be_flg & BE_VANISHED)) {
      ppEm++;
      continue;
    }
    L = pAem->L_pl;
    if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t, 0x40, 1) &&
        !Goto00_ck(pEm, pAem->Pos_x, pAem->Pos_z, Dir)) {
      if (!(pAem->Type & TYPE_NO_TARGET)) {
        if (L_max > L) {
          L_max = L;
          pLm = pAem;
        }
      } else if (DL_max > L) {
        DL_max = L;
        pDLm = pAem;
      }
    }
    ppEm++;
  } while (ppEm != pG->pEnemy_end);
  if (pLm) {
    pEm->pEnemy_neck = pLm;
  } else if (pDLm) {
    pEm->pEnemy_neck = pDLm;
  } else {
    pEm->pEnemy_neck = pEm;
  }
}

void Pl_water(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR Pos;
  SVECTOR Spd;

  pP = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
  Pos.vx = pP->Workm.t[0];
  Pos.vy = pEm->Water;
  Pos.vz = pP->Workm.t[2];
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y - Rnd() * 4), &IDMATRIX, &Spd, 0);
  Esp_call(ESP_BIT(0, 0, 6, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, pEm->Cdir_y + ANG_180 - Rnd() * 4), &IDMATRIX, &Pos, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0x800, Rnd() * 16), &IDMATRIX, &Pos, 0);
  Esp_call(ESP_BIT(0, 0, 0x16, ESP_SPLASH), ESP_MAG_DIR(Rnd() * 4 + 0xC00, Rnd() * 16), &IDMATRIX, &Pos, 0);
  Spd.vx = ANG_90;
  Spd.vy = 0;
  Spd.vz = 0;
  Esp_call(ESP_BIT(0, 0, 2, ESP_RIPPLE), ESP_MAG_DIR(0x2000, pEm->Cdir_y), &IDMATRIX, &Pos, &Spd);
}

#include "../src/game/pl_mv05.c"
