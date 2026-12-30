#include "types.h"
#include "main_work.h"
#include "game_work.h"
#include "sys_flg.h"
#include "game_data.h"
#include "prim.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "main.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "mojidisp.h"
#include "tmd.h"
#include "byteorder.h"
#include "libgte.h"

/* Staff roll (staff_r.bin): Staff_roll runs Staff_r_func (init/main/exit). */

typedef struct SR_GROUP {
  SPRT Spr0[2];        /* 0x00 */
  SPRT Spr1[2];        /* 0x28 */
  DR_TPAGE Tp0[2];     /* 0x50 */
  DR_TPAGE Tp1[2];     /* 0x60 */
} SR_GROUP;

typedef struct SR_LINE {
  SPRT Spr[2];         /* 0x00 */
  DR_TPAGE Tp[2];         /* 0x28 */
} SR_LINE;

typedef struct STAFF_R_WORK {
  uchar Rno0;             /* 0x000 */
  uchar Rno1;             /* 0x001 */
  uchar Rno2;             /* 0x002 */
  uchar Rno3;             /* 0x003 */
  ushort Timer;           /* 0x004 */
  ushort Timer2;          /* 0x006 */
  ushort W08;             /* 0x008 */
  ushort W0a;             /* 0x00A */
  ulong Bgm_0c;           /* 0x00C */
  ulong Bgm_10;           /* 0x010 */
  ulong Bgm_14;           /* 0x014 */
  short Line_a;           /* 0x018 */
  short Line_b;           /* 0x01A */
  ushort Rno3_next;       /* 0x01C */
  ushort End_flg;         /* 0x01E */
  ushort W20;             /* 0x020 */
  ushort W22;             /* 0x022 */
  ushort W24;             /* 0x024 */
  uchar pad26[2];
  ulong Cnt_28;           /* 0x028 */
  SR_GROUP Grp[7];        /* 0x02C */
  SR_LINE Line[15];       /* 0x33C */
  SR_LINE Txt[9];         /* 0x684 */
} STAFF_R_WORK;

typedef struct SR_MESS {
  ulong X;                /* 0x00 */
  ulong Y;                /* 0x04 */
  ulong Time;             /* 0x08 */
} SR_MESS;

typedef struct SR_FADE {
  uchar Step;             /* 0x00 */
  uchar pad1[3];
  ulong End;              /* 0x04 */
  uchar Col0[4];          /* 0x08 */
  uchar Col1[4];          /* 0x0C */
} SR_FADE;

typedef struct SR_PAGE {
  uchar Step;             /* 0x00 */
  uchar b1, b2, b3;       /* 0x01 */
  ushort T4;              /* 0x04 */
  ushort T6;              /* 0x06 */
  ushort Page;            /* 0x08 */
  ushort Wa;              /* 0x0A */
  ushort Wc;              /* 0x0C */
  ushort Ot;              /* 0x0E */
  uchar pad10[0x1C - 0x10];
} SR_PAGE;

void Staff_roll(void);
void Staff_r_init(void);
void Staff_r_main(void);
void Staff_r_exit(void);
void Staff_r_part1_init(void);
void Staff_r_part1(void);
void Staff_r_news(void);
void Staff_r_part1_end(void);
void Staff_r_part2_init(void);
void Staff_r_part2(void);
void Staff_r_part2_start(void);
void Staff_r_part2_disp(void);
void Staff_r_page_disp(void);
void Staff_r_line_scroll(void);
void Staff_r_end_pic(void);
void Staff_r_part2_end(void);
void Staff_r_pic_load(void);
void Staff_r_cross_fade(void);

uchar Staff_r_mes_data[552] = {
    0xFA, 0x00, 0xFC, 0xFD, 0xD8, 0x1D, 0x4A, 0x40, 0x00, 0x4A, 0x4B, 0x53, 0x00, 0x53, 0x41, 0x00,
    0x44, 0x3D, 0x52, 0x41, 0x00, 0x3D, 0x00, 0x4E, 0x3D, 0x50, 0x44, 0x41, 0x4E, 0xFC, 0x51, 0x4A,
    0x42, 0x4B, 0x4E, 0x50, 0x51, 0x4A, 0x3D, 0x50, 0x41, 0x00, 0x50, 0x51, 0x4E, 0x4A, 0x00, 0x4B,
    0x42, 0x00, 0x41, 0x52, 0x41, 0x4A, 0x50, 0x4F, 0x01, 0xFD, 0x5F, 0x25, 0x50, 0x00, 0x4F, 0x41,
    0x41, 0x49, 0x4F, 0x00, 0x50, 0x44, 0x3D, 0x50, 0x00, 0x50, 0x44, 0x41, 0x00, 0x2C, 0x4E, 0x41,
    0x4F, 0x45, 0x40, 0x41, 0x4A, 0x50, 0xFC, 0x3D, 0x4A, 0x40, 0x00, 0x50, 0x44, 0x41, 0x00, 0x42,
    0x41, 0x40, 0x41, 0x4E, 0x3D, 0x48, 0x00, 0x3F, 0x4B, 0x51, 0x4A, 0x3F, 0x45, 0x48, 0x00, 0x44,
    0x3D, 0x52, 0x41, 0xFD, 0x5A, 0x4C, 0x3D, 0x4F, 0x4F, 0x41, 0x40, 0x00, 0x46, 0x51, 0x40, 0x43,
    0x41, 0x49, 0x41, 0x4A, 0x50, 0x00, 0x4B, 0x52, 0x41, 0x4E, 0x00, 0x50, 0x44, 0x41, 0xFC, 0x3F,
    0x45, 0x52, 0x45, 0x48, 0x45, 0x3D, 0x4A, 0x4F, 0x00, 0x4B, 0x42, 0x00, 0x2E, 0x3D, 0x3F, 0x3F,
    0x4B, 0x4B, 0x4A, 0x00, 0x1F, 0x45, 0x50, 0x55, 0x01, 0xFD, 0x5A, 0x30, 0x44, 0x41, 0x00, 0x2C,
    0x4E, 0x41, 0x4F, 0x45, 0x40, 0x41, 0x4A, 0x50, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x42, 0x41, 0x40,
    0x41, 0x4E, 0x3D, 0x48, 0xFC, 0x3F, 0x4B, 0x51, 0x4A, 0x3F, 0x45, 0x48, 0x00, 0x44, 0x3D, 0x52,
    0x41, 0x00, 0x4E, 0x51, 0x48, 0x41, 0x40, 0x00, 0x50, 0x44, 0x41, 0xFD, 0x4F, 0x3E, 0x3D, 0x3F,
    0x45, 0x48, 0x48, 0x51, 0x4F, 0x3B, 0x50, 0x41, 0x4E, 0x49, 0x45, 0x4A, 0x3D, 0x50, 0x41, 0xFC,
    0x4B, 0x4C, 0x41, 0x4E, 0x3D, 0x50, 0x45, 0x4B, 0x4A, 0x00, 0x45, 0x4F, 0x00, 0x50, 0x44, 0x41,
    0x00, 0x3E, 0x41, 0x4F, 0x50, 0xFD, 0x44, 0x3F, 0x4B, 0x51, 0x4E, 0x4F, 0x41, 0x00, 0x4B, 0x42,
    0x00, 0x3D, 0x3F, 0x50, 0x45, 0x4B, 0x4A, 0x00, 0x42, 0x4B, 0x4E, 0x00, 0x50, 0x44, 0x45, 0x4F,
    0xFC, 0x41, 0x54, 0x50, 0x4E, 0x41, 0x49, 0x41, 0x00, 0x4F, 0x45, 0x50, 0x51, 0x3D, 0x50, 0x45,
    0x4B, 0x4A, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x44, 0x3D, 0x52, 0x41, 0xFD, 0x63, 0xFC, 0x4F, 0x45,
    0x4A, 0x3F, 0x41, 0x18, 0x00, 0x41, 0x54, 0x41, 0x3F, 0x51, 0x50, 0x41, 0x40, 0x00, 0x45, 0x50,
    0x01, 0xFD, 0x4E, 0x1E, 0x3D, 0x4F, 0x41, 0x40, 0x00, 0x4B, 0x4A, 0x00, 0x50, 0x44, 0x3D, 0x50,
    0x00, 0x42, 0x3D, 0x3F, 0x50, 0x18, 0x00, 0x50, 0x44, 0x41, 0xFC, 0x2E, 0x3D, 0x3F, 0x3F, 0x4B,
    0x4B, 0x4A, 0x00, 0x1F, 0x45, 0x50, 0x55, 0x00, 0x44, 0x3D, 0x4F, 0x00, 0x3E, 0x41, 0x41, 0x4A,
    0xFD, 0x52, 0xFC, 0x48, 0x45, 0x50, 0x41, 0x4E, 0x3D, 0x48, 0x48, 0x55, 0x00, 0x53, 0x45, 0x4C,
    0x41, 0x40, 0x00, 0x4B, 0x42, 0x42, 0x00, 0x50, 0x44, 0x41, 0x00, 0x49, 0x3D, 0x4C, 0x01, 0xFD,
    0x37, 0x1F, 0x51, 0x4E, 0x4E, 0x41, 0x4A, 0x50, 0x00, 0x4E, 0x41, 0x4C, 0x4B, 0x4E, 0x50, 0x4F,
    0x00, 0x44, 0x3D, 0x52, 0x41, 0x00, 0x50, 0x44, 0x41, 0xFC, 0x40, 0x41, 0x3D, 0x50, 0x44, 0x00,
    0x50, 0x4B, 0x48, 0x48, 0x00, 0x4F, 0x51, 0x4E, 0x4C, 0x3D, 0x4F, 0x4F, 0x45, 0x4A, 0x43, 0x00,
    0x50, 0x44, 0x41, 0xFD, 0x46, 0xFC, 0x0D, 0x0C, 0x0C, 0x18, 0x0C, 0x0C, 0x0C, 0x00, 0x49, 0x3D,
    0x4E, 0x47, 0x01, 0xFD, 0x46, 0x2B, 0x51, 0x4E, 0x00, 0x44, 0x41, 0x3D, 0x4E, 0x50, 0x4F, 0x00,
    0x43, 0x4B, 0x00, 0x4B, 0x51, 0x50, 0x00, 0x50, 0x4B, 0x00, 0x50, 0x44, 0x4B, 0x4F, 0x41, 0xFC,
    0x4C, 0x4B, 0x4B, 0x4E, 0x00, 0x3F, 0x45, 0x52, 0x45, 0x48, 0x45, 0x3D, 0x4A, 0x4F, 0x00, 0x4B,
    0x42, 0xFD, 0x6D, 0xFC, 0x2E, 0x3D, 0x3F, 0x3F, 0x4B, 0x4B, 0x4A, 0x00, 0x1F, 0x45, 0x50, 0x55,
    0x01, 0x01, 0x01, 0xFE, 0x43, 0x00, 0x00, 0x00};
void (*Staff_r_func[3])(void) = {Staff_r_init, Staff_r_main, Staff_r_exit};
ulong Staff_r_tbl[7][2] = {{0x5, 0x1F}, {0x8, 0x1E}, {0xB, 0x1D}, {0x15, 0x1C}, {0x18, 0x1B}, {0x5, 0x1A}, {0x8, 0x19}};
SR_MESS Staff_r_mes_tbl[1] = {{34, 168, 110}};
char Str_bg_name[] = "Bio19/Data/Etc/Str_bg.dat";
char Staff_u_name[] = "Bio19/Data_u/Etc2/Staff_u.dat";
void (*Staff_r_main_func[4])(void) = {Staff_r_part1_init, Staff_r_part1, Staff_r_part2_init, Staff_r_part2};
void (*Staff_r_part1_func[3])(void) = {Staff_r_news, Staff_r_part1_end, 0};
void (*Staff_r_part2_func[5])(void) = {Staff_r_part2_start, Staff_r_part2_disp, Staff_r_end_pic, Staff_r_part2_end, 0};
ushort Staff_r_mes_ofs[4] = {0, 0, 0, 0};
SR_PAGE Staff_r_page;
SR_FADE Staff_r_fade_work;
STAFF_R_WORK Staff_r_work;

void Staff_roll(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  Fade_set(0, 1, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
  sw->Rno0 = 0;
  sw->Rno1 = 0;
  sw->Rno2 = 0;
  sw->Rno3 = 0;
  sw->Timer = 0;
  sw->Timer2 = 0;
  sw->End_flg = 0;
  while (1) {
    Staff_r_func[sw->Rno0]();
    Task_sleep(1);
  }
}

void Staff_r_init(void) {
  STAFF_R_WORK *sw = &Staff_r_work;
  ulong i, j;

  Task_suspend(0);
  Main.Vloop = 1;
  Bg_set_mode(1, 0);
  File_load(Str_bg_name, &Free_work_buf[0xE64E0]);
  Staff_r_pic_load();
  File_load(Staff_u_name, &Free_work_buf[0xE0000]);
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      Main.Db[i].Curtain[j].h = 40;
      Main.Db[i].Curtain[j].h = 40;
      Main.Db[i].Curtain[j].y0 = j * 200;
    }
  }
  sw->Rno0++;
}

void Staff_r_main(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  Staff_r_main_func[sw->Rno1]();
}

void Staff_r_exit(void) {
  ulong i, j;

  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      Main.Db[i].Curtain[j].h = 24;
      Main.Db[i].Curtain[j].h = 24;
      Main.Db[i].Curtain[j].y0 = j * 216;
    }
  }
  Main.Vloop = 2;
  Task_signal(0);
  Task_exit();
}

void Staff_r_part1_init(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  SPRT *p;
  STAFF_R_WORK *sw = &Staff_r_work;
  ulong i;

  Fade_set(0, 1, 2, 2, 0xFFFFFF, 0, 60);
  Xa_play(3, 20);
  G.Status_flg |= STAT_XA_PLAY;
  for (i = 0; i < 2; i++) {
    p = &sw->Grp[0].Spr0[i];
    setRGB0(p, 128, 128, 128);
    p = &sw->Grp[0].Spr1[i];
    setRGB0(p, 128, 128, 128);
    SetDrawTPage(&sw->Grp[0].Tp0[i], 0, 0,
                GetTPage(1, 1, (Staff_r_tbl[0][0] & 0xF) << 6, (Staff_r_tbl[0][0] >> 4) << 8));
    SetDrawTPage(&sw->Grp[0].Tp1[i], 0, 0,
                GetTPage(1, 1, ((Staff_r_tbl[0][0] & 0xF) + 2) << 6, ((Staff_r_tbl[0][0] >> 4) + 2) << 8));
  }
  for (i = 0; i < 2; i++) {
    p = &sw->Grp[1].Spr0[i];
    setRGB0(p, 128, 128, 128);
    p = &sw->Grp[1].Spr1[i];
    setRGB0(p, 128, 128, 128);
    SetDrawTPage(&sw->Grp[1].Tp0[i], 0, 0,
                GetTPage(1, 1, (Staff_r_tbl[1][0] & 0xF) << 6, (Staff_r_tbl[1][0] >> 4) << 8));
    SetDrawTPage(&sw->Grp[1].Tp1[i], 0, 0,
                GetTPage(1, 1, ((Staff_r_tbl[1][0] & 0xF) + 2) << 6, ((Staff_r_tbl[1][0] >> 4) + 2) << 8));
  }
  sw->Timer = 0;
  sw->Timer2 = 0;
  sw->Rno2 = 0;
  sw->Rno3 = 0;
  sw->Cnt_28 = 0;
  sw->W20 = 6;
  sw->W22 = 7;
  sw->W24 = 5;
  Main.Vloop = 2;
  sw->Rno1++;
}

void Staff_r_part1(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  Staff_r_part1_func[sw->Rno2]();
  if (sw->End_flg == 1) {
    sw->Timer = 0;
    sw->Timer2 = 0;
    sw->Rno2 = 0;
    sw->Rno3 = 0;
    sw->Cnt_28 = 0;
    sw->Rno1++;
  }
}

void Staff_r_news(void) {
  STAFF_R_WORK *sw = &Staff_r_work;
  SPRT *p;

  switch (sw->Rno3) {
  case 0:
    if (++sw->Timer == 0xFA) {
      sw->Timer2 = 0;
      sw->W08 = 0x40;
      sw->Line_a = -1;
      sw->Line_b = 0;
      sw->Rno3 = 1;
      sw->Cnt_28++;
    }
    break;
  case 1:
    if (++sw->Timer2 >= Staff_r_mes_tbl[sw->Cnt_28].Time) {
      sw->W08 = 0x30;
      sw->Timer2 = 0;
      if (sw->Cnt_28 < 1) {
        sw->Cnt_28++;
      }
    }
    if (sw->W08 < 0x80) {
      sw->W08 += 2;
    } else {
      p = &sw->Txt[sw->Cnt_28 - 1].Spr[0];
      SetSemiTrans(p, 0);
      p = &sw->Txt[sw->Cnt_28 - 1].Spr[1];
      SetSemiTrans(p, 0);
    }
    if (++sw->Timer == 0x618) {
      sw->Rno3 = 2;
      Staff_r_fade_work.Step = 0;
      sw->Timer = 0;
    }
    break;
  case 2:
    if (Staff_r_fade_work.End == 0) {
      Staff_r_cross_fade();
    }
    if (++sw->Timer == 200) {
      Fade_set(0, 1, 2, 2, 0, -1, 60);
      sw->Rno3 = 3;
      sw->Timer = 0;
    }
    break;
  case 3:
    if (++sw->Timer == 0x96) {
      sw->Timer = 0;
      sw->Rno2++;
    }
    break;
  }
  if (sw->Cnt_28 < 1) {
    Mess_set(Staff_r_mes_tbl[0].X | Staff_r_mes_tbl[0].Y << 16, MESA_SRC_PTR | MESA_NO_FAST, (uchar *)((char *)Staff_r_mes_data + Staff_r_mes_ofs[0]), 0);
  }
  Tera_sprt_ft4_flg_set(3, (ushort)sw->W20, &sw->Grp[0].Spr0[G.Cbuf_id], 0xFFFF, 10.0f, 4);
  Tera_tpage_set(3, sw->W20, &sw->Grp[0].Tp0[G.Cbuf_id]);
  Tera_sprt_ft4_flg_set(3, (ushort)sw->W20, &sw->Grp[0].Spr1[G.Cbuf_id], 0xFFFF, 10.0f, 4);
  Tera_tpage_set(3, sw->W20, &sw->Grp[0].Tp1[G.Cbuf_id]);
  Tera_sprt_ft4_flg_set(3, (ushort)sw->W22, &sw->Grp[1].Spr0[G.Cbuf_id], 0xFFFF, 10.0f, 4);
  Tera_tpage_set(3, sw->W22, &sw->Grp[1].Tp0[G.Cbuf_id]);
  Tera_sprt_ft4_flg_set(3, (ushort)sw->W22, &sw->Grp[1].Spr1[G.Cbuf_id], 0xFFFF, 10.0f, 4);
  Tera_tpage_set(3, sw->W22, &sw->Grp[1].Tp1[G.Cbuf_id]);
}

void Staff_r_part1_end(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  sw->End_flg = 1;
  Task_sleep(30);
}

void Staff_r_part2_init(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  STAFF_R_WORK *sw = &Staff_r_work;
  ulong i, j;
  SPRT *p;

  sw->Bgm_10 = (ulong)&Free_work_buf[0xE0000];
  for (i = 0; i < 14; i++) {
    for (j = 0; j < 2; j++) {
      p = &sw->Line[i].Spr[j];
      SetSprt(p);
      setRGB0(p, 128, 128, 128);
      setXY0(p, 32, 240);
      setWH(p, 256, 256);
      setUV0(p, 0, 0);
      if (i & 1) {
        p->clut = GetClut(0, 480);
        SetDrawTPage(&sw->Line[i].Tp[j], 0, 0, GetTPage(0, 0, 0x3C0, 0));
      } else {
        p->clut = GetClut(0, 480);
        SetDrawTPage(&sw->Line[i].Tp[j], 0, 0, GetTPage(0, 0, 0x380, 0));
      }
    }
  }
  sw->Timer = 0;
  sw->Timer2 = 0;
  sw->W20 = 6;
  sw->W22 = 7;
  sw->W24 = 5;
  sw->End_flg = 0;
  Bg_set_mode(1, 0);
  Xa_play(3, 21);
  G.Status_flg |= STAT_XA_PLAY;
  sw->Timer = 0;
  sw->Timer2 = 0;
  sw->Rno2 = 0;
  Main.Vloop = 2;
  sw->Rno1++;
}

void Staff_r_part2(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  Staff_r_part2_func[sw->Rno2]();
  if (sw->End_flg == 1) {
    sw->Rno0++;
  }
}

void Staff_r_part2_start(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  if (++sw->Timer > 1) {
    G.Status_flg |= STAT_EVENT;
    Fade_set(0, 1, 2, 2, -1, 0, 60);
    Staff_r_page.Step = 0;
    sw->Rno2++;
    *(ushort *)&G.Ctpage = Swap16(Staff_r_tbl[5][0] + (Staff_r_tbl[5][1] << 8));
    Tim_page_load((uchar *)sw->Bgm_14);
    *(ushort *)&G.Ctpage = Swap16(Staff_r_tbl[6][0] + (Staff_r_tbl[6][1] << 8));
    Tim_page_load((uchar *)sw->Bgm_0c);
    *(ushort *)&G.Ctpage = Swap16(14);
    Tim_page_load((uchar *)sw->Bgm_10);
    sw->Bgm_10 += 0x8040;
  }
}

void Staff_r_part2_disp(void) {
  Staff_r_line_scroll();
  Staff_r_page_disp();
}

void Staff_r_page_disp(void) {
  SR_PAGE *pw = &Staff_r_page;
  STAFF_R_WORK *sw = &Staff_r_work;

  switch (pw->Step) {
  case 0:
    pw->T4 = 0;
    pw->T6 = 0;
    pw->Page = 2;
    pw->Wa = 0;
    pw->Wc = 6;
    pw->Ot = 7;
    pw->b1 = 0;
    pw->b2 = 0;
    pw->b3 = 0;
    pw->Step = 1;
    break;
  case 1:
    if (++pw->T4 > 0x2B0) {
      pw->T4 = 0;
      pw->Step = 2;
    }
    break;
  case 2:
    Fade_set(0, 6, 2, 2, 0, -1, 64);
    pw->Step = 3;
    break;
  case 3:
    if (++pw->T6 > 64) {
      pw->Step = 1;
      pw->Page++;
      pw->T6 = 0;
      if (pw->Page == 6) {
        pw->Step = 4;
        Fade_set(0, 6, 2, 2, -1, 0, 64);
      } else {
        pw->T6 = 0;
        Fade_set(0, 6, 2, 2, -1, 0, 64);
      }
    }
    break;
  case 4:
    break;
  }
  if (pw->Step != 4) {
    Tera_sprt_ft4_set(3, (ushort)pw->Ot, &sw->Grp[pw->Page].Spr0[G.Cbuf_id], 0xFFFF, 10.0f, sw->Grp[pw->Page].Spr0[G.Cbuf_id].clut);
    Tera_tpage_set(3, pw->Ot, &sw->Grp[pw->Page].Tp0[G.Cbuf_id]);
    Tera_sprt_ft4_set(3, (ushort)pw->Ot, &sw->Grp[pw->Page].Spr1[G.Cbuf_id], 0xFFFF, 10.0f, sw->Grp[pw->Page].Spr1[G.Cbuf_id].clut);
    Tera_tpage_set(3, pw->Ot, &sw->Grp[pw->Page].Tp1[G.Cbuf_id]);
  }
}

void Staff_r_line_scroll(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  switch (sw->Rno3) {
  case 0:
    sw->Timer = 0;
    sw->Timer2 = 0;
    sw->W08 = 0;
    sw->W0a = 2;
    sw->W20 = 6;
    sw->W22 = 7;
    sw->Line_a = -1;
    sw->Line_b = 0;
    sw->Rno3 = 2;
    break;
  case 1:
    sw->Line[sw->Line_a].Spr[0].y0--;
    sw->Line[sw->Line_a].Spr[1].y0--;
  case 2:
    sw->Line[sw->Line_b].Spr[0].y0--;
    sw->Line[sw->Line_b].Spr[1].y0--;
    sw->Timer2++;
    sw->Rno3_next = sw->Rno3;
    if (sw->Timer2 >= 0xFF) {
      sw->Line_a++;
      sw->Line_b++;
      sw->Timer2 = 0;
      sw->Rno3_next = 1;
      sw->Rno3 = 1;
      if (sw->Line_b == 13) {
        sw->Bgm_10 += 0x8040;
        sw->Bgm_10 += 0x8040;
        G.Status_flg &= ~STAT_EVENT;
        sw->Rno3 = 4;
        Fade_set(0, 1, 2, 2, 0, -1, 1);
      } else if (sw->Line_b < 12) {
        if (sw->Line_b % 2) {
          *(ushort *)&G.Ctpage = Swap16(0x10F);
        } else {
          *(ushort *)&G.Ctpage = Swap16(14);
        }
        Tim_page_load((uchar *)sw->Bgm_10);
        sw->Bgm_10 += 0x8040;
      }
    }
    break;
  case 3:
    sw->Rno3 = sw->Rno3_next;
    break;
  case 4:
    sw->Rno3 = 0;
    sw->Rno2++;
    break;
  }
  if (sw->Line_a > -1) {
    Tera_sprt_ft4_set(3, 5, &sw->Line[sw->Line_a].Spr[G.Cbuf_id], 0xFFFF, 10.0f, sw->Line[sw->Line_a].Spr[G.Cbuf_id].clut);
    Tera_tpage_set(3, 5, &sw->Line[sw->Line_a].Tp[G.Cbuf_id]);
  }
  if (sw->Line_b < 12) {
    Tera_sprt_ft4_set(3, 5, &sw->Line[sw->Line_b].Spr[G.Cbuf_id], 0xFFFF, 10.0f, sw->Line[sw->Line_b].Spr[G.Cbuf_id].clut);
    Tera_tpage_set(3, 5, &sw->Line[sw->Line_b].Tp[G.Cbuf_id]);
  }
}

void Staff_r_end_pic(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  SR_PAGE *pw = &Staff_r_page;
  STAFF_R_WORK *sw = &Staff_r_work;
  ulong i;
  SPRT *p;

  switch (sw->Rno3) {
  case 0:
    if (++sw->Timer2 > 1) {
      *(ushort *)&G.Ctpage = Swap16(0x1D0B);
      Tim_page_load((uchar *)sw->Bgm_10);
      sw->Bgm_10 += 0x3220;
      for (i = 0; i < 2; i++) {
        p = &sw->Line[14].Spr[i];
        SetSprt(p);
        setRGB0(p, 128, 128, 128);
        setXY0(p, 32, 96);
        setWH(p, 256, 48);
        setUV0(p, 0, 0);
        p->clut = GetClut(0, 509);
        SetDrawTPage(&sw->Line[14].Tp[i], 0, 0, GetTPage(1, 1, 0x2C0, 0));
      }
      sw->Rno3 = 1;
      sw->Timer2 = 0;
      Fade_set(0, 1, 2, 2, -1, 0, 4);
      Fade_set(1, 4, 2, 2, 0, -1, 1);
      Fade_set(2, 6, 2, 2, 0, -1, 1);
    }
    break;
  case 1:
    if (++sw->Timer2 > 4) {
      Fade_set(1, 4, 2, 2, -1, 0, 32);
      sw->Timer2 = 0;
      sw->Rno3 = 2;
    }
    break;
  case 2:
    if (++sw->Timer2 > 64) {
      sw->Rno3 = 3;
      sw->Timer2 = 0;
      Fade_set(2, 6, 2, 2, -1, 0, 64);
    }
    break;
  case 3:
    sw->Rno3 = 4;
  case 4:
    sw->Rno3 = 5;
  case 5:
    if (++sw->Timer2 > 0x80) {
      Fade_set(0, 1, 2, 2, 0, -1, 90);
      sw->Rno3 = 6;
      sw->Timer2 = 0;
    }
    break;
  case 6:
    if (++sw->Timer2 > 0x80) {
      sw->Rno3 = 7;
      sw->Timer2 = 0;
    }
    break;
  case 7:
    sw->Rno2++;
    break;
  }
  if (sw->Rno3 != 0) {
    Tera_sprt_ft4_set(3, (ushort)sw->W24, &sw->Line[14].Spr[G.Cbuf_id], 0xFFFF, 10.0f, sw->Line[14].Spr[G.Cbuf_id].clut);
    Tera_tpage_set(3, sw->W24, &sw->Line[14].Tp[G.Cbuf_id]);
    Tera_sprt_ft4_set(3, (ushort)sw->W22, &sw->Grp[6].Spr0[G.Cbuf_id], 0xFFFF, 10.0f, sw->Grp[6].Spr0[G.Cbuf_id].clut);
    Tera_tpage_set(3, sw->W22, &sw->Grp[6].Tp0[G.Cbuf_id]);
    Tera_sprt_ft4_set(3, (ushort)sw->W22, &sw->Grp[6].Spr1[G.Cbuf_id], 0xFFFF, 10.0f, sw->Grp[6].Spr1[G.Cbuf_id].clut);
    Tera_tpage_set(3, sw->W22, &sw->Grp[6].Tp1[G.Cbuf_id]);
  }
}

void Staff_r_part2_end(void) {
  STAFF_R_WORK *sw = &Staff_r_work;

  sw->End_flg = 1;
}

void Staff_r_pic_load(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  STAFF_R_WORK *sw = &Staff_r_work;
  ulong i, j;
  SPRT *p;

  sw->Bgm_0c = (ulong)&Free_work_buf[0xE64E0];
  for (i = 0; i < 5; i++) {
    *(ushort *)&G.Ctpage = Swap16(Staff_r_tbl[i][0] + (Staff_r_tbl[i][1] << 8));
    Tim_page_load((uchar *)sw->Bgm_0c);
    sw->Bgm_0c += 0x12E20;
  }
  *(ushort *)&G.Ctpage = Swap16(14);
  Tim_page_load((uchar *)sw->Bgm_0c);
  sw->Bgm_0c += 0x5840;
  for (i = 0; i < 1; i++) {
    for (j = 0; j < 2; j++) {
      p = &sw->Txt[i].Spr[j];
      SetSprt(p);
      setRGB0(p, 48, 48, 48);
      SetSemiTrans(p, 1);
      setXY0(p, 32, i * 20 + 32);
      setWH(p, 256, 16);
      setUV0(p, 0, i << 4);
      p->clut = GetClut(0, 480);
      SetDrawTPage(&sw->Txt[i].Tp[j], 0, 0, GetTPage(0, 0, 0x380, 0));
    }
  }
  sw->Bgm_14 = (ulong)(BG_ADR + 0x9EC);
  Mem_copy((void *)sw->Bgm_14, (void *)sw->Bgm_0c, 0x12E20);
  sw->Bgm_0c += 0x12E20;
  for (i = 0; i < 7; i++) {
    for (j = 0; j < 2; j++) {
      p = &sw->Grp[i].Spr0[j];
      SetSprt(p);
      setRGB0(p, 128, 128, 128);
      setXY0(p, 0, 0);
      setWH(p, 256, 240);
      setUV0(p, 0, 0);
      p->clut = GetClut(0, Staff_r_tbl[i][1] + 480);
      SetDrawTPage(&sw->Grp[i].Tp0[j], 0, 0, GetTPage(1, 1, (Staff_r_tbl[i][0] & 0xF) << 6, (Staff_r_tbl[i][0] >> 4) << 8));
      p = &sw->Grp[i].Spr1[j];
      SetSprt(p);
      setRGB0(p, 128, 128, 128);
      setXY0(p, 256, 0);
      setWH(p, 64, 240);
      setUV0(p, 0, 0);
      p->clut = GetClut(0, Staff_r_tbl[i][1] + 480);
      SetDrawTPage(&sw->Grp[i].Tp1[j], 0, 0, GetTPage(1, 1, ((Staff_r_tbl[i][0] + 2) & 0xF) << 6, ((Staff_r_tbl[i][0] + 2) >> 4) << 8));
    }
  }
}

void Staff_r_cross_fade(void) {
  STAFF_R_WORK *sw = &Staff_r_work;
  SR_FADE *fw = &Staff_r_fade_work;
  ulong i, j;
  ushort t;

  switch (fw->Step) {
  case 0:
    for (i = 0; i < 3; i++) {
      fw->Col0[i] = 0x80;
      fw->Col1[i] = 0;
    }
    fw->End = 0;
    fw->Step = 1;
    for (i = 0; i < 1; i++) {
      for (j = 0; j < 2; j++) {
        SetSemiTrans(&sw->Txt[i].Spr[j], 0);
      }
    }
    break;
  case 1:
    for (j = 0; j < 2; j++) {
      setRGB0(&sw->Grp[0].Spr0[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      setRGB0(&sw->Grp[0].Spr1[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      for (i = 0; i < 1; i++) {
        setRGB0(&sw->Txt[i].Spr[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      }
    }
    for (j = 0; j < 2; j++) {
      setRGB0(&sw->Grp[1].Spr0[j], fw->Col1[0], fw->Col1[1], fw->Col1[2]);
      setRGB0(&sw->Grp[1].Spr1[j], fw->Col1[0], fw->Col1[1], fw->Col1[2]);
    }
    for (i = 0; i < 3; i++) {
      fw->Col0[i] -= 2;
      fw->Col1[i] += 2;
    }
    if (fw->Col0[0] == 0x40) {
      fw->Step = 2;
      t = sw->W20;
      sw->W20 = sw->W22;
      sw->W22 = t;
    }
    break;
  case 2:
    for (j = 0; j < 2; j++) {
      setRGB0(&sw->Grp[0].Spr0[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      setRGB0(&sw->Grp[0].Spr1[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      for (i = 0; i < 1; i++) {
        setRGB0(&sw->Txt[i].Spr[j], fw->Col0[0], fw->Col0[1], fw->Col0[2]);
      }
    }
    for (j = 0; j < 2; j++) {
      setRGB0(&sw->Grp[1].Spr0[j], fw->Col1[0], fw->Col1[1], fw->Col1[2]);
      setRGB0(&sw->Grp[1].Spr1[j], fw->Col1[0], fw->Col1[1], fw->Col1[2]);
    }
    for (i = 0; i < 3; i++) {
      fw->Col0[i] -= 2;
      fw->Col1[i] += 2;
    }
    if (fw->Col1[0] == 0x60) {
      sw->W24 = 7;
    }
    if (fw->Col1[0] == 0x80) {
      fw->End = 1;
      fw->Step = 3;
    }
    break;
  case 3:
    break;
  }
}
