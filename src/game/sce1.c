#include "types.h"
#include "game_work.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_work.h"
#include "sce.h"
#include "st_work.h"
#include "pad.h"
#include "sce0.h"
#include "shi_tsk.h"
#include "moji_work.h"
#include "sys_flg.h"
#include "oba.h"
#include "libgte.h"
#include "sub.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "SND.h"
#include "snd_sub.h"
#include "d_put.h"
#include "mojidisp.h"
#include "sub_bgm.h"
#include "movie.h"
#include "door.h"
#include "rain.h"
#include "snd_emu.h"
#include "trans.h"

/* Scenario script opcodes: flow control, flags, members, cuts, sound. */

/* Script variables: shorts in the game work. */
#define SCE_VAR(n) (((short *)&G.F_atari)[n])
#define STATUS_FLG (G.Status_flg)
#define CUT_NO (G.Cut_no)
#define BG_CHG_FLG (Main.Bg_chg_flg)
#define MESS_FLG (Moji.Mess_flg)

#define SCE_CASE 0x15
#define SCE_DEFAULT 0x16
#define SCE_ESWITCH 0x17

#define SCE_CMP_EQ 0
#define SCE_CMP_GT 1
#define SCE_CMP_GE 2
#define SCE_CMP_LT 3
#define SCE_CMP_LE 4
#define SCE_CMP_NE 5
#define SCE_CMP_AND 6

#define SCE_CALC_ADD 0
#define SCE_CALC_SUB 1
#define SCE_CALC_MUL 2
#define SCE_CALC_DIV 3
#define SCE_CALC_MOD 4
#define SCE_CALC_OR 5
#define SCE_CALC_AND 6
#define SCE_CALC_XOR 7
#define SCE_CALC_NOT 8
#define SCE_CALC_SHL 9
#define SCE_CALC_SHR 10
#define SCE_CALC_SAR 11

ulong While_main(SCE_TASK *pSce, uchar *pData, uchar Ofs);
void Cut_chg_main(ulong Cut_no);

#define SPD(p) ((short *)(p)->Spd_x)
#define SPD_X 0
#define SPD_Y 1
#define SPD_Z 2
#define DSPD_X 3
#define DSPD_Y 4
#define DSPD_Z 5
#define ASPD_X 6
#define ASPD_Y 7
#define ASPD_Z 8
#define ADSPD_X 9
#define ADSPD_Y 10
#define ADSPD_Z 11

void Calc_branch(ulong Exp, short *Ans, ulong Num);

void Member_set_branch(ENEMY_WORK *pW, ulong Id, long Data);
long Load_member_branch(ENEMY_WORK *pW, ulong Member);

short *Load_member_addr_branch(ENEMY_WORK *pW, ulong Member);

ulong Cmp(SCE_TASK *pSce);
ulong Sce_fade_set(SCE_TASK *pSce);
ulong Work_set(SCE_TASK *pSce);
ulong Ck(SCE_TASK *pSce);
ulong Set(SCE_TASK *pSce);
ulong Cut_replace(SCE_TASK *pSce);
ulong Sce_shake_on(SCE_TASK *pSce);
ulong Sce_line_main(SCE_TASK *pSce);
ulong Se_on(SCE_TASK *pSce);
ulong Sce_bgm_control(SCE_TASK *);
ulong Sce_snd_ck(SCE_TASK *pSce);

extern long R502_power_flg;
extern long Murphy_bgm_flg;

ulong *Flg_addr[50] = {
    &G.System_flg, &G.Status_flg, &G.Stop_flg, G.Scenario_flg, G.Room_flg, G.Enemy_flg, G.Enemy_flg2,
    G.Item_flg, G.Item_flg2, G.Key_flg, (ulong *)&G.Psp_flg[0], (ulong *)&G.Psp_flg[1], (ulong *)&G.Psp_flg[2],
    (ulong *)&G.Psp_flg[3], (ulong *)&G.Psp_flg[4], (ulong *)&G.Psp_flg[5], (ulong *)&G.Psp_flg[6],
    (ulong *)&G.Psp_flg[7], (ulong *)&G.Psp_flg[8], (ulong *)&G.Psp_flg[9], (ulong *)&G.Psp_flg[10],
    (ulong *)&G.Psp_flg[11], (ulong *)&G.Psp_flg[12], (ulong *)&G.Psp_flg[13], (ulong *)&G.Psp_flg[14],
    (ulong *)&G.Psp_flg[15], (ulong *)&G.Psp_flg[16], (ulong *)&G.Psp_flg[17], (ulong *)&G.Psp_flg[18],
    (ulong *)&G.Psp_flg[19], (ulong *)&G.Psp_flg[20], (ulong *)&G.Psp_flg[21], (ulong *)&G.Psp_flg[22],
    (ulong *)&G.Psp_flg[23], (ulong *)&G.Psp_flg[24], (ulong *)&G.Psp_flg[25], (ulong *)&G.Psp_flg[26],
    (ulong *)&G.Psp_flg[27], (ulong *)&G.Psp_flg[28], (ulong *)&G.Psp_flg[29], (ulong *)&G.Psp_flg[30],
    (ulong *)&G.Psp_flg[31], (ulong *)G.pad211C, (ulong *)&Moji.Mess_flg, G.Use_flg, G.Sca_flg,
    G.Item_c_flg, G.Rnd_flg, G.Rnd_flg2, &G.Bonus_flg,
};
long Murphy_bgm_flg;
long R502_power_flg;

ulong Nop(SCE_TASK *pSce) {
  pSce->Data++;
  return 1;
}

ulong Evt_end(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *D0;
  ulong *D1;

  Sub_ctr = pSce->Sub_ctr;
  if (Sub_ctr != 0) {
    Sub_ctr--;
    D0 = pSce->Ret_addr[Sub_ctr];
    D1 = &pSce->Stack[Sub_ctr][pSce->Ifel_ctr[Sub_ctr] + 1];
    pSce->Data = D0;
    pSce->pS_SP = D1;
    pSce->Sub_ctr = Sub_ctr;
    return 1;
  }
  pSce->Status = 0;
  return 2;
}

ulong Evt_next(SCE_TASK *pSce) {
  pSce->Data++;
  return 2;
}

ulong Evt_chain(SCE_TASK *pSce) {
  Event_init(pSce, pSce->Data[3]);
  return 1;
}

ulong Evt_exec(SCE_TASK *pSce) {
  ulong Task_level;
  ulong Evt_no;

  Task_level = pSce->Data[1];
  Evt_no = pSce->Data[3];
  pSce->Data += 4;
  Event_exec(Task_level, Evt_no);
  return 1;
}

ulong Evt_skip_set(SCE_TASK *pSce) {
  if (pSce->Data[1] == 1) {
    Sce.Skip_st = 1;
    Sce.Skip_evt = pSce->Data[3];
    Sce.Skip_task = pSce->Task_level;
    pSce->Data += 4;
  } else {
    Sce.Skip_st = 0;
    Sce.Skip_task = 0;
    pSce->Data += 2;
  }
  return 1;
}

ulong Evt_kill(SCE_TASK *pSce) {
  Sce.Sce_task[pSce->Data[1]].Status = 0;
  pSce->Data += 2;
  return 1;
}

ulong Ifel_ck(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;

  pSce->Data += 4;
  pData = pSce->Data;
  D0 = Get_le16(pData - 2);
  pSce->Ifel_ctr[pSce->Sub_ctr]++;
  *pSce->pS_SP++ = (ulong)(pData + D0);
  return 1;
}

ulong Else_ck(SCE_TASK *pSce) {
  pSce->pS_SP--;
  pSce->Data += Get_le16(pSce->Data + 2);
  pSce->Ifel_ctr[pSce->Sub_ctr]--;
  return 1;
}

ulong Endif(SCE_TASK *pSce) {
  pSce->pS_SP--;
  pSce->Data += 2;
  pSce->Ifel_ctr[pSce->Sub_ctr]--;
  return 1;
}

ulong Sleep(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *p;

  p = pSce->Data++;
  Sub_ctr = pSce->Sub_ctr;
  pSce->Lcnt[Sub_ctr][++pSce->Loop_ctr[Sub_ctr]] = Get_le16(p + 2);
  return 1;
}

ulong Sleeping(SCE_TASK *pSce) {
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  if (--pSce->Lcnt[Sub_ctr][pSce->Loop_ctr[Sub_ctr]] == 0) {
    pSce->Data += 3;
    pSce->Loop_ctr[Sub_ctr]--;
  }
  return 2;
}

ulong Wsleep(SCE_TASK *pSce) {
  pSce->Loop_ctr[pSce->Sub_ctr]++;
  pSce->Data++;
  return 1;
}

ulong Wsleeping(SCE_TASK *pSce) {
  if (!(STATUS_FLG & STAT_XA_PLAY) && !(MESS_FLG & MESSF_ACTIVE)) {
    pSce->Data++;
    pSce->Loop_ctr[pSce->Sub_ctr]--;
  }
  return 2;
}

ulong For(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  if (Get_le16(pData + 4)) {
    Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
    D0 = (short)Get_le16(pData + 2);
    pSce->Lcnt[Sub_ctr][Loop_ctr] = Get_le16(pData + 4);
    pData += 6;
    pSce->Data = pData;
    pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
    pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
    pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  } else {
    D0 = (short)Get_le16(pData + 2);
    pSce->Data = pData + D0 + 6;
  }
  return 1;
}

ulong For2(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  if (SCE_VAR(pData[5])) {
    Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
    D0 = (short)Get_le16(pData + 2);
    pSce->Lcnt[Sub_ctr][Loop_ctr] = SCE_VAR(pData[5]);
    pData += 5;
    pSce->Data = pData;
    pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
    pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
    pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  } else {
    D0 = (short)Get_le16(pData + 2);
    pSce->Data = pData + D0 + 6;
  }
  return 1;
}

ulong Next(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  D0 = pSce->Loop_ctr[Sub_ctr];
  if (--pSce->Lcnt[Sub_ctr][D0]) {
    pSce->Data = pSce->Lstack[Sub_ctr][D0];
  } else {
    pSce->Data += 2;
    pSce->Loop_ctr[Sub_ctr]--;
  }
  return 1;
}

ulong While(SCE_TASK *pSce) {
  ulong D0;
  ulong Loop_ctr;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  D0 = (short)Get_le16(pData + 2);
  pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
  pData += 4;
  pSce->Data = pData;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  if (While_main(pSce, pData, pData[-3])) {
    return 1;
  }
  pSce->Data = pSce->Lbreak[Sub_ctr][Loop_ctr];
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong Ewhile(SCE_TASK *pSce) {
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  pSce->Data = pSce->Lstack[Sub_ctr][pSce->Loop_ctr[Sub_ctr]];
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong Do(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  D0 = (short)Get_le16(pData + 2);
  pData += 4;
  pSce->Data = pData;
  pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  return 1;
}

ulong Edwhile(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *p;

  Sub_ctr = pSce->Sub_ctr;
  p = pSce->Data + 2;
  pSce->Data = p;
  if (While_main(pSce, p, p[-1])) {
    pSce->Data = pSce->Lstack[Sub_ctr][pSce->Loop_ctr[Sub_ctr]];
    return 1;
  }
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong While_main(SCE_TASK *pSce, uchar *pData, uchar Ofs) {
  ulong D0;
  ulong D1;
  ulong D2;
  uchar *pCk_end;

  pCk_end = pData + Ofs;
  D0 = Sce_jmp_tbl[*pData](pSce);
  D1 = 0;
  pData = pSce->Data;
  pData = (uchar *)(((ulong)pData + 1) & ~1);
  while (pData != pCk_end) {
    D1 = Get_le16(pData);
    pData += 2;
    pSce->Data = pData;
    D2 = Sce_jmp_tbl[*pData](pSce);
    pData = pSce->Data;
    pData = (uchar *)(((ulong)pData + 1) & ~1);
    if (D1) {
      D0 |= D2;
    } else {
      D0 &= D2;
    }
  }
  return D0;
}

ulong Switch(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ulong D2;
  ulong Work_no;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Work_no = pData[1];
  D0 = Get_le16(pData + 2);
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  pData += 4;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  D2 = SCE_VAR(Work_no);
  for (;;) {
    if (*pData == SCE_DEFAULT) {
      pData += 2;
      break;
    }
    if (*pData == SCE_ESWITCH) {
      pSce->Loop_ctr[Sub_ctr]--;
      pData += 2;
      break;
    }
    D0 = Get_le16(pData + 2);
    D1 = Get_le16(pData + 4);
    pData += 6;
    if (D2 == D1) {
      break;
    }
    pData += D0;
  }
  pSce->Data = pData;
  return 1;
}

ulong Case(SCE_TASK *pSce) {
  pSce->Data += 6;
  return 1;
}

ulong Default(SCE_TASK *pSce) {
  pSce->Data += 2;
  return 1;
}

ulong Eswitch(SCE_TASK *pSce) {
  pSce->Loop_ctr[pSce->Sub_ctr]--;
  pSce->Data += 2;
  return 1;
}

ulong Goto(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  D0 = pData[1];
  D1 = pData[2];
  D2 = (short)Get_le16(pData + 4);
  pSce->Ifel_ctr[Sub_ctr] = D0;
  pSce->pS_SP = &pSce->Stack[Sub_ctr][D0 + 1];
  pSce->Loop_ctr[Sub_ctr] = D1;
  pSce->Data = pData + D2;
  return 1;
}

ulong Gosub(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  D0 = pData[1];
  pData += 2;
  pSce->Ret_addr[Sub_ctr] = pData;
  Sub_ctr++;
  pSce->Ifel_ctr[Sub_ctr] = -1;
  pSce->Loop_ctr[Sub_ctr] = -1;
  pSce->pS_SP = pSce->Stack[Sub_ctr];
  pData = Sce.pCScd;
  pSce->Data = pData + Get_le16(&((ushort *)pData)[D0]);
  pSce->Sub_ctr = Sub_ctr;
  return 1;
}

ulong Return(SCE_TASK *pSce) {
  ulong Sub_ctr;

  pSce->Sub_ctr--;
  Sub_ctr = pSce->Sub_ctr;
  pSce->Data = pSce->Ret_addr[Sub_ctr];
  pSce->pS_SP = &pSce->Stack[Sub_ctr][pSce->Ifel_ctr[Sub_ctr] + 1];
  return 1;
}

ulong Break(SCE_TASK *pSce) {
  ulong Sub_ctr;
  ulong Loop_ctr;

  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = pSce->Loop_ctr[Sub_ctr];
  pSce->Data = pSce->Lbreak[Sub_ctr][Loop_ctr];
  pSce->Ifel_ctr[Sub_ctr] = pSce->Loop_if_class[Sub_ctr][Loop_ctr];
  pSce->Loop_ctr[Sub_ctr] = Loop_ctr - 1;
  return 1;
}

ulong Break_point(SCE_TASK *pSce) {
  DPRINTF("sce : %x\n");
  pSce->Data++;
  return 1;
}

ulong Work_copy(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  uchar *pData;

  pData = pSce->Data;
  D0 = pData[1];
  D1 = pData[2];
  D2 = pData[3];
  pData += 4;
  pSce->Data = pData;
  if (D2) {
    *(short *)(pData + D1) = Swap16(SCE_VAR(D0));
  } else {
    pData[D1] = SCE_VAR(D0);
  }
  return 1;
}

ulong Save(SCE_TASK *pSce) {
  short *pVar;
  long D0;

  pVar = &SCE_VAR(pSce->Data[1]);
  D0 = (short)Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  *pVar = D0;
  return 1;
}

ulong Copy(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  pSce->Data += 3;
  SCE_VAR(D0) = SCE_VAR(D1);
  return 1;
}

ulong Calc(SCE_TASK *pSce) {
  ulong D0;
  long D2;
  short *pVar;

  D0 = Get_le16(pSce->Data + 2);
  pVar = &SCE_VAR(D0 >> 8);
  D2 = (short)Get_le16(pSce->Data + 4);
  pSce->Data += 6;
  Calc_branch(D0 & 0xff, pVar, D2);
  return 1;
}

ulong Calc2(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  short *pVar;

  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  D2 = SCE_VAR(pSce->Data[3]);
  pVar = &SCE_VAR(D1);
  pSce->Data += 4;
  Calc_branch(D0, pVar, D2);
  return 1;
}

inline void Calc_branch(ulong Exp, short *Ans, ulong Num) {
  switch (Exp) {
  case SCE_CALC_ADD:
    *Ans += Num;
    return;
  case SCE_CALC_SUB:
    *Ans -= Num;
    return;
  case SCE_CALC_MUL:
    *Ans *= Num;
    return;
  case SCE_CALC_DIV:
    *Ans /= Num;
    return;
  case SCE_CALC_MOD:
    *(ushort *)Ans %= Num;
    return;
  case SCE_CALC_OR:
    *Ans |= Num;
    return;
  case SCE_CALC_AND:
    *Ans &= Num;
    return;
  case SCE_CALC_XOR:
    *Ans ^= Num;
    return;
  case SCE_CALC_NOT:
    *Ans = ~*Ans;
    return;
  case SCE_CALC_SHL:
    *(ushort *)Ans <<= Num;
    return;
  case SCE_CALC_SHR:
    *(ushort *)Ans >>= Num;
    return;
  case SCE_CALC_SAR:
    *Ans >>= Num;
    return;
  }
}

ulong Member_set(SCE_TASK *pSce) {
  Member_set_branch(pSce->pWork, pSce->Data[1], (short)Get_le16(pSce->Data + 2));
  pSce->Data += 4;
  return 1;
}

ulong Member_set2(SCE_TASK *pSce) {
  Member_set_branch(pSce->pWork, pSce->Data[1], SCE_VAR(pSce->Data[2]));
  pSce->Data += 3;
  return 1;
}

ulong Member_copy(SCE_TASK *pSce) {
  char *pData;
  long D0;
  long D1;

  pData = (char *)pSce->Data;
  D0 = pData[1];
  D1 = pData[2];
  pSce->Data = (uchar *)(pData + 3);
  SCE_VAR(D0) = Load_member_branch(pSce->pWork, D1);
  return 1;
}

ulong Member_cmp(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  uchar *pData;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = (short)Get_le16(pData + 4);
  pSce->Data = pData + 6;
  D2 = Load_member_branch(pSce->pWork, D0 & 0xff);
  switch (D0 >> 8) {
  case SCE_CMP_EQ:
    return D2 == D1;
  case SCE_CMP_GT:
    return D1 < D2;
  case SCE_CMP_GE:
    return !(D2 < D1);
  case SCE_CMP_LT:
    return D2 < D1;
  case SCE_CMP_LE:
    return !(D1 < D2);
  case SCE_CMP_NE:
    return D2 != D1;
  case SCE_CMP_AND:
    return (D2 & D1) != 0;
  }
  return 0;
}

ulong Member_calc(SCE_TASK *pSce) {
  long D0;
  long D1;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  Calc_branch(D0 & 0xff, Load_member_addr_branch(pSce->pWork, D0 >> 6), D1);
  pSce->Data += 6;
  return 1;
}

ulong Member_calc2(SCE_TASK *pSce) {
  long D0;
  long D1;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  Calc_branch(pSce->Data[1], Load_member_addr_branch(pSce->pWork, pSce->Data[2]), SCE_VAR(pSce->Data[3]));
  pSce->Data += 4;
  return 1;
}

void Member_set_branch(ENEMY_WORK *pW, ulong Id, long Data) {
  switch (Id) {
  case 0:
    pW->Be_flg = (pW->Be_flg & 0xffff0000) | (ushort)Data;
    break;
  case 1:
    pW->Be_flg = (pW->Be_flg & 0xffff) | (Data << 16);
    break;
  case 2:
    pW->Routine_0 = Data;
    break;
  case 3:
    pW->Routine_1 = Data;
    break;
  case 4:
    pW->Routine_2 = Data;
    break;
  case 5:
    pW->Routine_3 = Data;
    break;
  case 6:
    pW->Id = Data;
    break;
  case 7:
    pW->Type = Data;
    break;
  case 8:
    *(ulong *)((uchar *)pW + 0x10) = Data;
    break;
  case 9:
    pW->Pos_x = Data;
    break;
  case 10:
    pW->Pos_y = Data;
    break;
  case 11:
    pW->Pos_z = Data;
    break;
  case 12:
    pW->Cdir_x = Data;
    break;
  case 13:
    pW->Cdir_y = Data;
    break;
  case 14:
    pW->Cdir_z = Data;
    break;
  case 15:
    pW->nFloor = Data;
    break;
  case 16:
    pW->Status_flg = Data;
    break;
  case 17:
    pW->Ground = Data;
    break;
  case 18:
    pW->Dest_x = Data;
    break;
  case 19:
    pW->Dest_z = Data;
    break;
  case 20:
    *(ushort *)((uchar *)pW + 0x144) = Data;
    break;
  case 21:
    pW->Sce_free0 = Data;
    break;
  case 22:
    pW->Sce_free1 = Data;
    break;
  case 23:
    pW->Sce_free2 = Data;
    break;
  case 24:
    pW->Sce_free3 = Data;
    break;
  case 25:
    *(uchar *)&pW->Spd_x = Data;
    break;
  case 26:
    pW->Spd_x = Data;
    break;
  case 27:
    pW->Spd_y = Data;
    break;
  case 28:
    pW->Spd_z = Data;
    break;
  case 29:
    *(ulong *)((uchar *)pW + 0x1CC) = (*(ulong *)((uchar *)pW + 0x1CC) & 0xffff0000) | (ushort)Data;
    break;
  case 30:
    *(ulong *)((uchar *)pW + 0x1CC) = (*(ulong *)((uchar *)pW + 0x1CC) & 0xffff) | (Data << 16);
    break;
  case 31:
    pW->Damage_cnt = Data;
    break;
  case 32:
    Sce.Camera.View_p[0] = Data;
    break;
  case 33:
    Sce.Camera.View_p[1] = Data;
    break;
  case 34:
    Sce.Camera.View_p[2] = Data;
    break;
  case 35:
    Sce.Camera.View_r[0] = Data;
    break;
  case 36:
    Sce.Camera.View_r[1] = Data;
    break;
  case 37:
    Sce.Camera.View_r[2] = Data;
    break;
  case 38:
    pW->Life = Data;
    break;
  case 39:
    *(uchar *)((uchar *)pW + 0xC) = Data;
    break;
  case 40:
    pW->Parts0_pos_y = Data;
    break;
  case 41:
    pW->Damage_no = Data;
    break;
  case 42:
    *(uchar *)((uchar *)pW + 0xD) = Data;
    break;
  }
}

long Load_member_branch(ENEMY_WORK *pW, ulong Member) {
  switch (Member) {
  case 0:
    return pW->Be_flg & 0xffff;
  case 1:
    return pW->Be_flg >> 16;
  case 2:
    return pW->Routine_0;
  case 3:
    return pW->Routine_1;
  case 4:
    return pW->Routine_2;
  case 5:
    return pW->Routine_3;
  case 6:
    return pW->Id;
  case 7:
    return pW->Type;
  case 8:
    return *(ulong *)((uchar *)pW + 0x10);
  case 9:
    return pW->Pos_x;
  case 10:
    return pW->Pos_y;
  case 11:
    return pW->Pos_z;
  case 12:
    return pW->Cdir_x;
  case 13:
    return pW->Cdir_y;
  case 14:
    return pW->Cdir_z;
  case 15:
    return pW->nFloor;
  case 16:
    return pW->Status_flg;
  case 17:
    return pW->Ground;
  case 18:
    return pW->Dest_x;
  case 19:
    return pW->Dest_z;
  case 20:
    return *(ushort *)((uchar *)pW + 0x144);
  case 21:
    return pW->Sce_free0;
  case 22:
    return pW->Sce_free1;
  case 23:
    return pW->Sce_free2;
  case 24:
    return pW->Sce_free3;
  case 25:
    return *(uchar *)&pW->Spd_x;
  case 26:
    return pW->Spd_x;
  case 27:
    return pW->Spd_y;
  case 28:
    return pW->Spd_z;
  case 29:
    return *(ulong *)((uchar *)pW + 0x1CC) & 0xffff;
  case 30:
    return *(ulong *)((uchar *)pW + 0x1CC) >> 16;
  case 31:
    return pW->Damage_cnt;
  case 32:
    return Sce.Camera.View_p[0];
  case 33:
    return Sce.Camera.View_p[1];
  case 34:
    return Sce.Camera.View_p[2];
  case 35:
    return Sce.Camera.View_r[0];
  case 36:
    return Sce.Camera.View_r[1];
  case 37:
    return Sce.Camera.View_r[2];
  case 38:
    return pW->Life;
  case 39:
    return *(uchar *)((uchar *)pW + 0xC);
  case 40:
    return pW->Parts0_pos_y;
  case 41:
    return pW->Damage_no;
  case 42:
    return *(uchar *)((uchar *)pW + 0xD);
  }
  return 0;
}

short *Load_member_addr_branch(ENEMY_WORK *pW, ulong Member) {
  switch (Member) {
  case 0:
    DPRINTF("----------------load addr BE_FLG\n");
    return (short *)&pW->Be_flg + 1;
  case 1:
    DPRINTF("----------------load addr BE_FLG2\n");
    return (short *)&pW->Be_flg;
  case 2:
    return (short *)&pW->Routine_0;
  case 3:
    return (short *)&pW->Routine_1;
  case 4:
    return (short *)&pW->Routine_2;
  case 5:
    return (short *)&pW->Routine_3;
  case 6:
    return (short *)&pW->Id;
  case 7:
    return (short *)&pW->Type;
  case 8:
    return (short *)((uchar *)pW + 0x10);
  case 9:
    return (short *)&pW->Pos_x;
  case 10:
    return (short *)&pW->Pos_y;
  case 11:
    return (short *)&pW->Pos_z;
  case 12:
    return (short *)&pW->Cdir_x;
  case 13:
    return (short *)&pW->Cdir_y;
  case 14:
    return (short *)&pW->Cdir_z;
  case 15:
    return (short *)&pW->nFloor;
  case 16:
    return (short *)&pW->Status_flg;
  case 17:
    return (short *)&pW->Ground;
  case 18:
    return (short *)&pW->Dest_x;
  case 19:
    return (short *)&pW->Dest_z;
  case 20:
    return (short *)((uchar *)pW + 0x144);
  case 21:
    return (short *)&pW->Sce_free0;
  case 22:
    return (short *)&pW->Sce_free1;
  case 23:
    return (short *)&pW->Sce_free2;
  case 24:
    return (short *)&pW->Sce_free3;
  case 25:
    return (short *)&pW->Spd_x;
  case 26:
    return (short *)&pW->Spd_x;
  case 27:
    return (short *)&pW->Spd_y;
  case 28:
    return (short *)&pW->Spd_z;
  case 29:
    DPRINTF("----------------load addr FREE0_0\n");
    return (short *)((uchar *)pW + 0x1CE);
  case 30:
    DPRINTF("----------------load addr FREE0_1\n");
    return (short *)((uchar *)pW + 0x1CC);
  case 31:
    return (short *)&pW->Damage_cnt;
  case 32:
    return (short *)&Sce.Camera.View_p[0];
  case 33:
    return (short *)&Sce.Camera.View_p[1];
  case 34:
    return (short *)&Sce.Camera.View_p[2];
  case 35:
    return (short *)&Sce.Camera.View_r[0];
  case 36:
    return (short *)&Sce.Camera.View_r[1];
  case 37:
    return (short *)&Sce.Camera.View_r[2];
  case 38:
    return (short *)&pW->Life;
  case 39:
    return (short *)((uchar *)pW + 0xC);
  case 40:
    return (short *)&pW->Parts0_pos_y;
  case 41:
    return (short *)&pW->Damage_no;
  case 42:
    return (short *)((uchar *)pW + 0xD);
  }
  return 0;
}

ulong Sce_fade_set(SCE_TASK *pSce) {
  uchar *pData;
  ulong Col0;
  ulong Col1;

  pData = pSce->Data;
  Col0 = pData[6];
  Col0 |= pData[5] << 8;
  Col0 |= pData[4] << 16;
  Col1 = pData[9];
  Col1 |= pData[8] << 8;
  Col1 |= pData[7] << 16;
  DPRINTF("%d %d %d\n", G.Stage_no, G.Room_no, CUT_NO);
  DPRINTF("Sce_fade_set %x S_Col : %x E_Col : %x delay %d \n", pData[1], Col0, Col1, pData[10]);
  Fade_set(pData[1], 7, pData[2], pData[3], Col0, Col1, pData[10]);
  pSce->Data = pData + 11;
  return 1;
}

ulong Work_set(SCE_TASK *pSce) {
  long D0;
  long D1;
  long *pClr;

  pClr = (long *)pSce->Spd_x;
  pClr[0] = 0;
  pClr[1] = 0;
  pClr[2] = 0;
  pClr[3] = 0;
  pClr[4] = 0;
  pClr[5] = 0;
  D0 = pSce->Data[1];
  D1 = ((char *)pSce->Data)[2];
  pSce->Data += 3;
  DPRINTF("Mess flag %d\n");
  switch (D0) {
  case 1:
    pSce->pWork = G.pEnemy[0];
    break;
  case 2:
    pSce->pWork = G.pEnemy[1];
    break;
  case 3:
    pSce->pWork = G.pEnemy[D1 + 2];
    break;
  case 4:
    pSce->pWork = &G.Ob_model[D1];
    break;
  case 5:
    pSce->pWork = ((void **)pDwork)[D1];
    break;
  }
  return 1;
}

ulong Speed_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  SPD(pSce)[D0] = D1;
  return 1;
}

ulong Add_speed(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  ENEMY_WORK *A0;

  A0 = pSce->pWork;
  S0 = SPD(pSce)[SPD_X];
  S1 = SPD(pSce)[SPD_Y];
  S2 = SPD(pSce)[SPD_Z];
  A0->Pos_x += S0;
  A0->Pos_y += S1;
  A0->Pos_z += S2;
  S0 = SPD(pSce)[DSPD_X];
  S1 = SPD(pSce)[DSPD_Y];
  S2 = SPD(pSce)[DSPD_Z];
  A0->Cdir_x += S0;
  A0->Cdir_y += S1;
  A0->Cdir_z += S2;
  pSce->Data++;
  return 1;
}

ulong Add_aspeed(SCE_TASK *pSce) {
  SPD(pSce)[SPD_X] += SPD(pSce)[ASPD_X];
  SPD(pSce)[SPD_Y] += SPD(pSce)[ASPD_Y];
  SPD(pSce)[SPD_Z] += SPD(pSce)[ASPD_Z];
  SPD(pSce)[DSPD_X] += SPD(pSce)[ADSPD_X];
  SPD(pSce)[DSPD_Y] += SPD(pSce)[ADSPD_Y];
  SPD(pSce)[DSPD_Z] += SPD(pSce)[ADSPD_Z];
  pSce->Data++;
  return 1;
}

ulong Add_cam_speed(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  ROOM_CUT *pCam;

  pCam = &Sce.Camera;
  S0 = SPD(pSce)[SPD_X];
  S1 = SPD(pSce)[SPD_Y];
  S2 = SPD(pSce)[SPD_Z];
  pCam->View_p[0] += S0;
  pCam->View_p[1] += S1;
  pCam->View_p[2] += S2;
  S0 = SPD(pSce)[DSPD_X];
  S1 = SPD(pSce)[DSPD_Y];
  S2 = SPD(pSce)[DSPD_Z];
  pCam->View_r[0] += S0;
  pCam->View_r[1] += S1;
  pCam->View_r[2] += S2;
  Set_view(pCam->View_p, pCam->View_r);
  Camera_pos_set(0, pCam->View_p, pCam->View_r);
  pSce->Data++;
  return 1;
}

ulong Ck(SCE_TASK *pSce) {
  ulong D0;
  volatile long D1;
  ulong *pFlg;
  ulong Ret;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  pFlg = (ulong *)Flg_addr[D0] + ((D1 & 0xff) >> 5);
  if (pFlg == Flg_addr[43]) {
    Ret = ((Get_le32(pFlg) & (0x80000000U >> (D1 & 31))) != 0) ^ ((D1 >> 8) == 0);
  } else {
    Ret = ((*pFlg & (0x80000000U >> (D1 & 31))) != 0) ^ ((D1 >> 8) == 0);
  }
  return Ret;
}

ulong Set(SCE_TASK *pSce) {
  long D0;
  volatile long D1;
  long D2;
  long D3;
  ulong *pFlg;
  ulong Bit;

  Bit = 0x80000000;
  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  D2 = pSce->Data[3];
  pSce->Data += 4;
  pFlg = (ulong *)Flg_addr[D0] + (D1 >> 5);
  if (pFlg == Flg_addr[43]) {
    D3 = D1 & 0x1f;
    switch (D2) {
    case 0:
      *pFlg &= Swap32(~(Bit >> D3));
      return 1;
    case 1:
      *pFlg |= Swap32(Bit >> D3);
      return 1;
    case 7:
      *pFlg ^= Swap32(Bit >> D3);
      return 1;
    }
  } else {
    D3 = D1 & 0x1f;
    switch (D2) {
    case 0:
      *pFlg &= ~(Bit >> D3);
      return 1;
    case 1:
      *pFlg |= Bit >> D3;
      return 1;
    case 7:
      *pFlg ^= Bit >> D3;
      return 1;
    }
  }
  return 1;
}

ulong Cmp(SCE_TASK *pSce) {
  ulong D0;
  long D1;
  long D2;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  pSce->Data += 6;
  D2 = SCE_VAR(D0 & 0xff);
  switch (D0 >> 8) {
  case SCE_CMP_EQ:
    return D2 == D1;
  case SCE_CMP_GT:
    return D1 < D2;
  case SCE_CMP_GE:
    return !(D2 < D1);
  case SCE_CMP_LT:
    return D2 < D1;
  case SCE_CMP_LE:
    return !(D1 < D2);
  case SCE_CMP_NE:
    return D2 != D1;
  case SCE_CMP_AND:
    return (D2 & D1) != 0;
  }
  return 0;
}

ulong Sce_rnd(SCE_TASK *pSce) {
  pSce->Data++;
  Sce_rnd_set();
  return 1;
}

ulong Cut_chg(SCE_TASK *pSce) {
  ulong D0;

  STATUS_FLG |= STAT_CUT_LOCK;
  D0 = pSce->Data[1];
  Cut_chg_main(D0 & 0x7F);
  STATUS_FLG |= STAT_CUT_CHANGED;
  if (D0 & 0x80) {
    BG_CHG_FLG = 0;
    St.Cut_chg_flg = 1;
  }
  pSce->Data += 2;
  return 1;
}

ulong Cut_old(SCE_TASK *pSce) {
  Cut_chg_main(Sce.Cut_old);
  STATUS_FLG |= STAT_CUT_CHANGED;
  STATUS_FLG &= ~STAT_CUT_LOCK;
  pSce->Data++;
  return 1;
}

void Cut_chg_main(ulong Cut_no) {
  Sce.Cut_old = CUT_NO;
  CUT_NO = Cut_no;
  BG_CHG_FLG = 1;
  Cut_change(Cut_no);
}

ulong Cut_auto(SCE_TASK *pSce) {
  DPRINTF("CUT_AUTO %d\n", pSce->Data[1]);
  if (pSce->Data[1] == 1) {
    STATUS_FLG &= ~STAT_CUT_LOCK;
  } else {
    STATUS_FLG |= STAT_CUT_LOCK;
  }
  pSce->Data += 2;
  return 1;
}

ulong Cut_replace(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  VCUT *pCcut;

  pCcut = G.pRoom->pVcut;
  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  while (pCcut->Fcut != 0xff) {
    if (pCcut->Fcut == D0) {
      pCcut->Fcut = D1;
    } else if (pCcut->Fcut == D1) {
      pCcut->Fcut = D0;
    }
    if (pCcut->Tcut == D0) {
      pCcut->Tcut = D1;
    } else if (pCcut->Tcut == D1) {
      pCcut->Tcut = D0;
    }
    pCcut++;
  }
  if (((VCUT *)G.pCcut)->Fcut == D0) {
    Cut_change(D1);
  }
  pSce->Data += 3;
  return 1;
}

ulong Cut_be_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  VCUT *pCcut;

  pCcut = G.pRoom->pVcut;
  D0 = pSce->Data[1];
  while (pCcut->Fcut != D0) {
    pCcut++;
  }
  D0 = pSce->Data[2];
  D1 = pSce->Data[3];
  pCcut += D0;
  pCcut->Be_flg = D1;
  pSce->Data += 4;
  return 1;
}

ulong Pos_set(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  uchar *pData;
  ENEMY_WORK *pW;

  pData = pSce->Data;
  pW = pSce->pWork;
  S0 = (short)Get_le16(pData + 2);
  S1 = (short)Get_le16(pData + 4);
  S2 = (short)Get_le16(pData + 6);
  pW->Pos_x = pW->Old_x = S0;
  pW->Pos_y = pW->Old_y = S1;
  pW->Pos_z = pW->Old_z = S2;
  Oba_pos_reset((OM_ATD *)&pW->At_no);
  pSce->Data = pData + 8;
  return 1;
}

ulong Dir_set(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  uchar *pData;
  ENEMY_WORK *pW;

  pData = pSce->Data;
  pW = pSce->pWork;
  S0 = (short)Get_le16(pData + 2);
  S1 = (short)Get_le16(pData + 4);
  S2 = (short)Get_le16(pData + 6);
  pW->Cdir_x = S0;
  pW->Cdir_y = S1;
  pW->Cdir_z = S2;
  pSce->Data = pData + 8;
  return 1;
}

ulong Sce_rumble_pulse(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_pulse(Get_le16(pData + 2), Get_le16(pData + 4));
  pSce->Data += 6;
  return 1;
}

ulong Sce_rumble_set(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_set(Get_le16(pData + 2), pData[1], Get_le16(pData + 4));
  pSce->Data += 6;
  return 1;
}

ulong Sce_rumble_ramp(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_ramp(Get_le16(pData + 4), pData[2], pData[3], Get_le16(pData + 6));
  pSce->Data += 8;
  return 1;
}

ulong Rbj_set(SCE_TASK *pSce) {
  Sce.Se_vol = pSce->Data[1];
  pSce->Data += 2;
  return 1;
}

ulong Message_on(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ulong D2;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  D2 = Get_le16(pSce->Data + 4);
  Mess_set(0, D1 | MESA_SRC_ROOM, (uchar *)D0, D2 << 16);
  G.Stop_flg |= D2 << 16;
  pSce->Data += 6;
  return 1;
}

ulong Message_off(SCE_TASK *pSce) {
  STATUS_FLG &= ~STAT_LIVE_SELECT;
  MESS_FLG = 0;
  pSce->Data++;
  return 1;
}

ulong Rain_set(SCE_TASK *pSce) {
  ulong Id;

  Id = pSce->Data[1];
  Rain_init(Id);
  pSce->Data += 2;
  return 1;
}

ulong Sce_shake_on(SCE_TASK *pSce) {
  long X;
  long Y;

  X = pSce->Data[1];
  X = (char)X;
  Y = pSce->Data[2];
  Y = (char)Y;
  Disp_work.Ofs_x = X + 7;
  Disp_work.Ofs_y = Y - 2;
  D_put_cam_ofs_all(Disp_work.Ofs_x - 2, Disp_work.Ofs_y - 2,
                    Disp_work.Ofs_x, Disp_work.Ofs_y);
  Sys_work.Shake_flg = 1;
  pSce->Data += 3;
  return 1;
}

ulong Sce_line_start(SCE_TASK *pSce) {
  *(short *)((uchar *)&Trans_work + 0x2D18) = 0;
  *(short *)((uchar *)&Trans_work + 0x2D1A) = 0;
  *(short *)((uchar *)&Trans_work + 0x2D1C) = 320;
  *(short *)((uchar *)&Trans_work + 0x2D1E) = 240;
  Trans_ot_start(pSce->Data[1], Get_le16(pSce->Data + 2));
  D_put_flg_on(0x540);
  pSce->Data += 4;
  return 1;
}

ulong Sce_line_main(SCE_TASK *pSce) {
  void D_put_spr_pos_set();
  ulong Y;
  long Ofs;
  long D1;
  long D2;
  float Uv[8];
  float U;
  float V;
  float W;
  float H;
  float Fy;

  Ofs = Main.pDb->Ofs_y;
  Y = pSce->Data[1];
  D1 = (short)Get_le16(pSce->Data + 2);
  D2 = (short)Get_le16(pSce->Data + 4);
  DPRINTF("-----------------Line_trans %d:%d,%d,Ofs %d\n", Y, D1, D2, Ofs);
  if (D_put_flg_ck(0x80) && !(Sys_work.Draw_flg & 0x1000) && D_put_flg_ck(0x800) &&
      Sys_work.Line_cnt > 1) {
    Fy = Y * 2;
    V = Fy / 480.0f;
    W = 0.765625f;
    U = 0.125f;
    H = 0.0125f;
    Uv[0] = U;
    Uv[1] = V;
    Uv[2] = U + W;
    Uv[3] = V;
    Uv[4] = U + W;
    Uv[5] = V + H;
    Uv[6] = 0.025f + U;
    Uv[7] = V + H;
    D_put_spr_start(2, 0, 0);
    D_put_spr_flg_on(0x3000);
    D_put_spr_pos_set(80, (short)(Y * 2));
    D_put_spr_size_set(490, 6);
    D_put_spr_uv_set((struct D_UV *)Uv);
    D_put_spr_mode_set(0x10);
    D_put_spr_end();
    Uv[0] = 0.025f + U;
    Uv[1] = V;
    Uv[2] = U + W;
    Uv[3] = V;
    Uv[4] = U + W;
    Uv[5] = V + H;
    Uv[6] = U;
    Uv[7] = V + H;
    D_put_spr_start(2, 0, 0);
    D_put_spr_flg_on(0x3000);
    D_put_spr_pos_set(80, (long)(6.0f + Y * 2));
    D_put_spr_size_set(490, 6);
    D_put_spr_uv_set((struct D_UV *)Uv);
    D_put_spr_mode_set(0x10);
    D_put_spr_end();
  }
  pSce->Data += 6;
  return 1;
}

ulong Sce_line_end(SCE_TASK *pSce) {
  Trans_ot_end();
  Sys_work.Line_cnt++;
  pSce->Data++;
  return 1;
}

ulong Se_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D1;
  ulong D2;
  ENEMY_WORK *pW;
  long Pos_x;
  long Pos_y;
  long Pos_z;
  VECTOR Vec;

  DPRINTF("Se_on %d %d %d\n", G.Stage_no, G.Room_no, CUT_NO);
  pData = pSce->Data;
  D0 = pData[1];
  D1 = (short)Get_le16(pData + 2);
  D2 = (short)Get_le16(pData + 4);
  DPRINTF("D0 : %x D1 : %x D2 : %x\n", D0, D1, D2);
  switch (D2 & 0xFF) {
  case 0:
    Pos_x = 0;
    Pos_y = 0;
    Pos_z = 0;
    goto set;
  case 1:
    pW = G.pEnemy[0];
    break;
  case 2:
    pW = G.pEnemy[1];
    break;
  case 3:
    pW = G.pEnemy[(D2 >> 8) + 2];
    break;
  case 4:
    pW = (ENEMY_WORK *)(&G.Ob_model[(D2 >> 8)]);
    break;
  }
  Pos_x = pW->Pos_x;
  Pos_y = pW->Pos_y;
  Pos_z = pW->Pos_z;
set:
  Vec.vx = Pos_x + (short)Get_le16(pData + 6);
  Vec.vy = Pos_y + (short)Get_le16(pData + 8);
  Vec.vz = Pos_z + (short)Get_le16(pData + 10);
  if (G.Stage_no == 2 && G.Room_no == 9 && CUT_NO == 0 && D0 == 2 && D1 == 7 && D2 == 0) {
    D1 = 6;
  }
  if (G.Stage_no == 2 && G.Room_no == 9 && CUT_NO == 0 && D0 == 2 && D1 == 6 && D2 == 0) {
    D1 = 7;
  }
  if (G.Stage_no == 4 && G.Room_no == 8 && CUT_NO == 10 && D0 == 2 && D1 == 0x105 && D2 == 3) {
    DPRINTF("nicholai death\n");
    play_sbb(1);
    pSce->Data = pData + 12;
    return 1;
  }
  if (G.Stage_no == 1 && G.Room_no == 0x15 && CUT_NO == 11 && D0 == 2 && D1 == 10 && D2 == 0) {
    DPRINTF("215:carlos remove!!!\n");
    D1 = 12;
  }
  Snd_se_stad((D1 & 0xFF) | (((D1 >> 8) & 0xFF) << 16 | D0 << 8), (SND_POS *)&Vec, 0, 0);
  if (Murphy_bgm_flg == 0 && G.Stage_no == 0 && G.Room_no == 0x1B && CUT_NO == 0x11) {
    Murphy_bgm_flg = 1;
    DPRINTF("carlos murphy event... play sub1 bgm program no 1\n");
    Misc_BgmSetPosition(2, 1, 0);
    Misc_BgmSetVol(2, 1, -1);
    Misc_BgmPlay(2, 1);
    Snd.Bgm[2].Play = 1;
    Snd.Bgm[2].Bank = 6;
    Snd.Bgm[2].No = 2;
  }
  pSce->Data = pData + 12;
  return 1;
}

ulong Sce_bgm_control(SCE_TASK *pSce) {
  uchar *pData;
  SND_WORK *pW;
  ulong Ch;
  ulong Mode;
  ulong No;
  ulong Vol;
  ulong Pan;
  long Cut;
  long V;
  char Ofs;
  uchar Ch_vol;
  uchar Ch_pan;
  long Room;
  SND_CH *pCh;
  char i;

  pW = &Snd;
  pData = pSce->Data;
  Ch = pData[1];
  Mode = pData[2];
  No = pData[3];
  Vol = pData[4];
  Pan = pData[5];
  DPRINTF("BGM_CTRL %d %d %d %d %d DOOR_DEMO %x\n", Ch, Mode, No, Vol, Pan, G.System_flg & SYS_DOOR_DEMO);
  DPRINTF("%d %d CUT NO : %d OLD CUT NO : %d\n", G.Stage_no, G.Room_no, G.Cut_no, G.Room_no_old);
  if (G.Stage_no == 0 && G.Room_no == 0x1B && G.Cut_no == 0 && Ch == 2 && Mode == 1 && No == 0 &&
      Vol == 0xFF && Pan == 0xFF) {
    DPRINTF("carlos murphy event.play bgm sub1 prog 0\n");
    Misc_BgmSetPosition(2, 0, 0);
    Misc_BgmSetVol(2, 0, -1);
    Misc_BgmPlay(2, 0);
    pSce->Data = pData + 6;
    return 1;
  }
  if (G.Stage_no == 1 && G.Room_no == 5 && G.Cut_no == 9 && Ch == 0 && Mode == 0 && No == 1 &&
      Vol == 0 && Pan == 63 && *(short *)((uchar *)&ssw + 0x1A14) != 0) {
    DPRINTF("water event bgm fade out...\n");
    if (*(char *)((uchar *)&ssw + 0x1A08) == 0) {
      *(char *)((uchar *)&ssw + 0x1A08) = 1;
    }
    pSce->Data = pData + 6;
    return 1;
  }
  if (G.Stage_no == 4 && G.Room_no == 2 && G.Cut_no == 6 && Ch == 1 && Mode == 1 && No == 0 &&
      Vol == 0 && Pan == 0) {
    DPRINTF("502 power1!\n");
    set_sbb_vol(0, 80, 80);
    clear_sbb_flag(0);
    R502_power_flg = 1;
  }
  if (R502_power_flg == 1 && G.Stage_no == 4 && G.Room_no == 2 && G.Cut_no == 6 && Ch == 2 &&
      Mode == 0 && No == 1 && Vol == 80 && Pan == 51) {
    if (Flg_ck(G.Scenario_flg, 0xD7) == 0) {
      DPRINTF("502 power2! %d\n", Flg_ck(G.Scenario_flg, 0xD7));
      stop_sbb(0);
      play_sbb(1);
      Snd.Bgm[2].Play = 1;
      pSce->Data = pData + 6;
      R502_power_flg = 0;
      return 1;
    }
    R502_power_flg = 0;
  }
  if (G.Stage_no == 1 && G.Room_no == 0x12 && Ch == 0 && Mode == 0 && No == 2 && Vol == 64 &&
      Pan == 64) {
    DPRINTF("212:under water event\n");
    Misc_BgmSetVol(Ch, 0, 6400);
    Vol = 127;
  }
  if (G.Stage_no == 1 && G.Room_no == 5 && Snd.Snd_seq_data[0].file_id == 0x13 && Ch == 0 &&
      Mode == 0 && No == 2) {
    DPRINTF("bgm volume change ... bgm??? ER415_MIMIZU\n");
    pSce->Data = pData + 6;
    return 1;
  }
  if (Flg_ck(G.Enemy_flg2, 0x52) && G.Stage_no == 3 && G.Room_no == 0 && Ch == 0 && Mode == 0 &&
      No == 1) {
    pSce->Data = pData + 6;
    return 1;
  }
  if (G.Stage_no == 6 && G.Room_no == 0x10 && Ch == 0 && Mode == 0 && No == 1) {
    DPRINTF("battle mode 710 bgm volume change target...?\n");
    Ch = 1;
  }
  if (G.Stage_no == 1 && G.Room_no == 5 && Ch == 0 && Mode == 0 && No == 2 && Vol == 70 &&
      Pan == 64) {
    DPRINTF("205:no volume change. calros event\n");
    pSce->Data = pData + 6;
    return 1;
  }
  if (G.Stage_no == 3 && G.Room_no == 0x12 && G.Cut_no == 7 && Ch == 0 && Mode == 0 && No == 0 &&
      Vol == 90 && Pan == 64) {
    DPRINTF("412:nicolai vs jill event bgm volume skip!\n");
    Vol = 127;
  }
  if (G.Stage_no == 4 && G.Room_no == 0xA && G.Cut_no == 3 && Ch == 0 && Mode == 1 && No == 0 &&
      Vol == 0 && Pan == 0 && *(char *)((uchar *)&ssw + 0x1A07) == 1) {
    DPRINTF("alart bgm start!\n");
    *(char *)((uchar *)&ssw + 0x1A07) = 0;
  }
  switch ((uchar)Mode) {
  case 0:
    if (No == 0) {
      if (Vol < 128) {
        if (pW->Vh[(Ch >= 1) + 5].p == 0) {
          Dbg_err_print("Bgm_ctrl(); NULL reference error :Sce1.c");
          break;
        }
        ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Vol = Vol;
      }
      if (Pan < 128) {
        ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Pan = Pan;
      }
    } else {
      if (Vol < 128) {
        if (pW->Vh[(Ch >= 1) + 5].p == 0) {
          Dbg_err_print("Bgm_ctrl(); NULL reference error :Sce1.c");
          break;
        }
        ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Prog[No - 1].Vol = Vol;
      }
      if (Pan < 128) {
        ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Prog[No - 1].Pan = Pan;
      }
      Ch_vol = ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Vol * ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Prog[No - 1].Vol / 127;
      Ch_pan = ((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Pan + (((SND_VH *)pW->Vh[(Ch >= 1) + 5].p)->Prog[No - 1].Pan - 64);
      pCh = pW->Bgm[Ch].Ch;
      for (i = 0; i < 16; i++) {
        if (pCh->Prog == No - 1) {
          pCh->Vol = Ch_vol;
          pCh->Pan = Ch_pan;
        }
        pCh++;
      }
    }
    Room = G.Room_no + (G.Stage_no + 1) * 100;
    Cut = Misc_CutVolumeChange(Room, No - 1, Ch);
    V = Vol;
    if (V > 0x7F) {
      V = 0x7F;
    }
    V = (V * V * 0x2080F) >> 17;
    Ofs = Misc_BgmSetVol(Ch, Cut, V);
    DPRINTF("Set pan : %d -> %d(%d+%d)\n", Pan, Cut, Ofs);
    SndSetPan(Ch, Cut + Ofs, Pan);
    pW->Bgm[Ch].Stop = 0;
    DPRINTF("zero flag off\n");
    SndClearZeroFlag(Ch, Cut);
    SndUpdateBgmParam(Ch);
    break;
  case 1:
    DPRINTF("sce_bgm_start\n");
    if (G.System_flg & SYS_DOOR_DEMO) {
      pW->Bgm_on_flg = 1 << Ch;
    } else {
      Snd_se_stad((Ch + 5) << 8, 0, 0, 0);
    }
    break;
  case 2:
    DPRINTF("BGM PAUSE\n");
    if (G.System_flg & SYS_DOOR_DEMO) {
      pW->Bgm_stop_flg = 1 << Ch;
    } else {
      pW->Bgm_stop_flg = 0;
    }
    Snd_bgm_stop(Ch);
    break;
  case 4:
    DPRINTF("BGM FADEOUT\n");
    Snd_bgm_pause(Ch);
    break;
  case 3:
    Snd_bgm_restart(Ch);
    break;
  case 5:
    DPRINTF("set fade flag : %x\n", pW->Bgm[Ch].Play, pW->Bgm[Ch].Stop);
    if (pW->Bgm[Ch].Play && !pW->Bgm[Ch].Stop) {
      if (pW->Bgm[Ch].Fade != 2) {
        pW->Bgm[Ch].Fade = 2;
        pW->Bgm[Ch].Vol = 16383;
        DPRINTF("set rate %x %x\n", pW->Bgm[Ch].Vol);
      }
      pW->Bgm[Ch].Step = 16383 / Vol + 1;
      DPRINTF("", pW->Bgm[Ch].Step);
    }
    break;
  }
  pSce->Data = pData + 6;
  return 1;
}

ulong Xa_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D1;

  pData = pSce->Data;
  D0 = pData[1];
  D1 = Get_le16(pData + 2);
  DPRINTF("   #   XA_ON   #   \n");
  STATUS_FLG |= STAT_XA_PLAY;
  Xa_play(D0, D1);
  pSce->Data += 4;
  return 1;
}

ulong Sce_espr_kill2(SCE_TASK *pSce) {
  DPRINTF("Movie_on\n");
  Esp_kill2(pSce->Data[1]);
  pSce->Data += 2;
  return 1;
}

ulong Sce_snd_set(SCE_TASK *pSce) {
  SND_WORK *pStr;
  uchar *pData;
  ulong D0;
  ulong D1;
  ulong D2;

  pStr = &Snd;
  pData = pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  D2 = Get_le16(pData + 4);
  DPRINTF("BGM_TBL_SET\n");
  Snd_bgm_tbl_set(D0 - 1, D1, D2);
  pSce->Data = pData + 6;
  return 1;
}

ulong Sce_snd_ck(SCE_TASK *pSce) {
  uchar *pData;
  SND_WORK *p;
  ulong D0;
  ulong D1;
  ulong D2;

  p = &Snd;
  pData = pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  D2 = Get_le16(pData + 4);
  if (D0 > 5) {
    D0 -= 5;
  }
  pSce->Data = pData + 6;
  DPRINTF("--- Bgm_tbl_ck ---\n");
  DPRINTF("D0(stage) : %d\n", D0);
  DPRINTF("D1(room ) : %d\n", D1);
  DPRINTF("D2(bgm  ) : %x\n", D2);
  DPRINTF("Bgm_tbl[%d] %x == %x\n", nroom[D0 - 1] + D1, &G.Bgm_tbl[nroom[D0 - 1] + D1]);
  if (G.Bgm_tbl[nroom[D0 - 1] + D1] == D2) {
    return 1;
  }
  return 0;
}

ulong Keep_Item_ck(SCE_TASK *pSce) {
  ulong No;

  No = pSce->Data[1];
  pSce->Data += 2;
  if (Search_item_id(No, 0) < 0) {
    return 0;
  }
  return 1;
}

ulong Sce_key_ck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  if (G.Key & D1) {
    return D0;
  }
  return D0 ^ 1;
}

ulong Sce_trg_ck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  if (G.Key_trg & D1) {
    return D0;
  }
  return D0 ^ 1;
}

ulong Sca_id_set(SCE_TASK *pSce) {
  uchar *pData;
  ushort *D1;
  ulong D0;
  ulong D2;

  pData = pSce->Data;
  D0 = pData[1] + 1;
  D2 = Get_le16(pData + 2);
  D1 = &G.pRoom->pSca[D0].Id;
  *D1 = (*D1 & ~0xFFC0) | (D2 & 0xFFC0);
  pSce->Data = pData + 4;
  return 1;
}
