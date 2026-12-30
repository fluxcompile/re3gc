#include "byteorder.h"
#include "camera.h"
#include "d_put.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hsd_func.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "sys.h"
#include "system.h"

/* Debug boot menu and test modes: the frame buffer copy task, the TIM, card and model tests, the
   model viewer tasks (player and enemy) and the game test with its mode menu. */

#include "gte_types.h"
#include "libgte.h"
#include "monitor.h"
#include "room.h"
#include "shi_han.h"
#include "sub.h"
#include "tera_list.h"
#include "tera_view.h"
#include "game_data.h"
#include "sys_flg.h"
#include "be_flg.h"
#include "em_func.h"
#include "joint.h"
#include "main.h"
#include "shi_tsk.h"
#include "tmd.h"
#include "gxt.h"
#include "status.h"
#include "tera.h"
#include "gx_model.h"
#include "player.h"
#include "em_id.h"

typedef struct VECTOR3 {
  long vx;
  long vy;
  long vz;
} VECTOR3;

/* A model part, 0xBC bytes. */
typedef struct SHIBA_PARTS {
  ulong Be_flg;           /* 0x00 */
  long Attribute;         /* 0x04 */
  long pTmd;              /* 0x08 */
  uchar padC[0x34];       /* 0x0C */
  MATRIX Workm;           /* 0x40 */
  uchar pad60[0x42];      /* 0x60 */
  short Flg;              /* 0xA2 */
  uchar padA4[0x18];      /* 0xA4 */
} SHIBA_PARTS;

/* The player and enemy work, only the fields used here. */
typedef struct SHIBA_EM {
  ulong Be_flg;           /* 0x000 */
  uchar Routine_0;        /* 0x004 */
  uchar Routine_1;        /* 0x005 */
  uchar Routine_2;        /* 0x006 */
  uchar Routine_3;        /* 0x007 */
  uchar Parts_num;        /* 0x008 */
  uchar pad9[5];          /* 0x009 */
  uchar Light_no;         /* 0x00E */
  uchar padF[0x25];       /* 0x00F */
  long Pos_x;             /* 0x034 */
  long Pos_y;             /* 0x038 */
  long Pos_z;             /* 0x03C */
  uchar pad40[0xA];       /* 0x040 */
  uchar Id;               /* 0x04A */
  uchar pad4B[0x7D];      /* 0x04B */
  uchar Move_no;          /* 0x0C8 */
  uchar Move_cnt;         /* 0x0C9 */
  uchar padCA[2];         /* 0x0CA */
  short Life;             /* 0x0CC */
  short Max_life;         /* 0x0CE */
  uchar padD0[0x20];      /* 0x0D0 */
  long pKan;              /* 0x0F0 */
  long pSeq;              /* 0x0F4 */
  uchar padF8[0x10];      /* 0x0F8 */
  SHIBA_PARTS *pParts;    /* 0x108 */
  uchar pad10C[0x15];     /* 0x10C */
  uchar Neck_no;          /* 0x121 */
  uchar pad122[2];        /* 0x122 */
  short Spd_base_x;       /* 0x124 */
  uchar pad126[2];        /* 0x126 */
  short Spd_base_z;       /* 0x128 */
  uchar pad12A[0x2A];     /* 0x12A */
  long L_pl;              /* 0x154 */
} SHIBA_EM;

/* The game work G, only the fields used here. */
typedef struct SHIBA_GLOBAL {
  uchar pad0[0x2120];
  ulong System_flg;       /* 0x2120 */
  uchar pad2124[0x14];
  void *pRoom;            /* 0x2138 */
  uchar *pFree_work_head; /* 0x213C */
  uchar *pFree_work;      /* 0x2140 */
  SHIBA_EM *pEm;          /* 0x2144 */
  long Cccut;             /* 0x2148 */
  uchar pad214C[0x340];
  uchar Ctpage;           /* 0x248C */
  uchar Cclut;            /* 0x248D */
  uchar pad248E[6];
  SHIBA_EM Player;        /* 0x2494 */
  uchar pad25EC[0x5210];
  ulong Status_flg;       /* 0x77FC */
  uchar pad7800[0x4A];
  short Cut_no;           /* 0x784A */
} SHIBA_GLOBAL;

/* Task work, 0x38 bytes. */
typedef struct SHIBA_TASK {
  long Routine;           /* 0x00 */
  long pad4;              /* 0x04 */
  short No;               /* 0x08 */
  short padA;             /* 0x0A */
  short unkC;             /* 0x0C */
  short Sel_no;           /* 0x0E */
  long pad10;             /* 0x10 */
  long pad14;             /* 0x14 */
  long Move_flg;          /* 0x18: bit 0: the motion plays (D-pad down) */
  long Cut_no;            /* 0x1C */
  long Link;              /* 0x20, linked draw task; in a draw task 1 while it has a model */
  long pEm;               /* 0x24 */
} SHIBA_TASK;

/* The game test menu table (from Shi_tbl_init). Items 0..2 are the game mode (1: easy), the stage
   and the start (0: new game); the file list shares the first words. */
typedef union SHIBA_TBL {
  SHI_TBL_ENT Item[3];
  struct {
    short Num;            /* 0x00, number of names */
    short Sel;            /* 0x02 */
    long Mode;            /* 0x04 */
    long pad8;            /* 0x08 */
    char *pName;          /* 0x0C, 0x6C bytes each */
    short Y;              /* 0x10 */
    short pad12;          /* 0x12 */
    long Stage;           /* 0x14 */
    long pad18[3];        /* 0x18 */
    long Title;           /* 0x24 */
  } s;
} SHIBA_TBL;

/* The game test menu task work, 0x20 bytes. */
typedef struct SHIBA_MENU {
  long Routine;           /* 0x00 */
  long pad4;              /* 0x04 */
  long unk8;              /* 0x08 */
  long Cur;               /* 0x0C */
  long unk10;             /* 0x10 */
  long pad14[2];          /* 0x14 */
  SHIBA_TBL *pTbl;        /* 0x1C */
} SHIBA_MENU;

extern SHIBA_GLOBAL G;

void PSMTXMultVec(Mtx m, float *pSrc, float *pDst);

void Efb_copy_move(SHIBA_TASK *pT);
long Shiba_boot(ulong *pMode);
void Shiba_boot_print(void);
long Shiba_tim_test(void);
void Shiba_tim_test_init(void);
long Shiba_card_test(void);
long Shiba_model_test(void);
void Shiba_model_test_init(void);
long Shiba_sel_menu_task(SHIBA_TASK *pT, ulong Flg);
long Shiba_pl_task(SHIBA_TASK *pT, ulong Flg);
long Shiba_pl_draw_task(SHIBA_TASK *pT, ulong Flg);
SHIBA_TASK *Shiba_pl_task_set(long a, SHIBA_TASK *pLink, long Start);
long Shiba_em_task(SHIBA_TASK *pT, ulong Flg);
long Shiba_em_draw_task(SHIBA_TASK *pT, ulong Flg);
SHIBA_TASK *Shiba_em_task_set(long a, SHIBA_TASK *pLink, long Start);
long Shiba_game_test(void);
void Shiba_game_test_init(void);
long Shiba_game_menu_task(SHIBA_MENU *pT, ulong Flg);

static ulong Shiba_mode;

long Shiba_pl_pos[2] = {0, 0};

long Efb_copy_task(SHIBA_TASK *pT, ulong Flg) {
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
  case 1:
    Efb_copy_move(pT);
    break;
  case 0xf0:
    D_put_efb_ctr(0x16);
    D_put_flg &= ~DPUT_EFB_ALL;
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

void Efb_copy_move(SHIBA_TASK *pT) {
  if (!(D_put_flg & DPUT_EFB_READY) && (D_put_flg & DPUT_EFB_REQ)) {
    D_put_efb_ctr(4);
    if (D_put_efb_ctr(0xb)) {
      D_put_flg |= DPUT_EFB_READY;
    }
  } else if (D_put_flg & DPUT_EFB_FREE) {
    D_put_efb_ctr(0x16);
    D_put_flg &= ~DPUT_EFB_ALL;
  }
  if ((D_put_flg & (DPUT_EFB_READY | 0x100)) == (DPUT_EFB_READY | 0x100)) {
    if (!(G.System_flg & SYS_CONFIG) && !(G.System_flg & SYS_PL_DEAD) && !(G.System_flg & SYS_DOOR_DEMO) &&
        !(G.System_flg & SYS_ENDING) && !(G.System_flg & SYS_MOVIE) && !(G.Status_flg & STAT_STATUS_SCREEN)) {
      D_put_efb_ctr(7);
      D_put_efb_ctr(9);
    } else {
      D_put_efb_ctr(0x13);
    }
  }
}

long Shiba_boot(ulong *pMode) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Shiba_boot_print();
    Sys_work.Routine++;
    break;
  case 1:
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(0);
    Pad_status_read();
    *pMode = (*pMode & ~0xFF) | 2;
    Sys_work.Routine++;
    Sys_task_run(5, 0x1e);
    Sys_task_run(0, 5);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_task_run(5, 0x1e);
      Sys_task_run(0, 5);
      Sys_work.Frame_rest--;
    }
    break;
  case 2:
    Sys_work.Routine++;
    break;
  case 3:
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    *pMode &= ~0x200;
    Sys_work.Routine = Sys_work.Main_sel = 0;
    break;
  }
  return Sys_work.Exit_code;
}

long Shiba_main(long a) {
  Shiba_mode &= 0xFF;
  Shiba_mode |= 0x200;
  Sys_work.Routine = Sys_work.Main_sel = 0;
  do {
    switch (Shiba_mode & 0x3FF) {
    default:
      Shiba_boot(&Shiba_mode);
      break;
    case 0:
      Shiba_tim_test();
      break;
    case 1:
      Shiba_model_test();
      break;
    case 2:
      Shiba_game_test();
      break;
    case 3:
      Shiba_card_test();
      break;
    case 4:
      Sys_work.Exit_code = 1;
      Sys_work.Routine = -1;
      break;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code == 0);
  return Sys_work.Exit_code;
}

void Shiba_boot_print(void) {
}

/* Not called: prints the characters of the debug font. */
static void Shiba_font_print(void) {
  Dbg_printf("0123456789\n");
  Dbg_printf("!\"#$%&'()*+,-./:;<=>?@[\\]^_{|}~\n");
  Dbg_printf("ABCDEFGHIJKLMNOPQRSTUVWXYZ\n");
  Dbg_printf("abcdefghijklmnopqrstuvwxyz\n");
  Dbg_printf("\x82\x4f\x82\x50\x82\x51\x82\x52\x82\x53\x82\x54\x82\x55\x82\x56\x82\x57\x82\x58\n");
}

long Shiba_tim_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    D_put_init(0x40, 0);
    Gxt_init(0);
    Shiba_tim_test_init();
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(0);
    Sys_reset_ck(0);
    Pad_status_read();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_task_run(0, 5);
      Sys_task_run(5, 10);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    D_put_exit();
    Gxt_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

void Shiba_tim_test_init(void) {
  Dbg_print_pos_set(16, 16);
  D_put_gx_init();
  Camera_ortho_task_set();
  Camera_persp_task_set(0);
  Tim_test_task_set();
}

/* Disc status: -1 fatal, 1 waiting for the user (no disc, cover open, wrong disc, retry). */
long Shiba_dvd_err_ck(void) {
  switch (Sys_work.Drive_status) {
  case DVD_STATE_FATAL_ERROR:
    return -1;
  case DVD_STATE_NO_DISK:
    return 1;
  case DVD_STATE_COVER_OPEN:
    return 1;
  case DVD_STATE_WRONG_DISK:
    return 1;
  case DVD_STATE_RETRY:
    return 1;
  }
  return 0;
}

/* Reads a file and opens it again while the drive waits for the user. */
void Shiba_dvd_test(void) {
  DVDFileInfo Fi;
  ulong Size2[16];
  DVDFileInfo Fi2[16];
  ulong Size;
  void *pBuf;
  ulong n;

  if (DVDOpen("config/moni2.tpl", &Fi)) {
    Size = (Fi.length + 0x1f) & ~0x1f;
    pBuf = Sys_heap_alloc_end(&Sys_heap, Size);
    DVDReadAsyncPrio(&Fi, pBuf, Size, 0, 0, 2);
    n = 0;
    while ((Sys_work.Drive_status = DVDGetCommandBlockStatus(&Fi)) != DVD_STATE_END) {
      DVDGetTransferredSize(&Fi);
      if (Shiba_dvd_err_ck() == 1 && n < 16) {
        if (DVDOpen("config/moni2.tpl", &Fi2[n])) {
          Size2[n] = Size;
          DVDReadAsyncPrio(&Fi2[n], pBuf, Size2[n], 0, 0, 2);
          n++;
        }
      }
    }
    DVDGetTransferredSize(&Fi);
    DVDClose(&Fi);
    if (n != 0) {
      while (--n != 0) {
        DVDClose(&Fi2[n]);
      }
      DVDClose(&Fi2[n]);
    }
    Sys_heap_free(&Sys_heap, pBuf);
  }
}

long Shiba_card_test(void) {
  SHIBA_TASK *pT;

  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    D_put_init(0x40, 0);
    pT = Sys_task_add(8, Card_test_task, 0xa8);
    pT->Routine = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(0);
    Sys_reset_ck(0);
    Pad_status_read();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_task_run(0, 5);
      Sys_task_run(5, 10);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    Gxt_exit();
    D_put_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

long Shiba_model_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    D_put_init(0x40, 0);
    Tera_init();
    Sys_debug_init(0);
    Sys_vi_start();
    Shiba_model_test_init();
    Shi_init();
    Sys_work.Frame_wait = 2;
    VIWaitForRetrace();
    Sys_work.Routine++;
  case 1:
    Tera_prepass_set(-1);
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(Sys_work.Frame_wait);
    Sys_reset_ck(0);
    Pad_status_read();
    Pad_queue_flush(0);
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(1);
    Tera_list_clr();
    break;
  case -1:
    Exit_scheduler();
    Shi_exit();
    D_put_exit();
    Gxt_exit();
    Tera_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Pad_mode_select(1);
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

void Shiba_model_test_init(void) {
  SHIBA_GLOBAL *pG;
  SHIBA_TASK *pT;
  long Size;
  char Name[] = "Bio19/Data_j/rdt/R10D.rdt";

  Dbg_print_pos_set(16, 32);
  Dbg_work_get(0x72, 0);
  Init_scheduler();
  Scheduler();
  D_put_gx_init();
  Camera_ortho_task_set();
  Camera_persp_task_set(0);
  Test_em_add(0);
  Set_stage();
  pG = &G;
  pG->pFree_work = pG->pFree_work_head;
  pG->pRoom = pG->pFree_work;
  Size = File_load(Name, pG->pRoom);
  Rdt_reloc(pG->pRoom);
  pG->pFree_work += Size;
  G.Cccut = (long)Ccut_serach(0);
  pT = Sys_task_add(0x10, Floor_draw_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  Sys_work.pFloor_task = pT;
  pT = Sys_task_add(5, Shiba_sel_menu_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  Gxt_vram_load((long)("/bio19/data_j/etc2/core00j.tim"), 0, 0, 0, 0);
}

long Shiba_sel_menu_task(SHIBA_TASK *pT, ulong Flg) {
  long *pSel;
  SHIBA_TASK *pT2;

  pSel = Dbg_work_get(0x69, 0);
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    Pad_queue_flush(0);
    pT->Sel_no = 0;
    pT->unkC = 1;
    pT->Routine++;
    break;
  case 1:
    pSel[1] = 1;
    pT->Routine++;
    break;
  case 2:
    Tim_test_task_set();
    pT2 = Sys_task_add(0x10, Shiba_pl_draw_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
      pT2->Link = 0;
    }
    Sys_work.pPl_draw_task = pT2;
    pT2 = Sys_task_add(0x10, Shiba_em_draw_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
      pT2->Link = 0;
    }
    Sys_work.pEm_draw_task = pT2;
    if (pSel[0] != 0x10) {
      pT2 = Shiba_pl_task_set(pSel[0], Sys_work.pPl_draw_task, 0);
      Sys_work.pPl_task = pT2;
    } else {
      Sys_work.pPl_task = 0;
    }
    pT2 = Shiba_em_task_set(pSel[1], Sys_work.pEm_draw_task, 0);
    Sys_work.pEm_task = pT2;
    pT2 = Sys_task_add(5, Dbg_menu_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
    }
    pT->Routine = 0xf0;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

long Shiba_pl_task(SHIBA_TASK *pT, ulong Flg) {
  SHIBA_EM *pPl;
  SHIBA_TASK *pLink;
  float x;
  float z;
  float V[3];

  pLink = (SHIBA_TASK *)pT->Link;
  pPl = &G.Player;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pPl->Id = pT->No;
    pPl->Be_flg |= BE_ACTIVE;
    Init_item_set();
    Player_set((struct ENEMY_WORK *)pPl);
    if (pPl->Max_life == 0) {
      pPl->Max_life = 200;
    }
    pPl->Life = pPl->Max_life;
    pPl->Pos_x = Shiba_pl_pos[0];
    pPl->Pos_z = Shiba_pl_pos[1];
    pPl->Pos_y = 0;
    G.pEm = pPl;
    pPl->Move_no = 0;
    *(long *)&G.Player.Routine_0 = 0;
    Player_move((struct ENEMY_WORK *)pPl);
    pT->Move_flg = 0;
    pLink->Link = 1;
    pT->Routine++;
    break;
  case 1:
    Key_trans_dbg();
    if (Pad_status_all.Button & PAD_TRIGGER_Z) {
      if (Pad_status_all.Down & PAD_BUTTON_LEFT) {
        pPl->Routine_1 = (pPl->Routine_1 + 1) % 5;
      }
      if (Pad_status_all.Down & PAD_BUTTON_RIGHT) {
        pPl->Routine_0 = (pPl->Routine_0 + 1) % 3;
      }
      if (pPl->Routine_0 == 0) {
        pPl->Routine_0 = 1;
      }
    } else {
      if (pT->Move_flg & 1) {
        if (Pad_status_all.Trg & PAD_BUTTON_LEFT) {
          pPl->Life -= 10;
          if (pPl->Life < 0) {
            pPl->Life = 0;
          }
        } else if (Pad_status_all.Trg & PAD_BUTTON_RIGHT) {
          pPl->Life += 10;
          if (pPl->Life > pPl->Max_life) {
            pPl->Life = pPl->Max_life;
          }
        }
      } else if (Pad_status_all.Down & PAD_BUTTON_A) {
        pPl->Pos_z = 0;
        pPl->Pos_x = 0;
      }
      if (Pad_status_all.Trg & PAD_BUTTON_DOWN) {
        pT->Move_flg ^= 1;
      }
      Dbg_printf("LIFE %d:M CNT %d:R0 %d,R1 %d\n", pPl->Life, pPl->Move_cnt, pPl->Routine_0, pPl->Routine_1);
      Dbg_printf("ID %x:POS %d,%d\n", pPl->Id, pPl->Pos_x, pPl->Pos_z);
    }
    G.pEm = pPl;
    if (pT->Move_flg & 1) {
      Dbg_printf("M CNT %d:", pPl->Move_cnt);
      pPl->Be_flg &= ~(BE_DODGE_AIM | BE_SHOVE);
      Player_move((struct ENEMY_WORK *)pPl);
      pPl->Be_flg &= ~(BE_DODGE | 0x40000000);
    } else {
      z = 64.0f * Pad_status[0].Stick[1];
      x = 64.0f * Pad_status[0].Stick[0];
      V[2] = z;
      V[0] = x;
      V[1] = 0.0f;
      PSMTXMultVec(*Camera_mtx_get(0x79), V, V);
      pPl->Pos_x += (long)V[0];
      pPl->Pos_z += (long)V[2];
    }
    Test_em_trans((ulong)pPl, 1);
    Shiba_pl_pos[0] = pPl->Pos_x;
    Shiba_pl_pos[1] = pPl->Pos_z;
    break;
  case 0xf0:
    pLink->Link = 0;
    pLink->pEm = 0;
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

long Shiba_pl_draw_task(SHIBA_TASK *pT, ulong Flg) {
  float M[3][4];
  ulong Sxy[3];
  VECTOR3 Eye;
  VECTOR3 At;
  float V[3];
  SHIBA_EM *pPl;
  SHIBA_PARTS *pP;
  long i;
  long pTmd;

  Dbg_menu_get();
  pPl = &G.Player;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
  case 1: {
    SVECTOR Tri[3] = {{-500, -500, 0, 0}, {500, -500, 0, 0}, {0, 500, 0, 0}};
    SHI_CAMERA *pCam;

    pCam = D_put_cam3d_get(0);
    SetGeomScreen(290);
    SetGeomOffset(160, 120);
    Eye.vx = pCam->Eye.x;
    Eye.vy = pCam->Eye.y;
    Eye.vz = pCam->Eye.z;
    At.vx = pCam->At.x;
    At.vy = pCam->At.y;
    At.vz = pCam->At.z;
    Set_view((long *)&Eye, (long *)&At);
    gte_SetRotMatrix(&GsWSMATRIX);
    gte_SetTransMatrix(&GsWSMATRIX);
    gte_ldv3(&Tri[0], &Tri[1], &Tri[2]);
    gte_rtpt_b();
    gte_stsxy3((long *)&Sxy[0], (long *)&Sxy[1], (long *)&Sxy[2]);
    Dbg_printf("SXY %d,%d:%d,%d:%d,%d\n", (short)(Sxy[0] & 0xffff), (short)(Sxy[0] >> 16), (short)(Sxy[1] & 0xffff),
               (short)(Sxy[1] >> 16), (short)(Sxy[2] & 0xffff), (short)(Sxy[2] >> 16));
  }
    if (pT->Link != 0 && pPl != 0) {
      GXColor Amb = {0x80, 0x80, 0x80, 0xFF};
      GXColor Mat = {0xFF, 0xFF, 0xFF, 0xFF};

      GXInvalidateTexAll();
      Light_data_set(pPl->Light_no, 0);
      Light_gx_load(*Camera_mtx_get(0x76), 0, 0, 0);
      if (Sys_conf.Flg & 2) {
        Light_disp(7, pPl->Pos_x, -1000.0f, pPl->Pos_z);
        Em_axis_disp((struct D_EM_WORK *)pPl, 0);
      }
      Gxt_model_gx_set(0, Amb, Mat);
      if ((pPl->Be_flg & BE_ACTIVE) && pPl->Parts_num != 0) {
        pP = pPl->pParts;
        for (i = 0; i < pPl->Parts_num; pP++, i++) {
          D_put_project_vec(pP->Workm.t[0], pP->Workm.t[1], pP->Workm.t[2], *Camera_mtx_get(0x76), V);
          Dbg_print_pos_save(V[0], V[1], 0);
          Dbg_printf("%d\n", i);
          Dbg_print_pos_save(0, 0, 1);
          if ((pP->Be_flg & PBE_ACTIVE) && (pP->Flg & 1)) {
            pTmd = pP->pTmd;
            if (pP->Flg & 0x10) {
              Matrix_to_mtx(&pP->Workm, M);
              D_put_axis(0, M, 200.0f);
              Gxm_skin_draw(pPl, pP, 0, 0, *Camera_mtx_get(0x76), 0);
            } else {
              Matrix_to_mtx(&pP->Workm, M);
              D_put_axis(0, M, 100.0f);
              Gxm_mtx_set(M, *Camera_mtx_get(0x76));
              Gxm_strip_draw(pP, (struct GXM_TMD *)pTmd, 0, 0, 0);
            }
          } else {
            Matrix_to_mtx(&pP->Workm, M);
            D_put_axis(0, M, 50.0f);
          }
        }
      }
    }
    break;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

SHIBA_TASK *Shiba_pl_task_set(long a, SHIBA_TASK *pLink, long Start) {
  SHIBA_TASK *pT;

  pT = Sys_task_add(6, Shiba_pl_task, 0x38);
  if (pT) {
    pT->Routine = 0;
    pT->No = a;
    pT->Link = (long)pLink;
    if (Start) {
      Sys_task_call(pT);
    }
  }
  return pT;
}

static uchar Shiba_em_id_tbl[0x44] = {
  0x00, EM_ZON_NOR, EM_ZON_WOMAN, EM_ZON_DEBU, EM_ZON_WOMAN2, EM_ZON_POL, EM_ZON_BK, EM_ZON_SWT, EM_ZON_NOR2,
  EM_ZON_GUCHO, EM_ZON_MANY3, EM_ZON_MSA, EM_ZON_MDOC, EM_ZON_WOMAN3, EM_ZON_MANYPOL, EM_ZON_MANY2,
  EM_ZON_MANY, EM_DOG, EM_KARASU, EM_HUNTER, EM_NEW_ENEMY, EM_HUNTER_S, EM_KUMO, EM_KOKUMO, EM_DD_EGG, EM_DD2,
  EM_YOUHEI, EM_ZON_HAND, EM_ZON_MURPHY, EM_ZON_MARVIN, EM_MIMIZU, EM_MIMIZU_S, EM_MIMIZU0, EM_TUISEKI,
  EM_TUISEKI12, EM_TUISEKI2, EM_TUISEKI_SYO, EM_TUISEKI3, EM_TUISEKI3_SYO, EM_TUISEKI2_TEN, EM_TUISEKI12_SYO,
  EM_HELI_NOR, EM_HELI, EM_CODE, EM_CARLOS, EM_MICHEAL, EM_NICHOLAI, EM_BRAD, EM_OYAZI, EM_MURPHY,
  EM_KANSHISYA, EM_MARVIN, EM_BRAD_D, EM_OYAZI_D, EM_CM_TALENT, EM_JILL, EM_CARLOS2, EM_CARLOS3, EM_NICHOLAI2,
  EM_JILL2, EM_NICHOLAI_D, EM_SECRETARY, EM_JILL_HUJ, EM_JILL_STA, EM_JILL_WSU, EM_JILL_MPO, EM_JILL_REJ,
  EM_BRIAN,
};

long Shiba_em_task(SHIBA_TASK *pT, ulong Flg) {
  SHIBA_EM *pEm;
  SHIBA_TASK *pLink;
  long Dx;
  long Dz;

  pEm = (SHIBA_EM *)pT->pEm;
  pLink = (SHIBA_TASK *)pT->Link;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    if (pT->No == 0) {
      pT->Routine = 2;
      pLink->Link = 0;
      pT->pEm = 0;
      break;
    }
    pT->pEm = (long)Sys_heap_alloc(&Sys_heap, 0x1fc);
    if (pT->pEm == 0) {
      break;
    }
    G.Cclut = 0x11;
    G.Ctpage = 0x1a;
    G.pFree_work = &Free_work_buf[0xbe100];
    pEm = (SHIBA_EM *)pT->pEm;
    Test_em_add((struct D_EM_WORK *)pEm);
    Test_em_set((ulong)pEm, Shiba_em_id_tbl[pT->No]);
    pEm->Be_flg |= BE_ACTIVE;
    if (pT->No < 0x11) {
      pEm->Neck_no = 1;
    } else {
      pEm->Neck_no = 0;
    }
    *(ulong *)&pEm->Move_no = Swap32(0);
    pT->Move_flg = 0;
    pT->Cut_no = G.Cut_no;
    pLink->pEm = pT->pEm;
    pLink->Link = 1;
    pT->Routine++;
    break;
  case 1:
    if (!(Pad_status_all.Button & PAD_TRIGGER_Z) && pT->No < 0x11 && (Pad_status_all.Trg & PAD_BUTTON_DOWN)) {
      pT->Move_flg ^= 1;
    }
    G.pEm = pEm;
    if (pT->Move_flg & 1) {
      Dbg_printf("NAME %s: M CNT %d\n", Em_name_get(pT->No), pEm->Move_cnt);
      Joint_move((struct ENEMY_WORK *)pEm, pEm->pKan, pEm->pSeq, 0x100);
      Dbg_printf("POS %d,%d:%d,%d\n", pEm->Pos_x, pEm->Pos_z, pEm->Spd_base_x, pEm->Spd_base_z);
    }
    if (pLink->Link & 1) {
      Dx = (pEm->Pos_x - G.Player.Pos_x) >> 1;
      Dz = (pEm->Pos_z - G.Player.Pos_z) >> 1;
      pEm->L_pl = SquareRoot0(Dx * Dx + Dz * Dz) * 2;
    } else {
      pEm->L_pl = -1;
    }
    Test_em_trans((ulong)pEm, 0);
    break;
  case 0xf0:
    pLink->Link = 0;
    pLink->pEm = 0;
    pT->Routine = 0xf1;
  case 0xf1:
    if (pEm) {
      Test_em_del((struct D_EM_WORK *)pEm);
      Sys_heap_free(&Sys_heap, pEm);
    }
    Sys_task_del(pT);
    break;
  case 2:
    break;
  }
  return 0;
}

long Shiba_em_draw_task(SHIBA_TASK *pT, ulong Flg) {
  float M[3][4];
  SHIBA_EM *pEm;
  long pTmd;
  SHIBA_PARTS *pP;
  long i;

  Dbg_menu_get();
  pEm = (SHIBA_EM *)pT->pEm;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
  case 1:
    if (pT->Link != 0 && pEm != 0) {
      GXColor Amb = {0xFF, 0xFF, 0xFF, 0xFF};
      GXColor Mat = {0x80, 0x80, 0x80, 0xFF};

      GXInvalidateTexAll();
      Light_data_set(pEm->Light_no, 0);
      Light_gx_load(*Camera_mtx_get(0x76), 0, 0, 0);
      if (Sys_conf.Flg & 2) {
        Light_disp(7, pEm->Pos_x, -1000.0f, pEm->Pos_z);
        Em_axis_disp((struct D_EM_WORK *)pEm, 0);
      }
      Gxt_model_gx_set(0, Mat, Amb);
      if ((pEm->Be_flg & BE_ACTIVE) && pEm->Parts_num != 0) {
        pP = pEm->pParts;
        for (i = 0; i < pEm->Parts_num; pP++, i++) {
          if ((pP->Be_flg & PBE_ACTIVE) && (pP->Flg & 1)) {
            pTmd = pP->pTmd;
            if (pP->Flg & 0x10) {
              Matrix_to_mtx(&pP->Workm, M);
              D_put_axis(0, M, 200.0f);
              Gxm_skin_draw(pEm, pP, 0, 0, *Camera_mtx_get(0x76), 0);
            } else {
              Matrix_to_mtx(&pP->Workm, M);
              D_put_axis(0, M, 100.0f);
              Gxm_mtx_set(M, *Camera_mtx_get(0x76));
              Gxm_strip_draw(pP, (struct GXM_TMD *)pTmd, 0, 0, 0);
            }
          } else {
            Matrix_to_mtx(&pP->Workm, M);
            D_put_axis(0, M, 50.0f);
          }
        }
      }
    }
    break;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

SHIBA_TASK *Shiba_em_task_set(long a, SHIBA_TASK *pLink, long Start) {
  SHIBA_TASK *pT;

  pT = Sys_task_add(7, Shiba_em_task, 0x38);
  if (pT) {
    pT->Routine = 0;
    pT->No = a;
    pT->Link = (long)pLink;
    if (Start) {
      Sys_task_call(pT);
    }
  }
  return pT;
}

long Shiba_game_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    D_put_init(0x40, 0);
    Shi_init();
    Shiba_game_test_init();
    Sys_work.Frame_wait = 2;
    Sys_debug_init(0);
    Sys_vi_start();
    VIWaitForRetrace();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(Sys_work.Frame_wait);
    Sys_reset_ck(0);
    Pad_status_read();
    Pad_queue_flush(0);
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(1);
    break;
  case -1:
    Shi_exit();
    D_put_exit();
    Gxt_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Pad_mode_select(1);
    Sys_work.Exit_code = 2;
    break;
  }
  return Sys_work.Exit_code;
}

void Shiba_game_test_init(void) {
  SHIBA_MENU *pT;

  Dbg_print_pos_set(16, 32);
  pT = Sys_task_add(5, Shiba_game_menu_task, 0x20);
  if (pT) {
    pT->Routine = 0;
  }
}

long Shiba_game_menu_task(SHIBA_MENU *pT, ulong Flg) {
  char *pName;
  char *pDst;
  char Buf[0x18];
  long i;

  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    if (Shi_tbl_init((struct SHI_TBL *)pT, 3) == 0) {
      pT->unk8 = 0;
      pT->Cur = 0;
      pT->unk10 = 0;
      pT->Routine++;
    }
    break;
  case 1:
    if (Pad_status[0].Down & (PAD_BUTTON_START | PAD_BUTTON_A)) {
      pT->Routine++;
      break;
    }
    if (Pad_status[0].Button & (PAD_STICK_LEFT | PAD_STICK_RIGHT | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
      if (Pad_status[0].Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
        pT->pTbl->Item[pT->Cur].Val--;
      } else if (Pad_status[0].Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
        pT->pTbl->Item[pT->Cur].Val++;
      }
    } else {
      if (Pad_status[0].Down & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        pT->Cur--;
      } else if (Pad_status[0].Down & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        pT->Cur++;
      }
      if (pT->Cur < 0) {
        pT->Cur = 2;
      } else if (pT->Cur > 2) {
        pT->Cur = 0;
      }
    }
    if (pT->pTbl->s.Mode < 0) {
      pT->pTbl->s.Mode = 1;
    } else if (pT->pTbl->s.Mode > 1) {
      pT->pTbl->s.Mode = 0;
    }
    if (pT->pTbl->s.Stage < 0) {
      pT->pTbl->s.Stage = 4;
    } else if (pT->pTbl->s.Stage > 4) {
      pT->pTbl->s.Stage = 0;
    }
    if (pT->pTbl->s.Title < 0) {
      pT->pTbl->s.Title = 2;
    } else if (pT->pTbl->s.Title > 2) {
      pT->pTbl->s.Title = 0;
    }
    Dbg_print_pos_set(200, 140);
    Dbg_printf("---- SELECT MENU ----\n\n");
    for (i = 0; i < 3; i++) {
      switch (i) {
      case 0:
        if (pT->pTbl->s.Mode) {
          sprintf(Buf, "EASY");
        } else {
          sprintf(Buf, "NORMAL");
        }
        if (pT->Cur == i) {
          Dbg_printf_color(0xffff00ff, "GAME MODE : %s\n", Buf);
        } else {
          Dbg_printf("GAME MODE : %s\n", Buf);
        }
        break;
      case 1:
        if (pT->Cur == i) {
          Dbg_printf_color(0xffff00ff, "STAGE_NO : %d\n", pT->pTbl->s.Stage + 1);
        } else {
          Dbg_printf("STAGE_NO : %d\n", pT->pTbl->s.Stage + 1);
        }
        break;
      case 2:
        if (pT->Cur == i) {
          if (pT->pTbl->s.Title) {
            Dbg_printf_color(0xffff00ff, "  TITLE\n");
          } else {
            Dbg_printf_color(0xffff00ff, " NEW GAME\n");
          }
        } else {
          if (pT->pTbl->s.Title) {
            Dbg_printf("  TITLE\n");
          } else {
            Dbg_printf(" NEW GAME\n");
          }
        }
        break;
      }
    }
    break;
  case 2:
    pT->Routine = 0xf0;
    break;
  case 3:
    pName = pT->pTbl->s.pName;
    pDst = (char *)&Sys_work.Fade_lv;
    if (Pad_status_all.Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
      pT->pTbl->s.Sel++;
    } else if (Pad_status_all.Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
      pT->pTbl->s.Sel--;
    } else if (Pad_status_all.Down & PAD_BUTTON_A) {
      strcpy(pDst, pName + pT->pTbl->s.Sel * 0x6c);
      Sys_heap_free(&Sys_heap, pName);
      pT->Routine = 0xf0;
      break;
    } else if (Pad_status_all.Down & PAD_BUTTON_B) {
      pT->pTbl->s.Title = 0;
      Sys_heap_free(&Sys_heap, pName);
      pT->Routine = 0xf0;
      break;
    }
    if (pT->pTbl->s.Sel < 0) {
      pT->pTbl->s.Sel = pT->pTbl->s.Num - 1;
    } else if (pT->pTbl->s.Sel >= pT->pTbl->s.Num) {
      pT->pTbl->s.Sel = 0;
    }
    if (Pad_status_all.Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
      pT->pTbl->s.Y += 4;
    } else if (Pad_status_all.Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
      pT->pTbl->s.Y -= 4;
    }
    Dbg_print_pos_set(32, pT->pTbl->s.Y);
    for (i = 0; i < pT->pTbl->s.Num; i++) {
      if (i == pT->pTbl->s.Sel) {
        Dbg_printf_color(0xffff00ff, "%s\n", pName);
      } else {
        Dbg_printf("%s\n", pName);
      }
      pName += 0x6c;
    }
    break;
  case 0xf0:
    Sys_work.Test_work[0] = pT->pTbl->s.Stage;
    Sys_work.Test_work[1] = pT->pTbl->s.Mode;
    Sys_work.Test_work[2] = pT->pTbl->s.Title;
    Sys_work.Test_work[7] = 1;
    Sys_work.Sys_mode = 2;
    Sys_work.Routine = -1;
    pT->Routine = 0xf1;
  case 0xf1:
    Shi_tbl_free((struct SHI_TBL *)pT);
    Sys_task_del(pT);
    break;
  }
  return 0;
}
