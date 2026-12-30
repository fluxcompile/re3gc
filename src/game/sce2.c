#include "types.h"
#include "main_work.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "pad_key.h"
#include "room.h"
#include "sce.h"
#include "st_work.h"
#include "status.h"
#include "sub.h"
#include "esp_work.h"
#include "game_data.h"
#include "moji_work.h"
#include "sys_flg.h"
#include "esp.h"
#include "oba.h"
#include "screens.h"
#include "libgte.h"
#include "em_func.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "joint.h"
#include "misc_bgm.h"
#include "pl_mv05.h"
#include "root_ck.h"
#include "sce0.h"
#include "em_set.h"
#include "om.h"
#include "item_id.h"
#include "em_id.h"

/* Scenario script opcodes: objects, lights, AOTs, player control, enemies, items, flags. */

typedef struct LIGHT {
  uchar pad0[4];
  uchar Col[4][3];        /* 0x04 */
  short Pos[3][3];        /* 0x10 */
  ushort L[3];            /* 0x22 */
} LIGHT;

#define ROOM_LIGHT(n) (((LIGHT *)((ulong *)G.pRoom->pLight + (G.pRoom->pLight->Ofs >> 2)))[n])

MATRIX *Get_matrix(char Work_kind, long Work_no);
ulong Sce_espr_on(SCE_TASK *);
ulong Sce_espr_on2(SCE_TASK *);
ulong Sce_espr3d_on(SCE_TASK *);
ulong Sce_espr3d_on2(SCE_TASK *);
ulong Sce_espr_kill(SCE_TASK *);
ulong Sce_espr_kill_mat(SCE_TASK *);
ulong Sce_espr_control(SCE_TASK *);
ulong Plc_dest(SCE_TASK *);
ulong Plc_neck(SCE_TASK *);
ulong Parts_set(SCE_TASK *);
ulong Obj_model_set(SCE_TASK *);
ulong Mizu_div_set(SCE_TASK *);
ulong Sce_em_set(SCE_TASK *);
ulong Plc_motion(SCE_TASK *);
ulong Plc_gun_eff(SCE_TASK *);
ulong Splc_ret(SCE_TASK *);
ulong Item_aot_set(SCE_TASK *);
ulong Item_aot_set_4p(SCE_TASK *);
ulong Kage_set(SCE_TASK *);
ulong Super_set(SCE_TASK *);
ulong Weapon_chg(SCE_TASK *);
ulong Sce_weapon_set(SCE_TASK *);
ulong Sce_espr_on3(SCE_TASK *);
ulong Sce_parts_bomb(SCE_TASK *);
ulong Sce_parts_down(SCE_TASK *);
ulong Sce_rdt40_flg_set(SCE_TASK *);
ulong Em_reset(SCE_TASK *);
ulong Sce_room_hist_set(SCE_TASK *);
ulong Sce_flg_clr(SCE_TASK *);

extern uchar Drop_item_tbl[];
extern uchar Drop_num_tbl[0x8];
uchar Drop_item_tbl[] = {ITEM_EAGLE_PARTS_A, ITEM_EAGLE_PARTS_B, ITEM_FIRST_AID_BOX, ITEM_M37_PARTS_A,
                         ITEM_M37_PARTS_B, ITEM_FIRST_AID_BOX, ITEM_INF_BULLETS, 0};
uchar Drop_num_tbl[0x8] = {0x01, 0x01, 0x03, 0x01, 0x01, 0x03, 0x01, 0x00};

/* A floor quad for Hit_ck_point4. */
typedef struct SCE_QUAD {
  ulong unk0;
  short Xz[8];
} SCE_QUAD;

/* One Cc_work entry as Obj_model_set fills it (0x94 bytes). */
typedef struct SCE_CC_PARTS {
  ulong Flg;                /* 0x00 */
  uchar pad4[4];
  uchar Cc_ctr;             /* 0x08 */
  uchar Cc_cnt;             /* 0x09 */
  uchar Cc_wait;            /* 0x0A */
  uchar Cc_num;             /* 0x0B */
  uchar padC[0x90 - 0xC];
  OM_WORK *pOm;             /* 0x90 */
} SCE_CC_PARTS;

/* The Sce_em_set command (0x18 bytes). */
typedef struct SCE_EM_SET {
  uchar Opcode;             /* 0x00 */
  uchar pad1;
  char Em_no;               /* 0x02 */
  uchar Id;                 /* 0x03 */
  ushort Type;              /* 0x04, big-endian */
  ushort Status_flg;        /* 0x06, big-endian */
  uchar nFloor;             /* 0x08 */
  uchar Sound_flg;          /* 0x09 */
  uchar Model_type;         /* 0x0A */
  uchar Em_set_flg;         /* 0x0B */
  short Pos_x;              /* 0x0C */
  short Pos_y;              /* 0x0E */
  short Pos_z;              /* 0x10 */
  short Cdir_y;             /* 0x12 */
  short Motion;             /* 0x14 */
  short Ctr_flg;            /* 0x16 */
} SCE_EM_SET;

SCE_EM_SET *pSce_em;

/* An entry of Sce_ext as Sce_em_set fills it (SCE_EXT in sce0.h). */
typedef struct SCE_EM_EXT {
  ENEMY_WORK *pEm;          /* 0x0 */
  uchar Id;                 /* 0x4 */
  uchar Kind;               /* 0x5 */
  uchar pad6[2];
} SCE_EM_EXT;

ulong Om_sca_off(SCE_TASK *pSce) {
  uchar *pData;
  OM_WORK *pOm;

  pData = pSce->Data;
  pOm = &G.Ob_model[pData[1]];
  if (pOm->Type & OM_TYPE_BREAK) {
    *G.pOm_flg[pOm->Sca_id] = 0xff;
  }
  pSce->Data = pData + 2;
  return 1;
}

ulong Om_sca_reverse(SCE_TASK *pSce) {
  uchar *pData;
  OM_WORK *pOm;

  pData = pSce->Data;
  pOm = &G.Ob_model[pData[1]];
  if ((pOm->Type & OM_TYPE_BREAK) && (pOm->Attribute & OM_HIT_STAY)) {
    if (*G.pOm_flg[pOm->Sca_id] == 0xff) {
      *G.pOm_flg[pOm->Sca_id] = 0;
      Flg_off(G.Sca_flg, pOm->Flg_no);
    } else {
      *G.pOm_flg[pOm->Sca_id] = 0xff;
      Flg_on(G.Sca_flg, pOm->Flg_no);
    }
  }
  pSce->Data = pData + 2;
  return 1;
}

ulong Light_pos_set2(SCE_TASK *pSce) {
  ushort *pPos_work;
  uchar *pData;
  LIGHT *pLight;

  pData = pSce->Data;
  pLight = (LIGHT *)((ulong *)G.pRoom->pLight + (G.pRoom->pLight->Ofs >> 2));
  pPos_work = (ushort *)pLight[pData[1]].Pos[pData[2]];
  switch (pData[3]) {
  case 9:
    pPos_work[0] = (short)Get_le16(pData + 4);
    break;
  case 10:
    pPos_work[1] = (short)Get_le16(pData + 4);
    break;
  case 11:
    pPos_work[2] = (short)Get_le16(pData + 4);
    break;
  }
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_kido_set2(SCE_TASK *pSce) {
  uchar *pData;
  LIGHT *pLight;

  pData = pSce->Data;
  pLight = (LIGHT *)((ulong *)G.pRoom->pLight + (G.pRoom->pLight->Ofs >> 2));
  pLight[pData[2]].L[pData[3]] = Get_le16(pData + 4);
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_color_set2(SCE_TASK *pSce) {
  uchar *pData;
  uchar *pCol;
  LIGHT *pLight;

  pData = pSce->Data;
  pLight = (LIGHT *)((ulong *)G.pRoom->pLight + (G.pRoom->pLight->Ofs >> 2));
  pCol = pLight[pData[1]].Col[pData[2]];
  pCol[0] = pData[3];
  pCol[1] = pData[4];
  pCol[2] = pData[5];
  pSce->Data = pData + 6;
  return 1;
}

ulong Sce_item_space_ck(SCE_TASK *pSce) {
  ulong Id;
  ulong Num;
  long i;
  uchar *pSlot;
  uchar *pInfo;

  Id = pSce->Data[1];
  Num = pSce->Data[2];
  pSce->Data += 3;
  i = 0;
  while (1) {
    i = Search_item_id(Id, i);
    if (i == -1) {
      break;
    }
    pSlot = ((uchar *)G.pItem) + i * 4;
    pInfo = (uchar *)Item_data_tbl + pSlot[0] * 4;
    if (pInfo[1] >= pSlot[1] + Num) {
      return 1;
    }
    i++;
  }
  i = Search_item_id(0, 0);
  if (i == -1) {
    return 0;
  }
  return 1;
}

ulong Dir_ck(SCE_TASK *pSce) {
  pSce->Data += 8;
  if (Goto00_ck(pSce->pWork, (short)Get_le16(pSce->Data - 6), (short)Get_le16(pSce->Data - 4),
                Get_le16(pSce->Data - 2))) {
    return 0;
  }
  return 1;
}

ulong Sce_pl_dead_on(SCE_TASK *pSce) {
  pSce->Data++;
  G.System_flg |= SYS_PL_DEAD;
  return 1;
}

ulong Door_aot_set(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = (struct SCE_AOT *)(pSce->Data + 2);
  pSce->Data += 32;
  return 1;
}

ulong Door_aot_set_4p(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = (struct SCE_AOT *)(pSce->Data + 2);
  pSce->Data[3] |= SAT_4P;
  pSce->Data += 40;
  return 1;
}

ulong Aot_set(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = (struct SCE_AOT *)(pSce->Data + 2);
  pSce->Data += 20;
  return 1;
}

ulong Aot_set_4p(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = (struct SCE_AOT *)(pSce->Data + 2);
  pSce->Data[3] |= SAT_4P;
  pSce->Data += 28;
  return 1;
}

ulong Aot_reset(SCE_TASK *pSce) {
  ulong D0;
  char *pData;
  uchar *pAot;
  short *pPos;
  long Z;
  long W;

  pData = (char *)pSce->Data;
  pAot = (uchar *)G.Sce_aot[pData[1]];
  if (pAot == 0) {
    pSce->Data = (uchar *)pData + 10;
    return 1;
  }
  D0 = pAot[1];
  pAot[0] = pData[2];
  pAot[1] = (D0 & SAT_4P) | pData[3];
  if (D0 & SAT_4P) {
    pPos = (short *)(pAot + 0x14);
  } else {
    pPos = (short *)(pAot + 0xc);
  }
  D0 = *(short *)(pData + 4);
  Z = *(short *)(pData + 6);
  W = *(short *)(pData + 8);
  pPos[0] = D0;
  pPos[1] = Z;
  pPos[2] = W;
  pSce->Data = (uchar *)pData + 10;
  return 1;
}

ulong Aot_on(SCE_TASK *pSce) {
  uchar *pAot;
  uchar *pD;
  ulong Type;

  pCAot = (SCE_AOT *)(pAot = (uchar *)G.Sce_aot[pSce->Data[1]]);
  Type = pAot[1];
  if (Type & SAT_4P) {
    pD = pAot + 0x14;
  } else {
    pD = pAot + 0xc;
  }
  if ((ulong)pSce->pWork == 1) {
    G.pEm = PL;
  } else {
    G.pEm = (struct ENEMY_WORK *)pSce->pWork;
  }
  (*Sce_at_jump_tbl[pAot[0]])(pD);
  pSce->Data += 2;
  return 1;
}

MATRIX *Get_matrix(char Work_kind, long Work_no) {
  PARTS_W *pParts;
  ENEMY_WORK *pEm;

  if (!(Work_kind & 0x80)) {
    switch (Work_kind) {
    case 0:
      return &IDMATRIX;
    case 1:
      return (MATRIX *)G.pEnemy[0]->M;
    case 2:
      return (MATRIX *)G.pEnemy[1]->M;
    case 3:
      return (MATRIX *)G.pEnemy[(char)Work_no + 2]->M;
    case 4:
      return (MATRIX *)G.Ob_model[(char)Work_no].M;
    case 6:
      return 0;
    }
  } else {
    switch ((Work_kind & 0x60) >> 5) {
    case 0:
      pEm = G.pEnemy[0];
      break;
    case 1:
      pEm = G.pEnemy[1];
      break;
    case 2:
      pEm = G.pEnemy[(char)Work_no + 2];
      break;
    case 3:
      pParts = &((PARTS_W *)G.Ob_model[(char)Work_no].pParts)[Work_kind & 0x1f];
      return &pParts->Workm;
    }
    pParts = &pEm->pSin_parts_ptr[Work_kind & 0x1f];
    return &pParts->Workm;
  }
  return 0;
}
char Sce_espr_on_fmt[] = "ESP %x %x %x %x %x\n";

ulong Sce_espr_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D1;
  ulong D2;
  SVECTOR Svec;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = Get_le16(pData + 4);
  pmat = Get_matrix(D1 & 0xff, (char)(D1 >> 8));
  D1 = Get_le16(pData + 6);
  Svec.vx = Get_le16(pData + 8);
  Svec.vy = Get_le16(pData + 10);
  Svec.vz = Get_le16(pData + 12);
  D2 = Get_le16(pData + 14);
  DPRINTF(Sce_espr_on_fmt, D0 & 0xff, D0 >> 8, D1, D2);
  Esp_call(ESP_BIT((uchar)((D0 >> 8) & 0xf), 0, D0 & 0xff, pData[1]), ESP_MAG_DIR(D1, D2), pmat,
              &Svec, 0);
  pSce->Data = pData + 16;
  return 1;
}

ulong Sce_espr_on2(SCE_TASK *pSce) {
  uchar *pData;
  ulong D1;
  ulong D0;
  ulong D2;
  SVECTOR Svec;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 4);
  D1 = Get_le16(pData + 6);
  pmat = Get_matrix(D1 & 0xff, D1 >> 8);
  D1 = Get_le16(pData + 8);
  Svec.vx = Get_le16(pData + 10);
  Svec.vy = Get_le16(pData + 12);
  Svec.vz = Get_le16(pData + 14);
  D2 = Get_le16(pData + 16);
  Esp_call(ESP_BIT((uchar)((D0 >> 8) & 0xf), pData[2], D0 & 0xff, pData[3]), ESP_MAG_DIR(D1, D2), pmat, &Svec, 0);
  pSce->Data = pData + 18;
  return 1;
}

ulong Sce_espr3d_on(SCE_TASK *pSce) {
  uchar *pData;
  long D1;
  ulong D0;
  ulong D3;
  SVECTOR Svec;
  SVECTOR Svec2;
  MATRIX *D2;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = (short)Get_le16(pData + 4);
  D2 = Get_matrix(D1 & 0xff, D1 >> 8);
  D1 = Get_le16(pData + 6);
  Svec.vx = Get_le16(pData + 8);
  Svec.vy = Get_le16(pData + 10);
  Svec.vz = Get_le16(pData + 12);
  Svec2.vx = Get_le16(pData + 14);
  Svec2.vy = Get_le16(pData + 16);
  Svec2.vz = Get_le16(pData + 18);
  D3 = Get_le16(pData + 20);
  Esp_call(ESP_BIT((uchar)((D0 >> 8) & 0xf), 0, D0 & 0xff, pData[1]), ESP_MAG_DIR(D1, D3), D2, &Svec,
              &Svec2);
  pSce->Data = pData + 22;
  return 1;
}

ulong Sce_espr3d_on2(SCE_TASK *pSce) {
  uchar *pData;
  long D1;
  ulong D0;
  ulong D2;
  SVECTOR Svec;
  SVECTOR Svec2;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 4);
  D1 = (short)Get_le16(pData + 6);
  pmat = Get_matrix(D1 & 0xff, D1 >> 8);
  D1 = Get_le16(pData + 8);
  Svec.vx = Get_le16(pData + 10);
  Svec.vy = Get_le16(pData + 12);
  Svec.vz = Get_le16(pData + 14);
  Svec2.vx = Get_le16(pData + 16);
  Svec2.vy = Get_le16(pData + 18);
  Svec2.vz = Get_le16(pData + 20);
  D2 = Get_le16(pData + 22);
  Esp_call(ESP_BIT((uchar)((D0 >> 8) & 0xf), pData[2], D0 & 0xff, pData[3]), ESP_MAG_DIR(D1, D2), pmat, &Svec, &Svec2);
  pSce->Data = pData + 24;
  return 1;
}

ulong Sce_espr_kill(SCE_TASK *pSce) {
  MATRIX *pMat;

  pMat = Get_matrix(pSce->Data[3], pSce->Data[4]);
  Esp_kill(pSce->Data[2] << 8 | pSce->Data[1], (void *)((long)pMat));
  pSce->Data += 5;
  return 1;
}

ulong Sce_espr_kill_id(SCE_TASK *pSce) {
  Esp_kill((pSce->Data[1] << 16) | 0x1000000, 0);
  pSce->Data += 2;
  return 1;
}

ulong Sce_espr_kill_mat(SCE_TASK *pSce) {
  MATRIX *pMat;
  uchar *pEsp;
  ulong D0;
  ulong i;

  D0 = pSce->Data[1];
  if (D0 != 6) {
    pMat = Get_matrix(D0, (char)pSce->Data[2]);
    i = 0;
    do {
      pEsp = (uchar *)&Esp[i];
      if (*(MATRIX **)(pEsp + 0xc0) == pMat) {
        *(short *)(pEsp + 0x24) = pEsp[0] = pEsp[1] = 0;
      }
      i++;
    } while (i < 96);
  } else {
    Esp_kill(0x2000000, 0);
  }
  pSce->Data += 3;
  return 1;
}

ulong Sce_espr_control(SCE_TASK *pSce) {
  uchar *pData;
  MATRIX *pMat;

  pData = pSce->Data;
  pMat = Get_matrix(pData[3], pData[4]);
  Esp_ctrl(pData[2] << 8 | pData[1], pMat, (ushort)pData[5] | (ushort)pData[6] << 16,
              (ushort)pData[7] | (ushort)pData[8] << 16);
  pSce->Data = pData + 10;
  return 1;
}

#define OM_S(p, o) (*(short *)((uchar *)(p) + (o)))
#define OM_U(p, o) (*(ushort *)((uchar *)(p) + (o)))
#define OM_B(p, o) (((uchar *)(p))[o])
#define OM_L(p, o) (*(ulong *)((uchar *)(p) + (o)))
#define OM_SUPER(p) (*(MATRIX **)((uchar *)(p) + 0x78))
#define CC_COL_NO (((uchar *)&Cc_work)[0x115A])

ulong Obj_model_set(SCE_TASK *pSce) {
  OM_WORK *pOm;
  GAME_WORK *pG;
  ulong D0;
  ulong D1;
  uchar *pData;
  long S0;
  long S1;
  long S2;
  long S3;
  SCE_CC_PARTS *pCcp;
  SCA_OBJ *pSca;
  ulong pTmd;
  ulong *pFlg;

  pG = &G;
  pData = pSce->Data;
  pFlg = pG->Sca_flg;
  D0 = pData[11];
  if (D0 == 0xFF || !Flg_ck(pFlg, D0)) {
    D0 = pData[1];
    pOm = &pG->Ob_model[D0];
    S0 = pData[2];
    S1 = pData[8];
    S2 = pData[10];
    S3 = pData[11];
    if (S0 != 0 || pOm->Type != OM_TYPE_ITEM) {
      pOm->Type = S0;
    }
    pOm->nFloor = S1;
    pOm->Attribute = S2;
    pOm->Flg_no = S3;
    D1 = pData[9];
    if (pOm->Be_flg) {
      pOm->Be_flg = 0;
    } else {
      pOm->Be_flg = Get_le16(pData + 12) | BE_ACTIVE;
    }
    if (G.pObj_work_end < pOm + 1) {
      G.pObj_work_end = pOm + 1;
    }
    S0 = (short)Get_le16(pData + 14);
    S1 = (short)Get_le16(pData + 16);
    S2 = (short)Get_le16(pData + 18);
    S3 = (short)Get_le16(pData + 20);
    pOm->Attr = S0;
    pOm->Pos_x = S1;
    pOm->Pos_y = S2;
    pOm->Pos_z = S3;
    if (S0 & 0x20) {
      pOm->Be_flg &= ~BE_ACTIVE;
    }
    S0 = (short)Get_le16(pData + 22);
    S1 = (short)Get_le16(pData + 24);
    S2 = (short)Get_le16(pData + 26);
    pOm->Cdir_x = S0;
    pOm->Cdir_y = S1;
    pOm->Cdir_z = S2;
    S0 = (short)Get_le16(pData + 28);
    S1 = (short)Get_le16(pData + 30);
    S2 = (short)Get_le16(pData + 32);
    OM_S(pOm, 0xA4) = S0;
    OM_S(pOm, 0xA6) = S1;
    OM_S(pOm, 0xA8) = S2;
    S0 = (short)Get_le16(pData + 34);
    S1 = (short)Get_le16(pData + 36);
    S2 = (short)Get_le16(pData + 38);
    OM_U(pOm, 0x9A) = S0;
    OM_U(pOm, 0x9E) = S1;
    OM_U(pOm, 0x9C) = S2;
    OM_L(pOm, 0xC8) = 1;
    pOm->Light_no = 0;
    switch (D1 & 0xC0) {
    case 0x00:
      OM_SUPER(pOm) = &IDMATRIX;
      break;
    case 0x40:
      OM_SUPER(pOm) = (MATRIX *)&pG->Player[0x20];
      break;
    case 0x80:
      OM_SUPER(pOm) = (MATRIX *)((uchar *)pG->pEnemy[D1 & ~0xC0] + 0x20);
      break;
    case 0xC0:
      OM_SUPER(pOm) = (MATRIX *)pG->Ob_model[D1 & ~0xC0].M;
      break;
    }
    pTmd = pG->pRoom->pOmodel[D0].pTmd;
    if (pTmd != (ulong)pG->pRoom) {
      Om_init(pOm, pTmd);
    } else {
      pOm->Be_flg = 0;
    }
    RotMatrix((SVECTOR *)&pOm->Cdir_x, (MATRIX *)pOm->M);
    CompM(OM_SUPER(pOm), (MATRIX *)pOm->M, &pOm->Workm);
    S0 = pData[3];
    S1 = Get_le16(pData + 4);
    S2 = Get_le16(pData + 6);
    pCcp = &((SCE_CC_PARTS *)&Cc_work)[CC_COL_NO];
    pCcp->Flg = 0;
    if (S0 & CCF_TEX) {
      pCcp->Flg |= CCF_TEX;
      pCcp->Cc_ctr = S0 & ~0xE0;
      pCcp->Cc_wait = S1 >> 8;
      pCcp->Cc_num = S2 >> 8;
      pCcp->Cc_cnt = 0;
      pCcp->pOm = pOm;
      Tex_chg_init(CC_COL_NO, (struct OM_CC_PARTS *)pCcp);
    }
    if (S0 & CCF_COL) {
      pCcp->Flg |= CCF_COL;
      pCcp->Cc_wait = S1 >> 8;
      pCcp->Cc_num = (S2 >> 8) & 0xF;
      pCcp->Cc_cnt = S2 >> 12;
      pCcp->pOm = pOm;
      Col_chg_init(CC_COL_NO, (struct OM_CC_PARTS *)pCcp);
    }
    if (S0 & 0xE0) {
      CC_COL_NO++;
    }
    if (pOm->Type != OM_TYPE_TILE) {
      *(OM_WORK **)((uchar *)pOm + 0x84) = pOm;
      if (pOm->Attr & 0x4000) {
        OM_B(pOm, 0x81) = 1;
      } else {
        OM_B(pOm, 0x81) = 0;
      }
      if (pOm->Attribute & 0x40) {
        OM_B(pOm, 0x82) = 4;
      } else {
        OM_B(pOm, 0x82) = 3;
      }
      Oba_add((OM_ATD *)((uchar *)pOm + 0x80), 0);
    }
    if (pOm->Type & OM_TYPE_BREAK) {
      pSca = (SCA_OBJ *)G.pFree_work;
      G.pOm_flg[G.Room_player_flg_l] = (ushort *)pSca;
      G.pFree_work += 0x18;
      pSca->Flg = 0;
      pSca->pOm = pOm;
      pSca->S.Bot = 0;
      pSca->S.Top = -1800;
      pSca->S.Rate0 = 0x40;
      pSca->S.Rate1 = 0x40;
      pSca->S.R = 400;
      pSca->S.pM = &pOm->Workm;
      pSca->unk14 = 0;
      pOm->Sca_id = G.Room_player_flg_l++;
    }
  }
  pSce->Data = pData + 0x28;
  return 1;
}

ulong Mizu_div_set(SCE_TASK *pSce) {
  ulong *p;
  long n;
  long i;
  long j;

  Sce.Mizu_div_max = n = pSce->Data[1];
  if (n == 0) {
    pSce->Data += 2;
    return 1;
  }
  p = (ulong *)G.pFree_work;
  Sce.pMizu_div = p;
  G.pFree_work += n * 13 * 2 * 0x34;
  do {
    i = 0;
    do {
      j = 2;
      do {
        p[0] = 3;
        p[1] = Swap32(0x3e808080);
        p[4] = Swap32(0x808080);
        p[7] = Swap32(0x808080);
        p[10] = Swap32(0x808080);
        p += 13;
      } while (--j != 0);
    } while (++i < 13);
  } while (--n != 0);
  pSce->Data += 2;
  return 1;
}

#define C_EM ((ENEMY_WORK *)Sce.pC_em)

ulong Sce_em_set(SCE_TASK *pSce) {
  GAME_WORK *pG;
  SCE_EM_EXT *pExt;
  ulong *A0;
  long Em_no;
  ENEMY_WORK *pEm;
  ulong Mem_top;
  ulong pT;
  ulong Kind;
  void *pDat;

  pG = &G;
  pExt = &((SCE_EM_EXT *)Sce_ext)[Sce.nExt];
  DPRINTF("=== Sce_em_set ===\n");
  pSce_em = (SCE_EM_SET *)pSce->Data;
  DPRINTF("ENEMY ID : %d\n");
  if (G.Stage_no >= 2) {
    if (G.System_flg & SYS_MERCENARIES) {
      A0 = pG->Enemy_flg;
    } else {
      A0 = pG->Enemy_flg2;
    }
  } else {
    A0 = pG->Enemy_flg;
  }
  if (pSce_em->Em_set_flg == 0xFF || !Flg_ck(A0, pSce_em->Em_set_flg)) {
    if (PL->Id < 8) {
      if ((pSce_em->Id == EM_JILL || pSce_em->Id == EM_JILL2) && PL->Id >= 2) {
        pSce_em->Id = PL->Id + 0x60;
      }
    } else {
      if ((pSce_em->Id == EM_JILL || pSce_em->Id == EM_JILL2) && G.Pl_id_bak >= 2) {
        pSce_em->Id = G.Pl_id_bak + 0x60;
      }
    }
    if (pSce_em->Id < 0x50) {
      Em_bin_load(pSce_em->Id);
    }
    Em_no = pSce_em->Em_no + 2;
    if (Em_no != 1) {
      pG->Em_cnt++;
    }
    pEm = pG->pEnemy[Em_no] = (void *)pG->pFree_work;
    pG->pFree_work += 0x1FC;
    if (pG->pEnemy_end < &pG->pEnemy[Em_no + 1]) {
      pG->pEnemy_end = &pG->pEnemy[Em_no + 1];
    }
    Mem_top = (ulong)pG->pFree_work;
    pEm->Be_flg = BE_ACTIVE;
    pEm->Se_type = pSce_em->Sound_flg;
    if (Sce.Se_tmp0 != pSce_em->Sound_flg) {
      if (Sce.Se_tmp0) {
        Sce.Se_tmp1 = pSce_em->Sound_flg;
      } else {
        Sce.Se_tmp0 = pSce_em->Sound_flg;
      }
    }
    *(ulong *)&pEm->Routine_0 = 0;
    pEm->Pos_x = pEm->Old_x = Get_le16(&pSce_em->Pos_x);
    pEm->Pos_y = pEm->Old_y = Get_le16(&pSce_em->Pos_y);
    pEm->Pos_z = pEm->Old_z = Get_le16(&pSce_em->Pos_z);
    pEm->Cdir_x = 0;
    pEm->Cdir_y = Get_le16(&pSce_em->Cdir_y);
    pEm->Cdir_z = 0;
    pEm->Dest_x = 0;
    pEm->Dest_z = 0;
    pEm->Id = pSce_em->Id;
    DEBUG_PRINT("em type %x", pSce_em->Type);
    pEm->Type = Swap16(pSce_em->Type);
    pEm->Status_flg = Swap16(pSce_em->Status_flg);
    pEm->Em_set_flg = pSce_em->Em_set_flg;
    pEm->Model_type = pSce_em->Model_type;
    pEm->nFloor = pSce_em->nFloor;
    pEm->Ground = pSce_em->nFloor * -1800;
    pEm->Damage_cnt = 0;
    pEm->In_screen = 0;
    pEm->Timer0 = Get_le16(&pSce_em->Motion);
    pEm->Timer1 = Get_le16(&pSce_em->Ctr_flg);
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    pEm->pKage_work = 0;
    pEm->Sce_flg = 0;
    pEm->Sce_free0 = 0;
    pEm->Sce_free1 = 0;
    pEm->Sce_free2 = 0;
    pEm->Sce_free3 = 0;
    pEm->Sce_kan_sel = 0;
    pEm->Sce_mot = 0;
    pEm->Water = 0;
    pEm->Foot_ofs = 0;
    pEm->Sway_max = 0;
    pEm->Sway_x = 0;
    pEm->Sway_z = 0;
    pEm->unk1C0 = 0;
    pEm->Sway_flg = 0;
    pEm->Sway_spd = 0;
    pEm->Parts0_pos_y = 0x1000;
    pEm->Climb_step_flg = pEm->Step_se_flg = 0;
    pEm->Damage_flg = 0;
    pEm->L_spl = 0;
    pEm->pEnemy_neck = PL;
    pEm->At_no = 0;
    pEm->Light_no = 0;
    pEm->Root_ck_cnt = Em_no & 7;
    if (pEm->Id != Sce.C_id) {
      Sce.C_id = pEm->Id;
      pEm->Model_type &= 0xF;
      Sce.C_model_type = pEm->Model_type;
      pT = Sce.pC_em;
      Sce.pC_em = (ulong)pEm;
      Kind = Em_kind_search(pEm->Id);
      pDat = (void *)Sce_ext_search(Kind);
      if (pDat == NULL) {
        pExt->pEm = pEm;
        pExt->Id = pEm->Id;
        pExt->Kind = Kind;
        Sce.nExt++;
      } else {
        pEm->Model_type |= Em_share_search(pEm->Id);
      }
      Mem_top = Emd_load_d(Sce.C_id, pEm, Mem_top, pDat);
      Sce.pSkin_pos = (void **)pEm->pSkin_pos;
      Sce.Type = 0;
      Sce.pCScd = G.pRoom->pScd;
    } else {
      pEm->pLink_kan_t_ptr = pEm->pKan_t_ptr = C_EM->pKan_t_ptr;
      pEm->pSeq_t_ptr = C_EM->pSeq_t_ptr;
      pEm->pTmd = C_EM->pTmd;
      pEm->pTex = C_EM->pTex;
      pEm->pSub0_kan_t_ptr = C_EM->pSub0_kan_t_ptr;
      pEm->pSub0_seq_t_ptr = C_EM->pSub0_seq_t_ptr;
      pEm->pSub1_kan_t_ptr = C_EM->pSub1_kan_t_ptr;
      pEm->pSub1_seq_t_ptr = C_EM->pSub1_seq_t_ptr;
      pEm->pSa_dat = C_EM->pSa_dat;
      pEm->Tpage = C_EM->Tpage;
      pEm->Clut = C_EM->Clut;
      pEm->pLimb_len = C_EM->pLimb_len;
      pEm->pWep_limb_seq_t_ptr = C_EM->pWep_limb_seq_t_ptr;
      pEm->pWep_limb_kan_t_ptr = C_EM->pWep_limb_kan_t_ptr;
      pEm->pWep_seq_t_ptr = C_EM->pWep_seq_t_ptr;
      pEm->pWep_kan_t_ptr = C_EM->pWep_kan_t_ptr;
    }
    Mem_top = PartsWork_set(pEm, Mem_top);
    Mem_top = PartsWork_link(pEm, Mem_top, pEm->pLink_kan_t_ptr);
    Sa_dat_set((struct ROOT_EM *)pEm, pEm->pSa_dat);
    if (*Sce.pSkin_pos != 0) {
      Parts_sa_set(pEm, (uchar *)Sce.pSkin_pos);
    }
    pG->pFree_work = (uchar *)Mem_top;
  }
  pSce->Data += 0x18;
  return 1;
}

ulong Plc_motion(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;
  ulong D0;
  ulong D1;

  pEw = pSce->pWork;
  D0 = pSce->Data[2];
  D1 = pSce->Data[3];
  SET_ROUTINE_W(pEw, pSce->Data[1] << 8 | RT_SCE);
  pEw->Move_no = D0;
  pEw->Move_cnt = 0;
  if (pEw->Id == 0) {
    pEw->Limb_no = D0;
    pEw->Limb_cnt = 0;
  }
  pEw->Sce_flg = D1;
  pEw->Sce_free0 = 0;
  pEw->Sce_free1 = 0;
  pEw->Type |= TYPE_PLC;
  pSce->Data += 4;
  return 1;
}

ulong Plc_mot_num(SCE_TASK *pSce) {
  uchar *pEm;
  ulong D0;
  ulong D1;

  pEm = pSce->pWork;
  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  ((ENEMY_WORK *)pEm)->Sce_kan_sel = D0 | 0x80;
  ((ENEMY_WORK *)pEm)->Sce_mot = D1;
  pSce->Data += 4;
  return 1;
}

ulong Plc_dest(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;
  uchar *pData;
  ulong Id;
  ulong Type;

  pEw = pSce->pWork;
  pData = pSce->Data;
  Id = pEw->Id;
  Type = pData[2];
  if (!(pEw->Sce_flg & SCEF_LOOP) || pEw->Routine_1 != Type) {
    SET_ROUTINE_W(pEw, Type << 8 | RT_SCE);
  }
  if (Id < 16) {
    switch (Type) {
    case 4:
    case 18:
      pEw->Sce_free0 = Subpl_walk[Id][1];
      break;
    case 5:
      pEw->Sce_free0 = Subpl_run[Id][1];
      break;
    case 7:
      pEw->Sce_free0 = Subpl_back[Id][1];
      break;
    case 8:
      pEw->Sce_free0 = Subpl_ato[Id][1];
      break;
    case 9:
      pEw->Sce_free0 = Subpl_dir[Id][1];
      break;
    }
  } else {
    switch (Type) {
    case 4:
    case 18:
      pEw->Sce_free0 = 0x30;
      break;
    case 5:
      pEw->Sce_free0 = 0x48;
      break;
    case 7:
      pEw->Sce_free0 = 0x30;
      break;
    case 8:
      pEw->Sce_free0 = 0x30;
      break;
    case 9:
      pEw->Sce_free0 = 0x60;
      break;
    }
  }
  pEw->Sce_set_flg = pData[3];
  pEw->Sce_flg = 0;
  pEw->Sce_free1 = 0;
  pEw->Type |= TYPE_PLC;
  pEw->Dest_x = Get_le16(pData + 4);
  pEw->Dest_z = Get_le16(pData + 6);
  pEw->Sce_free2 = pEw->Dest_x;
  pEw->Sce_free3 = pEw->Dest_z;
  pEw->Sce_kan_sel = pEw->Sce_mot = 0;
  pSce->Data = pData + 8;
  return 1;
}

ulong Plc_gun(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE_W(pEw, (pSce->Data[1] << 8) | RT_SCE);
  pEw->Sce_free0 = 0;
  pEw->Sce_free1 = 0;
  pSce->Data += 2;
  return 1;
}

ulong Plc_gun_eff(SCE_TASK *pSce) {
  VECTOR Ofs;
  MATRIX *pM;
  long Id;

  Id = PL->Cdir_y;
  pM = &((ENEMY_WORK *)pSce->pWork)->pSin_parts_ptr[11].Workm;
  Ofs.vx = 140;
  Ofs.vy = 605;
  Ofs.vz = 0;
  Ofs.vx = 145;
  Ofs.vy = 500;
  Ofs.vz = -25;
  Ofs.vx = 145;
  Ofs.vy = 265;
  Ofs.vz = -50;
  pSce->Data++;
  return 1;
}

ulong Plc_neck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  long S0;
  long S1;
  long S2;
  ENEMY_WORK *pEw;
  PARTS_W *pP_ptr;

  D0 = pSce->Data[1];
  pEw = pSce->pWork;
  if (pEw->pSin_parts_ptr == 0) {
    pP_ptr = (PARTS_W *)((uchar *)PL->pSin_parts_ptr + 0xBC);
  } else {
    pP_ptr = &pEw->pSin_parts_ptr[1];
  }
  pEw->Neck_flg = NECK_SCE;
  S0 = (short)Get_le16(pSce->Data + 2);
  S1 = (short)Get_le16(pSce->Data + 4);
  S2 = (short)Get_le16(pSce->Data + 6);
  D1 = (short)Get_le16(pSce->Data + 8);
  switch (D0) {
  case 0:
    pEw->Neck_flg |= NECK_FORWARD;
    break;
  case 1:
    pEw->Neck_flg |= NECK_LOOK_POINT;
    break;
  case 2:
    pEw->Neck_flg |= NECK_SET_DIR;
    break;
  case 3:
    pEw->Neck_flg |= (NECK_NOD | NECK_SET_DIR | NECK_NO_YAW);
    break;
  case 4:
    pEw->Neck_flg |= (NECK_SHAKE | NECK_SET_DIR | NECK_NO_PITCH);
    break;
  case 5:
    pEw->Neck_flg |= NECK_LOOK_POINT;
    break;
  case 6:
    pEw->Neck_flg = 0;
    pEw->Neck_flg &= ~NECK_SCE;
    break;
  case 7:
    pEw->Neck_flg |= NECK_OFF;
    break;
  case 8:
    pEw->Neck_flg |= NECK_FORWARD;
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    break;
  }
  pEw->Neck_point_x = S0;
  pEw->Neck_point_y = S1;
  pEw->Neck_point_z = S2;
  if (D0 == 5) {
    switch (pEw->Neck_point_x) {
    case 1:
      pEw->Neck_point_x = 0;
      break;
    case 2:
      pEw->Neck_point_x = 1;
      break;
    default:
      pEw->Neck_point_x = pEw->Neck_point_y + 2;
      break;
    }
    pEw->Neck_point_y = -0x8000;
  }
  NECK_FP(pP_ptr)->Sce_add_dir_y = D1;
  NECK_FP(pP_ptr)->Sce_add_dir_z = D1 >> 8;
  pSce->Data += 10;
  return 1;
}

ulong Plc_ret(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE(pEw, RT_MOVE, 0, 0, 0);
  if (pEw->Id < 0x10) {
    pEw->Type &= 0xFFF;
  }
  pEw->Type &= ~TYPE_DIRECT;
  pEw->Type &= ~(TYPE_SCE | TYPE_PLC);
  pEw->Neck_flg = 0;
  pEw->Damage_cnt = 0;
  pSce->Data++;
  Oba_pos_reset((OM_ATD *)&pEw->At_no);
  return 1;
}

ulong Plc_stop(SCE_TASK *pSce) {
  if (Get_le32((uchar *)pSce->pWork + 4) == 0x1404) {
    *(ulong *)((uchar *)pSce->pWork + 4) = pSce->R_no_bak;
  } else {
    pSce->R_no_bak = *(ulong *)((uchar *)pSce->pWork + 4);
    *(ulong *)((uchar *)pSce->pWork + 4) = Swap32(0x1404);
  }
  pSce->Data++;
  return 1;
}

ulong Plc_flg(SCE_TASK *pSce) {
  long D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  switch (D0) {
  case 0:
    ((ENEMY_WORK *)pSce->pWork)->Sce_flg |= D1;
    break;
  case 1:
    ((ENEMY_WORK *)pSce->pWork)->Sce_flg = D1;
    break;
  case 2:
    ((ENEMY_WORK *)pSce->pWork)->Sce_flg ^= D1;
    break;
  }
  pSce->Data += 4;
  return 1;
}

ulong Plc_rot(SCE_TASK *pSce) {
  switch (pSce->Data[1]) {
  case 0:
    ((ENEMY_WORK *)pSce->pWork)->Sce_free0 = Get_le16(pSce->Data + 2);
    break;
  case 1:
    ((ENEMY_WORK *)pSce->pWork)->Sce_free1 = Get_le16(pSce->Data + 2);
    break;
  }
  pSce->Data += 4;
  return 1;
}

ulong Plc_cnt(SCE_TASK *pSce) {
  ((uchar *)pSce->pWork)[0xC9] = pSce->Data[1];
  pSce->Data += 2;
  return 1;
}

ulong Splc_ret(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE(pEw, RT_MOVE, 0, 0, 0);
  pEw->pEnemy_neck = (ENEMY_WORK *)&PL->Be_flg;
  pEw->Neck_flg = 0;
  pEw->Type &= ~TYPE_DIRECT;
  pEw->Type &= ~(TYPE_SCE | TYPE_PLC);
  pEw->Type |= TYPE_PARTNER;
  G.Status_flg |= STAT_SUB_PLAYER;
  pEw->Life = G.Partner_life;
  pEw->Max_life = 200;
  pSce->Data++;
  Oba_pos_reset((OM_ATD *)&pEw->At_no);
  return 1;
}

ulong Splc_sce(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE(pEw, RT_SCE, 6, 0, 0);
  pEw->pEnemy_neck = pEw;
  pEw->Neck_flg = NECK_SCE | NECK_FORWARD;
  pEw->Type |= (TYPE_SCE | TYPE_DIRECT);
  pEw->Type &= ~TYPE_PARTNER;
  G.Status_flg &= ~STAT_SUB_PLAYER;
  pSce->Data++;
  return 1;
}

ulong Plc_sce(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE(pEw, RT_SCE, 6, 0, 0);
  pEw->pEnemy_neck = pEw;
  pEw->Neck_flg = NECK_SCE | NECK_FORWARD;
  pEw->Type |= (TYPE_SCE | TYPE_DIRECT);
  pSce->Data++;
  return 1;
}

ulong Item_aot_set(SCE_TASK *pSce) {
  GAME_WORK *pG;
  uchar *pData;
  ulong Om_no;
  ulong D0;
  ulong *A0;
  ulong Type;
  ulong Flg_no;

  pG = &G;
  pData = pSce->Data;
  Flg_no = Get_le16(pData + 18);
  Om_no = pData[20];
  pG->Ob_model[Om_no].Type = OM_TYPE_ITEM;
  pSce->Data = pData + 22;
  D0 = pData[1];
  DPRINTF("-----------------------------------------------ITEM_AOT_SET %d\n");
  if (pG->Sce_aot[D0] == 0) {
    pG->nSce_aot++;
  }
  pG->Sce_aot[D0] = (struct SCE_AOT *)(pData + 2);
  if (G.Stage_no >= 2) {
    if (G.System_flg & SYS_MERCENARIES) {
      A0 = ((ulong **)Flg_addr)[7];
    } else {
      A0 = ((ulong **)Flg_addr)[8];
    }
  } else {
    A0 = ((ulong **)Flg_addr)[7];
  }
  if (G.System_flg & SYS_EASY) {
    Type = pData[0xe];
    if (Type == ITEM_INK_RIBBON) {
      Flg_on(A0, Flg_no);
    }
    if (Type >= ITEM_HANDGUN_BULLETS && Type < ITEM_FIRST_AID_SPRAY) {
      *(ushort *)(pData + 0x10) *= 2;
    }
  }
  if (Flg_ck(A0, Flg_no)) {
    *(uchar *)pG->Sce_aot[D0] = 0;
    if (Om_no < 32) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
      pG->Ob_model[Om_no].Kira_type = 0;
    }
  } else if (Om_no < 32) {
    D0 = pData[0x15];
    pG->Ob_model[Om_no].Kira_type = D0;
    if (D0 & 2) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
    }
  }
  return 1;
}

ulong Item_aot_set_4p(SCE_TASK *pSce) {
  GAME_WORK *pG;
  uchar *pData;
  ulong Om_no;
  ulong D0;
  ulong *A0;
  ulong Type;
  ulong Flg_no;

  pG = &G;
  pData = pSce->Data;
  pData[3] |= 0x80;
  Flg_no = Get_le16(pData + 26);
  Om_no = pData[28];
  pG->Ob_model[Om_no].Type = OM_TYPE_ITEM;
  pSce->Data = pData + 30;
  D0 = pData[1];
  if (pG->Sce_aot[D0] == 0) {
    pG->nSce_aot++;
  }
  pG->Sce_aot[D0] = (struct SCE_AOT *)(pData + 2);
  if (G.Stage_no >= 2) {
    if (G.System_flg & SYS_MERCENARIES) {
      A0 = ((ulong **)Flg_addr)[7];
    } else {
      A0 = ((ulong **)Flg_addr)[8];
    }
  } else {
    A0 = ((ulong **)Flg_addr)[7];
  }
  if (G.System_flg & SYS_EASY) {
    Type = pData[0x16];
    if (Type == ITEM_INK_RIBBON) {
      Flg_on(A0, Flg_no);
    }
    if (Type >= ITEM_HANDGUN_BULLETS && Type < ITEM_FIRST_AID_SPRAY) {
      pData[0x18] *= 2;
    }
  }
  if (Flg_ck(A0, Flg_no)) {
    *(uchar *)pG->Sce_aot[D0] = 0;
    if (Om_no < 32) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
      pG->Ob_model[Om_no].Kira_type = 0;
    }
  } else if (Om_no < 32) {
    D0 = pData[0x1d];
    pG->Ob_model[Om_no].Kira_type = D0;
    if (D0 & 2) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
    }
  }
  return 1;
}

ulong Kage_set(SCE_TASK *pSce) {
  KAGE_WORK *pKw;
  ulong R;
  ulong Gr;
  ulong B;

  switch (pSce->Data[1]) {
  case 1:
    pKw = (KAGE_WORK *)G.pEnemy[0]->pKage_work;
    break;
  case 2:
    pKw = (KAGE_WORK *)G.pEnemy[1]->pKage_work;
    break;
  case 3:
    pKw = (KAGE_WORK *)G.pEnemy[(char)pSce->Data[2] + 2]->pKage_work;
    break;
  }
  R = pSce->Data[3];
  Gr = pSce->Data[4];
  B = pSce->Data[5];
  if (pKw->Use & 2) {
    Kage_work9_color_set((ulong)pKw, B << 16 | (R | Gr << 8));
  } else {
    Kage_work_color_set((ulong)pKw, B << 16 | (R | Gr << 8));
  }
  pKw->Half_x = Get_le16(pSce->Data + 6);
  pKw->Half_z = Get_le16(pSce->Data + 8);
  pKw->Off_x = Get_le16(pSce->Data + 10);
  pKw->Off_z = Get_le16(pSce->Data + 12);
  pSce->Data += 14;
  return 1;
}

ulong Super_set(SCE_TASK *pSce) {
  ENEMY_WORK *A0;
  uchar *pData;
  GAME_WORK *pG;
  ulong D1;
  long D0;
  ENEMY_WORK *A1;
  long S0;
  long S1;
  long S2;
  OM_WORK *A2;

  pG = &G;
  pData = pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  A0 = pSce->pWork;
  switch (D0 & 0xc0) {
  case 0x00:
    A0->pSuper = &IDMATRIX;
    break;
  case 0x40:
    if (D1 & 0x80) {
      A1 = (ENEMY_WORK *)pG->Player;
      A0->pSuper = &A1->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      A0->pSuper = (MATRIX *)((ENEMY_WORK *)pG->Player)->M;
    }
    break;
  case 0x80:
    if (D1 & 0x80) {
      A1 = pG->pEnemy[D0 - 0x80];
      A0->pSuper = &A1->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      A0->pSuper = (MATRIX *)pG->pEnemy[D0 - 0x80]->M;
    }
    break;
  case 0xc0:
    if (D1 & 0x80) {
      A2 = &pG->Ob_model[D0 - 0xc0];
      A0->pSuper = &((PARTS_W *)A2->pParts)[D1 & 0x7f].Workm;
    } else {
      A0->pSuper = (MATRIX *)pG->Ob_model[D0 - 0xc0].M;
    }
    break;
  }
  S0 = (short)Get_le16(pData + 4);
  S1 = (short)Get_le16(pData + 6);
  S2 = (short)Get_le16(pData + 8);
  A0->Pos_x = S0;
  A0->Pos_y = S1;
  A0->Pos_z = S2;
  S0 = (short)Get_le16(pData + 10);
  S1 = (short)Get_le16(pData + 12);
  S2 = (short)Get_le16(pData + 14);
  A0->Cdir_x = S0;
  A0->Cdir_y = S1;
  A0->Cdir_z = S2;
  pSce->Data = pData + 16;
  return 1;
}

ulong Weapon_chg(SCE_TASK *pSce) {
  ENEMY_WORK *pPl;
  ulong Id;
  ulong Flg;

  pPl = PL;
  Id = pSce->Data[1];
  Flg = Id & 0x80;
  if (Id != 0xff) {
    Id &= 0x7f;
    pPl->Type &= ~PL_TYPE_WEAPON_MASK;
    pPl->Type |= Id;
  } else {
    ((uchar *)G.pItem)[0x128] = 0xff;
    ((uchar *)G.pItem)[0x129] = 0;
    pSce->Data += 2;
    return 1;
  }
  if (Id != 0) {
    ((uchar *)G.pItem)[0x128] = Search_item_id(Id, 0);
    ((uchar *)G.pItem)[0x129] = Id;
    Weapon_cls(pPl);
    Plw_load(pPl);
    Sce.unk1489 = 1;
  } else {
    ((uchar *)G.pItem)[0x128] = 0xff;
    ((uchar *)G.pItem)[0x129] = 0;
    if (Flg) {
      Weapon_cls(pPl);
      Plw_load(pPl);
      Flg_on(&St.Flg, 1);
      Sce.unk1489 = 1;
    } else {
      Weapon_hide(pPl);
      Sce.unk1489 = 0;
    }
  }
  pSce->Data += 2;
  return 1;
}

ulong Sce_weapon_set(SCE_TASK *pSce) {
  ENEMY_WORK *pPl;
  ulong Id;

  pPl = PL;
  Id = St.Equip_item_id_old;
  pPl->Type &= ~PL_TYPE_WEAPON_MASK;
  pPl->Type |= Id;
  if (Id != 0) {
    ((uchar *)G.pItem)[0x128] = Search_item_id(Id, 0);
    ((uchar *)G.pItem)[0x129] = Id;
  } else {
    ((uchar *)G.pItem)[0x128] = 0xff;
    ((uchar *)G.pItem)[0x129] = 0;
  }
  if (Sce.unk1489) {
    Weapon_cls(pPl);
    Plw_load(pPl);
    Sce.unk1489 = 0;
  } else {
    Plw_set(pPl);
  }
  pSce->Data++;
  return 1;
}

ulong Spl_weapon_chg(SCE_TASK *pSce) {
  uchar *pEm;
  uchar *pB;
  uchar *pA;
  ulong Tmp;

  pEm = pSce->pWork;
  pA = *(uchar **)(pEm + 0x108) + 0x2F0;
  pB = *(uchar **)(pEm + 0x108) + 0xB04;
  Tmp = *(ulong *)(pA + 8);
  *(ulong *)(pA + 8) = *(ulong *)(pB + 8);
  *(ulong *)(pB + 8) = Tmp;
  pEm[0x4B] ^= 1;
  pSce->Data++;
  return 1;
}

ulong Sce_status_on(SCE_TASK *pSce) {
  St.St_type = 0;
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Status_on = 1;
  Game.Stop_bak = G.Stop_flg;
  pSce->Data++;
  return 1;
}

ulong Flr_set(SCE_TASK *pSce) {
  ushort *p;
  ulong D0;

  p = G.pRoom->pFloor;
  D0 = pSce->Data[1];
  if (*p > D0) {
    p++;
    p += D0 * 6 + 5;
    if (pSce->Data[2] == 1) {
      *p &= ~0x100;
    } else {
      *p |= 0x100;
    }
  }
  pSce->Data += 3;
  return 1;
}

ulong Sce_Item_lost(SCE_TASK *pSce) {
  uchar No;

  No = Search_item_id(pSce->Data[1], 0);
  Sort_item(No);
  pSce->Data += 2;
  return 1;
}

ulong Sce_spl_set(SCE_TASK *pSce) {
  Live_select[2] = pSce->Data[1];
  G.Status_flg |= STAT_LIVE_SELECT;
  pSce->Data += 2;
  return 1;
}

/* Pairs of rooms ((Stage_no + 1) << 8 | Room_no) that count as one for Sce_espr_on3. */
ushort Sce_espr_room_tbl[13][2] = {{0x0102, 0x011D}, {0x0103, 0x011E}, {0x0104, 0x011F}, {0x0105, 0x0120}, {0x0106, 0x0121}, {0x0108, 0x0122}, {0x0109, 0x0123}, {0x010A, 0x0124}, {0x0110, 0x0125}, {0x0210, 0x0219}, {0x0301, 0x030F}, {0x0302, 0x030F}, {0x0304, 0x030E}};
/* Two floor quads for room 0x30E (a word, then four x, z points). */
SCE_QUAD Sce_espr_quad0 = {0x00000000, {5859, -16354, -1454, -5954, 9446, 19046, 10546, -16454}};
SCE_QUAD Sce_espr_quad1 = {0x00000000, {-8599, -18099, -8998, -15599, 1402, -15599, -899, -18099}};

ulong Sce_espr_on3(SCE_TASK *pSce) {
  GAME_WORK *pG;
  uchar Found;
  ushort Room;
  ulong D0;
  ushort Room2;
  ulong i;
  ulong Om;
  ulong j;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;
  OM_WORK *pOm;
  ulong pTmd;
  uchar *pAot;
  SVECTOR Ofs;

  pG = &G;
  Found = 0;
  if (G.System_flg & SYS_EASY) {
    pSce->Data += 3;
    return 1;
  }
  Room = (G.Stage_no + 1) << 8 | G.Room_no;
  for (i = 0; i < 8; i++) {
    if (G.Drop_rec[i].Flg != 0) {
      for (j = 0; j < 13; j++) {
        if (Room == Sce_espr_room_tbl[j][0]) {
          Room2 = Sce_espr_room_tbl[j][1];
          Found = 1;
          goto found;
        }
        if (Room == Sce_espr_room_tbl[j][1]) {
          Room2 = Sce_espr_room_tbl[j][0];
          Found = 1;
          goto found;
        }
      }
    }
  }
found:
  for (i = 0; i < G.nDrop_rec; i++) {
    if (G.Drop_rec[i].Flg != 0 && Room == G.Drop_rec[i].Room) {
      goto rec;
    }
  }
  if (Found) {
    for (i = 0; i < G.nDrop_rec; i++) {
      if (G.Drop_rec[i].Flg != 0 && Room2 == G.Drop_rec[i].Room) {
        goto rec;
      }
    }
  }
  for (i = 0, ppEm = &G.pEnemy[2]; ppEm != G.pEnemy_end; ppEm++, i++) {
    pEm = *ppEm;
    if (pEm->Id == EM_TUISEKI || pEm->Id == EM_TUISEKI12 || pEm->Id == EM_TUISEKI2) {
      goto em;
    }
  }
  pSce->Data += 3;
  return 1;

em:
  D0 = pSce->Data[1];
  Om = pSce->Data[2];
  G.Status_flg |= STAT_DROP_ITEM;
  pOm = &pG->Ob_model[Om];
  pOm->Type = OM_TYPE_DROP_ITEM;
  pOm->nFloor = 0;
  pOm->Attribute = 0;
  pOm->Flg_no = 0xFF;
  pOm->Be_flg = (BE_ACTIVE | BE_NO_DRAW | BE_NO_SCA | BE_NO_OBA);
  if (G.pObj_work_end < pOm + 1) {
    G.pObj_work_end = pOm + 1;
  }
  pOm->Attr = 0x10;
  pOm->Pos_x = 600;
  pOm->Pos_y = -1800;
  pOm->Pos_z = -500;
  pOm->Cdir_x = 0;
  pOm->Cdir_y = 0;
  pOm->Cdir_z = 0;
  OM_S(pOm, 0xA4) = 0;
  OM_S(pOm, 0xA6) = 0;
  OM_S(pOm, 0xA8) = 0;
  OM_U(pOm, 0x9A) = 0;
  OM_U(pOm, 0x9E) = 0;
  OM_U(pOm, 0x9C) = 0;
  OM_L(pOm, 0xC8) = 1;
  OM_SUPER(pOm) = (MATRIX *)((uchar *)pG->pEnemy[D0 + 2] + 0x20);
  pTmd = G.pRoom->pOmodel[Om].pTmd;
  Om_init(pOm, pTmd);
  RotMatrix((SVECTOR *)&pOm->Cdir_x, (MATRIX *)pOm->M);
  CompM(OM_SUPER(pOm), (MATRIX *)pOm->M, &pOm->Workm);
  pAot = G.pFree_work;
  G.pFree_work += 0x18;
  pG->Sce_aot[AOT_SLOT_LAST] = (struct SCE_AOT *)pAot;
  pG->nSce_aot++;
  pAot[0] = AOT_ID_NOTHING;
  pAot[1] = 0x31;
  pAot[2] = 0;
  pAot[3] = 0;
  *(short *)(pAot + 4) = Swap16(-500);
  *(short *)(pAot + 6) = Swap16(-500);
  *(ushort *)(pAot + 8) = Swap16(1000);
  *(ushort *)(pAot + 10) = Swap16(1000);
  if (G.Clear_cnt == 0 && G.nDrop_rec == 6) {
    *(ushort *)(pAot + 12) = Swap16(ITEM_ASSAULT_RIFLE_AUTO);
    *(ushort *)(pAot + 14) = Swap16(100);
  } else {
    *(ushort *)(pAot + 12) = Swap16(Drop_item_tbl[G.nDrop_rec]);
    *(ushort *)(pAot + 14) = Swap16(Drop_num_tbl[G.nDrop_rec]);
  }
  *(ushort *)(pAot + 16) = Swap16(G.nDrop_rec + 0xF0);
  *(ushort *)(pAot + 18) = Swap16(Om | 0x100);
  pSce->Data += 3;
  return 1;

rec:
  D0 = pSce->Data[1];
  Om = pSce->Data[2];
  pOm = &pG->Ob_model[Om];
  pOm->Type = OM_TYPE_DROP_ITEM;
  pOm->nFloor = G.Drop_rec[i].Pos[1] / -1800;
  pOm->Attribute = 0;
  pOm->Flg_no = 0xFF;
  pOm->Be_flg = (BE_ACTIVE | BE_NO_SCA | BE_NO_OBA);
  if (G.pObj_work_end < pOm + 1) {
    G.pObj_work_end = pOm + 1;
  }
  pOm->Attr = 0x10;
  pOm->Pos_x = G.Drop_rec[i].Pos[0];
  pOm->Pos_y = G.Drop_rec[i].Pos[1];
  pOm->Pos_z = G.Drop_rec[i].Pos[2];
  pOm->Cdir_x = 0;
  pOm->Cdir_y = 0;
  pOm->Cdir_z = 0;
  if (Room == 0x30E) {
    if (Hit_ck_point4((VECTOR *)&pOm->Pos_x, (struct ROOM_CCUT *)&Sce_espr_quad0)) {
      pOm->Pos_x = 5195;
      pOm->Pos_y = 0;
      pOm->Pos_z = -8104;
    } else if (Hit_ck_point4((VECTOR *)&pOm->Pos_x, (struct ROOM_CCUT *)&Sce_espr_quad1)) {
      pOm->Pos_x = -4155;
      pOm->Pos_y = 0;
      pOm->Pos_z = -15204;
    }
  }
  OM_S(pOm, 0xA4) = 0;
  OM_S(pOm, 0xA6) = 0;
  OM_S(pOm, 0xA8) = 0;
  OM_U(pOm, 0x9A) = 0;
  OM_U(pOm, 0x9E) = 0;
  OM_U(pOm, 0x9C) = 0;
  OM_L(pOm, 0xC8) = 1;
  OM_SUPER(pOm) = &IDMATRIX;
  pTmd = G.pRoom->pOmodel[Om].pTmd;
  Om_init(pOm, pTmd);
  RotMatrix((SVECTOR *)&pOm->Cdir_x, (MATRIX *)pOm->M);
  CompM(OM_SUPER(pOm), (MATRIX *)pOm->M, &pOm->Workm);
  pAot = G.pFree_work;
  G.pFree_work += 0x18;
  pG->Sce_aot[AOT_SLOT_LAST] = (struct SCE_AOT *)pAot;
  pG->nSce_aot++;
  pAot[0] = AOT_ID_ITEM;
  pAot[1] = 0x31;
  *(char *)(pAot + 2) = pOm->Pos_y / -1800;
  pAot[3] = 0;
  *(short *)(pAot + 4) = Swap16(pOm->Pos_x - 500);
  *(short *)(pAot + 6) = Swap16(pOm->Pos_z - 500);
  *(ushort *)(pAot + 8) = Swap16(1000);
  *(ushort *)(pAot + 10) = Swap16(1000);
  *(ushort *)(pAot + 12) = Swap16(G.Drop_rec[i].Item_id);
  if (G.Clear_cnt == 0 && i == 6) {
    *(ushort *)(pAot + 14) = Swap16(100);
  } else {
    *(ushort *)(pAot + 14) = Swap16(Drop_num_tbl[i]);
  }
  *(ushort *)(pAot + 16) = Swap16(i + 0xF0);
  *(ushort *)(pAot + 18) = Swap16(Om | 0x100);
  Ofs.vx = 0;
  Ofs.vy = -400;
  Ofs.vz = 0;
  Esp_call(ESP_BIT(0, 0, 7, ESP_FIRE), ESP_MAG_DIR(0x2800, 0), (MATRIX *)pOm->M, &Ofs, 0);
  pSce->Data += 3;
  return 1;
}

ulong Sce_parts_bomb(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;
  uchar *pData;
  PARTS_W *pP_ptr;

  pEm = pSce->pWork;
  pData = pSce->Data;
  pP_ptr = pEm->pSin_parts_ptr + pData[2];
  pP_ptr->Be_flg2 |= BE2_BOMB;
  pP_ptr->Be_flg |= PBE_KEEP_WORKM;
  pP_ptr->Poly_rgb = pData[3] | (pData[4] << 8) | (pData[5] << 16);
  BOMB_FP(pP_ptr)->Cnt0 = 0;
  BOMB_FP(pP_ptr)->V0_x = Get_le16(pData + 6);
  BOMB_FP(pP_ptr)->V0_z = Get_le16(pData + 8);
  BOMB_FP(pP_ptr)->Gxz = Get_le16(pData + 10);
  BOMB_FP(pP_ptr)->V0_y = Get_le16(pData + 12);
  BOMB_FP(pP_ptr)->G = Get_le16(pData + 14);
  pSce->Data += 16;
  return 1;
}

ulong Sce_parts_down(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;
  PARTS_W *pP_ptr;
  uchar *pData;

  pEm = pSce->pWork;
  pData = pSce->Data;
  pP_ptr = pEm->pSin_parts_ptr + pData[1];
  pP_ptr->Be_flg |= (PBE_KEEP_WORKM | PBE_DOWN);
  pP_ptr->Timer3 = 0;
  pP_ptr->Old_x = Get_le16(pData + 2);
  pP_ptr->Old_z = Get_le16(pData + 4);
  pP_ptr->Old_y = Get_le16(pData + 6);
  pP_ptr->Timer1 = (short)Get_le16(pData + 8);
  pP_ptr->Old_x2 = Get_le16(pData + 10);
  pP_ptr->Old_y2 = Get_le16(pData + 0xc);
  pP_ptr->Old_z2 = Get_le16(pData + 0xe);
  pSce->Data += 0x10;
  return 1;
}

ulong Sce_item_timer_set(SCE_TASK *pSce) {
  switch (pSce->Data[1]) {
  case EM_TUISEKI:
    G.Tuiseki_life = 800;
    break;
  case EM_TUISEKI12:
    G.Tuiseki_life = 800;
    break;
  case EM_TUISEKI2:
    G.Tuiseki_life = 800;
    break;
  }
  pSce->Data += 2;
  return 1;
}

ulong Sce_rdt40_flg_set(SCE_TASK *pSce) {
  uchar *pZd;
  GAME_WORK *pG;
  uchar *pData;
  LIGHT_ZONE_DATA *pZone;
  ushort *pCut;
  ulong Num;
  ulong No;

  pData = pSce->Data;
  pSce->Data += 4;
  pG = &G;
  if (pG->Zone_num != 0) {
    pZone = pG->pRoom->pZone;
    if (pZone->Cut <= pG->Cut_no) {
      return 1;
    }
    pCut = (ushort *)((uchar *)pZone + pZone->Ofs[pData[1]]);
    Num = pCut[0];
    pZd = (uchar *)(pCut + 2);
    No = pData[2];
    while (Num != 0) {
      if (No == 0) {
        if (pData[3]) {
          pZd[0] &= ~2;
        } else {
          pZd[0] |= 2;
        }
        break;
      }
      if (pZd[1] == 0) {
        pZd += 0xc;
      } else {
        pZd += 0x14;
      }
      No--;
      Num--;
    }
  }
  return 1;
}

ulong Sce_main_254_set(SCE_TASK *pSce) {
  Main.Vloop = pSce->Data[1];
  pSce->Data += 2;
  return 1;
}

ulong Parts_set(SCE_TASK *pSce) {
  PARTS_W *pP;
  ulong D2;
  char *pData;
  long D0;
  ulong D1;

  pData = (char *)pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  D2 = Get_le16(pData + 4);
  if (D1 >= 10) {
    pP = &(*(PARTS_W **)((uchar *)pSce->pWork + 0xC4))[D0];
  } else {
    pP = &((ENEMY_WORK *)pSce->pWork)->pSin_parts_ptr[D0];
  }
  switch (D1) {
  case 2:
    pP->Be_flg = (pP->Be_flg & 0xffff0000) | D2;
    break;
  case 3:
    pP->Be_flg = (pP->Be_flg & 0xffff) | (D2 << 16);
    break;
  case 0:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff0000) | D2;
    break;
  case 1:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff) | (D2 << 16);
    break;
  case 4:
    pP->Cdir_x = D2;
    break;
  case 5:
    pP->Cdir_y = D2;
    break;
  case 6:
    pP->Cdir_z = D2;
    break;
  case 7:
    pP->Old_x2 = D2;
    break;
  case 8:
    pP->Old_y2 = D2;
    break;
  case 9:
    pP->Old_z2 = D2;
    break;
  case 10:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff0000) | D2;
    break;
  case 11:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff) | (D2 << 16);
    break;
  }
  pSce->Data += 6;
  return 1;
}

ulong Em_reset(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;
  uchar *pData;

  pData = pSce->Data;
  pEm = G.pEnemy[pData[1] + 2];
  pEm->Be_flg = BE_ACTIVE;
  *(ulong *)&pEm->Routine_0 = 0;
  pEm->Status_flg = 0;
  pEm->Ground = ((char *)pEm)[9] * -1800;
  pEm->Damage_cnt = 0;
  pEm->In_screen = 0;
  pEm->Timer0 = 0;
  pEm->Timer1 = 0;
  pEm->Timer2 = 0;
  pEm->Timer3 = 0;
  if (pEm->pKage_work != 0) {
    ((KAGE_WORK *)pEm->pKage_work)->Use = 0;
  }
  pEm->pKage_work = 0;
  pEm->Sce_free0 = 0;
  pEm->Sce_free1 = 0;
  pEm->Sce_free2 = 0;
  pEm->Sce_free3 = 0;
  pEm->Water = 0;
  pEm->Foot_ofs = pEm->Sway_max = pEm->Sway_x = pEm->Sway_z =
      pEm->unk1C0 = pEm->Sway_flg = pEm->Sway_spd = 0;
  pEm->Parts0_pos_y = 0x1000;
  pEm->Climb_step_flg = pEm->Step_se_flg = 0;
  pEm->Damage_flg = 0;
  pEm->L_spl = 0;
  PartsWork_link(pEm, 0, pEm->pLink_kan_t_ptr);
  pSce->Data += 2;
  return 1;
}

ulong Sce_room_hist_set(SCE_TASK *pSce) {
  uchar i;
  GAME_WORK *pG;

  pG = &G;
  if (!(G.Status_flg & STAT_TUISEKI)) {
    pSce->Data += 4;
    return 1;
  }
  for (i = 0; i < 8; i++) {
    if (pG->Room_hist[i] == 0) {
      pG->Room_hist[i] = Get_le16(pSce->Data + 2);
      break;
    }
  }
  pSce->Data += 4;
  return 1;
}

ulong Sce_pl_free_ck(SCE_TASK *pSce) {
  pSce->Data++;
  if (PL->Damage_cnt == 0 && (!(G.Key & KEY_AIM) || (PL->Type & PL_TYPE_WEAPON_MASK) == 0) && (G.Key & KEY_ACTION) &&
      !(G.Status_flg & STAT_STATUS_LOCK) && !(Moji.Mess_flg & (MESSF_ACTIVE | MESSF_CLOSED)) && Game.Status_on == 0) {
    return 1;
  }
  return 0;
}

ulong Sce_plw_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = Get_le16(pSce->Data + 2);
  D1 = Get_le16(pSce->Data + 4);
  Bonus_add(D0, D1);
  pSce->Data += 6;
  return 1;
}

ulong Sce_status_set(SCE_TASK *pSce) {
  Game.Stop_bak = G.Stop_flg;
  St.St_type = 4;
  St.Map_view_no = pSce->Data[2];
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Status_on = 1;
  pSce->Data += 4;
  return 1;
}

ulong Sce_flg_clr(SCE_TASK *pSce) {
  uchar i;

  switch (G.Tuiseki_no) {
  case 3:
  case 4:
    for (i = 0; i < 10; i++) {
      Flg_off(G.Rnd_flg, i + 0x50);
    }
    break;
  case 5:
    for (i = 0; i < 20; i++) {
      Flg_off(G.Rnd_flg, i + 0x61);
    }
    break;
  case 6:
    for (i = 0; i < 7; i++) {
      Flg_off(G.Rnd_flg, i + 0x5a);
    }
    break;
  }
  pSce->Data++;
  return 1;
}
