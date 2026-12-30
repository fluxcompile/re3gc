#include "types.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "debug_print.h"
#include "game_work.h"
#include "pad_key.h"
#include "room.h"
#include "sce.h"
#include "st_work.h"
#include "em_sub.h"
#include "pad.h"
#include "sce0.h"
#include "status.h"
#include "sub.h"
#include "moji_work.h"
#include "sys_flg.h"
#include "em_func.h"
#include "sound.h"
#include "main.h"
#include "mojidisp.h"
#include "item_id.h"

/* AOT (scene attribute) checks: every frame the player, enemies, objects and the sub player
 * are tested against the room's AOT boxes, and a hit runs the handler for the AOT's type. */

typedef struct SCE_ITEM_DATA {
  short Data0;            /* 0x0 */
  ushort Data1;           /* 0x2 */
  uchar Mess_type;        /* 0x4 */
  uchar pad5;             /* 0x5 */
  uchar Om_no;            /* 0x6 */
  uchar Free;             /* 0x7 */
} SCE_ITEM_DATA;

#define PLAYER(pG) ((ENEMY_WORK *)(pG)->Player)
#define AT_SCE_NO(pEm) (((uchar *)(pEm))[0xC])

void Key_lost(void);
void Door_lock_entrance(void);
void Item_mess_entrance(void);
void Save_entrance(void);
void Item_box_entrance(void);
void Hikidashi_entrance(void);
void Yesno_entrance(void);
ulong Nothing(void *pAot);
ulong Sce_Door(void *pAot);
ulong Sce_Item(SCE_ITEM_DATA *pAot);
ulong Sce_Normal(void *pAot);
ulong Sce_Message(void *pAot);
ulong Sce_Event(void *pAot);
ulong Sce_Flg_chg(void *pAot);
ulong Sce_Water(void *pAot);
ulong Sce_Save(void *pAot);
ulong Sce_Itembox(void *pAot);
ulong Sce_Sys_flg_set(void *pAot);
ulong Sce_Hikidashi(void *pAot);
ulong Sce_Damage(void *pAot);
ulong Sce_Door_demo(void *pAot);
ulong Sce_Yesno(void *pAot);

long Key_work2;
SCE_AOT *pCAot;
ulong Old_Fatari;
ulong Old_Uatari;
ulong Hit_action;
long Key_work;
short At_Dir_spd;
short At_Spd_add;
OM_WORK *At_pOwork;
void *pAot_bak;
SCE_ITEM_DATA *pItem_dat;

ulong (*Sce_at_jump_tbl[16])(void *p) = {
  Nothing, Sce_Door, (ulong (*)(void *))Sce_Item, Sce_Normal, Sce_Message, Sce_Event, Sce_Flg_chg, Sce_Water, Sce_Save,
  Sce_Itembox, Sce_Sys_flg_set, Sce_Hikidashi, Sce_Damage, Sce_Door_demo, Sce_Yesno, 0
};

ulong Sce_at_check(ENEMY_WORK *pEm, ulong attribute, ulong auto_flg) {
  SVECTOR Svec;
  VECTOR Vec;
  ulong j;
  ulong Hit_flg;
  ulong i;
  ulong D0;
  short Work[10];
  SCE_AOT *pAot;

  Svec.vx = 620;
  Svec.vz = 0;
  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Vec.vx = Svec.vx + pEm->Pos_x;
  Vec.vz = Svec.vz + pEm->Pos_z;
  G.pEm = pEm;
  i = 0;
  pAot = G.Sce_aot[AOT_SLOT_LAST];
  D0 = G.nSce_aot;
  if (pAot) {
    if (!pAot->Id) {
      D0++;
    }
    j = AOT_SLOT_LAST;
  } else {
    j = 0;
  }
  while (i < D0) {
    pCAot = pAot = G.Sce_aot[j];
    if (j == AOT_SLOT_LAST) {
      j = 0;
    } else {
      j++;
    }
    if (!pAot) {
      continue;
    }
    i++;
    Old_Fatari = G.F_atari;
    Old_Uatari = G.U_atari;
    if (pAot->Id == AOT_ID_WATER && pAot->Data[1] != 0xffff) {
      ((short *)pAot->Data)[0] = Swap16(G.Ob_model[Swap16(pAot->Data[1])].Pos_y);
    }
    if (!(pAot->Type & attribute)) {
      continue;
    }
    if ((pAot->Type & SAT_ACTION) != auto_flg) {
      continue;
    }
    if (pAot->Id == AOT_ID_DOOR) {
      if (Hit_action) {
        continue;
      }
      if (PL->Damage_cnt) {
        continue;
      }
      if ((G.Key & KEY_AIM) && (PL->Type & PL_TYPE_WEAPON_MASK)) {
        continue;
      }
      if (!(G.Key & KEY_ACTION)) {
        continue;
      }
      if (G.Status_flg & STAT_STATUS_LOCK) {
        continue;
      }
      if (Moji.Mess_flg & (MESSF_ACTIVE | MESSF_CLOSED)) {
        continue;
      }
      if (Game.Status_on) {
        continue;
      }
    }
    if ((uchar)pAot->nFloor != AOT_FLOOR_ANY && pEm->nFloor != pAot->nFloor) {
      continue;
    }
    if (pAot->Super & AOT_SUPER_ON) {
      if (pAot->Super & AOT_SUPER_ENEMY) {
        Work[0] = G.pEnemy[pAot->Super & 0x3f]->Pos_x;
        Work[1] = G.pEnemy[pAot->Super & 0x3f]->Pos_z;
      } else {
        Work[0] = G.Ob_model[pAot->Super & 0x3f].Pos_x;
        Work[1] = G.Ob_model[pAot->Super & 0x3f].Pos_z;
      }
    } else {
      *(ulong *)Work = 0;
    }
    if (pAot->Type & SAT_4P) {
      Work[2] = Work[0] + (short)Get_le16(&pAot->X);
      Work[3] = Work[1] + (short)Get_le16(&pAot->Z);
      Work[4] = Work[0] + (short)Get_le16(&pAot->W);
      Work[5] = Work[1] + (short)Get_le16(&pAot->D);
      Work[6] = Work[0] + (short)Get_le16(&pAot->Data[0]);
      Work[7] = Work[1] + (short)Get_le16(&pAot->Data[1]);
      Work[8] = Work[0] + (short)Get_le16(&pAot->Data[2]);
      Work[9] = Work[1] + (short)Get_le16(&pAot->Data[3]);
    } else {
      Work[2] = Work[0] + (short)Get_le16(&pAot->X);
      Work[3] = Work[1] + (short)Get_le16(&pAot->Z);
      Work[4] = Swap16(pAot->W);
      Work[5] = Swap16(pAot->D);
    }
    if (pAot->Type & SAT_UNDER) {
      if (pAot->Type & SAT_4P) {
        Hit_flg = Hit_ck_point4((VECTOR *)&pEm->Pos_x, (struct ROOM_CCUT *)Work);
        if (auto_flg == SAT_ACTION) {
          Hit_action = Hit_flg;
        }
      } else {
        Hit_flg = Hit_ck_box(&pEm->Pos_x, (HIT_BOX *)&Work[2]);
        if (auto_flg == SAT_ACTION) {
          Hit_action = Hit_flg;
        }
      }
      if (Hit_flg) {
        G.U_atari = j - 1;
        goto hit;
      }
    }
    if (!(pAot->Type & SAT_FRONT)) {
      continue;
    }
    if (pAot->Type & SAT_4P) {
      Hit_flg = Hit_ck_point4(&Vec, (struct ROOM_CCUT *)Work);
      if (auto_flg == SAT_ACTION) {
        Hit_action = Hit_flg;
      }
    } else {
      Hit_flg = Hit_ck_box((long *)&Vec, (HIT_BOX *)&Work[2]);
      if (auto_flg == SAT_ACTION) {
        Hit_action = Hit_flg;
      }
    }
    if (!Hit_flg) {
      continue;
    }
    G.F_atari = j - 1;
  hit:
    if (auto_flg) {
      if (!pAot->Id) {
        continue;
      }
      AT_SCE_NO(pEm) = j - 1;
      if (pAot->Type & SAT_4P) {
        return Sce_at_jump_tbl[pAot->Id](&pAot->Data[4]);
      }
      return Sce_at_jump_tbl[pAot->Id](pAot->Data);
    }
    AT_SCE_NO(pEm) = j - 1;
    if (pAot->Type & SAT_4P) {
      Sce_at_jump_tbl[pAot->Id](&pAot->Data[4]);
    } else {
      Sce_at_jump_tbl[pAot->Id](pAot->Data);
    }
  }
  return 0;
}

void Sce_at(void) {
  ENEMY_WORK **ppEw;
  ENEMY_WORK *pEw;
  ENEMY_WORK *pEw2;

  if (PL->Life < 0) {
    return;
  }
  PL->Water = 0;
  Hit_action = 0;
  if (PL->Damage_cnt || Game.Status_on) {
    G.Status_flg &= ~STAT_ACTION_TRG;
  }
  if (G.Status_flg & STAT_ACTION_TRG) {
    Sce_at_check(PL, SAT_PLAYER, SAT_ACTION);
  }
  Sce_at_check(PL, SAT_PLAYER, 0);
  for (ppEw = &G.pEnemy[2]; ppEw != G.pEnemy_end; ppEw++) {
    pEw = *ppEw;
    if (pEw->Be_flg & BE_ACTIVE) {
      pEw->Water = 0;
      Sce_at_check(pEw, SAT_ENEMY, 0);
    }
  }
  pEw = (ENEMY_WORK *)G.Ob_model;
  pEw2 = (ENEMY_WORK *)&G.Ob_model[G.pRoom->nOmodel];
  while (pEw < pEw2) {
    if (pEw->Be_flg & BE_ACTIVE) {
      pEw->Water = 0;
      Sce_at_check(pEw, SAT_OBJECT, 0);
    }
    pEw = (ENEMY_WORK *)((OM_WORK *)pEw + 1);
  }
  if (G.pEnemy[1]->Be_flg & BE_ACTIVE) {
    G.pEnemy[1]->Water = 0;
    Sce_at_check(G.pEnemy[1], SAT_PARTNER, 0);
  }
}

ulong Nothing(void *pAot) {
  G.F_atari = Old_Fatari;
  G.U_atari = Old_Uatari;
  return 0;
}

ulong Sce_Door(void *pAot) {
  IN_DOOR_WORK *pDoor;
  GAME_WORK *pG;
  ulong Key_type;
  long Key_work;

  pDoor = pAot;
  pG = &G;
  G.pAot_data = pCAot;
  G.pAot_dat2 = (uchar *)pAot;
  if (G.Status_flg & STAT_CUT_CHANGED) {
    return 0;
  }
  if ((pDoor->Key_id & DOOR_KEY_LOCK)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Mess_set(0, MESA_SRC_SYS, (uchar *)(0xc), STOP_ALL);
      return 0;
    }
    if (!Flg_ck(pG->Key_flg, pDoor->Key_id & DOOR_KEY_FLG)) {
      Key_type = pDoor->Key_type;
      if (Key_type == DOOR_KEY_UNLOCK) {
        Snd_se_stad(0x226, 0, 0, 0);
        Mess_set(0, MESA_SRC_SYS, (uchar *)(0x11), STOP_ALL);
        goto unlock;
      }
      if (Key_type == DOOR_KEY_INSIDE) {
        Snd_se_stad(0x216, 0, 0, 0);
        Mess_set(0, MESA_SRC_SYS, (uchar *)(0x12), STOP_ALL);
        return 0;
      }
      Key_work = Search_item_id(Key_type, 0);
      if (Key_work >= 0) {
        Moji.Mess_item = Key_type;
        Mess_set(0, MESA_SRC_SYS, (uchar *)(5), STOP_ALL);
        if (!pDoor->Knock_type) {
          Snd_se_stad(0x225, 0, 0, 0);
        } else {
          Snd_se_stad(0x204, 0, 0, 0);
        }
        pG->Front_func = Key_lost;
        pG->Front_func_rtn = Key_work + 1;
      unlock:
        Flg_on(pG->Key_flg, pDoor->Key_id & DOOR_KEY_FLG);
      } else {
        if (!pAot) {
        }
        if (pDoor->Lock_flg & DOOR_LOCK_ROOM_MES) {
          if (!pDoor->Knock_type) {
            Snd_se_stad(0x216, 0, 0, 0);
          } else {
            Snd_se_stad(0x205, 0, 0, 0);
          }
          Mess_set(0, MESA_SRC_ROOM, (uchar *)(pDoor->Lock_flg & DOOR_LOCK_MES_NO), STOP_ALL);
        } else {
          if (!pDoor->Knock_type) {
            Snd_se_stad(0x216, 0, 0, 0);
          } else {
            Snd_se_stad(0x205, 0, 0, 0);
          }
          Mess_set(0, MESA_SRC_SYS, (uchar *)(Key_type - 0x5f), STOP_ALL);
        }
      }
      return 0;
    }
  }
  if (pDoor->Lock_flg & DOOR_LOCK_ASK) {
    if (pDoor->Door_type == 4) {
      Mess_set(0, MESA_SRC_SYS, (uchar *)(0xa), STOP_ALL);
    } else {
      Mess_set(0, MESA_SRC_SYS, (uchar *)(0xb), STOP_ALL);
    }
    pG->Front_func = Door_lock_entrance;
    pG->Front_func_rtn = 0;
    return 0;
  }
  Game.Doordemo_flg = 1;
  G.pSce_aot_on = pAot;
  G.Stop_flg |= STOP_ALL;
  return 0;
}

void Key_lost(void) {
  GAME_WORK *pG;
  char Rest;

  pG = &G;
  switch (pG->Front_func_rtn) {
  case 0:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (pG->Select == 0) {
        Sort_item(Key_work);
      }
      pG->Front_func = 0;
    }
    break;
  default:
    Key_work = pG->Front_func_rtn - 1;
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      Rest = Item_decrease(Key_work, 1, 1);
      if (Rest == 0) {
        Mess_set(0, MESA_SRC_SYS, (uchar *)(0x10), STOP_ALL);
        G.Stop_flg |= STOP_ALL;
      } else {
        pG->Front_func = 0;
      }
      pG->Front_func_rtn = 0;
    }
    break;
  }
}

void Door_lock_entrance(void) {
  GAME_WORK *pG;

  pG = &G;
  switch (pG->Front_func_rtn) {
  case 0:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (pG->Select == 0) {
        Game.Doordemo_flg = 1;
        G.pSce_aot_on = (struct IN_DOOR_WORK *)G.pAot_dat2;
        G.Stop_flg |= STOP_ALL;
      }
      pG->Front_func = 0;
      pG->Front_func_rtn = 0;
    }
    break;
  }
}

ulong Sce_Item(SCE_ITEM_DATA *pAot) {
  GAME_WORK *pG;

  pG = &G;
  G.pAot_data = pCAot;
  G.pAot_dat2 = (uchar *)pAot;
  DPRINTF("", &G.pAot_dat2, pAot);
  if (pAot->Free & 1) {
    PLAYER(pG)->Routine_1 = PL_MV_PICKUP;
    PLAYER(pG)->Routine_2 = 0;
    return 1;
  }
  if (pAot->Mess_type >= 0xf8) {
    pG->Front_func = Item_mess_entrance;
    pG->Front_func_rtn = 0;
    return 0;
  }
  St.St_type = 1;
  Game.Stop_bak = G.Stop_flg;
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Status_on = 1;
  return 0;
}

void Item_mess_entrance(void) {
  GAME_WORK *pG;
  SCE_ITEM_DATA *pI;

  pG = &G;
  pI = (SCE_ITEM_DATA *)pG->pAot_dat2;
  switch (pG->Front_func_rtn) {
  case 0:
    Moji.Mess_item = Get_le16(pI);
    Mess_set(0, MESA_SRC_SYS, (uchar *)(6), STOP_ALL);
    G.Stop_flg |= STOP_ALL;
    pG->Front_func_rtn = 1;
    break;
  case 1:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pG->Front_func = 0;
      pG->Front_func_rtn = 0;
      St.St_type = 1;
      Game.Stop_bak = G.Stop_flg;
      G.Stop_flg |= STOP_ALL;
      G.Status_flg |= STAT_STATUS_SCREEN;
      Game.Status_on = 1;
    }
    break;
  }
}

ulong Sce_Normal(void *pAot) {
  return 0;
}

ulong Sce_Message(void *pAot) {
  Mess_set(0, Get_le16((ushort *)pAot + 1) | MESA_SRC_ROOM, (uchar *)Get_le16(pAot), Get_le16((ushort *)pAot + 2) << 16);
  return 0;
}

ulong Sce_Event(void *pAot) {
  if ((G.Stop_flg & STOP_SCE) == 0) {
    Event_exec(Get_le16(pAot), ((uchar *)pAot)[3]);
  }
  return 0;
}

ulong Sce_Flg_chg(void *pAot) {
  ulong *pFlg;

  pFlg = Flg_addr[Get_le16(pAot)] + ((Get_le16((ushort *)pAot + 1) & 0xff) >> 5);
  if (Get_le16((ushort *)pAot + 2)) {
    *pFlg |= 0x80000000 >> (Get_le16((ushort *)pAot + 1) & 0x1f);
  } else {
    *pFlg &= ~(0x80000000 >> (Get_le16((ushort *)pAot + 1) & 0x1f));
  }
  return 0;
}

ulong Sce_Water(void *pAot) {
  G.pEm->Water = Get_le16(pAot);
  return 0;
}

ulong Sce_Save(void *pAot) {
  GAME_WORK *pG;

  pG = &G;
  pG->Back_func = Save_entrance;
  pG->Back_func_rtn = 0;
  pG->Save_area = Get_le16(pAot);
  Game.Stop_bak = G.Stop_flg;
  G.Stop_flg |= STOP_ALL;
  return 0;
}

void Save_entrance(void) {
  GAME_WORK *pG;

  pG = &G;
  switch (pG->Back_func_rtn) {
  case 0:
    if (Search_item_id(ITEM_INK_RIBBON, 0) >= 0) {
      Mess_set(0, MESA_SRC_SYS, (uchar *)(1), STOP_ALL);
      pG->Back_func_rtn = 1;
    } else {
      G.Stop_flg = Game.Stop_bak;
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
      Mess_set(0, MESA_SRC_SYS, 0, STOP_ALL);
    }
    break;
  case 1:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (pG->Select == 0) {
        Game.Status_on = 1;
        G.System_flg |= SYS_SAVE;
      } else {
        pG->Stop_flg = Game.Stop_bak;
      }
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
    }
    break;
  }
}

ulong Sce_Itembox(void *pAot) {
  GAME_WORK *pG;

  pG = &G;
  St.St_type = 2;
  pG->Back_func = Item_box_entrance;
  pG->Back_func_rtn = 0;
  return 0;
}

void Item_box_entrance(void) {
  GAME_WORK *pG;

  pG = &G;
  switch (pG->Back_func_rtn) {
  case 0:
    At_Dir_spd = 1;
    At_Spd_add = 3;
    Game.Stop_bak = G.Stop_flg;
    G.Stop_flg |= (STOP_ALL & ~STOP_PLAYER);
    Snd_se_stad(0x214, 0, 0, 0);
    At_pOwork = pG->Ob_model;
    pG->Back_func_rtn = 1;
  case 1:
    At_pOwork->Cdir_z -= At_Dir_spd;
    At_Dir_spd += At_Spd_add;
    if (At_pOwork->Cdir_z <= -400) {
      pG->Back_func_rtn = 2;
      At_Spd_add *= -1;
    }
    break;
  case 2:
    At_pOwork->Cdir_z -= At_Dir_spd;
    At_Dir_spd += At_Spd_add;
    if (At_Dir_spd > 0) {
      break;
    }
    G.Status_flg |= STAT_STATUS_SCREEN;
    Game.Status_on = 1;
    At_Dir_spd = 0;
    pG->Back_func_rtn = 3;
  case 3:
    if (++At_Dir_spd <= 6) {
      break;
    }
    At_pOwork->Cdir_z = 0;
    pG->Back_func = 0;
    pG->Back_func_rtn = 0;
    break;
  }
}

ulong Sce_Sys_flg_set(void *pAot) {
  G.pAot_dat2 = (uchar *)pAot;
  G.System_flg |= SYS_EVENT_PROG;
  return 0;
}

ulong Sce_Hikidashi(void *pAot) {
  GAME_WORK *pG;
  ushort *pDat;
  SCE_ITEM_DATA *pI;
  ulong *pFlg;

  pG = &G;
  pDat = pAot;
  DPRINTF("", &pAot, &pDat);
  if (!pG->Front_func && !PLAYER(pG)->Damage_cnt && !(G.Status_flg & STAT_STATUS_SCREEN) &&
      !(G.Status_flg & STAT_STATUS_LOCK) && pG->Next_cut_no == pG->Cut_no) {
    if (G.Stage_no >= 2) {
      pFlg = pG->Item_flg2;
    } else {
      pFlg = pG->Item_flg;
    }
    if (!Flg_ck(pFlg, Swap16(pG->Sce_aot[Get_le16(pDat + 1)]->Data[2]))) {
      if (!Flg_ck(pG->Key_flg, Get_le16(pDat))) {
        if (Search_item_id(ITEM_LOCKPICK, 0) >= 0) {
          pG->pAot_data = pCAot;
          pG->pAot_dat2 = (uchar *)pAot;
          pG->Front_func_rtn = 1;
          pG->Front_func = Hikidashi_entrance;
        } else {
          Mess_set(0, MESA_SRC_ROOM, (uchar *)(Get_le16(pDat + 2) >> 8), STOP_ALL);
        }
      } else {
        pG->pAot_data = pCAot;
        pG->pAot_dat2 = (uchar *)pAot;
        Snd_se_stad(0x228, 0, 0, 0);
        pI = (SCE_ITEM_DATA *)pG->Sce_aot[Get_le16(pDat + 1)]->Data;
        pG->Ob_model[pI->Om_no].Be_flg |= BE_ACTIVE | BE_ALWAYS_DRAW;
        Cut_change(Get_le16(pDat + 2) & 0xff);
        Game.Stop_bak = pG->Stop_flg;
        G.Stop_flg |= STOP_ALL;
        G.Status_flg |= STAT_STATUS_LOCK;
        pG->pCcut->Xz[0][0] = -32700;
        pG->pCcut->Xz[1][0] = -32700;
        pG->pCcut->Xz[2][0] = -32600;
        pG->pCcut->Xz[3][0] = -32600;
        pG->pCcut->Xz[0][1] = -32700;
        pG->pCcut->Xz[1][1] = -32600;
        pG->pCcut->Xz[2][1] = -32600;
        pG->pCcut->Xz[3][1] = -32700;
        pG->Front_func_rtn = 35;
        pG->Front_func = Hikidashi_entrance;
      }
    } else {
      Mess_set(0, MESA_SRC_SYS, (uchar *)(4), STOP_ALL);
    }
  }
  return 0;
}

void Hikidashi_entrance(void) {
  GAME_WORK *pG;
  ushort *pDat;

  pG = &G;
  pDat = (ushort *)pG->pAot_dat2;
  switch (pG->Front_func_rtn) {
  case 0:
    break;
  case 1:
    Moji.Mess_item = ITEM_LOCKPICK;
    Mess_set(0, MESA_SRC_ROOM, (uchar *)((Get_le16(pDat + 2) >> 8) + 1), STOP_ALL);
    pG->Front_func_rtn = 2;
    break;
  case 2:
    if (Moji.Mess_flg & MESSF_ACTIVE) {
      break;
    }
    if (!(pG->Select & 1)) {
      Flg_on(pG->Key_flg, Get_le16(pDat));
      Moji.Mess_item = ITEM_LOCKPICK;
      Mess_set(0, MESA_SRC_SYS, (uchar *)(5), STOP_ALL);
    }
    pG->Front_func = 0;
    pG->Front_func_rtn = 0;
    break;
  case 4:
    if (G.Status_flg & STAT_STATUS_SCREEN) {
      break;
    }
    G.Status_flg &= ~STAT_CUT_LOCK;
    pG->Ob_model[pItem_dat->Om_no].Be_flg &= ~(BE_ACTIVE | BE_ALWAYS_DRAW);
    pG->Front_func = 0;
    pG->Front_func_rtn = 0;
    break;
  case 5:
    pAot_bak = pG->pAot_data;
    pItem_dat = (SCE_ITEM_DATA *)pG->Sce_aot[Get_le16(pDat + 1)]->Data;
    pG->pAot_data = pG->Sce_aot[Get_le16(pDat + 1)];
    pG->pAot_dat2 = (uchar *)pG->Sce_aot[Get_le16(pDat + 1)]->Data;
    St.St_type = 1;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    G.Status_flg |= STAT_STATUS_SCREEN;
    Game.Status_on = 1;
    Cut_change(pG->Cut_no_old);
    pG->Cut_no = pG->Cut_no_old;
    G.Status_flg |= STAT_CUT_LOCK;
    St.Cut_chg_flg = 1;
    pG->Front_func_rtn--;
    break;
  case 3:
  default:
    pG->Front_func_rtn--;
    break;
  }
}

ulong Sce_Damage(void *pAot) {
  long Dir;

  if (!(G.pEm->Damage_cnt & DAMAGE_LOCK)) {
    if (G.pEm->Status_flg & ACT_DAMAGE_SKIP) {
      G.pEm->Status_flg &= ~ACT_DAMAGE_SKIP;
    } else {
      G.pEm->Damage_cnt |= DAMAGE_LOCK;
      G.pEm->Life -= Get_le16((ushort *)pAot + 1);
      if (G.pEm->Life < 0) {
        if (G.pEm->Routine_0 != RT_DIE) {
          G.pEm->Routine_0 = RT_DIE;
          G.pEm->Routine_1 = 0;
          G.pEm->Routine_2 = 0;
          G.pEm->Routine_3 = 0;
        }
      } else {
        G.pEm->Routine_0 = RT_DAMAGE;
        G.pEm->Routine_1 = Get_le16(pAot);
        G.pEm->Routine_2 = 0;
        G.pEm->Routine_3 = 0;
        Dir = Direction_ck(pCAot->X + pCAot->W / 2, pCAot->Z + pCAot->D / 2, G.pEm->Pos_x, G.pEm->Pos_z);
        Dir -= G.pEm->Cdir_y;
        G.pEm->Spd_x = 200;
        Add_speedXZ(G.pEm, Dir);
        Rumble_pulse(4, 0);
        Rumble_set(10, 150, 0);
      }
    }
  }
  return 1;
}

ulong Sce_Door_demo(void *pAot) {
  IN_DOOR_WORK *pDoor;
  GAME_WORK *pG;

  pDoor = pAot;
  pG = &G;
  if (G.Status_flg & STAT_CUT_CHANGED) {
    return 0;
  }
  if (PL->Damage_cnt) {
    return 0;
  }
  if (G.Status_flg & STAT_STATUS_LOCK) {
    return 0;
  }
  if (Moji.Mess_flg & (MESSF_ACTIVE | MESSF_CLOSED)) {
    return 0;
  }
  Game.Doordemo_flg = 1;
  G.pSce_aot_on = pAot;
  G.Stop_flg |= STOP_ALL;
  return 0;
}

ulong Sce_Yesno(void *pAot) {
  GAME_WORK *pG;

  pG = &G;
  pG->Back_func = Yesno_entrance;
  pG->Back_func_rtn = 0;
  Game.Stop_bak = G.Stop_flg;
  G.Stop_flg |= STOP_ALL;
  return 0;
}

void Yesno_entrance(void) {
  GAME_WORK *pG;

  pG = &G;
  switch (pG->Back_func_rtn) {
  case 0:
    Mess_set(0, MESA_SRC_SYS, (uchar *)(7), STOP_ALL);
    pG->Back_func_rtn = 1;
    break;
  case 1:
    if (Moji.Mess_flg & MESSF_ACTIVE) {
      break;
    }
    if (pG->Select == 0) {
      SET_ROUTINE(PL, RT_MOVE, PL_MV_IDLE, 0, 0);
      G.Stop_flg = Game.Stop_bak;
      if (PLAYER(pG)->Status_flg & ACT_POISON) {
        PLAYER(pG)->Status_flg &= ~ACT_POISON;
        Mess_set(0, MESA_SRC_SYS, (uchar *)(8), STOP_ALL);
      } else {
        Mess_set(0, MESA_SRC_SYS, (uchar *)(9), STOP_ALL);
      }
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
    } else {
      G.Stop_flg = Game.Stop_bak;
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
    }
    break;
  }
}

long Water_ck(long Pos_x, long Pos_z) {
  VECTOR Vec;
  ulong j;
  ulong i;
  ulong D0;
  SCE_AOT *pAot;
  short Work[10];

  Vec.vx = Pos_x;
  Vec.vy = 0;
  Vec.vz = Pos_z;
  i = 0;
  j = 0;
  D0 = G.nSce_aot;
  while (i < D0) {
    pAot = G.Sce_aot[j++];
    if (!pAot) {
      continue;
    }
    i++;
    if (pAot->Id != AOT_ID_WATER) {
      continue;
    }
    if (pAot->Type & SAT_4P) {
      Work[2] = Get_le16(&pAot->X);
      Work[3] = Get_le16(&pAot->Z);
      Work[4] = Get_le16(&pAot->W);
      Work[5] = Get_le16(&pAot->D);
      Work[6] = Get_le16(&pAot->Data[0]);
      Work[7] = Get_le16(&pAot->Data[1]);
      Work[8] = Get_le16(&pAot->Data[2]);
      Work[9] = Get_le16(&pAot->Data[3]);
      if (Hit_ck_point4(&Vec, (struct ROOM_CCUT *)Work)) {
        return (short)Get_le16(&pAot->Data[4]);
      }
    } else {
      Work[2] = Get_le16(&pAot->X);
      Work[3] = Get_le16(&pAot->Z);
      Work[4] = Swap16(pAot->W);
      Work[5] = Swap16(pAot->D);
      if (Hit_ck_box((long *)&Vec, (HIT_BOX *)&Work[2])) {
        return (short)Get_le16(&pAot->Data[0]);
      }
    }
  }
  return 0;
}
