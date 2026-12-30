#include "types.h"
#include "main_work.h"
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
#include "os_types.h"
#include "byteorder.h"
#include "debug_print.h"
#include "game_work.h"
#include "pad_key.h"
#include "be_flg.h"
#include "sce.h"
#include "sys_flg.h"
#include "screens.h"
#include "libgte.h"
#include "em_func.h"
#include "sub.h"
#include "tera.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "misc_bgm.h"
#include "shi_han.h"
#include "mc_card.h"
#include "root_ck.h"
#include "tmd.h"
#include "om.h"
#include "sub_limb.h"
#include "rain.h"
#include "psp.h"
#include "shiba01.h"
#include "em_set.h"
#include "mem_card.h"
#include "moji_sub.h"
#include "gx_model.h"

/* Task work created by Sys_task_add_top (0x184 bytes). */
typedef struct GC_MISC_TASK {
  long Routine;    /* 0x00 */
  long Mode;       /* 0x04 */
  short No;        /* 0x08 */
  short Src_no;    /* 0x0A */
  long padC;       /* 0x0C */
  long unk10;      /* 0x10 */
  long pad14;      /* 0x14 */
  float unk18;     /* 0x18 */
  long Scroll_flg; /* 0x1C: STAT_BG_SCROLL was on at the last tick: the camera follows Scr_ofs */
  SHI_CAMERA Cam;  /* 0x20 */
} GC_MISC_TASK;

ulong Room_id_get(long a);

typedef struct GC_MISC_V3 {
  float v[3];
} GC_MISC_V3;

typedef struct GC_MISC_V4 {
  float v[4];
} GC_MISC_V4;

/* Debug and memory card test screens, camera and light tasks of the game. */

ulong Test_em_mem_top;
char *Card_buf;
CARDStat *Card_stat;
struct GC_MISC_MENU *pDbg_menu;
struct GXT_TEX *pDbg_tex;

long Test_em_dummy[0x7F];
char Card_name[0x24];
char Card_save_name[0x20];
char Shi_tsk_rcsid[] = "$Id: shi_tsk.c,v 1.1.1.1 2002/10/30 12:34:59 kawachi Exp $";

/* Names of the debug display flags (Sys_conf.Flg bits). */
char *Dbg_disp_name_tbl[13] = {
  "CPU", "LIGHT", "HIT4", "BOXHIT", "SCAHIT", "MODEL", "BG",
  "ESP", "EMPOS", "SW0", "SW1", "SW2", "SW3",
};

uchar Light_r_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

uchar Light_g_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

uchar Light_b_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

/* Colors of the three lights and the ambient color. */
uchar Light_col[16] = {0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0x80, 0x80, 0x80, 0xFF};
float Light_vec[9] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
long Light_sw[3] = {0, 0, 0};

/* Work of the TIM viewer task (0x38 bytes). */
typedef struct TIM_TEST_WORK {
  long Routine;           /* 0x00 */
  long pad4;              /* 0x04 */
  short All_flg;          /* 0x08 */
  short pad0A;            /* 0x0A */
  uchar padC[0xC];        /* 0x0C */
  char (*pName)[256];     /* 0x18 */
  long Max;               /* 0x1C */
  long No;                /* 0x20 */
} TIM_TEST_WORK;

extern struct GC_MISC_MENU *pDbg_menu;

/* 0x10-byte item of a debug menu. */
typedef struct GC_MISC_ITEM {
  short Timer;     /* 0x00 */
  short pad2;      /* 0x02 */
  long Val;        /* 0x04 */
  float pad8;      /* 0x08 */
  void *pTask;     /* 0x0C */
} GC_MISC_ITEM;

/* 0x20-byte work at pDbg_menu (same layout as SHI_TBL of shi_han.c). */
typedef struct GC_MISC_MENU {
  long Cursor;     /* 0x00 */
  long Open_flg;   /* 0x04: 0 once it is quit; still 1 when it closes to run one frame */
  long Run_flg;    /* 0x08: its frame loop runs */
  long Pause;      /* 0x0C */
  long Reset_flg;  /* 0x10 */
  ulong Flg;       /* 0x14 */
  void (*Print_func)(struct GC_MISC_MENU *m); /* 0x18 */
  GC_MISC_ITEM *pItem; /* 0x1C */
} GC_MISC_MENU;

/* Model object walked by the debug menu redraw. */
typedef struct GC_MISC_OBJ {
  ulong Be_flg;    /* 0x00 */
  uchar pad4[0xA];
  uchar Light_no;  /* 0x0E */
  uchar padF[0x34 - 0xF];
  uchar Work[0x108 - 0x34]; /* 0x34 */
  long pSin_parts_ptr;     /* 0x108 */
} GC_MISC_OBJ;

/* More fields of the game work. */
typedef struct GC_MISC_GW {
  uchar pad0[0x2120];
  ulong System_flg;          /* 0x2120 */
  uchar pad2124[0x2144 - 0x2124];
  GC_MISC_OBJ *pObj_now;     /* 0x2144 */
  uchar pad2148[0x2664 - 0x2148];
  GC_MISC_OBJ *pObj_tbl[0x2A]; /* 0x2664 */
  GC_MISC_OBJ **ppObj_end;   /* 0x270C */
  uchar pad2710[0x4330 - 0x2710];
  uchar Ob_model[0x75B0 - 0x4330]; /* 0x4330 */
  void *pObj_work_end;       /* 0x75B0 */
  uchar pad75B4[0x7846 - 0x75B4];
  short Stage_no;            /* 0x7846 */
  short Room_no;             /* 0x7848 */
  short Cut_no;              /* 0x784A */
  uchar pad784C[0x7ED0 - 0x784C];
  uchar Bright;              /* 0x7ED0 */
} GC_MISC_GW;

extern struct GXT_TEX *pDbg_tex;

extern GC_MISC_MENU *pDbg_menu;

typedef struct LIGHT_ITEM {
  short Sel;   /* 0x0 */
  short pad2;  /* 0x2 */
  long Val;    /* 0x4 */
  float pad8;  /* 0x8 */
  void *pTask; /* 0xC */
} LIGHT_ITEM;

typedef struct LIGHT_MENU {
  long Cursor;                          /* 0x00 */
  long Open_flg;                        /* 0x04: as GC_MISC_MENU */
  long Run_flg;                         /* 0x08 */
  long Pause;                           /* 0x0C */
  long unk10;                           /* 0x10 */
  ulong Sel_flg;                        /* 0x14 */
  void (*Print_func)(struct LIGHT_MENU *m); /* 0x18 */
  LIGHT_ITEM *pItem;                    /* 0x1C */
} LIGHT_MENU;

/* Object drawn by the menu loop. */
typedef struct LIGHT_OBJ {
  ulong Be_flg;          /* 0x000 */
  uchar pad4[0xA];
  uchar Work_no;         /* 0x00E */
  uchar padF[0x34 - 0xF];
  long Workm_t[3];       /* 0x034 */
  uchar pad40[0x108 - 0x40];
  long pSin_parts_ptr;           /* 0x108 */
} LIGHT_OBJ;

/* Fields of G used by the menu. */
typedef struct LIGHT_GW {
  uchar pad0[0x2120];
  ulong System_flg;      /* 0x2120 */
  uchar pad2124[0x2144 - 0x2124];
  LIGHT_OBJ *pObj_now;   /* 0x2144 */
  uchar pad2148[0x24C8 - 0x2148];
  uchar Light_work[0x2664 - 0x24C8]; /* 0x24C8 */
  LIGHT_OBJ *pObj_list[0x2A]; /* 0x2664 */
  LIGHT_OBJ **pObj_end;  /* 0x270C */
} LIGHT_GW;

typedef struct D_SV3 {
  short v[3];
} D_SV3;

typedef struct D_LIGHT {
  uchar pad[0x40];
} D_LIGHT;

/* Enemy/player work fields used here (0x1CC+ bytes). */
typedef struct D_EM_WORK {
  ulong Be_flg;        /* 0x000 */
  long Work_no;        /* 0x004 */
  uchar pad8;          /* 0x008 */
  uchar Id9;           /* 0x009 */
  short Ofs_a;         /* 0x00A */
  uchar padC;          /* 0x00C */
  uchar Routine_d;     /* 0x00D */
  uchar Sw_e;          /* 0x00E */
  uchar padF[0x34 - 0xF];
  long Pos_x;          /* 0x034 */
  long Pos_y;          /* 0x038 */
  long Pos_z;          /* 0x03C */
  short Old_x;         /* 0x040 */
  short Old_y;         /* 0x042 */
  short Old_z;         /* 0x044 */
  short Unk46;         /* 0x046 */
  uchar pad48[2];      /* 0x048 */
  uchar Id;            /* 0x04A */
  uchar Type;          /* 0x04B */
  uchar pad4C[0x6C - 0x4C];
  short Cdir_x;        /* 0x06C */
  short Cdir_y;        /* 0x06E */
  short Cdir_z;        /* 0x070 */
  uchar pad72[0x80 - 0x72];
  uchar Unk80;         /* 0x080 */
  uchar pad81[0xC6 - 0x81];
  uchar UnkC6;         /* 0x0C6 */
  uchar padC7[0xD2 - 0xC7];
  short UnkD2;         /* 0x0D2 */
  short UnkD4;         /* 0x0D4 */
  short UnkD6;         /* 0x0D6 */
  short UnkD8;         /* 0x0D8 */
  short UnkDA;         /* 0x0DA */
  uchar padDC[0xE2 - 0xDC];
  uchar UnkE2;         /* 0x0E2 */
  uchar UnkE3;         /* 0x0E3 */
  uchar padE4[0x108 - 0xE4];
  void *pParts;        /* 0x108 */
  void *pLink_kan_t_ptr; /* 0x10C */
  uchar pad110[4];     /* 0x110 */
  void *p114;          /* 0x114 */
  void *p118;          /* 0x118 */
  void *p11C;          /* 0x11C */
  uchar pad120[2];     /* 0x120 */
  short Unk122;        /* 0x122 */
  uchar pad124[0x12A - 0x124];
  short Unk12A;        /* 0x12A */
  uchar pad12C;        /* 0x12C */
  uchar Unk12D;        /* 0x12D */
  uchar Unk12E;        /* 0x12E */
  uchar pad12F[0x132 - 0x12F];
  short Unk132;        /* 0x132 */
  uchar pad134[0x144 - 0x134];
  short Unk144;        /* 0x144 */
  uchar pad146;        /* 0x146 */
  uchar Unk147;        /* 0x147 */
  short Unk148[6];     /* 0x148 */
  uchar pad154[0x158 - 0x154];
  long Unk158;         /* 0x158 */
  uchar pad15C[4];     /* 0x15C */
  void *p160;          /* 0x160 */
  uchar pad164[0x1B8 - 0x164];
  short Unk1B8[4];     /* 0x1B8 */
  uchar Unk1C0;        /* 0x1C0 */
  uchar Unk1C1;        /* 0x1C1 */
  short Unk1C2;        /* 0x1C2 */
  uchar pad1C4[4];     /* 0x1C4 */
  short Unk1C8;        /* 0x1C8 */
  short Unk1CA;        /* 0x1CA */
} D_EM_WORK;

/* Extra game work fields used here. */
typedef struct D_GAME_WORK {
  uchar pad0[0x2104];
  ulong Key;              /* 0x2104 */
  ulong Key_trg;          /* 0x2108 */
  ulong Key_old;          /* 0x210C */
  uchar Bg_no;            /* 0x2110 */
  uchar pad2111[0x2120 - 0x2111];
  ulong System_flg;       /* 0x2120 */
  uchar pad2124[0x2138 - 0x2124];
  void *pRoom;            /* 0x2138 */
  uchar pad213C[4];
  ulong pFree_work;       /* 0x2140 */
  D_EM_WORK *pEm;         /* 0x2144 */
  uchar pad2148[0x2470 - 0x2148];
  ulong Stop_flg;         /* 0x2470 */
  uchar pad2474[0x248F - 0x2474];
  uchar Enemy_num;        /* 0x248F */
  uchar pad2490[4];
  D_EM_WORK Player;       /* 0x2494 */
  uchar pad2660[0x2664 - 0x2494 - sizeof(D_EM_WORK)];
  D_EM_WORK *pEnemy[0x2A]; /* 0x2664 */
  D_EM_WORK **ppEnemy_end; /* 0x270C */
  uchar pad2710[0x77FC - 0x2710];
  ulong Status_flg;       /* 0x77FC */
  uchar pad7800[0x7846 - 0x7800];
  short Stage_no;         /* 0x7846 */
  short Room_no;          /* 0x7848 */
  short Cut_no;           /* 0x784A */
  uchar pad784C[0x7860 - 0x784C];
  short Scr_ofs;          /* 0x7860 */
} D_GAME_WORK;

ulong Test_em_mem_top;

/* Task work of the memory card debug screen. */
typedef struct GC_MISC_CARD {
  long Routine;    /* 0x00 */
  long pad4;       /* 0x04 */
  short Pos_x;     /* 0x08 */
  short Pos_y;     /* 0x0A */
  ulong Dialog;    /* 0x0C */
  long Menu_no;    /* 0x10 */
  ulong Sel_flg;   /* 0x14 */
  long Cursor;     /* 0x18 */
  long pad1C;      /* 0x1C */
  long pad20;      /* 0x20 */
  long Chan;       /* 0x24 */
  long Step;       /* 0x28 */
  long Yes_flg;    /* 0x2C */
  long pad30;      /* 0x30 */
  long Cmd_no;     /* 0x34 */
  uchar pad38[0xC];
  long List_y;     /* 0x44 */
  uchar pad48[0xC];
  long Timer;      /* 0x54 */
  uchar pad58[8];
  long Over_size;  /* 0x60 */
  long Free_byte;  /* 0x64 */
  long Free_file;  /* 0x68 */
  long File_num;   /* 0x6C: files in the list */
  long Block_num;  /* 0x70 */
  uchar pad74[0x10];
  char *pName;     /* 0x84 */
  CARDStat *pStat; /* 0x88 */
} GC_MISC_CARD;

/* The CREATE page keeps the picture formats there: banner in bits 0-1, icon in bits 4-5 (Mc_icon_load). */
#define CARD_ICON_FMT(p) ((p)->File_num)

/* Model data header and object (0x18 bytes). */
typedef struct SHI_TMD_OBJ {
  void *pVert;    /* 0x00 */
  void *pNormal;  /* 0x04 */
  ulong nVert;    /* 0x08, also the normal count */
  void *pTri;     /* 0x0C, 0xC-byte primitives */
  void *pQuad;    /* 0x10, 0x10-byte primitives */
  ushort nTri;    /* 0x14 */
  ushort nQuad;   /* 0x16 */
} SHI_TMD_OBJ;

typedef struct SHI_TMD_HEAD {
  ulong Size;     /* 0x00 */
  ulong nObj;     /* 0x04 */
} SHI_TMD_HEAD;

typedef struct SHI_SV {
  short v[4];
} SHI_SV;

typedef struct SHI_V12 {
  ushort v[6];
} SHI_V12;

typedef struct SHI_V16 {
  ushort v[8];
} SHI_V16;

long Camera_ortho_task(GC_MISC_TASK *p, ulong flag) {
  GC_MISC_V3 Up = {{0.0f, 1.0f, 0.0f}};
  GC_MISC_V4 A = {{0.0f, 640.0f, 0.0f, 480.0f}};
  GC_MISC_V4 B = {{0.0f, 640.0f, 0.0f, 480.0f}};

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Camera_init(&p->Cam, 4);
    Camera_param_set(&p->Cam, (float *)&Up, (float *)&A, (float *)&B, 0.0f, 0.0f);
    p->Cam.Near = 0.1f;
    p->Cam.Far = 65536.0f;
    p->Cam.Dist = 8192.0f;
    p->Cam.Ofs_x = Disp_work.Ofs_x - 2;
    p->Cam.Ofs_y = Disp_work.Ofs_y - 2;
    p->Cam.Sc_ofs_x = Disp_work.Ofs_x;
    p->Cam.Sc_ofs_y = Disp_work.Ofs_y;
    D_put_cam2d_set(&p->Cam, p->No);
    p->Routine++;
  case 1:
    Camera_ortho_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

GC_MISC_TASK *Camera_ortho_task_set(void) {
  GC_MISC_TASK *p;

  p = Sys_task_add_top(0xA, Camera_ortho_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->No = 0;
  }
  p = Sys_task_add_top(0x14, Camera_ortho_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->No = 1;
  }
  p = Sys_task_add_top(0x1D, Camera_ortho_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->No = 2;
  }
  D_put_flg_on(DPUT_SPR);
  return p;
}

long Camera_persp_task(GC_MISC_TASK *p, ulong flag) {
  GC_MISC_V3 Up = {{0.0f, -1.0f, 0.0f}};
  GC_MISC_V4 A = {{0.0f, 640.0f, 0.0f, 480.0f}};
  GC_MISC_V4 B = {{0.0f, 640.0f, 0.0f, 480.0f}};
  float f;

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Camera_init(&p->Cam, 2);
    Camera_param_set(&p->Cam, (float *)&Up, (float *)&A, (float *)&B, 60.0f, 1.3333334f);
    p->Cam.Mode = p->Mode;
    p->Cam.Near = 0.1f;
    p->Cam.Far = 65536.0f;
    p->Cam.Dist = -8192.0f;
    p->Cam.Ofs_x = Disp_work.Ofs_x - 2;
    p->Cam.Ofs_y = Disp_work.Ofs_y - 2;
    p->Cam.Sc_ofs_x = Disp_work.Ofs_x;
    p->Cam.Sc_ofs_y = Disp_work.Ofs_y;
    f = p->Cam.Dist;
    p->Cam.Eye.x = 0.0f;
    p->Cam.Eye.y = 0.0f;
    p->Cam.Eye.z = f;
    p->Cam.At.x = 0.0f;
    p->Cam.At.y = 0.0f;
    p->Cam.At.z = 0.0f;
    D_put_cam3d_set(&p->Cam, p->No);
    p->unk10 = 0;
    p->Scroll_flg = 0;
    p->unk18 = 480.0f;
    p->Routine++;
  case 1:
    switch (p->Cam.Mode) {
    case 0:
      Camera_rot_move(&p->Cam);
      Camera_pos_move(&p->Cam);
      break;
    case 1:
      break;
    }
    if (p->Cam.Flg & 0x2000) {
      p->Cam.Flg &= ~0x2000;
      p->Cam.Ofs_y = Disp_work.Ofs_y - 2;
    }
    if (p->Cam.Flg & 0x4000) {
      p->Cam.Flg &= ~0x4000;
      p->Cam.Far = 65536.0f;
    }
    if (p->Cam.Flg & 0x8000) {
      p->Cam.Flg &= ~0x8000;
      p->Cam.Near = 0.1f;
    }
    if (G.Status_flg & STAT_BG_SCROLL) {
      if (p->Scroll_flg) {
        long ofs = (G.Scr_ofs - 0x78) * 2;
        p->Cam.Flg |= 0x2000;
        ofs = Disp_work.Ofs_y + ofs;
        p->Cam.Ofs_y = ofs - 2;
      } else {
        p->Scroll_flg++;
      }
    } else if (p->Scroll_flg) {
      p->Scroll_flg = 0;
    }
    if (!(G.System_flg & SYS_MERCENARIES)) {
      if (Room_id_get(0) == 0x50E) {
        p->Cam.Flg |= 0x4000;
        p->Cam.Far = 16777215.0f;
      }
    }
    Camera_persp_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

long Camera_copy_task(GC_MISC_TASK *p, ulong flag) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(p->Src_no);
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    D_put_cam3d_set(&p->Cam, p->No);
    p->Routine++;
  case 1:
    p->Cam = *pCam;
    Camera_persp_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

long Camera_game_task(GC_MISC_TASK *p, ulong flag) {
  SHI_CAMERA *pCam;
  float f;
  Vec Eye;
  Vec At;

  pCam = D_put_cam3d_get(p->Src_no);
  f = (G.Scr_ofs - 0x78) * 2;
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    D_put_cam3d_set(&p->Cam, p->No);
    p->Routine++;
  case 1:
    p->Cam = *pCam;
    p->Cam.Ofs_x = Disp_work.Ofs_x - 2;
    p->Cam.Ofs_y = Disp_work.Ofs_y - 2;
    p->Cam.Sc_ofs_x = Disp_work.Ofs_x;
    p->Cam.Sc_ofs_y = Disp_work.Ofs_y;
    Eye.x = p->Cam.Eye.x;
    Eye.y = p->Cam.Eye.y;
    Eye.z = p->Cam.Eye.z;
    At.x = p->Cam.At.x;
    At.y = p->Cam.At.y;
    At.z = p->Cam.At.z;
    Eye.y -= 4.5f * f;
    At.y -= 4.5f * f;
    C_MTXLookAt(p->Cam.mV, &Eye, (Vec *)p->Cam.Up, &At);
    Camera_persp_set(&p->Cam);
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

GC_MISC_TASK *Camera_persp_task_set(long arg) {
  GC_MISC_TASK *p;

  p = Sys_task_add_top(0xF, Camera_persp_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->No = 0;
  }
  p = Sys_task_add_top(0x12, Camera_game_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->No = 1;
    p->Src_no = 0;
  }
  p = Sys_task_add_top(0x19, Camera_copy_task, 0x184);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->No = 2;
    p->Src_no = 0;
  }
  D_put_flg_on(DPUT_PRIM);
  return p;
}

static inline void Vec_set(float *d, float x, float y, float z) {
  d[0] = x;
  d[1] = y;
  d[2] = z;
}

void Camera_pos_set(long a, long *pV0, long *pV1) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(a);
  if (pCam != 0) {
    Vec_set((float *)pCam + 0x18, pV0[0], pV0[1], pV0[2]);
    Vec_set((float *)pCam + 0x15, pV1[0], pV1[1], pV1[2]);
  }
}

void Camera_fov_set(long a, ushort b) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(a);
  if (pCam != 0) {
    pCam->Fovy = b & 0x7F;
  }
}

#include "gxt.h"

extern GXT_TEX *pDbg_tex;

/* Debug screen: steps through TIM files picked with the directory browser and shows them. */
long Tim_test_task(TIM_TEST_WORK *p, ulong flag) {
  char (**ppName)[256];
  char *s;
  long j;
  long n;
  long Ok;
  char path[0x50] = "tim/"; /* unused */

  ppName = &p->pName;
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    pDbg_tex = 0;
    *ppName = Sys_heap_alloc(&Sys_heap, 0x80000);
    if (*ppName == 0) {
      break;
    }
    memset(*ppName, 0, 0x80000);
    p->Max = p->No = -1;
    p->All_flg = 0;
    p->Routine++;
  case 1:
    Dbg_printf("TIM %d:(%d/%d)\n", p->No + 1, p->Max + 1, 0x800);
    if (Pad_status[0].Button & PAD_TRIGGER_Z) {
      break;
    }
    if ((Pad_status[0].Trg & PAD_BUTTON_LEFT) && p->Max >= 0) {
      p->No--;
      if (p->All_flg) {
        if (p->No < 0) {
          p->No = 0x7FF;
        }
      } else {
        if (p->No < 0) {
          p->No = p->Max;
        }
      }
      s = (*ppName)[p->No];
      if (s[0]) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
      }
    } else if ((Pad_status[0].Trg & PAD_BUTTON_RIGHT) && p->Max >= 0) {
      p->No++;
      if (p->All_flg) {
        if (p->No >= 0x800) {
          p->No = 0;
        }
      } else {
        if (p->No > p->Max) {
          p->No = 0;
        }
      }
      s = (*ppName)[p->No];
      if (s[0]) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
      }
    }
    if (Pad_status[0].Down & PAD_BUTTON_UP) {
      n = p->Max + 1;
      if (n >= 0x800) {
        n = 0;
      }
      s = (*ppName)[n];
      if (Dir_select(s, "tim", 0x10)) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
        if (n) {
          Ok = 1;
          for (j = 0; j < n; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
        } else {
          Ok = 1;
          for (j = 0; j < n; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
          for (j = n + 1; j < 0x800; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
        }
        if (Ok) {
          p->Max++;
          if (p->Max >= 0x800) {
            p->Max = 0;
          }
          p->No = p->Max;
        } else {
          p->No = j;
        }
      }
    }
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    if (pDbg_tex) {
      Gxt_tex_free(pDbg_tex);
    }
    if (*ppName) {
      Sys_heap_free(&Sys_heap, *ppName);
    }
    Dir_exit();
    Sys_task_del(p);
    break;
  }
  return 0;
}

/* Not referenced. */
char Tim_name_tbl[9][16] = {
  "rc1000.tim", "rc1001.tim", "rc1002.tim", "rc1003.tim", "rc1004.tim",
  "rc1005.tim", "rc1006.tim", "rc1007.tim", "rc1008.tim",
};

long Tim_test_draw_task(long *p, ulong flag) {
  void D_put_tex_disp(GXT_TEX *p, float (*m)[4], long clut, long mode);
  long Gxt_clut_id_get(ushort x, ushort y);
  float m[3][4];

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    if (pDbg_tex != 0) {
      GXInvalidateTexAll();
      if (Pad_status_all.Trg & 0x100000) {
        Sys_work.Dbg_ofs_y -= 1;
      } else if (Pad_status_all.Trg & 0x200000) {
        Sys_work.Dbg_ofs_y += 1;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Sys_work.Dbg_ofs_x -= 1;
      } else if (Pad_status_all.Trg & 0x800000) {
        Sys_work.Dbg_ofs_x += 1;
      }
      Dbg_printf("offs %d,%d\n", Sys_work.Dbg_ofs_x, Sys_work.Dbg_ofs_y);
      PSMTXTrans(m, 0.0f, 0.0f, -57343.0f);
      PSMTXConcat(Camera_mtx_get(0x76), m, m);
      D_put_tex_disp(pDbg_tex, m, Gxt_clut_id_get(pDbg_tex->clut_x, pDbg_tex->clut_y), 0);
    } else {
      Dbg_printf("Tim Error\n");
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

void Tim_test_task_set(void) {
  long *p;

  p = Sys_task_add(5, Tim_test_task, 0x38);
  if (p != 0) {
    p[0] = 0;
  }
  p = Sys_task_add(0x15, Tim_test_draw_task, 0x38);
  if (p != 0) {
    p[0] = 0;
  }
}

long Floor_draw_task(long *p, ulong flag) {
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[6] = 0;
    p[0]++;
  case 1:
    if (p[6] != 0) {
      Camera_mtx_get(0x76);
      D_put_grid();
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

char *Em_name_tbl[68] = {
  "NONE", "ID_ZON_NOR", "ID_ZON_WOMAN", "ID_ZON_DEBU", "ID_ZON_WOMAN2",
  "ID_ZON_POL", "ID_ZON_BK", "ID_ZON_SWT", "ID_ZON_NOR2", "ID_ZON_GUCHO",
  "ID_ZON_MANY3", "ID_ZON_MSA", "ID_ZON_MDOC", "ID_ZON_WOMAN3", "ID_ZON_MANYPOL",
  "ID_ZON_MANY2", "ID_ZON_MANY", "ID_DOG", "ID_KARASU", "ID_HUNTER",
  "ID_NEW_ENEMY", "ID_HUNTER_S", "ID_KUMO", "ID_KOKUMO", "ID_DD_EGG",
  "ID_DD2", "ID_YOUHEI", "ID_ZON_HAND", "ID_ZON_MURPHY", "ID_ZON_MARVIN",
  "ID_MIMIZU", "ID_MIMIZU_S", "ID_MIMIZU0", "ID_TUISEKI", "ID_TUISEKI12",
  "ID_TUISEKI2", "ID_TUISEKI_SYO", "ID_TUISEKI3", "ID_TUISEKI3_SYO", "ID_TUISEKI2_TEN",
  "ID_TUISEKI12_SYO", "ID_HELI_NOR", "ID_HELI", "ID_CODE", "ID_CARLOS",
  "ID_MICHEAL", "ID_NICHOLAI", "ID_BRAD", "ID_OYAZI", "ID_MURPHY",
  "ID_KANSHISYA", "ID_MARVIN", "ID_BRAD_D", "ID_OYAZI_D", "ID_CM_TALENT",
  "ID_JILL", "ID_CARLOS2", "ID_CARLOS3", "ID_NICHOLAI2", "ID_JILL2",
  "ID_NICHOLAI_D", "ID_SECRETARY", "ID_JILL_HUJ", "ID_JILL_STA", "ID_JILL_WSU",
  "ID_JILL_MPO", "ID_JILL_REJ", "ID_BRIAN",
};

char *Em_name_get(ulong i) {
  if (i > 0x44) {
    i = 0;
  }
  return Em_name_tbl[i];
}

void *Dbg_menu_get(void) {
  return pDbg_menu;
}

long Tpage_draw_task(long *p, ulong flag) {
  void D_put_tex_disp(GXT_TEX *p, float (*m)[4], long clut, long mode);
  long Gxt_clut_id_get(ushort x, ushort y);
  float m[3][4];
  SHI_CAMERA *pCam;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
  case 1:
    pCam = D_put_cam2d_get(0);
    GXInvalidateTexAll();
    PSMTXTrans(m, 0.0f, 0.0f, -1.0f);
    Camera_ortho_set(pCam);
    PSMTXConcat(pCam->mV, m, m);
    D_put_tex_disp(Gxt_page_tbl[p[6] & 0x3F], m,
                   Gxt_clut_id_get(Gxt_page_tbl[p[6] & 0x3F]->clut_x, Gxt_page_tbl[p[6] & 0x3F]->clut_y), 1);
    p[0] = 0xF0;
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

#undef GW
#define GW (*(GC_MISC_GW *)&G)

/* Debug values in SYSTEM_WORK.Dbg_val. */
#undef Dbg_val_a8
#define Dbg_val_a8 (*(long *)&Sys_work.Dbg_val[0])
#undef Dbg_val_160
#define Dbg_val_160 (*(float *)&Sys_work.Dbg_val[0xB8])

void GXSetScissorBoxOffset(long x, long y);
long Tpage_draw_task(long *p, ulong flag);
void Light_mtx_save(ulong);
long Card_debug_save(void);
long Card_file_count(CARDStat *pStat);

char Dbg_res_name_0[] = "NTSC_480_INT";
char Dbg_res_name_1[] = "NTSC_480_INT_DF";
char Dbg_res_name_2[] = "NTSC_480_INT_AA";
char Dbg_res_name_3[] = "NTSC_240_DS";
char Dbg_res_name_4[] = "NTSC_240_DS_AA";
char Dbg_res_name_5[] = "NTSC_240_INT";
char Dbg_res_name_6[] = "NTSC_240_INT_AA";
char Dbg_res_name_7[] = "NTSC_480_PROG";
char Dbg_res_name_8[] = "NTSC_480_PROG_AA";
char *Dbg_res_name_tbl[9] = {
  Dbg_res_name_0, Dbg_res_name_1, Dbg_res_name_2, Dbg_res_name_3, Dbg_res_name_4,
  Dbg_res_name_5, Dbg_res_name_6, Dbg_res_name_7, Dbg_res_name_8,
};

void Dbg_sys_menu_print(GC_MISC_MENU *m) {
  long i;
  long n;
  char Buf[256];

  Dbg_print_pos_save(16, 16, 0);
  for (i = 0; i < 9; i++) {
    if (m->Cursor == i) {
      Dbg_printf(" > ");
    } else {
      Dbg_printf("   ");
    }
    switch (i) {
    case 0:
      Dbg_printf("VSYNC : %d\n", m->pItem[i].Val + 1);
      break;
    case 1:
      switch (m->pItem[i].Val) {
      case 1:
        sprintf(Buf, "NEAR");
        break;
      case 2:
        sprintf(Buf, "ALPHA");
        break;
      case 0:
        sprintf(Buf, "LINEAR");
        break;
      }
      Dbg_printf("TEX : %s\n", Buf);
      break;
    case 2:
      Dbg_printf("TPAGE : %d(%d)\n", m->pItem[i].Val & 0x1F, m->pItem[i].Val);
      break;
    case 3:
      if (m->pItem[i].Val) {
        sprintf(Buf, "ON");
      } else {
        sprintf(Buf, "OFF");
      }
      Dbg_printf("FLOOR : %s\n", Buf);
      break;
    case 4:
      strcpy(Buf, "");
      n = 0;
      if (Sys_conf.Flg & 0x1) {
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[0]);
      }
      if (Sys_conf.Flg & 0x2) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[1]);
      }
      if (Sys_conf.Flg & 0x4) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[2]);
      }
      if (Sys_conf.Flg & 0x8) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[3]);
      }
      if (Sys_conf.Flg & 0x10) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[4]);
      }
      if (Sys_conf.Flg & 0x20) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[5]);
      }
      if (Sys_conf.Flg & 0x40) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[6]);
      }
      if (Sys_conf.Flg & 0x80) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[7]);
      }
      if (Sys_conf.Flg & 0x100) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[8]);
      }
      if (Sys_conf.Flg & 0x200) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[9]);
      }
      if (Sys_conf.Flg & 0x400) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[10]);
      }
      if (Sys_conf.Flg & 0x800) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[11]);
      }
      if (Sys_conf.Flg & 0x1000) {
        if (n) {
          strcat(Buf, "|");
        }
        n = 1;
        strcat(Buf, Dbg_disp_name_tbl[12]);
      }
      Dbg_printf("DSP_MODE : %s\n", Dbg_disp_name_tbl[m->pItem[i].Val]);
      Dbg_printf("   (%s)\n", Buf);
      break;
    case 5:
      Dbg_printf("CAMERA : %d\n", m->pItem[i].Val);
      break;
    case 6:
      Dbg_printf("RES : %s\n", Dbg_res_name_tbl[m->pItem[i].Val]);
      break;
    case 7:
      Dbg_printf("SAVE");
      if (m->Cursor == i && (m->Flg & 1)) {
        Dbg_printf(" : %2d / YES  ", Sys_work.Test_work[2]);
        if (m->pItem[i].Timer != 0) {
          Dbg_printf("ERROR");
        }
      }
      Dbg_printf("\n");
      break;
    case 8:
      Dbg_printf("QUIT\n");
      break;
    }
  }
  Dbg_print_pos_save(0, 0, 1);
  if (Pad_status_all.Button & PAD_TRIGGER_Z) {
    Dbg_printf("Stage_no %d:Room_no %x:Cut_no %x:Room %x\n", GW.Stage_no + 1, GW.Room_no, GW.Cut_no,
               Room_id_get(1));
  }
}

GXRenderModeObj *Dbg_rmode_tbl[2] = {&GXNtsc480Int, &GXNtsc480IntDf};

/* System debug menu (blocking): runs its own frame loop until QUIT. */
void Dbg_sys_menu(GC_MISC_MENU *m) {
  long *pFloor;
  SHI_CAMERA *pCam;
  GC_MISC_OBJ *p;
  GC_MISC_OBJ **pp;
  long i;
  long Arg;
  void *pBuf;
  GC_MISC_TASK *pT;

  pFloor = m->pItem[0].pTask;
  pCam = D_put_cam3d_get(0);
  Pad_queue_flush(0);
  m->Cursor = 0;
  m->Open_flg = 1;
  m->Run_flg = 1;
  m->Pause = 0;
  m->Reset_flg = 0;
  m->Flg = 0;
  m->Print_func = Dbg_sys_menu_print;
  m->pItem[0].Val = Sys_work.Frame_wait - 1;
  m->pItem[3].Val = pFloor[6];
  m->pItem[4].Val = 0;
  m->pItem[5].Val = pCam->Mode;
  switch (HSD_VIData.rmode.viTVmode) {
  case 0:
    if (HSD_VIData.rmode.vfilter[0] != 0) {
      m->pItem[6].Val = 1;
    } else {
      m->pItem[6].Val = 0;
    }
    break;
  case 1:
  case 2:
    break;
  }
  Pad_mode_select(1);
  while (m->Cursor >= 0) {
    Sys_render(0);
    Dbg_frame_wait(0);
    Pad_status_read();
    if (Pad_status_all.Down & PAD_BUTTON_Y) {
      Sys_heap_report(&Sys_heap);
    }
    if (GW.System_flg & SYS_GAME) {
      Tera_prepass_set(-1);
      Sys_work.Chara = 0x10000;
      for (pp = GW.pObj_tbl, i = 0; pp != GW.ppObj_end; pp++) {
        p = *pp;
        if (p->Be_flg & BE_ACTIVE) {
          Set_light((long *)p->Work);
          SetColorMatrix(&COLORMATRIX);
          p->Light_no = i;
          Light_mtx_save(i);
          GW.pObj_now = p;
          i++;
          Joint_trans_after((struct ENEMY_WORK *)p, (struct PARTS_W *)p->pSin_parts_ptr, p->Be_flg, (long *)p->Work);
          p->Be_flg &= ~BE_FRAME_MASK;
        }
        Sys_work.Chara++;
      }
      Sys_work.Draw_flg |= 0x200;
      Om_trans();
    } else if (GW.System_flg & SYS_MERCENARIES) {
      Sys_work.Draw_flg |= 0x200;
    }
    if (Pad_status_all.Button & PAD_BUTTON_A) {
      if (Pad_status_all.Trg & 0x100000) {
        Dbg_val_a8 -= 10;
      } else if (Pad_status_all.Trg & 0x200000) {
        Dbg_val_a8 += 10;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Dbg_val_160 -= 0.1f;
      } else if (Pad_status_all.Trg & 0x800000) {
        Dbg_val_160 += 0.1f;
      }
    } else {
      if (Pad_status_all.Trg & 0x100000) {
        Sys_work.Dbg_ofs_y -= 10;
      } else if (Pad_status_all.Trg & 0x200000) {
        Sys_work.Dbg_ofs_y += 10;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Sys_work.Dbg_ofs_x -= 10;
      } else if (Pad_status_all.Trg & 0x800000) {
        Sys_work.Dbg_ofs_x += 10;
      }
    }
    Dbg_printf("offs %d,%d,%d:%f\n", Sys_work.Dbg_ofs_x, Sys_work.Dbg_ofs_y, Dbg_val_a8, Dbg_val_160);
    if (Shi_menu_trg_flg_off(&m->Flg, 0x1200, 0)) {
      m->Cursor = -1;
      m->Open_flg = 0;
    }
    if ((m->Cursor == 0 || m->Cursor == 4) && (Pad_status_all.Trg & 0x200000)) {
      m->Cursor = -1;
    }
    if (Shi_menu_ud_sel(&m->Cursor, 1, 9)) {
      m->Flg &= ~1;
    }
    switch (m->Cursor) {
    case 0:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 4);
      break;
    case 1:
      if (Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 3)) {
        switch (m->pItem[m->Cursor].Val) {
        case 1:
          Sys_conf.Flg |= 0x2000;
          Sys_conf.Flg &= ~0x4000;
          break;
        case 2:
          Sys_conf.Flg |= 0x4000;
          Sys_conf.Flg &= ~0x2000;
          break;
        case 0:
          Sys_conf.Flg &= ~0x6000;
          break;
        }
      }
      break;
    case 2:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 0x40);
      if (Pad_status_all.Button & PAD_BUTTON_A) {
        Arg = m->pItem[m->Cursor].Val;
        pT = Sys_task_add(0x14, Tpage_draw_task, 0x38);
        if (pT != 0) {
          pT->Routine = 0;
          ((long *)pT)[6] = Arg;
        }
      }
      break;
    case 3:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2);
      pFloor[6] = m->pItem[m->Cursor].Val;
      break;
    case 4:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 0xD);
      if (Shi_menu_trg_flg_on(&m->Flg, 0x100, 0)) {
        Sys_conf.Flg ^= 1 << m->pItem[m->Cursor].Val;
      }
      break;
    case 5:
      if (Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2)) {
        pCam->Mode = m->pItem[m->Cursor].Val;
      }
      Dbg_print_pos_save(32, 240, 0);
      Vec_print(&pCam->At);
      Dbg_print_pos_save(0, 0, 1);
      if (Pad_status_all.Button & PAD_TRIGGER_Z) {
        GXSetScissorBoxOffset(Sys_work.Dbg_ofs_x / 10 * 2, Sys_work.Dbg_ofs_y / 10 * 2);
        break;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Disp_work.Ofs_x--;
      } else if (Pad_status_all.Trg & 0x800000) {
        Disp_work.Ofs_x++;
      }
      if (Pad_status_all.Trg & 0x100000) {
        Disp_work.Ofs_y--;
      } else if (Pad_status_all.Trg & 0x200000) {
        Disp_work.Ofs_y++;
      }
      D_put_cam_ofs_all(Disp_work.Ofs_x - 2, Disp_work.Ofs_y - 2, Disp_work.Ofs_x, Disp_work.Ofs_y);
      break;
    case 6:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2);
      if (Pad_status_all.Button & PAD_TRIGGER_Z) {
        if (GW.Bright == 0) {
          GW.Bright = 0x80;
        }
        if (Pad_status_all.Trg & 0x400000) {
          if (GW.Bright > 2) {
            GW.Bright--;
          }
        } else if (Pad_status_all.Trg & 0x800000) {
          if (GW.Bright < 0xFE) {
            GW.Bright++;
          }
        }
        Dbg_printf("Bright %d\n", GW.Bright - 0x80);
      }
      if (Shi_menu_trg_flg_on(&m->Flg, 0x100, 0)) {
        HSD_VISetConfigure(Dbg_rmode_tbl[m->pItem[m->Cursor].Val]);
      }
      break;
    case 7:
      if (m->Flg & 1) {
        if (m->pItem[m->Cursor].Timer != 0) {
          if (--m->pItem[m->Cursor].Timer == 0) {
            m->Flg &= ~1;
          }
        } else {
          Shi_menu_lr_sel(&Sys_work.Test_work[2], 1, 0x10);
          if (Shi_menu_trg_flg_on(&m->Flg, 0x100, 0)) {
            if (Card_debug_save()) {
              m->pItem[m->Cursor].Timer = 30;
            } else {
              m->Flg &= ~1;
            }
          }
          Shi_menu_trg_flg_off(&m->Flg, 0x200, 1);
        }
      } else if (Shi_menu_trg_flg_on(&m->Flg, 0x100, 1)) {
        pBuf = Sys_heap_alloc(&Sys_heap, 0x3594);
        if (pBuf != 0) {
          Card_file_count(pBuf);
          Sys_heap_free(&Sys_heap, pBuf);
        }
        Sys_work.Test_work[2] = 0;
      }
      break;
    case 8:
      if (Shi_menu_trg_flg_on(&m->Flg, 0x100, 0)) {
        m->Cursor = -1;
        m->Open_flg = 0;
      }
      break;
    }
    m->Print_func(m);
  }
  m->Run_flg = 0;
  Pad_mode_select(2);
  Pad_queue_flush(0);
  Sys_work.Frame_wait = m->pItem[0].Val + 1;
}

long Dbg_menu_init_task(long *p, ulong flag) {
  GXRenderModeObj *pMode;

  pMode = Video_rmode_get(0);
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    pDbg_menu = Sys_heap_alloc(&Sys_heap, 0x20);
    if (pDbg_menu == 0) {
      break;
    }
    Sys_conf.Flg |= 0x2000;
    *pMode = GXNtsc480IntDf;
    p[6] = 0x1800000;
    p[7] = 0;
    p[8] = 0;
    p[0]++;
  case 1:
    if (Shi_tbl_init((struct SHI_TBL *)pDbg_menu, 9) == 0) {
      pDbg_menu->pItem[0].pTask = Sys_work.pFloor_task;
      pDbg_menu->pItem[1].pTask = Sys_work.pPl_draw_task;
      pDbg_menu->pItem[2].pTask = Sys_work.pEm_draw_task;
      pDbg_menu->pItem[3].pTask = Sys_work.pPl_task;
      pDbg_menu->pItem[4].pTask = Sys_work.pEm_task;
      p[0]++;
    }
    break;
  case 2:
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    if (pDbg_menu != 0) {
      if (pDbg_tex != 0) {
        Gxt_tex_free(pDbg_tex);
      }
      Shi_tbl_free((struct SHI_TBL *)pDbg_menu);
      Sys_heap_free(&Sys_heap, pDbg_menu);
      pDbg_menu = 0;
    }
    Sys_task_del(p);
    break;
  }
  return 0;
}

char *Dbg_res_name_tbl2[9] = {
  Dbg_res_name_0, Dbg_res_name_1, Dbg_res_name_2, Dbg_res_name_3, Dbg_res_name_4,
  Dbg_res_name_5, Dbg_res_name_6, Dbg_res_name_7, Dbg_res_name_8,
};

static inline char *Em_name(ulong Id) {
  if (Id > 0x44) {
    Id = 0;
  }
  return Em_name_tbl[Id];
}

void Dbg_menu_print(GC_MISC_MENU *m) {
  long i;
  char Buf[48];

  Dbg_print_pos_save(16, 16, 0);
  for (i = 0; i < 7; i++) {
    if (m->Cursor == i) {
      Dbg_printf(" > ");
    } else {
      Dbg_printf("   ");
    }
    switch (i) {
    case 0:
      Dbg_printf("VSYNC : %d\n", m->pItem[i].Val + 1);
      break;
    case 1:
      switch (m->pItem[i].Val) {
      case 1:
        sprintf(Buf, "NEAR");
        break;
      case 2:
        sprintf(Buf, "ALPHA");
        break;
      case 0:
        sprintf(Buf, "LINEAR");
        break;
      }
      Dbg_printf("TEX : %s\n", Buf);
      break;
    case 2:
      if (m->pItem[i].Val) {
        sprintf(Buf, "ON");
      } else {
        sprintf(Buf, "OFF");
      }
      Dbg_printf("FLOOR : %s\n", Buf);
      break;
    case 3:
      Dbg_printf("PLAYER ID : %x\n", m->pItem[i].Val);
      break;
    case 4:
      Dbg_printf("ENEMY : %s\n", Em_name(m->pItem[i].Val));
      break;
    case 5:
      Dbg_printf("TPAGE : %d(%d)\n", m->pItem[i].Val & 0x1F, m->pItem[i].Val);
      break;
    case 6:
      Dbg_printf("RES : %s\n", Dbg_res_name_tbl2[m->pItem[i].Val]);
      break;
    }
  }
  Dbg_print_pos_save(0, 0, 1);
}

GXRenderModeObj *Dbg_rmode_tbl2[2] = {&GXNtsc480Int, &GXNtsc480IntDf};

/* Debug menu: applies and edits the settings in its items. */
void Dbg_menu_move(GC_MISC_MENU *m) {
  long *pTask;
  long *pX;
  GC_MISC_TASK *p;
  long Arg;

  pTask = m->pItem[0].pTask;
  pX = Dbg_work_get(0x69, 0);
  m->Flg = 0;
  m->Print_func = Dbg_menu_print;
  if (pDbg_menu->Reset_flg != 0) {
    pTask[6] = m->pItem[2].Val;
    if (m->pItem[3].pTask != 0) {
      p = m->pItem[3].pTask;
      p->Routine = 0xF0;
      Sys_task_call(p);
      m->pItem[3].pTask = 0;
    }
    if (pX[0] != 0x10) {
      m->pItem[3].pTask = Shiba_pl_task_set(pX[0], m->pItem[1].pTask, 1);
    } else {
      m->pItem[3].pTask = 0;
    }
    p = m->pItem[4].pTask;
    if (p != 0) {
      if (!pX[1]) {
        p = m->pItem[2].pTask;
        ((long *)p)[8] = 0;
      } else {
        if (p->No == pX[1]) {
          p = m->pItem[2].pTask;
          ((long *)p)[8] = 1;
        } else {
          p->Routine = 0xF0;
          Sys_task_call(p);
          m->pItem[4].pTask = 0;
          m->pItem[4].pTask = Shiba_em_task_set(pX[1], m->pItem[2].pTask, 1);
        }
      }
    }
    HSD_VISetConfigure(Dbg_rmode_tbl2[m->pItem[6].Val]);
    pDbg_menu->Reset_flg = 0;
  } else {
    m->pItem[0].Val = Sys_work.Frame_wait - 1;
    m->pItem[2].Val = pTask[6];
    m->pItem[3].Val = pX[0];
    m->pItem[4].Val = pX[1];
  }
  switch (HSD_VIData.rmode.viTVmode) {
  case 0:
    if (HSD_VIData.rmode.vfilter[0] != 0) {
      m->pItem[6].Val = 1;
    } else {
      m->pItem[6].Val = 0;
    }
    break;
  case 1:
  case 2:
    break;
  }
  Shi_menu_ud_sel_dpad(&m->Cursor, 1, 7);
  switch (m->Cursor) {
  case 0:
    Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 4);
    break;
  case 1:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 2)) {
      switch (m->pItem[m->Cursor].Val) {
      case 1:
        Sys_conf.Flg |= 0x2000;
        Sys_conf.Flg &= ~0x4000;
        break;
      case 2:
        Sys_conf.Flg |= 0x4000;
        Sys_conf.Flg &= ~0x2000;
        break;
      case 0:
        Sys_conf.Flg &= ~0x6000;
        break;
      }
    }
    break;
  case 2:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 2)) {
      pTask[6] = m->pItem[m->Cursor].Val;
    }
    break;
  case 3:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 0x11)) {
      pX[0] = m->pItem[m->Cursor].Val;
      if (m->pItem[3].pTask != 0) {
        p = m->pItem[3].pTask;
        p->Routine = 0xF0;
        Sys_task_call(p);
        m->pItem[3].pTask = 0;
      }
      if (pX[0] != 0x10) {
        m->pItem[3].pTask = Shiba_pl_task_set(pX[0], m->pItem[1].pTask, 1);
      }
    }
    break;
  case 4:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 0x44)) {
      pX[1] = m->pItem[m->Cursor].Val;
      p = m->pItem[4].pTask;
      if (p != 0) {
        if (!pX[1]) {
          p = m->pItem[2].pTask;
          ((long *)p)[8] = 0;
          p = ((GC_MISC_TASK **)m->pItem[4].pTask)[9];
          if (p != 0) {
            ((long *)p)[0x55] = -1;
          }
        } else {
          if (p->No == pX[1]) {
            p = m->pItem[2].pTask;
            ((long *)p)[8] = 1;
          } else {
            p->Routine = 0xF0;
            Sys_task_call(p);
            m->pItem[4].pTask = Shiba_em_task_set(pX[1], m->pItem[2].pTask, 1);
          }
        }
      }
    }
    break;
  case 5:
    Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 0x40);
    if (Pad_status_all.Button & PAD_BUTTON_A) {
      Arg = m->pItem[m->Cursor].Val;
      p = Sys_task_add(0x14, Tpage_draw_task, 0x38);
      if (p != 0) {
        p->Routine = 0;
        ((long *)p)[6] = Arg;
      }
    }
    break;
  case 6:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 2)) {
      HSD_VISetConfigure(Dbg_rmode_tbl2[m->pItem[m->Cursor].Val]);
    }
    break;
  }
  m->Print_func(m);
  Sys_work.Frame_wait = m->pItem[0].Val + 1;
}

long Dbg_menu_task(long *p, ulong flag) {
  long *pX;

  pX = Dbg_work_get(0x69, 0);
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    pDbg_menu = Sys_heap_alloc(&Sys_heap, 0x20);
    if (pDbg_menu == 0) {
      break;
    }
    p[0]++;
  case 1:
    if (Shi_tbl_init((struct SHI_TBL *)pDbg_menu, 7) == 0) {
      pDbg_menu->Cursor = 0;
      pDbg_menu->Run_flg = 0;
      pDbg_menu->Pause = 0;
      pDbg_menu->Reset_flg = 0;
      pDbg_menu->pItem[0].pTask = Sys_work.pFloor_task;
      pDbg_menu->pItem[1].pTask = Sys_work.pPl_draw_task;
      pDbg_menu->pItem[2].pTask = Sys_work.pEm_draw_task;
      pDbg_menu->pItem[3].pTask = Sys_work.pPl_task;
      pDbg_menu->pItem[4].pTask = Sys_work.pEm_task;
      p[0]++;
    }
    break;
  case 2:
    GW.pObj_work_end = GW.Ob_model;
    Dbg_menu_move(pDbg_menu);
    if (Pad_status_all.Down & PAD_BUTTON_START) {
      pDbg_menu->Cursor = 0;
      pDbg_menu->Reset_flg = 1;
      pDbg_menu->pItem[0].Val = 1;
      pDbg_menu->pItem[1].Val = 0;
      pDbg_menu->pItem[2].Val = 1;
      pDbg_menu->pItem[3].Val = pX[0] = 0;
      pDbg_menu->pItem[4].Val = pX[1] = 1;
      pDbg_menu->pItem[6].Val = 1;
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    if (pDbg_menu != 0) {
      Shi_tbl_free((struct SHI_TBL *)pDbg_menu);
      Sys_heap_free(&Sys_heap, pDbg_menu);
      pDbg_menu = 0;
    }
    Sys_task_del(p);
    break;
  }
  return 0;
}

/* Light / video filter debug menu (Light_dbg_print, Light_dbg_menu). */

uchar *Light_tbl_get(long i);

#undef GW
#define GW (*(LIGHT_GW *)&G)

/* 10 sets of r/g/b 32-entry tables */
uchar Light_32_dat[10][3][32] = {
  {
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x01, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x01, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x01, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x02, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x02, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x01, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x04, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x01, 0x03, 0x04, 0x05, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x04, 0x05, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x04, 0x05, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x01, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
    {
      0x00, 0x01, 0x03, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    },
  },
  {
    {
      0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
      0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
      0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x1F,
    },
    {
      0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
      0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x1F,
    },
  },
};
uchar *Light_32_tbl[3][10] = {
  {Light_32_dat[0][0], Light_32_dat[1][0], Light_32_dat[2][0], Light_32_dat[3][0], Light_32_dat[4][0],
   Light_32_dat[5][0], Light_32_dat[6][0], Light_32_dat[7][0], Light_32_dat[8][0], Light_32_dat[9][0]},
  {Light_32_dat[0][1], Light_32_dat[1][1], Light_32_dat[2][1], Light_32_dat[3][1], Light_32_dat[4][1],
   Light_32_dat[5][1], Light_32_dat[6][1], Light_32_dat[7][1], Light_32_dat[8][1], Light_32_dat[9][1]},
  {Light_32_dat[0][2], Light_32_dat[1][2], Light_32_dat[2][2], Light_32_dat[3][2], Light_32_dat[4][2],
   Light_32_dat[5][2], Light_32_dat[6][2], Light_32_dat[7][2], Light_32_dat[8][2], Light_32_dat[9][2]},
};

/* 3 sets of r/g/b 256-entry tables */
uchar Light_256_dat[3][3][256] = {
  {
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
    },
    {
      0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
    },
  },
  {
    {
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
    {
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
    {
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
  },
  {
    {
      0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
      0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
      0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
      0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
      0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
      0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
      0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
      0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
      0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
      0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
      0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
      0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
      0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
    {
      0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
      0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
      0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
      0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
      0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56,
      0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66,
      0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76,
      0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86,
      0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,
      0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6,
      0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6,
      0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6,
      0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6,
      0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6,
      0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6,
      0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
    {
      0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14,
      0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24,
      0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34,
      0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44,
      0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54,
      0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64,
      0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74,
      0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83, 0x84,
      0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94,
      0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4,
      0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3, 0xB4,
      0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xC3, 0xC4,
      0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4,
      0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4,
      0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4,
      0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    },
  },
};

uchar *Light_256_tbl[3][5] = {
  {Light_256_dat[0][0], Light_256_dat[1][0], Light_256_dat[2][0], 0, 0},
  {Light_256_dat[0][1], Light_256_dat[1][1], Light_256_dat[2][1], 0, 0},
  {Light_256_dat[0][2], Light_256_dat[1][2], Light_256_dat[2][2], 0, 0},
};

float Light_amb_tbl[5][3] = {
  {0.9f, 0.89f, 0.65f},
  {1.205f, 1.155f, 0.847f},
  {1.155f, 1.155f, 0.847f},
  {1.05f, 0.988f, 0.75f},
  {0.88f, 0.88f, 0.6f},
};

void Light_dbg_print(LIGHT_MENU *m) {
  float *pF;
  long j;
  GXRenderModeObj *pMode;
  uchar *pTbl;
  long i;
  char Tmp[4];
  char Buf[260];
  uchar *pLight;
  long k;

  Dbg_print_pos_save(16, 16, 0);
  for (i = 0; i < 11; i++) {
    if (m->Cursor == i) {
      Dbg_printf(" > ");
    } else {
      Dbg_printf("   ");
    }
    switch (i) {
    case 1:
      if (m->pItem[i].Val) {
        Dbg_printf("MUTEKI : ON\n");
      } else {
        Dbg_printf("MUTEKI : OFF\n");
      }
      break;
    case 2:
      if (m->pItem[i].Val) {
        Dbg_printf("MUGEN : ON\n");
      } else {
        Dbg_printf("MUGEN : OFF\n");
      }
      break;
    case 3:
      Dbg_printf("SELECT RGB : %d\n", m->pItem[i].Val);
      break;
    case 4:
      if (Sys_conf.Flg & 0x400) {
        Dbg_printf("PS LIGHT : ON\n");
      } else {
        Dbg_printf("PS LIGHT : OFF\n");
      }
      break;
    case 5:
      if ((m->Sel_flg & 1) && m->Cursor == i) {
        pMode = Video_rmode_get(0);
        Dbg_printf("VFILTER  %d\n", 0x40 - m->pItem[i].Sel);
        Dbg_printf("    ");
        for (j = 0; j < 7; j++) {
          if (j == m->pItem[i].Val) {
            Dbg_printf_color(0xFFFF00FF, "%02d", pMode->vfilter[j]);
          } else {
            Dbg_printf("%02d", pMode->vfilter[j]);
          }
          if (j != 6) {
            Dbg_printf(":");
          }
        }
        Dbg_printf("\n");
      } else {
        Dbg_printf("VFILTER\n");
      }
      break;
    case 6:
      switch (m->pItem[i].Val) {
      default:
        Dbg_printf("SEL LIGHT RGB : R\n");
        break;
      case 1:
        Dbg_printf("SEL LIGHT RGB : G\n");
        break;
      case 2:
        Dbg_printf("SEL LIGHT RGB : B\n");
        break;
      }
      if ((m->Sel_flg & 1) && m->Cursor == i) {
        pTbl = Light_tbl_get(m->pItem[i].Val);
        if (m->Cursor == i) {
          pLight = (uchar *)Light_data_get((long *)GW.Light_work);
          Dbg_printf("    ");
          Dbg_printf("0:%02x:%02x:%02x ", pLight[4], pLight[5], pLight[6]);
          Dbg_printf("1:%02x:%02x:%02x ", pLight[7], pLight[8], pLight[9]);
          Dbg_printf("2:%02x:%02x:%02x ", pLight[10], pLight[11], pLight[12]);
          Dbg_printf("A:%02x:%02x:%02x ", pLight[13], pLight[14], pLight[15]);
        }
        Dbg_print_scale_set(8.0f, 12.0f);
        Buf[0] = 0;
        for (k = 0; k < 0x100; k++) {
          if (k % 16 == 0) {
            Dbg_printf("%s", Buf);
            Buf[0] = 0;
            Dbg_printf_scale(12.0f, 12.0f, "\n     ");
          }
          if (k == m->pItem[i].Sel) {
            Dbg_printf("%s", Buf);
            Buf[0] = 0;
            Dbg_printf_color(0xFFFF00FF, "%02x:", pTbl[k]);
          } else {
            sprintf(Tmp, "%02x:", pTbl[k]);
            strcat(Buf, Tmp);
          }
        }
        Dbg_printf("%s\n", Buf);
        Dbg_print_scale_set(12.0f, 12.0f);
        if (Pad_status_all.Button & PAD_BUTTON_A) {
          pF = Gxm_amb_scale_get(0);
          Dbg_printf("    AMB ");
          for (j = 0; j < 3; j++) {
            if (j == m->pItem[i].Val) {
              Dbg_printf_color(0xFFFF00FF, "%4.3f:", pF[j]);
            } else {
              Dbg_printf("%4.3f:", pF[j]);
            }
          }
        }
      }
      break;
    case 7:
      switch (m->pItem[i].Val) {
      default:
        Dbg_printf("TEV FILTER RGB : R\n");
        break;
      case 1:
        Dbg_printf("TEV FILTER RGB : G\n");
        break;
      case 2:
        Dbg_printf("TEV FILTER RGB : B\n");
        break;
      }
      if ((m->Sel_flg & 1) && m->Cursor == i) {
        pLight = (uchar *)D_put_tev_col_get();
        Dbg_printf("    ");
        for (k = 0; k < 3; k++) {
          if (k == m->pItem[i].Val) {
            switch (k) {
            default:
              Dbg_printf_color(0xFFFF00FF, "R %x", pLight[0]);
              break;
            case 1:
              Dbg_printf_color(0xFFFF00FF, "G %x", pLight[1]);
              break;
            case 2:
              Dbg_printf_color(0xFFFF00FF, "b %x", pLight[2]);
              break;
            }
          } else {
            switch (k) {
            default:
              Dbg_printf("R %x", pLight[0]);
              break;
            case 1:
              Dbg_printf("G %x", pLight[1]);
              break;
            case 2:
              Dbg_printf("b %x", pLight[2]);
              break;
            }
          }
          Dbg_printf(":");
        }
        Dbg_printf("\n");
      }
      break;
    case 8:
      Dbg_printf("SELECT LIGHT RGB : %d\n", m->pItem[i].Val);
      break;
    case 9:
      Dbg_printf("SELECT AMB : %d\n", m->pItem[i].Val);
      break;
    case 10:
      if (m->pItem[i].Val) {
        Dbg_printf("ROOM DSP : ON\n");
      } else {
        Dbg_printf("ROOM DSP : OFF\n");
      }
      break;
    }
  }
  Dbg_print_pos_save(0, 0, 1);
  if (Pad_status_all.Button & PAD_TRIGGER_Z) {
    Dbg_printf("Stage_no %d:Room_no %x:Cut_no %x:Room %x\n", G.Stage_no + 1, G.Room_no, G.Cut_no, Room_id_get(1));
  }
}

static inline long Light_obj_draw(LIGHT_OBJ **pp, long k) {
  LIGHT_OBJ *pObj = *pp;

  if (pObj->Be_flg & BE_ACTIVE) {
    Set_light(pObj->Workm_t);
    SetColorMatrix(&COLORMATRIX);
    pObj->Work_no = k;
    Light_mtx_save(k);
    GW.pObj_now = pObj;
    k++;
    Joint_trans_after((struct ENEMY_WORK *)pObj, (struct PARTS_W *)pObj->pSin_parts_ptr, pObj->Be_flg, pObj->Workm_t);
    pObj->Be_flg &= ~BE_FRAME_MASK;
  }
  return k;
}

void Light_dbg_menu(LIGHT_MENU *m) {
  LIGHT_OBJ **pp;
  long n;
  GXRenderModeObj *pMode;
  float *pF;
  long k;
  uchar *pSrc;
  long i;
  uchar *p;

  Pad_queue_flush(0);
  m->Cursor = 0;
  m->Open_flg = 1;
  m->Run_flg = 1;
  m->unk10 = 10;
  m->Sel_flg = 0;
  m->Print_func = Light_dbg_print;
  m->pItem[0].Val = G.Stage_no;
  Pad_mode_select(1);
  while (m->Cursor >= 0) {
    Sys_render(0);
    Dbg_frame_wait(0);
    Pad_status_read();
    if (Pad_status_all.Button & PAD_BUTTON_B) {
      if (Pad_status_all.Trg & 0x100000) {
        Sys_work.Dbg_ofs_y--;
      } else if (Pad_status_all.Trg & 0x200000) {
        Sys_work.Dbg_ofs_y++;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Sys_work.Dbg_ofs_x--;
      } else if (Pad_status_all.Trg & 0x800000) {
        Sys_work.Dbg_ofs_x++;
      }
      GXSetScissorBoxOffset(Sys_work.Dbg_ofs_x * 2, Sys_work.Dbg_ofs_y * 2);
    }
    Tera_prepass_set(-1);
    Sys_work.Chara = 0x10000;
    for (pp = GW.pObj_list, k = 0; pp != GW.pObj_end; pp++) {
      k = Light_obj_draw(pp, k);
      Sys_work.Chara++;
    }
    Sys_work.Draw_flg |= 0x200;
    Om_trans();
    Eff_sprt_trans();
    if (!(GW.System_flg & SYS_DIE_SPR)) {
      Psp_trans();
    }
    Kage_work_sort();
    Kage_work9_sort();
    Bow_lamp_draw();
    if (G.Status_flg & STAT_RAIN) {
      Rain_draw();
    }
    if (Pad_status[1].Down & 0x100000) {
      m->Pause ^= 1;
    }
    if (m->Pause != 0) {
      if (Pad_status[1].Trg & 0x200000) {
        m->Cursor = -1;
      }
      continue;
    }
    if (!(m->Sel_flg & 1)) {
      if (Shi_menu_trg_flg_off(&m->Sel_flg, 0x200, 0)) {
        m->Cursor = -1;
        m->Open_flg = 0;
      }
      if (Shi_menu_ud_sel(&m->Cursor, 1, 11)) {
        m->Sel_flg &= ~1;
      }
    }
    switch (m->Cursor) {
    case 1:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2);
      break;
    case 2:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2);
      break;
    case 3:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 10);
      if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 0)) {
        for (i = 0; i < 3; i++) {
          p = Gxm_light_tbl_get(i);
          pSrc = Light_32_tbl[i][m->pItem[m->Cursor].Val];
          for (k = 0; k < 0x20; k++) {
            p[k] = pSrc[k];
          }
        }
        Bg_draw();
      }
      break;
    case 4:
      if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 0)) {
        Sys_conf.Flg ^= 0x400;
      }
      break;
    case 5:
      if (m->Sel_flg & 1) {
        pMode = Video_rmode_get(0);
        m->pItem[m->Cursor].Sel = 0;
        m->pItem[m->Cursor].Sel += pMode->vfilter[0];
        m->pItem[m->Cursor].Sel += pMode->vfilter[1];
        m->pItem[m->Cursor].Sel += pMode->vfilter[2];
        m->pItem[m->Cursor].Sel += pMode->vfilter[3];
        m->pItem[m->Cursor].Sel += pMode->vfilter[4];
        m->pItem[m->Cursor].Sel += pMode->vfilter[5];
        m->pItem[m->Cursor].Sel += pMode->vfilter[6];
        Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 7);
        if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
          if (m->pItem[m->Cursor].Sel < 0x40 && pMode->vfilter[m->pItem[m->Cursor].Val] < 0x3F) {
            pMode->vfilter[m->pItem[m->Cursor].Val]++;
          }
        } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
          if (pMode->vfilter[m->pItem[m->Cursor].Val] != 0) {
            pMode->vfilter[m->pItem[m->Cursor].Val]--;
          }
        }
        if (Pad_status_all.Button & PAD_TRIGGER_Z) {
          if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x1000, 0)) {
            *pMode = GXNtsc480Int;
          }
        } else if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x1000, 0)) {
          *pMode = GXNtsc480IntDf;
        }
        if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 0)) {
          Video_rmode_dbg_set(0);
        } else {
          Shi_menu_trg_flg_off(&m->Sel_flg, 0x200, 1);
        }
      } else {
        Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 1);
      }
      break;
    case 6:
      if (m->Sel_flg & 1) {
        p = Light_tbl_get(m->pItem[m->Cursor].Val);
        if (Pad_status_all.Down & PAD_BUTTON_START) {
          for (k = 0; k < 0x100; k++) {
            p[k] = k;
          }
        }
        if (Pad_status_all.Button & PAD_TRIGGER_L) {
          n = m->pItem[m->Cursor].Sel / 16;
          if (Pad_status_all.Trg & (PAD_BUTTON_RIGHT | PAD_STICK_RIGHT)) {
            for (k = 0; k < 16; k++) {
              if (p[n * 16 + k] < 0xF0) {
                p[n * 16 + k] += 0x10;
              } else {
                p[n * 16 + k] = 0xFF;
              }
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_LEFT | PAD_STICK_LEFT)) {
            for (k = 0; k < 16; k++) {
              if (p[n * 16 + k] > 0x10) {
                p[n * 16 + k] -= 0x10;
              } else {
                p[n * 16 + k] = 0;
              }
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
            for (k = 0; k < 16; k++) {
              if (p[n * 16 + k] < 0xFF) {
                p[n * 16 + k]++;
              }
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
            for (k = 0; k < 16; k++) {
              if (p[n * 16 + k] != 0) {
                p[n * 16 + k]--;
              }
            }
          }
        } else if (Pad_status_all.Button & PAD_TRIGGER_R) {
          if (Pad_status_all.Trg & (PAD_BUTTON_RIGHT | PAD_STICK_RIGHT)) {
            if (p[m->pItem[m->Cursor].Sel] < 0xF0) {
              p[m->pItem[m->Cursor].Sel] += 0x10;
            } else {
              p[m->pItem[m->Cursor].Sel] = 0xFF;
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_LEFT | PAD_STICK_LEFT)) {
            if (p[m->pItem[m->Cursor].Sel] > 0x10) {
              p[m->pItem[m->Cursor].Sel] -= 0x10;
            } else {
              p[m->pItem[m->Cursor].Sel] = 0;
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
            if (p[m->pItem[m->Cursor].Sel] < 0xFF) {
              p[m->pItem[m->Cursor].Sel]++;
            }
          } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
            if (p[m->pItem[m->Cursor].Sel] != 0) {
              p[m->pItem[m->Cursor].Sel]--;
            }
          }
        } else if (Pad_status_all.Button & PAD_BUTTON_A) {
          pF = Gxm_amb_scale_get(m->pItem[m->Cursor].Val);
          Light_data_get((long *)GW.Light_work);
          if (Pad_status_all.Trg & (PAD_BUTTON_RIGHT | PAD_STICK_RIGHT)) {
            *pF += 0.01f;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_LEFT | PAD_STICK_LEFT)) {
            *pF -= 0.01f;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
            *pF += 0.001f;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
            *pF -= 0.001f;
          }
        } else {
          if (Pad_status_all.Trg & (PAD_BUTTON_RIGHT | PAD_STICK_RIGHT)) {
            m->pItem[m->Cursor].Sel++;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_LEFT | PAD_STICK_LEFT)) {
            m->pItem[m->Cursor].Sel--;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
            m->pItem[m->Cursor].Sel -= 16;
          } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
            m->pItem[m->Cursor].Sel += 16;
          }
          if (m->pItem[m->Cursor].Sel < 0) {
            m->pItem[m->Cursor].Sel += 0x100;
          }
          if (m->pItem[m->Cursor].Sel > 0xFF) {
            m->pItem[m->Cursor].Sel -= 0x100;
          }
        }
        if (Shi_menu_trg_flg_off(&m->Sel_flg, 0x200, 1)) {
          for (i = 0; i < 3; i++) {
            p = Light_tbl_get(i);
            for (k = 0; k != 0x100; k++) {
            }
          }
        }
      } else {
        Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 3);
        Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 1);
      }
      break;
    case 7:
      if (m->Sel_flg & 1) {
        p = (uchar *)D_put_tev_col_get();
        switch (m->pItem[m->Cursor].Val) {
        case 1:
          p += 1;
          break;
        case 2:
          p += 2;
          break;
        }
        if (Pad_status_all.Trg & (PAD_BUTTON_RIGHT | PAD_STICK_RIGHT)) {
          if (*p < 0xF0) {
            *p += 0x10;
          }
        } else if (Pad_status_all.Trg & (PAD_BUTTON_LEFT | PAD_STICK_LEFT)) {
          if (*p > 0x10) {
            *p -= 0x10;
          }
        } else if (Pad_status_all.Trg & (PAD_BUTTON_UP | PAD_STICK_UP)) {
          if (*p < 0xFF) {
            (*p)++;
          }
        } else if (Pad_status_all.Trg & (PAD_BUTTON_DOWN | PAD_STICK_DOWN)) {
          if (*p != 0) {
            (*p)--;
          }
        }
        Shi_menu_trg_flg_off(&m->Sel_flg, 0x200, 1);
      } else {
        Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 3);
        Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 1);
      }
      break;
    case 8:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 5);
      if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 0)) {
        long j;

        for (j = 0; j < 3; j++) {
          p = Light_tbl_get(j);
          pSrc = Light_256_tbl[j][m->pItem[m->Cursor].Val];
          for (k = 0; k < 0x100; k++) {
            p[k] = pSrc[k];
          }
        }
      }
      break;
    case 9:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 5);
      if (Shi_menu_trg_flg_on(&m->Sel_flg, 0x100, 0)) {
        long j;

        Light_data_get((long *)GW.Light_work);
        for (j = 0; j < 3; j++) {
          pF = Gxm_amb_scale_get(j);
          *pF = Light_amb_tbl[m->pItem[m->Cursor].Val][j];
        }
      }
      break;
    case 10:
      Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 2);
      break;
    }
    if (m->Pause == 0) {
      m->Print_func(m);
    }
  }
  m->Run_flg = 0;
  Pad_mode_select(2);
  Pad_queue_flush(0);
}

#include "debug_print.h"

#undef GD
#define GD (*(D_GAME_WORK *)&G)

/* Pad bit for each key bit. */
ulong Key_tbl[16] = {PAD_STICK_UP,   PAD_STICK_RIGHT, PAD_STICK_DOWN, PAD_STICK_LEFT, PAD_STICK_UP, PAD_STICK_DOWN,
                     PAD_BUTTON_A,   PAD_BUTTON_A,    PAD_TRIGGER_R,  PAD_BUTTON_B,   0,            0,
                     PAD_BUTTON_A,   PAD_BUTTON_B,    PAD_BUTTON_X,   0};

static inline uchar *Light_col_get(long i) {
  switch (i) {
  case 0:
  default:
    return Light_col;
  case 1:
    return Light_col + 4;
  case 2:
    return Light_col + 8;
  case 3:
    return Light_col + 0xC;
  }
}

void Light_amb_set(uchar r, uchar g, uchar b, uchar a) {
  Light_col[0xC] = r;
  Light_col[0xD] = g;
  Light_col[0xE] = b;
  Light_col[0xF] = a;
}

GXColor *Light_amb_get(void) {
  return (GXColor *)(Light_col + 0xC);
}

static inline float *Light_vec_get(long i) {
  switch (i) {
  case 0:
  default:
    return Light_vec;
  case 1:
    return Light_vec + 3;
  case 2:
    return Light_vec + 6;
  }
}

void Light_mtx_save(ulong No) {
  Matrix_copy(&LIGHTMATRIX, Light_mtx_get(No));
  Matrix_copy(&COLORMATRIX, Light_col_mtx_get(No));
}

void Light_mtx_set(long No, void *a, void *b) {
  Matrix_copy(a, Light_mtx_get(No));
  Matrix_copy(b, Light_col_mtx_get(No));
}

static inline void Vec_scale(float *v, float s) {
  v[0] *= s;
  v[1] *= s;
  v[2] *= s;
}

static inline void Light_sw_set(long i, long Sw) {
  if (i > 2) {
    i = 0;
  }
  Light_sw[i] = Sw;
}

void Light_data_set(long No, long Flg) {
  long i;
  uchar *pCol;
  short *pXyz;
  short *pSrc;
  MATRIX *pM;
  MATRIX *pL;
  void *pPos;
  float Pos[3];
  uchar Col[3];

  pM = Light_mtx_get(No);
  pL = Light_col_mtx_get(No);
  for (i = 0; i < 3; i++) {
    pPos = Light_vec_get(i);
    pCol = Light_col_get(i);
    pXyz = ((D_SV3 *)pM)[i].v;
    pSrc = &pL->m[0][i];
    Col[0] = pSrc[0] >> 4;
    Col[1] = pSrc[3] >> 4;
    Col[2] = pSrc[6] >> 4;
    Vec_set(Pos, pXyz[0], pXyz[1], pXyz[2]);
    if (pL->t[i] == 0) {
      if (!(Flg & (1 << (i + 4)))) {
        pCol[0] = Col[0];
      }
      pCol[1] = Col[1];
      pCol[2] = Col[2];
      Light_sw_set(i, 0);
    } else {
      if (!(Flg & (1 << (i + 4)))) {
        pCol[0] = Col[0];
        pCol[1] = Col[1];
        pCol[2] = Col[2];
      }
      Light_sw_set(i, 1);
    }
    if (!(Flg & (1 << i))) {
      Vec_normalize((Vec *)Pos, (Vec *)Pos, 0x79);
      Vec_scale(Pos, 65536.0f);
      ((float *)pPos)[0] = Pos[0];
      ((float *)pPos)[1] = Pos[1];
      ((float *)pPos)[2] = Pos[2];
    }
  }
}

void Light_data_set_raw(long No, long Flg) {
  long i;
  uchar *pCol;
  short *pXyz;
  short *pSrc;
  MATRIX *pM;
  MATRIX *pL;
  void *pPos;
  Vec Pos;
  uchar Col[3];

  pM = Light_mtx_get(No);
  pL = Light_col_mtx_get(No);
  for (i = 0; i < 3; i++) {
    pPos = Light_vec_get(i);
    pCol = Light_col_get(i);
    pXyz = ((D_SV3 *)pM)[i].v;
    pSrc = &pL->m[0][i];
    Col[0] = pSrc[0] >> 4;
    Col[1] = pSrc[3] >> 4;
    Col[2] = pSrc[6] >> 4;
    Vec_set((float *)&Pos, pXyz[0], pXyz[1], pXyz[2]);
    if (!(Flg & (1 << (i + 4)))) {
      pCol[0] = Col[0];
      pCol[1] = Col[1];
      pCol[2] = Col[2];
    }
    Light_sw_set(i, 0);
    if (!(Flg & (1 << i))) {
      Vec_scale((float *)&Pos, 1.0f);
      ((float *)pPos)[0] = Pos.x;
      ((float *)pPos)[1] = Pos.y;
      ((float *)pPos)[2] = Pos.z;
    }
  }
}

void Light_amb_load(ulong No, long Set) {
  MATRIX *pL;

  pL = Light_mtx_get(No);
  Ambient_scale_set(pL->t[0] >> 4, pL->t[1] >> 4, pL->t[2] >> 4);
  if (Set != 0) {
    GXSetChanAmbColor(4, *(GXColor *)&Light_col[0xC]);
  }
}

uchar *Light_tbl_get(long i) {
  switch (i) {
  default:
    return Light_r_tbl;
  case 1:
    return Light_g_tbl;
  case 2:
    return Light_b_tbl;
  }
}

static inline void Light_col_adjust(uchar *c) {
  uchar *pR;
  uchar *pG;
  uchar *pB;

  pR = Light_tbl_get(0);
  pG = Light_tbl_get(1);
  pB = Light_tbl_get(2);
  c[0] = pR[c[0]];
  c[1] = pG[c[1]];
  c[2] = pB[c[2]];
}

void Light_gx_load(void *m, GC_MISC_V3 *pV0, GC_MISC_V3 *pV1, GC_MISC_V3 *pV2) {
  D_LIGHT Lt;
  GC_MISC_V3 Pos;

  Light_col_adjust(Light_col);
  Light_col_adjust(Light_col + 4);
  Light_col_adjust(Light_col + 8);
  if (pV0 != 0) {
    PSMTXMultVecSR(m, pV0, &Pos);
  } else {
    PSMTXMultVecSR(m, Light_vec, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[0]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 1);
  if (pV1 != 0) {
    PSMTXMultVecSR(m, pV1, &Pos);
  } else {
    PSMTXMultVecSR(m, (GC_MISC_V3 *)Light_vec + 1, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[4]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 2);
  if (pV2 != 0) {
    PSMTXMultVecSR(m, pV2, &Pos);
  } else {
    PSMTXMultVecSR(m, (GC_MISC_V3 *)Light_vec + 2, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[8]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 4);
}

long Model_draw_task(long *p, ulong flag) {
  GXColor c = {0xFF, 0xFF, 0xFF, 0xFF};

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    Gxt_model_gx_set(0, *(GXColor *)&Light_col[0xC], c);
    if (G.System_flg & SYS_DOOR_DEMO) {
      if (Sys_work.Draw_flg & 8) {
        GXSetChanMatColor(4, c);
        Gxm_file_draw(0, 0, (float (*)[4])Camera_mtx_get(0x76));
      }
    } else if ((Sys_work.Draw_flg & 0x10) && Trans_sleep_counter == 0) {
      GXSetChanMatColor(4, c);
      Gxm_sel_draw(0, 0, (float (*)[4])Camera_mtx_get(0x76));
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

long Model_draw_late_task(long *p, ulong flag) {
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

long Bg_draw_task(long *p, ulong flag) {
  long Mv;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    Mv = Sys_work.Draw_flg & 0x600;
    if (Trans_sleep_counter != 0) {
      break;
    }
    switch (Main.Bg_mode) {
    case 0:
      break;
    case 1:
      Tera_fill_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 640, 480, 0, 1.0f, Main.Db[GD.Bg_no].Bg_rgb[0],
                    Main.Db[GD.Bg_no].Bg_rgb[1], Main.Db[GD.Bg_no].Bg_rgb[2], 0xFF);
      break;
    case 2:
      if (Mv) {
        if (Room_id_get(1) == 0x5040B) {
          Tera_quad_set(0xFF, 0xFF, 320.0f, G.Scr_ofs * 2 + 238, -16769022.0f, 640, 480, 0, 1.0f, 0xFF, 0xFF,
                        0xFF, 0xFF, 0xBB);
        } else {
          Tera_quad_set(0xFF, 0xFF, 320.0f, G.Scr_ofs * 2 + 240, -16769022.0f, 640, 480, 0, 1.0f, 0xFF, 0xFF,
                        0xFF, 0xFF, 0xBB);
        }
        if (G.Status_flg & STAT_BG_SCROLL) {
          Tera_quad_set(0xFF, 0xFF, 320.0f, G.Scr_ofs * 2 - 240, -16769022.0f, 640, 480, 0, 1.0f, 0xFF, 0xFF,
                        0xFF, 0xFF, 0xBC);
        }
      }
      break;
    }
    Tera_draw_bg();
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

long Efb_draw_task(long *p, ulong flag) {
  long Ok;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    *(float *)&p[10] = -16769022.0f;
    p[6] = 0;
    p[0]++;
    break;
  case 1:
    if (Room_id_get(1) == 0x1011B) {
      Sys_work.Line_cnt = 0;
    }
    Ok = 1;
    if (GD.pRoom != 0 && (G.System_flg & SYS_GAME)) {
      D_put_flg_on(0x540);
      if (!(G.System_flg & SYS_DOOR_DEMO) && !(Sys_work.Draw_flg & 0x600) && (Sys_work.Draw_flg & 0x1000)) {
        Ok = 0;
      }
    }
    if (Ok != 0 && Trans_sleep_counter == 0) {
      Tera_draw();
      Tera_prepass_set(-2);
      if (!(p[6] & 1)) {
        p[6] |= 1;
      }
      break;
    }
    if (G.Status_flg & STAT_EVENT) {
      p[6] |= 0x10;
    } else {
      if (p[6] & 0x10) {
        p[6] &= ~0x10;
      }
      if (G.Stage_no == 1 && G.Room_no == 0x17 && G.Cut_no == 2) {
        p[6] |= 1;
      } else if (G.Stage_no == 2 && G.Room_no == 0xD && G.Cut_no == 2) {
        p[6] |= 1;
      }
    }
    if ((Sys_work.Draw_flg & 0x1000) && !(G.System_flg & SYS_CONFIG) && !(G.System_flg & SYS_PL_DEAD) &&
        !(G.System_flg & SYS_DOOR_DEMO) && !(G.System_flg & SYS_ENDING) && !(G.System_flg & SYS_MOVIE) &&
        !(G.Status_flg & STAT_STATUS_SCREEN)) {
      Ok = 1;
    } else {
      Ok = 0;
    }
    DEBUG_PRINT("ok %d, flag %x, fade %d %d %d %d", Ok, p[6] & 0x101, Fade_status(0), Fade_status(1), Fade_status(2),
                Fade_status(3));
    if (Ok != 0) {
      if ((p[6] & 0x101) == 0x101) {
        D_put_flg_and(-0x101);
        if (D_put_flg_ck(0x80)) {
          D_put_spr_start(2, 0, 0);
          D_put_spr_pos_set(0, 0);
          D_put_spr_size_set(640, 480);
          D_put_spr_mode_set(0x10);
          D_put_spr_end();
        }
      } else {
        p[6] |= 0x101;
      }
    } else {
      p[6] &= ~1;
    }
    Tera_list_clr();
    Tera_prepass_set(-2);
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

void Key_trans_dbg(void) {
  D_GAME_WORK *pG;
  ulong *pTbl;
  ulong Bit;

  pG = &GD;
  pTbl = Key_tbl;
  pG->Key_old = pG->Key;
  Bit = 1;
  pG->Key = 0;
  do {
    if (*(ulong *)((uchar *)Pad_status + 0x24) & *pTbl) {
      pG->Key |= Bit;
    }
    Bit <<= 1;
    pTbl++;
  } while ((ushort)Bit != 0);
  if (GD.Stop_flg & STOP_PAD) {
    pG->Key &= (KEY_CONFIRM | KEY_CANCEL);
    Pad_rep.Stp_bak = pG->Stop_flg;
  } else if (Pad_rep.Stp_bak & STOP_PAD) {
    pG->Key_old = pG->Key;
    Pad_rep.Stp_bak = 0;
  }
  pG->Key_trg = pG->Key & (pG->Key_old ^ pG->Key);
}

long Test_em_trans(ulong Arg, long After) {
  D_EM_WORK *pEm = (D_EM_WORK *)Arg;

  GD.pEm = pEm;
  if (pEm->Be_flg & BE_ACTIVE) {
    Joint_trans2((struct ENEMY_WORK *)pEm, pEm->pParts, pEm->Be_flg, &pEm->Pos_x);
    if (Blood_off_ck() == 0) {
      MulKage(pEm->p160, pEm->Unk122, pEm->Cdir_y, pEm->Be_flg & (BE_NO_DRAW | BE_NO_SHADOW));
    } else {
      MulKage(pEm->p160, pEm->Unk122, pEm->Cdir_y, pEm->Be_flg & (BE_NO_DRAW | BE_NO_SHADOW | BE_VANISHED));
    }
    if (pEm->Be_flg & BE_LIMB) {
      Limb_trans((struct LIMB_WORK *)pEm);
    }
    if (After != 0) {
      GD.pEm = pEm;
      Joint_trans_after((struct ENEMY_WORK *)pEm, pEm->pParts, pEm->Be_flg, &pEm->Pos_x);
      pEm->Be_flg &= ~BE_FRAME_MASK;
    }
    return 1;
  }
  return 0;
}

void Test_em_add(D_EM_WORK *pEm) {
  register D_EM_WORK *p = pEm;

  if (p != 0) {
    GD.pEnemy[GD.Enemy_num + 2] = p;
    GD.Enemy_num++;
    GD.ppEnemy_end = &GD.pEnemy[GD.Enemy_num + 2];
  } else {
    GD.Player.Be_flg = 0;
    Test_em_dummy[0] = 0;
    GD.pEnemy[0] = &GD.Player;
    GD.pEnemy[1] = (D_EM_WORK *)Test_em_dummy;
    GD.pEnemy[0]->Sw_e = 0;
    GD.pEnemy[1]->Sw_e = 1;
    GD.Enemy_num = 0;
    GD.ppEnemy_end = &GD.pEnemy[2];
  }
}

void Test_em_del(D_EM_WORK *pEm) {
  long i;
  long j;
  D_EM_WORK *p;

  if (pEm != 0) {
    for (i = 0; i < GD.Enemy_num; i++) {
      p = GD.pEnemy[i + 2];
      if (p == pEm) {
        for (j = i + 1; j < GD.Enemy_num; j++) {
          GD.pEnemy[j + 1] = GD.pEnemy[j + 2];
        }
        GD.Enemy_num--;
        GD.ppEnemy_end = &GD.pEnemy[GD.Enemy_num + 2];
      }
    }
  }
}

long Test_em_set(ulong Arg, uchar Id) {
  D_EM_WORK *pEm;
  D_GAME_WORK *pG;

  pG = &GD;
  pEm = (D_EM_WORK *)Arg;
  pEm->Work_no = 0;
  pEm->Pos_x = pEm->Old_x = 0;
  pEm->Pos_y = pEm->Old_y = 0;
  pEm->Pos_z = pEm->Old_z = 0;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = 0;
  pEm->Cdir_z = 0;
  pEm->UnkD4 = 0;
  pEm->UnkD6 = 0;
  pEm->Id = Id;
  pEm->Unk46 = 0;
  pEm->UnkD2 = 0;
  pEm->Unk147 = 0;
  pEm->Type = 0;
  pEm->Id9 = 0;
  pEm->Unk122 = 0;
  pEm->Unk12D = 0;
  pEm->UnkC6 = 0;
  pEm->UnkD8 = 0;
  pEm->UnkDA = 0;
  pEm->UnkE2 = 0;
  pEm->UnkE3 = 0;
  pEm->p160 = 0;
  pEm->Unk144 = 0;
  pEm->Unk148[0] = 0;
  pEm->Unk148[1] = 0;
  pEm->Unk148[2] = 0;
  pEm->Unk148[3] = 0;
  pEm->Unk148[4] = 0;
  pEm->Unk148[5] = 0;
  pEm->Ofs_a = 0;
  pEm->Unk1B8[0] = 0;
  pEm->Unk1B8[1] = 0;
  pEm->Unk1B8[2] = 0;
  pEm->Unk1B8[3] = 0;
  pEm->Unk1C0 = 0;
  pEm->Unk1C1 = 0;
  pEm->Unk1C2 = 0;
  pEm->Unk12A = 0x1000;
  pEm->Unk1CA = 0;
  pEm->Unk1C8 = 0;
  pEm->Unk132 = 0;
  pEm->Unk158 = 0;
  pEm->p114 = &pG->Player;
  pEm->Unk80 = 0;
  pEm->Routine_d = 0;
  pEm->Unk12E = 0;
  Test_em_mem_top = pG->pFree_work;
  Test_em_mem_top = Emd_load_d(Id, (struct ENEMY_WORK *)pEm, Test_em_mem_top, 0);
  Sce.pSkin_pos = pEm->p11C;
  Test_em_mem_top = PartsWork_set((struct ENEMY_WORK *)pEm, Test_em_mem_top);
  Test_em_mem_top = PartsWork_link((struct ENEMY_WORK *)pEm, Test_em_mem_top, pEm->pLink_kan_t_ptr);
  Sa_dat_set((struct ROOT_EM *)pEm, pEm->p118);
  if (*Sce.pSkin_pos != 0) {
    Parts_sa_set((struct ENEMY_WORK *)pEm, (uchar *)Sce.pSkin_pos);
  }
  pG->pFree_work = Test_em_mem_top;
  return 0;
}

static inline void Vec_mul(float *d, float *s, float k) {
  d[0] = s[0] * k;
  d[1] = s[1] * k;
  d[2] = s[2] * k;
}

static inline void Vec_add(float *d, float *a, float *b) {
  d[0] = a[0] + b[0];
  d[1] = a[1] + b[1];
  d[2] = a[2] + b[2];
}

void Light_disp(ulong Flg, float x, float y, float z) {
  float *pV;
  float Pos[3];
  float V[3];

  Pos[0] = x;
  Pos[1] = y;
  Pos[2] = z;
  if (Flg & 1) {
    pV = Light_vec_get(0);
    Vec_mul(V, pV, 0.1f);
    Vec_normalize((Vec *)V, (Vec *)V, 0x79);
    Vec_scale(V, 1000.0f);
    Vec_add(V, V, Pos);
    D_put_line(0x24, Pos, V, *(ulong *)Light_col_get(0));
    D_put_project_vec(V[0], V[1], V[2], (float (*)[4])((uchar *)D_put_cam3d_get(0) + 0x6C), V);
    Dbg_print_pos_save(V[0], V[1], 0);
    Dbg_printf_scale(8.0f, 10.0f, "%d\n", 0);
    Dbg_print_pos_save(0, 0, 1);
  }
  if (Flg & 2) {
    pV = Light_vec_get(1);
    Vec_mul(V, pV, 0.1f);
    Vec_normalize((Vec *)V, (Vec *)V, 0x79);
    Vec_scale(V, 1000.0f);
    Vec_add(V, V, Pos);
    D_put_line(0x24, Pos, V, *(ulong *)Light_col_get(1));
    D_put_project_vec(V[0], V[1], V[2], (float (*)[4])((uchar *)D_put_cam3d_get(0) + 0x6C), V);
    Dbg_print_pos_save(V[0], V[1], 0);
    Dbg_printf_scale(8.0f, 10.0f, "%d\n", 1);
    Dbg_print_pos_save(0, 0, 1);
  }
  if (Flg & 4) {
    pV = Light_vec_get(2);
    Vec_mul(V, pV, 0.1f);
    Vec_normalize((Vec *)V, (Vec *)V, 0x79);
    Vec_scale(V, 1000.0f);
    Vec_add(V, V, Pos);
    D_put_line(0x24, Pos, V, *(ulong *)Light_col_get(2));
    D_put_project_vec(V[0], V[1], V[2], (float (*)[4])((uchar *)D_put_cam3d_get(0) + 0x6C), V);
    Dbg_print_pos_save(V[0], V[1], 0);
    Dbg_printf_scale(8.0f, 10.0f, "%d\n", 2);
    Dbg_print_pos_save(0, 0, 1);
  }
}

void Em_axis_disp(D_EM_WORK *pEm, long a) {
  uchar *p;
  float m[3][4];

  p = pEm->pParts;
  if (p != 0 && (*(short *)(p + 0xA2) & 1)) {
    Matrix_to_mtx((MATRIX *)(p + 0x40), m);
    D_put_tri(0x24, m, (u32 *)(0x808080FF), 1000.0f, -100.0f, 0.0f);
  }
}

ulong Room_id_get(long a) {
  ulong Id;

  Id = ((G.Stage_no + 1) << 8) | G.Room_no;
  if ((ulong)a != 0) {
    Id |= G.Cut_no << 16;
  }
  return Id;
}

#include "os_types.h"

VTX_DESC Card_banner_vtx[4] = {
  {9, 1, 0, 1, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xFF, 2, 0, 4, 0, 0, 0},
};
VTX_DESC Card_icon_vtx[4] = {
  {9, 1, 0, 1, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xFF, 2, 0, 4, 0, 0, 0},
};

static inline void GXPosition2s8(char x, char y) {
  GXWGFifo.s8 = x;
  GXWGFifo.s8 = y;
}

static inline void GXColor1u32(ulong c) {
  GXWGFifo.u32 = c;
}

static inline void GXTexCoord2u8(uchar s, uchar u) {
  GXWGFifo.u8 = s;
  GXWGFifo.u8 = u;
}

long Card_banner_draw(long x, long y, char *pBuf, CARDStat *pStat) {
  char *pImg;
  char *pTlut;
  float m[3][4];
  GXTexObj Tex;
  GXTlutObj Tlut;

  if ((pStat->bannerFormat & 3) == 0) {
    return 1;
  }
  D_put_vtx_desc_set(0, Card_banner_vtx);
  PSMTXIdentity(m);
  GXSetNumTexGens(1);
  GXLoadTexMtxImm(m, 0x1E, 1);
  GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
  GXInvalidateTexAll();
  pImg = pBuf + pStat->offsetBanner;
  if ((pStat->bannerFormat & 3) == 1) {
    pTlut = pBuf + pStat->offsetBannerTlut;
    GXInitTlutObj(&Tlut, pTlut, 2, 256);
    GXLoadTlut(&Tlut, 0);
    GXInitTexObjCI(&Tex, pImg, 96, 32, 9, 0, 0, 0, 0);
  } else {
    GXInitTexObj(&Tex, pImg, 96, 32, 5, 0, 0, 0);
  }
  GXLoadTexObj(&Tex, 0);
  GXInitTexObjLOD(&Tex, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  D_put_tev_set(0, 0);
  D_put_blend_set(0x26, 0);
  m[0][3] = x;
  m[1][3] = y;
  m[2][3] = -100.0f;
  GXLoadPosMtxImm(m, 0);
  GXSetCurrentMtx(0);
  GXBegin(0x80, 0, 4);
  GXPosition2s8(-96, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 0);
  GXPosition2s8(95, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 0);
  GXPosition2s8(95, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 128);
  GXPosition2s8(-96, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 128);
  return 0;
}

long Card_icon_draw(long x, long y, long No, char *pBuf, CARDStat *pStat) {
  long i;
  ushort Speed;
  char *pImg;
  char *pTlut;
  float m[3][4];
  GXTexObj Tex;
  GXTlutObj Tlut;

  Speed = pStat->iconSpeed;
  for (i = 0; i < 8; i++) {
    if ((Speed & 3) == 0) {
      break;
    }
    Speed >>= 2;
  }
  if (No >= i) {
    return 1;
  }
  D_put_vtx_desc_set(0, Card_icon_vtx);
  PSMTXIdentity(m);
  GXSetNumTexGens(1);
  GXLoadTexMtxImm(m, 0x1E, 1);
  GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
  GXInvalidateTexAll();
  pImg = pBuf + pStat->offsetIcon[No];
  if (((pStat->iconFormat >> (No * 2)) & 3) == 1) {
    pTlut = pBuf + pStat->offsetIconTlut;
    GXInitTlutObj(&Tlut, pTlut, 2, 256);
    GXLoadTlut(&Tlut, 0);
    GXInitTexObjCI(&Tex, pImg, 32, 32, 9, 0, 0, 0, 0);
  } else {
    GXInitTexObj(&Tex, pImg, 32, 32, 5, 0, 0, 0);
  }
  GXLoadTexObj(&Tex, 0);
  GXInitTexObjLOD(&Tex, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  D_put_tev_set(0, 0);
  D_put_blend_set(0x26, 0);
  m[0][3] = x;
  m[1][3] = y;
  m[2][3] = -100.0f;
  GXLoadPosMtxImm(m, 0);
  GXSetCurrentMtx(0);
  GXBegin(0x80, 0, 4);
  GXPosition2s8(-32, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 0);
  GXPosition2s8(31, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 0);
  GXPosition2s8(31, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 128);
  GXPosition2s8(-32, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 128);
  return 0;
}

void Card_test_print(GC_MISC_CARD *p) {
  long i;
  CARDStat *pStat;

  Dbg_print_pos_save(p->Pos_x, p->Pos_y, 0);
  Dbg_print_color_set(0xFF, 0xFF, 0xFF, 0xFF);
  Dbg_printf("MEMRY CARD : ");
  if (OSGetFontEncode() == 1) {
    Dbg_printf("JAPAN\n");
  } else {
    Dbg_printf("OVERSEAS\n");
  }
  Dbg_printf("SLOT CHECK %d : ", p->Chan);
  if (Mc_insert_ck(p->Chan)) {
    Dbg_printf("ERROR\n");
  } else {
    Dbg_printf("OK\n");
  }
  Dbg_printf("MOUNT CHECK : ");
  if (Mc_mount_ck(p->Chan)) {
    Dbg_printf("ERROR\n");
    return;
  }
  Dbg_printf("OK\n");
  if (p->Menu_no == -1) {
    if (p->Sel_flg & 1) {
      if (p->Sel_flg & 2) {
        Dbg_printf_color(0xFF0000FF, "FORMAT...");
        if (p->Dialog == 1) {
          Dbg_printf("OK\n");
        } else if (p->Dialog == 2) {
          Dbg_printf("ERROR\n");
        } else {
          Dbg_printf("\n");
        }
      } else {
        Dbg_printf("FORMAT\n");
        if (p->Cursor) {
          Dbg_printf("\n[YES]  NO \n");
        } else {
          Dbg_printf("\n YES  [NO]\n");
        }
      }
    } else {
      Dbg_printf_color(0xFFFF00FF, "FORMAT\n");
    }
  } else {
    Dbg_printf("MEMORYSIZE %d MBIT : SECTOR %d BYTE\n", Mc_get_mem_size(p->Chan), Mc_get_sector_size(p->Chan));
    if (p->Sel_flg & 1) {
      switch (p->Menu_no) {
      case 0:
        Dbg_printf("FILE %d\n", p->File_num);
        Dbg_printf("FREE MEMORY %d BLOCKS(%d BYTE) : FILE %d\n", p->Free_byte / 8192, p->Free_byte, p->Free_file);
        pStat = p->pStat;
        switch (p->Step) {
        case 0:
        case 1:
          break;
        case 2:
          Dbg_print_pos_set(32, p->List_y);
          for (i = 0; i < p->File_num; i++) {
            if (p->Cursor == i) {
              Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[i].fileName, pStat[i].length >> 13);
            } else {
              Dbg_printf("%s : %d BLOCKS\n", pStat[i].fileName, pStat[i].length >> 13);
            }
          }
          break;
        case 3:
          Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[p->Cursor].fileName, pStat[p->Cursor].length >> 13);
          for (i = 0; i < 5; i++) {
            switch (i) {
            case 0:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "USB LOAD\n");
              } else {
                Dbg_printf("USB LOAD\n");
              }
              break;
            case 1:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "USB SAVE\n");
              } else {
                Dbg_printf("USB SAVE\n");
              }
              break;
            case 2:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "DELETE\n");
              } else {
                Dbg_printf("DELETE\n");
              }
              break;
            case 3:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "BANNER\n");
              } else {
                Dbg_printf("BANNER\n");
              }
              break;
            case 4:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "ICON\n");
              } else {
                Dbg_printf("ICON\n");
              }
              break;
            }
          }
          break;
        case 4:
          Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[p->Cursor].fileName, pStat[p->Cursor].length >> 13);
          if (p->Sel_flg & 2) {
            switch (p->Cmd_no) {
            case 0:
              Dbg_printf("USB LOAD...");
              break;
            case 1:
              Dbg_printf("USB SAVE...");
              break;
            case 2:
              Dbg_printf("  DELETE...");
              break;
            case 3:
              Dbg_printf(" BANNER ");
              break;
            case 4:
              Dbg_printf("  ICON  ");
              break;
            }
            if (p->Dialog == 1) {
              Dbg_printf("OK\n");
            } else if (p->Dialog == 2) {
              Dbg_printf("ERROR\n");
            } else {
              Dbg_printf("\n");
            }
          } else {
            switch (p->Cmd_no) {
            case 0:
              Dbg_printf("USB LOAD\n");
              break;
            case 1:
              Dbg_printf("USB SAVE\n");
              break;
            case 2:
              Dbg_printf("  DELETE\n");
              break;
            case 3:
              Dbg_printf(" BANNER \n");
              break;
            case 4:
              Dbg_printf("  ICON  \n");
              break;
            }
            if (p->Yes_flg) {
              Dbg_printf("\n[YES]  NO \n");
            } else {
              Dbg_printf("\n YES  [NO]\n");
            }
          }
          break;
        }
        break;
      case 1:
        Dbg_printf("CREATE\n");
        Dbg_printf("FILENAME : %s\n", p->pName);
        Dbg_printf("FREE MEMORY %d BLOCKS(%d BYTE) : FILE %d\n", p->Free_byte / 8192, p->Free_byte, p->Free_file);
        Dbg_printf("USE BLOCKS %d  BNR %x ICON %x BLOCK %d\n", p->Block_num + 1, CARD_ICON_FMT(p) & 3,
                   (CARD_ICON_FMT(p) >> 4) & 0xF, Mc_head_blocks(CARD_ICON_FMT(p)));
        if (p->Sel_flg & 2) {
          Dbg_printf_color(0xFF0000FF, "SAVE...");
          if (p->Dialog == 1) {
            Dbg_printf("OK\n");
          } else if (p->Dialog == 2) {
            Dbg_printf("ERROR\n");
          } else if (p->Dialog == 3) {
            Dbg_printf("ERROR OVER BLOCK %d\n", p->Over_size);
          } else {
            Dbg_printf("\n");
          }
        } else {
          if (p->Cursor) {
            Dbg_printf("\n[YES]  NO \n");
          } else {
            Dbg_printf("\n YES  [NO]\n");
          }
        }
        break;
      case 2:
        if (p->Sel_flg & 2) {
          Dbg_printf_color(0xFF0000FF, "FORMAT...");
          if (p->Dialog == 1) {
            Dbg_printf("OK\n");
          } else if (p->Dialog == 2) {
            Dbg_printf("ERROR\n");
          } else {
            Dbg_printf("\n");
          }
        } else {
          Dbg_printf("FORMAT\n");
          if (p->Cursor) {
            Dbg_printf("\n[YES]  NO \n");
          } else {
            Dbg_printf("\n YES  [NO]\n");
          }
        }
        break;
      }
    } else {
      for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "FILE\n");
          } else {
            Dbg_printf("FILE\n");
          }
          break;
        case 1:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "CREATE\n");
          } else {
            Dbg_printf("CREATE\n");
          }
          break;
        case 2:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "FORMAT\n");
          } else {
            Dbg_printf("FORMAT\n");
          }
          break;
        }
      }
    }
  }
}

#include "byteorder.h"
#include "os_types.h"
#include "mc_info.h"

long Card_banner_draw(long x, long y, char *pBuf, CARDStat *pStat);
long Card_icon_draw(long x, long y, long No, char *pBuf, CARDStat *pStat);
void Card_test_print(GC_MISC_CARD *p);

static inline void Card_stat_free(void) {
  Sys_heap_free(&Sys_heap, Card_stat);
  Card_stat = 0;
}

static inline void Card_buf_free(void) {
  Sys_heap_free(&Sys_heap, Card_buf);
  Card_buf = 0;
}

MC_INFO Card_test_info = {
  "MEMORY CARD TEST",
  "FILE CREATE TEST",
  "Memory Card Create Test Sample Data",
};

long Card_test_task(GC_MISC_CARD *p, ulong flag) {
  long Usb_load();
  long Usb_save();
  OSCalendarTime Td;
  long Size;
  long i;
  long Ret;

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Shi_menu_work_init((struct SHI_WORK *)p, (void (*)(struct SHI_WORK *))Card_test_print, 0x10, 0x20);
    Mc_init(1);
    p->pName = Card_name;
    Mc_main_probe(p->Chan);
    p->Routine++;
    break;
  case 1:
    if (Sys_work.Frame_rest != 0) {
      break;
    }
    if (Mc_pull_ck(p->Chan)) {
      Shi_menu_lr_sel(&p->Chan, 1, 2);
      Mc_main_probe(p->Chan);
    } else if (Mc_mount_ck(p->Chan)) {
      if (Shi_menu_lr_sel(&p->Chan, 1, 2) == 0) {
        Ret = Mc_main_mount(p->Chan);
        if (Ret == 0) {
          Mc_main_check(p->Chan);
        } else if (Ret == 0x2F) {
          p->Menu_no = -1;
        } else {
          Mc_unmount(p->Chan);
          p->Menu_no = 0;
        }
      }
    } else if (p->Menu_no == -1) {
      if (p->Sel_flg & 1) {
        if (p->Sel_flg & 2) {
          if (p->Dialog) {
            if (--p->Timer < 0) {
              p->Sel_flg &= ~3;
              Mc_unmount(p->Chan);
              p->Menu_no = 0;
            }
          } else {
            if (--p->Timer < 0) {
              if (Mc_main_format(p->Chan)) {
                p->Dialog = 2;
              } else {
                p->Dialog = 1;
              }
              p->Timer = 0x3C;
            }
          }
        } else {
          Shi_menu_lr_sel(&p->Cursor, 1, 2);
          if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
            if (p->Cursor) {
              p->Timer = 0x3C;
            } else {
              p->Sel_flg &= ~3;
            }
          } else {
            Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
          }
        }
      } else {
        Ret = p->Chan;
        if (Shi_menu_lr_sel(&p->Chan, 1, 2)) {
          if (Mc_mount_ck(Ret) == 0) {
            Mc_unmount(Ret);
          }
          p->Menu_no = 0;
        }
        if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
          p->Dialog = 0;
          p->Cursor = 0;
          p->Sel_flg &= ~2;
        }
      }
    } else {
      if (Mc_get_mem_size(p->Chan) == 0 || Mc_get_sector_size(p->Chan) != 0x2000 ||
          Mc_get_encoding(p->Chan) == 0xFFFF) {
        Mc_main_check(p->Chan);
        Mc_unmount(p->Chan);
        break;
      }
      if (p->Sel_flg & 1) {
        switch (p->Menu_no) {
        case 0:
          if (Mc_free_space(p->Chan, &p->Free_byte, &p->Free_file)) {
            if (Card_stat) {
              Card_stat_free();
            }
            p->Sel_flg &= ~3;
            break;
          }
          switch (p->Step) {
          case 0:
            Card_stat = Sys_heap_alloc(&Sys_heap, 0x3594);
            if (Card_stat == 0) {
              p->Sel_flg &= ~1;
              break;
            }
            p->Step++;
          case 1:
            p->File_num = 0;
            for (i = 0; i < 0x7F; i++) {
              while ((Ret = CARDGetStatus(p->Chan, i, &Card_stat[p->File_num])) == -1) {
              }
              if (Ret == 0) {
                p->File_num++;
              }
            }
            if (p->File_num == 0) {
              Card_stat_free();
              p->Sel_flg &= ~1;
              break;
            }
            p->pStat = Card_stat;
            p->Cmd_no = 0;
            p->List_y = 0x68;
            p->Step++;
            break;
          case 2:
            Shi_menu_lr_clamp(&p->List_y, -4, 0);
            Shi_menu_ud_sel(&p->Cursor, 1, p->File_num);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
              p->Step++;
            } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1)) {
              Card_stat_free();
            }
            break;
          case 3:
            Shi_menu_ud_sel(&p->Cmd_no, 1, 5);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
              p->Yes_flg = 0;
              p->Step++;
            } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 2)) {
              p->Step--;
            }
            break;
          case 4:
            if (p->Sel_flg & 2) {
              if (p->Dialog) {
                if (p->Cmd_no > 2 && p->Dialog == 1) {
                  if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x300, 2)) {
                    Card_buf_free();
                    p->Dialog = 0;
                  } else if (p->Cmd_no == 3) {
                    if (Card_banner_draw(128, 240, Card_buf, &Card_stat[p->Cursor])) {
                      Card_buf_free();
                      p->Sel_flg &= ~2;
                      p->Dialog = 0;
                    }
                  } else {
                    for (i = 0; Card_icon_draw(i * 64 + 64, 240, i, Card_buf, &Card_stat[p->Cursor]) == 0; i++) {
                    }
                  }
                } else if (--p->Timer < 0) {
                  p->Sel_flg &= ~2;
                  p->Dialog = 0;
                  p->Cursor = 0;
                  p->Step = 1;
                }
              } else if (--p->Timer < 0) {
                p->Timer = 0x3C;
                switch (p->Cmd_no) {
                case 0:
                  if (Usb_load(&Card_stat[p->Cursor], &Card_buf, &Size)) {
                    p->Dialog = 2;
                  } else if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, (Size + 0x1FFF) / 0x2000)) {
                    p->Dialog = 2;
                    Card_buf_free();
                  } else {
                    if (Mc_write(p->Chan, Card_buf, (Size + 0x1FFF) / 0x2000, 0, 2)) {
                      p->Dialog = 2;
                    } else {
                      p->Dialog = 1;
                    }
                    Card_buf_free();
                    Mc_close(p->Chan);
                  }
                  break;
                case 1:
                  if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, Card_stat[p->Cursor].length / 0x2000)) {
                    p->Dialog = 2;
                    break;
                  }
                  Card_buf = Sys_heap_alloc(&Sys_heap, Card_stat[p->Cursor].length);
                  if (Card_buf == 0) {
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Mc_read(p->Chan, Card_buf, Card_stat[p->Cursor].length / 0x2000, 0, 2)) {
                    Card_buf_free();
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Usb_save(&Card_stat[p->Cursor], 0, 0, 0) == 0) {
                    Usb_save(0, Card_buf, Card_stat[p->Cursor].length, 1);
                    Usb_save(0, 0, 0, 4);
                    p->Dialog = 1;
                  } else {
                    p->Dialog = 2;
                  }
                  Card_buf_free();
                  Mc_close(p->Chan);
                  break;
                case 2:
                  if (Mc_delete(p->Chan, Card_stat[p->Cursor].fileName) == 0) {
                    p->Dialog = 1;
                  } else {
                    p->Dialog = 2;
                  }
                  Mc_main_check(p->Chan);
                  break;
                case 3:
                case 4:
                  if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, Card_stat[p->Cursor].length / 0x2000)) {
                    p->Dialog = 2;
                    Mc_get_error(p->Chan);
                    break;
                  }

                  Card_buf = Sys_heap_alloc(&Sys_heap, Card_stat[p->Cursor].length);
                  if (Card_buf == 0) {
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Mc_read(p->Chan, Card_buf, Card_stat[p->Cursor].length / 0x2000, 0, 2)) {
                    Card_buf_free();
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  Mc_close(p->Chan);
                  p->Dialog = 1;
                  break;
                }
              }
            } else {
              Shi_menu_lr_sel(&p->Yes_flg, 1, 2);
              if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
                if (p->Yes_flg) {
                  p->Timer = 0x3C;
                } else {
                  p->Sel_flg &= ~2;
                  p->Step--;
                }
              } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 2)) {
                p->Step--;
              }
            }
            break;
          }
          break;
        case 1:
          if (Mc_free_space(p->Chan, &p->Free_byte, &p->Free_file) == 0) {
            if (p->Sel_flg & 2) {
              if (p->Dialog) {
                if (--p->Timer < 0) {
                  p->Sel_flg &= ~3;
                }
              } else if (--p->Timer < 0) {
                p->Timer = 0x3C;
                if (Mc_main_create(p->Chan, Card_name, p->Block_num + 1)) {
                  p->Dialog = 2;
                  break;
                }
                if (Mc_get_status(p->Chan)) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                Card_buf = Sys_heap_alloc(&Sys_heap, (p->Block_num + 1) * Mc_get_sector_size(p->Chan));
                if (Card_buf == 0) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                memset(Card_buf, 0, (p->Block_num + 1) * Mc_get_sector_size(p->Chan));
                Mc_icon_load(&Card_test_info, CARD_ICON_FMT(p));
                p->Over_size =
                  Mc_head_make(&Card_test_info, Card_buf, (p->Block_num + 1) * Mc_get_sector_size(p->Chan), 0);
                Mc_tpl_free();
                if (p->Over_size) {
                  Card_buf_free();
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Over_size = (p->Over_size + 0x1FFF) / 0x2000;
                  p->Dialog = 3;
                  break;
                }
                Mc_stat_icon_set(p->Chan, &Card_test_info);
                if (Mc_write(p->Chan, Card_buf, p->Block_num + 1, 0, 2)) {
                  Card_buf_free();
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                if (Mc_set_status(p->Chan)) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                } else {
                  Mc_close(p->Chan);
                  p->Dialog = 1;
                }
                Card_buf_free();
              }
            } else {
              if (Pad_status_all.Button & PAD_BUTTON_X) {
                Shi_menu_lr_clamp(&p->Block_num, 1, 0x20);
              } else if (Pad_status_all.Button & PAD_BUTTON_Y) {
                Ret = CARD_ICON_FMT(p) & 3;
                CARD_ICON_FMT(p) &= 0xFC;
                if (Pad_status_all.Trg & PAD_BUTTON_LEFT) {
                  Ret--;
                } else if (Pad_status_all.Trg & PAD_BUTTON_RIGHT) {
                  Ret++;
                }
                Ret &= 3;
                CARD_ICON_FMT(p) |= Ret;
                if (Pad_status_all.Trg & PAD_BUTTON_UP) {
                  CARD_ICON_FMT(p) -= 0x10;
                } else if (Pad_status_all.Trg & PAD_BUTTON_DOWN) {
                  CARD_ICON_FMT(p) += 0x10;
                }
                if (CARD_ICON_FMT(p) < 0) {
                  CARD_ICON_FMT(p) += 0x30;
                } else if (CARD_ICON_FMT(p) >= 0x30) {
                  CARD_ICON_FMT(p) -= 0x30;
                }
              } else {
                Shi_menu_lr_sel(&p->Cursor, 1, 2);
              }
              if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
                if (p->Cursor && p->Free_file && p->Free_byte >= (p->Block_num + 1) * 0x2000) {
                  p->Timer = 0x3C;
                } else {
                  p->Sel_flg &= ~3;
                }
              } else {
                Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
              }
            }
          } else {
            p->Sel_flg &= ~1;
          }
          break;
        case 2:
          if (p->Sel_flg & 2) {
            if (p->Dialog) {
              if (--p->Timer < 0) {
                p->Sel_flg &= ~3;
              }
            } else {
              if (--p->Timer < 0) {
                if (Mc_main_format(p->Chan)) {
                  p->Dialog = 2;
                } else {
                  p->Dialog = 1;
                }
                p->Timer = 0x3C;
              }
            }
          } else {
            Shi_menu_lr_sel(&p->Cursor, 1, 2);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
              if (p->Cursor) {
                p->Timer = 0x3C;
              } else {
                p->Sel_flg &= ~3;
              }
            } else {
              Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
            }
          }
          break;
        }
      } else {
        Ret = p->Chan;
        if (Shi_menu_lr_sel(&p->Chan, 1, 2)) {
          if (Mc_mount_ck(Ret) == 0) {
            Mc_unmount(Ret);
          }
          p->Menu_no = 0;
        } else {
          Shi_menu_ud_sel(&p->Menu_no, 1, 3);
        }
        if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
          OSTicksToCalendarTime(OSGetTime(), &Td);
          sprintf(Card_name, "%04d_%02d_%02d_%02d_%02d_%02d", Td.year, Td.mon + 1, Td.mday, Td.hour, Td.min, Td.sec);
          p->Dialog = 0;
          p->Cursor = 0;
          p->Step = 0;
          p->File_num = 0;
          p->Block_num = 0;
          p->Sel_flg &= ~2;
        }
      }
    }
    Shi_menu_print((struct SHI_WORK *)p);
    break;
  case 0xF0:
    if (Mc_mount_ck(0) == 0) {
      Mc_unmount(0);
    }
    if (Mc_mount_ck(1) == 0) {
      Mc_unmount(1);
    }
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

/* Counts the debug save files on the memory cards. */
long Card_file_count(CARDStat *pStat) {
  long Ret;
  CARDStat *p;
  long i;
  long wait;
  long chan;
  long n;

  Mc_init(1);
  for (chan = 0; chan < 2; chan++) {
    wait = 30;
    while (--wait > 0) {
      if (Mc_main_probe(chan) == 0) {
        break;
      }
      VIWaitForRetrace();
    }
    if (Mc_insert_ck(chan)) {
      continue;
    }
    if (Mc_main_mount(chan)) {
      continue;
    }
    if (Mc_main_check(chan)) {
      continue;
    }
    p = pStat;
    n = 0;
    for (i = 0; i < 0x7F; i++) {
      while ((Ret = CARDGetStatus(chan, i, p)) == -1) {
      }
      if (Ret == 0 && strstr(p->fileName, "BIO3_")) {
        p++;
        n++;
      }
    }
    for (i = 0; i < n; i++) {
    }
    Mc_unmount(chan);
    if (n) {
      return n;
    }
  }
  return n;
}

MC_INFO Card_save_info = {
  "BIOHAZARD 3 -LAST ESCAPE-",
  "\x83\x54\x83\x6F\x83\x43\x83\x6F\x83\x8B\x20\x83\x7A\x83\x89\x81\x5B",
  "BIOHAZARD 3 for GameCube Ver. 0.0  (C)2002 CAPCOM",
};

char Card_save_prefix[] = "BIO3_TEST_";

/* Writes the debug save file to the first memory card that takes it. */
long Card_debug_save(void) {
  long Ret;
  ulong Size;
  long New;
  long wait;
  uchar *pSrc;
  char *pBuf;
  long chan;
  long Err;

  Mc_init(1);
  if (Sys_work.Test_work[2] > 0xF) {
    Sys_work.Test_work[2] = 0;
  }
  sprintf(Card_save_name, "%s%02d%02d%02d", Card_save_prefix, Sys_work.Test_work[2], G.Stage_no, G.Room_no);
  pSrc = G.Card_head;
  Size = ((uchar *)&G + 0x7F00) - pSrc;
  for (chan = 0; chan < 2; chan++) {
    wait = 30;
    while (--wait > 0) {
      if (Mc_main_probe(chan) == 0) {
        break;
      }
      VIWaitForRetrace();
    }
    if (Mc_insert_ck(chan)) {
      continue;
    }
    if (Mc_main_mount(chan)) {
      continue;
    }
    if (Mc_main_check(chan)) {
      continue;
    }
    Ret = Mc_main_open(chan, Card_save_name, 1);
    if (Ret != 0) {
      if (Ret != 0x23) {
        continue;
      }
      New = 1;
    } else {
      New = 0;
    }
    if (New) {
      Mc_space_ck(chan, 1);
      if (Mc_get_error(chan)) {
        switch (Mc_get_error(chan)) {
        case 1:
          Mc_broken_ck(chan);
          break;
        case 0x11:
        case 0x12:
          break;
        }
        continue;
      }
      if (Mc_main_create(chan, Card_save_name, 1)) {
        Mc_unmount(chan);
        continue;
      }
    }
    pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(chan));
    if (pBuf == 0) {
      Mc_close(chan);
      Mc_unmount(chan);
      continue;
    }
    Save_push();
    memset(pBuf, 0, Mc_get_sector_size(chan));
    Mc_save_icon_load(&Card_save_info, 0x10);
    Ret = Mc_head_make(&Card_save_info, pBuf, 0x1600, 0);
    Mc_tpl_free();
    if (Ret) {
      Mc_close(chan);
      Mc_unmount(chan);
      Sys_heap_free(&Sys_heap, pBuf);
      continue;
    }
    Mc_stat_icon_set(chan, &Card_save_info);
    memcpy(pBuf + 0x1600, pSrc, Size);
    *(ulong *)(pBuf + 0x1FFC) = Mc_sum(pBuf, Mc_get_sector_size(chan) - 4);
    DCStoreRange(pBuf, Mc_get_sector_size(chan));
    Mc_main_write((long)chan, (long)pBuf, 1, 0);
    if (Mc_get_error(chan)) {
      Mc_close(chan);
      Mc_unmount(chan);
      Sys_heap_free(&Sys_heap, pBuf);
      continue;
    }
    Err = 0;
    wait = 600;
    while ((Ret = Mc_main_write_wait(chan, pBuf, 1, 0)) != 0) {
      if (Ret == 0x16) {
        Mc_xfer_bytes(chan, 0);
        if (--wait <= 0) {
          Err = 1;
          break;
        }
      } else {
        Err = 1;
        break;
      }
      VIWaitForRetrace();
    }
    Sys_heap_free(&Sys_heap, pBuf);
    if (Err) {
      Mc_close(chan);
      Mc_unmount(chan);
      continue;
    }
    Mc_xfer_bytes(chan, 0);
    Mc_set_status(chan);
    Mc_close(chan);
    Mc_unmount(chan);
    if (Mc_get_error(chan) == 0) {
      return 0;
    }
  }
  return 1;
}

ulong Tmd_swap(ulong pTmd) {
  void *pN;
  SHI_TMD_HEAD *pHdr;
  void *pV;
  ulong *pP;
  ulong *pIdx;
  ulong *pQ;
  ulong j;
  ulong Vmin;
  SHI_SV *pSN;
  ulong *pS;
  SHI_SV *pSV;
  ulong m;
  ulong nV;
  SHI_TMD_OBJ *pObj;
  ulong Top;
  ulong Nmin;
  ulong nN;
  SHI_V16 *p16;
  ulong New;
  SHI_V12 *p12;
  ulong i;
  long k;
  ulong n[4];
  ulong Seen[4][0x100];

  if (pTmd == 0) {
    return 0;
  }
  pHdr = (SHI_TMD_HEAD *)pTmd;
  pHdr->Size = Swap32(pHdr->Size);
  pHdr->nObj = Swap32(pHdr->nObj);
  pObj = (SHI_TMD_OBJ *)(pHdr + 1);
  Top = (ulong)pObj;
  n[0] = n[1] = n[2] = n[3] = 0;
  pP = &Seen[0][n[0]];
  pQ = Seen[0];
  for (i = 0; i < pHdr->nObj; i++) {
    pIdx = pP;
    pObj->pVert = (void *)(Top + Swap32((ulong)pObj->pVert));
    pObj->pNormal = (void *)(Top + Swap32((ulong)pObj->pNormal));
    pObj->nVert = Swap32(pObj->nVert);
    pObj->pTri = (void *)(Top + Swap32((ulong)pObj->pTri));
    pObj->pQuad = (void *)(Top + Swap32((ulong)pObj->pQuad));
    pObj->nTri = Swap16(pObj->nTri);
    pObj->nQuad = Swap16(pObj->nQuad);
    pV = pObj->pVert;
    pS = Seen[0];
    New = 1;
    for (j = 0; j < n[0]; j++) {
      if (pS[j] == (ulong)pV) {
        New = 0;
        break;
      }
    }
    if (New) {
      *pP++ = (ulong)pV;
      n[0]++;
    }
    pN = pObj->pNormal;
    New = 1;
    for (j = 0; j < n[1]; j++) {
      if ((pS + 0x100)[j] == (ulong)pN) {
        New = 0;
        break;
      }
    }
    if (New) {
      pIdx[0x100] = (ulong)pN;
      n[1]++;
    }
    if (pObj->nTri != 0) {
      p12 = pObj->pTri;
      New = 1;
      for (j = 0; j < n[2]; j++) {
        if ((pS + 0x200)[j] == (ulong)p12) {
          New = 0;
          break;
        }
      }
      if (New) {
        for (k = 0; k < pObj->nTri; k++) {
          p12->v[1] = Swap16(p12->v[1]);
          p12++;
        }
        pIdx[0x200] = (ulong)pObj->pTri;
        n[2]++;
      }
    }
    if (pObj->nQuad != 0) {
      p16 = pObj->pQuad;
      New = 1;
      for (j = 0; j < n[3]; j++) {
        if ((pS + 0x300)[j] == (ulong)p16) {
          New = 0;
          break;
        }
      }
      if (New) {
        for (k = 0; k < pObj->nQuad; k++) {
          p16->v[1] = Swap16(p16->v[1]);
          p16->v[3] = Swap16(p16->v[3]);
          p16++;
        }
        pQ[0x300] = (ulong)pObj->pQuad;
        pQ++;
        n[3]++;
      }
    }
    pObj++;
  }
  pIdx = Seen[0];
  Vmin = 0xFFFFFFFF;
  for (j = 0; j < n[0]; j++) {
    if (pIdx[j] < Vmin) {
      Vmin = pIdx[j];
    }
  }
  Nmin = 0xFFFFFFFF;
  for (j = 0; j < n[1]; j++) {
    if (pIdx[j + 0x100] < Nmin) {
      Nmin = pIdx[j + 0x100];
    }
  }
  nV = (Nmin - Vmin) / 8;
  nN = (pHdr->Size - (Nmin - (ulong)pHdr)) / 8;
  pSV = (SHI_SV *)Vmin;
  pSN = (SHI_SV *)Nmin;
  for (m = 0; m < nV; m++) {
    pSV->v[0] = Get_le16(&pSV->v[0]);
    pSV->v[1] = Get_le16(&pSV->v[1]);
    pSV->v[2] = Get_le16(&pSV->v[2]);
    pSV->v[3] = Get_le16(&pSV->v[3]);
    pSV++;
  }
  for (j = 0; j < nN; j++) {
    pSN->v[0] = Get_le16(&pSN->v[0]);
    pSN->v[1] = Get_le16(&pSN->v[1]);
    pSN->v[2] = Get_le16(&pSN->v[2]);
    pSN->v[3] = Get_le16(&pSN->v[3]);
    pSN++;
  }
  return pHdr->Size;
}
