#include "types.h"
#include "snd_work.h"
#include "byteorder.h"
#include "debug_print.h"

/* Scene scheduler: sets up the room's scripts and runs every script task each frame. */

#include "gte_types.h"
#include "game_work.h"
#include "em_work.h"
#include "pad_key.h"
#include "be_flg.h"
#include "sys_flg.h"
#include "room.h"
#include "sce.h"
#include "misc_bgm.h"
#include "pad.h"
#include "sub.h"
#include "tmd.h"
#include "moji_work.h"
#include "esp.h"
#include "sce1.h"
#include "main.h"
#include "sce2.h"
#include "snd_emu.h"
#include "gxt.h"
#include "gearbox.h"
#include "door.h"
#include "xa.h"
#include "om.h"
#include "sce0.h"
#include "em_id.h"

/* A five-entry table cleared with the scenario work; searched by Id. */
typedef struct SPL_WORK {
  ulong Be_flg;           /* 0x00 */
  uchar pad4[0x30];
  long Pos[3];            /* 0x34 */
  uchar pad40[0x92];
  ushort Status_flg;      /* 0xD2 */
} SPL_WORK;

typedef struct SCE_CC_WORK {
  uchar pad0[0x115A];
  uchar Ccol_no;          /* 0x115A */
  uchar Tpage;            /* 0x115B */
} SCE_CC_WORK;

void Sce_scheduler_main(void);

/* Scenario script opcode handlers. */
ulong (*Sce_jmp_tbl[])(SCE_TASK *pSce) = {
  Nop, Evt_end, Evt_next, Evt_chain,
  Evt_exec, Evt_kill, Ifel_ck, Else_ck,
  Endif, Sleep, Sleeping, Wsleep,
  Wsleeping, For, For2, Next,
  While, Ewhile, Do, Edwhile,
  Switch, Case, Default, Eswitch,
  Goto, Gosub, Return, Break,
  Break_point, Work_copy, Save, Copy,
  Calc, Calc2, Evt_skip_set, Nop,
  Sce_flg_clr, Sce_status_set, Sce_plw_set, Sce_pl_free_ck,
  Sce_pl_dead_on, Dir_ck, Parts_set, Sce_main_254_set,
  Sce_rdt40_flg_set, Sce_line_start, Sce_line_main, Sce_line_end,
  Light_pos_set2, Light_kido_set2, Light_color_set2, Sce_room_hist_set,
  Sce_espr_control, Sce_snd_ck, Sce_item_space_ck, Om_sca_reverse,
  Sce_item_timer_set, Sce_parts_bomb, Sce_parts_down, Sce_espr_on3,
  Sce_weapon_set, Sce_spl_set, Sce_Item_lost, Flr_set,
  Member_set, Member_set2, Member_copy, Member_cmp,
  Member_calc, Member_calc2, Sce_fade_set, Work_set,
  Speed_set, Add_speed, Add_aspeed, Add_cam_speed,
  Ck, Set, Cmp, Sce_rnd,
  Cut_chg, Cut_old, Cut_auto, Cut_replace,
  Cut_be_set, Pos_set, Dir_set, Sce_rumble_pulse,
  Sce_rumble_set, Sce_rumble_ramp, Rbj_set, Message_on,
  Rain_set, Message_off, Sce_shake_on, Weapon_chg,
  Door_model_set, Door_aot_set, Door_aot_set_4p, Aot_set,
  Aot_set_4p, Aot_reset, Aot_on, Item_aot_set,
  Item_aot_set_4p, Kage_set, Super_set, Keep_Item_ck,
  Sce_key_ck, Sce_trg_ck, Sca_id_set, Om_sca_off,
  Sce_espr_on, Sce_espr_on2, Sce_espr3d_on, Sce_espr3d_on2,
  Sce_espr_kill, Sce_espr_kill_id, Sce_espr_kill_mat, Se_on,
  Sce_bgm_control, Xa_on, Sce_espr_kill2, Sce_snd_set,
  Sce_status_on, Sce_em_set, Mizu_div_set, Obj_model_set,
  Plc_motion, Plc_dest, Plc_neck, Plc_ret,
  Plc_flg, Plc_gun, Plc_gun_eff, Plc_stop,
  Plc_rot, Plc_cnt, Splc_ret, Splc_sce,
  Plc_sce, Spl_weapon_chg, Plc_mot_num, Em_reset
};

/* Enemy kind table: Id, kind, flags; ends with 0xff. */
uchar Em_kind_tbl[] = {
  EM_ZON_NOR, EM_ZON_NOR, 0x80,
  EM_ZON_WOMAN, EM_ZON_NOR, 0x80,
  EM_ZON_DEBU, EM_ZON_NOR, 0x80,
  EM_ZON_WOMAN2, EM_ZON_NOR, 0x80,
  EM_ZON_POL, EM_ZON_NOR, 0x80,
  EM_ZON_BK, EM_ZON_NOR, 0x80,
  EM_ZON_SWT, EM_ZON_MANY, 0x00,
  EM_ZON_NOR2, EM_ZON_NOR, 0x80,
  EM_ZON_GUCHO, EM_ZON_MANY, 0x00,
  EM_ZON_MANY3, EM_ZON_MANY, 0x00,
  EM_ZON_MSA, EM_ZON_MANY, 0x00,
  EM_ZON_MDOC, EM_ZON_MANY, 0x00,
  EM_ZON_WOMAN3, EM_ZON_MANY, 0x00,
  EM_ZON_MANYPOL, EM_ZON_MANY, 0x00,
  EM_ZON_MANY2, EM_ZON_MANY, 0x00,
  EM_ZON_MANY, EM_ZON_MANY, 0x00,
  EM_DOG, EM_DOG, 0x00,
  EM_KARASU, EM_KARASU, 0x00,
  EM_HUNTER, EM_HUNTER, 0x00,
  EM_NEW_ENEMY, EM_NEW_ENEMY, 0x00,
  EM_KUMO, EM_KUMO, 0x00,
  EM_KOKUMO, EM_KOKUMO, 0x00,
  EM_DD_EGG, EM_DD_EGG, 0x00,
  EM_DD2, EM_DD2, 0x00,
  EM_YOUHEI, EM_YOUHEI, 0x00,
  EM_ZON_HAND, EM_ZON_HAND, 0x00,
  EM_ZON_MURPHY, EM_ZON_NOR, 0x80,
  EM_ZON_MARVIN, EM_ZON_NOR, 0x80,
  EM_MIMIZU, EM_MIMIZU, 0x00,
  EM_MIMIZU_S, EM_MIMIZU_S, 0x00,
  EM_MIMIZU0, EM_MIMIZU0, 0x00,
  EM_TUISEKI, EM_TUISEKI, 0x00,
  EM_TUISEKI12, EM_TUISEKI12, 0x00,
  EM_TUISEKI2, EM_TUISEKI2, 0x00,
  EM_TUISEKI_SYO, EM_TUISEKI_SYO, 0x00,
  EM_TUISEKI3, EM_TUISEKI3, 0x00,
  EM_TUISEKI3_SYO, EM_TUISEKI3_SYO, 0x00,
  EM_TUISEKI2_TEN, EM_TUISEKI2, 0x00,
  EM_TUISEKI12_SYO, EM_TUISEKI_SYO, 0x00,
  EM_HELI_NOR, EM_HELI, 0x00,
  EM_HELI, EM_HELI, 0x00,
  EM_CODE, EM_CODE, 0x00,
  EM_CARLOS, EM_CARLOS, 0x20,
  EM_MICHEAL, EM_CARLOS2, 0x20,
  EM_NICHOLAI, EM_CARLOS, 0x20,
  EM_BRAD, EM_CARLOS, 0x20,
  EM_OYAZI, EM_CARLOS, 0x20,
  EM_MURPHY, EM_CARLOS, 0x20,
  EM_KANSHISYA, EM_CARLOS, 0x20,
  EM_MARVIN, EM_CARLOS, 0x20,
  EM_BRAD_D, EM_CARLOS, 0x20,
  EM_OYAZI_D, EM_CARLOS, 0x20,
  EM_CM_TALENT, EM_JILL, 0x20,
  EM_JILL, EM_JILL, 0x20,
  EM_CARLOS2, EM_CARLOS2, 0x20,
  EM_CARLOS3, EM_CARLOS, 0x20,
  EM_NICHOLAI2, EM_CARLOS2, 0x20,
  EM_JILL2, EM_JILL, 0x20,
  EM_NICHOLAI_D, EM_CARLOS, 0x20,
  EM_SECRETARY, EM_JILL, 0x20,
  0xff, 0x00, 0x00, 0x00
};

SCE_EXT Sce_ext[5];
SCENARIO Sce;

ulong Em_kind_search(ulong Id) {
  uchar *p;

  p = Em_kind_tbl;
  do {
    if (*p == Id) {
      return p[1];
    }
    p += 3;
  } while (*p != 0xff);
  return 0x80;
}

ulong Em_share_search(ulong Id) {
  uchar *p;

  p = Em_kind_tbl;
  do {
    if (*p == Id) {
      return p[2];
    }
    p += 3;
  } while (*p != 0xff);
  return 0x80;
}

ulong Sce_ext_search(ulong Id) {
  SCE_EXT *p;
  ulong i;

  p = Sce_ext;
  for (i = 0; i < Sce.nExt; p++, i++) {
    if (p->Id == Id) {
      return p->Data;
    }
  }
  return 0;
}

void Sce_model_init(void) {
  GAME_WORK *pG;
  OM_WORK *pOm;
  ulong i;
  ulong pModel;
  OM_ENTRY *pList;
  ulong A;
  ulong B;
  long H;
  long W;

  pG = &G;
  pG->pOld_tim = 0;
  pG->pOld_tmd = 0;
  pOm = pG->Ob_model;
  i = 32;
  do {
    pOm->Be_flg = 0;
    pOm->Kira_type = 0;
    pOm++;
  } while (--i != 0);
  pOm = pG->Ob_model;
  pList = pG->pRoom->pOmodel;
  i = pG->pRoom->nOmodel;
  if (i) {
    do {
      pModel = pList->pModel;
      A = pG->Ctpage;
      B = pG->Cclut;
      pOm->Tpage = A;
      pOm->Clut = B;
      if (pG->pOld_tim != pModel) {
        pG->pOld_tim = pModel;
        if (pModel != (ulong)pG->pRoom) {
          Gxt_tpage_pos_get(pG->Ctpage, &H, &W);
          Gxt_vram_load_ofs(pModel, 0, 0, H, W, 1, 1, pG->Cclut << 6);
          Mapping_tim((uchar *)pModel);
        } else {
          pOm->Be_flg = BE_OM_NO_SET;
        }
      } else {
        pOm->Tpage = pOm[-1].Tpage;
        pOm->Clut = pOm[-1].Clut;
      }
      pOm++;
      pList++;
    } while (--i != 0);
  }
}

static inline void Sce_aot_init(void) {
  ulong i;
  ulong *pAot;

  pAot = (ulong *)G.Sce_aot;
  i = 32;
  do {
    *pAot++ = 0;
  } while (--i != 0);
  G.nSce_aot = 0;
}

void Sce_work_clr_set(void) {
  SCE_TASK *pSce;
  ulong i;
  GAME_WORK *pG;
  ulong *A0;

  pG = &G;
  pSce = Sce.Sce_task;
  i = 0;
  do {
    pSce->Task_level = i;
    pSce->Status = 0;
    pSce->Sub_ctr = 0;
    pSce->Ifel_ctr[0] = -1;
    pSce->Loop_ctr[0] = -1;
    pSce++;
  } while (++i < SCE_TASK_NUM);
  Sce_aot_init();
  pG->Room_flg[0] = 0;
  Sce.Se_vol = 0xff;
  Sce.Mizu_div_max = 0;
  Sce.Mizu_div_ctr = 0;
  ((SCE_CC_WORK *)&Cc_work)->Ccol_no = 0;
  ((SCE_CC_WORK *)&Cc_work)->Tpage = 0xff;
  Sce.pC_em = (ulong)G.pEnemy[2];
  Sce.C_id = 0xff;
  Sce.C_model_type = 0xff;
  Sce.C_kind = 0xff;
  pG->Def_aot_set = -1;
  Sce.Se_tmp0 = 0;
  Sce.Se_tmp1 = 0;
  G.Room_player_flg_l = 0;
  Sce.nExt = 0;
  Sce.Skip_st = 0;
  i = 0;
  A0 = (ulong *)Sce_ext;
  do {
    *A0++ = -1;
  } while (++i < 5);
}

void Sce_rnd_set(void) {
  long D1;
  long D0;

  D1 = (char)Rnd();
  D1 <<= 8;
  D0 = Rnd();
  D0 += (signed char)Rnd_tbl[Sce.Rnd_ctr++];
  D1 += D0;
  G.Sce_random = (ushort)D1;
}

void Event_init(SCE_TASK *pSce, ulong Evt_no) {
  uchar *pScd;
  ulong D0;

  pScd = Sce.pCScd;
  D0 = Get_le16(&((ushort *)pScd)[Evt_no]);
  pSce->Status = 1;
  pSce->Routine0 = 0;
  pSce->pS_SP = pSce->Stack[pSce->Sub_ctr];
  pSce->Ifel_ctr[0] = -1;
  pSce->Loop_ctr[0] = -1;
  pSce->Data = pScd + D0;
}

void Event_exec(ulong Task_level, ulong Evt_no) {
  SCENARIO *pSce;
  SCE_TASK *pTask;
  ulong *pSpd;
  ulong i;

  pSce = &Sce;
  if (pSce->Type == SCE_TYPE_ROOM) {
    if (Task_level >= SCE_TASK_NUM) {
      Task_level = SCE_TASK_FREE;
      pTask = &pSce->Sce_task[SCE_TASK_FREE];
      while (pTask->Status && Task_level != SCE_TASK_NUM - 1) {
        Task_level++;
        pTask++;
        if (Task_level >= SCE_TASK_NUM) {
          return;
        }
      }
    }
  } else if (Task_level >= SCE_TASK_MAX) {
    Task_level = SCE_TASK_DOOR;
    pTask = &pSce->Sce_task[SCE_TASK_DOOR];
    while (pTask->Status && Task_level != SCE_TASK_MAX - 1) {
      Task_level++;
      pTask++;
      if (Task_level >= SCE_TASK_MAX) {
        return;
      }
    }
  }
  pTask = &pSce->Sce_task[Task_level];
  pTask->Sub_ctr = 0;
  pTask->pWork = (void *)1;
  pSpd = pTask->Spd_x;
  i = 6;
  do {
    *pSpd++ = 0;
  } while (--i != 0);
  Event_init(pTask, Evt_no);
}

/* Event skip: a button press during a skippable event fades out, stops the room's tasks and
 * runs the event's skip script. */
void Sce_evt_skip(void) {
  ulong i;

  i = SCE_TASK_FREE;
  switch (Sce.Skip_st) {
  case 1:
    if (G.Padd_trg & PADD_START) {
      Sce.Skip_st = 2;
      Murphy_bgm_fade();
      Fade_set(0, 1, 0, 2, 0, 0xffffff, 16);
      Moji.Mess_flg = 0;
      Xa_fade_set(0x10);
      Game.Stop_bak = G.Stop_flg;
      G.Stop_flg |= (STOP_ALL & ~STOP_SCE);
      do {
        Sce.Sce_task[i].Status = 0;
      } while (i++ < SCE_TASK_NUM);
    } else if (!Sce.Sce_task[Sce.Skip_task].Status) {
      Sce.Skip_st = 0;
    }
    break;
  case 2:
    if (Fade_status(0) == 0) {
      Fade_set(0, 1, 2, 2, 0, 0xffffff, 0);
      Sce.Skip_st = 4;
    }
    break;
  case 4:
    if (!Cd.Rtn) {
      G.Stop_flg = Game.Stop_bak;
      Rumble_clear();
      Fade_off(1);
      Fade_off(2);
      Fade_off(3);
      Moji.Mess_flg = 0;
      Flg_off(&G.Status_flg, STAT_QUAKE1_NO);
      Flg_off(&G.Status_flg, STAT_QUAKE2_NO);
      Event_exec(1, Sce.Skip_evt);
      Sce.Skip_st = 8;
      Esp_kill(0xff02, 0);
    }
    break;
  }
}

static inline void Sce_work_clr(void) {
  G.F_atari = -1;
  G.U_atari = -1;
  G.Use_id = -1;
  G.Get_id = -1;
  G.Room_flg[1] = 0;
  G.Use_flg[0] = 0;
  G.Use_flg[1] = 0;
  G.Use_flg[2] = 0;
  G.Use_flg[3] = 0;
  Sce.Mizu_div_ctr = 0;
}

static inline void Sce_hist_clr(void) {
  GAME_WORK *pG;
  uchar j;

  pG = &G;
  for (j = 0; j < 8; j++) {
    pG->Room_hist[j] = 0;
  }
}

static inline void Sce_room_st_clr(void) {
  GAME_WORK *pG;

  pG = &G;
  switch (pG->Room_chk_st) {
  case 3:
  case 4:
    pG->Room_chk_st = 0;
    break;
  case 5:
    pG->Room_chk_st = 0;
    Sce_hist_clr();
    break;
  }
}

static inline void Sce_room_chk(void) {
  GAME_WORK *pG;
  ushort Id;
  uchar j;

  pG = &G;
  if (G.Status_flg & STAT_TUISEKI) {
    Sce_room_st_clr();
    Id = ((pG->Stage_no + 1) << 8) + pG->Room_no;
    switch (pG->Room_chk_st) {
    case 6:
      Sce_hist_clr();
    case 0:
      if (pG->Hit_room == Id) {
        pG->Room_chk_st = 4;
      } else {
        pG->Room_chk_st = 3;
      }
      break;
    case 1:
      if (pG->Hit_room == Id) {
        pG->Room_chk_st = 4;
      }
      break;
    case 2:
      j = 0;
      do {
        if (Id == pG->Room_hist[j]) {
          pG->Hit_room = Id;
          pG->Room_chk_st = 5;
          break;
        }
      } while (j++ < 8);
      break;
    }
  }
}

static inline void Sce_kirakira_set(void) {
  ulong Cnt;
  ulong i;
  ulong D1;
  SVECTOR Svec;
  OM_WORK *pOm;

  Cnt = G.pRoom->nOmodel;
  for (i = 0; i < Cnt;) {
    pOm = &G.Ob_model[i];
    i++;
    if (!(pOm->Be_flg & BE_ACTIVE)) {
      continue;
    }
    D1 = pOm->Kira_type;
    if (!(pOm->Kira_type & 0x80)) {
      continue;
    }
    Svec.vx = 0;
    Svec.vy = -90;
    Svec.vz = 0;
    D1 = (D1 & 0x60) >> 5;
    Esp_call(ESP_BIT((uchar)(D1 & 0xf), 0, 7, ESP_FIRE), ESP_MAG_DIR(0x2800, 0), (MATRIX *)pOm->M, &Svec, 0);
  }
}

void Sce_scheduler_set(void) {
  Mem_copy(Sce_jmp_work, Sce_jmp_tbl, 0x400);
  Sce_rnd_set();
  Sce_work_clr();
  Sce_work_clr_set();
  Sce_room_chk();
  Sce.Type = SCE_TYPE_ROOM;
  Sce.pCScd = G.pRoom->pScd;
  Event_exec(1, 0);
  Sce_scheduler_main();
  Sce_kirakira_set();
}

void Sce_scheduler(void) {
  if (!(G.Stop_flg & STOP_SCE)) {
    Mem_copy(Sce_jmp_work, Sce_jmp_tbl, 0x400);
    Sce_rnd_set();
    Sce.Type = SCE_TYPE_ROOM;
    Sce.pCScd = G.pRoom->pScd;
    Event_exec(0, 1);
    Sce_evt_skip();
    Sce_scheduler_main();
    switch (Sce.Skip_st) {
    case 1:
      if (!Sce.Sce_task[Sce.Skip_task].Status) {
        Sce.Skip_st = 0;
      }
      break;
    case 8:
      if (!Sce.Sce_task[1].Status) {
        Fade_off(0);
        Sce.Skip_st = 0;
      }
      break;
    }
  }
}

void Sce_scheduler_main(void) {
  SCE_TASK *pTask;
  ulong i;
  ulong D0;

  Sce.Pl_pos[0] = PL->Pos_x;
  Sce.Pl_pos[1] = PL->Pos_y;
  Sce.Pl_pos[2] = PL->Pos_z;
  PL->Status_flg &= ~ACT_SCE_MOVED;
  if (((struct SPL_WORK *)G.pEnemy[1])->Be_flg & BE_ACTIVE) {
    Sce.Spl_pos[0] = ((struct SPL_WORK *)G.pEnemy[1])->Pos[0];
    Sce.Spl_pos[1] = ((struct SPL_WORK *)G.pEnemy[1])->Pos[1];
    Sce.Spl_pos[2] = ((struct SPL_WORK *)G.pEnemy[1])->Pos[2];
    ((struct SPL_WORK *)G.pEnemy[1])->Status_flg &= ~ACT_SCE_MOVED;
  }
  for (i = 0; i < SCE_TASK_NUM; i++) {
    pTask = &Sce.Sce_task[i];
    if (!pTask->Status) {
      continue;
    }
  loop:
    D0 = Sce_jmp_work[*pTask->Data](pTask);
    if (D0 == 1) {
      goto loop;
    }
    if (D0 == 2) {
      continue;
    }
    if (pTask->Ifel_ctr[pTask->Sub_ctr] < 0) {
      continue;
    }
    pTask->Data = (uchar *)*--pTask->pS_SP;
    pTask->Ifel_ctr[pTask->Sub_ctr]--;
    goto loop;
  }
  Sce_work_clr();
  if (Sce.Pl_pos[0] != PL->Pos_x || Sce.Pl_pos[1] != PL->Pos_y ||
      Sce.Pl_pos[2] != PL->Pos_z) {
    PL->Status_flg |= ACT_SCE_MOVED;
  }
  if (((struct SPL_WORK *)G.pEnemy[1])->Be_flg & BE_ACTIVE) {
    if (Sce.Spl_pos[0] != ((struct SPL_WORK *)G.pEnemy[1])->Pos[0] || Sce.Spl_pos[1] != ((struct SPL_WORK *)G.pEnemy[1])->Pos[1] ||
        Sce.Spl_pos[2] != ((struct SPL_WORK *)G.pEnemy[1])->Pos[2]) {
      ((struct SPL_WORK *)G.pEnemy[1])->Status_flg |= ACT_SCE_MOVED;
    }
  }
}
