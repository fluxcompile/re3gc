#include "byteorder.h"
#include "pad.h"
#include "types.h"
#include "sce.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "main_work.h"
#include "moji_work.h"
#include "main.h"
#include "hsd_func.h"

/* Rumble: queues of timed motor requests, stepped once a frame by the pad update. */

typedef struct RUMBLE {
  uchar Active;  /* 0x0 */
  uchar Power;   /* 0x1 */
  ushort Delay;  /* 0x2 */
  ushort Time;   /* 0x4 */
  short Step;    /* 0x6 */
  short Level;   /* 0x8 */
} RUMBLE;

/* Rumble script commands: a ushort offset table, then commands ending in 0xFFFF. */
enum {
  RUMBLE_CMD_PULSE = 1,  /* Time, Delay */
  RUMBLE_CMD_SET = 2,    /* Time, Power, Delay */
  RUMBLE_CMD_RAMP = 3,   /* Time, From | To << 8, Delay */
};

uchar Rumble_step(RUMBLE *p);
RUMBLE *Rumble_find_free(RUMBLE *p);
ulong Rumble_count(RUMBLE *p);

/* Motor pulse state: the motor runs in a 4-frame cycle, on for Time frames of it. */
typedef struct RUMBLE_CYCLE {
  ushort Cnt;    /* 0x0 */
  ushort Time;   /* 0x2 */
  ushort Power;  /* 0x4 */
} RUMBLE_CYCLE;

PAD_REP Pad_rep;
RUMBLE Rumble_on[33];
RUMBLE Rumble_pow[33];
RUMBLE *pRumble_on = Rumble_on;
RUMBLE *pRumble_pow = Rumble_pow;
RUMBLE_CYCLE Rumble_cycle = {0, 0, 0};

/* Pad bits of the key demo (no pad). */
ushort Pad_demo_type[16] = {
  PADD_UP, PADD_RIGHT, PADD_DOWN, PADD_LEFT, PADD_UP, PADD_DOWN, (PADD_A | PADD_X), (PADD_A | PADD_X),
  PADD_R, PADD_B, PADD_R_FULL, PADD_L, (PADD_A | PADD_X), PADD_B, PADD_Z, 0x0000,
};

/* Pad bits of each key, per key type. */
ushort Key_type[3][16] = {
  {PADD_UP, PADD_RIGHT, PADD_DOWN, PADD_LEFT, PADD_UP, PADD_DOWN, PADD_A, PADD_A,
   PADD_R, PADD_B, PADD_L, PADD_AIM_BOTH, PADD_A, PADD_B, PADD_Z, PADD_Y},
  {PADD_UP, PADD_RIGHT, PADD_DOWN, PADD_LEFT, PADD_UP, PADD_DOWN, PADD_A, PADD_A,
   PADD_R, PADD_B, PADD_Z, PADD_L, PADD_A, PADD_B, PADD_X, PADD_Y},
  {PADD_R, PADD_RIGHT, PADD_DOWN, PADD_LEFT, PADD_UP, PADD_DOWN, PADD_A, PADD_A,
   PADD_L, PADD_R_FULL, PADD_Z, PADD_AIM_BOTH, PADD_A, PADD_B, PADD_Y, PADD_X},
};

/* Rapid fire: fired this frame, frames in a row (the motor stops at 150). */
long Rumble_cont[2];
long Pad_mode_flg;

/* The key demo's table (title.c's TITLE_INIT): its length and pad bits. */
typedef struct PDEMO_TBL {
  uchar pad0[0x71A];
  ushort Len;          /* 0x71A */
  ushort Pad[0x384];   /* 0x71C */
} PDEMO_TBL;

/* Pad bits from the pad buttons. */
ulong Pad_conv_get(void) {
  ulong Padd = 0;

  if (Pad_status[0].Button & PAD_BUTTON_START) {
    Padd |= PADD_START;
  }
  if (Pad_status[0].Button & PAD_STICK_UP) {
    Padd |= PADD_UP;
  }
  if (Pad_status[0].Button & PAD_STICK_DOWN) {
    Padd |= PADD_DOWN;
  }
  if (Pad_status[0].Button & PAD_STICK_LEFT) {
    Padd |= PADD_LEFT;
  }
  if (Pad_status[0].Button & PAD_STICK_RIGHT) {
    Padd |= PADD_RIGHT;
  }
  if (Pad_status[0].Button & PAD_BUTTON_UP) {
    Padd |= PADD_UP;
  }
  if (Pad_status[0].Button & PAD_BUTTON_DOWN) {
    Padd |= PADD_DOWN;
  }
  if (Pad_status[0].Button & PAD_BUTTON_LEFT) {
    Padd |= PADD_LEFT;
  }
  if (Pad_status[0].Button & PAD_BUTTON_RIGHT) {
    Padd |= PADD_RIGHT;
  }
  if (Pad_status[0].Button & PAD_BUTTON_A) {
    Padd |= PADD_A;
  }
  if (Pad_status[0].Button & PAD_BUTTON_B) {
    Padd |= PADD_B;
  }
  if (Pad_status[0].Button & PAD_BUTTON_X) {
    Padd |= PADD_X;
  }
  if (Pad_status[0].Button & PAD_BUTTON_Y) {
    Padd |= PADD_Y;
  }
  if (Pad_status[0].Button & PAD_TRIGGER_Z) {
    Padd |= PADD_Z;
  }
  if (Pad_status[0].Button & PAD_TRIGGER_L) {
    Padd |= PADD_L;
  }
  if (Pad_status[0].Button & PAD_TRIGGER_R) {
    Padd |= PADD_R;
  }
  switch (Main.Key_idx) {
  case 2:
    if (Pad_status[0].Trigger[1] > 0.9f) {
      Padd |= PADD_R_FULL;
    }
  }
  if (G.Key & KEY_AIM_OBJ) {
    if (Padd & Key_type[Main.Key_idx][8]) {
      Padd |= PADD_AIM_BOTH;
    }
  } else if (G.Key & KEY_AIM) {
    if (Padd & Key_type[Main.Key_idx][10]) {
      Padd |= PADD_AIM_BOTH;
    }
  }
  if (Pad_status[0].Button & 0x100000) {
    Padd |= 0x400;
  }
  if (Pad_status[0].Button & 0x200000) {
    Padd |= 0x400;
  }
  if (Pad_status[0].Button & 0x400000) {
    Padd |= 0x400;
  }
  if (Pad_status[0].Button & 0x800000) {
    Padd |= 0x400;
  }
  if (Padd & PADD_UP) {
    Padd &= ~PADD_DOWN;
  }
  if (Padd & PADD_RIGHT) {
    Padd &= ~PADD_LEFT;
  }
  return Padd;
}

void Pad_set(void) {
  ulong n;
  ulong Down;
  ulong Mask;
  ulong Bit;
  ushort *pType;
  PAD_REP *p;
  uchar *pK;
  GAME_WORK *pG;

  pG = &G;
  p = &Pad_rep;
  Rumble_motor.Cnt = Rumble_motor.Time = 0;
  if (Rumble_cont[0]) {
    Rumble_cont[1]++;
  } else {
    Rumble_cont[1] = 0;
  }
  Rumble_cont[0] = 0;
  if (pG->Rumble_stop == 0 && !(Main.Ctrl_flg & CTRL_RUMBLE_OFF) && Rumble_cont[1] < 150) {
    if ((!(Moji.Mess_flg & MESSF_ACTIVE) || (G.Status_flg & STAT_EVENT)) && !(G.System_flg & SYS_DEMO)) {
      Rumble_motor.Cnt = Rumble_step(Rumble_on);
      Rumble_motor.Time = Rumble_step(Rumble_pow);
      if (Rumble_motor.Cnt || Rumble_motor.Time) {
        if (Rumble_cycle.Power < Rumble_motor.Time && (Rumble_cycle.Power >> 6) < (Rumble_motor.Time >> 6)) {
          Rumble_cycle.Cnt = 0;
        }
        Rumble_cycle.Power = Rumble_motor.Time;
        if (Rumble_cycle.Cnt == 0 || Rumble_motor.Cnt == 1) {
          Rumble_cycle.Cnt = 0;
          if (Rumble_motor.Cnt == 1) {
            Rumble_cycle.Time = 3;
          } else {
            Rumble_cycle.Time = Rumble_motor.Time >> 6;
          }
          HSD_PadRumbleOn(0);
        } else if (Rumble_cycle.Time) {
          HSD_PadRumbleOn(0);
          Rumble_cycle.Time--;
        } else {
          HSD_PadRumbleOffN(0);
        }
        Rumble_cycle.Cnt = (Rumble_cycle.Cnt + 1) & 3;
      } else {
        Rumble_cycle.Cnt = 0;
        HSD_PadRumbleOffN(0);
      }
    } else {
      Rumble_cycle.Cnt = 0;
      Rumble_clear();
      Pad_rumble_off();
    }
  } else {
    Rumble_cycle.Cnt = 0;
    Rumble_clear();
    Pad_rumble_off();
  }
  if (Main.Ctrl_flg & CTRL_RUMBLE_OFF) {
    Rumble_motor.Cnt = Rumble_motor.Time = 0;
  }
  pType = Key_type[Main.Key_idx];
  pG->Padd_trg = pG->Padd;
  Pad_status_read();
  Pad_queue_flush(0);
  if (!(G.System_flg & SYS_DEMO)) {
    if (G.System_flg & SYS_GAME) {
      if (Pad_mode_flg == 0) {
        Pad_mode_select(2);
        Pad_mode_flg = 1;
      }
    } else if (Pad_mode_flg) {
      Pad_mode_select(1);
      Pad_mode_flg = 0;
    }
    pG->Padd = Pad_conv_get();
  } else if (G.System_flg & SYS_GAME) {
    pG->Padd = ~(pG->Padd_data[0][2] << 8 | pG->Padd_data[0][3]);
    Down = Pad_status[0].Down;
    switch (Game.Pdemo_rno) {
    case 1:
      if (Game.Pdemo_cnt < ((PDEMO_TBL *)Game.Tbl)->Len - 31 && !(Down & PAD_BUTTON_START) && !(Down & PAD_BUTTON_A)) {
        break;
      }
      Game.Pdemo_rno = 2;
    case 2:
      Fade_set(1, 0, 2, 2, 0, 0xFFFFFF, 30);
      Game.Pdemo_rno = 3;
    case 3:
      if (Fade_status(1) & 4) {
        Main.Ctrl_flg = Game.Ctrl_flg_save;
        Main.Key_idx = Game.Key_idx_save;
        G.System_flg |= SYS_RESET;
        Game.Pdemo_rno = 0;
      }
    }
    if (Game.Pdemo_rno) {
      pType = Pad_demo_type;
      G.Padd = ((PDEMO_TBL *)Game.Tbl)->Pad[Game.Pdemo_cnt];
      Game.Pdemo_cnt++;
    }
  }
  pG->Key_old = pG->Key;
  pG->Key = 0;
  Bit = 1;
  do {
    if (pG->Padd & *pType) {
      pG->Key |= Bit;
    }
    pType++;
    Bit <<= 1;
  } while ((ushort)Bit != 0);
  if (Main.Key_idx == 2 && (pG->Key & KEY_BACK) && !(pG->Key_old & KEY_RUN)) {
    pG->Key &= ~KEY_RUN;
  }
  if (!(pG->Padd_trg & 0x400) && (pG->Padd & 0x400)) {
    pG->Key &= ~KEY_FORWARD;
    pG->Key |= (KEY_BACK | KEY_RUN);
  }
  if (G.Stop_flg & STOP_PAD) {
    pG->Key &= (KEY_CONFIRM | KEY_CANCEL);
    Pad_rep.Stp_bak = pG->Stop_flg;
  } else if (Pad_rep.Stp_bak & STOP_PAD) {
    pG->Key_old = pG->Key;
    Pad_rep.Stp_bak = 0;
  }
  pG->Padd_trg = pG->Padd & (pG->Padd_trg ^ pG->Padd);
  pG->Key_trg = pG->Key & (pG->Key_old ^ pG->Key);
  pG->Padd_rep = 0;
  if (p->Num) {
    n = p->Num;
    pK = &p->Key[0].Bit;
    do {
      Mask = 1 << pK[0];
      if (pG->Padd_trg & Mask) {
        pK[1] = p->Wait_first;
        pG->Padd_rep |= Mask;
      }
      if (pG->Padd & Mask) {
        if (pK[1]) {
          pK[1]--;
        } else {
          pK[1] = p->Wait;
          pG->Padd_rep |= Mask;
        }
      }
      pK += 2;
    } while (--n);
  }
}

void Pad_rep_set(ulong Mask, ushort Data) {
  uchar *pK;
  PAD_REP *p;
  ulong i;
  ulong n;

  p = &Pad_rep;
  *(ushort *)&p->Wait_first = Swap16(Data);
  pK = &p->Key[0].Bit;
  i = 0;
  n = 0;
  do {
    if (Mask & 1) {
      *pK = i;
      pK += 2;
      n++;
    }
    i++;
    Mask >>= 1;
  } while (Mask != 0);
  p->Num = n;
}

void Rumble_pulse(ulong Time, ulong Delay) {
  if (Rumble_count(Rumble_on) < 32 && Time) {
    pRumble_on = Rumble_find_free(Rumble_on);
    pRumble_on->Active = 1;
    pRumble_on->Time = Time;
    pRumble_on->Power = Time != 0;
    pRumble_on->Delay = Delay;
    pRumble_on->Step = 0;
  }
}

void Rumble_set(ulong Time, ulong Power, ulong Delay) {
  if (Rumble_count(Rumble_pow) < 32 && Time) {
    pRumble_pow = Rumble_find_free(Rumble_pow);
    pRumble_pow->Active = 1;
    pRumble_pow->Time = Time;
    pRumble_pow->Power = Power;
    pRumble_pow->Delay = Delay;
    pRumble_pow->Step = 0;
  }
}

void Rumble_ramp(ulong Time, long From, long To, ulong Delay) {
  if (Rumble_count(Rumble_pow) < 32 && Time) {
    pRumble_pow = Rumble_find_free(Rumble_pow);
    pRumble_pow->Active = 1;
    pRumble_pow->Time = Time;
    pRumble_pow->Delay = Delay;
    pRumble_pow->Level = From << 7;
    pRumble_pow->Step = ((To - From) << 7) / (long)Time;
  }
}

/* Queue the rumble script number No of the table Tbl. */
void Rumble_play(ushort *Tbl, ulong No) {
  ushort *p;
  ulong Time;
  ulong Delay;
  ulong Range;
  ulong Power;

  p = (ushort *)((uchar *)Tbl + Tbl[No]);
  while (*p != 0xFFFF) {
    switch (*p) {
    case RUMBLE_CMD_PULSE:
      Time = p[1];
      Delay = p[2];
      if (Rumble_count(Rumble_on) < 32 && Time) {
        pRumble_on = Rumble_find_free(Rumble_on);
        pRumble_on->Active = 1;
        pRumble_on->Time = Time;
        pRumble_on->Power = Time != 0;
        pRumble_on->Delay = Delay;
        pRumble_on->Step = 0;
      }
      p += 3;
      break;
    case RUMBLE_CMD_SET:
      Time = p[1];
      Delay = p[3];
      Power = p[2];
      if (Rumble_count(Rumble_pow) < 32 && Time) {
        pRumble_pow = Rumble_find_free(Rumble_pow);
        pRumble_pow->Active = 1;
        pRumble_pow->Time = Time;
        pRumble_pow->Power = Power;
        pRumble_pow->Delay = Delay;
        pRumble_pow->Step = 0;
      }
      p += 4;
      break;
    case RUMBLE_CMD_RAMP:
      Time = p[1];
      Delay = p[3];
      Range = p[2];
      if (Rumble_count(Rumble_pow) < 32 && Time) {
        pRumble_pow = Rumble_find_free(Rumble_pow);
        pRumble_pow->Active = 1;
        pRumble_pow->Time = Time;
        pRumble_pow->Delay = Delay;
        pRumble_pow->Level = (Range & 0xFF) << 7;
        pRumble_pow->Step = (long)(((Range >> 8) - (Range & 0xFF)) << 7) / (long)Time;
      }
      p += 4;
      break;
    }
  }
}

void Rumble_clear(void) {
  ulong i;

  for (i = 0; i < 33; i++) {
    Rumble_on[i].Active = 0;
    Rumble_pow[i].Active = 0;
  }
  pRumble_on = Rumble_on;
  pRumble_pow = Rumble_pow;
  Rumble_motor.Cnt = Rumble_motor.Time = 0;
}

uchar Rumble_step(RUMBLE *p) {
  uchar Max = 0;
  ulong i;

  for (i = 0; i < 32; i++, p++) {
    if (p->Active) {
      if (p->Delay) {
        p->Delay--;
      } else {
        p->Time--;
        if (p->Time == 0) {
          p->Active = 0;
        }
        if (p->Step) {
          p->Level += p->Step;
          p->Power = p->Level >> 7;
        }
        if (p->Power > Max) {
          Max = p->Power;
        }
      }
    }
  }
  return Max;
}

RUMBLE *Rumble_find_free(RUMBLE *p) {
  ulong i;

  for (i = 0; i < 32; i++, p++) {
    if (!p->Active) {
      break;
    }
  }
  return p;
}

ulong Rumble_count(RUMBLE *p) {
  ulong i;
  ulong n = 0;

  for (i = 0; i < 32; i++, p++) {
    if (p->Active) {
      n++;
    }
  }
  return n;
}
