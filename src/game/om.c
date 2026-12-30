#include "types.h"
#include "system.h"
#include "om_work.h"
#include "debug_print.h"
#include "game_work.h"
#include "em_work.h"
#include "be_flg.h"
#include "sca.h"
#include "sys_flg.h"
#include "esp.h"
#include "esp_work.h"
#include "oba.h"
#include "libgte.h"
#include "angle.h"
#include "em_func.h"
#include "sub.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pad.h"
#include "shi_tsk.h"
#include "gxt.h"
#include "byteorder.h"
#include "md_sub.h"
#include "os_func.h"
#include "gx_model.h"
#include "om_tile.h"
#include "sce.h"

/* One color or texture change (0x94 bytes). */
typedef struct OM_CC_PARTS {
  ulong Be_flg;                   /* 0x00 */
  uchar pad4[4];
  uchar Cc_ctr;                   /* 0x08 */
  uchar Cc_cnt;                   /* 0x09 */
  uchar Cc_wait;                  /* 0x0A */
  uchar Cc_num;                   /* 0x0B */
  ushort Tex_x;                   /* 0x0C */
  ushort Tex_y;                   /* 0x0E */
  uchar pad10[0x50 - 0x10];
  uchar Dr_move[2][0x18];         /* 0x50: the DR_MOVE packet per buffer */
  GXT_RECT Rect[2];                /* 0x80 */
  OM_WORK *pOm;                   /* 0x90 */
} OM_CC_PARTS;

typedef struct OM_CC_WORK {
  OM_CC_PARTS Cc_parts[30];       /* 0x0000 */
  ushort Ccol_old;                /* 0x1158 */
  uchar Ccol_no;                  /* 0x115A */
  uchar Tpage;                    /* 0x115B */
  uchar pad115C[4];
} OM_CC_WORK;

/* The part work, 0xBC bytes each (OM_WORK.pParts). */
typedef struct OM_PARTS {
  ulong Be_flg;          /* 0x00 */
  uchar pad4[0x74 - 0x4];
  short V0_x;            /* 0x74: BOMB_FREE */
  short V0_y;            /* 0x76 */
  short V0_z;            /* 0x78 */
  short G;               /* 0x7A */
  ushort Cnt0;           /* 0x7C */
  uchar pad7E[0x80 - 0x7E];
  short Gxz;             /* 0x80 */
  uchar pad82[0xA2 - 0x82];
  short Be_flg2;         /* 0xA2 */
  uchar padA4[0xBC - 0xA4];
} OM_PARTS;

typedef struct OM_SCD {
  uchar pad0[2];
  uchar Om_on;                    /* 0x02 */
  uchar pad3[0x20 - 0x3];
  ulong pSca;                     /* 0x20: ROOM.pSca */
} OM_SCD;

void Om_init(OM_WORK *pOm, ulong pTmd);
uchar *Om_PartsWork_set(OM_WORK *pOm, uchar *pFree);
void Om_PartsWork_link(OM_WORK *pOm, ulong p);
void Tex_chg_init(ulong Col_wk_no, OM_CC_PARTS *pCcp);
void Col_chg_init(ulong Col_wk_no, OM_CC_PARTS *pCcp);
void Tex_chg(void);
void Om_move(void);
void Om_push_ck(void);
void Om_explosion_set(OM_WORK *pOm, ulong a, ulong b);
void Om_move_00(OM_WORK *pOm);
void Om_move_01(OM_WORK *pOm);
void Om_move_04(OM_WORK *pOm);
void Om_move_02(OM_WORK *pOm);
void Om_move_03(OM_WORK *pOm);
void Om_move_05(OM_WORK *pOm);
void Om_trans(void);
void Em_drop_item(ENEMY_WORK *pEm, ulong Arg);
long Om_ck_oba(ENEMY_WORK *pEm, ulong W, ulong Mask, struct OM_ATD *pAt);
long Om_push(OM_ATD *pAt0, OM_ATD *pAt1);
long Om_push_ofs(OM_ATD *pAt0, OM_ATD *pAt1);
ulong Oba_box_ofs(OM_ATD *pAt, ulong Unused, OM_HIT *pHit);

static uchar Om_burst_tbl[16][4] = {{1, 1, 1, 1}, {0, 0, 0, 0}, {1, 1, 1, 1}};
OM_HIT_DAT Om_blast_dat2 = {0xC1, 0x1C, 2000, -2000, 12, 12, 1600, 1600, 150, 2000, 2000, 50};
OM_HIT_DAT Om_blast_dat3 = {0xC0, 0x1D, 1000, -2000, 12, 12, 800, 800, 150, 1400, 1400, 50};
static OM_HIT_DAT *Om_blast_tbl[4] = {0, 0, &Om_blast_dat2, &Om_blast_dat3};
short Om_fall_dir_x[3];
short Om_fall_dir_z[1];
ulong Hit_cnt[1];
ulong pHit_om[1];
short Pos_spd[1];
short Pos_spd_add[1];
short Om_Dir_spd[1];
short Dir_spd_add[1];
short Fall_spd[1];
short Dir_sum[1];
short Om_Ground[1];
ulong Om_Add_dir[2];
uchar In_water_flg[1];
short Pos_spd2[1];
short Pos_spd_add2[1];
short Om_Dir_spd2[1];
short Dir_spd_add2[1];
short Fall_spd2[1];
short Dir_sum2[1];
short Om_Add_dir2[4];
uchar In_water_flg2[1];
OM_CC_WORK Cc_work;

void Om_init(OM_WORK *pOm, ulong pTmd) {
  if (pOm->Type != OM_TYPE_TILE) {
    pOm->pAnim = pTmd + 4;
    pTmd += Get_le32((void *)pTmd);
  } else {
    DEBUG_NOP();
  }
  if (G.pOld_tmd != pTmd) {
    G.pOld_tmd = pTmd;
    Tmd_swap(pTmd);
    Mapping_tmd(pTmd, pOm->Tpage, pOm->Clut);
  }
  *(ulong *)&pOm->Routine_0 = 0;
  pOm->pTmd = pTmd;
  pOm->pTmd += 8;
  pOm->Poly_rgb = RGB24(128, 128, 128);
  if (pOm->Type == OM_TYPE_TILE) {
    G.pFree_work = Om_tile_init(pOm, G.pFree_work);
  } else {
    G.pFree_work = Om_PartsWork_set(pOm, G.pFree_work);
    Om_PartsWork_link(pOm, pOm->pAnim);
  }
}

uchar *Om_PartsWork_set(OM_WORK *pOm, uchar *pFree) {
  pOm->nParts = *(ulong *)(pOm->pTmd - 4);
  pOm->pParts = pFree;
  return pFree + pOm->nParts * 0xbc;
}

void Om_PartsWork_link(OM_WORK *pOm, ulong p) {
  PARTS_W *pP;
  uchar *pIdx2;
  uchar *pPos;
  ulong i;
  uchar *pIdx;
  PARTS_W *pTop;
  ulong nIdx;
  ulong pTmd;
  ulong n;
  ulong Cnt2;
  uchar Cnt;
  uchar *pTbl;
  uchar First;

  i = 0;
  n = pOm->nParts;
  pTop = pP = (PARTS_W *)pOm->pParts;
  pTmd = pOm->pTmd;
  if (pOm->Type == OM_TYPE_BREAK) {
    Cnt = Om_burst_tbl[pOm->Attribute & OM_BURST_MASK][0];
    First = Om_burst_tbl[pOm->Attribute & OM_BURST_MASK][1];
  } else {
    Cnt = 0;
  }
  pPos = (uchar *)p + 8;
  pIdx = pTbl = (uchar *)p + (Get_le32((void *)p) & 0xffff) / 4 * 4;
  nIdx = (ushort)Get_le32((void *)(p + 4));
  pP->pSuper = &pOm->Workm;
  pP->pOya_parts = (ulong *)pOm;
  while (n--) {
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
    NECK_FP(pP)->N_rot_y = 0;
    NECK_FP(pP)->N_rot_z = 0;
    NECK_FP(pP)->Add_dir_y = 0;
    NECK_FP(pP)->Add_dir_z = 0;
    NECK_FP(pP)->L_rot_y = 0;
    NECK_FP(pP)->L_rot_z = 0;
    pP->Be_flg = PBE_ACTIVE;
    *(short *)&pP->Workm.t[0] = 0;
    pP->Parts_no = i;
    pP->Be_flg2 = (BE2_DRAW | BE2_RIGID);
    if (Cnt && First == i) {
      pP->Be_flg2 = 0;
    }
    pP->pTmd = pTmd;
    if (!(pOm->Attr & 0x10)) {
      pP->Be_flg2 |= 8;
    }
    if (pOm->Attr & 2) {
      pP->Be_flg2 |= BE2_SEMI_TRANS;
    }
    pP->Old_x = pP->Pos_x = (short)Get_le16(pPos);
    pP->Old_y = pP->Pos_y = (short)Get_le16(pPos + 2);
    pP->Old_z = pP->Pos_z = (short)Get_le16(pPos + 4);
    pPos += 6;
    if (nIdx) {
      pIdx2 = pTbl + (Get_le32((void *)((ulong)pIdx)) >> 16);
      Cnt2 = (ushort)Get_le32((void *)((ulong)pIdx));
      while (Cnt2--) {
        pTop[*pIdx2].pSuper = &pP->Workm;
        pTop[*pIdx2].pOya_parts = (ulong *)pP;
        pIdx2++;
      }
      pIdx += 4;
      nIdx--;
    } else {
      pP->pSuper = pOm->pSuper;
      pP->pOya_parts = 0;
    }
    pP++;
    i++;
    pTmd += 0x18;
  }
  DCStoreRange(pOm->pParts, pOm->nParts * 0xbc);
}

void Tex_chg_init(ulong Col_wk_no, OM_CC_PARTS *pCcp) {
  OM_WORK *pOm;
  ulong i;
  GXT_RECT *pRect;

  pOm = pCcp->pOm;
  if (Cc_work.Tpage != pOm->Tpage) {
    Cc_work.Tpage = pOm->Tpage;
    pCcp = &Cc_work.Cc_parts[Col_wk_no];
    pCcp->Cc_num = pCcp->Cc_num + 1;
    pCcp->Cc_cnt = pCcp->Cc_wait;
    pCcp->Tex_x = (pOm->Tpage % 16) << 6;
    pCcp->Tex_y = (pOm->Tpage / 16) << 8;
    for (i = 0; i < 2; i++) {
      pRect = &pCcp->Rect[i];
      pRect->w = 0x20;
      pRect->h = 0x40;
    }
  }
}

void Col_chg_init(ulong Col_wk_no, OM_CC_PARTS *pCcp) {
  DPRINTF("------------------------------------------------Om MIZU\n");
  pCcp->Cc_ctr = 1;
  pCcp->Tex_x = 0;
  pCcp->Tex_y = 0;
}

#define TEX_X(p) ((p)->Tex_x + (((p)->Cc_cnt / (p)->Cc_wait) / 4 << 5))
#define TEX_Y(p) ((p)->Tex_y + (((p)->Cc_cnt / (p)->Cc_wait) % 4 << 6))

static inline void Col_chg(OM_CC_PARTS *pCc, OM_WORK *pOm) {
  uchar *pPoly;
  ulong nPoly;
  char d;

  d = d;
  nPoly = nPoly;
  nPoly = Swap_half32(*(ulong *)(pOm->pTmd + 0x14)) >> 16;
  pPoly = *(uchar **)(pOm->pTmd + 0x10);
  do {
    if (pPoly[1] < pCc->Cc_num) {
      d = pCc->Cc_num - pPoly[1];
      pPoly[1] = pPoly[9] = 0xc0 - d;
      pPoly[5] = pPoly[13] = 0xff - d;
    } else {
      pPoly[1] = pPoly[9] -= pCc->Cc_num;
      pPoly[5] = pPoly[13] -= pCc->Cc_num;
    }
    pPoly += 0x10;
  } while (--nPoly);
}

void Tex_chg(void) {
  void SetDrawMove();
  uchar *pPkt;
  ulong Ofs;
  ulong n;
  uchar *pDb;
  ulong i;
  ulong Ctr;
  OM_CC_PARTS *pCc;
  GXT_RECT *pRect;
  OM_WORK *pOm;

  DPRINTF("------------------------Tex_chg\n");
  i = i = i;
  Ofs = Ofs;
  pPkt = pPkt;
  n = Cc_work.Ccol_no;
  if (n) {
    Ofs = G.Cbuf_id;
    pDb = &G.Ot2[G.Cbuf_id * 32];
    pCc = Cc_work.Cc_parts;
    i = 0;
    do {
      if (pCc->Be_flg & CCF_TEX) {
        pPkt = pCc->Dr_move[Ofs];
        pRect = &pCc->Rect[Ofs];
        Ctr = pCc->Cc_ctr;
        switch (Ctr) {
        case 0:
          pRect->x = (pCc->Cc_num / 4) << 5;
          pRect->y = (pCc->Cc_num % 4) << 6;
          break;
        case 1:
          pRect->x = TEX_X(pCc);
          pRect->y = TEX_Y(pCc);
          if (pCc->Cc_cnt != pCc->Cc_num * pCc->Cc_wait - 1) {
            pCc->Cc_cnt++;
          }
          break;
        case 2:
          pRect->x = TEX_X(pCc);
          pRect->y = TEX_Y(pCc);
          pCc->Cc_cnt++;
          if (pCc->Cc_cnt == pCc->Cc_num * pCc->Cc_wait) {
            pCc->Cc_cnt = pCc->Cc_wait;
          }
          break;
        case 3:
          pRect->x = TEX_X(pCc);
          pRect->y = TEX_Y(pCc);
          pCc->Cc_cnt++;
          if (pCc->Cc_cnt == pCc->Cc_num * pCc->Cc_wait) {
            pCc->Cc_cnt -= pCc->Cc_wait;
            pCc->Cc_ctr = 4;
          }
          break;
        case 4:
          pCc->Cc_cnt--;
          pRect->x = TEX_X(pCc);
          pRect->y = TEX_Y(pCc);
          if (pCc->Cc_cnt == pCc->Cc_wait) {
            pCc->Cc_cnt += pCc->Cc_wait;
            pCc->Cc_ctr = 3;
          }
          break;
        }
        SetDrawMove(pPkt, pRect, pCc->Tex_x, pCc->Tex_y);
        Gxt_vram_copy((GXT_RECT *)pRect, pCc->Tex_x, pCc->Tex_y);
      }
      if (pCc->Be_flg & CCF_COL) {
        pOm = pCc->pOm;
        if (pCc->Cc_cnt) {
          if (pCc->Cc_cnt != pCc->Tex_y) {
            pCc->Tex_y++;
            goto Next;
          }
          pCc->Tex_y = 0;
        }
        Col_chg(pCc, pOm);
      Next:
        if (pCc->Tex_x++ == 50) {
          pCc->Tex_x = 0;
          pCc->Cc_ctr = 1 - pCc->Cc_ctr;
        } else if (pCc->Cc_ctr) {
          pOm->Pos_y += pCc->Cc_wait;
        } else {
          pOm->Pos_y -= pCc->Cc_wait;
        }
      }
      pCc++;
    } while (++i < n);
  }
}

void *Om_move_tbl[6] = {Om_move_00, Om_move_01, Om_move_02, Om_move_03, Om_move_04, Om_move_05};

void Om_move(void) {
  GAME_WORK *pG;
  OM_WORK *pOm;

  pG = &G;
  if (((struct OM_SCD *)pG->pRoom)->Om_on && !(G.Stop_flg & STOP_OM)) {
    G.Status_flg &= ~STAT_PUSHING;
    Hit_cnt[0] = 0;
    pHit_om[0] = 0;
    Tex_chg();
    for (pOm = pG->Ob_model; pOm != pG->pObj_work_end; pOm++) {
      ((void (*)(OM_WORK *))Om_move_tbl[pOm->Routine_0])(pOm);
    }
    Om_push_ck();
  }
}

void Om_push_ck(void) {
  OM_WORK *pOm;
  short Bak_pos_x;
  short Bak_pos_z;

  if (Hit_cnt[0] == 1 && pHit_om[0]) {
    pOm = (OM_WORK *)pHit_om[0];
    if (!(pOm->Be_flg & BE_NO_OBA) && (pOm->Be_flg & BE_PUSHABLE)) {
      pOm->Push_cnt++;
      Bak_pos_x = pOm->Pos_x;
      Bak_pos_z = pOm->Pos_z;
      if (pOm->Push_cnt > 5) {
        if (pOm->At_sca_info & SCAF_HIT_WALL) {
          pOm->Push_cnt = 0;
        } else {
          Hit_cnt[0] = 0;
          if (Hit_cnt[0]) {
            pOm->Push_cnt = 0;
          } else {
            G.Status_flg |= STAT_PUSHING;
            if (pOm->Push_cnt != 6) {
              pOm->Push_cnt = 7;
              return;
            }
          }
        }
      }
      pOm->Pos_x = Bak_pos_x;
      pOm->Pos_z = Bak_pos_z;
    }
  }
}

void Om_explosion_set(OM_WORK *pOm, ulong a, ulong b) {
  PARTS_W *pP;
  ushort R;
  ushort Dir;
  ulong Kage;
  SVECTOR v;
  OM_ESP_SET Set;

  pP = (PARTS_W *)pOm->pParts;
  v.vx = pP->Pos_x;
  v.vy = pP->Pos_y - 1000;
  v.vz = pP->Pos_z;
  pP = (PARTS_W *)pOm->pParts;
  switch (pOm->Attribute & OM_BURST_MASK) {
  case OM_BURST_BARREL:
    Esp_call(ESP_BIT(0, 0, 0, ESP_EXPLOSION), ESP_MAG_DIR(0x1000, pOm->Cdir_y), &pP->Workm, &v, 0);
    Kage_work_set((ulong **)&Kage, 0, 0x3e803e8, 0, pOm->Workm.t);
    MulKage((KAGE_WORK *)Kage, (short)(pOm->nFloor * -1800), 0, 0);
    break;
  case OM_BURST_FRONT:
    Esp_call(ESP_BIT(0, 0, 3, ESP_EXPLOSION), ESP_MAG_DIR(0x1000, pOm->Cdir_y), &pP->Workm, &v, 0);
    break;
  case OM_BURST_FRAGMENTS:
    v.vx = pP->Pos_x;
    v.vy = pP->Pos_y;
    v.vz = pP->Pos_z;
    Dir = pOm->Cdir_y;
    R = (char)Rnd() * 8 + 0x3000;
    Esp_call(ESP_BIT(0, 0, 0xA, 0x27), (R << 16) | Dir, &pP->Workm, &v, 0);
    R = (char)Rnd() * 8 + 0x2000;
    R = (char)Rnd() * 8 + 0x3000;
    Esp_call(ESP_BIT(0, 0, 0xC, 0x27), ESP_MAG_DIR(R, Dir + 0x554), &pP->Workm, &v, 0);
    R = (char)Rnd() * 8 + 0x2000;
    Esp_call(ESP_BIT(0, 0, 0xA, 0x27), ESP_MAG_DIR(R, Dir + 0x7fe), &pP->Workm, &v, 0);
    R = (char)Rnd() * 8 + 0x3000;
    R = (char)Rnd() * 8 + 0x2000;
    Esp_call(ESP_BIT(0, 0, 0xC, 0x27), ESP_MAG_DIR(R, Dir + 0xd52), &pP->Workm, &v, 0);
    Snd_se_stad(0x10213, (struct SND_POS *)&pOm->Pos_x, 0, 0);
    break;
  case OM_BURST_CRASH:
    v.vx = pP->Pos_x + 800;
    v.vy = pP->Pos_y;
    v.vz = pP->Pos_z;
    Esp_call(ESP_BIT(0, 0, 0x29, ESP_SMOKE), ESP_MAG_DIR(0x3000, 0), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x25, ESP_SMOKE), ESP_MAG_DIR(0x4000, 0), &pP->Workm, &v, 0);
    v.vx = pP->Pos_x;
    v.vy = pP->Pos_y;
    v.vz = pP->Pos_z + 800;
    Esp_call(ESP_BIT(0, 0, 0x29, ESP_SMOKE), ESP_MAG_DIR(0x3000, 1836), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x25, ESP_SMOKE), ESP_MAG_DIR(0x4000, 1836), &pP->Workm, &v, 0);
    v.vx = pP->Pos_x;
    v.vy = pP->Pos_y;
    v.vz = pP->Pos_z - 1200;
    Esp_call(ESP_BIT(0, 0, 0x29, ESP_SMOKE), ESP_MAG_DIR(0x3000, ANG_180), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x25, ESP_SMOKE), ESP_MAG_DIR(0x4000, ANG_180), &pP->Workm, &v, 0);
    v.vx = pP->Pos_x - 800;
    v.vy = pP->Pos_y;
    v.vz = pP->Pos_z;
    Esp_call(ESP_BIT(0, 0, 0x29, ESP_SMOKE), ESP_MAG_DIR(0x3000, 2844), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x25, ESP_SMOKE), ESP_MAG_DIR(0x4000, 2844), &pP->Workm, &v, 0);
    v.vx = pP->Pos_x - 500;
    v.vy = pP->Pos_y - 800;
    v.vz = pP->Pos_z + 500;
    Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x3000, ANG_135), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x11, ESP_SMOKE), ESP_MAG_DIR(0x4000, ANG_135), &pP->Workm, &v, 0);
    v.vx = pP->Pos_x + 500;
    v.vy = pP->Pos_y - 800;
    v.vz = pP->Pos_z - 500;
    Esp_call(ESP_BIT(0, 0, 0x15, ESP_SMOKE), ESP_MAG_DIR(0x3000, ANG_180), &pP->Workm, &v, 0);
    Esp_call(ESP_BIT(4, 0, 0x11, ESP_SMOKE), ESP_MAG_DIR(0x4000, ANG_180), &pP->Workm, &v, 0);
    v.vx = pOm->Pos_x;
    v.vy = pOm->Pos_y;
    v.vz = pOm->Pos_z;
    Snd_se_stad(0x10202, (struct SND_POS *)&pOm->Pos_x, 0, 0);
    Rumble_pulse(3, 3);
    Rumble_set(4, 96, 0);
    Rumble_set(8, 255, 4);
    Rumble_ramp(8, 192, 0, 12);
    Set.pPos = &pOm->Pos_x;
    Set.Ofs_x = 0;
    Set.Ofs_y = 0;
    Set.Ofs_z = 0;
    Set.Dir = 0;
    pOm->Attribute & 0xF;
    Blast_at_ck(&Set, Om_blast_tbl[pOm->Attribute & 0xF]);
    Blast_at_ck_obj(&Set, Om_blast_tbl[pOm->Attribute & 0xF]);
    break;
  }
  pOm->At_no = 0;
  pOm->Routine_0 = 3;
  pOm->Routine_1 = 1;
  pOm->Routine_2 = 0;
}

void Om_move_00(OM_WORK *pOm) {
  GAME_WORK *pG;
  ushort *pFlg;

  pG = &G;
  pFlg = G.pOm_flg[0];
  if (pOm->Be_flg & BE_ACTIVE) {
    if (((ENEMY_WORK *)pG->Player)->Routine_1 != PL_MV_WALK && ((ENEMY_WORK *)pG->Player)->Routine_1 != PL_MV_PUSH) {
      pOm->Push_cnt = 0;
    }
    if (pOm->At_sca_info & SCAF_HIT_OBA && pOm->At_em_flg & 0x8000) {
      Hit_cnt[0]++;
      if (((ENEMY_WORK *)pG->Player)->nFloor == pOm->nFloor) {
        pHit_om[0] = (ulong)pOm;
      }
    }
    if (pOm->Type & OM_TYPE_BREAK) {
      pFlg = G.pOm_flg[pOm->Sca_id];
      if (*pFlg == 0xFF) {
        switch (pOm->Attribute & OM_HIT_MASK) {
        case OM_HIT_BREAK:
          Om_explosion_set(pOm, 1, 1);
          break;
        case OM_HIT_FALL:
          pOm->Routine_0 = 1;
          break;
        case OM_HIT_STAY:
          break;
        }
        Flg_on(G.Sca_flg, pOm->Flg_no);
        return;
      }
    }
  }
}

void Om_move_01(OM_WORK *pOm) {
  short Om_ground;
  short Pos_spd;
  short Pos_spd_add;
  short Fall_spd;

  Om_ground = pOm->Om_ground;
  Pos_spd = pOm->Pos_spd;
  Pos_spd_add = pOm->Pos_spd_add;
  Fall_spd = pOm->Fall_spd;
  switch (pOm->Routine_1) {
  case 0:
    pOm->Pos_spd = pOm->Pos_spd_add = 13;
    pOm->Fall_spd = 0;
    pOm->Routine_1 = 1;
    pOm->Routine_2 = 0;
  case 1:
    pOm->Pos_spd += pOm->Pos_spd_add;
    pOm->Routine_2++;
    if (pOm->Routine_2 > 1) {
      pOm->Pos_spd_add = 0;
      pOm->Pos_y += pOm->Fall_spd;
      pOm->Fall_spd += 45;
      if (pOm->Routine_2 == 13) {
        pOm->Om_ground = Sca_get_ground((VECTOR *)&pOm->Pos_x, 450, 0, 0);
        pOm->Old_x = pOm->Pos_x;
        pOm->Old_z = pOm->Pos_z;
        pOm->nFloor = pOm->Om_ground / -1800;
      }
      if (pOm->Pos_y > pOm->Om_ground) {
        pOm->Pos_y = pOm->Om_ground;
        pOm->Routine_1 = 2;
      }
    } else {
      pOm->Pos_y += pOm->Pos_spd / 3;
    }
    if (pOm->At_em_flg) {
      Om_explosion_set(pOm, 0, 0);
    }
    break;
  case 2:
    pOm->Pos_y -= 30;
    pOm->Routine_1++;
    Om_explosion_set(pOm, 0, 0);
    pOm->Routine_1 = 0;
    break;
  case 3:
    pOm->Pos_y += 30;
    pOm->Type = 0;
    pOm->Routine_0 = 0;
    pOm->Routine_1 = 0;
    break;
  }
}

void Om_move_04(OM_WORK *pOm) {
  char *pAot;
  SVECTOR v;

  pAot = (char *)G.Sce_aot[AOT_SLOT_LAST];
  switch (pOm->Routine_1) {
  case 0:
    if (pOm->Routine_2) {
      pOm->Routine_2--;
      break;
    }
    pOm->Be_flg &= ~BE_NO_DRAW;
    pOm->Routine_1++;
    break;
  case 1:
    Dir_sum[0] = 0;
    Pos_spd[0] = Pos_spd_add[0] = 13;
    Om_Dir_spd[0] = 0;
    Dir_spd_add[0] = 8;
    ((short *)Om_Add_dir)[0] = 0;
    ((short *)Om_Add_dir)[1] = 0;
    ((short *)Om_Add_dir)[2] = 0;
    Fall_spd[0] = 0;
    In_water_flg[0] = 0;
    pOm->pSuper = &IDMATRIX;
    ((PARTS_W *)pOm->pParts)->pOya_parts = (ulong *)&IDMATRIX;
    pOm->Pos_x = ((PARTS_W *)pOm->pParts)->Workm.t[0];
    pOm->Pos_y = ((PARTS_W *)pOm->pParts)->Workm.t[1];
    pOm->Pos_z = ((PARTS_W *)pOm->pParts)->Workm.t[2];
    pOm->Routine_1 = 2;
    pOm->Routine_2 = 0;
  case 2:
    pOm->Pos_x += Pos_spd[0] * Om_fall_dir_x[0];
    pOm->Pos_z += Pos_spd[0] * Om_fall_dir_z[0];
    if (Dir_sum[0] < 0x400) {
      Dir_sum[0] += Om_Dir_spd[0];
      if (Dir_sum[0] > 0x400) {
        Om_Dir_spd[0] = Om_Dir_spd[0] - (Dir_sum[0] - 0x400);
      }
      ((short *)Om_Add_dir)[0] = Om_Dir_spd[0] * -Om_fall_dir_z[0];
      ((short *)Om_Add_dir)[2] = Om_Dir_spd[0] * Om_fall_dir_x[0];
    } else {
      ((short *)Om_Add_dir)[0] = ((short *)Om_Add_dir)[2] = 0;
    }
    Om_Dir_spd[0] += Dir_spd_add[0];
    Pos_spd[0] += Pos_spd_add[0];
    pOm->Routine_2++;
    if (pOm->Routine_2 > 12) {
      Pos_spd_add[0] = 0;
      pOm->Pos_y += Fall_spd[0];
      Fall_spd[0] += 0xa0;
      if (pOm->Routine_2 == 13) {
        Om_Ground[0] = Sca_get_ground((VECTOR *)&pOm->Pos_x, 0x1c2, 0x200, 0);
        pOm->Old_x = pOm->Pos_x;
        pOm->Old_z = pOm->Pos_z;
        pOm->nFloor = Om_Ground[0] / -1800;
      }
      if (pOm->Pos_y > Om_Ground[0]) {
        pOm->Pos_y = Om_Ground[0];
        pOm->Routine_1 = 3;
      }
    } else {
      pOm->Pos_y += Pos_spd[0] / 3;
    }
    break;
  case 3:
    pOm->Pos_y -= 30;
    pOm->Pos_x += Om_fall_dir_x[0] * 20;
    pOm->Pos_z += Om_fall_dir_z[0] * 20;
    ((short *)Om_Add_dir)[0] = Om_fall_dir_z[0] * -30;
    ((short *)Om_Add_dir)[2] = Om_fall_dir_x[0] * 30;
    pOm->Routine_1++;
    break;
  case 4:
    pOm->Pos_y += 30;
    pOm->Pos_x += Om_fall_dir_x[0] * 20;
    pOm->Pos_z += Om_fall_dir_z[0] * 20;
    ((short *)Om_Add_dir)[0] = Om_fall_dir_z[0] * 30;
    ((short *)Om_Add_dir)[2] = Om_fall_dir_x[0] * -30;
    v.vx = 0;
    v.vy = -400;
    v.vz = 0;
    Esp_call(ESP_BIT(0, 0, 7, ESP_FIRE), ESP_MAG_DIR(0x2800, 0), (MATRIX *)pOm->M, &v, 0);
    pAot[0] = AOT_ID_ITEM;
    pAot[2] = pOm->Pos_y / -1800;
    G.Drop_rec[G.nDrop_rec - 1].Pos[0] = pOm->Pos_x;
    G.Drop_rec[G.nDrop_rec - 1].Pos[1] = pOm->Pos_y;
    G.Drop_rec[G.nDrop_rec - 1].Pos[2] = pOm->Pos_z;
    pOm->Routine_0 = 0;
    pOm->Routine_1 = 0;
    break;
  }
  Rot_add_matrix(&pOm->Pos_x, &pOm->Cdir_x, (MATRIX *)pOm->M, (SVECTOR *)Om_Add_dir);
}

void Om_move_02(OM_WORK *pOm) {
  switch (pOm->Routine_1) {
  case 0:
    Dir_sum2[0] = 0;
    Pos_spd2[0] = Pos_spd_add2[0] = 13;
    Om_Dir_spd2[0] = 0;
    Dir_spd_add2[0] = 16;
    Om_Add_dir2[0] = 0;
    Om_Add_dir2[1] = 0;
    Om_Add_dir2[2] = 0;
    Fall_spd2[0] = 0;
    In_water_flg2[0] = 0;
    pOm->Routine_1 = 1;
    pOm->Routine_2 = 0;
  case 1:
    pOm->Pos_x += Pos_spd2[0] * Om_fall_dir_x[0];
    pOm->Pos_z += Pos_spd2[0] * Om_fall_dir_z[0];
    if (Dir_sum2[0] < 1024) {
      Dir_sum2[0] += Om_Dir_spd2[0];
      if (Dir_sum2[0] > 1024) {
        Om_Dir_spd2[0] -= Dir_sum2[0] - 1024;
      }
      Om_Add_dir2[0] = Om_Dir_spd2[0] * -Om_fall_dir_z[0];
      Om_Add_dir2[2] = Om_Dir_spd2[0] * Om_fall_dir_x[0];
    } else {
      Om_Add_dir2[0] = Om_Add_dir2[2] = 0;
    }
    Om_Dir_spd2[0] += Dir_spd_add2[0];
    Pos_spd2[0] += Pos_spd_add2[0];
    pOm->Routine_2++;
    if (pOm->Routine_2 > 15) {
      Pos_spd_add2[0] = 0;
      pOm->Routine_0 = 0;
      pOm->Routine_1 = 0;
    }
    break;
  }
  Rot_add_matrix(&pOm->Pos_x, &pOm->Cdir_x, (MATRIX *)pOm->M, (SVECTOR *)Om_Add_dir2);
}

void Om_move_03(OM_WORK *pOm) {
  OM_PARTS *pP;
  uchar Cnt;
  uchar No;
  ulong n;
  ulong i;
  OM_ESP_SET Set;

  pP = (OM_PARTS *)pOm->pParts;
  i = 0;
  Cnt = Om_burst_tbl[pOm->Attribute & OM_BURST_MASK][2];
  No = Om_burst_tbl[pOm->Attribute & OM_BURST_MASK][3];
  if (pOm->Routine_1) {
    pOm->Routine_1--;
    return;
  }
  switch (pOm->Routine_2) {
  case 0:
    DPRINTF("0 pOm->Type %d\n");
    n = pOm->nParts;
    do {
      if (Cnt) {
        if (i++ == No) {
          Cnt--;
          No++;
          pP->Be_flg |= PBE_KEEP_WORKM;
          pP->Be_flg2 |= (BE2_DRAW | BE2_RIGID | BE2_BOMB);
        } else {
          pP->Be_flg2 = 0;
        }
      } else {
        pP->Be_flg |= PBE_KEEP_WORKM;
        pP->Be_flg2 |= (BE2_DRAW | BE2_RIGID | BE2_BOMB);
      }
      pP->V0_x = pOm->Cdir_y + ANG_180;
      pP->Cnt0 = 0x8000;
      pP->V0_z = 0;
      pP->V0_y = 0;
      pP->G = 0;
      pP->Gxz = 0;
      pP++;
    } while (--n);
    pOm->unk130 = 0x101020;
    pOm->Routine_2 = 1;
    pOm->Routine_3 = 10;
    break;
  case 1:
    DPRINTF("1 pOm->Type %d\n");
    if (--pOm->Routine_3) {
      Set.pPos = &pOm->Pos_x;
      Set.Ofs_x = 0;
      Set.Ofs_y = 0;
      Set.Ofs_z = 0;
      Set.Dir = 0;
      pOm->Attribute & 0xF;
      Blast_at_ck(&Set, Om_blast_tbl[pOm->Attribute & 0xF]);
      Blast_at_ck_obj(&Set, Om_blast_tbl[pOm->Attribute & 0xF]);
    } else {
      pOm->Routine_2 = 2;
    }
    break;
  case 2:
    break;
  }
}

void Om_move_05(OM_WORK *pOm) {
  switch (pOm->Routine_1) {
    case 0:
      *G.pOm_flg[pOm->Sca_id] = 0xff;
      pOm->Routine_1 = 1;
      break;
    case 1:
      break;
    case 2:
      *G.pOm_flg[pOm->Sca_id] = 0;
      pOm->Routine_0 = 0;
      pOm->Routine_1 = 0;
      break;
  }
}

void Om_trans(void) {
  OM_WORK *pOm;
  ulong i;
  ulong n;
  ulong Id;
  ulong Flg;
  MATRIX Mtx;

  Flg = 0;
  n = ((struct OM_SCD *)G.pRoom)->Om_on;
  if (((struct OM_SCD *)G.pRoom)->Om_on) {
    Sys_work.Draw_flg |= 4;
    i = 0;
    while (i < n) {
      pOm = &G.Ob_model[i];
      G.pEm = (struct ENEMY_WORK *)pOm;
      i++;
      if (!(pOm->Be_flg & BE_ACTIVE)) {
        continue;
      }
      if (pOm->Be_flg & BE_NO_DRAW) {
        continue;
      }
      RotMatrix((SVECTOR *)&pOm->Cdir_x, (MATRIX *)pOm->M);
      CompM(pOm->pSuper, (MATRIX *)pOm->M, &pOm->Workm);
      Set_light(pOm->Workm.t);
      Light_mtx_save(i + 0xbf);
      SetColorMatrix(&COLORMATRIX);
      if (pOm->Type == OM_TYPE_RAISED) {
        pOm->Workm.t[1] -= 900;
      }
      if (!(G.System_flg & SYS_MERCENARIES)) {
        Id = Room_id_get(1);
        if (Id == 0x10100 && i == 1) {
          pOm->Workm.t[1] -= 150;
          pOm->Workm.t[2] += 100;
        } else if (Id == 0x80214 && i == 8) {
          pOm->Workm.t[0] += 40;
          pOm->Workm.t[1] -= 20;
          pOm->Workm.t[2] -= 40;
        } else if (Id == 0x10402 && i == 3) {
          pOm->Workm.t[0] -= 300;
          pOm->Workm.t[1] -= 60;
          pOm->Workm.t[2] -= 80;
        }
      }
      if (pOm->Type == OM_TYPE_TILE) {
        MulMatrix0(&LIGHTMATRIX, &pOm->Workm, &Mtx);
        SetLightMatrix(&Mtx);
        CompM(&GsWSMATRIX, &pOm->Workm, &Mtx);
        SetRotMatrix(&Mtx);
        SetTransMatrix(&Mtx);
        Om_tile_trans(pOm, 1);
      } else {
        Joint_trans2((ENEMY_WORK *)pOm, (PARTS_W *)pOm->pParts, pOm->Be_flg, pOm->Workm.t);
        pOm->Be_flg &= ~BE_FRAME_MASK;
      }
      Gxm_om_draw_req(pOm, i - 1, 0, 0);
      pOm->Old_x = pOm->Pos_x;
      pOm->Old_y = pOm->Pos_y;
      pOm->Old_z = pOm->Pos_z;
    }
  }
}

void Em_drop_item(ENEMY_WORK *pEm, ulong Arg) {
  OM_WORK *pOm;
  ENEMY_WORK **ppEm;
  uchar *pAot;
  ulong n;
  ENEMY_WORK *pEm2;
  ulong i;

  pAot = (uchar *)G.Sce_aot[AOT_SLOT_LAST];
  G.Status_flg &= ~STAT_DROP_ITEM;
  for (ppEm = &G.pEnemy[2], i = 0; ppEm != G.pEnemy_end; ppEm++, i++) {
    pEm2 = *ppEm;
    if (pEm2->Id == pEm->Id) {
      break;
    }
  }
  for (n = 0, pOm = G.Ob_model; pOm != G.pObj_work_end; pOm++, n++) {
    if ((pOm->Be_flg & BE_ACTIVE) && pOm->Type == OM_TYPE_DROP_ITEM) {
      break;
    }
  }
  pAot[3] = n | AOT_SUPER_ON;
  G.Drop_rec[G.nDrop_rec].Flg = 1;
  G.Drop_rec[G.nDrop_rec].Item_id = Swap16(*(ushort *)(pAot + 0xc));
  G.Drop_rec[G.nDrop_rec].Room = G.Room_no | (G.Stage_no + 1) << 8;
  G.Drop_rec[G.nDrop_rec].Pos[0] = pEm->Pos_x;
  G.Drop_rec[G.nDrop_rec].Pos[1] = pEm->Pos_y;
  G.Drop_rec[G.nDrop_rec].Pos[2] = pEm->Pos_z;
  pOm->Routine_0 = 4;
  pOm->Routine_1 = 0;
  pOm->Routine_2 = Arg;
  G.nDrop_rec++;
}

long Om_ck_oba(ENEMY_WORK *pEm, ulong W, ulong Mask, OM_ATD *pAt) {
  ulong Sca_get_area(short x, short z);
  OM_ATD *pAt2;
  OM_HIT *pHit;
  OM_HIT *pH;
  ulong Zone;
  long Type;
  long Unused;
  ulong Scd20;

  Scd20 = ((struct OM_SCD *)G.pRoom)->pSca;
  pHit = (OM_HIT *)((char *)&Oba_work + 8);
  pH = pHit;
  Zone = Sca_get_area(pAt->Pos_x, pAt->Pos_z);
  for (; pH->Floor != 0xFFFFFFFF; pHit++, pH = pHit) {
    if ((pH->Type & Zone) != Zone || !(pH->Id & Mask) || pAt == pHit->pAt) {
      continue;
    }
    pAt2 = pHit->pAt;
    if (pHit->At_type == 3) {
      if (pEm->Be_flg & BE_NO_PUSH) {
        continue;
      }
      if ((pEm->Be_flg | pAt2->pEm->Be_flg) & BE_NO_OMA) {
        continue;
      }
    } else {
      if (pEm->Be_flg & BE_NO_PUSH || (pEm->Be_flg | pAt2->pEm->Be_flg) & BE_NO_OBA || pAt2->pEm->Be_flg & BE_NO_OMA) {
        continue;
      }
      if (!pAt2->At_type && (PL->Routine_1 == PL_MV_UPDOWN || PL->Routine_1 == PL_MV_JUMP_DOWN)) {
        continue;
      }
    }
    if (pAt->pEm->Be_flg & pAt2->pEm->Be_flg & BE_GRAB) {
      continue;
    }
    Unused = 0;
    Type = pH->Id & 0xF;
    if (Type < 2 && (pAt->Pos_y - pAt->At_h >= pAt2->Pos_y || pAt->Pos_y <= pAt2->Pos_y - pAt2->At_h)) {
      continue;
    }
    if (Type == 0 && !pAt2->At_type && pAt->pEm->Be_flg & BE_PUSHABLE && !pAt2->pEm->Damage_cnt && !Om_push(pAt, pAt2)) {
      pAt->Sca_info |= SCAF_PUSH_OK;
    }
  }
  return 0;
}

long Om_push(OM_ATD *pAt0, OM_ATD *pAt1) {
  long Hit;
  long X0;
  long Z0;
  long Em_x0;
  long Em_z0;
  long X1;
  long Z1;
  long Em_x1;
  long Em_z1;
  ENEMY_WORK *pEm;

  X0 = pAt0->Pos_x;
  Z0 = pAt0->Pos_z;
  Em_x0 = pAt0->pEm->Pos_x;
  Em_z0 = pAt0->pEm->Pos_z;
  X1 = pAt1->Pos_x;
  Z1 = pAt1->Pos_z;
  Em_x1 = pAt1->pEm->Pos_x;
  Em_z1 = pAt1->pEm->Pos_z;
  Hit = Om_push_ofs(pAt0, pAt1);
  pEm = pAt0->pEm;
  Hit = Sca_ck_hit(pEm, pAt0->At_w, 0x4000, pAt0);
  if (Hit || !(G.Status_flg & STAT_PUSHING) || pAt1->pEm->Damage_cnt) {
    pAt0->Pos_x = X0;
    pAt0->Pos_z = Z0;
    pAt0->pEm->Pos_x = Em_x0;
    pAt0->pEm->Pos_z = Em_z0;
    pAt1->Pos_x = X1;
    pAt1->Pos_z = Z1;
    pAt1->pEm->Pos_x = Em_x1;
    pAt1->pEm->Pos_z = Em_z1;
  } else {
    pAt0->At_em_flg |= 0x8000 >> pAt1->Em_no;
    pAt0->At_em_no = pAt1->Em_no;
    pAt0->Sca_info |= SCAF_HIT_OBA;
    pAt1->At_em_flg |= 0x8000 >> pAt0->Em_no;
    pAt1->At_em_no = pAt0->Em_no;
    pAt1->Sca_info |= SCAF_HIT_OBA;
  }
  return Hit;
}

long Om_push_ofs(OM_ATD *pAt0, OM_ATD *pAt1) {
  long Sum;
  long Ovl_x;
  long Ovl_z;
  long Dx;
  long Dz;

  Sum = pAt0->At_w + pAt1->At_w;
  if (__abs(pAt0->Pos_x - pAt1->Old_x) >= Sum) {
    Dx = pAt0->Pos_x - pAt1->Pos_x;
    if (__abs(Dx) < Sum) {
      Ovl_x = Sum - __abs(Dx);
      pAt0->Pos_x += Dx > 0 ? Ovl_x : -Ovl_x;
      pAt0->pEm->Pos_x += Dx > 0 ? Ovl_x : -Ovl_x;
      return 1;
    }
  }
  Sum = pAt0->At_d + pAt1->At_d;
  if (__abs(pAt0->Pos_z - pAt1->Old_z) >= Sum) {
    Dz = pAt0->Pos_z - pAt1->Pos_z;
    if (__abs(Dz) < Sum) {
      Ovl_z = Sum - __abs(Dz);
      pAt0->Pos_z += Dz > 0 ? Ovl_z : -Ovl_z;
      pAt0->pEm->Pos_z += Dz > 0 ? Ovl_z : -Ovl_z;
      return 1;
    }
  }
  return 0;
}

ulong Oba_box_ofs(OM_ATD *pAt, ulong Unused, OM_HIT *pHit) {
  SCA_WORK *pW;
  long t;
  long X;
  long Z;
  long Dir;
  long dX;
  long dZ;
  long Flg;
  long Old_x;
  long Old_z;
  long X0;
  long Z0;

  Flg = 0;
  pW = &Sca_work;
  X0 = pHit->X0;
  Z0 = pHit->Z0;
  pW->Pos_x = X = pAt->Pos_x;
  pW->Pos_z = Z = pAt->Pos_z;
  pW->Old_x = Old_x = pAt->Old_x;
  pW->Old_z = Old_z = pAt->Old_z;
  if (((X - Old_x) | (Z - Old_z)) == 0) {
    Flg = 1;
  }
  Dir = ((X - Old_x) & 0x80000000) >> 31;
  Dir |= ((Z - Old_z) & 0x80000000) >> 30;
  dX = pHit->X1 + pAt->At_w - X + 1;
  t = pHit->X0 - pAt->At_w - X - 1;
  if (!Flg) {
    if (!(Dir & 1)) {
      dX = t;
    }
  } else if (dX > t * -1) {
    dX = t;
  }
  dZ = pHit->Z1 + pAt->At_d - Z + 1;
  t = pHit->Z0 - pAt->At_d - Z - 1;
  if (!Flg) {
    if (!(Dir & 2)) {
      dZ = t;
    }
  } else if (dZ > t * -1) {
    dZ = t;
  }
  return Sca_hosei_box(pAt, dX, dZ, (SCA_DATA *)pHit);
}
