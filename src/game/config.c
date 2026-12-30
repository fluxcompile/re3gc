#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "game_work.h"
#include "pad_key.h"
#include "prim.h"
#include "d_put.h"
#include "sub.h"
#include "gte_types.h"
#include "game_data.h"
#include "libgte.h"
#include "tera.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "pad.h"
#include "monitor.h"
#include "mc_card.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "tmd.h"
#include "byteorder.h"
#include "os_func.h"
#include "moji.h"
#include "sys_flg.h"

/* Option screen sparks: up to 20, 0x60 bytes each, in the screen work. */
typedef struct CFG_EFF {
  uchar Active;     /* 0x0 */
  uchar Type;       /* 0x1 */
  uchar No;         /* 0x2 */
  uchar Cnt;        /* 0x3 */
  uchar *pData;     /* 0x4 */
  short x;          /* 0x8 */
  short y;          /* 0xA */
  ushort Attr;      /* 0xC */
  short Time;       /* 0xE */
  POLY_FT4 Poly[2]; /* 0x10: per draw buffer */
} CFG_EFF;

/* The head of the config work Config_work (0x1E04 bytes). */
typedef struct CFG_WORK {
  uchar pad0[0x24];
  SPRT Spr[2][3];   /* 0x24: per draw buffer */
  DR_TPAGE Tp[2][2]; /* 0x9C: two per draw buffer */
  SPRT Moji[2][0x80]; /* 0xBC: text sprites per draw buffer, filled through pFont */
  DR_TPAGE TpFont[2]; /* 0x14BC: per draw buffer */
  SPRT *pFont;      /* 0x14CC: next free text sprite */
  SPRT Mark[2][4];  /* 0x14D0: per draw buffer, filled through pSpr */
  SPRT *pSpr;       /* 0x1570: next free mark sprite */
  SPRT Cur[2][4];   /* 0x1574: per draw buffer */
  CFG_EFF Eff[20];  /* 0x1614: the sparks */
  TILE Tile[2];     /* 0x1D94: per draw buffer */
  DR_TPAGE TpTile[2]; /* 0x1DB4: per draw buffer */
  LINE_F2 Line[2][2]; /* 0x1DC4: two lines per draw buffer */
} CFG_WORK;

#define CFG_W ((CFG_WORK *)Config_work)

long Config_moji_cmp(uchar *pA, uchar *pB);
void Config_eff_set(ulong Type, ulong No, long x, long y, ushort Attr);
void Config_key_trans(long n);
void Config_default_put(long a, long b, long c);
void Config_screen_trans(long n);

void Config_init(void);
void Config_exit(void);
void Config_mes_put(long x, long y, uchar *s, ulong a, ulong b);
void Config_bg_disp(void);
void Config_tex_load(void);
void Config_spr_init(void);
void Config_eff_move(void);
void Config_eff_disp(void);
void Config_page_exit(void);
void Config_num_put(long x, long y, ulong n);
void Config_arrow_put(long x, long y, long a, long b);
void Config_moji_conv(char *p);
void Config_main_move(void);
void Config_key_move(void);
void Config_rumble_move(void);
void Config_sound_move(void);
void Config_screen_move(void);
void Config_reset_move(void);
void Config_main_trans(void);
void Config_key_disp(void);
void Config_rumble_disp(void);
void Config_sound_trans(void);
void Config_screen_disp(void);
void Config_reset_disp(void);
void Config_main(void);

extern ulong Config_part_tbl[8];
extern char Config_kern_tbl[0x54];
extern uchar Config_font_code[0x81];
extern uchar Config_eff_tbl[9][4];
extern uchar Config_eff_anim0[0xD];
extern uchar Config_eff_anim1[0xA];
extern uchar *Config_eff_anim_tbl[3];
extern void *Config_move_tbl[6];
extern void *Config_disp_tbl[6];
extern uchar Config_work[0x1E04];
extern uchar Config_texobj[0x24];
extern short lbl_805D87E0[2];
extern uchar Config_eff_anim2[0x5];
extern ulong pConfig_tpl;
extern long Config_cursor;
extern long Config_yes;
extern long Config_default_ask;
extern uchar lbl_805D9360;
extern long Config_cursor_on;
extern long Config_bright_bak;
extern ulong Config_bgm_l_on;
extern ulong Config_bgm_r_on;
extern ulong Config_se_l_on;
extern ulong Config_se_r_on;
extern long lbl_805D937C;
extern long lbl_805D9380;
extern long lbl_805D9384;

ulong Config_part_tbl[8] = {0x00000000, 0x000100C0, 0x00000021, 0x00025814, 0x0000006D, 0x00025814, 0x000000B9, 0x00025814};
char Config_kern_tbl[0x54] = {0x00, 0x0D, 0x01, 0x0C, 0x01, 0x0D, 0x00, 0x0E, 0x01, 0x0C, 0x01, 0x0C, 0x00, 0x0D, 0x04, 0x0A, 0x00, 0x0D, 0x01, 0x0C, 0x00, 0x0E, 0x00, 0x0D, 0x00, 0x0E, 0x01, 0x0C, 0x01, 0x0D, 0x01, 0x0C, 0x01, 0x0D, 0x00, 0x0D, 0x01, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x01, 0x0C, 0x01, 0x0C, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E, 0x00, 0x0E};
uchar Config_font_code[0x81] = {0x82, 0x60, 0x00, 0x82, 0x61, 0x00, 0x82, 0x62, 0x00, 0x82, 0x63, 0x00, 0x82, 0x64, 0x00, 0x82, 0x65, 0x00, 0x82, 0x66, 0x00, 0x82, 0x68, 0x00, 0x82, 0x6A, 0x00, 0x82, 0x6B, 0x00, 0x82, 0x6C, 0x00, 0x82, 0x6D, 0x00, 0x82, 0x6E, 0x00, 0x82, 0x6F, 0x00, 0x82, 0x71, 0x00, 0x82, 0x72, 0x00, 0x82, 0x73, 0x00, 0x82, 0x74, 0x00, 0x82, 0x75, 0x00, 0x82, 0x76, 0x00, 0x82, 0x77, 0x00, 0x82, 0x78, 0x00, 0x82, 0x4F, 0x00, 0x82, 0x50, 0x00, 0x82, 0x51, 0x00, 0x82, 0x52, 0x00, 0x82, 0x53, 0x00, 0x82, 0x54, 0x00, 0x82, 0x55, 0x00, 0x82, 0x56, 0x00, 0x82, 0x57, 0x00, 0x82, 0x58, 0x00, 0x81, 0x44, 0x00, 0x81, 0x48, 0x00, 0x82, 0x67, 0x00, 0x82, 0x69, 0x00, 0x81, 0x44, 0x00, 0x81, 0x49, 0x00, 0x81, 0x5E, 0x00, 0x81, 0x46, 0x00, 0x81, 0x7B, 0x00, 0x81, 0x7C, 0x00, 0x81, 0x97, 0x00};
uchar Config_eff_tbl[9][4] = {0x20, 0x10, 0xC0, 0x40, 0x20, 0x0E, 0xC0, 0x60, 0x20, 0x0F, 0xC0, 0x80, 0x20, 0x0F, 0xC0, 0xA0, 0x20, 0x0F, 0xC0, 0xC0, 0x20, 0x0F, 0xC0, 0xE0, 0x10, 0x08, 0xA0, 0x40, 0x10, 0x08, 0xA0, 0x50, 0x10, 0x08, 0xA0, 0x60};
uchar Config_eff_anim0[0xD] = {0x00, 0x1E, 0x01, 0x08, 0x00, 0x19, 0x01, 0x08, 0x00, 0x28, 0x01, 0x08, 0xFF};
uchar Config_eff_anim1[0xA] = {0x00, 0x78, 0x01, 0x03, 0x00, 0x5A, 0x01, 0x04, 0xFF, 0x00};
uchar *Config_eff_anim_tbl[3] = {Config_eff_anim0, Config_eff_anim1, Config_eff_anim2};
void *Config_move_tbl[6] = {Config_main_move, Config_key_move, Config_rumble_move, Config_sound_move, Config_screen_move, Config_reset_move};
void *Config_disp_tbl[6] = {Config_main_trans, Config_key_disp, Config_rumble_disp, Config_sound_trans, Config_screen_disp, Config_reset_disp};
short lbl_805D87E0[2] = {0xA5, 0x88};
uchar Config_eff_anim2[0x5] = {0x00, 0x04, 0x01, 0x03, 0xFF};
uchar Config_work[0x1E04];
uchar Config_texobj[0x24];
long lbl_805D9384;
long lbl_805D9380;
long lbl_805D937C;
ulong Config_se_r_on;
ulong Config_se_l_on;
ulong Config_bgm_r_on;
ulong Config_bgm_l_on;
long Config_bright_bak;
long Config_cursor_on;
uchar lbl_805D9360;
long Config_default_ask;
long Config_yes;
long Config_cursor;
ulong pConfig_tpl;

void Config_main(void) {
  Task_suspend(0);
  if (G.Byte_2115 == 1) {
    Snd_se_stad(0x500, 0, 0, 0);
  }
  pConfig_tpl = 0;
  Config_yes = 0;
  Config_default_ask = 0;
  Config_init();
  Config_work[0x11] += 4;
  Config_work[0x10] = 0x38;
  CFG_W->pFont = CFG_W->Moji[G.Cbuf_id];
  CFG_W->pSpr = CFG_W->Mark[G.Cbuf_id];
  goto start;
  for (;;) {
    Config_work[0x11] += 4;
    Config_work[0x10] = Sin8_tbl[Config_work[0x11]] / 6 + 0x60;
    CFG_W->pFont = CFG_W->Moji[G.Cbuf_id];
    CFG_W->pSpr = CFG_W->Mark[G.Cbuf_id];
    switch (Config_work[0x14]) {
    case 1:
      G.Stop_flg |= STOP_ALL;
      Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 15);
      Config_work[0x14] = 2;
      if (G.Byte_2115 == 1 && ((char *)Config_work)[2] == 6) {
        Snd.Bgm[0].Fade = 2;
        Snd.Bgm[0].Vol = 15199;
        Snd.Bgm[0].Step = 1184;
      }
    case 2:
      if ((Fade_status(0) & 4) == 0) {
        break;
      }
      Task_sleep(2);
      switch (((char *)Config_work)[2]) {
      case 0:
        Config_work[0x15] = 1;
        break;
      case 1:
        Config_work[0x15] = 0;
        break;
      case 2:
        Config_work[0x15] = 1;
        break;
      case 3:
        Config_work[0x15] = 1;
        break;
      case 4:
        Config_work[0x15] = 0;
        break;
      case 5:
        Config_work[0x15] = 1;
        break;
      }
      Config_work[0] = Config_work[2];
      if (((char *)Config_work)[0] == 6) {
        goto end;
      }
      if (Config_work[0xF] == 1) {
        if (!(Sys_work.Flg & SYSF_RESET)) {
          G.System_flg |= SYS_RESET;
        }
        if (G.Byte_2115 == 0) {
          SndAllKeyOffSE();
        }
        goto end;
      }
    start:
      ((void (*)(void))Config_move_tbl[((char *)Config_work)[0]])();
      Fade_set(0, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
      Task_sleep(2);
      Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
      Config_work[0x14] = 3;
    case 3:
      if (Fade_status(0) == 0) {
        G.Stop_flg = 0;
        Config_work[0x14] = 0;
      }
      break;
    }
    if (Config_work[0x14] == 0) {
      ((void (*)(void))Config_move_tbl[((char *)Config_work)[0]])();
    }
    ((void (*)(void))Config_disp_tbl[((char *)Config_work)[0]])();
    if (Sys_work.Flg & SYSF_RESET) {
      switch (((char *)Config_work)[0]) {
      case 0:
        Config_exit();
        break;
      case 4:
        if (Config_work[0xF] == 1) {
          Config_work[0] = 0;
        }
        break;
      default:
        Config_work[0] = 0;
        break;
      }
    }
    Tera_tpage_set(5, 3, &CFG_W->TpFont[G.Cbuf_id]);
    if (Config_work[0x15] != 0) {
      Tera_line_f2_set((struct TE_LINE_SRC *)&CFG_W->Line[G.Cbuf_id][0], 5, 1.0f);
      Tera_line_f2_set((struct TE_LINE_SRC *)&CFG_W->Line[G.Cbuf_id][1], 5, 1.0f);
      {
        TILE Tile;
        Tile = CFG_W->Tile[G.Cbuf_id];
      }
      Tera_tile_set(5, 5, &CFG_W->Tile[G.Cbuf_id], 1.0f);
      Tera_tpage_set(5, 5, &CFG_W->TpTile[G.Cbuf_id]);
    }
    Task_sleep(1);
  }
end:
  G.Stop_flg = 0;
  Config_exit();
  Task_signal(0);
  Task_exit();
}

void Config_main_move(void) {
  char *pW;

  pW = (char *)Config_work;
  if ((G.Padd_trg & PADD_UP) && pW[4] == 0) {
    pW[4] = 5;
  } else if ((G.Padd_trg & PADD_DOWN) && pW[4] == 5) {
    pW[4] = 0;
  } else {
    if (G.Padd_rep & PADD_UP) {
      pW[4]--;
    }
    if (G.Padd_rep & PADD_DOWN) {
      pW[4]++;
    }
    pW[4] = pW[4] < 0 ? 0 : (pW[4] > 5 ? 5 : pW[4]);
  }
  if (pW[5] != pW[4]) {
    pW[0x11] = 0;
    Snd_se_stad(4, 0, 0, 0);
  }
  pW[5] = pW[4];
  if (Config_work[0x14] == 0) {
    if (G.Key_trg & KEY_CONFIRM) {
      Snd_se_stad(6, 0, 0, 0);
      pW[2] = pW[4] + 1;
      pW[0x14] = 1;
    }
    if ((G.Key_trg & KEY_CANCEL) || (G.Padd_trg & PADD_START)) {
      Snd_se_stad(5, 0, 0, 0);
      pW[2] = 6;
      pW[0x14] = 1;
    }
  }
}

void Config_main_trans(void) {
  long y;
  long Cur;
  uchar *pW;

  pW = Config_work;
  Cur = ((char *)pW)[4];
  Config_mes_put(94, 40, (uchar *)"\x81\x40\x81\x40\x81\x40\x81\x40\x82\x6E\x82\x6F\x82\x73\x82\x68\x82\x6E\x82\x6D", 0, 0); /* "    OPTION" */
  y = 50;
  Config_mes_put(32, y += 20, (uchar *)"\x82\x61\x82\x74\x82\x73\x82\x73\x82\x6E\x82\x6D\x81\x40\x82\x62\x82\x6E\x82\x6D\x82\x65\x82\x68\x82\x66\x81\x44", Cur != 0, 1); /* "BUTTON CONFIG." */
  Config_mes_put(214, y, (uchar *)"\x82\x73\x82\x78\x82\x6F\x82\x64", Cur != 0, 0); /* "TYPE" */
  switch (Main.Key_idx) {
  case 0:
    Config_mes_put(269, y, (uchar *)"\x82\x60", Cur != 0, 0); /* "A" */
    break;
  case 1:
    Config_mes_put(269, y, (uchar *)"\x82\x61", Cur != 0, 0); /* "B" */
    break;
  case 2:
    Config_mes_put(269, y, (uchar *)"\x82\x62", Cur != 0, 0); /* "C" */
    break;
  }
  Config_mes_put(32, y += 20, (uchar *)"\x82\x71\x82\x74\x82\x6C\x82\x61\x82\x6B\x82\x64", Cur != 1, 1); /* "RUMBLE" */
  if (Main.Ctrl_flg & CTRL_RUMBLE_OFF) {
    Config_mes_put(247, y, (uchar *)"\x82\x6E\x82\x65\x82\x65", Cur != 1, 0); /* "OFF" */
  } else {
    Config_mes_put(257, y, (uchar *)"\x82\x6E\x82\x6D", Cur != 1, 0); /* "ON" */
  }
  Config_mes_put(32, y += 20, (uchar *)"\x82\x72\x82\x6E\x82\x74\x82\x6D\x82\x63", Cur != 2, 1); /* "SOUND" */
  if (Snd.Mono != 0) {
    Config_mes_put(178, y, (uchar *)"\x82\x6C\x82\x6E\x82\x6D\x82\x60\x82\x74\x82\x71\x82\x60\x82\x6B", Cur != 2, 0); /* "MONAURAL" */
  } else {
    Config_mes_put(215, y, (uchar *)"\x82\x72\x82\x73\x82\x64\x82\x71\x82\x64\x82\x6E", Cur != 2, 0); /* "STEREO" */
  }
  Config_mes_put(32, y += 20, (uchar *)"\x82\x6C\x82\x6E\x82\x6D\x82\x68\x82\x73\x82\x6E\x82\x71\x81\x40\x82\x73\x82\x74\x82\x6D\x82\x68\x82\x6D\x82\x66", Cur != 3, 1); /* "MONITOR TUNING" */
  Config_mes_put(32, y += 20, (uchar *)"\x82\x71\x82\x64\x82\x72\x82\x64\x82\x73", Cur != 4, 1); /* "RESET" */
  Config_mes_put(32, y += 30, (uchar *)"\x82\x64\x82\x77\x82\x68\x82\x73", Cur != 5, 1); /* "EXIT" */
  Config_bg_disp();
}

void Config_init(void) {
  uchar *pW;

  pW = Config_work;
  Sys_work.Flg |= SYSF_NO_RESET;
  Config_tex_load();
  Config_spr_init();
  pW[0] = 0;
  pW[1] = 0;
  pW[4] = 0;
  pW[5] = 0;
  pW[8] = Main.Bg_mode;
  pW[9] = Main.Scrl_type;
  pW[3] = Main.Vloop;
  pW[0x10] = 0x38;
  pW[0x11] = 0;
  pW[0x15] = 1;
  pW[0xF] = 0;
  Config_eff_set(0, 2, 99, 138, 0);
  Config_eff_set(1, 0, 96, 192, 0);
  Config_eff_set(2, 0, 186, 198, 0);
  Config_eff_set(3, 1, 236, 146, 0);
  Config_eff_set(4, 0, 274, 75, 0);
  Config_eff_set(5, 0, 148, 97, 0);
  Config_eff_set(6, 2, 187, 133, 0);
  Config_eff_set(7, 1, 61, 159, 0);
  Config_eff_set(8, 0, 55, 95, 0);
  Main.Scrl_type = 1;
  Bg_set_mode(1, 0);
  Main.Vloop = 1;
  Pad_rep_set(PADD_UP | PADD_RIGHT | PADD_DOWN | PADD_LEFT, 0x314);
  Snd.Fade_mask = 0x80;
  Snd.Fade_vol = 16383;
  Snd.Fade_step = 0xB00;
  SndAllKeyOffSE();
}

void Config_spr_init(void) {
  SPRT *pS;
  ulong i;
  ulong j;
  SPRT *pC;
  SPRT *pF;
  POLY_FT4 *pP;
  DR_TPAGE *pT;
  long Tp0;
  long Clut0;
  long Clut1;
  long Tp1;

  Clut0 = GetClut(0x100, 0x1FE);
  Clut1 = GetClut(0x100, 0x1FF);
  Tp0 = GetTPage(0, 0, 0x380, 0x100);
  Tp1 = GetTPage(0, 0, 0x3C0, 0x100);
  lbl_805D9380 = Tp1;
  lbl_805D937C = Tp0;
  pS = CFG_W->Spr[0];
  pT = CFG_W->Tp[0];
  pF = CFG_W->Mark[0];
  pC = CFG_W->Cur[0];
  for (i = 0; i < 2; i++) {
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    setXY0(pS, 0, 0);
    setUV0(pS, 0, 0);
    pS->clut = Clut0;
    setWH(pS, 256, 240);
    pS++;
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    setXY0(pS, 256, 0);
    setUV0(pS, 0, 128);
    pS->clut = Clut0;
    setWH(pS, 64, 128);
    pS++;
    SetSprt(pS);
    setRGB0(pS, 128, 128, 128);
    setXY0(pS, 256, 128);
    setUV0(pS, 64, 128);
    pS->clut = Clut0;
    setWH(pS, 64, 112);
    pS++;
    SetDrawTPage(pT, 0, 0, Tp1);
    pT++;
    SetDrawTPage(pT, 0, 0, Tp0);
    pT++;
    SetDrawTPage(&CFG_W->TpFont[i], 0, 0, Tp0);
    lbl_805D9384 = Tp0;
    for (j = 0; j < 4; j++) {
      SetSprt(pF);
      setRGB0(pF, 128, 128, 128);
      pF->clut = Clut1;
      setWH(pF, 14, 14);
      pF++;
    }
    pC = CFG_W->Cur[i];
    SetSprt(pC);
    setRGB0(pC, 128, 128, 128);
    pC->clut = Clut1;
    setWH(pC, 72, 16);
    setXY0(pC, lbl_805D87E0[0], lbl_805D87E0[1]);
    pC++;
    for (j = 0; j < 20; j++) {
      pP = &CFG_W->Eff[j].Poly[i];
      SetPolyFT4(pP);
      SetSemiTrans(pP, 1);
      setRGB0(pP, 128, 128, 128);
      pP->clut = Clut0;
      pP->tpage = Tp0;
    }
    SetTile(&CFG_W->Tile[i]);
    CFG_W->Tile[i].r0 = 8;
    CFG_W->Tile[i].g0 = 8;
    CFG_W->Tile[i].b0 = 8;
    CFG_W->Tile[i].x0 = 0;
    CFG_W->Tile[i].y0 = 36;
    CFG_W->Tile[i].w = 320;
    CFG_W->Tile[i].h = 161;
    SetSemiTrans(&CFG_W->Tile[i], 1);
    SetDrawTPage(&CFG_W->TpTile[i], 0, 0, GetTPage(0, 2, 0, 0));
    j = 0;
    do {
      SetLineF2(&CFG_W->Line[i][j]);
      SetSemiTrans(&CFG_W->Line[i][j], 1);
      CFG_W->Line[i][j].r0 = 0x18;
      CFG_W->Line[i][j].g0 = 0x18;
      CFG_W->Line[i][j].b0 = 0x18;
      CFG_W->Line[i][j].x0 = 0;
      CFG_W->Line[i][j].y0 = (j * 0xA1 + 0x24) * 2;
      CFG_W->Line[i][j].x1 = 640;
      CFG_W->Line[i][j].y1 = (j * 0xA1 + 0x24) * 2;
      j++;
    } while (j < 2);
  }
}

void Config_exit(void) {
  if (G.System_flg & SYS_CONFIG) {
    Main.Bg_chg_flg = 2;
  }
  Tera_tex_clr(0x64);
  Tera_tex_clr(0x65);
  Tera_tex_clr(0x66);
  if (pConfig_tpl != 0) {
    TEXReleasePalette((TEXPalette **)&pConfig_tpl, 0);
  }
  Tera_tex_clr(0x67);
  Tera_tex_clr(0x68);
  Tera_tex_clr(0x69);
  File_load("Bio19/Data_u/Etc2/Core00u.tim", BG_ADR + 0x9EC);
  *(ushort *)&G.Ctpage = Swap16(0x1E);
  Tim_page_load(BG_ADR + 0x9EC);
  Main.Bg_mode = Config_work[8];
  Main.Scrl_type = Config_work[9];
  Main.Vloop = Config_work[3];
  Fade_set(0, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  Snd.Fade_mask = 0x80;
  Snd.Fade_vol = 0;
  Snd.Fade_step = -0xB00;
  D_put_text_select(0);
  D_put_text_flg_on(0x80);
  D_put_text_flg_on(0);
  Sys_work.Flg &= ~SYSF_NO_RESET;
}

void Config_bg_disp(void) {
  SPRT *pS;
  DR_TPAGE *pT;
  uchar *pW;
  ulong *pOt;

  pW = Config_work;
  pS = ((CFG_WORK *)pW)->Spr[G.Cbuf_id];
  pT = ((CFG_WORK *)pW)->Tp[G.Cbuf_id];
  pOt = G.pOt0 + 7;
  Tera_sprt_ft4_set(5, 7, &pS[0], 0xFFFF, 0.0f, pS[0].clut);
  Tera_tpage_set(5, 7, pT);
  Tera_sprt_ft4_set(5, 7, &pS[1], 0xFFFF, 0.0f, pS[1].clut);
  Tera_sprt_ft4_set(5, 7, &pS[2], 0xFFFF, 0.0f, pS[2].clut);
  Tera_tpage_set(5, 7, pT + 1);
  Config_eff_move();
  Config_eff_disp();
}

void Config_tex_load(void) {
  GXT_RECT Rect;
  uchar *p;

  File_load_part("bio19/Data_u/Etc2/optionU.dat", BG_ADR + 0x9EC, 0, Config_part_tbl[1]);
  p = BG_ADR;
  p += 0x9EC;
  setRECT(&Rect, 0x100, 0x1FE, 0x10, 2);
  p += 0x14;
  LoadImage(&Rect, (long)p);
  p += 0x4C;
  setRECT(&Rect, 0x380, 0x100, 0x40, 0x100);
  LoadImage(&Rect, (long)p);
  p += 0x8000;
  p += 0x60;
  Rect.x += 0x40;
  LoadImage(&Rect, (long)p);
}

void Config_key_move(void) {
  if (((char *)Config_work)[1] == 0) {
    if (File_load("bio19/Data_u/Etc2/con0.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x65, BG_ADR + 0x9EC, 1, -0x7FE0);
    if (File_load("bio19/Data_u/Etc2/con1.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x66, BG_ADR + 0x9EC, 1, -0x7FA0);
    if (File_load("bio19/Data_u/Etc2/con_a.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x67, BG_ADR + 0x9EC, 1, -0x7F60);
    if (File_load("bio19/Data_u/Etc2/con_b.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x68, BG_ADR + 0x9EC, 1, -0x7F20);
    if (File_load("bio19/Data_u/Etc2/con_c.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x69, BG_ADR + 0x9EC, 1, -0x7EE0);
    Config_work[0x11] = 0;
    Config_work[6] = 0;
    Config_work[0x12] = G.pad2112[0];
    ((char *)Config_work)[0x13] = Main.Key_idx;
    Config_work[0xA] = Main.Ctrl_flg;
    Config_work[1]++;
    Config_cursor = 0;
    Config_cursor_on = 1;
    lbl_805D9360 = 0;
    Config_yes = 0;
    Config_default_ask = 0;
  }
  switch (Config_default_ask) {
  case 0:
    if (Config_cursor_on == 1) {
      if (G.Padd_trg & PADD_UP) {
        if (Config_cursor != 0) {
          Snd_se_stad(4, 0, 0, 0);
          Config_cursor = 0;
        }
      } else if (G.Padd_trg & PADD_DOWN) {
        if (Config_cursor == 0) {
          Snd_se_stad(4, 0, 0, 0);
          Config_cursor = 1;
        }
      }
    }
    switch (Config_cursor) {
    case 0:
      if (G.Padd_trg & PADD_LEFT) {
        if (((char *)Config_work)[0x13] > 0) {
          Snd_se_stad(4, 0, 0, 0);
          Config_work[0x13]--;
        }
      } else if (G.Padd_trg & PADD_RIGHT) {
        if (((char *)Config_work)[0x13] < 2) {
          Snd_se_stad(4, 0, 0, 0);
          Config_work[0x13]++;
        }
      }
      break;
    case 1:
      if (G.Padd_trg & PADD_LEFT) {
        if ((Config_work[0xA] & 0x40) == 0x40) {
          Snd_se_stad(4, 0, 0, 0);
          Config_work[0xA] &= ~0x40;
        }
      } else if (G.Padd_trg & PADD_RIGHT) {
        if ((Config_work[0xA] & 0x40) != 0x40) {
          Snd_se_stad(4, 0, 0, 0);
          Config_work[0xA] |= 0x40;
        }
      }
      break;
    }
    if (G.Padd_trg & (PADD_X | PADD_Y)) {
      Config_yes = 0;
      Config_default_ask = 1;
    } else if (G.Padd_trg & (PADD_A | PADD_B)) {
      if (G.Padd_trg & PADD_B) {
        Snd_se_stad(5, 0, 0, 0);
      } else {
        Snd_se_stad(6, 0, 0, 0);
        Main.Key_idx = ((char *)Config_work)[0x13];
        Main.Ctrl_flg = Config_work[0xA];
      }
      Config_page_exit();
    }
    break;
  case 1:
    if (G.Padd_trg & PADD_LEFT) {
      if (Config_yes == 0) {
        Snd_se_stad(4, 0, 0, 0);
        Config_yes = 1;
      }
    } else if (G.Padd_trg & PADD_RIGHT) {
      if (Config_yes != 0) {
        Snd_se_stad(4, 0, 0, 0);
        Config_yes = 0;
      }
    }
    if (G.Padd_trg & (PADD_A | PADD_B)) {
      if (Config_yes == 0 || (G.Padd_trg & PADD_B)) {
        Snd_se_stad(5, 0, 0, 0);
      } else {
        Snd_se_stad(6, 0, 0, 0);
        Main.Key_idx = 0;
        Main.Ctrl_flg |= CTRL_AIM_MANUAL;
        ((char *)Config_work)[0x13] = Main.Key_idx;
        Config_work[0xA] = Main.Ctrl_flg;
      }
      D_put_text_select(0);
      D_put_text_flg_on(0x80);
      D_put_text_flg_on(0);
      Config_default_ask = 0;
    }
    break;
  }
}

void Config_key_trans(long n) {
  long Y;
  long X;
  long Type;
  long Rum;
  float uv[8];

  Type = ((char *)Config_work)[0x13];
  Rum = Config_work[0xA] & 0x40;
  X = 64;
  Y = 18;
  uv[0] = 0.0f;
  uv[1] = 0.0f;
  uv[2] = 1.0f;
  uv[3] = 0.0f;
  uv[4] = 1.0f;
  uv[5] = 0.5f;
  uv[6] = 0.0f;
  uv[7] = 0.5f;
  D_put_spr_start(0, 0x65, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(0, Y);
  D_put_spr_size_set(X * 2 + 512, 40);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  uv[0] = 0.0f;
  uv[1] = 0.0f;
  uv[2] = 1.0f;
  uv[3] = 0.0f;
  uv[4] = 1.0f;
  uv[5] = 1.0f;
  uv[6] = 0.0f;
  uv[7] = 1.0f;
  switch (Type) {
  case 0:
    D_put_spr_start(0, 0x67, 7);
    D_put_spr_clut_set(0xA0);
    break;
  case 1:
    D_put_spr_start(0, 0x68, 7);
    D_put_spr_clut_set(0xE0);
    break;
  case 2:
    D_put_spr_start(0, 0x69, 7);
    D_put_spr_clut_set(0x120);
    break;
  }
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(0, Y + 40);
  D_put_spr_size_set(X * 2 + 512, 288);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  uv[0] = 0.0f;
  uv[1] = 0.0f;
  uv[2] = 1.0f;
  uv[3] = 0.0f;
  uv[4] = 1.0f;
  uv[5] = 0.18f;
  uv[6] = 0.0f;
  uv[7] = 0.18f;
  D_put_spr_start(0, 0x66, 9);
  D_put_spr_clut_set(0x60);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(0, Y + 324);
  D_put_spr_size_set(X * 2 + 512, 26);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  uv[0] = 0.0f;
  uv[1] = 0.18f;
  uv[2] = 1.0f;
  uv[3] = 0.18f;
  uv[4] = 1.0f;
  uv[5] = 1.0f;
  uv[6] = 0.0f;
  uv[7] = 1.0f;
  D_put_spr_start(0, 0x66, 8);
  D_put_spr_clut_set(0x60);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(0, Y + 340);
  D_put_spr_size_set(X * 2 + 512, 118);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  D_put_spr_start(0, 0, 0xA);
  D_put_spr_flg_on(0x2024);
  D_put_spr_size_set(164, 32);
  D_put_spr_rgba_set(0xC0);
  if (n != 0) {
    D_put_spr_pos_set(16, Y + 354);
  } else {
    D_put_spr_pos_set(16, Y + 386);
  }
  D_put_spr_end();
  uv[0] = 0.0f;
  uv[1] = 0.6f;
  uv[2] = 0.21875f;
  uv[3] = 0.6f;
  uv[4] = 0.21875f;
  uv[5] = 1.0f;
  uv[6] = 0.0f;
  uv[7] = 1.0f;
  D_put_spr_start(0, 0x65, 9);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(Type * 142 + 207, Y + 354);
  D_put_spr_size_set(142, 32);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  D_put_spr_start(0, 0x65, 9);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  if (Rum == 0) {
    D_put_spr_pos_set(207, Y + 386);
  } else {
    D_put_spr_pos_set(349, Y + 386);
  }
  D_put_spr_size_set(142, 32);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
}

void Config_key_disp(void) {
  if (Config_default_ask == 1) {
    Config_default_put(0, 170, Config_yes);
  }
  Config_key_trans(Config_cursor & 1);
}

void Config_rumble_move(void) {
  long Flg;

  if ((char)Config_work[1] == 0) {
    Config_work[0x11] = 0;
    Config_work[10] = Main.Ctrl_flg;
    Config_work[1]++;
  }
  Flg = (Config_work[10] & 0x80) != 0x80;
  if (!(Config_work[10] & 0x80) && (G.Padd_trg & PADD_RIGHT)) {
    Snd_se_stad(4, 0, 0, 0);
    Config_work[0x11] = 0;
    Config_work[10] |= 0x80;
  }
  if ((Config_work[10] & 0x80) && (G.Padd_trg & PADD_LEFT)) {
    Snd_se_stad(4, 0, 0, 0);
    Config_work[0x11] = 0;
    Config_work[10] &= ~0x80;
  }
  if (Config_work[0x14] == 0) {
    if (G.Key_trg & KEY_CONFIRM) {
      Snd_se_stad(6, 0, 0, 0);
      Main.Ctrl_flg = Config_work[10];
      if (!(Main.Ctrl_flg & CTRL_RUMBLE_OFF)) {
        Rumble_pulse(15, 0);
        Rumble_set(15, 255, 0);
      }
      Config_page_exit();
    }
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(5, 0, 0, 0);
      Config_page_exit();
    }
  }
}

void Config_rumble_disp(void) {
  SPRT *pS;
  uchar *pW;
  DR_TPAGE *pT;
  ulong *pOt;

  Config_mes_put(129, 54, (uchar *)"\x82\x71\x82\x74\x82\x6C\x82\x61\x82\x6B\x82\x64", 0, 0); /* "RUMBLE" */
  Config_mes_put(112, 106, (uchar *)"\x82\x6E\x82\x6D", (Config_work[10] & 0x80) == 0x80, 1); /* "ON" */
  Config_mes_put(152, 106, (uchar *)"\x81\x5E", 0, 0); /* "/" */
  Config_mes_put(180, 106, (uchar *)"\x82\x6E\x82\x65\x82\x65", (Config_work[10] & 0x80) != 0x80, 1); /* "OFF" */
  pW = Config_work;
  pS = ((CFG_WORK *)pW)->Spr[G.Cbuf_id];
  pT = ((CFG_WORK *)pW)->Tp[G.Cbuf_id];
  pOt = G.pOt0 + 7;
  Tera_sprt_ft4_set(5, 7, &pS[0], 0xFFFF, 0.0f, pS[0].clut);
  Tera_tpage_set(5, 7, pT);
  Tera_sprt_ft4_set(5, 7, &pS[1], 0xFFFF, 0.0f, pS[1].clut);
  Tera_sprt_ft4_set(5, 7, &pS[2], 0xFFFF, 0.0f, pS[2].clut);
  Tera_tpage_set(5, 7, pT + 1);
  Config_eff_move();
  Config_eff_disp();
}

#define CFG_S(o) (*(short *)&Config_work[o])
#define CFG_HOLD (*(ushort *)&Config_work[0x16])

void Config_sound_move(void) {
  if (((char *)Config_work)[1] == 0) {
    Config_work[0xB] = Snd.Mono;
    CFG_S(0x1C) = Snd.Bgm_vol;
    CFG_S(0x1E) = Snd.Se_vol;
    CFG_S(0x18) = Snd.Bgm_vol * 100 / 127;
    CFG_S(0x1A) = Snd.Se_vol * 100 / 127;
    CFG_S(0x20) = CFG_S(0x18);
    CFG_S(0x22) = CFG_S(0x1A);
    Config_work[6] = 0;
    Config_work[7] = 0;
    Config_work[0x11] = 0;
    Config_work[1]++;
  }
  if ((G.Padd_trg & PADD_UP) && ((char *)Config_work)[6] == 0) {
    Config_work[6] = 3;
  } else if ((G.Padd_trg & PADD_DOWN) && ((char *)Config_work)[6] == 3) {
    Config_work[6] = 0;
  } else {
    if (G.Padd_rep & PADD_UP) {
      Config_work[6]--;
    }
    if (G.Padd_rep & PADD_DOWN) {
      Config_work[6]++;
    }
    ((char *)Config_work)[6] = ((char *)Config_work)[6] < 0 ? 0 : (((char *)Config_work)[6] > 3 ? 3 : ((char *)Config_work)[6]);
  }
  if (G.Padd_rep & (PADD_UP | PADD_DOWN)) {
    CFG_HOLD = 0;
    Config_work[0xC] = 0;
    Config_se_r_on = Config_se_l_on = Config_bgm_r_on = Config_bgm_l_on = 0;
  }
  if (((char *)Config_work)[7] != ((char *)Config_work)[6]) {
    Config_work[0x11] = 0;
    Snd_se_stad(4, 0, 0, 0);
  }
  Config_work[7] = Config_work[6];
  switch (((char *)Config_work)[6]) {
  case 0:
    if (Config_work[0xB] == 0 && (G.Padd_trg & PADD_RIGHT)) {
      Snd_se_stad(4, 0, 0, 0);
      Config_work[0x11] = 0;
      Config_work[0xB] = 1;
    }
    if (Config_work[0xB] == 1 && (G.Padd_trg & PADD_LEFT)) {
      Snd_se_stad(4, 0, 0, 0);
      Config_work[0x11] = 0;
      Config_work[0xB] = 0;
    }
    break;
  case 1:
    if (G.Padd_rep & (PADD_RIGHT | PADD_LEFT)) {
      CFG_HOLD++;
      if (G.Padd_rep & PADD_RIGHT) {
        CFG_S(0x18) += CFG_HOLD / 6 + 1;
      }
      if (G.Padd_rep & PADD_LEFT) {
        CFG_S(0x18) -= CFG_HOLD / 6 + 1;
      }
      CFG_S(0x18) = CFG_S(0x18) < 0 ? 0 : (CFG_S(0x18) > 100 ? 100 : CFG_S(0x18));
      Snd.Bgm_vol = (CFG_S(0x18) * 127 + 99) / 100;
      SndChangeBGMVolume();
      if (CFG_S(0x20) != CFG_S(0x18)) {
        Snd_se_stad(4, 0, 0, 0);
        if (CFG_S(0x20) > CFG_S(0x18)) {
          Config_bgm_l_on = 1;
        } else {
          Config_bgm_r_on = 1;
        }
        Config_work[0xC] = 2;
      }
      CFG_S(0x20) = CFG_S(0x18);
    }
    if (!(G.Padd & (PADD_RIGHT | PADD_LEFT))) {
      CFG_HOLD = 0;
      Config_work[0xC] = 0;
      Config_se_r_on = Config_se_l_on = Config_bgm_r_on = Config_bgm_l_on = 0;
    }
    break;
  case 2:
    if (G.Padd_rep & (PADD_RIGHT | PADD_LEFT)) {
      CFG_HOLD++;
      if (G.Padd_rep & PADD_RIGHT) {
        CFG_S(0x1A) += CFG_HOLD / 6 + 1;
      }
      if (G.Padd_rep & PADD_LEFT) {
        CFG_S(0x1A) -= CFG_HOLD / 6 + 1;
      }
      CFG_S(0x1A) = CFG_S(0x1A) < 0 ? 0 : (CFG_S(0x1A) > 100 ? 100 : CFG_S(0x1A));
      Snd.Se_vol = (CFG_S(0x1A) * 127 + 99) / 100;
      if (CFG_S(0x22) != CFG_S(0x1A)) {
        Snd_se_stad(4, 0, 0, 0);
        if (CFG_S(0x22) > CFG_S(0x1A)) {
          Config_se_l_on = 1;
        } else {
          Config_se_r_on = 1;
        }
        Config_work[0xC] = 2;
      }
      CFG_S(0x22) = CFG_S(0x1A);
    }
    if (!(G.Padd & (PADD_RIGHT | PADD_LEFT))) {
      CFG_HOLD = 0;
      Config_work[0xC] = 0;
      Config_se_r_on = Config_se_l_on = Config_bgm_r_on = Config_bgm_l_on = 0;
    }
    break;
  case 3:
    if (Config_work[0x14] == 0 && (G.Key_trg & KEY_CONFIRM)) {
      Snd_se_stad(6, 0, 0, 0);
      Snd.Mono = Config_work[0xB];
      if (Snd.Mono != 0) {
        OSSetSoundMode(0);
      } else {
        OSSetSoundMode(1);
      }
      SndOutputMode(Snd.Mono);
      Config_page_exit();
    }
    break;
  }
  if (Sys_work.Flg & SYSF_RESET) {
    Snd.Bgm_vol = CFG_S(0x1C);
    Snd.Se_vol = CFG_S(0x1E);
    SndChangeBGMVolume();
  }
  if (Config_work[0x14] == 0 && (G.Key_trg & KEY_CANCEL)) {
    Snd_se_stad(5, 0, 0, 0);
    Snd.Bgm_vol = CFG_S(0x1C);
    Snd.Se_vol = CFG_S(0x1E);
    SndChangeBGMVolume();
    Config_page_exit();
  }
}

#undef CFG_S
#undef CFG_HOLD
#undef SND_S

void Config_sound_trans(void) {
  SPRT *pS;
  ulong Blink;
  uchar *pW;
  DR_TPAGE *pT;
  ulong *pOt;
  long Hi0;
  long Hi1;
  long Hi2;
  long Hi3;

  Config_mes_put(130, 50, (uchar *)"\x82\x72\x82\x6E\x82\x74\x82\x6D\x82\x63", 0, 0); /* "SOUND" */
  Config_mes_put(44, 80, (uchar *)"\x82\x72\x82\x73\x82\x64\x82\x71\x82\x64\x82\x6E", Config_work[0xB] != 0, ((char *)Config_work)[6] == 0); /* "STEREO" */
  Config_mes_put(180, 80, (uchar *)"\x82\x6C\x82\x6E\x82\x6D\x82\x60\x82\x74\x82\x71\x82\x60\x82\x6B", Config_work[0xB] == 0, ((char *)Config_work)[6] == 0); /* "MONAURAL" */
  if (Config_work[0xC] != 0) {
    Config_work[0xC]--;
    Blink = 1;
  } else {
    Blink = 0;
  }
  Config_mes_put(44, 108, (uchar *)"\x82\x61\x82\x66\x82\x6C\x81\x44\x82\x75\x82\x6E\x82\x6B", ((char *)Config_work)[6] != 1, 1); /* "BGM.VOL" */
  Config_num_put(220, 108, *(short *)&Config_work[0x18]);
  Hi0 = 0;
  if (Config_bgm_l_on != 0 && Blink != 0) {
    Hi0 = 1;
  }
  Config_arrow_put(206, 108, 0, Hi0);
  Hi1 = 0;
  if (Config_bgm_r_on != 0 && Blink != 0) {
    Hi1 = 1;
  }
  Config_arrow_put(262, 108, 1, Hi1);
  Config_mes_put(191, 108, (uchar *)"\x81\x7C", 0, 0); /* "-" */
  Config_mes_put(277, 108, (uchar *)"\x81\x7B", 0, 0); /* "+" */
  Config_mes_put(44, 136, (uchar *)"\x82\x72\x82\x64\x81\x44\x82\x75\x82\x6E\x82\x6B", ((char *)Config_work)[6] != 2, 1); /* "SE.VOL" */
  Config_num_put(220, 136, *(short *)&Config_work[0x1A]);
  Hi2 = 0;
  if (Config_se_l_on != 0 && Blink != 0) {
    Hi2 = 1;
  }
  Config_arrow_put(206, 136, 0, Hi2);
  Hi3 = 0;
  if (Config_se_r_on != 0 && Blink != 0) {
    Hi3 = 1;
  }
  Config_arrow_put(262, 136, 1, Hi3);
  Config_mes_put(191, 136, (uchar *)"\x81\x7C", 0, 0); /* "-" */
  Config_mes_put(277, 136, (uchar *)"\x81\x7B", 0, 0); /* "+" */
  Config_mes_put(44, 176, (uchar *)"\x82\x64\x82\x77\x82\x68\x82\x73", ((char *)Config_work)[6] != 3, 1); /* "EXIT" */
  pW = Config_work;
  pS = ((CFG_WORK *)pW)->Spr[G.Cbuf_id];
  pT = ((CFG_WORK *)pW)->Tp[G.Cbuf_id];
  pOt = G.pOt0 + 7;
  Tera_sprt_ft4_set(5, 7, &pS[0], 0xFFFF, 0.0f, pS[0].clut);
  Tera_tpage_set(5, 7, pT);
  Tera_sprt_ft4_set(5, 7, &pS[1], 0xFFFF, 0.0f, pS[1].clut);
  Tera_sprt_ft4_set(5, 7, &pS[2], 0xFFFF, 0.0f, pS[2].clut);
  Tera_tpage_set(5, 7, pT + 1);
  Config_eff_move();
  Config_eff_disp();
}

void Config_screen_move(void) {
  if (((char *)Config_work)[1] == 0) {
    if (File_load("bio19/Data_u/Etc2/moni1.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x65, BG_ADR + 0x9EC, 1, -0x7FE0);
    TEXGetPalette((TEXPalette **)&pConfig_tpl, "bio19/Data_u/Etc2/moni2.tpl");
    TEXGetGXTexObjFromPalette((TEXPalette *)pConfig_tpl, (GXTexObj *)Config_texobj, 0);
    if (File_load("bio19/Data_u/Etc2/moni3.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x67, BG_ADR + 0x9EC, 1, -0x7F60);
    if (File_load("bio19/Data_u/Etc2/moni4.tim", BG_ADR + 0x9EC) == 0) {
      Config_page_exit();
      return;
    }
    Tera_tex_load(0x68, BG_ADR + 0x9EC, 1, -0x7F20);
    if (G.Option_flg == 0) {
      G.Option_flg = 0x80;
    }
    Config_bright_bak = G.Option_flg;
    Config_work[0x11] = 0;
    Config_work[1]++;
    Config_cursor = 0;
    Config_yes = 0;
    Config_default_ask = 0;
  }
  if (Config_work[0x14] != 0) {
    return;
  }
  switch (Config_cursor) {
  case 0:
    if (Sys_work.Flg & SYSF_RESET) {
      TEXReleasePalette((TEXPalette **)&pConfig_tpl, 0);
      Config_yes = 0;
      Config_default_ask = 0;
      Config_work[0xF] = 1;
      break;
    }
    if (G.Padd_trg & PADD_RIGHT) {
      Snd_se_stad(4, 0, 0, 0);
      Config_cursor = 1;
    }
    if (G.Padd_trg & PADD_B) {
      Snd_se_stad(5, 0, 0, 0);
      G.Option_flg = Config_bright_bak;
      Config_cursor = 0;
      Config_yes = 0;
      Config_default_ask = 0;
      Config_page_exit();
    }
    break;
  case 1:
    if (Sys_work.Flg & SYSF_RESET) {
      TEXReleasePalette((TEXPalette **)&pConfig_tpl, 0);
      Config_yes = 0;
      Config_default_ask = 0;
      Config_work[0xF] = 1;
      break;
    }
    if (G.Padd_trg & PADD_LEFT) {
      Snd_se_stad(4, 0, 0, 0);
      Config_cursor = 0;
    } else if ((G.Padd_trg & PADD_X) || (G.Padd_trg & PADD_Y)) {
      Snd_se_stad(4, 0, 0, 0);
      Config_cursor = 2;
      Config_yes = 0;
      Config_default_ask = 1;
    } else if (G.Padd_trg & PADD_B) {
      Snd_se_stad(5, 0, 0, 0);
      G.Option_flg = Config_bright_bak;
      Config_page_exit();
    } else if (G.Padd_trg & PADD_A) {
      Snd_se_stad(6, 0, 0, 0);
      Config_page_exit();
    } else if (G.Padd_rep & PADD_UP) {
      if (G.Option_flg < 0x94) {
        Snd_se_stad(4, 0, 0, 0);
        G.Option_flg++;
      }
    } else if (G.Padd_rep & PADD_DOWN) {
      if (G.Option_flg > 0x62) {
        Snd_se_stad(4, 0, 0, 0);
        G.Option_flg--;
      }
    }
    break;
  case 2:
    if (Sys_work.Flg & SYSF_RESET) {
      TEXReleasePalette((TEXPalette **)&pConfig_tpl, 0);
      Config_yes = 0;
      Config_default_ask = 0;
      Config_work[0xF] = 1;
    }
    switch (Config_yes) {
    case 0:
      if (G.Padd_trg & PADD_LEFT) {
        Snd_se_stad(4, 0, 0, 0);
        Config_yes = 1;
      } else if (G.Padd_trg & PADD_B) {
        Snd_se_stad(5, 0, 0, 0);
        Config_cursor = 1;
        Config_default_ask = 0;
      } else if (G.Padd_trg & PADD_A) {
        Snd_se_stad(6, 0, 0, 0);
        Config_cursor = 1;
        Config_default_ask = 0;
      }
      break;
    case 1:
      if (G.Padd_trg & PADD_RIGHT) {
        Snd_se_stad(4, 0, 0, 0);
        Config_yes = 0;
      } else if (G.Padd_trg & PADD_B) {
        Snd_se_stad(5, 0, 0, 0);
        Config_cursor = 1;
        Config_default_ask = 0;
      } else if (G.Padd_trg & PADD_A) {
        Snd_se_stad(6, 0, 0, 0);
        G.Option_flg = 0x80;
        Config_cursor = 1;
        Config_default_ask = 0;
      }
      break;
    }
    break;
  }
}

void Config_screen_disp(void) {
  if (Config_default_ask == 1) {
    Config_default_put(0, 170, Config_yes);
  } else {
    D_put_sysfont_free();
  }
  Config_screen_trans(Config_cursor & 3);
}

void Config_moji_conv(char *p) {
  uchar c;

  while ((c = *p) != 0) {
    switch (c) {
      default:
        if (c >= 0x61) {
          *p = c - 0x24;
        } else if (c >= 0x5b) {
          switch (c) {
            case 0x5b:
              *p = 0x39;
              break;
            case 0x5c:
              break;
            case 0x5d:
              *p = 0x37;
              break;
          }
        } else if (c >= 0x41) {
          *p = c - 0x24;
        } else if (c >= 0x3a) {
          switch (c) {
            case 0x3a:
              *p = 0x16;
              break;
            case 0x3b:
              break;
            case 0x3d:
              break;
            case 0x3e:
              *p = 2;
              break;
            case 0x3c:
              *p = 0xb;
              break;
            case 0x3f:
              *p = 0x1b;
              break;
          }
        } else if (c >= 0x30) {
          *p = c - 0x24;
        }
        break;
      case 0x2c:
        *p = 0x18;
        break;
      case 0x2e:
        *p = 1;
        break;
      case 0x28:
        *p = 5;
        break;
      case 0x29:
        *p = 6;
        break;
      case 0x21:
        *p = 0x1a;
        break;
      case 0x20:
        *p = 0;
        break;
      case -0x5b:
        *p = 0x3c;
        break;
      case 0x2d:
        *p = 0x3b;
        break;
      case 0x27:
        *p = 0x3a;
        break;
      case 0x2f:
        *p = 0x38;
        break;
      case 0xa:
        *p = 0xfe;
        p[1] = 0;
        break;
    }
    p++;
  }
}

void Config_default_put(long x, long y, long Flg) {
  D_put_spr_start(2, 0x65, 0xB);
  D_put_spr_flg_on(0x2027);
  D_put_spr_pos_set(0, 0);
  D_put_spr_rgba_set(0xC0);
  D_put_spr_size_set(640, 480);
  D_put_spr_end();
  D_put_text_select(0);
  D_put_text_pos_set(x, y);
  D_put_text_blend_set(0x27);
  D_put_text_flg_on(0x13);
  D_put_text_size_set(28, 28);
  D_put_text_rgb_set(0xFF, 0xFF, 0xFF);
  D_put_text_print("Reverse settings to default?\n");
  D_put_text_flg_and(~2);
  D_put_text_pos_set(236, y + 56);
  if (Flg != 0) {
    D_put_text_rgb_set(0xFF, 0xFF, 0xFF);
  } else {
    D_put_text_rgb_set(0x80, 0x80, 0x80);
  }
  D_put_text_print("Yes\n");
  D_put_text_pos_set(334, y + 56);
  if (Flg != 0) {
    D_put_text_rgb_set(0x80, 0x80, 0x80);
  } else {
    D_put_text_rgb_set(0xFF, 0xFF, 0xFF);
  }
  D_put_text_print("No\n");
  D_put_text_flg_and(~0x11);
  D_put_text_blend_set(0x26);
}

void Config_screen_trans(long n) {
  long X;
  long Y;
  float Frac;
  float uv[8];
  char s[16];

  X = 64;
  Y = 28;
  Frac = 0.03125f;
  uv[0] = 0.0f;
  uv[1] = 0.0f;
  uv[2] = 0.5f;
  uv[3] = 0.0f;
  uv[4] = 0.5f;
  uv[5] = 0.5f;
  uv[6] = 0.0f;
  uv[7] = 0.5f;
  D_put_spr_start(0, 0x65, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(0, Y);
  D_put_spr_size_set(X + 256, 32);
  D_put_spr_uv_set((struct D_UV *)uv);
  if (n != 0) {
    D_put_spr_rgb_set(0x40, 0x40, 0x40);
  }
  D_put_spr_end();
  uv[0] = 0.5f;
  uv[1] = 0.0f;
  uv[2] = 1.0f;
  uv[3] = 0.0f;
  uv[4] = 1.0f;
  uv[5] = 0.5f;
  uv[6] = 0.5f;
  uv[7] = 0.5f;
  D_put_spr_start(0, 0x65, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  D_put_spr_pos_set(320, Y);
  D_put_spr_size_set(X + 256, 32);
  D_put_spr_uv_set((struct D_UV *)uv);
  if (n == 0) {
    D_put_spr_rgb_set(0x40, 0x40, 0x40);
  }
  D_put_spr_end();
  if (n != 0) {
    uv[0] = 0.0f;
    uv[1] = 0.5f;
    uv[2] = Frac;
    uv[3] = 0.5f;
    uv[4] = Frac;
    uv[5] = 1.0f;
    uv[6] = 0.0f;
    uv[7] = 1.0f;
  } else {
    uv[0] = Frac;
    uv[1] = 0.5f;
    uv[2] = 2.0f * Frac;
    uv[3] = 0.5f;
    uv[4] = 2.0f * Frac;
    uv[5] = 1.0f;
    uv[6] = Frac;
    uv[7] = 1.0f;
  }
  D_put_spr_start(0, 0x65, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xB024);
  if (n != 0) {
    D_put_spr_pos_set(X + 236, Y);
  } else {
    D_put_spr_pos_set(X + 260, Y);
  }
  D_put_spr_size_set(16, 32);
  D_put_spr_uv_set((struct D_UV *)uv);
  D_put_spr_end();
  D_put_spr_start(0, 0, 7);
  D_put_spr_flg_on(0xA044);
  D_put_spr_texobj_set(Config_texobj);
  D_put_spr_pos_set(0, Y + 32);
  D_put_spr_size_set(X * 2 + 512, 252);
  D_put_spr_alpha_set(0x60);
  D_put_spr_end();
  D_put_spr_start(0, 0, 7);
  D_put_spr_flg_on(0xA044);
  D_put_spr_texobj_set(Config_texobj);
  D_put_spr_pos_set(0, Y + 32);
  D_put_spr_size_set(X * 2 + 512, 252);
  D_put_spr_end();
  if (n != 0) {
    D_put_spr_start(0, 0x68, 8);
    D_put_spr_clut_set(0xE0);
  } else {
    D_put_spr_start(0, 0x67, 8);
    D_put_spr_clut_set(0xA0);
  }
  D_put_spr_flg_on(0xA024);
  D_put_spr_pos_set(0, Y + 252);
  D_put_spr_size_set(X * 2 + 512, 176);
  D_put_spr_end();
  if (n != 0) {
    sprintf(s, "%03d\n", G.Option_flg - 0x30);
    Config_moji_conv(s);
    Mess_print(16, 154, (uchar *)s, 6);
  }
}

void Config_reset_move(void) {
  if (((char *)Config_work)[1] == 0) {
    Config_work[0xD] = 1;
    Config_work[0xE] = 1;
    Config_work[6] = 0;
    Config_work[7] = 0;
    Config_work[0x11] = 0;
    Config_work[1]++;
  }
  if (G.Padd_trg & PADD_UP) {
    Config_work[6] = 0;
  }
  if (G.Padd_trg & PADD_DOWN) {
    Config_work[6] = 1;
  }
  if (((char *)Config_work)[7] != ((char *)Config_work)[6]) {
    Snd_se_stad(4, 0, 0, 0);
    Config_work[0x11] = 0;
  }
  Config_work[7] = Config_work[6];
  switch (((char *)Config_work)[6]) {
  case 0:
    if (G.Padd_trg & PADD_RIGHT) {
      Config_work[0xD] = 1;
    }
    if (G.Padd_trg & PADD_LEFT) {
      Config_work[0xD] = 0;
    }
    if (Config_work[0xE] != Config_work[0xD]) {
      Snd_se_stad(4, 0, 0, 0);
      Config_work[0x11] = 0;
    }
    Config_work[0xE] = Config_work[0xD];
    if (Config_work[0x14] == 0 && (G.Key_trg & KEY_CONFIRM)) {
      Snd_se_stad(6, 0, 0, 0);
      if (Config_work[0xD] == 0) {
        Config_work[0xF] = 1;
      }
      Config_page_exit();
    }
    break;
  case 1:
    if (Config_work[0x14] == 0 && (G.Key_trg & KEY_CONFIRM)) {
      Snd_se_stad(6, 0, 0, 0);
      Config_page_exit();
    }
    break;
  }
  if (Config_work[0x14] == 0 && (G.Key_trg & KEY_CANCEL)) {
    Snd_se_stad(5, 0, 0, 0);
    Config_page_exit();
  }
}

void Config_reset_disp(void) {
  SPRT *pS;
  uchar *pW;
  DR_TPAGE *pT;
  ulong *pOt;
  long Col0;
  long Col1;

  Config_mes_put(132, 54, (uchar *)"\x82\x71\x82\x64\x82\x72\x82\x64\x82\x73", 0, 0); /* "RESET" */
  Config_mes_put(78, 100, (uchar *)"\x82\x71\x82\x64\x82\x72\x82\x64\x82\x73\x81\x40\x82\x73\x82\x67\x82\x64\x81\x40\x82\x66\x82\x60\x82\x6C\x82\x64\x81\x48", 0, 0); /* "RESET THE GAME?" */
  Col0 = 1;
  if (((char *)Config_work)[6] == 0 && Config_work[0xD] == 0) {
    Col0 = 0;
  }
  Config_mes_put(106, 130, (uchar *)"\x82\x78\x82\x64\x82\x72", Col0, 1); /* "YES" */
  Config_mes_put(152, 130, (uchar *)"\x81\x5E", 0, 0); /* "/" */
  Col1 = 1;
  if (((char *)Config_work)[6] == 0 && Config_work[0xD] == 1) {
    Col1 = 0;
  }
  Config_mes_put(179, 130, (uchar *)"\x82\x6D\x82\x6E", Col1, 1); /* "NO" */
  Config_mes_put(139, 170, (uchar *)"\x82\x64\x82\x77\x82\x68\x82\x73", ((char *)Config_work)[6] != 1, 1); /* "EXIT" */
  pW = Config_work;
  pS = ((CFG_WORK *)pW)->Spr[G.Cbuf_id];
  pT = ((CFG_WORK *)pW)->Tp[G.Cbuf_id];
  pOt = G.pOt0 + 7;
  Tera_sprt_ft4_set(5, 7, &pS[0], 0xFFFF, 0.0f, pS[0].clut);
  Tera_tpage_set(5, 7, pT);
  Tera_sprt_ft4_set(5, 7, &pS[1], 0xFFFF, 0.0f, pS[1].clut);
  Tera_sprt_ft4_set(5, 7, &pS[2], 0xFFFF, 0.0f, pS[2].clut);
  Tera_tpage_set(5, 7, pT + 1);
  Config_eff_move();
  Config_eff_disp();
}

void Config_mes_put(long x, long y, uchar *s, ulong a, ulong b) {
  SPRT *pS;
  long Clut;
  uchar *pTbl;
  ulong i;
  ulong *pOt;

  pS = CFG_W->pFont;
  Clut = 0x7FD0;
  pOt = G.pOt0 + 3;
  while (*s != 0) {
    if (Config_moji_cmp(s, (uchar *)"\x81\x40")) { /* full-width space */
      x += 7;
      s += 2;
      continue;
    }
    pTbl = Config_font_code;
    i = 0;
    while (1) {
      if (Config_moji_cmp(s, pTbl)) {
        break;
      }
      pTbl += 3;
      i++;
    }
    SetSprt(pS);
    SetSemiTrans(pS, 0);
    if (b == 0x80) {
      setRGB0(pS, 32, 32, 32);
    } else if (a != 0 || b == 0) {
      if (a != 0) {
        setRGB0(pS, 56, 56, 56);
      } else {
        setRGB0(pS, 96, 96, 96);
      }
    } else {
      setRGB0(pS, Config_work[0x10], Config_work[0x10], Config_work[0x10]);
    }
    setUV0(pS, (i % 18) * 14, (i / 18) * 14);
    setWH(pS, 14, 14);
    pS->clut = Clut;
    pS->x0 = x -= Config_kern_tbl[i * 2];
    x += Config_kern_tbl[i * 2 + 1];
    pS->y0 = y;
    Tera_sprt_ft4_set(5, 3, pS, 0xFFFF, 5.0f, pS->clut);
    s += 2;
    pS++;
  }
  CFG_W->pFont = pS;
}

void Config_num_put(long x, long y, ulong n) {
  ulong h;
  ulong t;
  uchar s[7] = {0x82, 0x4F, 0x82, 0x4F, 0x82, 0x4F, 0x00};
  uchar sp[3] = {0x81, 0x40, 0x00};

  h = n / 100;
  n = n % 100;
  t = n / 10;
  n = n % 10;
  s[1] += h;
  s[3] += t;
  s[5] += n;
  if (h == 0) {
    s[0] = sp[0];
    s[1] = sp[1];
    if (t == 0) {
      s[2] = sp[0];
      s[3] = sp[1];
    }
  }
  Config_mes_put(x, y, s, 0, 0);
}

long Config_moji_cmp(uchar *pA, uchar *pB) {
  if (pA[1] == pB[1] && pA[0] == pB[0]) {
    return 1;
  }
  return 0;
}

void Config_arrow_put(long x, long y, long a, long b) {
  SPRT *p;

  p = CFG_W->pSpr;
  setXY0(p, x, y);
  switch ((a << 1) | b) {
  case 0:
    setUV0(p, 216, 32);
    break;
  case 1:
    setUV0(p, 230, 32);
    break;
  case 2:
    setUV0(p, 216, 48);
    break;
  case 3:
    setUV0(p, 230, 48);
    break;
  }
  Tera_sprt_ft4_set(5, 3, p, 0xFFFF, 5.0f, p->clut);
  CFG_W->pSpr++;
}

void Config_page_exit(void) {
  Config_work[2] = 0;
  Config_work[1] = 0;
  Config_work[0x14] = 1;
  TEXReleasePalette((TEXPalette **)&pConfig_tpl, 0);
}

void Config_eff_move(void) {
  CFG_EFF *p;
  ulong i;

  p = (CFG_EFF *)&Config_work[0x1614];
  i = 0;
  do {
    if (p->Active != 0) {
      if (p->Time-- == 0) {
        p->pData += 2;
        if (p->pData[0] == 0xFF) {
          p->pData = Config_eff_anim_tbl[p->No];
        }
        p->Cnt = p->pData[0];
        p->Time = p->pData[1] + (Rnd() & 3);
      }
      switch (Rnd() & 3) {
      case 3:
        p->x += Rnd() & 3;
        break;
      case 0:
        p->x -= Rnd() & 3;
        break;
      }
      switch (Rnd() & 3) {
      case 2:
        p->y += Rnd() & 3;
        break;
      case 3:
        p->y -= Rnd() & 3;
        break;
      }
      switch (Rnd() & 3) {
      case 0:
        p->Attr += Rnd() & 3;
        break;
      case 3:
        p->Attr -= Rnd() & 3;
        break;
      }
    }
    p++;
    i++;
  } while (i < 20);
}

void Config_eff_disp(void) {
  long Cb;
  ulong i;
  ulong u;
  ulong v;
  ulong Size;
  ulong Half;
  long x;
  long y;
  POLY_FT4 *pP;
  CFG_EFF *p;
  ulong *pOt;
  MATRIX m;
  SVECTOR Sv[4];

  Cb = G.Cbuf_id;
  p = (CFG_EFF *)&Config_work[0x1614];
  pOt = G.pOt0 + 6;
  Sv[0].vy = 0;
  Sv[1].vy = 0;
  Sv[2].vy = 0;
  Sv[3].vy = 0;
  i = 0;
  do {
    if (p->Active != 0) {
      pP = &p->Poly[Cb];
      x = p->x >> 6;
      y = p->y >> 6;
      m = IDMATRIX;
      RotMatrixY(p->Attr, &m);
      Size = Config_eff_tbl[p->Type][0];
      Half = Size >> 1;
      Sv[0].vx = -Half + 1;
      Sv[0].vz = -Half + 1;
      Sv[1].vx = Half;
      Sv[1].vz = -Half + 1;
      Sv[2].vx = -Half + 1;
      Sv[2].vz = Half;
      Sv[3].vx = Half;
      Sv[3].vz = Half;
      ApplyMatrixSV(&m, &Sv[0], &Sv[0]);
      ApplyMatrixSV(&m, &Sv[1], &Sv[1]);
      ApplyMatrixSV(&m, &Sv[2], &Sv[2]);
      ApplyMatrixSV(&m, &Sv[3], &Sv[3]);
      pP->x0 = Sv[0].vx + x;
      pP->y0 = Sv[0].vz + y;
      pP->x1 = Sv[1].vx + x;
      pP->y1 = Sv[1].vz + y;
      pP->x2 = Sv[2].vx + x;
      pP->y2 = Sv[2].vz + y;
      pP->x3 = Sv[3].vx + x;
      pP->y3 = Sv[3].vz + y;
      u = Config_eff_tbl[p->Type][2] + p->Cnt * Size;
      v = Config_eff_tbl[p->Type][3];
      pP->u0 = u;
      pP->v0 = v;
      pP->u1 = u + Size - 1;
      pP->v1 = v;
      pP->u2 = u;
      pP->v2 = v + Size - 1;
      pP->u3 = u + Size - 1;
      pP->v3 = v + Size - 1;
      Tera_ft4s_set(5, 6, pP, Tera_tpage_tex_no(pP->tpage), 5.0f, pP->clut);
    }
    p++;
    i++;
  } while (i < 20);
}

void Config_eff_set(ulong Type, ulong No, long x, long y, ushort Attr) {
  uchar *pData;
  CFG_EFF *p;
  ulong i;

  pData = Config_eff_anim_tbl[No];
  p = (CFG_EFF *)&Config_work[0x1614];
  i = 0;
  do {
    if (p->Active == 0) {
      p->Active = 1;
      p->Type = Type;
      p->No = No;
      p->x = x << 6;
      p->y = y << 6;
      p->Attr = Attr;
      p->pData = pData;
      p->Cnt = pData[0];
      p->Time = pData[1] + (Rnd() & 3);
      break;
    }
    p++;
    i++;
  } while (i < 20);
}
