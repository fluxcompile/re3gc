#include "types.h"
#include "main_work.h"
#include "game_work.h"
#include "sys_flg.h"
#include "pad_key.h"
#include "moji_work.h"
#include "debug_print.h"
#include "sub.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "pad.h"
#include "monitor.h"
#include "mojidisp.h"
#include "byteorder.h"
#include "om.h"
#include "light.h"
#include "psp.h"

/* Musicbox (musicbox.bin), the six-note puzzle: Room_flg bits 0-5 hold the notes set, 6-11 the moved
   pins; it is solved (flag 13) when every note matches (Mode 1) or none does (Mode 0). */

typedef struct MB_AOT {
  uchar pad0[4];
  ushort Cut;                     /* 0x04 cut to change to (big-endian) */
} MB_AOT;

typedef struct MUSICBOX_WORK {
  uchar State;                    /* 0x00 */
  uchar Mes_no;                   /* 0x01 */
  uchar Unk2;                     /* 0x02 */
  uchar No;                       /* 0x03 note */
  uchar Live;                     /* 0x04 the task runs while set */
  uchar Cut_old;                  /* 0x05 */
  uchar Flg;                      /* 0x06 one bit per matching note */
  uchar Mode;                     /* 0x07 */
  short Timer;                    /* 0x08 */
  uchar Se;                       /* 0x0A */
  uchar padb[0x10 - 0xB];
} MUSICBOX_WORK;

void Musicbox_move(void);

/* Message data: seven messages, then their offsets. */
uchar Musicbox_mes[0x10C] = {
  0xFA, 0x02, 0xFC, 0x29, 0x4B, 0x52, 0x41, 0x00, 0x45, 0x50, 0x00, 0x51, 0x4C, 0x00, 0x4B, 0x4E,
  0x00, 0x40, 0x4B, 0x53, 0x4A, 0x01, 0xFD, 0x00, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x00, 0x1D,
  0x1B, 0x00, 0xFC, 0xFB, 0x40, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE, 0x2A, 0x41, 0x54, 0x50,
  0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00, 0xFA, 0x02, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x00,
  0x1D, 0x1B, 0x00, 0xFC, 0xFB, 0x40, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE, 0x2A, 0x41, 0x54,
  0x50, 0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00, 0xFA, 0x02, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44,
  0x00, 0x1E, 0x1B, 0xFB, 0x50, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE, 0x2A, 0x41, 0x54, 0x50,
  0xFE, 0x1E, 0x3D, 0x3F, 0x47, 0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00, 0xFA, 0x02, 0x2F, 0x53,
  0x45, 0x50, 0x3F, 0x44, 0x00, 0x1F, 0x1B, 0xFB, 0x50, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE,
  0x2A, 0x41, 0x54, 0x50, 0xFE, 0x1E, 0x3D, 0x3F, 0x47, 0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00,
  0xFA, 0x02, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x00, 0x20, 0x1B, 0xFB, 0x50, 0x31, 0x4C, 0xFE,
  0x20, 0x4A, 0x01, 0xFE, 0x2A, 0x41, 0x54, 0x50, 0xFE, 0x1E, 0x3D, 0x3F, 0x47, 0xFE, 0x21, 0x4A,
  0x40, 0xFE, 0xFE, 0x00, 0xFA, 0x02, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44, 0x00, 0x21, 0x1B, 0xFB,
  0x50, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE, 0x2A, 0x41, 0x54, 0x50, 0xFE, 0x1E, 0x3D, 0x3F,
  0x47, 0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00, 0xFA, 0x02, 0x2F, 0x53, 0x45, 0x50, 0x3F, 0x44,
  0x00, 0x22, 0x1B, 0xFB, 0x50, 0x31, 0x4C, 0xFE, 0x20, 0x4A, 0x01, 0xFE, 0x2C, 0x48, 0x3D, 0x55,
  0xFE, 0x1E, 0x3D, 0x3F, 0x47, 0xFE, 0x21, 0x4A, 0x40, 0xFE, 0xFE, 0x00,
};

ushort Musicbox_mes_ofs[7] = { 0x0000, 0x0037, 0x0058, 0x007C, 0x00A0, 0x00C4, 0x00E8 };

/* Per pin: x, z where it stands when moved, then x, z where it starts. */
long Musicbox_pos_tbl[25] = {
  -23290, -16160, -23255, -16265,
  -23120, -16060, -23035, -16140,
  -23025, -15890, -22910, -15910,
  -23030, -15690, -22920, -15660,
  -23130, -15525, -23055, -15440,
  -23300, -15435, -23275, -15320,
  0,
};

MUSICBOX_WORK Musicbox_work;

void Musicbox(void) {
  GAME_WORK *g = &G;
  MB_AOT *pRoom = (MB_AOT *)g->pAot_dat2;
  MUSICBOX_WORK *mw = &Musicbox_work;
  ulong i;

  Task_suspend(0);
  G.Status_flg |= STAT_CUT_LOCK;
  mw->State = 0;
  mw->Mes_no = 0;
  mw->Unk2 = 0;
  mw->No = 0;
  mw->Flg = 0;
  mw->Timer = 0;
  mw->Mode = 1;
  if (mw->State) {
    mw->Cut_old = g->Cut_no;
    g->Cut_no = Swap16(pRoom->Cut);
    Main.Bg_chg_flg = 1;
    Cut_change(g->Cut_no);
    G.Status_flg |= STAT_CUT_CHANGED;
  }
  mw->Live = 1;
  Pad_rep_set(PADD_L | PADD_R | PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x60A);
  g->Ob_model[10].Cdir_y = 1008;
  for (i = 0; i < 6; i++) {
    if (Flg_ck(g->Room_flg, i + 6)) {
      g->Ob_model[i + 11].Pos_x = Musicbox_pos_tbl[i * 4];
      g->Ob_model[i + 11].Pos_z = Musicbox_pos_tbl[i * 4 + 1];
    } else {
      g->Ob_model[i + 11].Pos_x = Musicbox_pos_tbl[i * 4 + 2];
      g->Ob_model[i + 11].Pos_z = Musicbox_pos_tbl[i * 4 + 3];
    }
  }
  while (mw->Live) {
    Musicbox_move();
    Light_zone_set();
    g->pLz = &((LZ_BLOCK *)g->pFree_work)[g->Cbuf_id];
    Om_trans();
    if ((G.System_flg & SYS_DIE_SPR) == 0) {
      Psp_trans();
    }
    if (mw->Live) {
      Task_sleep(1);
    }
  }
  G.Status_flg &= ~STAT_CUT_LOCK;
  Task_signal(0);
  Task_exit();
}

void Musicbox_move(void) {
  uchar *pMes;
  MB_AOT *pRoom;
  GAME_WORK *g = &G;
  MUSICBOX_WORK *mw = &Musicbox_work;

  pRoom = (MB_AOT *)g->pAot_dat2;
  switch (mw->State) {
  case 0:
    if (mw->Mes_no == 0) {
      Snd_se_stad(0x700, 0, 0, 0);
      mw->Timer = 450;
      mw->No = 0;
      mw->Mes_no = 1;
    } else if (mw->Timer != 0) {
      if (mw->Timer % 60 == 0 && mw->No < 6) {
        Snd_se_stad((mw->No + (1 + mw->Mode * 6)) | 0x200, 0, 0, 0);
        mw->No++;
      }
      if (mw->Timer > 60 && mw->Timer <= 430) {
        g->Ob_model[18].Cdir_x += 12;
        g->Ob_model[17].Cdir_x ^= 0x10;
      }
      mw->Timer--;
    } else {
      Misc_BgmPause(2);
      mw->Cut_old = g->Cut_no;
      g->Cut_no = Swap16(pRoom->Cut);
      Main.Bg_chg_flg = 1;
      Cut_change(g->Cut_no);
      G.Status_flg |= STAT_CUT_CHANGED;
      mw->State = 1;
      mw->Mes_no = 0;
      mw->No = 0;
    }
    break;
  case 1:
    pMes = &Musicbox_mes[Musicbox_mes_ofs[mw->Mes_no]];
    Mess_set(0xB90022, MESA_SRC_PTR | 0x400, pMes, 0);
    mw->State = 2;
    break;
  case 2:
    if (G.Key_trg & KEY_CANCEL) {
      Moji.Mess_flg = 0;
      if (mw->No) {
        mw->No--;
        mw->State = 1;
        mw->Mes_no = mw->No + 1;
      } else {
        Snd_se_stad(5, 0, 0, 0);
        mw->Live = 0;
      }
      DEBUG_NOP();
    } else if (!(Moji.Mess_flg & MESSF_ACTIVE) && mw->Timer == 0) {
      switch (g->Select) {
      case 0:
        if (Flg_ck(g->Room_flg, mw->No)) {
          mw->Se = 7;
        } else {
          mw->Se = 1;
        }
        mw->Se += mw->No;
        if (!Flg_ck(g->Room_flg, mw->No + 6)) {
          Flg_on(g->Room_flg, mw->No + 6);
          g->Ob_model[mw->No + 11].Pos_x = Musicbox_pos_tbl[mw->No * 4];
          g->Ob_model[mw->No + 11].Pos_z = Musicbox_pos_tbl[mw->No * 4 + 1];
          Snd_se_stad(0x20E, 0, 0, 0);
        }
        mw->Timer = 70;
        mw->State = 3;
        break;
      case 1:
        if (Flg_ck(g->Room_flg, mw->No)) {
          mw->Se = 1;
        } else {
          mw->Se = 7;
        }
        mw->Se += mw->No;
        if (Flg_ck(g->Room_flg, mw->No + 6)) {
          Flg_off(g->Room_flg, mw->No + 6);
          g->Ob_model[mw->No + 11].Pos_x = Musicbox_pos_tbl[mw->No * 4 + 2];
          g->Ob_model[mw->No + 11].Pos_z = Musicbox_pos_tbl[mw->No * 4 + 3];
          Snd_se_stad(0x20E, 0, 0, 0);
        }
        mw->Timer = 70;
        mw->State = 3;
        break;
      case 2:
        if (mw->No) {
          if (Flg_ck(g->Room_flg, mw->No) && Flg_ck(g->Room_flg, mw->No + 6)) {
            mw->Flg |= 1 << mw->No;
          } else if (!Flg_ck(g->Room_flg, mw->No) && !Flg_ck(g->Room_flg, mw->No + 6)) {
            mw->Flg |= 1 << mw->No;
          } else {
            mw->Flg &= (1 << mw->No) ^ 0xFF;
          }
          if (mw->No < 5) {
            mw->No++;
            mw->State = 3;
          } else {
            mw->No = 0;
            mw->State = 4;
            mw->Timer = 450;
            Snd_se_stad(0x700, 0, 0, 0);
          }
        } else {
          if (Flg_ck(g->Room_flg, mw->No) && Flg_ck(g->Room_flg, mw->No + 6)) {
            mw->Flg |= 1 << mw->No;
          } else if (!Flg_ck(g->Room_flg, mw->No) && !Flg_ck(g->Room_flg, mw->No + 6)) {
            mw->Flg |= 1 << mw->No;
          } else {
            mw->Flg &= (1 << mw->No) ^ 0xFF;
          }
          if (mw->No < 5) {
            mw->No++;
            mw->State = 3;
          } else {
            mw->No = 0;
            mw->State = 4;
            mw->Timer = 450;
            Snd_se_stad(0x700, 0, 0, 0);
          }
        }
        break;
      case 3:
        if (mw->No) {
          Moji.Mess_flg = 0;
          mw->No--;
          mw->State = 1;
          mw->Mes_no = mw->No + 1;
        } else {
          Snd_se_stad(5, 0, 0, 0);
          mw->Live = 0;
        }
        break;
      case 4:
        Snd_se_stad(5, 0, 0, 0);
        mw->Live = 0;
        break;
      }
    } else if (mw->Timer != 0) {
      mw->Timer--;
    }
    break;
  case 3:
    if (mw->Timer == 0) {
      mw->State = 1;
      mw->Mes_no = mw->No + 1;
    } else {
      if (mw->Timer == 60) {
        Snd_se_stad(mw->Se | 0x200, 0, 0, 0);
      }
      mw->Timer--;
    }
    break;
  case 4:
    if (mw->Timer != 0) {
      if (mw->Timer % 60 == 0 && mw->No < 6) {
        if (mw->Flg & (1 << mw->No)) {
          Snd_se_stad((mw->No + 7) | 0x200, 0, 0, 0);
        } else {
          Snd_se_stad((mw->No + 1) | 0x200, 0, 0, 0);
        }
        mw->No++;
      }
      if (mw->Timer > 55 && mw->Timer <= 420) {
        if (Lang_get() == 'j' || Lang_get() == 'u') {
          if (mw->Timer % 2) {
            g->Ob_model[10].Cdir_y -= 5;
          } else {
            g->Ob_model[10].Cdir_y -= 6;
          }
        } else if (mw->Timer % 3) {
          g->Ob_model[10].Cdir_y -= 7;
        } else {
          g->Ob_model[10].Cdir_y -= 6;
        }
      }
      mw->Timer--;
    } else {
      Misc_BgmPause(2);
      if (mw->Mode) {
        if (mw->Flg == 0x3F) {
          Flg_on(g->Room_flg, 13);
        }
      } else if (mw->Flg == 0) {
        Flg_on(g->Room_flg, 13);
      }
      mw->Live = 0;
      return;
    }
    break;
  }
}
