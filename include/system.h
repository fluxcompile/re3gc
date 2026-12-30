#ifndef SYSTEM_H
#define SYSTEM_H

#include "types.h"

/* SYSTEM_WORK.Flg. SYSF_BUSY and SYSF_NO_RESET both hold back a reset. */
#define SYSF_DVD_ERR 0x1
#define SYSF_DVD_FATAL 0x2
#define SYSF_BUSY 0x4
#define SYSF_RESET_DOWN 0x8
#define SYSF_RESET 0x10
#define SYSF_NO_RESET 0x40
#define SYSF_STREAM_READ 0x80

typedef struct SYSTEM_WORK {
  float Mtx_ident[3][4];  /* 0x000 */
  ulong Frame;            /* 0x030 */
  ulong Pad_frame;        /* 0x034 */
  ulong Render_cnt;       /* 0x038 */
  ulong Frame_rest;       /* 0x03C, frames to run */
  long pad40;             /* 0x040 */
  long Sys_mode;          /* 0x044 */
  long Sub_mode;          /* 0x048 */
  long Routine;           /* 0x04C */
  long Main_sel;          /* 0x050: the test menu chose the game itself; only cleared */
  long Draw_flg;          /* 0x054 */
  uchar pad58[4];         /* 0x058 */
  long Exit_code;         /* 0x05C */
  long Test_work[8];      /* 0x060: from the game test menu: [0] stage, [1] easy, [2] start (0 new game), [7] chosen;
                             [2] is also the number in the debug save's name */
  long Fade_lv;           /* 0x080 */
  long Fade_flg;          /* 0x084 */
  uchar pad88[0x18];      /* 0x088 */
  long Dbg_ofs_x;         /* 0x0A0 */
  long Dbg_ofs_y;         /* 0x0A4 */
  uchar Dbg_val[0x1B8];   /* 0x0A8, debug variables (GC_MISC_DBG) */
  struct SHIBA_TASK *pFloor_task; /* 0x260 */
  struct SHIBA_TASK *pPl_draw_task; /* 0x264 */
  struct SHIBA_TASK *pEm_draw_task; /* 0x268 */
  struct SHIBA_TASK *pPl_task; /* 0x26C */
  struct SHIBA_TASK *pEm_task; /* 0x270 */
  uchar pad274[0x2C];     /* 0x274 */
  struct REL_HEAD *pRel;  /* 0x2A0 */
  uchar pad2A4[0x5BC];    /* 0x2A4 */
  long unk860;            /* 0x860 */
  long Country;           /* 0x864 */
  long Language;          /* 0x868 */
  ulong Flg;              /* 0x86C */
  long Dvd_err;           /* 0x870 */
  long Drive_status;      /* 0x874 */
  long Chara;             /* 0x878 */
  long Line_cnt;          /* 0x87C */
  long Shake_flg;         /* 0x880 */
  long Dvd_log_no;        /* 0x884 */
  uchar pad888[0xC];      /* 0x888 */
  void (*Reset_func)(long a); /* 0x894 */
  long Frame_wait;        /* 0x898 */
} SYSTEM_WORK;

/* SYS_CONF_WORK.Flg */
#define CONF_DEBUG_DISP 0x1
#define CONF_HEAP_BAR 0x1000

typedef struct SYS_CONF_WORK {
  short Debug;            /* 0x0 */
  uchar Sys_mode;         /* 0x2 */
  uchar Sub_mode;         /* 0x3 */
  ulong Flg;              /* 0x4 */
  short unk8;             /* 0x8 */
  short unkA;             /* 0xA */
} SYS_CONF_WORK;

typedef struct DISP_WORK {
  long unk0;              /* 0x00 */
  long unk4;              /* 0x04 */
  long unk8;              /* 0x08 */
  long Width;             /* 0x0C */
  long Height;            /* 0x10 */
  long Ofs_x;             /* 0x14 */
  long Ofs_y;             /* 0x18 */
  uchar pad1C[0x18];      /* 0x1C */
  long unk34;             /* 0x34 */
  long unk38;             /* 0x38 */
  long Xfb;               /* 0x3C */
} DISP_WORK;

extern DISP_WORK Disp_work;
extern SYS_CONF_WORK Sys_conf;
extern SYSTEM_WORK Sys_work;

#endif
