#include "types.h"
#include "main_work.h"
#include "system.h"
#include "debug_print.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "pad_key.h"
#include "snd_work.h"
#include "game_data.h"
#include "screens.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "sound.h"
#include "joint.h"
#include "main.h"
#include "SND.h"
#include "pad.h"
#include "monitor.h"
#include "shi_tsk.h"
#include "msl_func.h"
#include "tmd.h"
#include "gxt.h"
#include "byteorder.h"
#include "md_sub.h"
#include "tera.h"
#include "sub_limb.h"
#include "pl_wep.h"
#include "select.h"

/* Mercenaries character select. */

typedef struct SEL_LIGHT {
  ulong Rtn;                /* 0x0: Sel_light_tbl index */
  uchar On;                 /* 0x4 */
  uchar r;                  /* 0x5 */
  uchar g;                  /* 0x6 */
  uchar b;                  /* 0x7 */
  short x;                  /* 0x8 */
  short y;                  /* 0xA */
  short z;                  /* 0xC */
  ushort Dist;              /* 0xE */
} SEL_LIGHT;

/* The four model lights follow the camera as their own object (Sel_light). */
typedef struct SEL_CAMERA {
  long unk0;                /* 0x00 */
  long Vp[4];               /* 0x04 */
  long Vr[4];               /* 0x14 */
} SEL_CAMERA;

typedef struct SEL_LIGHTS {
  SEL_LIGHT Light[4];       /* 0x00 */
  uchar unk40[4];           /* 0x40 */
} SEL_LIGHTS;

typedef struct SEL_COL {
  uchar r;                  /* 0x0 */
  uchar g;                  /* 0x1 */
  uchar b;                  /* 0x2 */
  uchar pad;                /* 0x3 */
} SEL_COL;

typedef struct SEL_WORK {
  uchar Routine;            /* 0x000: Sel_rtn_tbl index */
  uchar unk1;               /* 0x001 */
  uchar Text_rtn;           /* 0x002 */
  uchar unk3;               /* 0x003 */
  uchar Spr[0x780];         /* 0x004: not used, the sprites are in Sel_spr */
  char Cursor;              /* 0x784: the selected character */
  uchar Blink;              /* 0x785 */
  uchar Blink_dir;          /* 0x786 */
  uchar Lock;               /* 0x787: 1 while the models turn, no input */
  ulong pFree;              /* 0x788: next free byte of the work buffer */
  uchar Vloop_bak;          /* 0x78C: copied to Main.Vloop on exit */
  uchar pad78D[3];          /* 0x78D */
} SEL_WORK;

/* A profile letter sprite. */
typedef struct SEL_CHR {
  ushort X;                 /* 0x0 */
  ushort Y;                 /* 0x2 */
  ushort W;                 /* 0x4 */
  ushort H;                 /* 0x6 */
  uchar U;                  /* 0x8 */
  uchar V;                  /* 0x9 */
  ushort Clut;              /* 0xA */
  uchar c0;                 /* 0xC */
  uchar c1;                 /* 0xD */
  uchar Col;                /* 0xE */
  uchar On;                 /* 0xF */
} SEL_CHR;

/* The profile text. */
typedef struct SEL_TEXT {
  uchar Col;                /* 0x000 */
  uchar Line;               /* 0x001 */
  uchar pad2;               /* 0x002 */
  uchar Blink;              /* 0x003 */
  uchar Chr[7][20];         /* 0x004 */
  uchar Attr[7][20];        /* 0x090 */
  uchar Wait;               /* 0x11C */
  uchar Color;              /* 0x11D */
  uchar pad11E[2];          /* 0x11E */
  uchar *pSrc;              /* 0x120 */
  uchar *pCur;              /* 0x124 */
  SEL_CHR Spr[141];         /* 0x128 */
  DR_MODE Dm[2][8];         /* 0x9F8: [frame buffer] */
  SPRT Sp[2][141];          /* 0xAB8: [frame buffer] */
} SEL_TEXT;

void Sel_main(void);
void Sel_move(void);
void Sel_init(void);
void Sel_light_move(ENEMY_WORK *pEm);
void Sel_light0(ENEMY_WORK *pEm, SEL_LIGHT *pL);
void Sel_light1(ENEMY_WORK *pEm, SEL_LIGHT *pL);
void Sel_light2(ENEMY_WORK *pEm, SEL_LIGHT *pL);
void Sel_light3(ENEMY_WORK *pEm, SEL_LIGHT *pL);
void Sel_light_init(ENEMY_WORK *pEm);
void Sel_light_set(VECTOR *pPos, ENEMY_WORK *pEm);
void Sel_light_mtx_set(ulong No, VECTOR *pV, SEL_COL *pCol);
void Sel_camera_init(void);
void Sel_anim(void);
void Sel_fade_in(void);
void Sel_fade_out(void);
void Sel_select(void);
void Sel_decide(void);
void Sel_exit(void);
void Sel_model_set(void);
void Sel_turn(void);
ulong Sel_model_load(ENEMY_WORK *pEm, ulong Tc, ulong pBuf);
void Sel_parts_draw(ENEMY_WORK *pEm, PARTS_W *pP, ulong Flg, long *pPos);
uchar *Sel_plw_load(ENEMY_WORK *pEm, uchar *pBuf, ulong No);
long Sel_text_put(ulong One, uchar *pStr, ulong *pDone);
void Sel_text(void);
void Sel_text_clr(void);
void Sel_text_spr(ulong Flg);
void Sel_text_draw(ulong n);
void Sel_tim_load(void);
void Sel_spr_set(SEL_SP *p, SEL_SP_TBL *pT, ulong Clut, ulong Code);
void Sel_spr_move(SEL_SP *p, ulong Pri);

uchar Sel_pld_name[0x28] = "bio19/data/pld/pl00ch.pld";
uchar Sel_plw_name[5][0x28] = {
    "bio19/data/pld/pl00w00.plw",
    "bio19/data/pld/pl08w00.plw",
    "bio19/data/pld/pl08w00.plw",
    "bio19/data/pld/pl08w00.plw",
    "bio19/data/pld/pl00w00.plw",
};
/* The next three are not referenced by any function. */
long Sel_view_p[4] = {20000, 0, 0, 0};
long Sel_view_r[4] = {0, 0, 0, 0};
long lbl_8020EB90[4] = {-10000, 10000, 0, 0};
static SEL_MODEL Sel_model_tbl[5] = {
    {0x0A, 0x02, 0, 0, -2250, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
    {0x08, 0x0E, 2250, 0, 0, 0, 0, 0xE00, 0, {0, 0}, 0x808080, 0x1000, 0},
    {0x09, 0x04, 0, 0, 2250, 0, 0, 0xF40, 0, {0, 0}, 0x808080, 0x1000, 0},
    {0x00, 0x0F, -2250, 0, 0, 0, 0, 0x800, 0, {0, 0}, 0x808080, 0x1052, 0},
    {0x00, 0x00, 0, 1500, 2000, 0, 0, 0, 0, {0, 0}, 0x808080, 0x1000, 0},
};
SEL_CHR Sel_chr_tbl[161] = {
    {0, 0, 8, 10, 224, 10, 0, 0, 0x2, 0x80, 0},
    {12, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 155, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 165, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 175, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 185, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 195, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 205, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 215, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {12, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {20, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {28, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {36, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {44, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {52, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {60, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {68, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {76, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {84, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {92, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {100, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {108, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {116, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {124, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {132, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {140, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {148, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {156, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
    {164, 225, 8, 10, 0, 0, 0, 0x1, 0x2, 0x80, 0},
};
uchar Sel_mes_tbl[4][7][30] = {
    {
        "NICHOLAI]",
        "[007SIGPRO SP2009]",
        "[005KNIFE]",
        "[005Blue Herb]",
        "[005First Aid Spray]",
        "[005First Aid Spray]",
        "[005First Aid Spray",
    },
    {
        "CARLOS]",
        "[007M4A1]",
        "[005EAGLE 6.0]",
        "[005Hand Gun Bullets]",
        "[005Mixed Herb]",
        "[005Mixed Herb]",
        "[005Mixed Herb",
    },
    {
        "MIKHAIL]",
        "[007BENELLI M3S]",
        "[005M629C]",
        "[005ROCKET LAUNCHER]",
        "[005Shotgun Shells]",
        "[005Magnum Bullets]",
        "[005Mixed Herb",
    },
    {
        "Chris Redfield]",
        "[007Beretta-M92FS.]",
        "[005Remington M1100.]",
        "[005Rocket Launcher]",
        "[005Ink Ribbon]",
        "[005F.Aid Spray",
        " ",
    },
};
static ulong Sel_turn_tbl[3][3] = {
    {1344, 0, 2688},
    {2688, 1344, 0},
    {0, 2688, 1344},
};
static short Sel_dir_tbl[3][3] = {
    {0, 3904, 0x800},
    {0x800, 0, 3904},
    {3904, 0x800, 0},
};
static MATRIX Sel_light_mtx[4] = {0};
static MATRIX Sel_color_mtx[4] = {0};
static SEL_SP_TBL Sel_spr_tbl[24] = {
    {0, 8, 128, 24, 0, 0, 0, 0, 0, 0},
    {0, 0, 128, 24, 0, 24, 0, 0, 0, 0},
    {0, 0, 128, 24, 0, 48, 0, 0, 0, 0},
    {0, 140, 128, 90, 0, 80, 0, 0, 0, 0},
    {0, 152, 128, 88, 0, 0, 0, 0, 0, 0x2},
    {0, 152, 128, 84, 0, 88, 0, 0, 0, 0x4},
    {80, 110, 16, 14, 0, 184, 0, 0, 0, 0},
    {240, 110, 16, 14, 0, 200, 0, 0, 0, 0},
    {184, 159, 40, 32, 0, 0, 0, 0, 0, 0},
    {224, 159, 40, 32, 40, 0, 0, 0, 0, 0},
    {264, 159, 40, 32, 80, 0, 0, 0, 0, 0},
    {184, 189, 40, 32, 0, 32, 0, 0, 0, 0},
    {224, 189, 40, 32, 40, 32, 0, 0, 0, 0},
    {264, 189, 40, 32, 80, 32, 0, 0, 0, 0},
    {0, 0, 40, 32, 0, 64, 0, 0, 0, 0},
    {0, 0, 40, 32, 40, 64, 0, 0, 0, 0},
    {0, 0, 40, 32, 80, 64, 0, 0, 0, 0},
    {0, 0, 40, 32, 0, 96, 0, 0, 0, 0},
    {0, 0, 40, 32, 40, 96, 0, 0, 0, 0},
    {0, 0, 40, 32, 80, 96, 0, 0, 0, 0},
    {0, 0, 40, 32, 0, 128, 0, 0, 0, 0},
    {0, 230, 128, 16, 0, 214, 0, 0, 0, 0},
    {128, 230, 128, 16, 0, 214, 0, 0, 0, 0},
    {256, 230, 128, 16, 0, 214, 0, 0, 0, 0},
};
uchar Sel_item_no_tbl[3][6] = {
    {0, 0x9, 0xb, 0xc, 0xc, 0xc},
    {0x1, 0x3, 0x6, 0xa, 0xa, 0xa},
    {0x4, 0x2, 0x5, 0x8, 0x7, 0xa},
};
void (*Sel_rtn_tbl[6])(void) = {Sel_init, Sel_fade_in, Sel_select, Sel_decide, Sel_fade_out, Sel_exit};
static void (*Sel_light_tbl[4])(ENEMY_WORK *pEm, SEL_LIGHT *pL) = {Sel_light0, Sel_light1, Sel_light2, Sel_light3};

SEL_WORK Sel_work;
SEL_SP Sel_spr[30];
SEL_CAMERA Sel_camera;
SEL_LIGHTS Sel_light;
SND_WORK Snd;
/* Stand-in for the 512 KB of sound memory; Snd_vb_addr_tbl has the parts by bank type. */
uchar Spu_rev_work[0x4844];
uchar Spu_main_vb[0x38800];
uchar Spu_door_vb[0x5370];
uchar Spu_enem_vb[0x1F9FC];
uchar Spu_room_vb[0x9E14];
uchar Spu_arms_vb[0x8CA0];
uchar Spu_core_vb[0xA780];
uchar Spu_ram[0x1020];

SEL_TEXT *pSel_text;
ulong Sel_text_done;

const float lbl_805DA340[2] = {10.0, 0.0};

void Sel_main(void) {
  GAME_WORK *pG;
  SEL_WORK *pS;

  pG = &G;
  pS = &Sel_work;
  pS->Routine = 0;
  pS->unk1 = 0;
  pS->Text_rtn = 0;
  pS->unk3 = 0;
  while (1) {
    Sel_rtn_tbl[pS->Routine]();
    Sel_move();
    Task_sleep(1);
  }
}

void Sel_move(void) {
  GAME_WORK *pG;
  ENEMY_WORK *pEm;
  ulong i;
  SEL_WORK *pS;
  ulong n;

  pG = &G;
  pS = &Sel_work;
  Sel_spr_move(&Sel_spr[0], 5);
  Sel_spr_move(&Sel_spr[1], 5);
  Sel_spr_move(&Sel_spr[2], 5);
  Sel_spr_move(&Sel_spr[3], 5);
  Sel_spr_move(&Sel_spr[4], 5);
  Sel_spr_move(&Sel_spr[5], 5);
  Sel_spr_move(&Sel_spr[21], 6);
  Sel_spr_move(&Sel_spr[22], 6);
  Sel_spr_move(&Sel_spr[23], 6);
  Sel_anim();
  if (pS->Routine < 3) {
    Sel_text();
    Sel_spr_move(&Sel_spr[6], 5);
    Sel_spr_move(&Sel_spr[7], 5);
    n = 6;
    i = 0;
    do {
      Sel_spr_uv_set(&Sel_spr[i + 8], &Sel_spr_tbl[Sel_item_no_tbl[pS->Cursor][i] + 8], 0x1F10017);
      i++;
    } while (--n != 0);
    Sel_spr_move(&Sel_spr[8], 3);
    Sel_spr_move(&Sel_spr[9], 3);
    Sel_spr_move(&Sel_spr[10], 3);
    Sel_spr_move(&Sel_spr[11], 3);
    Sel_spr_move(&Sel_spr[12], 3);
    Sel_spr_move(&Sel_spr[13], 3);
  } else {
    Sel_spr[3].Y += 10;
  }
  pG->pEm = pG->pEnemy[0];
  pEm = pG->pEm;
  pG->pLz = (LZ_BLOCK *)(pS->pFree + pG->Cbuf_id * 0x34);
  Sys_work.Draw_flg |= 0x10;
  n = 3;
  i = 0;
  do {
    pG->pEm = pG->pEnemy[i];
    pEm = pG->pEm;
    pEm->pLight = pG->pLight_def;
    Sel_light_move(pEm);
    Light_mtx_save(i);
    Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    Sel_parts_draw(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    i++;
  } while (--n != 0);
}

void Sel_init(void) {
  ENEMY_WORK *pEm;
  SEL_WORK *pS;
  ulong i;
  ulong p;
  GAME_WORK *pG;
  ulong n;
  SEL_CAMERA *pC;
  long Size;

  pS = &Sel_work;
  pG = &G;
  pC = &Sel_camera;
  Task_suspend(0);
  pS->Vloop_bak = Main.Vloop;
  Main.Vloop = 2;
  Main.Scrl_type = 1;
  Sel_tim_load();
  Snd_bank_load(0, 0xc, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
  Bg_set_mode(2, 0);
  Sel_camera_init();
  Set_view(pC->Vp, pC->Vr);
  Camera_pos_set(0, pC->Vp, pC->Vr);
  SetGeomOffset(0xa0, 0x78);
  SetGeomScreen(0x12c);
  Camera_fov_set(0, 0x2b);
  pS->pFree = (ulong)(Free_work_buf + 0xe0000);
  pS->Cursor = 1;
  Sel_spr_set(&Sel_spr[0], &Sel_spr_tbl[0], 0x1ef0015, 0x808080);
  Sel_spr_set(&Sel_spr[1], &Sel_spr_tbl[1], 0x1ef0015, 0x808080);
  Sel_spr[1].pParent = &Sel_spr[0];
  Sel_spr_set(&Sel_spr[2], &Sel_spr_tbl[2], 0x1ef0015, 0x808080);
  Sel_spr[2].pParent = &Sel_spr[1];
  Sel_spr_set(&Sel_spr[3], &Sel_spr_tbl[3], 0x1ef0015, 0x808080);
  Sel_spr_set(&Sel_spr[4], &Sel_spr_tbl[4], 0x1ef0016, 0x808080);
  Sel_spr[4].pParent = &Sel_spr[3];
  Sel_spr_set(&Sel_spr[5], &Sel_spr_tbl[5], 0x1ef0016, 0x808080);
  Sel_spr[5].pParent = &Sel_spr[4];
  Sel_spr_set(&Sel_spr[6], &Sel_spr_tbl[6], 0x1ef0015, 0x808080);
  Sel_spr[6].Flg |= 0xc;
  Sel_spr_set(&Sel_spr[7], &Sel_spr_tbl[7], 0x1ef0015, 0x808080);
  Sel_spr[7].Flg |= 0xc;
  Sel_spr_set(&Sel_spr[8], &Sel_spr_tbl[8], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[9], &Sel_spr_tbl[9], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[10], &Sel_spr_tbl[10], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[11], &Sel_spr_tbl[11], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[12], &Sel_spr_tbl[12], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[13], &Sel_spr_tbl[13], 0x1f10017, 0x808080);
  Sel_spr_set(&Sel_spr[21], &Sel_spr_tbl[21], 0x1ef0015, 0x808080);
  Sel_spr_set(&Sel_spr[22], &Sel_spr_tbl[22], 0x1ef0015, 0x808080);
  Sel_spr_set(&Sel_spr[23], &Sel_spr_tbl[23], 0x1ef0015, 0x808080);
  pSel_text = (SEL_TEXT *)pS->pFree;
  pS->pFree += 0x20c0;
  p = pS->pFree;
  Size = 0x1fc;
  pS->pFree += Size * 3;
  n = 3;
  i = 0;
  do {
    pG->pEnemy[i] = (ENEMY_WORK *)p;
    pG->pEnemy[i]->Be_flg = BE_ACTIVE;
    pG->pEnemy[i]->Id = 0;
    p += Size;
    i++;
  } while (--n != 0);
  n = 3;
  i = 0;
  do {
    pEm = pG->pEnemy[i];
    G.pEm = pEm;
    pEm->Id = Sel_model_tbl[i].Id;
    pEm->Type = Sel_model_tbl[i].Type;
    pEm->Pos_y = Sel_model_tbl[i].Pos_y;
    pEm->Cdir_x = Sel_model_tbl[i].Cdir_x;
    pEm->Cdir_z = Sel_model_tbl[i].Cdir_z;
    pEm->Parts0_pos_y = Sel_model_tbl[i].Parts0_pos_y;
    SET_MOTION(pEm, 0, 0, 7, 0);
    p = Sel_model_load(pEm, (i * 2 + 5) | ((i * 2) << 16), p);
    p = (ulong)Sel_plw_load(pEm, (uchar *)p, i);
    pEm->Routine_0 = i;
    pEm->Routine_1 = 0;
    pEm->Routine_2 = 0;
    pEm->L_pl = Sel_turn_tbl[pS->Cursor][i];
    pEm->L_spl = Sel_turn_tbl[pS->Cursor][i];
    pEm->Cdir_y = Sel_dir_tbl[pS->Cursor][i];
    pEm->Pos_x = (rsin(pEm->L_pl) * 2000) >> 12;
    pEm->Pos_z = (rcos(pEm->L_pl) * 2000) >> 12;
    pEm->Spd_y = 0;
    pEm->Sway_x = Sel_dir_tbl[1][i];
    Sel_light_init(pEm);
    i++;
  } while (--n != 0);
  pS->pFree = p;
  pS->Blink_dir = pS->Blink = 0;
  pS->Lock = 0;
  pS->Routine = 2;
  pS->unk1 = 0;
  pS->Text_rtn = 0;
  Snd_se_stad(0x500, 0, 0, 0);
  Fade_set(0, 1, 0, 2, 0xffffff, 0, 15);
  while (Fade_status(0) != 0) {
    Sel_move();
    Task_sleep(1);
  }
}

void Sel_light_move(ENEMY_WORK *pEm) {
  SEL_LIGHT *pL;

  pL = &Sel_light.Light[pEm->Routine_0];
  Sel_light_tbl[pL->Rtn](pEm, pL);
  pL->x = pEm->Pos_x + 1200;
  pL->y = pEm->Pos_y - 1000;
  pL->z = pEm->Pos_z;
  Sel_light_set((VECTOR *)pEm->pSin_parts_ptr->Workm.t, pEm);
  SetColorMatrix(&Sel_color_mtx[pEm->Routine_0]);
  LIGHTMATRIX = Sel_light_mtx[pEm->Routine_0];
  COLORMATRIX = Sel_color_mtx[pEm->Routine_0];
}

void Sel_light0(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  SEL_WORK *pS;

  pS = &Sel_work;
  if (pEm->Routine_0 == pS->Cursor) {
    pL->Rtn = 1;
  }
}

void Sel_light1(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  SEL_WORK *pS;

  pS = &Sel_work;
  if (pEm->Routine_0 != pS->Cursor) {
    pL->Rtn = 3;
  } else if (pL->r <= 0xdc) {
    pL->r += 0x14;
    pL->g += 0x14;
    pL->b += 0x14;
  } else {
    pL->Rtn = 2;
  }
}

void Sel_light2(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  SEL_WORK *pS;

  pS = &Sel_work;
  if (pEm->Routine_0 != pS->Cursor) {
    pL->Rtn = 3;
  } else {
    (void)0;
  }
}

void Sel_light3(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  SEL_WORK *pS;

  pS = &Sel_work;
  if (pEm->Routine_0 == pS->Cursor) {
    pL->Rtn = 1;
  } else if (pL->r != 0) {
    pL->r -= 0x14;
    pL->g -= 0x14;
    pL->b -= 0x14;
  } else {
    pL->Rtn = 0;
  }
}

void Sel_light_init(ENEMY_WORK *pEm) {
  SEL_LIGHT *pL;

  pL = &Sel_light.Light[pEm->Routine_0];
  pL->Rtn = 0;
  pL->On = 1;
  pL->Dist = 0x1f40;
  pL->r = 0;
  pL->g = 0;
  pL->b = 0;
  pL->x = pEm->Pos_x + 1200;
  pL->y = pEm->Pos_y - 1000;
  pL->z = pEm->Pos_z;
}

void Sel_light_set(VECTOR *pPos, ENEMY_WORK *pEm) {
  SEL_LIGHT *pL;
  long Br;
  VECTOR V;
  SEL_COL Col;

  pL = &Sel_light.Light[pEm->Routine_0];
  V.vx = (pPos->vx - pL->x) >> 4;
  V.vy = (pPos->vy - pL->y) >> 4;
  V.vz = (pPos->vz - pL->z) >> 4;
  Br = (pL->Dist >> 4) - SquareRoot0(V.vx * V.vx + V.vz * V.vz);
  if (Br < 0) {
    Br = 0;
  }
  if (pL->Dist) {
    Col.r = pL->r * Br / (pL->Dist >> 4);
    Col.g = pL->g * Br / (pL->Dist >> 4);
    Col.b = pL->b * Br / (pL->Dist >> 4);
  } else {
    *(ulong *)&Col = 0;
  }
  Sel_light_mtx_set(pEm->Routine_0, &V, &Col);
  SetBackColor(0x40, 0x40, 0x40);
  Light_mtx_back_set(&LIGHTMATRIX, 0x40, 0x40, 0x40);
  Ambient_scale_set(0x40, 0x40, 0x40);
}

void Sel_light_mtx_set(ulong No, VECTOR *pV, SEL_COL *pCol) {
  VECTOR N;
  SEL_LIGHT *pL;
  MATRIX *pM1;
  MATRIX *pM2;

  pL = &Sel_light.Light[No];
  pM1 = &Sel_light_mtx[No];
  pM2 = &Sel_color_mtx[No];
  VectorNormal(pV, &N);
  pM1->m[0][0] = pL->On * (N.vx * -1);
  pM1->m[0][1] = pL->On * (N.vy * -1);
  pM1->m[0][2] = pL->On * (N.vz * -1);
  pM2->m[0][0] = pCol->r << 4;
  pM2->m[1][0] = pCol->g << 4;
  pM2->m[2][0] = pCol->b << 4;
}

void Sel_camera_init(void) {
  SEL_CAMERA *pC;

  pC = &Sel_camera;
  pC->unk0 = 0;
  pC->Vp[0] = 4190;
  pC->Vp[1] = -2700;
  pC->Vp[2] = -2720;
  pC->Vr[0] = 0;
  pC->Vr[1] = -2300;
  pC->Vr[2] = 130;
}

void Sel_anim(void) {
  ENEMY_WORK *pEm;
  ulong i;

  for (i = 0; i < 3; i++) {
    pEm = G.pEnemy[i];
    G.pEm = pEm;
    switch (pEm->Id) {
      case 0:
        break;
      case 8:
        switch (pEm->Routine_2) {
          case 0:
            SET_MOTION(pEm, 1, 0, 0, 0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 2:
            SET_MOTION(pEm, 2, 0, 7, 0);
            pEm->Routine_2 = 3;
            pEm->Timer0 = 0x19;
            pEm->Spd_x = 10;
            pEm->Spd_z = -10;
            G.pEnemy[0]->Be_flg |= BE_NO_DRAW;
            G.pEnemy[2]->Be_flg |= BE_NO_DRAW;
          case 3:
            if (pEm->Timer0) {
              pEm->Cdir_y += 16;
              pEm->Timer0--;
              pEm->Pos_y -= 5;
              Add_speedXZ(pEm, 0);
            }
            if (pEm->Move_cnt == 28) {
              Snd_se_stad(5, 0, 0, 0);
            }
            if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
      case 9:
        switch (pEm->Routine_2) {
          case 0:
            SET_MOTION(pEm, 0, 0, 0, 0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 2:
            SET_MOTION(pEm, 1, 0, 7, 0);
            pEm->Routine_2 = 3;
            pEm->Timer0 = 0x3c;
            G.pEnemy[0]->Be_flg |= BE_NO_DRAW;
            G.pEnemy[1]->Be_flg |= BE_NO_DRAW;
            pEm->Spd_x = 10;
            pEm->Spd_z = 0;
            pEm->Timer1 = 0x3c;
          case 3:
            if (pEm->Timer0) {
              pEm->Cdir_y += 8;
              pEm->Timer0--;
            }
            if (pEm->Timer1) {
              pEm->Pos_y -= 3;
              Add_speedXZ(pEm, 0);
              pEm->Timer1--;
            }
            if (pEm->Move_cnt == 20) {
              Snd_se_stad(6, 0, 0, 0);
            }
            if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
      case 10:
        switch (pEm->Routine_2) {
          case 0:
            SET_MOTION(pEm, 0, 0, 0, 0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 2:
            SET_MOTION(pEm, 1, 0, 7, 0);
            pEm->Routine_2 = 3;
            pEm->Timer0 = 0xf;
            G.pEnemy[1]->Be_flg |= BE_NO_DRAW;
            G.pEnemy[2]->Be_flg |= BE_NO_DRAW;
          case 3:
            if (pEm->Timer0) {
              pEm->Cdir_y += 16;
              pEm->Timer0--;
            }
            if (pEm->Move_cnt == 32) {
              Snd_se_stad(7, 0, 0, 0);
            }
            if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
    }
  }
}

void Sel_fade_in(void) {
  SEL_WORK *pS;

  pS = &Sel_work;
  pS->Routine = 2;
}

void Sel_fade_out(void) {
  SEL_WORK *pS;

  pS = &Sel_work;
  pS->Routine = 5;
}

void Sel_select(void) {
  SEL_WORK *pS = &Sel_work;

  if (!(pS->Lock & 1)) {
    if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
      pS->Routine = 3;
      Snd_se_stad(1, 0, 0, 0);
      return;
    }
    if (G.Padd & PADD_LEFT) {
      if (--pS->Cursor < 0) {
        pS->Cursor = 2;
      }
      Sel_model_set();
      Snd_se_stad(2, 0, 0, 0);
    }
    if (G.Padd & PADD_RIGHT) {
      if (++pS->Cursor > 2) {
        pS->Cursor = 0;
      }
      Sel_model_set();
      Snd_se_stad(2, 0, 0, 0);
    }
  }
  Sel_turn();
}

void Sel_decide(void) {
  SEL_WORK *pS;
  ENEMY_WORK *pEm;

  pS = &Sel_work;
  pEm = G.pEnemy[pS->Cursor];
  pEm->Routine_2 = 2;
  Rumble_pulse(3, 0);
  Rumble_set(5, 150, 0);
  Fade_set(0, 1, 0, 1, 0, 0xffffff, 2);
  while (Fade_status(0)) {
    Sel_move();
    Task_sleep(1);
  }
  Rumble_pulse(3, 0);
  Rumble_set(8, 200, 0);
  Fade_set(0, 1, 0, 1, 0, 0xffffff, 4);
  while (Fade_status(0)) {
    Sel_move();
    Task_sleep(1);
  }
  Fade_set(0, 1, 2, 1, 0, 0, 40);
  while (!(Fade_status(0) & 4)) {
    Sel_move();
    Task_sleep(1);
  }
  Snd.Bgm[0].Fade = 2;
  Snd.Bgm[0].Vol = 15791;
  Snd.Bgm[0].Step = 592;
  Fade_set(0, 1, 2, 1, 0, 0xffffff, 30);
  while (!(Fade_status(0) & 4)) {
    Sel_move();
    Task_sleep(1);
  }
  Fade_set(1, 0, 2, 2, 0, 0xffffff, 15);
  while (!(Fade_status(1) & 4)) {
    Task_sleep(1);
  }
  pS->Routine = 5;
}

void Sel_exit(void) {
  SEL_WORK *pS;

  pS = &Sel_work;
  PL->Id = Sel_model_tbl[pS->Cursor].Id;
  G.Change_player = PL->Id;
  G.Time_bonus = 0;
  G.Score = 0;
  G.Bonus_disp = 0;
  Main.Vloop = pS->Vloop_bak;
  Task_signal(0);
  Task_exit();
}

void Sel_model_set(void) {
  SEL_WORK *pS;
  ulong i;
  ENEMY_WORK *pEm;

  pS = &Sel_work;
  for (i = 0; i < 3; i++) {
    pEm = G.pEnemy[i];
    pEm->L_spl = Sel_turn_tbl[pS->Cursor][i];
    pEm->Sway_x = Sel_dir_tbl[pS->Cursor][i];
    pEm->Spd_y = 0;
  }
  pS->Lock |= 1;
  pS->Text_rtn = 0;
}

void Sel_turn(void) {
  ENEMY_WORK *pEm;
  ulong i;
  SEL_WORK *pS;
  ushort d;

  pEm = G.pEnemy[0];
  pS = &Sel_work;
  for (i = 0; i < 3; i++) {
    pEm = G.pEnemy[i];
    pEm->L_pl &= 0xfff;
    pEm->L_spl &= 0xfff;
    if ((long)pEm->L_pl == (long)pEm->L_spl) {
      pS->Lock &= ~1;
    } else {
      d = (pEm->L_spl - pEm->L_pl) & 0xfff;
      pEm->L_pl -= 0x40;
      if (d <= 0x800) {
        pEm->L_pl += 0x80;
      }
      pEm->Pos_x = rsin(pEm->L_pl) * 2000 >> 12;
      pEm->Pos_z = rcos(pEm->L_pl) * 2000 >> 12;
    }
    if (pEm->Cdir_y == pEm->Sway_x) {
      if (pEm->Cdir_y == ANG_360) {
        pEm->Cdir_y = 0;
        pEm->Sway_x = 0;
      }
      pEm->Spd_y = 0;
      pEm++;
      continue;
    }
    if (pEm->Sway_x == 0 && pEm->Cdir_y > 3000) {
      pEm->Sway_x = 0x1000;
    }
    if (pEm->Cdir_y == 0 && pEm->Sway_x > 3000) {
      pEm->Cdir_y = ANG_360;
    }
    if (pEm->Spd_y == 0) {
      pEm->Spd_y = (pEm->Sway_x - pEm->Cdir_y) / 16;
    }
    pEm->Cdir_y += pEm->Spd_y;
  }
}

ulong Sel_model_load(ENEMY_WORK *pEm, ulong Tc, ulong pBuf) {
  GAME_WORK *pG;
  long x;
  long y;
  ulong p;
  ulong pHead;
  ulong Ofs;
  uchar Cclut;
  uchar Ctpage;

  pG = &G;
  p = pBuf;
  Sel_pld_name[0x11] = '0';
  Sel_pld_name[0x12] = '0';
  Sel_pld_name[0x12] += pEm->Id;
  if (pEm->Id > 9) {
    Sel_pld_name[0x12] = pEm->Id + 0x57;
  }
  File_load((char *)Sel_pld_name, (char *)p);
  pHead = p + Get_le32((void *)p);
  pEm->pSeq_t_ptr = (ulong *)(pBuf + Get_le32((void *)pHead));
  pEm->pKan_t_ptr = (ulong *)(pBuf + Get_le32((void *)(pHead + 4)));
  pEm->Clut = Tc >> 16;
  pEm->Tpage = (ushort)Tc;
  pEm->pTmd = pBuf + Get_le32((void *)(pHead + 8));
  Cclut = G.Cclut;
  Ctpage = G.Ctpage;
  G.Cclut = pEm->Clut;
  G.Ctpage = pEm->Tpage;
  Gxt_tpage_pos_get(pEm->Tpage, &x, &y);
  Gxt_vram_load_ofs(pBuf + Get_le32((void *)(pHead + 0x10)), 0, 0, x, y, 1, 1, pEm->Clut << 6);
  Mapping_tim((uchar *)(pBuf + Get_le32((void *)(pHead + 0x10))));
  G.Cclut = Cclut;
  G.Ctpage = Ctpage;
  DrawSync(0);
  Tmd_swap(pEm->pTmd);
  Mapping_tmd(pEm->pTmd, pEm->Tpage, pEm->Clut);
  pEm->pTmd += 8;
  Ofs = Get_le32((void *)(pHead + 0xc));
  p = pBuf + Get_le32((void *)(pHead + 0x10));
  p = PartsWork_set(pEm, p);
  p = PartsWork_link(pEm, p, pEm->pKan_t_ptr);
  if (*(ulong *)(pBuf + Ofs)) {
    Parts_sa_set(pEm, (uchar *)(pBuf + Ofs));
  }
  pEm->Be_flg = BE_ACTIVE;
  pEm->Parts0_pos_y = 0x1000;
  return p;
}

void Sel_parts_draw(ENEMY_WORK *pEm, PARTS_W *pP, ulong Flg, long *pPos) {
  ulong n;

  if ((Flg & 0x10) == 0) {
    n = pEm->Parts_num;
    do {
      if ((pP->Be_flg & PBE_ACTIVE) && (pP->Be_flg2 & BE2_DRAW)) {
        ko_joint_trans3(pEm, pP, pP->Be_flg2, &pP->Workm);
      }
      pP++;
    } while (--n != 0);
  }
}

uchar *Sel_plw_load(ENEMY_WORK *pEm, uchar *pBuf, ulong No) {
  PARTS_W *pP;
  uchar *pTop;
  uchar *pHed;
  PARTS_W *pP0;
  uchar *pLoad;
  uchar *pTmd;
  ulong n;
  ulong i;
  long a;
  long b;
  uchar *pRet;
  long X;
  long Y;
  ulong Old;

  pTop = pBuf;
  pP = (PARTS_W *)pTop;
  pP0 = pP;
  pTop += 0x2f0;
  pLoad = pTop;
  Sel_plw_name[No][0x11] = '0';
  Sel_plw_name[No][0x12] = '0';
  Sel_plw_name[No][0x14] = '0';
  Sel_plw_name[No][0x15] = '0';
  if (pEm->Id >= 8) {
    Sel_plw_name[No][0x12] = '8';
  }
  if (pEm->Id == 9) {
    Sel_plw_name[No][0x12] = '9';
  }
  if (pEm->Id == 10) {
    Sel_plw_name[No][0x12] = 'a';
  }
  Sel_plw_name[No][0x14] += (uchar)pEm->Type / 16;
  if ((uchar)pEm->Type % 16 < 10) {
    Sel_plw_name[No][0x15] += (uchar)pEm->Type % 16;
  } else {
    Sel_plw_name[No][0x15] = 'a';
    Sel_plw_name[No][0x15] += (uchar)pEm->Type % 16 - 10;
  }
  File_load((char *)Sel_plw_name[No], (char *)pLoad);
  pHed = pLoad + Get_le32(pLoad);
  n = Get_le32(pTop + Get_le32(pHed + 0x1c) + 4);
  i = pEm->Parts_num;
  pEm->Parts_num += n;
  pEm->pSub0_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed));
  pEm->pSub0_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 4));
  pRet = pTop + Get_le32(pHed + 0x20);
  X = (pEm->Tpage << 6) + 100;
  Y = 0xe0;
  a = 0xf0;
  b = pEm->Clut + 0x1e1;
  Gxt_tim_clut_load((long *)(pTop + Get_le32(pHed + 0x20)), GetClut(a, b) | 0x8000);
  Gxt_vram_load_pos((long)(pTop + Get_le32(pHed + 0x20)), 0, 0, X, Y, 1, 1, GetClut(a, b));
  Tmd_swap((ulong)(pTop + Get_le32(pHed + 0x1c)));
  Mapping_tmd((ulong)(pTop + Get_le32(pHed + 0x1c)), pEm->Tpage, pEm->Clut);
  pEm->pWep_limb_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed + 8));
  pEm->pWep_limb_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0xc));
  pEm->pLimb_len = (ulong *)(pTop + Get_le32(pHed + 0x10));
  Limb_len_conv((short *)pEm->pLimb_len);
  pEm->pWep_seq_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0x14));
  pEm->pWep_kan_t_ptr = (ulong *)(pTop + Get_le32(pHed + 0x18));
  pTmd = pTop + Get_le32(pHed + 0x1c) + 8;
  do {
    pP->Be_flg2 = 0;
    pP->pSuper = &IDMATRIX;
    pP->Pos_x = pP->Old_x = 0;
    pP->Pos_y = pP->Old_y = 0;
    pP->Pos_z = pP->Old_z = 0;
    pP->pTmd = (ulong)pTmd;
    *(ulong *)&pP->Workm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP->Workm.m[0][2] = 0;
    *(ulong *)&pP->Workm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP->Workm.m[2][0] = 0;
    *(ulong *)&pP->Workm.m[2][2] = Swap_half32(0x1000);
    pP->Workm.t[0] = 0;
    pP->Workm.t[1] = 0;
    pP->Workm.t[2] = 0;
    *(ulong *)&pP->M[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP->M[0][2] = 0;
    *(ulong *)&pP->M[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP->M[2][0] = 0;
    *(ulong *)&pP->M[2][2] = Swap_half32(0x1000);
    pP->Attribute = 0;
    pP->Poly_rgb = RGB24(128, 128, 128);
    *(ulong *)&pP->Cdir_x = 0;
    pP->Cdir_z = 0;
    pP->Be_flg = 0;
    *(short *)&pP->Workm.t[0] = 0;
    pP->Parts_no = i;
    pP->Timer0 = 0;
    pP->Timer1 = 0;
    pP->Timer2 = 0;
    pP->Timer3 = 0;
    i++;
    pP++;
    pTmd += 0x18;
  } while (--n != 0);
  pP = pP0;
  pP0 = pEm->pSin_parts_ptr + 4;
  Old = pP0->pTmd;
  pP0->pTmd = pP->pTmd;
  ((void (*)(ENEMY_WORK *))Pl_weapon_init[(uchar)pEm->Type])(pEm);
  return pRet;
}

long Sel_text_put(ulong One, uchar *pStr, ulong *pDone) {
  SEL_TEXT *pT;
  uchar *pC;
  uchar Put;

  pT = pSel_text;
  if (*pDone) {
    return 0;
  }
  if (pT->pSrc != pStr) {
    pT->pSrc = pStr;
    pT->pCur = pStr;
    pT->Wait = 1;
  }
  if (--pT->Wait) {
    return 0;
  }
  pT->Wait = One;
  Put = 0;
  while (*pT->pCur) {
    switch (*pT->pCur) {
      case ']':
        pT->Col = 0;
        pT->Line++;
        break;
      case '[':
        pT->Wait = (*++pT->pCur - '0') * 100;
        pT->Wait += (*++pT->pCur - '0') * 10;
        pT->Wait += *++pT->pCur - '0';
        pT->pCur++;
        return 0;
      case '|':
        pT->Color = *++pT->pCur - '0';
        break;
      case '{':
        pT->pCur++;
        pC = &pT->Chr[pT->Line][pT->Col];
        *pC = *pT->pCur + 0x10;
        pC = &pT->Attr[pT->Line][pT->Col];
        *pC = pT->Color;
        pT->Blink = 0x10;
        pT->Col++;
        Put = 1;
        break;
      default:
        pC = &pT->Chr[pT->Line][pT->Col];
        *pC = *pT->pCur;
        pC = &pT->Attr[pT->Line][pT->Col];
        *pC = pT->Color;
        pT->Blink = 0x10;
        pT->Col++;
        Put = 1;
        break;
    }
    if (pT->Col >= 20) {
      pT->Col = 0;
      pT->Line++;
    }
    Snd_se_stad(3, 0, 0, 0);
    pT->pCur++;
    if (One && Put) {
      return 0;
    }
  }
  pT->pSrc = 0;
  *pDone = 1;
  return 1;
}

void Sel_text(void) {
  SEL_WORK *pS;
  SEL_CHR *pD;
  SEL_TEXT *pT;
  ulong i;
  SEL_CHR *pSrc;

  i = i;
  pS = &Sel_work;
  switch (pS->Text_rtn) {
    case 0:
      pT = pSel_text;
      Sel_text_clr();
      for (i = 0; i < 0x8d; i++) {
        pSrc = &Sel_chr_tbl[i];
        pD = &pT->Spr[i];
        *(ulong *)&pD->X = *(ulong *)&pSrc->X;
        *(ulong *)&pD->W = *(ulong *)&pSrc->W;
        *(ulong *)&pD->U = Swap_half32(Swap_half32(*(ulong *)&pSrc->U) + (GetClut(0, 0x1f0) << 16));
        *(ulong *)&pD->c0 = Swap32(pSrc->c0 + (pSrc->c1 << 8) + (pSrc->Col << 16) + (pSrc->On << 24));
      }
      pT->Blink = 0;
      Sel_text_done = 0;
      pS->Text_rtn = 1;
      break;
    case 1:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][0], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 2;
      }
      break;
    case 2:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][1], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 3;
      }
      break;
    case 3:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][2], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 4;
      }
      break;
    case 4:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][3], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 5;
      }
      break;
    case 5:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][4], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 6;
      }
      break;
    case 6:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][5], &Sel_text_done);
      if (Sel_text_done) {
        if (pS->Cursor == 3 || pS->Cursor == 0) {
          pS->Text_rtn = 7;
        } else {
          pS->Text_rtn = 7;
        }
      }
      break;
    case 7:
      Sel_text_put(1, Sel_mes_tbl[pS->Cursor][6], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 8;
      }
      break;
    case 8:
      break;
  }
  if (Sel_text_done) {
    Sel_text_done = 0;
  }
  Sel_text_spr(1);
  Sel_text_draw(0x8d);
  i = i;
}

void Sel_text_clr(void) {
  SEL_TEXT *pT;
  ulong i;
  uchar *pC;
  uchar *pA;

  pT = pSel_text;
  pC = pT->Chr[0];
  pA = pT->Attr[0];
  for (i = 0; i < 0x8c; i++) {
    *pC++ = ' ';
    *pA++ = 0;
  }
  pT->Color = 0;
  pT->Col = pT->Line = 0;
}

/* Set the profile letter sprites from the text; with Flg the letters show and the cursor blinks. */
void Sel_text_spr(ulong Flg) {
  ushort Code;
  SEL_TEXT *pT;
  SEL_CHR *pC;
  uchar *pChr;
  uchar *pAttr;
  SEL_CHR *pEnd;

  Code = Code;
  pT = pSel_text;
  pChr = pSel_text->Chr[0];
  pAttr = pSel_text->Attr[0];
  pC = &pT->Spr[1];
  pEnd = pC + 140;
  do {
    if (*pChr != ' ') {
      Code = *pChr - 0x20;
      Code = Swap16((((Code / 16) * 10 + 0xB0) << 8) + (Code % 16) * 8);
      *(ulong *)&pC->W = Swap_half32(0xA0008);
      *(ulong *)&pC->U = Swap_half32((GetClut(0, 0x1F0) << 16) + Code);
      pC->On = Flg;
    }
    pC++;
    pChr++;
    pAttr++;
  } while (pC < pEnd);
  pT->Spr[0].X = pT->Col * 8 + 12;
  pT->Spr[0].Y = pT->Line * 10 + 155;
  pT->Blink = (pT->Blink + 1) & 0x1F;
  Code = 0x3F;
  Code = Swap16((((Code / 16) * 10 + 0xB0) << 8) + (Code % 16) * 8);
  *(ulong *)&pT->Spr[0].W = Swap_half32(0xA0008);
  *(ulong *)&pT->Spr[0].U = Swap_half32((GetClut(0, 0x1F0) << 16) + Code);
  if (Flg) {
    pT->Spr[0].On = pT->Blink & 0x10;
  } else {
    pT->Spr[0].On = 0;
  }
}

/* Draw the first n profile letters, then the eight draw-mode packets. */
void Sel_text_draw(ulong n) {
  SEL_CHR *pC;
  SPRT *pSp;
  ulong i;
  SEL_TEXT *pT;
  SEL_CHR *pEnd;
  SEL_TEXT *pT2;

  pT = pSel_text;
  pSp = pT->Sp[G.Cbuf_id];
  pC = pT->Spr;
  pEnd = pC + n;
  do {
    if (pC->On) {
      pSp->tag = 3;
      *(ulong *)&pSp->r0 = Swap32(pC->Col + 0x64000000 + (pC->Col << 8) + (pC->Col << 16));
      *(ulong *)&pSp->x0 = *(ulong *)&pC->X;
      *(ulong *)&pSp->w = *(ulong *)&pC->W;
      *(ulong *)&pSp->u0 = *(ulong *)&pC->U;
      Tera_sprt_ft4_set(5, 3, pSp, GetTPage(1, 0, 0x180, 0x100), lbl_805DA340[0], pSp->clut);
      pSp++;
    }
    pC++;
  } while (pC < pEnd);
  pT2 = pSel_text;
  i = 8;
  do {
    i--;
    SetDrawMode(&pT2->Dm[G.Cbuf_id][i], 0, 0, GetTPage(1, 0, 0x180, 0x100), 0);
  } while (i != 0);
}

void Sel_tim_load(void) {
  File_load("bio19/data_u/etc2/sele_bgU.tim", (char *)WORK_TOP - 0x5f614);
  File_load("bio19/data_u/etc2/sele_obU.tim", (char *)Free_work_buf + 0xe0000);
  *(ushort *)&G.Ctpage = Swap16(0xf15);
  Tim_page_load((uchar *)((char *)Free_work_buf + 0xe0000));
}

/* Set up sprite entry p from table entry pT: Clut has the clut row in its high half and the
   texture page in its low half. */
void Sel_spr_set(SEL_SP *p, SEL_SP_TBL *pT, ulong Clut, ulong Code) {
  SPRT *pSp;
  DR_MODE *pDm;
  ulong Tp;
  ulong X;
  ulong Y;

  p->Flg = 1;
  p->Timer = 0;
  p->pParent = 0;
  p->X = pT->X;
  p->Y = pT->Y;
  p->Ofs_x = pT->Ofs_x;
  p->Ofs_y = pT->Ofs_y;
  p->Mode = 0xFF;
  pSp = &p->Sp[0];
  pDm = &p->Dm[0];
  memset(pSp, 0, 0x14);
  *(ulong *)&pSp->r0 = Swap32(Code);
  pSp->x0 = pT->X;
  pSp->y0 = pT->Y;
  pSp->w = pT->W;
  pSp->h = pT->H;
  pSp->u0 = pT->U;
  pSp->v0 = pT->V;
  pSp->clut = ((Clut & 0xFFFF0000) >> 16) << 6;
  SetSemiTrans(pSp, pT->Abe);
  Tp = Clut & 0xFFFF;
  X = (Tp << 6) - (Tp > 15 ? 0x400 : 0);
  Y = Tp > 15 ? 0x100 : 0;
  pDm->code[0] = GetTPage(1, pT->Abr, X, Y);
  p->Sp[1] = *pSp;
  p->Dm[1] = *pDm;
}

void Sel_spr_move(SEL_SP *p, ulong Pri) {
  SPRT *pSp;
  SEL_SP *pPar;
  DR_MODE *pDr;

  if (!(p->Flg & 1)) {
    return;
  }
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
    *(ulong *)&p->Sp[0].r0 += Swap32(0x80808);
    *(ulong *)&p->Sp[1].r0 += Swap32(0x80808);
    if (p->Sp[1].r0 == 0xB0) {
      p->Mode = 1;
    }
    break;
  case 1:
    *(ulong *)&p->Sp[0].r0 -= Swap32(0x80808);
    *(ulong *)&p->Sp[1].r0 -= Swap32(0x80808);
    if (p->Sp[1].r0 == 0x50) {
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
  pSp = &p->Sp[G.Cbuf_id];
  pDr = &p->Dm[G.Cbuf_id];
  if (p->pParent) {
    pPar = p->pParent;
    p->X = pPar->X + pPar->Sp[0].w + p->Ofs_x;
    p->Y = pPar->Y + p->Ofs_y;
  }
  pSp->x0 = p->X;
  pSp->y0 = p->Y;
  Tera_sprt_ft4_set(5, Pri, pSp, pDr->code[0], lbl_805DA340[0], pSp->clut);
}
