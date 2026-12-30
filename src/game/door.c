#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "byteorder.h"
#include "debug_print.h"

/* Door transitions: a task with a step routine per stage; the door script moves the door models. */

#include "gte_types.h"
#include "game_work.h"
#include "sys_flg.h"
#include "sce.h"
#include "door.h"
#include "libgte.h"
#include "main.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "shi_tsk.h"
#include "sub.h"
#include "tmd.h"
#include "game_data.h"
#include "sound.h"
#include "joint.h"
#include "snd_sub.h"
#include "snd_emu.h"
#include "gxt.h"
#include "md_sub.h"
#include "SND.h"
#include "sce0.h"
#include "select.h"

#define DOOR_A2_FADE_DOOR 0x10
#define DOOR_A2_FADE_OFF 0x20
#define DOOR_A2_BRIGHT 0x40
#define DOOR_A2_PARENT 0x100
#define DOOR_A2_PARENT_NO 0xf
#define DOOR_A2_TIMED 0x800
#define DOOR_A2_BLINK 0x1000
#define DOOR_A2_EXIT_SE 0x2000
#define DOOR_A2_SLOW 0x4000


typedef struct DOOR {
  ulong pTim;             /* 0x000 */
  ulong pTmd;             /* 0x004 */
  ulong pBuf;             /* 0x008 */
  ulong ndiv;             /* 0x00C */
  ulong pih;              /* 0x010 */
  ulong piv;              /* 0x014 */
  uchar pad18[0x226 - 0x18];
  ushort Ctr2;            /* 0x226 */
  uchar pad228[0x240 - 0x228];
  ushort Sound_flg;       /* 0x240 */
  uchar pad242[2];
} DOOR;

/* What the door models are drawn with. */
typedef struct DOOR_DRAW {
  ulong pTmd;             /* 0x00 */
  ulong Poly_rgb;         /* 0x04 */
  ulong unk8[4];          /* 0x08 */
} DOOR_DRAW;

typedef struct DOOR_INFO {
  ushort Size;    /* door??.do2 sound part: 0x10 + VH + VB bytes */
  ushort Mdl_size; /* model part after the padded sound part, loaded at BG_ADR + 0x19ec */
  ushort unk4;    /* always 0 */
  ushort Sectors; /* Size in 2048-byte sectors, rounded up */
  ushort unk8;
  ushort unkA;    /* always 0 */
} DOOR_INFO;

extern char ascii_tbl[];          /* "0123456789ABCDEF" */

void Door_init(void);
void Door_move(void);
void Door_exit(void);
void Door_scheduler_main(void);
void Door_Trans(void);
void Door_attr_ck(DOOR_WORK *pDw, ulong *pPacket, DOOR_DRAW *pDraw);
void Door_key_ck(void);

DOOR_INFO Door_info_tbl[78] = {
  {16896, 0x8ef4, 0x0000, 9, 0x3c15, 0x0000},
  {12832, 0x9338, 0x0000, 7, 0x4de1, 0x0000},
  {16256, 0x8dbc, 0x0000, 8, 0x28de, 0x0000},
  {16256, 0x8dbc, 0x0000, 8, 0x288f, 0x0000},
  {16256, 0x8f80, 0x0000, 8, 0x2809, 0x0000},
  {16656, 0x9338, 0x0000, 9, 0x4933, 0x0000},
  {16256, 0x9354, 0x0000, 8, 0x2803, 0x0000},
  {20976, 0x9368, 0x0000, 11, 0x6ea5, 0x0000},
  {16256, 0x8dbc, 0x0000, 8, 0x2873, 0x0000},
  {15696, 0x8e2c, 0x0000, 8, 0x2814, 0x0000},
  {7904, 0x8b94, 0x0000, 4, 0x252f, 0x0000},
  {18992, 0x8e34, 0x0000, 10, 0x0c9b, 0x0000},
  {16448, 0x880c, 0x0000, 9, 0x3734, 0x0000},
  {16448, 0x8828, 0x0000, 9, 0x37f8, 0x0000},
  {19584, 0x8eac, 0x0000, 10, 0x6cf8, 0x0000},
  {20928, 0x8f64, 0x0000, 11, 0x5da1, 0x0000},
  {16656, 0x8c18, 0x0000, 9, 0x49f9, 0x0000},
  {18960, 0x9658, 0x0000, 10, 0x57dd, 0x0000},
  {18672, 0xaac8, 0x0000, 10, 0x1f13, 0x0000},
  {18624, 0x8e08, 0x0000, 10, 0x1480, 0x0000},
  {20080, 0xbfa0, 0x0000, 10, 0x2e18, 0x0000},
  {20160, 0x9544, 0x0000, 10, 0x1229, 0x0000},
  {16656, 0x87b0, 0x0000, 9, 0x49a2, 0x0000},
  {18352, 0x97c8, 0x0000, 9, 0x7871, 0x0000},
  {15696, 0x89c0, 0x0000, 8, 0x2844, 0x0000},
  {20976, 0x8dbc, 0x0000, 11, 0x6ef2, 0x0000},
  {17104, 0x8de4, 0x0000, 9, 0x690d, 0x0000},
  {17104, 0x8bf8, 0x0000, 9, 0x693f, 0x0000},
  {20368, 0x9a64, 0x0000, 10, 0x6c06, 0x0000},
  {15184, 0x94bc, 0x0000, 8, 0x22ff, 0x0000},
  {15184, 0x94bc, 0x0000, 8, 0x22c1, 0x0000},
  {20096, 0xa798, 0x0000, 10, 0x376e, 0x0000},
  {16656, 0x9338, 0x0000, 9, 0x4997, 0x0000},
  {17104, 0x8d3c, 0x0000, 9, 0x691c, 0x0000},
  {20784, 0x95e8, 0x0000, 11, 0x7d81, 0x0000},
  {16256, 0x92b8, 0x0000, 8, 0x28a9, 0x0000},
  {18352, 0x9684, 0x0000, 9, 0x78e3, 0x0000},
  {19856, 0x84b8, 0x0000, 10, 0x4db3, 0x0000},
  {8016, 0x9f90, 0x0000, 4, 0x0038, 0x0000},
  {5584, 0x8ba4, 0x0000, 3, 0x6089, 0x0000},
  {16256, 0x8d3c, 0x0000, 8, 0x2870, 0x0000},
  {11712, 0x8de8, 0x0000, 6, 0x61a0, 0x0000},
  {18352, 0x8f08, 0x0000, 9, 0x785a, 0x0000},
  {17296, 0x95a8, 0x0000, 9, 0x4120, 0x0000},
  {16656, 0x875c, 0x0000, 9, 0x49c3, 0x0000},
  {15584, 0x8ba4, 0x0000, 8, 0x2cbe, 0x0000},
  {16320, 0xa51c, 0x0000, 8, 0x4769, 0x0000},
  {13280, 0x9418, 0x0000, 7, 0x3aa6, 0x0000},
  {18704, 0x9234, 0x0000, 10, 0x1c9f, 0x0000},
  {5584, 0x8ba4, 0x0000, 3, 0x6098, 0x0000},
  {16256, 0x8f3c, 0x0000, 8, 0x28e5, 0x0000},
  {16656, 0x915c, 0x0000, 9, 0x497a, 0x0000},
  {16256, 0x9324, 0x0000, 8, 0x2899, 0x0000},
  {18352, 0x9840, 0x0000, 9, 0x785f, 0x0000},
  {8016, 0x9f90, 0x0000, 4, 0x00fd, 0x0000},
  {18352, 0x97c8, 0x0000, 9, 0x7892, 0x0000},
  {20784, 0x9324, 0x0000, 11, 0x7d81, 0x0000},
  {18352, 0x96dc, 0x0000, 9, 0x78ea, 0x0000},
  {19776, 0xa0bc, 0x0000, 10, 0x2c41, 0x0000},
  {18976, 0xbf54, 0x0000, 10, 0x374e, 0x0000},
  {19776, 0xb454, 0x0000, 10, 0x2c69, 0x0000},
  {16656, 0x8e28, 0x0000, 9, 0x49aa, 0x0000},
  {17424, 0x9684, 0x0000, 9, 0x7673, 0x0000},
  {18704, 0x9684, 0x0000, 10, 0x2873, 0x0000},
  {18016, 0x9684, 0x0000, 9, 0x0773, 0x0000},
  {18880, 0x9684, 0x0000, 10, 0x0f73, 0x0000},
  {17568, 0x9684, 0x0000, 9, 0x0f73, 0x0000},
  {18880, 0x93a4, 0x0000, 10, 0x5a53, 0x0000},
  {15584, 0xaf24, 0x0000, 8, 0x2c0d, 0x0000},
  {20976, 0x8dbc, 0x0000, 11, 0x6e49, 0x0000},
  {19648, 0x9398, 0x0000, 10, 0x23b6, 0x0000},
  {18992, 0x8c58, 0x0000, 10, 0x0ca2, 0x0000},
  {15152, 0x8d48, 0x0000, 8, 0x203d, 0x0000},
  {16000, 0x8d4c, 0x0000, 8, 0x0b65, 0x0000},
  {18272, 0x8d48, 0x0000, 9, 0x3f3d, 0x0000},
  {20320, 0x8d4c, 0x0000, 10, 0x6965, 0x0000},
  {19856, 0x84b8, 0x0000, 10, 0x4db3, 0x0000},
  {20096, 0xa798, 0x0000, 10, 0x376e, 0x0000},
};
MATRIX D_LIGHTMATRIX = {{{0x190, 0x320, -0x1f4}, {-0x708, -0x3e8, -0xa8c}, {0xdac, 0x1a2c, 0x4b0}}, {0, 0, 0}};
MATRIX D_COLORMATRIX = {{{0x640, 0x640, 0x640}, {0x640, 0x640, 0x640}, {0x640, 0x640, 0x640}}, {0, 0, 0}};
char Door_file_name[32] = "bio19/data/door/door00.do2";
void (*Door_step_tbl[4])(void) = {Door_init, Door_move, Door_exit, 0};

DOOR *pDoor;
static long Door_busy;
static long Door_work_size;
DOOR_WORK *pDwork[10];

void Door_main(void) {
  uchar Ctr;

  for (Ctr = 0; Door_step_tbl[Ctr]; Ctr++) {
    Door_step_tbl[Ctr]();
  }
}

void Door_init(void) {
  uchar Ctr;
  SCE_TASK *pSce;
  GAME_WORK *pG;
  long W;
  long H;

  pG = &G;
  DPRINTF("door_init\n", pG);
  Door_busy = 1;
  Door_key_ck();
  G.System_flg |= SYS_DOOR_DEMO;
  Door_work_size = sizeof(DOOR) + sizeof(DOOR_WORK) * 10;
  pDoor = (DOOR *)((uchar *)(WORK_TOP - 0x40000) - 0x1e00 - Door_work_size);
  for (Ctr = 0; Ctr < 10; Ctr++) {
    pDwork[Ctr] = (DOOR_WORK *)((uchar *)(WORK_TOP - 0x40000) - 0x1bbc - Door_work_size + Ctr * sizeof(DOOR_WORK));
    Memclr(pDwork[Ctr], sizeof(DOOR_WORK));
  }
  *(ulong *)(BG_ADR + 0x19f0) = (ulong)(BG_ADR + Get_le32(BG_ADR + 0x19f0) + 0x19ec);
  *(ulong *)(BG_ADR + 0x19ec) = (ulong)(BG_ADR + Get_le32(BG_ADR + 0x19ec) + 0x19ec);
  pDoor->pTim = *(ulong *)(BG_ADR + 0x19f0);
  *(ushort *)&G.Ctpage = Swap16(0x1f15);
  Gxt_tpage_pos_get(G.Ctpage, &W, &H);
  Gxt_vram_load_ofs(pDoor->pTim, 0, 0, W, H, 1, 1, G.Cclut << 6);
  DPRINTF("tim set ok\n");
  Mapping_tim((uchar *)pDoor->pTim);
  DPRINTF("MD_InitConversion ok\n");
  pDoor->pTmd = *(ulong *)(BG_ADR + 0x19ec);
  Tmd_swap(pDoor->pTmd);
  if (G.pSce_aot_on->Dtex_type != 0x1f && G.pSce_aot_on->Dtex_type != 0x4d) {
    Mapping_tmd(pDoor->pTmd, 0x15, 0x1f);
  } else {
    Mapping_tmd(pDoor->pTmd, 0, 0);
  }
  DPRINTF("mapping_md ok\n");
  pDoor->pTmd += 8;
  Door_busy = 0;
  pDoor->ndiv = 3;
  pDoor->pih = 320;
  pDoor->piv = 240;
  for (Ctr = SCE_TASK_DOOR; Ctr < SCE_TASK_MAX; Ctr++) {
    pSce = &Sce.Sce_task[Ctr];
    pSce->Task_level = Ctr;
    pSce->Status = 0;
    pSce->Sub_ctr = 0;
    pSce->Ifel_ctr[0] = -1;
    pSce->Loop_ctr[0] = -1;
  }
  Sce.pCScd = BG_ADR + 0x19f4;
  Event_init(&Sce.Sce_task[SCE_TASK_DOOR], 0);
  Memclr(&Sce.Camera, sizeof(ROOM_CUT));
  Sce.Camera.ViewR = 0x912d;
  Sce.Camera.View_p[0] = 11500;
  Sce.Camera.View_p[1] = -900;
  Sce.Camera.View_r[0] = 0;
  Sce.Camera.View_r[1] = -200;
  SetGeomScreen(Sce.Camera.ViewR >> 7);
  Camera_fov_set(0, Sce.Camera.ViewR);
  Set_view(Sce.Camera.View_p, Sce.Camera.View_r);
  Camera_pos_set(0, Sce.Camera.View_p, Sce.Camera.View_r);
  Bg_set_mode(1, 0);
  for (Ctr = 0; Ctr < 4; Ctr++) {
    Fade_off(Ctr);
  }
  G.DSce_work[0] = G.pSce_aot_on->Door_type & ~0x80;
  G.DSce_work[1] = 1;
  G.DSce_work[2] = G.pSce_aot_on->Door_type & 0x80;
  G.DSce_work[3] = G.pSce_aot_on->Dtex_type;
  pDoor->Sound_flg = 0;
  pDoor->Ctr2 = 0;
}

void Door_move(void) {
  DPRINTF("door_move\n");
  while (G.System_flg & SYS_DOOR_FADE) {
    Task_sleep(1);
  }
  if (!(pDwork[0]->Attribute2 & DOOR_A2_SLOW)) {
    Main.Vloop = 1;
  }
  while (Sce.Sce_task[SCE_TASK_DOOR].Status) {
    if (!(G.Status_flg & STAT_DOOR_LOAD)) {
      G.DSce_work[1] = 0;
    }
    Door_scheduler_main();
    Door_Trans();
    switch (G.DSce_work[3]) {
      case 0x48:
        if (pDoor->Ctr2 > 50) {
          pDoor->Ctr2 < 150;
        }
        break;
      case 0x49:
        break;
      case 0x4a:
        if (pDoor->Ctr2 > 60) {
          pDoor->Ctr2 < 180;
        }
        break;
    }
    pDoor->Ctr2++;
    Task_sleep(1);
  }
}

void Door_scheduler_main(void) {
  SCE_TASK *pSce;
  ulong Level;
  ulong D0;

  Sce.Type = SCE_TYPE_DOOR;
  Sce.pCScd = BG_ADR + 0x19f4;
  for (Level = SCE_TASK_DOOR; Level < SCE_TASK_MAX; Level++) {
    pSce = &Sce.Sce_task[Level];
    if (!pSce->Status) {
      continue;
    }
  loop:
    D0 = Sce_jmp_tbl[*pSce->Data](pSce);
    if (D0 == 1) {
      goto loop;
    }
    if (D0 != 2 && pSce->Ifel_ctr[pSce->Sub_ctr] >= 0) {
      pSce->Data = (uchar *)*--pSce->pS_SP;
      pSce->Ifel_ctr[pSce->Sub_ctr]--;
      goto loop;
    }
  }
}

void Door_Trans(void) {
  DOOR_WORK *pCdwork;
  MATRIX *pM2;
  MATRIX *pM1;
  MATRIX *pM0;
  ulong Ctr = 0;
  ulong pBuf;
  MATRIX Temp_matrix;
  DOOR_DRAW Draw;

  Sys_work.Draw_flg |= 8;
  if (!G.Cbuf_id) {
    pBuf = pDoor->pTim;
  } else {
    pBuf = pDoor->pTim + 0x5000;
  }
  pDoor->pBuf = pBuf;
  pCdwork = pDwork[0];
  do {
    if (pCdwork->Be_flg) {
      RotMatrix(&pCdwork->Cdir, &pCdwork->M);
      if (pCdwork->Attribute2 & DOOR_A2_BRIGHT) {
        SetBackColor(0x88, 0x88, 0x88);
        Light_mtx_back_set(&LIGHTMATRIX, 0x88, 0x88, 0x88);
        Ambient_scale_set(0xcc, 0xcc, 0xcc);
      } else {
        SetBackColor(0x40, 0x40, 0x40);
        Light_mtx_back_set(&LIGHTMATRIX, 0x40, 0x40, 0x40);
        Ambient_scale_set(0x66, 0x66, 0x66);
      }
      SetColorMatrix(&D_COLORMATRIX);
      pM0 = &D_LIGHTMATRIX;
      gte_SetRotMatrix(pM0);
      pM1 = &pCdwork->Workm;
      gte_ldclmv(pM1);
      gte_rtir();
      pM2 = &Temp_matrix;
      gte_stclmv(pM2);
      gte_ldclmv((MATRIX *)((char *)pM1 + 2));
      gte_rtir();
      gte_stclmv((MATRIX *)((char *)pM2 + 2));
      gte_ldclmv((MATRIX *)((char *)pM1 + 4));
      gte_rtir();
      gte_stclmv((MATRIX *)((char *)pM2 + 4));
      gte_SetLightMatrix(pM2);
      Light_mtx_set(255 - Ctr, &D_LIGHTMATRIX, &D_COLORMATRIX);
      if (pCdwork->Attribute2 & DOOR_A2_BLINK) {
        pCdwork->Fade_ctr += 8;
        pCdwork->Fade_ctr &= 0x1ff;
        if (pCdwork->Fade_ctr & 0x100) {
          pCdwork->Fade_lv = 0x100 - (pCdwork->Fade_ctr & 0xff);
        } else {
          pCdwork->Fade_lv = pCdwork->Fade_ctr & 0xff;
        }
        pCdwork->Poly_rgb = pCdwork->Fade_lv | (pCdwork->Fade_lv << 16 | pCdwork->Fade_lv << 8);
      }
      pM0 = pCdwork->pSuper;
      gte_SetRotMatrix(pM0);
      pM2 = &pCdwork->M;
      gte_ldclmv(pM2);
      gte_rtir();
      gte_stclmv(pM1);
      gte_ldclmv((MATRIX *)((char *)pM2 + 2));
      gte_rtir();
      gte_stclmv((MATRIX *)((char *)pM1 + 2));
      gte_ldclmv((MATRIX *)((char *)pM2 + 4));
      gte_rtir();
      gte_stclmv((MATRIX *)((char *)pM1 + 4));
      gte_SetTransMatrix(pM0);
      gte_ldlv0((VECTOR *)pM2->t);
      gte_rt();
      gte_stlvl(pM1->t);
      SetRotMatrix(&pCdwork->Workm);
      SetTransMatrix(&pCdwork->Workm);
      Draw.pTmd = pCdwork->pTmd;
      Draw.Poly_rgb = pCdwork->Poly_rgb;
      Door_attr_ck(pCdwork, (ulong *)pCdwork->pPacket + G.Cbuf_id * 10, &Draw);
    }
    pCdwork++;
    Ctr++;
  } while (Ctr < 10);
}

void Door_attr_ck(DOOR_WORK *pDw, ulong *pPacket, DOOR_DRAW *pDraw) {
  long long a = a, b = b, c = c, d = d, e = e, f = f;

  if ((pDw->Attribute2 & DOOR_A2_TIMED) && pDoor->Ctr2 - 100 == pDw->Type) {
    if ((pDw->Attribute2 & 0x30) == 0x30) {
      pDw->Attribute2 &= 0xffdf;
    } else {
      pDw->Attribute2 |= DOOR_A2_FADE_DOOR;
    }
  }
  pPacket = pPacket;
  pDraw = pDraw;
}

void Door_exit(void) {
  DPRINTF("door_exit\n");
  while (Fade_status(0)) {
    Task_sleep(1);
  }
  Fade_set(0, 1, 2, 2, 0, 0xffffff, 16);
  if (pDoor->Sound_flg) {
    Snd_se_stad(0x401, 0, 0, 0);
  }
  if (G.Stage_no == 3 && G.Room_no == 0x17 && G.Cut_no == 6) {
    Task_sleep(20);
  } else if (G.Stage_no == 4 && G.Room_no == 8 && G.Cut_no == 3) {
    Task_sleep(70);
  } else if (G.Stage_no == 2 && G.Room_no == 0xd && G.Cut_no == 0) {
    Task_sleep(50);
  } else {
    Task_sleep(13);
  }
  Main.Vloop = 2;
  G.System_flg &= ~SYS_DOOR_DEMO;
  Task_exit();
}

void Door_key_ck(void) {}

ulong Door_model_set(SCE_TASK *pSce) {
  DOOR_WORK *A0;
  uchar *pData;
  ulong D1;
  ulong pTmd;

  pData = pSce->Data;
  A0 = pDwork[pData[1]];
  A0->Id = pData[2];
  A0->Type = pData[3];
  A0->Be_flg = pData[4];
  A0->Model_no = pData[5];
  D1 = A0->Attribute2 = (ushort)Get_le16(pData + 6);
  A0->Attribute = (short)Get_le16(pData + 8);
  A0->M.t[0] = (short)Get_le16(pData + 10);
  A0->M.t[1] = (short)Get_le16(pData + 12);
  A0->M.t[2] = (short)Get_le16(pData + 14);
  A0->Cdir.vx = Get_le16(pData + 16);
  A0->Cdir.vy = Get_le16(pData + 18);
  A0->Cdir.vz = Get_le16(pData + 20);
  if (D1 & DOOR_A2_PARENT) {
    A0->pSuper = &pDwork[D1 & DOOR_A2_PARENT_NO]->Workm;
  } else {
    A0->pSuper = &IDMATRIX;
  }
  if (D1 & DOOR_A2_EXIT_SE) {
    pDoor->Sound_flg = 1;
  }
  pSce->Data = pData + 22;
  pTmd = (ulong)((ulong *)pDoor->pTmd + A0->Model_no * 6);
  A0->pTmd = pTmd;
  A0->Poly_rgb = RGB24(128, 128, 128);
  pDoor->pTim = fn_800C129C(&A0->Attribute, pDoor->pTim);
  return 1;
}

void Door_snd_load(void) {
  ulong Dtype;
  ulong Size;
  DOOR_INFO *pInfo;
  uchar *pAdr;

  Dtype = G.pSce_aot_on->Dtex_type;
  G.Status_flg |= STAT_DOOR_LOAD;
  pInfo = &Door_info_tbl[G.pSce_aot_on->Dtex_type];
  Size = pInfo->Size;
  Size = (Size + 0x7ff) & ~0x7ff;
  pAdr = BG_ADR + 0x19ec - Size;
  Door_file_name[20] = ascii_tbl[Dtype >> 4];
  Door_file_name[21] = ascii_tbl[Dtype & 0xf];
  if (File_load(Door_file_name, pAdr) <= 0) {
    Door_file_name[20] = Door_file_name[21] = '0';
    File_load(Door_file_name, pAdr);
  }
  Mem_copy(WORK_TOP + 0x1700, pAdr, Get_le32(pAdr + 0x14) + 0x10);
  DPRINTF("vh copy %x %x %x  %x %x %x\n", WORK_TOP, Get_le32(pAdr + 0x14), pAdr);
  SpuSetTransferMode(0);
  SndSetLoadNo(SND_LOAD_DOOR, Dtype);
  Snd_vh_set(SND_LOAD_DOOR, (ulong *)(WORK_TOP + 0x1700));
  Snd.Vb[4].Id = 4;
  Snd.Vb[4].p = Spu_ram + 0xf0000 + 0x7140;
  SpuSetTransferStartAddr(Snd.Vb[4].p);
  Task_sleep(5);
  G.Status_flg &= ~STAT_DOOR_LOAD;
}
