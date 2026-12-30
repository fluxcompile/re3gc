#ifndef SCE_H
#define SCE_H

#include "types.h"
#include "room.h"

/* Event scripts: the script tasks, the scenario work (Sce) and the event areas they set up. */

#define SCE_TASK_FREE 2
#define SCE_TASK_NUM 10
#define SCE_TASK_DOOR 10
#define SCE_TASK_MAX 14

/* SCENARIO.Type */
#define SCE_TYPE_ROOM 0
#define SCE_TYPE_DOOR 1

/* SCE_AOT.Type */
#define SAT_PLAYER 0x1
#define SAT_ENEMY 0x2
#define SAT_OBJECT 0x4
#define SAT_PARTNER 0x8
#define SAT_ACTION 0x10
#define SAT_FRONT 0x20
#define SAT_UNDER 0x40
#define SAT_4P 0x80

/* SCE_AOT.Id: the Sce_at_jump_tbl handler */
#define AOT_ID_NOTHING 0
#define AOT_ID_DOOR 1
#define AOT_ID_ITEM 2
#define AOT_ID_NORMAL 3
#define AOT_ID_MESSAGE 4
#define AOT_ID_EVENT 5
#define AOT_ID_FLG_CHG 6
#define AOT_ID_WATER 7
#define AOT_ID_SAVE 8
#define AOT_ID_ITEMBOX 9
#define AOT_ID_SYS_FLG_SET 10
#define AOT_ID_HIKIDASHI 11
#define AOT_ID_DAMAGE 12
#define AOT_ID_DOOR_DEMO 13
#define AOT_ID_YESNO 14

/* SCE_AOT.nFloor, Super */
#define AOT_FLOOR_ANY 0x80   /* nFloor: on every floor */
#define AOT_SUPER_ON 0x80    /* Super: the area moves with an object (Super & 0x3f its slot) */
#define AOT_SUPER_ENEMY 0x40 /* Super: the area moves with an enemy, not an object */
#define AOT_SLOT_LAST 31     /* G.Sce_aot[31]: the area of a dropped item */

/* IN_DOOR_WORK.Key_id, Key_type, Lock_flg */
#define DOOR_KEY_LOCK 0x80     /* Key_id: locked until the door's Key_flg is on */
#define DOOR_KEY_FLG 0x3f      /* Key_id: the door's Key_flg number */
#define DOOR_KEY_UNLOCK 0xfe   /* Key_type: unlocked from this side */
#define DOOR_KEY_INSIDE 0xff   /* Key_type: locked from the other side */
#define DOOR_LOCK_ASK 0x40     /* Lock_flg: asks first ("Will you go up the ladder?") */
#define DOOR_LOCK_ROOM_MES 0x80 /* Lock_flg: without the key, a message of the room says why */
#define DOOR_LOCK_MES_NO 0xf   /* Lock_flg: number of the DOOR_LOCK_ROOM_MES message */

/* An event script task, 0x174 bytes. */
typedef struct SCE_TASK {
  uchar Routine0;         /* 0x000 */
  uchar Status;           /* 0x001 */
  char Sub_ctr;           /* 0x002 */
  uchar Task_level;       /* 0x003 */
  char Ifel_ctr[4];       /* 0x004 */
  char Loop_ctr[4];       /* 0x008 */
  char Loop_if_class[4][4]; /* 0x00C */
  uchar *Data;            /* 0x01C */
  uchar *Lstack[4][4];    /* 0x020 */
  uchar *Lbreak[4][4];    /* 0x060 */
  short Lcnt[4][4];       /* 0x0A0 */
  ulong Stack[4][8];      /* 0x0C0 */
  ulong *pS_SP;           /* 0x140 */
  uchar *Ret_addr[4];     /* 0x144 */
  void *pWork;            /* 0x154, the work the member commands act on (1 until Work_set) */
  ulong Spd_x[6];         /* 0x158 */
  ulong R_no_bak;         /* 0x170 */
} SCE_TASK;

/* The scenario work (Sce), 0x14B0 bytes. */
typedef struct SCENARIO {
  SCE_TASK Sce_task[SCE_TASK_MAX]; /* 0x0000 */
  uchar pad1458[4];
  uchar *pCScd;           /* 0x145C, the running script file */
  ulong pC_em;            /* 0x1460 */
  ulong *pMizu_div;         /* 0x1464, taken from G.pFree_work by Mizu_div_set */
  ROOM_CUT Camera;        /* 0x1468, the door scene's camera */
  uchar nExt;             /* 0x1488, entries used in Sce_ext */
  uchar unk1489;          /* 0x1489 */
  uchar pad148A[2];
  uchar Type;             /* 0x148C, SCE_TYPE_* */
  uchar Cut_old;          /* 0x148D */
  uchar C_id;             /* 0x148E */
  uchar C_model_type;     /* 0x148F */
  void **pSkin_pos;       /* 0x1490, the loaded enemy's */
  uchar C_kind;           /* 0x1494 */
  uchar Mizu_div_max;     /* 0x1495, the block count of pMizu_div */
  uchar Mizu_div_ctr;     /* 0x1496 */
  uchar Se_vol;           /* 0x1497 */
  uchar Se_tmp0;          /* 0x1498 */
  uchar Se_tmp1;          /* 0x1499 */
  uchar pad149A;
  uchar Skip_st;          /* 0x149B */
  uchar Skip_task;        /* 0x149C */
  uchar Skip_evt;         /* 0x149D */
  uchar Rnd_ctr;          /* 0x149E */
  uchar pad149F;
  short Pl_pos[3];        /* 0x14A0 */
  short Spl_pos[3];       /* 0x14A6 */
  uchar pad14AC[4];
} SCENARIO;

/* SCE_AOT.Data of a door: where it leads, little-endian (G.pSce_aot_on while the door is used). */
typedef struct IN_DOOR_WORK {
  short Next_pos_x;       /* 0x00 */
  short Next_pos_y;       /* 0x02 */
  short Next_pos_z;       /* 0x04 */
  short Next_cdir_y;      /* 0x06 */
  uchar Next_stage;       /* 0x08 */
  uchar Next_room;        /* 0x09 */
  uchar Next_cut;         /* 0x0A */
  uchar Next_nfloor;      /* 0x0B */
  uchar Dtex_type;        /* 0x0C */
  uchar Door_type;        /* 0x0D */
  uchar Knock_type;       /* 0x0E */
  uchar Key_id;           /* 0x0F */
  uchar Key_type;         /* 0x10 */
  uchar Lock_flg;         /* 0x11 */
} IN_DOOR_WORK;

/* An event area (G.Sce_aot), set by the script. Data[] is little-endian. */
typedef struct SCE_AOT {
  uchar Id;               /* 0x00 */
  uchar Type;             /* 0x01, SAT_* */
  char nFloor;            /* 0x02 */
  uchar Super;            /* 0x03 */
  short X;                /* 0x04 */
  short Z;                /* 0x06 */
  ushort W;               /* 0x08 */
  ushort D;               /* 0x0A */
  ushort Data[8];         /* 0x0C */
} SCE_AOT;

/* Game, 0x54 bytes: game loop state (status screen, player light, title demo). */
typedef struct GAME_STATE {
  uchar Doordemo_flg;     /* 0x00 */
  uchar Status_on;        /* 0x01 */
  uchar Plight_flg;       /* 0x02 */
  uchar Plight_cnt;       /* 0x03 */
  uchar Plight_col[3];    /* 0x04, a color */
  uchar pad07;
  uchar Plight_bak[0x28]; /* 0x08, a saved room light set */
  long Plight_pos[3];     /* 0x30, a position */
  uchar pad3C[8];
  ulong Stop_bak;         /* 0x44, G.Stop_flg while the status screen is up */
  uchar *Tbl;             /* 0x48, the title demo's table */
  uchar Key_idx_save;     /* 0x4C */
  uchar Ctrl_flg_save;    /* 0x4D */
  uchar Pdemo_rno;        /* 0x4E, a recorded demo: 1 playing, 2/3 fading out, 0 done */
  uchar No;               /* 0x4F, which title demo plays next */
  ulong Pdemo_cnt;        /* 0x50 */
} GAME_STATE;

/* The status-screen timer that game.c draws (12 bytes). */
typedef struct GAME_TIMER {
  uchar Col;              /* 0x0, text color */
  uchar pad1;
  short Time_cnt;         /* 0x2 */
  short Time2;            /* 0x4 */
  uchar pad6[2];
  ulong Status_flg_old;   /* 0x8, G.Status_flg of the last frame */
} GAME_TIMER;

extern SCENARIO Sce;
extern GAME_STATE Game;
extern GAME_TIMER Game_timer;
extern SCE_AOT *pCAot;
extern ulong (*Sce_jmp_tbl[])(SCE_TASK *pSce);
extern ulong (*Sce_at_jump_tbl[16])(void *p);

/* The scenario flag arrays, by flag group (sce1.c). Only the first 50 entries are
 * pointers; the rest of the 0xD4 bytes is string data. */
extern ulong *Flg_addr[50];
/* 8 bytes, game.c: [0] busy, [1], [2] message number, [3], [4] counter. */
extern uchar Live_select[8];

#endif
