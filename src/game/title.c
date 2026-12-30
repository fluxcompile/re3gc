#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "debug_print.h"
#include "game_work.h"
#include "em_work.h"
#include "pad_key.h"
#include "sce.h"
#include "game_data.h"
#include "sys_flg.h"
#include "screens.h"
#include "libgte.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "byteorder.h"
#include "SND.h"
#include "st_work.h"
#include "gearbox.h"
#include "movie.h"
#include "mem_card.h"
#include "pad.h"

typedef struct TITLE_EX_SPR {
  uchar pad0[4];
  uchar r;                  /* 0x04 */
  uchar g;                  /* 0x05 */
  uchar b;                  /* 0x06 */
  uchar pad7;
  short x;                  /* 0x08 */
  short y;                  /* 0x0A */
  uchar padC[0x10 - 0xC];
} TITLE_EX_SPR;

/* One per G.Cbuf_id; the 0x298 blocks start at TITLE_WORK+0x18. */
typedef struct TITLE_EX {
  uchar pad0[0x3C];
  TITLE_EX_SPR Cur;         /* 0x03C */
  uchar pad4C[0x50 - 0x4C];
  SPRT Bg;             /* 0x050 */
  SPRT Menu[4];        /* 0x064 */
  SPRT Item[21];       /* 0x0B4 */
  uchar pad258[0x260 - 0x258];
  DR_TPAGE Tp;              /* 0x260 */
  TITLE_EX_SPR Spr[3];      /* 0x268 */
} TITLE_EX;

typedef struct TITLE_WORK {
  uchar Routine;            /* 0x000 */
  uchar Sub_rtn;            /* 0x001 */
  uchar Sub_rtn2;           /* 0x002 */
  uchar pad3;
  signed char Ex_cur;       /* 0x004 */
  signed char Ex_old;       /* 0x005 */
  uchar pad6[0x9 - 0x6];
  uchar unk9;               /* 0x009 */
  uchar unkA;               /* 0x00A */
  uchar padB;
  uchar Menu_mode;          /* 0x00C */
  uchar Slide_cnt;          /* 0x00D */
  uchar Blink_rgb;          /* 0x00E */
  uchar Blink;              /* 0x00F */
  uchar pad10[0x14 - 0x10];
  short Wait;               /* 0x014 */
  ushort Timer;             /* 0x016 */
  TITLE_EX Ex[2];           /* 0x018 */
} TITLE_WORK;

/* The saved part of G from Game_time (0x77F8) to 0x7F00, copied around the Init tables load. */
typedef struct TITLE_SAVE {
  ulong Game_time;          /* 0x000 */
  uchar pad4[0x1C - 0x4];
  uchar Key_idx;            /* 0x01C */
  uchar pad1d[0x59C - 0x1D];
  uchar Se_vol;             /* 0x59C */
  uchar Bgm_vol;            /* 0x59D */
  uchar Mono;               /* 0x59E */
  uchar pad59f[0x6D8 - 0x59F];
  uchar Option_flg;         /* 0x6D8 */
  uchar pad6d9[0x708 - 0x6D9];
} TITLE_SAVE;

/* A recorded demo, Pdemo0X.dat (Game.Tbl): G from Game_time (0x708 bytes, which Pdemo_set copies in), where the
   demo starts, and its pad bits. Swapped field by field. */
typedef struct TITLE_INIT {
  ulong Game_time;          /* 0x000 */
  ulong Status_flg;         /* 0x004 */
  ulong Bonus_flg;          /* 0x008 */
  short Pl_dir;             /* 0x00C */
  short Pl_pos_x;           /* 0x00E */
  short Pl_pos_y;           /* 0x010 */
  short Pl_pos_z;           /* 0x012 */
  short Pl_life;            /* 0x014 */
  ushort Clear_cnt;         /* 0x016 */
  uchar Save_cnt;           /* 0x018 */
  uchar Pl_id;              /* 0x019 */
  uchar Pl_poison;          /* 0x01A */
  uchar Save_area;          /* 0x01B */
  uchar Key_idx;            /* 0x01C */
  uchar Ctrl_flg;           /* 0x01D */
  short F_atari;            /* 0x01E */
  short U_atari;            /* 0x020 */
  short Use_id;             /* 0x022 */
  short Get_id;             /* 0x024 */
  short Sce_work[0x8];      /* 0x026 */
  short DSce_work[0x4];     /* 0x036 */
  short Sce_tmp_work[0x8];  /* 0x03E */
  short Stage_no;           /* 0x04E */
  short Room_no;            /* 0x050 */
  short Cut_no;             /* 0x052 */
  short Room_no_old;        /* 0x054 */
  short Cut_no_old;         /* 0x056 */
  short Select;             /* 0x058 */
  short Sce_random;         /* 0x05A */
  short Hit_room;           /* 0x05C */
  short Change_player;      /* 0x05E */
  ushort Partner_status_flg; /* 0x060 */
  short Partner_life;       /* 0x062 */
  ushort Tuiseki_type;      /* 0x064 */
  short Tuiseki_life;       /* 0x066 */
  short Scr_ofs;            /* 0x068 */
  short Elapsed_sec;        /* 0x06A */
  ushort Tuiseki_no;        /* 0x06C */
  ushort Dodge_cnt;         /* 0x06E */
  short Time_limit;         /* 0x070 */
  short Room_chk_st;        /* 0x072 */
  short Pl_id_bak;          /* 0x074 */
  uchar pad76[0x2];
  ulong Scenario_flg[0x8];  /* 0x078 */
  ulong Room_flg[0x2];      /* 0x098 */
  ulong Enemy_flg[0x8];     /* 0x0A0 */
  ulong Enemy_flg2[0x8];    /* 0x0C0 */
  ulong Item_flg[0x8];         /* 0x0E0 */
  ulong Item_flg2[0x8];        /* 0x100 */
  ulong Item_c_flg[0x1];      /* 0x120 */
  ulong Psp_flg[0x20];      /* 0x124 */
  ulong Key_flg[0x2];       /* 0x1A4 */
  ulong Sca_flg[0x2];       /* 0x1AC */
  ulong Map_flg[0x12];      /* 0x1B4 */
  ulong Map_i_flg[0x1];     /* 0x1FC */
  ulong Map_o_flg[0x1];        /* 0x200 */
  ulong File_flg[0x1];        /* 0x204 */
  ulong File_cnt;             /* 0x208 */
  ITEM_LIST Item_list[2];   /* 0x20C */
  ulong pItem;              /* 0x48C */
  ulong Item_list_no;       /* 0x490 */
  ushort Bgm_tbl[0x84];     /* 0x494 */
  uchar Se_vol;             /* 0x59C */
  uchar Bgm_vol;            /* 0x59D */
  uchar Mono;               /* 0x59E */
  uchar pad59F;
  ulong Tuiseki_free[0xC];  /* 0x5A0 */
  DROP_REC Drop_rec[8];     /* 0x5D0 */
  ulong nDrop_rec;             /* 0x630 */
  ushort Room_hist[0x8];    /* 0x634 */
  ulong pad644[0x8];        /* 0x644 */
  ulong Rnd_flg[0x8];       /* 0x664 */
  ulong Rnd_flg2[0x8];      /* 0x684 */
  ulong Cure_cnt;           /* 0x6A4 */
  ulong Best_time[0x3];     /* 0x6A8 */
  uchar Best_grade[0x3];    /* 0x6B4 */
  uchar pad6B7;
  ulong Best_reward[0x3];   /* 0x6B8 */
  ulong Total_money;        /* 0x6C4 */
  ulong Life_bonus_flg;      /* 0x6C8 */
  ulong Rdt_a_flg;           /* 0x6CC */
  ulong pad6D0;             /* 0x6D0 */
  ulong Jill_costume;             /* 0x6D4 */
  uchar Option_flg;         /* 0x6D8 */
  uchar pad6D9[0x3];
  ulong pad6DC[0xB];        /* 0x6DC */
  short Pdemo_pos_x;        /* 0x708 */
  short Pdemo_pos_y;        /* 0x70A */
  short Pdemo_pos_z;        /* 0x70C */
  short Pdemo_dir_y;        /* 0x70E */
  short Pdemo_life;         /* 0x710 */
  uchar Pdemo_pl_id;        /* 0x712 */
  uchar Pdemo_key_idx;      /* 0x713 */
  ulong Pdemo_random;       /* 0x714, put in Random when the demo starts */
  short Pdemo_sce_random;   /* 0x718, put in G.Sce_random */
  ushort Pdemo_len;         /* 0x71A */
  ushort Pdemo_pad[0x384];  /* 0x71C */
} TITLE_INIT;

#define TITLE_BUF ((uchar *)((ulong)Free_work_buf + 0x110000))

/* Title screen: Capcom logo, title menu and the extra-game title. */

void Title_work_clr(void);
void Title(void);
void Capcom_logo(TITLE_WORK *);
void Title_init(TITLE_WORK *);
void Moji_set_work(TITLE_WORK *);
void Title_spr_set(SPRT *s, long c, long x, long y, long u, long v, long w, long h);
void Title_main(TITLE_WORK *tw);
void Title_main_wait(TITLE_WORK *tw);
void Title_spr_disp(TITLE_WORK *tw);
void Title_spr_put(TITLE_WORK *tw);
void Title_spr_put_ex(TITLE_WORK *tw);
void Title_exit(TITLE_WORK *);
void Title_main_select(TITLE_WORK *tw);
void Title_sel_menu(TITLE_WORK *tw);
void Title_sel_menu_cur(TITLE_WORK *tw);
void Title_sel_menu_cur_ex(TITLE_WORK *tw);
void Title_sel_mode(TITLE_WORK *);
void Title_main_game(TITLE_WORK *);
void Title_sel_null3();
void Title_sel_arrange(TITLE_WORK *);
void Title_main_option(TITLE_WORK *);
void Title_main_reset(TITLE_WORK *);
void Title_main_load(TITLE_WORK *);
void Title_sel_null8();
void Title_main_back(TITLE_WORK *);
void Title_ex_init(TITLE_WORK *);
void Title_ex_main(TITLE_WORK *);
void Title_ex_disp(TITLE_WORK *);
void Title_u_load(void);
void Capcom_tim_load(void);
void Title_tim_trans(void);
void Title_init_tbl_load(TITLE_INIT *p);

char Pdemo_file_name[3][0x1E] = {
    "bio19/Data/Etc/Pdemo00.dat",
    "bio19/Data/Etc/Pdemo01.dat",
    "bio19/Data/Etc/Pdemo02.dat",
};

void (*Title_rtn_tbl[5])() = {Capcom_logo, Title_init, Title_main, Title_main_select, Title_exit};

TITLE_WORK Ti;

void Title_work_clr(void) {
  memset(&Ti, 0, sizeof(Ti));
}

void Title(void) {
  Pad_rep_set(PADD_UP | PADD_DOWN, 0x20a);
  *(ulong *)&Ti.Routine = 0;
  Ti.Timer = 300;
  Main.Vloop = 1;
  while (1) {
    Title_rtn_tbl[Ti.Routine](&Ti);
    Task_sleep(1);
  }
}

void Capcom_logo(TITLE_WORK *tw) {
  ulong Step;
  ulong Wait;

  DPRINTF("--- Capcom_logo ---\n");
  Main.Warning_flg = 2;
  Task_sleep(1);
  Step = 0;
  if (G.System_flg & SYS_LOGO) {
    while (Main.Warning_flg != 0) {
      Task_sleep(1);
    }
    Card_boot_ck();
    while (1) {
      switch (Step) {
      case 0:
        Snd.Rev_req = 2;
        Capcom_tim_load();
        Bg_set_mode(1, Swap32(0));
        Fade_set(0, 0, 2, 1, 0, 0xFFFFFF, 30);
        Step++;
        break;
      case 1:
        if (Fade_status(0) & 4) {
          Step++;
        }
        break;
      case 2:
        Bg_set_mode(2, 0);
        Fade_set(0, 0, 0, 1, 0xFFFFFF, 0, 30);
        Step++;
      case 3:
        if (Fade_status(0) == 0) {
          Step++;
        }
        break;
      case 4:
        Title_u_load();
        Wait = 0x78;
        Step++;
      case 5:
        if (Wait-- == 0) {
          Step++;
        }
        break;
      case 6:
        Fade_set(0, 0, 2, 1, 0, 0xFFFFFF, 30);
        Step++;
      case 7:
        if (Fade_status(0) & 4) {
          Step++;
        }
        break;
      case 8:
        Bg_set_mode(1, Swap32(0));
        Fade_set(0, 0, 0, 1, 0xFFFFFF, 0, 30);
        Step++;
      case 9:
        if (Fade_status(0) == 0) {
          Step++;
        }
        break;
      }
      if (Step == 10) {
        break;
      }
      if (G.Padd_trg & PADD_START) {
        Bg_set_mode(1, Swap32(0));
        Fade_off(0);
        Task_sleep(2);
        if (Step < 5) {
          Title_u_load();
        }
        break;
      }
      Task_sleep(1);
    }
  } else {
    Bg_set_mode(1, Swap32(0));
    Title_u_load();
  }
  if (!(G.System_flg & SYS_MERCENARIES)) {
    Esp_kill2(0xC);
    while (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
    }
  }
  Main.Scrl_type = 1;
  Fade_set(1, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  tw->Routine = 1;
}

void Title_init(TITLE_WORK *tw) {
  long size;

  Main.Vloop = 1;
  Fade_set(1, 1, 2, 2, 0xffffff, 0xffffff, 1);
  SndAllPop();
  if (!(G.System_flg & SYS_MERCENARIES)) {
    Snd_bank_load(0, 1, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
  } else {
    Snd_bank_load(0, 0xb, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
  }
  File_load("bio19/sound/bgm/main38.bgm", WORK_TOP - 0x2c00);
  Snd_seq_adrs_set(0, 0x38, WORK_TOP - 0x2c00);
  size = File_load("bio19/sound/bgm/main38.vb", (void *)Snd_vb_buf);
  Snd_vb_trans(5, size, Snd_vb_buf);
  Misc_BgmFileRead("bio19/data/sound/main38.bgm", 0);
  SndSyncLoadBGM();
  DPRINTF("--- SndSyncLoadBGM ---\n");
  Main.Scrl_type = 1;
  Bg_set_mode(1, Swap32(0));
  tw->Timer = 900;
  *(ulong *)tw = Swap32(2);
  Moji_set_work(tw);
  tw->Blink = 0;
  tw->Blink_rgb = Sin8_tbl[tw->Blink] / 3 + 0x80;
  if (G.System_flg & SYS_MERCENARIES) {
    tw->Ex_cur = 0;
    tw->Ex_old = 0;
  } else {
    tw->Ex_cur = 1;
    tw->Ex_old = 1;
  }
  Title_tim_trans();
  Bg_set_mode(2, 0);
}

void Moji_set_work(TITLE_WORK *tw) {
  TITLE_EX *e;
  ulong i;
  DR_TPAGE *p;

  i = 0;
  e = &tw->Ex[0];
  do {
    Title_spr_set(&e->Bg, 128, 45, 213, 0, 160, 234, 16);
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_set(&e->Item[20], 64, 24, 192, 0, 208, 70, 12);
      e->Item[20].g0 = 0x80;
      Title_spr_set(&e->Item[4], 128, 64, 192, 0, 176, 64, 12);
      Title_spr_set(&e->Item[5], 128, 112, 192, 64, 176, 64, 12);
      Title_spr_set(&e->Item[6], 128, 160, 192, 128, 176, 64, 12);
      Title_spr_set(&e->Item[7], 128, 208, 192, 192, 176, 64, 12);
      Title_spr_set(&e->Item[8], 128, 64, 204, 0, 192, 64, 12);
      Title_spr_set(&e->Item[9], 128, 112, 204, 64, 192, 64, 12);
      Title_spr_set(&e->Item[10], 128, 160, 204, 128, 192, 64, 12);
      Title_spr_set(&e->Item[11], 128, 208, 204, 192, 192, 64, 12);
      Title_spr_set(&e->Item[12], 0, 65, 193, 0, 176, 64, 12);
      Title_spr_set(&e->Item[13], 0, 113, 193, 64, 176, 64, 12);
      Title_spr_set(&e->Item[14], 0, 161, 193, 128, 176, 64, 12);
      Title_spr_set(&e->Item[15], 0, 209, 193, 192, 176, 64, 12);
      Title_spr_set(&e->Item[16], 0, 65, 205, 0, 192, 64, 12);
      Title_spr_set(&e->Item[17], 0, 113, 205, 64, 192, 64, 12);
      Title_spr_set(&e->Item[18], 0, 161, 205, 128, 192, 64, 12);
      Title_spr_set(&e->Item[19], 0, 209, 205, 192, 192, 64, 12);
      Title_spr_set(&e->Menu[0], 128, 133, 140, 0, 144, 54, 12);
      Title_spr_set(&e->Item[0], 0, 134, 141, 0, 144, 54, 12);
      Title_spr_set(&e->Menu[1], 128, 143, 158, 64, 144, 34, 12);
      Title_spr_set(&e->Item[1], 0, 144, 159, 64, 144, 34, 12);
      Title_spr_set(&e->Menu[2], 128, 139, 176, 128, 104, 40, 12);
      Title_spr_set(&e->Item[2], 0, 140, 177, 128, 104, 40, 12);
      Title_spr_set(&e->Menu[3], 128, 149, 194, 104, 144, 22, 12);
      Title_spr_set(&e->Item[3], 0, 150, 195, 104, 144, 22, 12);
    } else {
      Title_spr_set(&e->Menu[0], 128, 68, 193, 0, 104, 48, 12);
      Title_spr_set(&e->Menu[1], 128, 132, 193, 64, 104, 50, 12);
      Title_spr_set(&e->Menu[2], 128, 196, 193, 128, 104, 40, 12);
      Title_spr_set(&e->Menu[3], 128, 76, 156, 0, 0, 168, 12);
      Title_spr_set(&e->Item[0], 128, 80, 193, 0, 128, 60, 12);
      Title_spr_set(&e->Item[1], 128, 180, 193, 64, 128, 62, 12);
      Title_spr_set(&e->Item[2], 128, 80, 193, 56, 176, 56, 12);
      Title_spr_set(&e->Item[3], 128, 180, 193, 0, 176, 54, 12);
    }
    p = &e->Tp;
    SetDrawTPage(p, 0, 0, GetTPage(0, 0, 0x140, 0));
    e++;
    i++;
  } while (i < 2);
}

void Title_spr_set(SPRT *s, long c, long x, long y, long u, long v, long w, long h) {
  memset(s, 0, sizeof(SPRT));
  *(ulong *)&s->r0 = Swap32(c << 16 | (c | c << 8));
  s->clut = 0x7fc0;
  s->x0 = x;
  s->y0 = y;
  s->u0 = u;
  s->v0 = v;
  s->w = w;
  s->h = h;
}

void Title_main(TITLE_WORK *tw) {
  Title_main_wait(tw);
  Title_spr_disp(&Ti);
}

void Title_main_wait(TITLE_WORK *tw) {
  switch (tw->Sub_rtn) {
  case 0:
    tw->Wait = 0xa0;
    tw->Menu_mode = 0;
    tw->Sub_rtn++;
  case 1:
    tw->Wait -= 0x1e;
    if (tw->Wait < 0) {
      Fade_set(0, 0, 0, 1, 0, 0xffffff, 5);
      tw->Wait = 0;
      tw->Sub_rtn++;
    }
    break;
  case 2:
    if (Fade_status(0) != 0) {
      break;
    }
    Fade_set(1, 1, 0, 2, 0xffffff, 0, 60);
    tw->Sub_rtn++;
  case 3:
    if (Fade_status(1) != 0) {
      break;
    }
    tw->Menu_mode = 1;
    tw->unk9 = 1;
    tw->unkA = 0;
    tw->Sub_rtn++;
    *(ulong *)tw = Swap32(3);
    break;
  }
}

void Title_spr_disp(TITLE_WORK *tw) {
  if (G.System_flg & SYS_MERCENARIES) {
    Title_spr_put_ex(tw);
  } else {
    Title_spr_put(tw);
  }
}

void Title_spr_put(TITLE_WORK *tw) {
  long c;
  long a;
  long b;
  TITLE_EX *e;

  e = &tw->Ex[G.Cbuf_id];
  if (tw->Menu_mode) {
    c = tw->Blink_rgb;
    switch (tw->Menu_mode) {
    case 2:
      a = 6;
      b = 7;
      break;
    case 3:
      a = 4;
      b = 5;
      break;
    }
    switch (tw->Sub_rtn2) {
    case 0:
      e->Menu[0].code = 0;
      e->Menu[1].code = 0;
      e->Menu[2].code = 0;
      SetSemiTrans(&e->Menu[0], tw->Ex_cur != 0);
      SetSemiTrans(&e->Menu[1], tw->Ex_cur != 1);
      SetSemiTrans(&e->Menu[2], tw->Ex_cur != 2);
      e->Menu[0].r0 = 0x80;
      e->Menu[0].g0 = 0x80;
      e->Menu[0].b0 = 0x80;
      e->Menu[1].r0 = 0x80;
      e->Menu[1].g0 = 0x80;
      e->Menu[1].b0 = 0x80;
      e->Menu[2].r0 = 0x80;
      e->Menu[2].g0 = 0x80;
      e->Menu[2].b0 = 0x80;
      if (tw->Ex_cur == 0) {
        e->Menu[0].r0 = c;
        e->Menu[0].g0 = c;
        e->Menu[0].b0 = c;
      }
      if (tw->Ex_cur == 1) {
        e->Menu[1].r0 = c;
        e->Menu[1].g0 = c;
        e->Menu[1].b0 = c;
      }
      if (tw->Ex_cur == 2) {
        e->Menu[2].r0 = c;
        e->Menu[2].g0 = c;
        e->Menu[2].b0 = c;
      }
      e->Menu[0].code = e->Menu[0].code == 0 ? 0xFF : 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[0], 10.0f, 0, 1.0f, 0x18, e->Menu[0].clut);
      e->Menu[1].code = e->Menu[1].code == 0 ? 0xFF : 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[1], 10.0f, 0, 1.0f, 0x18, e->Menu[1].clut);
      e->Menu[2].code = e->Menu[2].code == 0 ? 0xFF : 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[2], 10.0f, 0, 1.0f, 0x18, e->Menu[2].clut);
      break;
    case 1:
      tw->Sub_rtn2++;
      tw->Slide_cnt = 5;
    case 2:
      e->Menu[0].code = 0;
      e->Menu[1].code = 0;
      e->Menu[2].code = 0;
      SetSemiTrans(&e->Menu[0], 1);
      SetSemiTrans(&e->Menu[1], 1);
      SetSemiTrans(&e->Menu[2], 1);
      c = tw->Slide_cnt * 128 / 5;
      e->Menu[0].r0 = c;
      e->Menu[0].g0 = c;
      e->Menu[0].b0 = c;
      e->Menu[1].r0 = c;
      e->Menu[1].g0 = c;
      e->Menu[1].b0 = c;
      e->Menu[2].r0 = c;
      e->Menu[2].g0 = c;
      e->Menu[2].b0 = c;
      e->Menu[0].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[0], 10.0f, 0, 1.0f, 0x18, e->Menu[0].clut);
      e->Menu[1].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[1], 10.0f, 0, 1.0f, 0x18, e->Menu[1].clut);
      e->Menu[2].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[2], 10.0f, 0, 1.0f, 0x18, e->Menu[2].clut);
      tw->Slide_cnt--;
      if (tw->Slide_cnt == 0) {
        tw->Sub_rtn2++;
      }
      break;
    case 3:
      tw->Sub_rtn2++;
      tw->Slide_cnt = 0;
    case 4:
      tw->Slide_cnt++;
      if (tw->Slide_cnt == 5) {
        tw->Sub_rtn2++;
      }
      SetSemiTrans(&e->Menu[a], 1);
      SetSemiTrans(&e->Menu[b], 1);
      c = tw->Slide_cnt * 128 / 5;
      e->Menu[a].r0 = c;
      e->Menu[a].g0 = c;
      e->Menu[a].b0 = c;
      e->Menu[b].r0 = c;
      e->Menu[b].g0 = c;
      e->Menu[b].b0 = c;
      e->Menu[a].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[a], 10.0f, 0, 1.0f, 0x18, e->Menu[a].clut);
      e->Menu[b].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[b], 10.0f, 0, 1.0f, 0x18, e->Menu[b].clut);
      break;
    case 5:
      e->Menu[a].code = 0;
      e->Menu[b].code = 0;
      SetSemiTrans(&e->Menu[a], tw->Ex_cur != 0);
      SetSemiTrans(&e->Menu[b], tw->Ex_cur != 1);
      e->Menu[a].r0 = 0x80;
      e->Menu[a].g0 = 0x80;
      e->Menu[a].b0 = 0x80;
      e->Menu[b].r0 = 0x80;
      e->Menu[b].g0 = 0x80;
      e->Menu[b].b0 = 0x80;
      if (tw->Ex_cur == 0) {
        e->Menu[a].r0 = c;
        e->Menu[a].g0 = c;
        e->Menu[a].b0 = c;
      }
      if (tw->Ex_cur == 1) {
        e->Menu[b].r0 = c;
        e->Menu[b].g0 = c;
        e->Menu[b].b0 = c;
      }
      e->Menu[a].code = e->Menu[a].code == 0 ? 0xFF : 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[a], 10.0f, 0, 1.0f, 0x18, e->Menu[a].clut);
      e->Menu[b].code = e->Menu[b].code == 0 ? 0xFF : 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[b], 10.0f, 0, 1.0f, 0x18, e->Menu[b].clut);
      break;
    case 6:
      tw->Sub_rtn2++;
      tw->Slide_cnt = 5;
    case 7:
      SetSemiTrans(&e->Menu[a], 1);
      SetSemiTrans(&e->Menu[b], 1);
      c = tw->Slide_cnt * 128 / 5;
      e->Menu[a].r0 = c;
      e->Menu[a].g0 = c;
      e->Menu[a].b0 = c;
      e->Menu[b].r0 = c;
      e->Menu[b].g0 = c;
      e->Menu[b].b0 = c;
      e->Menu[a].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[a], 10.0f, 0, 1.0f, 0x18, e->Menu[a].clut);
      e->Menu[b].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[b], 10.0f, 0, 1.0f, 0x18, e->Menu[b].clut);
      tw->Slide_cnt--;
      if (tw->Slide_cnt == 0) {
        tw->Sub_rtn2++;
      }
      break;
    case 8:
      tw->Sub_rtn2++;
      tw->Slide_cnt = 0;
    case 9:
      tw->Slide_cnt++;
      if (tw->Slide_cnt == 5) {
        tw->Sub_rtn2 = 0;
      }
      SetSemiTrans(&e->Menu[0], 1);
      SetSemiTrans(&e->Menu[1], 1);
      SetSemiTrans(&e->Menu[2], 1);
      c = tw->Slide_cnt * 128 / 5;
      e->Menu[0].r0 = c;
      e->Menu[0].g0 = c;
      e->Menu[0].b0 = c;
      e->Menu[1].r0 = c;
      e->Menu[1].g0 = c;
      e->Menu[1].b0 = c;
      e->Menu[2].r0 = c;
      e->Menu[2].g0 = c;
      e->Menu[2].b0 = c;
      e->Menu[0].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[0], 10.0f, 0, 1.0f, 0x18, e->Menu[0].clut);
      e->Menu[1].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[1], 10.0f, 0, 1.0f, 0x18, e->Menu[1].clut);
      e->Menu[2].code = 0x80;
      Tera_sprt_set(5, 0x19, &e->Menu[2], 10.0f, 0, 1.0f, 0x18, e->Menu[2].clut);
      break;
    }
    e->Bg.code = 0xFF;
    Tera_sprt_set(5, 0x19, (SPRT *)&e->Bg, 10.0f, 0, 1.0f, 0x18, e->Bg.clut);
  }
}

void Title_spr_put_ex(TITLE_WORK *tw) {
  TITLE_EX *e;
  long c;

  c = tw->Blink_rgb;
  e = &tw->Ex[G.Cbuf_id];
  SetSemiTrans(&e->Menu[0], 0);
  e->Menu[0].code = 0;
  SetSemiTrans(&e->Menu[1], 0);
  e->Menu[1].code = 0;
  SetSemiTrans(&e->Menu[2], 0);
  e->Menu[2].code = 0;
  SetSemiTrans(&e->Menu[3], 0);
  e->Menu[3].code = 0;
  e->Menu[0].r0 = 0x40;
  e->Menu[0].g0 = 0x40;
  e->Menu[0].b0 = 0x40;
  e->Menu[1].r0 = 0x40;
  e->Menu[1].g0 = 0x40;
  e->Menu[1].b0 = 0x40;
  e->Menu[2].r0 = 0x40;
  e->Menu[2].g0 = 0x40;
  e->Menu[2].b0 = 0x40;
  e->Menu[3].r0 = 0x40;
  e->Menu[3].g0 = 0x40;
  e->Menu[3].b0 = 0x40;
  if (tw->Ex_cur == 0) {
    e->Menu[0].r0 = c;
    e->Menu[0].g0 = c;
    e->Menu[0].b0 = c;
  }
  if (tw->Ex_cur == 1) {
    e->Menu[1].r0 = c;
    e->Menu[1].g0 = c;
    e->Menu[1].b0 = c;
  }
  if (tw->Ex_cur == 2) {
    e->Menu[2].r0 = c;
    e->Menu[2].g0 = c;
    e->Menu[2].b0 = c;
  }
  if (tw->Ex_cur == 3) {
    e->Menu[3].r0 = c;
    e->Menu[3].g0 = c;
    e->Menu[3].b0 = c;
  }
  if (tw->Menu_mode) {
    e->Menu[0].code = e->Menu[0].code == 0 ? 0xff : 0x80;
    Tera_sprt_set(5, 0x19, &e->Menu[0], 10.0f, 0, 1.0f, 0x18, e->Menu[0].clut);
    e->Menu[1].code = e->Menu[1].code == 0 ? 0xff : 0x80;
    Tera_sprt_set(5, 0x19, &e->Menu[1], 10.0f, 0, 1.0f, 0x18, e->Menu[1].clut);
    e->Menu[2].code = e->Menu[2].code == 0 ? 0xff : 0x80;
    Tera_sprt_set(5, 0x19, &e->Menu[2], 10.0f, 0, 1.0f, 0x18, e->Menu[2].clut);
    e->Menu[3].code = e->Menu[3].code == 0 ? 0xff : 0x80;
    Tera_sprt_set(5, 0x19, &e->Menu[3], 10.0f, 0, 1.0f, 0x18, e->Menu[3].clut);
  }
}

void Title_exit(TITLE_WORK *tw) {
  DPRINTF("=== Game_entrance ===\n");
  switch (PL->Id) {
  case 0:
  case 1:
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
  case 7:
    Snd_bank_load(0, 2, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
    break;
  case PL_CARLOS:
    Snd_bank_load(0, 8, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
    break;
  case PL_MIKHAIL:
    Snd_bank_load(0, 9, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
    break;
  case PL_NICHOLAI:
    Snd_bank_load(0, 10, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
    break;
  }
  Task_chain(Game_loop);
}

void (*Title_main_tbl[12])(TITLE_WORK *tw) = {Title_sel_menu, Title_main_game, Title_sel_mode, Title_sel_null3, Title_sel_arrange, Title_main_option, Title_main_reset, Title_main_load, Title_sel_null8, Title_main_back, Title_ex_init, Title_ex_main};

void Title_main_select(TITLE_WORK *tw) {
  tw->Blink += 4;
  tw->Blink_rgb = Sin8_tbl[tw->Blink] / 3 + 0x55;
  Title_main_tbl[tw->Sub_rtn](tw);
  if (G.System_flg & SYS_MERCENARIES) {
    Title_spr_put_ex(&Ti);
  } else {
    Title_spr_put(&Ti);
  }
}

void Title_sel_menu(TITLE_WORK *tw) {
  if (G.System_flg & SYS_MERCENARIES) {
    Title_sel_menu_cur_ex(tw);
  } else {
    Title_sel_menu_cur(tw);
  }
}

void Title_sel_menu_cur(TITLE_WORK *tw) {
  if (tw->Timer-- == 0) {
    tw->Sub_rtn = 10;
    return;
  }
  if (G.Padd_trg & PADD_RIGHT) {
    tw->Ex_cur++;
  }
  if (G.Padd_trg & PADD_LEFT) {
    tw->Ex_cur--;
  }
  if (tw->Ex_cur > 2) {
    tw->Ex_cur = 0;
  }
  if (tw->Ex_cur < 0) {
    tw->Ex_cur = 2;
  }
  if (tw->Ex_cur != tw->Ex_old) {
    tw->Timer = 900;
    tw->Blink = 0;
    Snd_se_stad(4, 0, 0, 0);
  }
  tw->Ex_old = tw->Ex_cur;
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    tw->Blink = 0;
    switch (tw->Ex_cur) {
    case 0:
      tw->Sub_rtn = 1;
      tw->Sub_rtn2 = 1;
      tw->Menu_mode = 2;
      tw->Ex_old = tw->Ex_cur = 0;
      Snd_se_stad(6, 0, 0, 0);
      break;
    case 1:
      tw->Sub_rtn = 2;
      break;
    case 2:
      tw->Sub_rtn = 5;
      Snd_se_stad(6, 0, 0, 0);
      break;
    }
  }
}

void Title_sel_menu_cur_ex(TITLE_WORK *tw) {
  if (G.Padd_trg & PADD_DOWN) {
    tw->Ex_cur++;
  }
  if (G.Padd_trg & PADD_UP) {
    tw->Ex_cur--;
  }
  if (tw->Ex_cur > 3) {
    tw->Ex_cur = 0;
  }
  if (tw->Ex_cur < 0) {
    tw->Ex_cur = 3;
  }
  if (tw->Ex_cur != tw->Ex_old) {
    tw->Timer = 900;
    tw->Blink = 0;
    Snd_se_stad(4, 0, 0, 0);
  }
  tw->Ex_old = tw->Ex_cur;
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    tw->Blink = 0;
    tw->Blink_rgb = 0x80;
    switch (tw->Ex_cur) {
    case 0:
      tw->Sub_rtn = 1;
      break;
    case 1:
      tw->Sub_rtn = 7;
      Snd_se_stad(6, 0, 0, 0);
      break;
    case 2:
      tw->Sub_rtn = 5;
      Snd_se_stad(6, 0, 0, 0);
      break;
    case 3:
      Snd_se_stad(6, 0, 0, 0);
      tw->Sub_rtn = 9;
      break;
    }
  }
}

void Title_sel_mode(TITLE_WORK *tw) {
  int Rumble_pulse();
  Rumble_pulse(7, 0);
  Rumble_set(9, 0xFF, 0);
  Rumble_ramp(4, 0xFF, 0x3C, 10);
  Fade_set(0, 1, 0, 1, 0, 0xFFFFFF, 4);
  Snd_se_stad(0, 0, 0, 0);
  while (Fade_status(0) != 0) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Fade_set(0, 1, 0, 1, 0xFFFFFF, 0, 12);
  while (Fade_status(0) != 0) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Fade_set(0, 0, 0, 2, 0, 0xFFFFFF, 348);
  while (Fade_status(0) != 0) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  G.Byte_2115 = 0;
  G.System_flg |= SYS_CARD_LOAD;
  Tera_tex_clr(0x18);
  Prog_execute(1, 2);
  Task_sleep(1);
  if (G.Byte_2115) {
    Prog_execute(1, 10);
    Task_sleep(1);
    tw->Routine = 1;
    Fade_set(1, 7, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  } else if (G.System_flg & SYS_CARD_LOAD) {
    G.System_flg &= ~SYS_CARD_LOAD;
    tw->Routine = 1;
    Fade_set(1, 7, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  } else if (G.System_flg & SYS_MERCENARIES) {
    G.System_flg &= ~SYS_CARD_LOAD;
    tw->Routine = 1;
  } else {
    if (Flg_ck(&G.Bonus_flg, BONUS_EASY)) {
      G.System_flg |= SYS_EASY;
    }
    if (G.System_flg & SYS_RESTART) {
      G.System_flg |= SYS_NEW_GAME;
      tw->Routine = 3;
      tw->Sub_rtn = 1;
    } else {
      G.Byte_2115 = 1;
      Task_execute(1, Entrance_mess);
      G.System_flg &= ~SYS_NEW_GAME;
      tw->Routine = 4;
    }
  }
}

void Title_main_game(TITLE_WORK *tw) {
  int Rumble_pulse();
  TITLE_SAVE Save0;
  TITLE_SAVE Save1;
  long size;
  long i;
  long j;
  ulong k;
  TITLE_SAVE *p0;
  TITLE_SAVE *p1;

  if (!(G.System_flg & SYS_MERCENARIES)) {
    if (G.System_flg & SYS_RESTART) {
      Record_save();
      goto init_tbl;
    }
    if (G.Padd_trg & PADD_RIGHT) {
      tw->Ex_cur++;
    }
    if (G.Padd_trg & PADD_LEFT) {
      tw->Ex_cur--;
    }
    if (tw->Ex_cur > 1) {
      tw->Ex_cur = 0;
    }
    if (tw->Ex_cur < 0) {
      tw->Ex_cur = 1;
    }
    if (tw->Ex_cur != tw->Ex_old) {
      tw->Timer = 900;
      tw->Blink = 0;
      Snd_se_stad(4, 0, 0, 0);
    }
    tw->Ex_old = tw->Ex_cur;
    if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
      tw->Blink = 0x80;
      tw->Blink_rgb = 0x80;
      switch (tw->Ex_cur) {
      case 0:
        G.System_flg &= ~SYS_EASY;
        break;
      case 1:
        G.System_flg |= SYS_EASY;
        break;
      }
    } else {
      if ((G.Key_trg & KEY_CANCEL) && tw->Sub_rtn2 == 5) {
        Snd_se_stad(5, 0, 0, 0);
        tw->Sub_rtn = 0;
        tw->Sub_rtn2++;
        tw->Ex_old = tw->Ex_cur = 0;
      }
      return;
    }
  }
  if (!(G.System_flg & SYS_DEMO)) {
    Rumble_pulse(7, 0);
    Rumble_set(9, 0xFF, 0);
    Rumble_ramp(4, 0xFF, 0x3C, 10);
    Snd_se_stad(0, 0, 0, 0);
  }
  Fade_set(0, 1, 0, 1, 0, 0xFFFFFF, 4);
  while (Fade_status(0) != 0) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Fade_set(0, 1, 0, 1, 0xFFFFFF, 0, 12);
  while (Fade_status(0) != 0) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 180);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Tera_tex_clr(0x18);
  G.System_flg |= SYS_NEW_GAME;
  Main.Bg_chg_flg = 0;
  if (G.System_flg & SYS_MERCENARIES) {
    SndAllPop();
    Record_save();
    p0 = (TITLE_SAVE *)&G.Game_time;
    Save0 = *p0;
    File_load("bio19/Data/Etc/Init_sub.dat", G.Card_head);
    for (i = 0; i < 0x84; i++) {
      G.Bgm_tbl[i] = Swap16(G.Bgm_tbl[i]);
    }
    p0->Key_idx = Save0.Key_idx;
    p0->Se_vol = Save0.Se_vol;
    p0->Bgm_vol = Save0.Bgm_vol;
    p0->Mono = Save0.Mono;
    p0->Option_flg = Save0.Option_flg;
    G.Next_cut_no = G.Cut_no;
    File_load("bio19/sound/bgm/main39.bgm", WORK_TOP - 0x2c00);
    Snd_seq_adrs_set(0, 0x39, WORK_TOP - 0x2c00);
    size = File_load("bio19/sound/bgm/main39.vb", (void *)Snd_vb_buf);
    Snd_vb_trans(5, size, Snd_vb_buf);
    Misc_BgmFileRead("bio19/sound/bgm/main39.bgm", 0);
    SndSyncLoadBGM();
    Record_load();
    PL_FP(PL)->Poison_down = 0;
    PL->Status_flg &= ~ACT_POISON;
    Prog_execute(1, 6);
    Task_sleep(1);
  } else {
  init_tbl:
    p1 = (TITLE_SAVE *)&G.Game_time;
    Save1 = *p1;
    File_load("bio19/Data/Etc/Init_tbl.dat", G.Card_head);
    for (j = 0; j < 0x84; j++) {
      G.Bgm_tbl[j] = Swap16(G.Bgm_tbl[j]);
    }
    p1->Key_idx = Save1.Key_idx;
    p1->Se_vol = Save1.Se_vol;
    p1->Bgm_vol = Save1.Bgm_vol;
    p1->Mono = Save1.Mono;
    p1->Option_flg = Save1.Option_flg;
    if (G.System_flg & SYS_RESTART) {
      Record_load();
      G.Save_cnt = 0;
    } else {
      k = 0;
      do {
        G.Best_time[k] = -1;
        G.Best_grade[k] = 0xFF;
        G.Best_reward[k] = 0;
        k++;
      } while (k < 3);
    }
    G.Next_cut_no = G.Cut_no;
    Prog_execute(1, 5);
    Task_sleep(1);
    Esp_kill2(0);
    while (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
    }
    Fade_set(0, 0, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
    if (G.System_flg & SYS_EASY) {
      Flg_on(&G.Bonus_flg, BONUS_EASY);
    }
  }
  fn_8000D260();
  Init_item_set();
  if (G.System_flg & SYS_MERCENARIES) {
    G.Byte_2115 = 2;
  } else {
    G.Byte_2115 = 0;
  }
  Task_execute(1, Entrance_mess);
  tw->Routine = 4;
}

void Title_sel_null3(void) {
}

void Title_sel_arrange(TITLE_WORK *tw) {
  if (G.Padd_trg & PADD_RIGHT) {
    tw->Ex_cur++;
  }
  if (G.Padd_trg & PADD_LEFT) {
    tw->Ex_cur--;
  }
  if (tw->Ex_cur > 1) {
    tw->Ex_cur = 0;
  }
  if (tw->Ex_cur < 0) {
    tw->Ex_cur = 1;
  }
  if (tw->Ex_cur != tw->Ex_old) {
    tw->Timer = 900;
    tw->Blink = 0;
    Snd_se_stad(4, 0, 0, 0);
  }
  tw->Ex_old = tw->Ex_cur;
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    Snd_se_stad(6, 0, 0, 0);
    tw->Blink = 0;
    switch (tw->Ex_cur) {
    case 0:
      tw->Sub_rtn = 5;
      break;
    case 1:
      tw->Sub_rtn = 6;
      break;
    }
  }
  if ((G.Key_trg & KEY_CANCEL) && tw->Sub_rtn2 == 5) {
    Snd_se_stad(5, 0, 0, 0);
    tw->Sub_rtn = 0;
    tw->Sub_rtn2++;
    tw->Ex_old = tw->Ex_cur = 2;
  }
}

void Title_main_option(TITLE_WORK *tw) {
  Fade_set(0, 1, 2, 2, 0, 0xffffff, 12);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  G.Byte_2115 = 1;
  Tera_tex_clr(0x18);
  Prog_execute(1, 4);
  Task_sleep(1);
  Fade_set(0, 0, 2, 2, 0xffffff, 0xffffff, 1);
  Main.Scrl_type = 1;
  tw->Routine = 1;
}

void Title_main_reset(TITLE_WORK *tw) {
  Fade_set(0, 1, 2, 2, 0, 0xffffff, 12);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Esp_kill2(0xd);
  while (G.System_flg & SYS_MOVIE) {
    Task_sleep(1);
  }
  Title_u_load();
  tw->Routine = 1;
}

void Title_main_load(TITLE_WORK *tw) {
  ulong old;

  Fade_set(0, 1, 2, 2, 0, 0xffffff, 12);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  old = G.Bonus_flg;
  G.Byte_2115 = 0;
  Prog_execute(1, 8);
  Task_sleep(1);
  if (old != G.Bonus_flg) {
    Record_card_save();
  }
  Main.Vloop = 1;
  Fade_set(0, 0, 2, 2, 0xffffff, 0xffffff, 1);
  Main.Scrl_type = 1;
  tw->Routine = 1;
}

void Title_sel_null8(void) {
}

void Title_main_back(TITLE_WORK *tw) {
  Fade_set(0, 1, 2, 2, 0, 0xffffff, 30);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  G.System_flg &= ~SYS_MERCENARIES;
  Title_u_load();
  tw->Routine = 1;
}

void Title_ex_init(TITLE_WORK *tw) {
  Fade_set(0, 0, 2, 2, 0, 0xffffff, 60);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  File_load(Pdemo_file_name[Game.No], (uchar *)(WORK_TOP - 0x70000) + 0x69ec);
  Game.Tbl = (uchar *)(WORK_TOP - 0x70000) + 0x69ec;
  Title_init_tbl_load((TITLE_INIT *)Game.Tbl);
  PL->Id = Game.Tbl[0x712];
  Game.No++;
  if (Game.No >= 3) {
    Game.No = 0;
  }
  Game.Pdemo_rno = 0;
  Game.Pdemo_cnt = 0;
  G.Byte_2115 = 3;
  Task_execute(1, Entrance_mess);
  G.System_flg |= SYS_DEMO;
  G.System_flg &= ~SYS_NEW_GAME;
  tw->Routine = 4;
}

void Title_ex_main(TITLE_WORK *tw) {
  int Rumble_pulse();
  GAME_WORK *g = &G;
  TITLE_EX_SPR *p;
  TITLE_EX_SPR *q;
  ulong i;
  ulong j;
  long size;
  ENEMY_WORK *pl;

  Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 15);
  while (!(Fade_status(0) & 4)) {
    if (G.System_flg & SYS_MERCENARIES) {
      Title_spr_put_ex(tw);
    } else {
      Title_spr_put(tw);
    }
    Task_sleep(1);
  }
  Mem_copy(WORK_TOP - 0x60000 + 0x9EC, TITLE_BUF + 0x25814, 0x25814);
  *(ushort *)&G.Ctpage = Swap16(0x1E06);
  Mapping_tim(TITLE_BUF + 0x53068);
  i = 0;
  do {
    p = &tw->Ex[i].Cur;
    j = 0;
    do {
      q = &tw->Ex[i].Spr[j];
      j++;
    } while (j < 3);
    i++;
  } while (i < 2);
  Fade_set(0, 0, 0, 2, 0xFFFFFF, 0, 15);
  tw->Blink_rgb = Sin8_tbl[0] / 2 + 0x80;
  while (Fade_status(0) != 0) {
    Title_ex_disp(tw);
    Task_sleep(1);
  }
  tw->Blink = 0;
  tw->Ex_cur = tw->Ex_old = 0;
  while (1) {
    tw->Blink += 4;
    tw->Blink_rgb = Sin8_tbl[tw->Blink] / 2 + 0x80;
    if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
      break;
    }
    if (!(G.Key_trg & KEY_CANCEL)) {
      if ((G.Padd_trg & PADD_RIGHT) && tw->Ex_cur != 1) {
        tw->Ex_cur++;
      }
      if ((G.Padd_trg & PADD_LEFT) && tw->Ex_cur != 2) {
        tw->Ex_cur--;
      }
      if (G.Padd_trg & PADD_DOWN) {
        tw->Ex_cur += 2;
      }
      if (G.Padd_trg & PADD_UP) {
        tw->Ex_cur -= 2;
      }
      if (tw->Ex_cur < 0 || tw->Ex_cur > 3) {
        tw->Ex_cur = tw->Ex_old;
      }
      if (tw->Ex_cur != tw->Ex_old) {
        tw->Blink = 0;
        Snd_se_stad(4, 0, 0, 0);
      }
      tw->Ex_old = tw->Ex_cur;
      Title_ex_disp(tw);
      Task_sleep(1);
    } else {
      Snd_se_stad(5, 0, 0, 0);
      Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 15);
      while (!(Fade_status(0) & 4)) {
        Title_ex_disp(tw);
        Task_sleep(1);
      }
      tw->Routine = 1;
      tw->Sub_rtn = 0;
      return;
    }
  }
  Rumble_pulse(7, 0);
  Rumble_set(9, 0xFF, 0);
  Rumble_ramp(4, 0xFF, 0x3C, 10);
  Snd_se_stad(0, 0, 0, 0);
  Fade_set(0, 1, 0, 1, 0, 0xFFFFFF, 4);
  while (Fade_status(0) != 0) {
    Title_ex_disp(tw);
    Task_sleep(1);
  }
  Fade_set(0, 1, 0, 1, 0xFFFFFF, 0, 12);
  while (Fade_status(0) != 0) {
    Title_ex_disp(tw);
    Task_sleep(1);
  }
  Fade_set(0, 0, 2, 2, 0, 0xFFFFFF, 180);
  while (!(Fade_status(0) & 4)) {
    Title_ex_disp(tw);
    Task_sleep(1);
  }
  G.System_flg |= SYS_TGS;
  G.System_flg |= SYS_NEW_GAME;
  Main.Bg_chg_flg = 0;
  if (tw->Ex_cur == 3) {
    File_load("bio19/Data/Etc/Init_sub.dat", G.Card_head);
    G.Next_cut_no = G.Cut_no;
    File_load("bio19/data/sound/main39.bgm", WORK_TOP - 0x2c00);
    Snd_seq_adrs_set(0, 0x39, WORK_TOP - 0x2c00);
    size = File_load("bio19/data/sound/main39.vb", (void *)Snd_vb_buf);
    Snd_vb_trans(5, size, Snd_vb_buf);
    G.System_flg |= SYS_MERCENARIES;
  } else {
    File_load("bio19/Data/Etc/Init_tbl.dat", G.Card_head);
    G.Status_flg |= STAT_TIMER;
    g->Time_limit = 0x10E;
  }
  Game_timer.Status_flg_old = 0;
  G.Best_time[i] = -1;
  G.Best_grade[i] = 0xFF;
  G.Best_reward[i] = 0;
  PL_FP(PL)->Poison_down = 0;
  PL->Status_flg &= ~ACT_POISON;
  G.Next_cut_no = G.Cut_no;
  pl = PL;
  G.pEnemy[0] = pl;
  switch (tw->Ex_cur) {
  case 0:
    Prog_execute(1, 5);
    Task_sleep(1);
    Esp_kill2(0);
    while (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
    }
    Fade_set(0, 0, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
    pl->Life = 200;
    pl->Max_life = 200;
    pl->Pos_x = pl->Old_x = 13262;
    pl->Ground = pl->Pos_y = pl->Old_y = 0;
    pl->Pos_z = pl->Old_z = -12537;
    pl->Cdir_y = 1824;
    pl->nFloor = pl->Ground / -1800;
    pl->Status_flg = 0;
    g->Stage_no = 0;
    g->Room_no = 13;
    g->Cut_no = 11;
    pl->Id = g->Change_player = g->Pl_id_bak = 0;
    G.nDrop_rec = 0;
    G.Byte_2115 = 0;
    break;
  case 1:
    pl->Life = 200;
    pl->Max_life = 200;
    pl->Pos_x = pl->Old_x = -13988;
    pl->Ground = pl->Pos_y = pl->Old_y = 0;
    pl->Pos_z = pl->Old_z = -18459;
    pl->Cdir_y = 2904;
    pl->nFloor = pl->Ground / -1800;
    pl->Status_flg = 0;
    g->Stage_no = 1;
    g->Room_no = 17;
    g->Cut_no = 5;
    pl->Id = g->Change_player = g->Pl_id_bak = 0;
    G.nDrop_rec = 2;
    G.Byte_2115 = 1;
    break;
  case 2:
    pl->Life = 200;
    pl->Max_life = 200;
    pl->Pos_x = pl->Old_x = -646;
    pl->Ground = pl->Pos_y = pl->Old_y = 0;
    pl->Pos_z = pl->Old_z = -16485;
    pl->Cdir_y = 2891;
    pl->nFloor = pl->Ground / -1800;
    pl->Status_flg = 0;
    g->Stage_no = 2;
    g->Room_no = 3;
    g->Cut_no = 1;
    pl->Id = g->Change_player = g->Pl_id_bak = 1;
    G.nDrop_rec = 2;
    G.Byte_2115 = 1;
    break;
  case 3:
    pl->Life = 200;
    pl->Max_life = 200;
    pl->Pos_x = pl->Old_x = -18415;
    pl->Ground = pl->Pos_y = pl->Old_y = 0;
    pl->Pos_z = pl->Old_z = -22736;
    pl->Cdir_y = 1192;
    pl->nFloor = pl->Ground / -1800;
    g->Stage_no = 6;
    g->Room_no = 12;
    g->Cut_no = 2;
    pl->Id = g->Change_player = g->Pl_id_bak = 8;
    G.nDrop_rec = 0;
    G.Byte_2115 = 2;
    break;
  }
  Title_ex_cur = tw->Ex_cur;
  G.Next_cut_no = G.Cut_no;
  G.Time_bonus = 0;
  G.Score = 0;
  G.Bonus_disp = 0;
  Init_item_set();
  Task_execute(1, Entrance_mess);
  tw->Routine = 4;
}

void Title_ex_disp(TITLE_WORK *tw) {
  TITLE_EX_SPR *s;
  ulong i;
  TITLE_EX_SPR *p;

  i = 0;
  p = tw->Ex[G.Cbuf_id].Spr;
  do {
    if (i == tw->Ex_cur) {
      s = &tw->Ex[G.Cbuf_id].Cur;
      s->x = (i & 1) * 0x87 + 0x1c;
      s->y = (i >> 1) * 0x5d + 0x26;
      s->r = tw->Blink_rgb;
      s->g = tw->Blink_rgb;
      s->b = tw->Blink_rgb;
    } else {
      p->x = (i & 1) * 0x87 + 0x1c;
      p->y = (i >> 1) * 0x5d + 0x26;
      p++;
    }
    i++;
  } while (i < 4);
}

void Title_u_load(void) {
  File_load("bio19/Data_u/Etc2/TitleU.dat", Free_work_buf + 0x110000);
}

void Capcom_tim_load(void) {
  File_load("Bio19/Data/Etc/Capcom.tim", BG_ADR + 0x9ec);
}

void Title_tim_trans(void) {
  DPRINTF("--- Title_tim_trans in ---\n");
  if (G.System_flg & SYS_MERCENARIES) {
    Mem_copy(BG_ADR + 0x9ec, TITLE_BUF + 0x25814, 0x25814);
  } else {
    Mem_copy(BG_ADR + 0x9ec, TITLE_BUF, 0x25814);
  }
  *(ushort *)&G.Ctpage = Swap16(0x1f05);
  if (Tera_tex_load(0x18, TITLE_BUF + 0x4b028, 1, G.Cclut << 6) == 0) {
    DPRINTF("k_SprTimFileLoad failed\n");
  }
  Mapping_tim(TITLE_BUF + 0x4b028);
  DPRINTF("--- Title_tim_trans out ---\n");
}

void Title_init_tbl_load(TITLE_INIT *p) {
  long i;
  long j;

  p->Game_time = Swap32(p->Game_time);
  p->Status_flg = Swap32(p->Status_flg);
  p->Bonus_flg = Swap32(p->Bonus_flg);
  p->Pl_dir = Get_le16(&p->Pl_dir);
  p->Pl_pos_x = Get_le16(&p->Pl_pos_x);
  p->Pl_pos_y = Get_le16(&p->Pl_pos_y);
  p->Pl_pos_z = Get_le16(&p->Pl_pos_z);
  p->Pl_life = Get_le16(&p->Pl_life);
  p->Clear_cnt = Swap16(p->Clear_cnt);
  p->F_atari = Get_le16(&p->F_atari);
  p->U_atari = Get_le16(&p->U_atari);
  p->Use_id = Get_le16(&p->Use_id);
  p->Get_id = Get_le16(&p->Get_id);
  for (i = 0; i < 0x8; i++) {
    p->Sce_work[i] = Get_le16(&p->Sce_work[i]);
  }
  for (i = 0; i < 0x4; i++) {
    p->DSce_work[i] = Get_le16(&p->DSce_work[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Sce_tmp_work[i] = Get_le16(&p->Sce_tmp_work[i]);
  }
  p->Stage_no = Get_le16(&p->Stage_no);
  p->Room_no = Get_le16(&p->Room_no);
  p->Cut_no = Get_le16(&p->Cut_no);
  p->Room_no_old = Get_le16(&p->Room_no_old);
  p->Cut_no_old = Get_le16(&p->Cut_no_old);
  p->Select = Get_le16(&p->Select);
  p->Sce_random = Get_le16(&p->Sce_random);
  p->Hit_room = Get_le16(&p->Hit_room);
  p->Change_player = Get_le16(&p->Change_player);
  p->Partner_status_flg = Swap16(p->Partner_status_flg);
  p->Partner_life = Get_le16(&p->Partner_life);
  p->Tuiseki_type = Swap16(p->Tuiseki_type);
  p->Tuiseki_life = Get_le16(&p->Tuiseki_life);
  p->Scr_ofs = Get_le16(&p->Scr_ofs);
  p->Elapsed_sec = Get_le16(&p->Elapsed_sec);
  p->Tuiseki_no = Swap16(p->Tuiseki_no);
  p->Dodge_cnt = Swap16(p->Dodge_cnt);
  p->Time_limit = Get_le16(&p->Time_limit);
  p->Room_chk_st = Get_le16(&p->Room_chk_st);
  p->Pl_id_bak = Get_le16(&p->Pl_id_bak);
  for (i = 0; i < 0x8; i++) {
    p->Scenario_flg[i] = Swap32(p->Scenario_flg[i]);
  }
  for (i = 0; i < 0x2; i++) {
    p->Room_flg[i] = Swap32(p->Room_flg[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Enemy_flg[i] = Swap32(p->Enemy_flg[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Enemy_flg2[i] = Swap32(p->Enemy_flg2[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Item_flg[i] = Swap32(p->Item_flg[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Item_flg2[i] = Swap32(p->Item_flg2[i]);
  }
  for (i = 0; i < 0x1; i++) {
    p->Item_c_flg[i] = Swap32(p->Item_c_flg[i]);
  }
  for (i = 0; i < 0x20; i++) {
    p->Psp_flg[i] = Swap32(p->Psp_flg[i]);
  }
  for (i = 0; i < 0x2; i++) {
    p->Key_flg[i] = Swap32(p->Key_flg[i]);
  }
  for (i = 0; i < 0x2; i++) {
    p->Sca_flg[i] = Swap32(p->Sca_flg[i]);
  }
  for (i = 0; i < 0x12; i++) {
    p->Map_flg[i] = Swap32(p->Map_flg[i]);
  }
  for (i = 0; i < 0x1; i++) {
    p->Map_i_flg[i] = Swap32(p->Map_i_flg[i]);
  }
  for (i = 0; i < 0x1; i++) {
    p->Map_o_flg[i] = Swap32(p->Map_o_flg[i]);
  }
  for (i = 0; i < 0x1; i++) {
    p->File_flg[i] = Swap32(p->File_flg[i]);
  }
  p->File_cnt = Swap32(p->File_cnt);
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 10; j++) {
      p->Item_list[i].Slot[j].Attr = Swap16(p->Item_list[i].Slot[j].Attr);
    }
    for (j = 0; j < 0x40; j++) {
      (p->Item_list[i].Slot + 10)[j].Attr = Swap16((p->Item_list[i].Slot + 10)[j].Attr);
    }
    for (j = 0; j < 10; j++) {
      p->Item_list[i].Mix_cnt[j] = Swap16(p->Item_list[i].Mix_cnt[j]);
    }
  }
  p->pItem = Swap32(p->pItem);
  p->Item_list_no = Swap32(p->Item_list_no);
  for (i = 0; i < 0x84; i++) {
    p->Bgm_tbl[i] = Swap16(p->Bgm_tbl[i]);
  }
  for (i = 0; i < 0xC; i++) {
    p->Tuiseki_free[i] = Swap32(p->Tuiseki_free[i]);
  }
  for (i = 0; i < 8; i++) {
    p->Drop_rec[i].pad2 = Swap16(p->Drop_rec[i].pad2);
    p->Drop_rec[i].Room = Swap16(p->Drop_rec[i].Room);
    p->Drop_rec[i].Pos[0] = Get_le16(&p->Drop_rec[i].Pos[0]);
    p->Drop_rec[i].Pos[1] = Get_le16(&p->Drop_rec[i].Pos[1]);
    p->Drop_rec[i].Pos[2] = Get_le16(&p->Drop_rec[i].Pos[2]);
  }
  p->nDrop_rec = Swap32(p->nDrop_rec);
  for (i = 0; i < 0x8; i++) {
    p->Room_hist[i] = Swap16(p->Room_hist[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->pad644[i] = Swap32(p->pad644[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Rnd_flg[i] = Swap32(p->Rnd_flg[i]);
  }
  for (i = 0; i < 0x8; i++) {
    p->Rnd_flg2[i] = Swap32(p->Rnd_flg2[i]);
  }
  p->Cure_cnt = Swap32(p->Cure_cnt);
  for (i = 0; i < 0x3; i++) {
    p->Best_time[i] = Swap32(p->Best_time[i]);
  }
  for (i = 0; i < 0x3; i++) {
    p->Best_reward[i] = Swap32(p->Best_reward[i]);
  }
  p->Total_money = Swap32(p->Total_money);
  p->Life_bonus_flg = Swap32(p->Life_bonus_flg);
  p->Rdt_a_flg = Swap32(p->Rdt_a_flg);
  p->pad6D0 = Swap32(p->pad6D0);
  p->Jill_costume = Swap32(p->Jill_costume);
  for (i = 0; i < 0xB; i++) {
    p->pad6DC[i] = Swap32(p->pad6DC[i]);
  }
  p->Pdemo_pos_x = Get_le16(&p->Pdemo_pos_x);
  p->Pdemo_pos_y = Get_le16(&p->Pdemo_pos_y);
  p->Pdemo_pos_z = Get_le16(&p->Pdemo_pos_z);
  p->Pdemo_dir_y = Get_le16(&p->Pdemo_dir_y);
  p->Pdemo_life = Get_le16(&p->Pdemo_life);
  p->Pdemo_random = Swap32(p->Pdemo_random);
  p->Pdemo_sce_random = Get_le16(&p->Pdemo_sce_random);
  p->Pdemo_len = Swap16(p->Pdemo_len);
  for (i = 0; i < 0x384; i++) {
    p->Pdemo_pad[i] = Swap16(p->Pdemo_pad[i]);
  }
}
