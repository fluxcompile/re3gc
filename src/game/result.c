#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "game_work.h"
#include "em_work.h"
#include "pad_key.h"
#include "prim.h"
#include "moji_work.h"
#include "game_data.h"
#include "sys_flg.h"
#include "libgte.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "tmd.h"
#include "byteorder.h"
#include "SND.h"
#include "moji.h"

typedef struct RESULT_WORK {
  uchar Rno0;                     /* 0x00 */
  uchar Rno1;                     /* 0x01 */
  uchar Rno2;                     /* 0x02 */
  uchar pad3;
  uchar Grade;                    /* 0x04 */
  uchar pad5;
  short Timer;                    /* 0x06 */
  uchar *pBuf;                    /* 0x08 */
  uchar Xc;                       /* 0x0C */
  uchar padd;
  short Score;                    /* 0x0E */
  ushort Flg10;                   /* 0x10 */
  short Price;                    /* 0x12 */
  uchar pad14[2];
  char Cur;                       /* 0x16 */
  uchar x17;                      /* 0x17 */
  short x18;                      /* 0x18 */
  uchar pad1A[0x1C - 0x1A];
} RESULT_WORK;

typedef struct RES_FILE {
  ulong Ofs;                      /* in 0x800-byte sectors */
  ulong Size;
} RES_FILE;

typedef struct RES_TP {
  ulong w[3];
} RES_TP;

/* A result-screen sprite: 0x50 bytes in Result_disp_work. */
typedef struct RES_SPR {
  uchar Flg;                      /* 0x00 */
  uchar Timer;                    /* 0x01, blink countdown */
  uchar Ofs_x;                    /* 0x02, x past pParent's right edge */
  uchar Ofs_y;                    /* 0x03, y from pParent */
  uchar Mode;                     /* 0x04, 0/1 pulse, 2/3 blink, 0xFF still */
  uchar pad5[3];
  short x;                        /* 0x08 */
  short y;                        /* 0x0A */
  SPRT Spr[2];                    /* 0x0C */
  RES_TP Tp[2];                   /* 0x34 */
  struct RES_SPR *pParent;        /* 0x4C */
} RES_SPR;

/* Sprite set-up data, 0xE bytes. */
typedef struct RES_SPR_DATA {
  short x;                        /* 0x00 */
  short y;                        /* 0x02 */
  short w;                        /* 0x04 */
  short h;                        /* 0x06 */
  uchar u;                        /* 0x08 */
  uchar v;                        /* 0x09 */
  uchar Abr;                      /* 0x0A */
  uchar Tp;                       /* 0x0B */
  uchar Ofs_x;                    /* 0x0C */
  uchar Ofs_y;                    /* 0x0D */
} RES_SPR_DATA;

#define RES_SPR_W ((RES_SPR *)Result_disp_work)
#define RES_SCORE(rw) (G.Score + G.Time_limit / 2 + (rw)->x18)
#define RES_SPR_D Res0_spr_data
#define RES1_SPR_D Res1_spr_data
#define RES_TIM_ADR (WORK_TOP - 0x60000 + 0x9EC)

void Result_main(void);
void Res0_main(void);
void Res0_disp(RESULT_WORK *rw);
void Res0_init(RESULT_WORK *rw);
void Res0_move(RESULT_WORK *rw);
void Res0_exit(RESULT_WORK *rw);
void Res0_tex_load(void);
void Res1_main(void);
void Res1_disp(RESULT_WORK *rw);
void Res1_init(RESULT_WORK *rw);
void Res1_move(RESULT_WORK *rw);
void Res1_exit(RESULT_WORK *rw);
void Res1_tex_load(void);
void Res_shop(RESULT_WORK *rw);
void Res2_main(void);
void Res2_disp(RESULT_WORK *rw);
void Res2_init(RESULT_WORK *rw);
void Res2_move(RESULT_WORK *rw);
void Res2_exit(RESULT_WORK *rw);
void Res2_tex_load(void);
void Res3_main(void);
void Res3_disp(RESULT_WORK *rw);
void Res3_init(RESULT_WORK *rw);
void Res3_move(RESULT_WORK *rw);
void Res3_exit(RESULT_WORK *rw);
void Res3_tex_load(void);
void Res4_main(void);
void Res4_disp(RESULT_WORK *rw);
void Res4_init(RESULT_WORK *rw);
void Res4_move(RESULT_WORK *rw);
void Res4_exit(RESULT_WORK *rw);
void Res4_tex_load(void);
void Res5_main(void);
void Res5_disp(RESULT_WORK *rw);
void Res5_init(RESULT_WORK *rw);
void Res5_move(RESULT_WORK *rw);
void Res5_exit(RESULT_WORK *rw);
void Res5_pic_load(void);
void Res_spr_set(RES_SPR *p, RES_SPR_DATA *d, ulong c, ulong rgb);
void Res_spr_disp(RES_SPR *p, ulong ot);
void Res_spr_col_set(uchar *p, ulong col);
void Res3_grade_set(RESULT_WORK *rw);
void Res_grade_set(RESULT_WORK *rw);

RES_FILE Res_pic_tbl[10] = {
    {0, 0x25814},
    {0x4c, 0x25814},
    {0x98, 0x25814},
    {0xe4, 0x25814},
    {0x130, 0x25814},
    {0x17c, 0x25814},
    {0x1c8, 0x25814},
    {0x214, 0x25814},
    {0x260, 0x25814},
    {0x2ac, 0x25814},
};

unsigned char lbl_8020C9B8[10] = {
    0xEB, 0x5E, 0x28, 0x0E, 0x92, 0x34, 0x15, 0xFA, 0x53, 0x07
};

char Res_ombg_name[] = "bio19/data_u/etc2/ombg_u.dat";

unsigned char Res_mes_data[] = {
    0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x45,
    0x48, 0x48, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x4C,
    0x51, 0x4E, 0x3F, 0x44, 0x3D, 0x4F, 0x41, 0x00,
    0x50, 0x44, 0x45, 0x4F, 0x00, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x45, 0x50, 0x41, 0x49, 0x1B, 0xFB,
    0x01, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x1D, 0x4A, 0x00, 0x1D, 0x4F, 0x4F, 0x3D,
    0x51, 0x48, 0x50, 0x00, 0x2E, 0x45, 0x42, 0x48,
    0x41, 0x00, 0x53, 0x45, 0x50, 0x44, 0x00, 0xFC,
    0x00, 0x00, 0x00, 0x00, 0x45, 0x4A, 0x42, 0x45,
    0x4A, 0x45, 0x50, 0x41, 0x00, 0x3D, 0x49, 0x49,
    0x4B, 0x00, 0x42, 0x4B, 0x4E, 0x00, 0x2E, 0x21,
    0x0F, 0x01, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x1D, 0x00, 0x23, 0x3D, 0x50, 0x48,
    0x45, 0x4A, 0x43, 0x00, 0x23, 0x51, 0x4A, 0x00,
    0x53, 0x45, 0x50, 0x44, 0xFC, 0x00, 0x00, 0x00,
    0x00, 0x45, 0x4A, 0x42, 0x45, 0x4A, 0x45, 0x50,
    0x41, 0x00, 0x3D, 0x49, 0x49, 0x4B, 0x00, 0x42,
    0x4B, 0x4E, 0x00, 0x2E, 0x21, 0x0F, 0x01, 0xFE,
    0x00, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1D,
    0x00, 0x2E, 0x4B, 0x3F, 0x47, 0x41, 0x50, 0x00,
    0x28, 0x3D, 0x51, 0x4A, 0x3F, 0x44, 0x41, 0x4E,
    0x00, 0x53, 0x45, 0x50, 0x44, 0xFC, 0x00, 0x00,
    0x00, 0x00, 0x45, 0x4A, 0x42, 0x45, 0x4A, 0x45,
    0x50, 0x41, 0x00, 0x3D, 0x49, 0x49, 0x4B, 0x00,
    0x42, 0x4B, 0x4E, 0x00, 0x2E, 0x21, 0x0F, 0x01,
    0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x25, 0x4A, 0x42, 0x45, 0x4A, 0x45, 0x50, 0x41,
    0x00, 0x3D, 0x49, 0x49, 0x4B, 0x00, 0x42, 0x4B,
    0x4E, 0x00, 0x3D, 0x48, 0x48, 0x00, 0xFC, 0x00,
    0x00, 0x00, 0x00, 0x50, 0x44, 0x41, 0x00, 0x53,
    0x41, 0x3D, 0x4C, 0x4B, 0x4A, 0x4F, 0x00, 0x45,
    0x4A, 0x00, 0x2E, 0x21, 0x0F, 0x01, 0xFE, 0x00,
    0xFA, 0x00, 0x00, 0x00, 0xFE, 0x00, 0xFA, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x35, 0x4B, 0x51, 0x00,
    0x3F, 0x3D, 0x4A, 0x4A, 0x4B, 0x50, 0x00, 0x3D,
    0x42, 0x42, 0x4B, 0x4E, 0x40, 0x00, 0x45, 0x50,
    0x01, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x2F, 0x2B, 0x28, 0x20, 0x00, 0x2B, 0x31,
    0x30, 0xFE, 0x00, 0xFA, 0x00, 0x00, 0xFC, 0x00,
    0x00, 0x00, 0xFE, 0x00, 0x00
};

unsigned short Res_mes_ofs[] = {
    0x0000, 0x002B, 0x0064, 0x0099, 0x00D2, 0x0108, 0x010E, 0x012B,
    0x013B, 0x0000
};

void (*Result_rtn_tbl[6])(void) = {
    Res0_main, Res1_main, Res2_main, Res3_main, Res4_main, Res5_main
};

void (*Res0_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res0_init, Res0_move, Res0_exit
};

static short Res0_text_pos[30] = {
    17, 58, 115, 58, 229, 58, 17, 94, 115, 94,
    229, 94, 51, 133, 149, 133, 263, 133, 17, 173,
    115, 173, 229, 173, 148, 91, 81, 200, 202, 200,
};

RES_SPR_DATA Res0_spr_data[29] = {
    {34, 13, 128, 24, 0, 0, 0x1, 0x1, 0, 0},
    {0, 0, 128, 24, 0, 24, 0x1, 0x1, 0, 0},
    {0, 0, 128, 32, 0, 56, 0x1, 0x1, 0, 0},
    {0, 0, 128, 24, 0, 96, 0, 0, 0, 0},
    {0, 0, 128, 24, 0, 120, 0, 0, 0, 0},
    {15, 76, 128, 14, 0, 0, 0, 0, 0, 0},
    {15, 115, 128, 14, 0, 16, 0, 0, 0, 0},
    {15, 155, 128, 14, 0, 32, 0, 0, 0, 0},
    {83, 91, 128, 16, 0, 48, 0, 0, 0, 0},
    {117, 38, 96, 16, 0, 64, 0, 0, 0, 0},
    {22, 125, 56, 48, 0, 48, 0, 0, 0, 0},
    {78, 125, 56, 48, 56, 0, 0, 0, 0, 0},
    {134, 125, 56, 48, 0, 0, 0, 0, 0, 0},
    {190, 125, 56, 48, 56, 48, 0, 0, 0, 0},
    {246, 125, 56, 40, 0, 96, 0, 0, 0, 0},
    {20, 125, 56, 48, 56, 96, 0, 0, 0, 0},
    {0, 0, 64, 16, 0, 128, 0, 0, 0, 0},
    {0, 0, 26, 16, 0, 128, 0, 0, 0, 0},
    {74, 194, 72, 24, 0, 80, 0, 0, 0, 0},
    {113, 76, 128, 14, 0, 0, 0, 0, 0, 0},
    {113, 115, 128, 14, 0, 16, 0, 0, 0, 0},
    {113, 155, 128, 14, 0, 32, 0, 0, 0, 0},
    {227, 76, 128, 14, 0, 0, 0, 0, 0, 0},
    {227, 115, 128, 14, 0, 16, 0, 0, 0, 0},
    {227, 155, 128, 14, 0, 32, 0, 0, 0, 0},
    {25, 121, 56, 48, 0, 132, 0, 0, 0, 0},
    {81, 121, 56, 48, 0, 132, 0, 0, 0, 0},
    {137, 121, 56, 48, 0, 132, 0, 0, 0, 0},
    {193, 121, 56, 48, 0, 132, 0, 0, 0, 0},
};

unsigned char Result_disp_work[0x964];
unsigned char Result_work[0x1C];

unsigned char Res_grade_char[] = {0x46, 0x45, 0x44, 0x43, 0x42, 0x41};

char Res_carlos_str[] = "CARLOS";
char Res_mikhail_str[] = "MIKHAIL";
char Res_no_grade_str[] = "_";
char Res_grade_fmt[] = "%c";
char Res_no_score_str[] = "@]]]]]]";
char Res_score_fmt[] = "@%.6d";
char Res_buy_str[] = "BUY";
char Res_exit_str[] = "EXIT";

short Res_buy_price[] = {2000, 3000, 4000, 9999};

struct { char b[4]; } Res_buy_flg = {{BONUS_ASSAULT_RIFLE, BONUS_GATLING_GUN, BONUS_ROCKET_LAUNCHER, BONUS_INF_AMMO}};

char Res_time_str[] = "Time";
char Res_save_cnt_fmt[] = "%1d%1d";
char Res_grade_str[] = "Grade";

static char Res_nicholai_str[] = "NICHOLAI";
static char Res_no_time_str[] = "]]:]]:]]";
static char Res_time_fmt[] = "%1d%1d:%1d%1d:%1d%1d";

void Result_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  memset(rw, 0, sizeof(RESULT_WORK));
  rw->x17 = Main.Vloop;
  while (1) {
    Result_rtn_tbl[G.Byte_2115]();
    Task_sleep(1);
  }
}

void Res0_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res0_rtn_tbl[rw->Rno0](rw);
  Res0_disp(rw);
}

void Res0_disp(RESULT_WORK *rw) {
  long n;
  long h;
  long m;
  long s;

  Print_mode_set(0xFF, 0, 0x107);
  Res_spr_disp(&RES_SPR_W[0], 7);
  Res_spr_disp(&RES_SPR_W[1], 7);
  if (!(rw->Flg10 & 0x20)) {
    Res_spr_disp(&RES_SPR_W[2], 7);
    Res_spr_disp(&RES_SPR_W[3], 7);
    Res_spr_disp(&RES_SPR_W[4], 7);
    Res_spr_disp(&RES_SPR_W[6], 7);
    Res_spr_disp(&RES_SPR_W[13], 7);
    Res_spr_disp(&RES_SPR_W[14], 7);
    Res_spr_disp(&RES_SPR_W[15], 7);
    Res_spr_disp(&RES_SPR_W[16], 7);
    Res_spr_disp(&RES_SPR_W[17], 7);
    Res_spr_disp(&RES_SPR_W[18], 7);
    Res_spr_disp(&RES_SPR_W[19], 7);
    Print14(Res0_text_pos[0], Res0_text_pos[1], Res_carlos_str);
    Print14(Res0_text_pos[2], Res0_text_pos[3], Res_nicholai_str);
    Print14(Res0_text_pos[4], Res0_text_pos[5], Res_mikhail_str);
    if (G.Best_time[0] == 0xFFFFFFFF) {
      Print14(Res0_text_pos[6], Res0_text_pos[7], Res_no_time_str);
    } else {
      n = G.Best_time[0];
      h = n / 3600;
      n -= h * 3600;
      m = n / 60;
      n -= m * 60;
      s = n;
      Print14(Res0_text_pos[6], Res0_text_pos[7], Res_time_fmt, h / 10, h % 10, m / 10, m % 10, s / 10, s % 10);
    }
    if (G.Best_time[2] == 0xFFFFFFFF) {
      Print14(Res0_text_pos[8], Res0_text_pos[9], Res_no_time_str);
    } else {
      n = G.Best_time[2];
      h = n / 3600;
      n -= h * 3600;
      m = n / 60;
      n -= m * 60;
      s = n;
      Print14(Res0_text_pos[8], Res0_text_pos[9], Res_time_fmt, h / 10, h % 10, m / 10, m % 10, s / 10, s % 10);
    }
    if (G.Best_time[1] == 0xFFFFFFFF) {
      Print14(Res0_text_pos[10], Res0_text_pos[11], Res_no_time_str);
    } else {
      n = G.Best_time[1];
      h = n / 3600;
      n -= h * 3600;
      m = n / 60;
      n -= m * 60;
      s = n;
      Print14(Res0_text_pos[10], Res0_text_pos[11], Res_time_fmt, h / 10, h % 10, m / 10, m % 10, s / 10, s % 10);
    }
    if (G.Best_grade[0] == 0xFF) {
      Print14(Res0_text_pos[12], Res0_text_pos[13], Res_no_grade_str);
    } else {
      Print14(Res0_text_pos[12], Res0_text_pos[13], Res_grade_fmt, Res_grade_char[G.Best_grade[0]]);
    }
    if (G.Best_grade[2] == 0xFF) {
      Print14(Res0_text_pos[14], Res0_text_pos[15], Res_no_grade_str);
    } else {
      Print14(Res0_text_pos[14], Res0_text_pos[15], Res_grade_fmt, Res_grade_char[G.Best_grade[2]]);
    }
    if (G.Best_grade[1] == 0xFF) {
      Print14(Res0_text_pos[16], Res0_text_pos[17], Res_no_grade_str);
    } else {
      Print14(Res0_text_pos[16], Res0_text_pos[17], Res_grade_fmt, Res_grade_char[G.Best_grade[1]]);
    }
    Print_mode_set(0xFF, 0, 0x4107);
    if (G.Best_reward[0] == 0) {
      Print14(Res0_text_pos[18], Res0_text_pos[19], Res_no_score_str);
    } else {
      Print14(Res0_text_pos[18], Res0_text_pos[19], Res_score_fmt, G.Best_reward[0]);
    }
    if (G.Best_reward[2] == 0) {
      Print14(Res0_text_pos[20], Res0_text_pos[21], Res_no_score_str);
    } else {
      Print14(Res0_text_pos[20], Res0_text_pos[21], Res_score_fmt, G.Best_reward[2]);
    }
    if (G.Best_reward[1] == 0) {
      Print14(Res0_text_pos[22], Res0_text_pos[23], Res_no_score_str);
    } else {
      Print14(Res0_text_pos[22], Res0_text_pos[23], Res_score_fmt, G.Best_reward[1]);
    }
    Print14(Res0_text_pos[26] + 7, Res0_text_pos[27], Res_buy_str);
    Print14(Res0_text_pos[28], Res0_text_pos[29], Res_exit_str);
  }
  Res_spr_disp(&RES_SPR_W[20], 5);
  Res_spr_disp(&RES_SPR_W[5], 5);
  Res_spr_disp(&RES_SPR_W[7], 5);
  Res_spr_disp(&RES_SPR_W[8], 5);
  Res_spr_disp(&RES_SPR_W[9], 5);
  Res_spr_disp(&RES_SPR_W[10], 5);
  Res_spr_disp(&RES_SPR_W[11], 5);
  Res_spr_disp(&RES_SPR_W[12], 2);
  if (rw->Flg10 & 8) {
    Res_spr_disp(&RES_SPR_W[21], 2);
    Res_spr_disp(&RES_SPR_W[22], 2);
    Res_spr_disp(&RES_SPR_W[23], 2);
    Res_spr_disp(&RES_SPR_W[24], 2);
    Print_mode_set(0xFF, 0, 0x4105);
    Print14(Res0_text_pos[24], Res0_text_pos[25], Res_score_fmt, G.Total_money);
  }
}

void Res0_init(RESULT_WORK *rw) {
  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  fn_8000D260();
  rw->Rno0 = 1;
  rw->Cur = 0;
  rw->Flg10 = 0;
  Res0_tex_load();
  Bg_set_mode(2, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  Res_spr_set(&RES_SPR_W[0], &RES_SPR_D[0], 0x1EF0015, 0x808080);
  Res_spr_set(&RES_SPR_W[1], &RES_SPR_D[1], 0x1EF0015, 0x808080);
  RES_SPR_W[1].pParent = &RES_SPR_W[0];
  Res_spr_set(&RES_SPR_W[2], &RES_SPR_D[5], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[3], &RES_SPR_D[6], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[4], &RES_SPR_D[7], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[5], &RES_SPR_D[8], 0x1F00016, 0x808080);
  RES_SPR_W[5].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[20], &RES_SPR_D[17], 0x1F00016, 0x808080);
  RES_SPR_W[20].Flg &= ~1;
  RES_SPR_W[20].pParent = &RES_SPR_W[5];
  Res_spr_set(&RES_SPR_W[6], &RES_SPR_D[9], 0x1F00016, 0x808080);
  RES_SPR_W[6].Flg |= 0xC;
  Res_spr_set(&RES_SPR_W[21], &RES_SPR_D[25], 0x1F10017, 0x808080);
  RES_SPR_W[21].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[22], &RES_SPR_D[26], 0x1F10017, 0x808080);
  RES_SPR_W[22].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[23], &RES_SPR_D[27], 0x1F10017, 0x808080);
  RES_SPR_W[23].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[24], &RES_SPR_D[28], 0x1F10017, 0x808080);
  RES_SPR_W[24].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[7], &RES_SPR_D[10], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ASSAULT_RIFLE)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[7], 0x404040);
    RES_SPR_W[21].Flg |= 1;
  }
  RES_SPR_W[7].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[8], &RES_SPR_D[11], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_GATLING_GUN)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[8], 0x404040);
    RES_SPR_W[22].Flg |= 1;
  }
  RES_SPR_W[8].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[9], &RES_SPR_D[12], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ROCKET_LAUNCHER)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[9], 0x404040);
    RES_SPR_W[23].Flg |= 1;
  }
  RES_SPR_W[9].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[10], &RES_SPR_D[13], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[10], 0x404040);
    RES_SPR_W[24].Flg |= 1;
  }
  RES_SPR_W[10].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[11], &RES_SPR_D[14], 0x1F10017, 0x808080);
  RES_SPR_W[11].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[12], &RES_SPR_D[15], 0x1F10017, 0x808080);
  RES_SPR_W[12].Flg |= 0xA;
  RES_SPR_W[12].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[13], &RES_SPR_D[19], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[14], &RES_SPR_D[20], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[15], &RES_SPR_D[21], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[16], &RES_SPR_D[22], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[17], &RES_SPR_D[23], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[18], &RES_SPR_D[24], 0x1F00016, 0x808080);
  RES_SPR_D[18].y++;
  Res_spr_set(&RES_SPR_W[19], &RES_SPR_D[18], 0x1F00016, 0x808080);
  RES_SPR_W[19].Flg |= 0xA;
}

void Res0_move(RESULT_WORK *rw) {
  ulong i;

  switch (rw->Rno1) {
  case 0:
    rw->Rno1 = 1;
    rw->Timer = 0;
  case 1:
    if ((G.Padd_trg & PADD_LEFT) || (G.Padd_trg & PADD_RIGHT)) {
      rw->Timer++;
      rw->Timer = rw->Timer & 1;
      RES_SPR_W[0x13].Flg |= 0xA;
      Snd_se_stad(4, 0, 0, 0);
    }
    RES_SPR_W[0x13].x = rw->Timer * 116 + 74;
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(5, 0, 0, 0);
      rw->Rno0 = 2;
    } else if (G.Key_trg & KEY_CONFIRM) {
      Snd_se_stad(6, 0, 0, 0);
      if (rw->Timer != 0) {
        rw->Rno0 = 2;
      } else {
        rw->Rno1 = 2;
        RES_SPR_W[0x13].Flg &= ~1;
        RES_SPR_W[5].Flg |= 1;
        RES_SPR_W[0x14].Flg |= 1;
        i = 6;
        do {
          RES_SPR_W[i + 6].Flg |= 1;
          i--;
        } while (i != 0);
        rw->Flg10 |= 0x28;
      }
    }
    break;
  case 2:
    Res_shop(rw);
    if (rw->Rno0 == 2) {
      rw->Rno0 = 1;
      rw->Rno1 = 0;
      rw->Rno2 = 0;
      RES_SPR_W[0x13].Flg |= 1;
      RES_SPR_W[5].Flg &= ~1;
      RES_SPR_W[0x14].Flg &= ~1;
      i = 6;
      do {
        RES_SPR_W[i + 6].Flg &= ~1;
        i--;
      } while (i != 0);
      rw->Flg10 &= ~0x28;
    }
    break;
  }
}

void Res0_exit(RESULT_WORK *rw) {
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res0_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res0_tex_load(void) {
  File_load("bio19/data_u/etc2/res0_bgU.tim", RES_TIM_ADR);
  File_load("bio19/data_u/etc2/res0_obU.tim", Free_work_buf + 0xE0000);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(Free_work_buf + 0xE0000);
}

void (*Res1_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res1_init, Res1_move, Res1_exit
};

static short Res_text_pos[10] = {
    32, 37, 140, 62, 176, 81, 140, 100, 140, 123
};

RES_SPR_DATA Res1_spr_data[22] = {
    {34, 13, 128, 24, 0, 0, 0x1, 0x1, 0, 0},
    {0, 0, 128, 24, 0, 24, 0x1, 0x1, 0, 0},
    {237, 73, 128, 32, 0, 56, 0x1, 0x1, 0, 0},
    {0, 0, 128, 24, 0, 96, 0, 0, 0, 0},
    {0, 0, 128, 24, 0, 120, 0, 0, 0, 0},
    {37, 62, 128, 16, 0, 0, 0, 0, 0, 0},
    {37, 81, 128, 16, 0, 16, 0, 0, 0, 0},
    {37, 100, 128, 16, 0, 32, 0, 0, 0, 0},
    {75, 123, 128, 16, 0, 48, 0, 0, 0, 0},
    {0, 0, 128, 16, 0, 64, 0, 0, 0, 0},
    {22, 141, 56, 48, 0, 48, 0, 0, 0, 0},
    {78, 141, 56, 48, 56, 0, 0, 0, 0, 0},
    {134, 141, 56, 48, 0, 0, 0, 0, 0, 0},
    {190, 141, 56, 48, 56, 48, 0, 0, 0, 0},
    {246, 141, 56, 40, 0, 96, 0, 0, 0, 0},
    {20, 141, 56, 48, 56, 96, 0, 0, 0, 0},
    {0, 0, 64, 16, 0, 128, 0, 0, 0, 0},
    {0, 0, 26, 16, 0, 128, 0, 0, 0, 0},
    {25, 137, 56, 48, 0, 132, 0, 0, 0, 0},
    {81, 137, 56, 48, 0, 132, 0, 0, 0, 0},
    {137, 137, 56, 48, 0, 132, 0, 0, 0, 0},
    {193, 137, 56, 48, 0, 132, 0, 0, 0, 0},
};

void Res1_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res1_rtn_tbl[rw->Rno0](rw);
  Res1_disp(rw);
}

void Res1_disp(RESULT_WORK *rw) {
  long n;
  long h;
  long m;
  long s;

  n = G.Time_limit;
  Print_mode_set(0xFF, 0, 0x102);
  Res_spr_disp(&RES_SPR_W[0], 7);
  Res_spr_disp(&RES_SPR_W[1], 7);
  Res_spr_disp(&RES_SPR_W[2], 7);
  Res_spr_disp(&RES_SPR_W[3], 7);
  Res_spr_disp(&RES_SPR_W[4], 7);
  Res_spr_disp(&RES_SPR_W[5], 7);
  Res_spr_disp(&RES_SPR_W[6], 7);
  Res_spr_disp(&RES_SPR_W[7], 7);
  Res_spr_disp(&RES_SPR_W[8], 7);
  Res_spr_disp(&RES_SPR_W[9], 7);
  Res_spr_disp(&RES_SPR_W[10], 7);
  Res_spr_disp(&RES_SPR_W[11], 7);
  Res_spr_disp(&RES_SPR_W[12], 6);
  Res_spr_disp(&RES_SPR_W[13], 7);
  Res_spr_disp(&RES_SPR_W[14], 7);
  Res_spr_disp(&RES_SPR_W[15], 7);
  Res_spr_disp(&RES_SPR_W[16], 7);
  Res_spr_disp(&RES_SPR_W[21], 2);
  Res_spr_disp(&RES_SPR_W[22], 2);
  Res_spr_disp(&RES_SPR_W[23], 2);
  Res_spr_disp(&RES_SPR_W[24], 2);
  switch (PL->Id) {
  case PL_CARLOS:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_carlos_str);
    break;
  case PL_NICHOLAI:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_nicholai_str);
    break;
  case PL_MIKHAIL:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_mikhail_str);
    break;
  }
  if (rw->Flg10 & 2) {
    h = n / 3600;
    n -= h * 3600;
    m = n / 60;
    n -= m * 60;
    s = n;
    Print14(Res_text_pos[2], Res_text_pos[3], Res_time_fmt, h / 10, h % 10,
                m / 10, m % 10, s / 10, s % 10);
  }
  if (rw->Flg10 & 0x10) {
    Print14(Res_text_pos[4], Res_text_pos[5], Res_grade_fmt, Res_grade_char[rw->Grade]);
  }
  if (rw->Flg10 & 4) {
    Print_mode_set(0xFF, 0, 0x4102);
    n = RES_SCORE(rw);
    Print14(Res_text_pos[6], Res_text_pos[7], Res_score_fmt, n);
  }
  Print_mode_set(0xFF, 0, 0x4102);
  Print14(Res_text_pos[8], Res_text_pos[9], Res_score_fmt, G.Total_money);
}

void Res1_init(RESULT_WORK *rw) {
  long n;

  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  rw->Rno0 = 1;
  rw->Cur = 0;
  Res1_tex_load();
  Bg_set_mode(2, 0);
  File_load("bio19/sound/bgm/main3d.bgm", WORK_TOP - 0x2C00);
  Snd_seq_adrs_set(0, 0x3D, WORK_TOP - 0x2C00);
  n = File_load("bio19/sound/bgm/main3d.vb", Snd_vb_buf);
  Snd_vb_trans(5, n, Snd_vb_buf);
  SndAllPop();
  Misc_BgmFileRead("bio19/data/sound/main3d.bgm", 0);
  SndSyncLoadBGM();
  Snd_bank_load(0, 0xD, (ulong *)(WORK_TOP + 0x1200), Free_work_buf + 0x160000);
  Snd_se_stad(0x500, 0, 0, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  rw->Flg10 = 0;
  Res_spr_set(&RES_SPR_W[0], RES1_SPR_D, 0x1EF0015, 0x808080);
  Res_spr_set(&RES_SPR_W[1], &RES1_SPR_D[1], 0x1EF0015, 0x808080);
  RES_SPR_W[1].pParent = &RES_SPR_W[0];
  Res_spr_set(&RES_SPR_W[2], &RES1_SPR_D[5], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[3], &RES1_SPR_D[6], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[4], &RES1_SPR_D[7], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[5], &RES1_SPR_D[8], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[6], &RES1_SPR_D[2], 0x1EF0015, 0x808080);
  RES_SPR_W[6].Flg |= 0xC;
  RES_SPR_W[6].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[21], &RES1_SPR_D[18], 0x1F10017, 0x808080);
  RES_SPR_W[21].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[22], &RES1_SPR_D[19], 0x1F10017, 0x808080);
  RES_SPR_W[22].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[23], &RES1_SPR_D[20], 0x1F10017, 0x808080);
  RES_SPR_W[23].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[24], &RES1_SPR_D[21], 0x1F10017, 0x808080);
  RES_SPR_W[24].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[7], &RES1_SPR_D[10], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ASSAULT_RIFLE)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[7], 0x404040);
    RES_SPR_W[21].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[8], &RES1_SPR_D[11], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_GATLING_GUN)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[8], 0x404040);
    RES_SPR_W[22].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[9], &RES1_SPR_D[12], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ROCKET_LAUNCHER)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[9], 0x404040);
    RES_SPR_W[23].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[10], &RES1_SPR_D[13], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[10], 0x404040);
    RES_SPR_W[24].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[11], &RES1_SPR_D[14], 0x1F10017, 0x808080);
  Res_spr_set(&RES_SPR_W[12], &RES1_SPR_D[15], 0x1F10017, 0x808080);
  RES_SPR_W[12].Flg |= 0xA;
  RES_SPR_W[12].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[13], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[13].pParent = &RES_SPR_W[2];
  Res_spr_set(&RES_SPR_W[14], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[14].pParent = &RES_SPR_W[3];
  Res_spr_set(&RES_SPR_W[15], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[15].pParent = &RES_SPR_W[4];
  Res_spr_set(&RES_SPR_W[16], &RES1_SPR_D[17], 0x1F00016, 0x808080);
  RES_SPR_W[16].pParent = &RES_SPR_W[5];
  rw->x18 = 0;
  if (Flg_ck(G.Scenario_flg, 0x18)) {
    rw->x18 = 100;
  }
  Res_grade_set(rw);
}

void Res1_move(RESULT_WORK *rw) {
  short i;

  switch (rw->Rno1) {
  case 0:
    rw->Timer = 30;
    rw->Rno1 = 1;
  case 1:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 1;
      rw->Timer = 20;
      rw->Rno1 = 2;
    }
    break;
  case 2:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 2;
      rw->Timer = 20;
      rw->Rno1 = 3;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 3:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 0x10;
      rw->Timer = 20;
      rw->Rno1 = 4;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 4:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 4;
      rw->Timer = 30;
      rw->Rno1 = 5;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 5:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 8;
      rw->Rno1 = 6;
      rw->Price = RES_SCORE(rw);
      if (rw->Price == 0) {
        rw->Rno1 = 7;
      }
      rw->Timer = 0;
    }
    break;
  case 6:
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    rw->Timer++;
    if (rw->Timer & 1) {
      Snd_se_stad(0xA, 0, 0, 0);
    }
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      rw->Rno1 = 7;
      G.Total_money += rw->Price;
      if (G.Total_money > 999999) {
        G.Total_money = 999999;
      }
    }
    break;
  case 7:
    rw->Rno1 = 8;
    RES_SPR_W[0xC].Flg |= 1;
    Snd_se_stad(0xD, 0, 0, 0);
    i = PL->Id - 8;
    if (G.Best_reward[i] < RES_SCORE(rw)) {
      RES_SPR_W[6].Flg |= 1;
      G.Best_time[i] = G.Time_limit;
      G.Best_grade[i] = rw->Grade;
      G.Best_reward[i] = RES_SCORE(rw);
    }
    fn_8014BD3C(i, G.Time_limit, RES_SCORE(rw));
  case 8:
    Res_shop(rw);
    break;
  }
}

void (*Res2_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res2_init, Res2_move, Res2_exit
};

void Res1_exit(RESULT_WORK *rw) {
  Snd.Bgm[0].Fade = 2;
  Snd.Bgm[0].Vol = 15791;
  Snd.Bgm[0].Step = 592;
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res1_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res1_tex_load(void) {
  File_load("bio19/data_u/etc2/res0_bgU.tim", RES_TIM_ADR);
  File_load("bio19/data_u/etc2/res0_obU.tim", Free_work_buf + 0xE0000);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(Free_work_buf + 0xE0000);
}

void Res_shop(RESULT_WORK *rw) {
  uchar *pMes;

  switch (rw->Rno2) {
  case 0:
    pMes = Res_mes_data + Res_mes_ofs[rw->Cur + 1];
    Mess_set(0xB90000, MESA_SRC_PTR | 0x402, pMes, 0);
    rw->Rno2 = 1;
  case 1:
    if (G.Padd_trg & PADD_LEFT) {
      rw->Cur--;
      if (rw->Cur < 0) {
        rw->Cur = 4;
      }
      Moji.Mess_flg = 0;
      pMes = Res_mes_data + Res_mes_ofs[rw->Cur + 1];
      Mess_set(0xB90000, MESA_SRC_PTR | 0x402, pMes, 0);
      RES_SPR_W[0xC].x = rw->Cur * 56 + 20;
      RES_SPR_W[0xC].Flg |= 0xA;
      Snd_se_stad(4, 0, 0, 0);
    }
    if (G.Padd_trg & PADD_RIGHT) {
      rw->Cur++;
      if (rw->Cur > 4) {
        rw->Cur = 0;
      }
      Moji.Mess_flg = 0;
      pMes = Res_mes_data + Res_mes_ofs[rw->Cur + 1];
      Mess_set(0xB90000, MESA_SRC_PTR | 0x402, pMes, 0);
      RES_SPR_W[0xC].x = rw->Cur * 56 + 20;
      RES_SPR_W[0xC].Flg |= 0xA;
      Snd_se_stad(4, 0, 0, 0);
    }
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(5, 0, 0, 0);
      rw->Rno0++;
      Moji.Mess_flg = 0;
    } else if (G.Key_trg & KEY_CONFIRM) {
      if (rw->Cur == 4) {
        rw->Rno0++;
        Snd_se_stad(6, 0, 0, 0);
        Moji.Mess_flg = 0;
      } else if (Flg_ck(&G.Bonus_flg, Res_buy_flg.b[rw->Cur])) {
        Moji.Mess_flg = 0;
        pMes = Res_mes_data + Res_mes_ofs[7];
        Mess_set(0xB90000, MESA_SRC_PTR | 0x402, pMes, 0);
        Snd_se_stad(7, 0, 0, 0);
      } else if (G.Total_money < Res_buy_price[rw->Cur]) {
        Moji.Mess_flg = 0;
        pMes = Res_mes_data + Res_mes_ofs[6];
        Mess_set(0xB90000, MESA_SRC_PTR | 0x402, pMes, 0);
        Snd_se_stad(7, 0, 0, 0);
      } else {
        rw->Rno2 = 2;
        Moji.Mess_flg = 0;
        pMes = Res_mes_data + Res_mes_ofs[0];
        Mess_set(0xB90000, MESA_SRC_PTR | 2, pMes, 0);
        Snd_se_stad(6, 0, 0, 0);
      }
    }
    break;
  case 2:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      switch (G.Select) {
      case 0:
        rw->Rno2 = 3;
        rw->Price = Res_buy_price[rw->Cur];
        rw->Timer = 0;
        Flg_on(&G.Bonus_flg, Res_buy_flg.b[rw->Cur]);
        Res_spr_col_set((uchar *)&RES_SPR_W[rw->Cur + 7], 0x404040);
        RES_SPR_W[rw->Cur + 0x15].Flg |= 1;
        Snd_se_stad(0xB, 0, 0, 0);
        break;
      case 1:
        rw->Rno2 = 0;
        break;
      }
    }
    break;
  case 3:
    G.Total_money--;
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno2 = 0;
      break;
    }
    G.Total_money--;
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno2 = 0;
      break;
    }
    G.Total_money--;
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno2 = 0;
      break;
    }
    rw->Timer++;
    if (rw->Timer & 1) {
      Snd_se_stad(0xA, 0, 0, 0);
    }
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      rw->Rno2 = 0;
      G.Total_money -= rw->Price;
    }
    break;
  }
}

void Res2_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res2_rtn_tbl[rw->Rno0](rw);
  Res2_disp(rw);
}

void Res2_disp(RESULT_WORK *rw) {
  long n;

  n = G.Time_limit;
  Print_mode_set(0xFF, 0, 0x102);
  Res_spr_disp(&RES_SPR_W[0], 7);
  Res_spr_disp(&RES_SPR_W[1], 7);
  Res_spr_disp(&RES_SPR_W[2], 7);
  Res_spr_disp(&RES_SPR_W[3], 7);
  Res_spr_disp(&RES_SPR_W[4], 7);
  Res_spr_disp(&RES_SPR_W[5], 7);
  Res_spr_disp(&RES_SPR_W[6], 7);
  Res_spr_disp(&RES_SPR_W[7], 7);
  Res_spr_disp(&RES_SPR_W[8], 7);
  Res_spr_disp(&RES_SPR_W[9], 7);
  Res_spr_disp(&RES_SPR_W[10], 7);
  Res_spr_disp(&RES_SPR_W[11], 7);
  Res_spr_disp(&RES_SPR_W[12], 6);
  Res_spr_disp(&RES_SPR_W[13], 7);
  Res_spr_disp(&RES_SPR_W[14], 7);
  Res_spr_disp(&RES_SPR_W[15], 7);
  Res_spr_disp(&RES_SPR_W[16], 7);
  Res_spr_disp(&RES_SPR_W[21], 2);
  Res_spr_disp(&RES_SPR_W[22], 2);
  Res_spr_disp(&RES_SPR_W[23], 2);
  Res_spr_disp(&RES_SPR_W[24], 2);
  switch (PL->Id) {
  case PL_CARLOS:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_carlos_str);
    break;
  case PL_NICHOLAI:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_nicholai_str);
    break;
  case PL_MIKHAIL:
    Print14(Res_text_pos[0], Res_text_pos[1], Res_mikhail_str);
    break;
  }
  if (rw->Flg10 & 2) {
    Print14(Res_text_pos[2], Res_text_pos[3], Res_no_time_str);
  }
  if (rw->Flg10 & 0x10) {
    Print14(Res_text_pos[4], Res_text_pos[5], Res_grade_fmt, Res_grade_char[rw->Grade]);
  }
  if (rw->Flg10 & 4) {
    Print_mode_set(0xFF, 0, 0x4102);
    n = G.Score / 2;
    Print14(Res_text_pos[6], Res_text_pos[7], Res_score_fmt, n);
  }
  Print_mode_set(0xFF, 0, 0x4102);
  Print14(Res_text_pos[8], Res_text_pos[9], Res_score_fmt, G.Total_money);
}

void Res2_init(RESULT_WORK *rw) {
  long n;

  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  rw->Rno0 = 1;
  rw->Cur = 0;
  Res2_tex_load();
  Bg_set_mode(2, 0);
  File_load("bio19/data/sound/main3d.bgm", WORK_TOP - 0x2C00);
  Snd_seq_adrs_set(0, 0x3D, WORK_TOP - 0x2C00);
  n = File_load("bio19/data/sound/main3d.vb", Snd_vb_buf);
  Snd_vb_trans(5, n, Snd_vb_buf);
  SndAllPop();
  Misc_BgmFileRead("bio19/data/sound/main3d.bgm", 0);
  SndSyncLoadBGM();
  Snd_bank_load(0, 0xD, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
  Snd_se_stad(0x500, 0, 0, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  rw->Flg10 = 0;
  Res_spr_set(&RES_SPR_W[0], RES1_SPR_D, 0x1EF0015, 0x808080);
  Res_spr_set(&RES_SPR_W[1], &RES1_SPR_D[1], 0x1EF0015, 0x808080);
  RES_SPR_W[1].pParent = &RES_SPR_W[0];
  Res_spr_set(&RES_SPR_W[2], &RES1_SPR_D[5], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[3], &RES1_SPR_D[6], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[4], &RES1_SPR_D[7], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[5], &RES1_SPR_D[8], 0x1F00016, 0x808080);
  Res_spr_set(&RES_SPR_W[6], &RES1_SPR_D[2], 0x1EF0015, 0x808080);
  RES_SPR_W[6].Flg |= 0xC;
  RES_SPR_W[6].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[21], &RES1_SPR_D[18], 0x1F10017, 0x808080);
  RES_SPR_W[21].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[22], &RES1_SPR_D[19], 0x1F10017, 0x808080);
  RES_SPR_W[22].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[23], &RES1_SPR_D[20], 0x1F10017, 0x808080);
  RES_SPR_W[23].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[24], &RES1_SPR_D[21], 0x1F10017, 0x808080);
  RES_SPR_W[24].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[7], &RES1_SPR_D[10], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ASSAULT_RIFLE)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[7], 0x404040);
    RES_SPR_W[21].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[8], &RES1_SPR_D[11], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_GATLING_GUN)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[8], 0x404040);
    RES_SPR_W[22].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[9], &RES1_SPR_D[12], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_ROCKET_LAUNCHER)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[9], 0x404040);
    RES_SPR_W[23].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[10], &RES1_SPR_D[13], 0x1F10017, 0x808080);
  if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO)) {
    Res_spr_col_set((uchar *)&RES_SPR_W[10], 0x404040);
    RES_SPR_W[24].Flg |= 1;
  }
  Res_spr_set(&RES_SPR_W[11], &RES1_SPR_D[14], 0x1F10017, 0x808080);
  Res_spr_set(&RES_SPR_W[12], &RES1_SPR_D[15], 0x1F10017, 0x808080);
  RES_SPR_W[12].Flg |= 0xA;
  RES_SPR_W[12].Flg &= ~1;
  Res_spr_set(&RES_SPR_W[13], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[13].pParent = &RES_SPR_W[2];
  Res_spr_set(&RES_SPR_W[14], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[14].pParent = &RES_SPR_W[3];
  Res_spr_set(&RES_SPR_W[15], &RES1_SPR_D[16], 0x1F00016, 0x808080);
  RES_SPR_W[15].pParent = &RES_SPR_W[4];
  Res_spr_set(&RES_SPR_W[16], &RES1_SPR_D[17], 0x1F00016, 0x808080);
  RES_SPR_W[16].pParent = &RES_SPR_W[5];
  Res_grade_set(rw);
}

void Res2_move(RESULT_WORK *rw) {
  switch (rw->Rno1) {
  case 0:
    rw->Timer = 30;
    rw->Rno1 = 1;
  case 1:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 1;
      rw->Timer = 20;
      rw->Rno1 = 2;
    }
    break;
  case 2:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 2;
      rw->Timer = 20;
      rw->Rno1 = 3;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 3:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 0x10;
      rw->Timer = 20;
      rw->Rno1 = 4;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 4:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 4;
      rw->Timer = 30;
      rw->Rno1 = 5;
      Snd_se_stad(0xC, 0, 0, 0);
    }
    break;
  case 5:
    if (rw->Timer-- == 0) {
      rw->Flg10 |= 8;
      rw->Rno1 = 6;
      rw->Price = G.Score / 2;
      if (rw->Price == 0) {
        rw->Rno1 = 7;
      }
      rw->Timer = 0;
    }
    break;
  case 6:
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    G.Total_money++;
    if (G.Total_money > 999999) {
      G.Total_money = 999999;
      rw->Price = 1;
    }
    rw->Price--;
    if (rw->Price == 0) {
      rw->Rno1 = 7;
      break;
    }
    rw->Timer++;
    if (rw->Timer & 1) {
      Snd_se_stad(0xA, 0, 0, 0);
    }
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      rw->Rno1 = 7;
      G.Total_money += rw->Price;
      if (G.Total_money > 999999) {
        G.Total_money = 999999;
      }
    }
    break;
  case 7:
    rw->Rno1 = 8;
    RES_SPR_W[0xC].Flg |= 1;
    Snd_se_stad(0xD, 0, 0, 0);
  case 8:
    Res_shop(rw);
    break;
  }
}

void (*Res3_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res3_init, Res3_move, Res3_exit
};

short Res3_text_pos[] = {
    11, 32, 19, 48, 45, 64, 19, 84,
    75, 100, 19, 120, 81, 136
};

void Res2_exit(RESULT_WORK *rw) {
  Snd.Bgm[0].Fade = 2;
  Snd.Bgm[0].Vol = 15791;
  Snd.Bgm[0].Step = 592;
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res2_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res2_tex_load(void) {
  File_load("bio19/data_u/etc2/res0_bgU.tim", RES_TIM_ADR);
  File_load("bio19/data_u/etc2/res0_obU.tim", Free_work_buf + 0xE0000);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(Free_work_buf + 0xE0000);
}

void Res3_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res3_rtn_tbl[rw->Rno0](rw);
  Res3_disp(rw);
}

void Res3_disp(RESULT_WORK *rw) {
  long t;
  long h;
  long m;
  long sec;
  long f;

  t = G.Game_time;
  if (t < 21600000) {
    h = t / 216000;
    t -= h * 216000;
    m = t / 3600;
    t -= m * 3600;
    sec = t / 60;
    t -= sec * 60;
    f = t * 100 / 60;
  } else {
    h = 99;
    m = 59;
    sec = 59;
    f = 99;
  }
  Print_mode_set(0xFF, 0, 0x102);
  Print14(Res3_text_pos[2], Res3_text_pos[3], Res_time_str);
  Print14(Res3_text_pos[4], Res3_text_pos[5], Res_time_fmt, h / 10, h % 10,
              m / 10, m % 10, sec / 10, sec % 10);
  if (rw->Xc == 1) {
    Print14(Res3_text_pos[6], Res3_text_pos[7], "Number of Save");
    Print14(Res3_text_pos[8], Res3_text_pos[9], Res_save_cnt_fmt, rw->Xc / 10,
                rw->Xc % 10);
  } else {
    Print14(Res3_text_pos[6], Res3_text_pos[7], "Number of Saves");
    Print14(Res3_text_pos[8], Res3_text_pos[9], Res_save_cnt_fmt, rw->Xc / 10,
                rw->Xc % 10);
  }
  if (!(G.System_flg & SYS_EASY)) {
    Print14(Res3_text_pos[10], Res3_text_pos[11], Res_grade_str);
    Print14(Res3_text_pos[12], Res3_text_pos[13], Res_grade_fmt,
                Res_grade_char[rw->Grade]);
  }
}

void Res3_init(RESULT_WORK *rw) {
  long n;

  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  rw->Rno0 = 1;
  File_load("bio19/sound/bgm/sub_2a.bgm", WORK_TOP - 0x10000 + 0x7C00);
  Snd_seq_adrs_set(1, 0x2A, WORK_TOP - 0x10000 + 0x7C00);
  n = File_load("bio19/sound/bgm/sub_2a.vb", Snd_vb_buf);
  Snd_vb_trans(6, n, Snd_vb_buf);
  Misc_BgmFileRead("bio19/data/sound/sub_2a.bgm", 1);
  SndSyncLoadBGM();
  Res3_tex_load();
  Bg_set_mode(2, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  rw->Xc = G.Save_cnt;
  Res3_grade_set(rw);
}

void Res3_move(RESULT_WORK *rw) {
  if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
    rw->Rno0 = 2;
  }
  if (G.Padd_trg & PADD_START) {
    rw->Rno0 = 2;
  }
}

void Res3_exit(RESULT_WORK *rw) {
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res3_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res3_tex_load(void) {
  if (Flg_ck(G.Scenario_flg, 0x58) == 0) {
    File_load("bio19/data_u/etc2/res5_bgU.tim", RES_TIM_ADR);
  } else {
    File_load("bio19/data_u/etc2/res3_bgU.tim", RES_TIM_ADR);
  }
  File_load("bio19/data_u/etc2/res0_obU.tim", Free_work_buf + 0xE0000);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(Free_work_buf + 0xE0000);
}

void (*Res4_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res4_init, Res4_move, Res4_exit
};

char Res4_bg_name[] = "bio19/data_u/etc2/res4_bgU.tim";

void (*Res5_rtn_tbl[3])(RESULT_WORK *rw) = {
    Res5_init, Res5_move, Res5_exit
};

char Res5_bgm_name[] = "bio19/data/sound/main33.bgm";
char Res5_vb_name[] = "bio19/data/sound/main33.vb";

void Res4_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res4_rtn_tbl[rw->Rno0](rw);
  Res4_disp(rw);
}

void Res4_disp(RESULT_WORK *rw) {
  ulong t = G.Game_time;

  Print_mode_set(0xFF, 0, 0x102);
}

void Res4_init(RESULT_WORK *rw) {
  uchar *p;

  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  rw->Rno0 = 1;
  Res4_tex_load();
  Bg_set_mode(2, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 15);
  Snd_se_stad(0x600, 0, 0, 0);
  Flg_on(&G.Bonus_flg, BONUS_EXTRA_GAME);
  Moji.Mess_flg = 0;
  p = Res_mes_data + Res_mes_ofs[8];
  Mess_set(0xB90000, MESA_SRC_PTR | 0x402, p, 0);
}

void Res4_move(RESULT_WORK *rw) {
  if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
    rw->Rno0 = 2;
  }
  if (G.Padd_trg & PADD_START) {
    rw->Rno0 = 2;
  }
}

void Res4_exit(RESULT_WORK *rw) {
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res4_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res4_tex_load(void) {
  File_load(Res4_bg_name, RES_TIM_ADR);
  File_load("bio19/data_u/etc2/res0_obU.tim", Free_work_buf + 0xE0000);
  *(ushort *)&G.Ctpage = Swap16(0xF15);
  Tim_page_load(Free_work_buf + 0xE0000);
}

void Res5_main(void) {
  RESULT_WORK *rw = (RESULT_WORK *)Result_work;

  Res5_rtn_tbl[rw->Rno0](rw);
  Res5_disp(rw);
}

void Res5_disp(RESULT_WORK *rw) {
  ulong t = G.Game_time;

  Print_mode_set(0xFF, 0, 0x102);
}

void Res5_init(RESULT_WORK *rw) {
  long n;

  Task_suspend(0);
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  rw->pBuf = Free_work_buf + 0xE0000;
  rw->Rno0 = 1;
  Res5_pic_load();
  File_load(Res5_bgm_name, WORK_TOP - 0x2C00);
  Snd_seq_adrs_set(0, 0x33, WORK_TOP - 0x2C00);
  n = File_load((char *)Res5_vb_name, Snd_vb_buf);
  Snd_vb_trans(5, n, Snd_vb_buf);
  Misc_BgmFileRead(Res5_bgm_name, 0);
  SndSyncLoadBGM();
  Snd_se_stad(0x500, 0, 0, 0);
  Bg_set_mode(2, 0);
  Fade_set(1, 5, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  Flg_on(&G.Bonus_flg, BONUS_EXTRA_GAME);
}

void Res5_move(RESULT_WORK *rw) {
  switch (rw->Rno1) {
  case 0:
    Fade_set(0, 1, 2, 2, 0xFFFFFF, 0, 90);
    while (!(Fade_status(0) & 4)) {
      Print_mode_set(0xFF, 0, 0x102);
      Print14(121, 107, "EPILOGUE");
      Task_sleep(1);
    }
    rw->Rno1 = 1;
    rw->Timer = 90;
  case 1:
    rw->Timer--;
    if (rw->Timer == 0) {
      rw->Rno1 = 2;
    }
    Print_mode_set(0xFF, 0, 0x102);
    Print14(121, 107, "EPILOGUE");
    break;
  case 2:
    Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 90);
    while (!(Fade_status(0) & 4)) {
      Print_mode_set(0xFF, 0, 0x102);
      Print14(121, 107, "EPILOGUE");
      Task_sleep(1);
    }
    rw->Rno1 = 3;
    Fade_set(1, 5, 0, 2, 0, 0, 1);
  case 3:
    Fade_set(0, 1, 2, 2, 0xFFFFFF, 0, 60);
    while (!(Fade_status(0) & 4)) {
      Task_sleep(1);
    }
    rw->Rno1 = 4;
    break;
  case 4:
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      if (G.Clear_cnt != 7) {
        rw->Rno0 = 2;
      } else {
        rw->Rno1 = 5;
      }
    }
    if (G.Padd_trg & PADD_START) {
      if (G.Clear_cnt != 7) {
        rw->Rno0 = 2;
      } else {
        rw->Rno1 = 5;
      }
    }
    break;
  case 5:
    Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 90);
    while (!(Fade_status(0) & 4)) {
      Task_sleep(1);
    }
    rw->Rno1 = 6;
    File_load_part(Res_ombg_name, RES_TIM_ADR, Res_pic_tbl[8].Ofs << 11,
                Res_pic_tbl[8].Size);
    Bg_set_mode(2, 0);
    break;
  case 6:
    Fade_set(0, 1, 2, 2, 0xFFFFFF, 0, 60);
    while (!(Fade_status(0) & 4)) {
      Task_sleep(1);
    }
    rw->Rno1 = 7;
  case 7:
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      rw->Rno0 = 2;
    }
    if (G.Padd_trg & PADD_START) {
      rw->Rno0 = 2;
    }
    break;
  }
}

void Res5_exit(RESULT_WORK *rw) {
  Snd.Bgm[0].Fade = 2;
  Snd.Bgm[0].Vol = 15791;
  Snd.Bgm[0].Step = 592;
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 30);
  while (!(Fade_status(0) & 4)) {
    Res5_disp(rw);
    Task_sleep(1);
  }
  Moji.Mess_flg = 0;
  Main.Vloop = rw->x17;
  Task_signal(0);
  Task_exit();
}

void Res5_pic_load(void) {
  uchar No = G.Clear_cnt;

  File_load_part(Res_ombg_name, RES_TIM_ADR, Res_pic_tbl[No].Ofs << 11,
              Res_pic_tbl[No].Size);
}

void Res_spr_set(RES_SPR *p, RES_SPR_DATA *d, ulong c, ulong rgb) {
  SPRT *pS;
  RES_TP *pT;
  ulong x;
  long tx;
  long ty;

  p->Flg = 1;
  p->Timer = 0;
  p->pParent = NULL;
  p->x = d->x;
  p->y = d->y;
  p->Ofs_x = d->Ofs_x;
  p->Ofs_y = d->Ofs_y;
  p->Mode = 0xFF;
  pS = &p->Spr[0];
  pT = &p->Tp[0];
  memset(pS, 0, sizeof(SPRT));
  *(ulong *)&pS->r0 = Swap32(rgb);
  setXY0(pS, d->x, d->y);
  setWH(pS, d->w, d->h);
  setUV0(pS, d->u, d->v);
  pS->clut = ((c & 0xFFFF0000) >> 16) << 6;
  SetSemiTrans(pS, d->Abr);
  x = c & 0xFFFF;
  tx = (x << 6) - (x > 15 ? 0x400 : 0);
  ty = x > 15 ? 0x100 : 0;
  pT->w[1] = GetTPage(1, d->Tp, tx, ty);
  p->Spr[1] = *pS;
  p->Tp[1] = *pT;
}

void Res_spr_disp(RES_SPR *p, ulong ot) {
  SPRT *pS;
  RES_SPR *pP;
  RES_TP *pT;

  if (p->Flg & 1) {
    if (p->Flg & 8) {
      p->Flg &= ~8;
      if (p->Flg & 4) {
        p->Mode = 0;
      }
      if (p->Flg & 2) {
        p->Mode = 2;
        p->Timer = 10;
      }
    }
    switch (p->Mode) {
    case 0:
      *(ulong *)&p->Spr[0].r0 += Swap32(0x80808);
      *(ulong *)&p->Spr[1].r0 += Swap32(0x80808);
      if (p->Spr[1].r0 == 0xB0) {
        p->Mode = 1;
      }
      break;
    case 1:
      *(ulong *)&p->Spr[0].r0 -= Swap32(0x80808);
      *(ulong *)&p->Spr[1].r0 -= Swap32(0x80808);
      if (p->Spr[1].r0 == 0x50) {
        p->Mode = 0;
      }
      break;
    case 2:
      if (p->Timer-- == 0) {
        p->Timer = 10;
        p->Mode = 3;
      }
      break;
    case 3:
      if (p->Timer-- == 0) {
        p->Timer = 10;
        p->Mode = 2;
      }
      return;
    }
    pS = &p->Spr[G.Cbuf_id];
    pT = &p->Tp[G.Cbuf_id];
    if (p->pParent) {
      pP = p->pParent;
      p->x = pP->x + pP->Spr[0].w + p->Ofs_x;
      p->y = pP->y + p->Ofs_y;
    }
    setXY0(pS, p->x, p->y);
    Tera_sprt_ft4_set(5, ot, pS, pT->w[1], 10.0f, pS->clut);
  }
}

void Res_spr_col_set(uchar *p, ulong col) {
  *(ulong *)(p + 0x10) &= Swap32(0xFF000000);
  *(ulong *)(p + 0x10) |= Swap32(col);
  *(ulong *)(p + 0x24) &= Swap32(0xFF000000);
  *(ulong *)(p + 0x24) |= Swap32(col);
}

void Res3_grade_set(RESULT_WORK *rw) {
  ulong n;
  ulong a;
  ulong b;
  ulong c;

  a = 0;
  n = G.Save_cnt;
  if (n <= 30) a = 10;
  if (n <= 23) a = 20;
  if (n <= 17) a = 30;
  if (n <= 12) a = 40;
  if (n <= 8) a = 50;
  if (n <= 5) a = 60;
  if (n <= 3) a = 70;
  if (n <= 2) a = 80;
  if (n <= 1) a = 90;
  if (n == 0) a = 100;
  b = 0;
  n = G.Game_time;
  if (n <= 2159940) b = 10;
  if (n <= 1835940) b = 20;
  if (n <= 1547940) b = 30;
  if (n <= 1295940) b = 40;
  if (n <= 1079940) b = 50;
  if (n <= 899940) b = 60;
  if (n <= 755940) b = 70;
  if (n <= 647940) b = 80;
  if (n <= 575940) b = 90;
  if (n <= 539940) b = 100;
  c = 0;
  n = G.Cure_cnt;
  if (n <= 3300) c = 10;
  if (n <= 3100) c = 20;
  if (n <= 2900) c = 30;
  if (n <= 2700) c = 40;
  if (n <= 2500) c = 50;
  if (n <= 2300) c = 60;
  if (n <= 2100) c = 70;
  if (n <= 1900) c = 80;
  if (n <= 1700) c = 90;
  if (n <= 1500) c = 100;
  a = b + a;
  a = c + a;
  rw->Grade = 0;
  if (a >= 50) rw->Grade = 1;
  if (a >= 120) rw->Grade = 2;
  if (a >= 180) rw->Grade = 3;
  if (a >= 230) rw->Grade = 4;
  if (a >= 270) rw->Grade = 5;
  G.Save_cnt = rw->Grade;
  if (G.System_flg & SYS_EASY) {
    G.Save_cnt = 2;
  }
  rw->Score = a;
  {
    uchar Tbl[6] = {'E', 'D', 'C', 'B', 'A', 'S'};

    fn_8014BD40((char)Tbl[G.Save_cnt]);
  }
}

void Res_grade_set(RESULT_WORK *rw) {
  ulong t = G.Score;

  rw->Grade = 0;
  if (t >= 300) {
    rw->Grade = 1;
  }
  if (t >= 600) {
    rw->Grade = 2;
  }
  if (t >= 900) {
    rw->Grade = 3;
  }
  if (t >= 1200) {
    rw->Grade = 4;
  }
  if (t >= 1500) {
    rw->Grade = 5;
  }
}
