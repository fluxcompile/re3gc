#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "game_work.h"
#include "byteorder.h"
#include "main.h"
#include "movie_sub_HVQM.h"
#include "pad.h"
#include "shi_han.h"
#include "sys_frame.h"
#include "sys_line.h"
#include "tera_mem.h"
#include "game_data.h"
#include "heap.h"
#include "tera.h"
#include "snd_sub.h"
#include "sys.h"
#include "movie.h"
#include "trans.h"
#include "sys_flg.h"

/* Movie playback of the /bio19/data/zmovie/*.str movies: Esp_kill2 sets one up, Movie_main runs it. */

/* MOVIE_ENTRY.Flg and MOVIE_PLAY.Flg */
#define MOVF_FADE 0x1         /* fade the background out before the movie and back in after it */
#define MOVF_SKIPPED 0x2
#define MOVF_EVENT 0x8        /* the game keeps drawing; the movie plays over it */
#define MOVF_BG_DARK 0x40
#define MOVF_BG_SWAP 0x80
#define MOVF_DOUBLE_BUF 0x100
#define MOVF_BIG_BUF 0x200

typedef struct MOVIE_ENTRY {
  char *pName;            /* 0x00 */
  ushort Frames;          /* 0x04 */
  ushort Caption_id;      /* 0x06, 0xFF: no captions */
  ushort Skip_key;        /* 0x08 */
  ushort Width;           /* 0x0A */
  ulong Pos;              /* 0x0C, x in the low half, y in the high half */
  ushort Buf_size;        /* 0x10 */
  ushort Flg;             /* 0x12 */
  ushort Volume;          /* 0x14 */
  uchar pad16[2];
} MOVIE_ENTRY;

typedef struct MOVIE_WORK {
  uchar *pBuf;            /* 0x00, next free byte */
  uchar *pBuf0;           /* 0x04 */
  uchar *pBuf1;           /* 0x08 */
  uchar *pBuf2;           /* 0x0C */
  ushort Frames;          /* 0x10 */
  ushort Volume;          /* 0x12 */
  uchar Step;             /* 0x14, index into Movie_func */
  uchar Cbuf_id;          /* 0x15 */
  ushort Width;           /* 0x16 */
  uchar Movie_sync;       /* 0x18 */
  uchar Open_err;         /* 0x19 */
  uchar End;              /* 0x1A, 1: played to the end, 2: skipped */
  uchar Exit_step;        /* 0x1B */
  ushort Swap;            /* 0x1C */
  uchar pad1E[6];
  ushort Skip_key;        /* 0x24 */
  uchar pad26[2];
  ulong Stop_flg;         /* 0x28, saved G.Stop_flg */
  uchar Id;               /* 0x2C */
  uchar End2;             /* 0x2D */
  uchar Playing;          /* 0x2E */
  uchar pad2F;
} MOVIE_WORK;

/* The start of the movie buffer. */
typedef struct VM_FRAME {
  ushort No;              /* 0x0 */
  ushort Old_no;          /* 0x2 */
  ushort Pic_h;           /* 0x4 */
  ushort Dummy;           /* 0x6 */
} VM_FRAME;

typedef struct MOVIE_PLAY {
  short Rect[4];          /* 0x00, x, y, w, h */
  TILE Cinesco[2][2];     /* 0x08, black bars */
  ulong Cine_switch;      /* 0x48 */
  ushort x;               /* 0x4C */
  ushort Cur_pos_x;       /* 0x4E */
  ushort y;               /* 0x50 */
  ushort Width;           /* 0x52, of a slice */
  ushort Size;            /* 0x54 */
  ushort Count;           /* 0x56 */
  ushort Loop;            /* 0x58 */
  ushort Flg;             /* 0x5A */
  uchar pad5C[4];
} MOVIE_PLAY;

/* The rectangle Tera_fill_draw fills. */
typedef struct MOVIE_FILL {
  float x;                /* 0x00 */
  float y;                /* 0x04 */
  float z;                /* 0x08 */
  uchar r;                /* 0x0C */
  uchar g;                /* 0x0D */
  uchar b;                /* 0x0E */
  uchar a;                /* 0x0F */
  float w;                /* 0x10 */
  float h;                /* 0x14 */
  float d;                /* 0x18, rotation in degrees */
  float s;                /* 0x1C, scale */
  uchar pad20[0x30];
} MOVIE_FILL;

void Movie_main(void);
void Movie_init(void);
void Movie_play(void);
void Movie_close(void);
void Movie_exit(void);
ulong Movie_open(ulong Id);
long Movie_start_ck(void);
void Movie_hvqm_close(void);

MOVIE_ENTRY Movie_tbl[14] = {
  {"/bio19/data/zmovie/opn.str", 0x0541, 0xFF, 0x0800, 0x0140, 0x00280000, 0xC800, 0x0240, 0x007F},
  {"/bio19/data/zmovie/ins01.str", 0x0183, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBC80, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins02.str", 0x00D7, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBB80, 0x0008, 0x006E},
  {"/bio19/data/zmovie/ins03.str", 0x0126, 0xFF, 0x0800, 0x0140, 0x00280000, 0xB900, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins04.str", 0x01B5, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBF00, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins05.str", 0x00B7, 0xFF, 0x0800, 0x0140, 0x00280000, 0xC600, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins06.str", 0x01C8, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBA80, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins07.str", 0x0156, 0xFF, 0x0800, 0x0140, 0x00280000, 0xC200, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins08.str", 0x0111, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBD80, 0x0008, 0x007F},
  {"/bio19/data/zmovie/ins09.str", 0x00ED, 0xFF, 0x0800, 0x0140, 0x00280000, 0xC380, 0x0008, 0x006E},
  {"/bio19/data/zmovie/enda.str", 0x0328, 0xFF, 0x0000, 0x0140, 0x00280000, 0xDF80, 0x0240, 0x007F},
  {"/bio19/data/zmovie/endb.str", 0x0343, 0xFF, 0x0000, 0x0140, 0x00280000, 0xD800, 0x0240, 0x007F},
  {"/bio19/data/zmovie/roopne.str", 0x00E7, 0xFF, 0x0800, 0x0140, 0x00280000, 0xBA80, 0x0240, 0x005A},
  {"/bio19/data/zmovie/bdino.str", 0x03B1, 0xFF, 0x09F0, 0x0140, 0x00280000, 0x7F80, 0x0240, 0x0064},
};

void (*Movie_func[5])(void) = {Movie_init, Movie_play, Movie_exit, 0, 0};

MOVIE_WORK Movie_work;
MOVIE_PLAY Movie_play_work;
VM_FRAME *pVm_frm;
long Movie_frame_no;              /* frames played */

/* Sets movie Id up for Movie_main (the movie start). */
void Esp_kill2(ulong Id) {
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;
  MOVIE_ENTRY *pTbl;
  SND_WORK *pSnd;

  pSnd = &Snd;
  pW = &Movie_work;
  pP = &Movie_play_work;
  pTbl = &Movie_tbl[Id];
  if (pTbl->Flg & MOVF_BIG_BUF) {
    pW->pBuf = Free_work_buf + 0xA4100;
  } else {
    pW->pBuf = (uchar *)((ulong)(WORK_TOP + 0x4000) - 0x6B614);
  }
  if (pTbl->Flg & MOVF_EVENT) {
    pW->Stop_flg = G.Stop_flg;
    G.Stop_flg |= STOP_ALL;
    pSnd->Fade_mask = 0x80;
    pSnd->Fade_vol = 16383;
    pSnd->Fade_step = 0x3FFF;
  }
  pVm_frm = (VM_FRAME *)pW->pBuf;
  pW->pBuf += sizeof(VM_FRAME);
  pW->Id = Id;
  pW->Playing = 1;
  pW->pBuf0 = pW->pBuf;
  pW->pBuf = pW->pBuf + Movie_tbl[pW->Id].Buf_size;
  if (pP->Flg & MOVF_DOUBLE_BUF) {
    pW->pBuf1 = pW->pBuf0 + Movie_tbl[pW->Id].Buf_size;
    pW->pBuf = pW->pBuf + Movie_tbl[pW->Id].Buf_size;
  } else {
    pW->pBuf1 = pW->pBuf0;
  }
  pW->pBuf2 = pW->pBuf1 + Movie_tbl[pW->Id].Buf_size;
  pW->pBuf += 0x1E00;
  pW->Width = pTbl->Width;
  pW->Movie_sync = pW->Step = 0;
  pP->Rect[2] = pP->Width = 24;
  pP->x = pTbl->Pos;
  pP->y = pTbl->Pos >> 16;
  pP->Flg = pTbl->Flg;
  if (pP->Flg & MOVF_SKIPPED) {
    if (pW->End == 2) {
      pW->End = 1;
      pW->End2 = 2;
      pP->Flg &= 0xFF7F;
      pP->Flg |= MOVF_BG_DARK;
    } else {
      pW->End = 0;
      pW->End2 = 0;
    }
  } else {
    pW->End = 0;
  }
  pW->Volume = pTbl->Volume * Snd.Bgm_vol / 127;
  pW->Swap = 0;
  pW->Exit_step = 0;
  pW->Skip_key = pTbl->Skip_key;
  G.System_flg |= SYS_MOVIE;
  G.System_flg |= SYS_MOVIE_DRAW;
  Rumble_clear();
}

void Movie_main(void) {
  MOVIE_FILL *pF;
  MOVIE_WORK *pW;

  pW = &Movie_work;
  Movie_frame_no = 0;
  do {
    Sys_work.Frame_rest = 0;
    Sys_frame_wait(1);
    Dvd_err_loop();
    Movie_func[pW->Step]();
    if (G.System_flg & SYS_MOVIE_DRAW) {
      Main.Db[G.Cbuf_id ^ 1].Width = pW->Width;
    }
    if (pW->Swap) {
      G.Cbuf_id ^= 1;
    }
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    if (G.Stage_no == 1 && G.Room_no == 0x15 && (G.Cut_no == 12 || G.Cut_no == 19 || G.Cut_no == 25) &&
        Hvqm_ready == 0 && pW->Id != 12 && pW->Step < 2) {
      pF = Tera_mem_alloc(sizeof(MOVIE_FILL));
      pF->x = 300.0f;
      pF->y = 241.0f;
      pF->z = 1.7f;
      pF->r = 0xFF;
      pF->g = 0xFF;
      pF->b = 0xFF;
      pF->a = 0xFF;
      pF->w = 700.0f;
      pF->h = 383.0f;
      pF->d = 0.0f;
      pF->s = 1.0f;
      Tera_fill_draw(pF);
      Tera_mem_free(pF);
      Draw_wait_set(1);
    }
    Sys_render(0);
  } while (pW->Step < 2);
}

void Movie_init(void) {
  MOVIE_WORK *pW = &Movie_work;
  MOVIE_PLAY *pP = &Movie_play_work;
  void *pHeap;
  short Rect0[4] = {0x140, 0, 0xA0, 0x1E0};
  short Rect1[4] = {0x1C0, 0xF0, 0x20, 0xF0};

  Hvqm_ready = 0;
  pHeap = Sys_heap_alloc(&Sys_heap, 0x10000);
  if (pP->Flg & MOVF_EVENT) {
    Hvqm_init();
    if (G.Stage_no == 1 && G.Room_no == 0x15 && G.Cut_no == 12) {
      Thread_sleep(2000);
    }
    SndAllKeyOffSE();
    if (Movie_open(pW->Id)) {
      Movie_close();
      pW->Open_err = 1;
      pW->Step += 2;
    } else {
      pW->Open_err = 0;
      pW->Step++;
      pW->Swap = 0;
    }
  } else if (pW->End) {
    Movie_close();
    pW->Step += 2;
  } else {
    Hvqm_init();
    if (Movie_open(pW->Id)) {
      Movie_close();
      pW->Open_err = 1;
      pW->Step += 2;
    } else {
      pW->Open_err = 0;
      if (pP->Flg & MOVF_FADE) {
        Fade_off(0);
        Bg_set_mode(0, 0);
      }
      pW->Step++;
      pW->Swap = 0;
    }
  }
  Draw_wait_set(1);
  if (pHeap) {
    Sys_heap_free(&Sys_heap, pHeap);
  }
}

void Movie_play(void) {
  short Ret = 0;
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;

  pW = &Movie_work;
  pP = &Movie_play_work;
  if (Sys_work.Flg & SYSF_RESET) {
    pW->End2 = pW->End = 2;
    pP->Flg &= 0xFF7F;
    pP->Flg |= MOVF_BG_DARK;
  }
  if ((Ret = Movie_start_ck()) != 0) {
    if (Ret == 1) {
      pW->End = 1;
      pW->End2 = 0;
    } else {
      pW->End2 = pW->End = 2;
      pP->Flg &= 0xFF7F;
      pP->Flg |= MOVF_BG_DARK;
    }
  } else {
    Pad_set();
    if (G.Padd_trg & pW->Skip_key) {
      pW->End2 = pW->End = 2;
      pP->Flg &= 0xFF7F;
      pP->Flg |= MOVF_BG_DARK;
    }
  }
  if (pW->End) {
    pW->Step++;
    pW->Swap = 0;
    Movie_close();
  }
}

void Movie_close(void) {
  short Rect[4] = {0x140, 0, 0xA0, 0x200};
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;

  pW = &Movie_work;
  pP = &Movie_play_work;
  Movie_hvqm_close();
  if (pP->Flg & MOVF_FADE) {
    Bg_set_mode(2, 0);
  }
  if (pP->Flg & MOVF_BG_DARK) {
    Bg_set_mode(1, 0);
  }
  if (pP->Flg & MOVF_BG_SWAP) {
    Bg_set_mode(1, Swap32(0));
  }
  pW->Playing = 0;
  pW->Width = 0x140;
  if (pP->Flg & MOVF_EVENT) {
    G.System_flg &= ~SYS_MOVIE_DRAW;
  }
  Draw_wait_set(0xFF);
}

void Movie_exit(void) {
  short Rect0[4] = {0x140, 0, 0xA0, 0x1E0};
  short Rect1[4] = {0x1C0, 0xF0, 0x20, 0xF0};
  SND_WORK *pSnd;
  MAIN_WORK *pMain;
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;

  pSnd = &Snd;
  pMain = &Main;
  pW = &Movie_work;
  pP = &Movie_play_work;
  if (pP->Flg & MOVF_EVENT) {
    switch (pW->Exit_step) {
    case 0:
      G.Cbuf_id ^= 1;
      Bg_set_mode(2, 0);
      Main.Bg_chg_flg = 1;
      Bg_draw();
      pSnd->Fade_mask = 0x80;
      pSnd->Fade_vol = 0;
      pSnd->Fade_step = -0xB00;
      break;
    case 1:
      if (pSnd->Fade_mask != 0) {
        return;
      }
      Main.Bg_chg_flg = 0;
      break;
    case 2:
      G.Stop_flg = pW->Stop_flg;
      G.System_flg &= ~SYS_MOVIE;
      Draw_wait_set(1);
      break;
    }
  } else {
    switch (pW->Exit_step) {
    case 0:
      break;
    case 1:
      G.System_flg &= ~SYS_MOVIE_DRAW;
      G.System_flg &= ~SYS_MOVIE;
      Draw_wait_set(1);
      break;
    }
  }
  pW->Exit_step++;
}

/* Returns 1 if the movie could not be opened. */
ulong Movie_open(ulong Id) {
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;

  pW = &Movie_work;
  pP = &Movie_play_work;
  pW->Frames = Movie_tbl[Id].Frames;
  pW->Cbuf_id = 0;
  pVm_frm->No = pVm_frm->Old_no = 0;
  if (Hvqm_open(Movie_tbl[Id].pName) == 0) {
    return 1;
  }
  return 0;
}

/* 0: playing, 1: ended. */
long Movie_start_ck(void) {
  long Ret;
  long unused = 0;
  MOVIE_WORK *pW;
  MOVIE_PLAY *pP;

  pW = &Movie_work;
  pP = &Movie_play_work;
  Hvqm_start();
  if (Hvqm_state_get() == 1) {
    Ret = 0;
    if (Hvqm_ready == 1) {
      Movie_frame_no++;
    }
  } else {
    Ret = 1;
  }
  return Ret;
}

void Movie_hvqm_close(void) {
  Hvqm_stop();
  Hvqm_close();
}
