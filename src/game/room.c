#include "types.h"
#include "snd_work.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "game_work.h"
#include "sce.h"
#include "snd_emu.h"
#include "debug_print.h"
#include "SND.h"
#include "misc_bgm.h"
#include "monitor.h"
#include "sub.h"
#include "sub_bgm.h"
#include "game_data.h"
#include "room.h"
#include "oba.h"
#include "em_sub.h"
#include "main.h"
#include "esp.h"
#include "shi_tsk.h"
#include "snd_sub.h"
#include "os_func.h"
#include "sce0.h"
#include "light.h"
#include "player.h"
#include "st_map.h"
#include "psp.h"
#include "gearbox.h"
#include "sys_flg.h"

/* Room set-up: loads the room's RDT, relocates it, loads its RBJ and starts the enemies. */

void Set_room(void);
void Rdt_reloc(ROOM *pRdt);
void Rbj_load(void);
void Em_init_move(void);

typedef struct ROOM_EM_WORK {
  ulong Be_flg;                   /* 0x000 */
  uchar Routine_0;                /* 0x004 */
  uchar pad5[0x46 - 0x5];
  ushort Type;                    /* 0x046 */
  uchar pad48[2];
  uchar Id;                       /* 0x04A */
  uchar pad4B[0xC8 - 0x4B];
  uchar Move_no;                  /* 0x0C8 */
  uchar Move_cnt;                 /* 0x0C9 */
  uchar padCA[0xD8 - 0xCA];
  short Timer0;                   /* 0x0D8 */
  short Timer1;                   /* 0x0DA */
  uchar padDC[0x144 - 0xDC];
  ushort Sce_flg;                 /* 0x144 */
} ROOM_EM_WORK;

/* A light zone of the room's zone and light files: a rectangle (0xC bytes)... */
typedef struct ROOM_LZ_RECT {
  ulong Flg;                      /* 0x0 */
  short X;                        /* 0x4 */
  short Z;                        /* 0x6 */
  ushort W;                       /* 0x8 */
  ushort D;                       /* 0xA */
} ROOM_LZ_RECT;

/* ...or a quad (0x14 bytes), when Quad is set. */
typedef struct ROOM_LZ_QUAD {
  uchar unk0;                     /* 0x0 */
  uchar Quad;                     /* 0x1 */
  ushort Id;                      /* 0x2 */
  short Xz[4][2];                 /* 0x4 */
} ROOM_LZ_QUAD;

/* A guide block of G.pRoom->pBlock (0x30 bytes), after a 8-byte header. */
typedef struct ROOM_BLK {
  short X;                        /* 0x00 */
  short Z;                        /* 0x02 */
  ushort W;                       /* 0x04 */
  ushort D;                       /* 0x06 */
  uchar pad8[0x20];
  ushort unk28;                   /* 0x28 */
  ushort unk2A;                   /* 0x2A */
  uchar pad2C[4];
} ROOM_BLK;

/* A guide point (8 bytes) of the block file. */
typedef struct ROOM_BLK_PT {
  short X;                        /* 0x0 */
  short Z;                        /* 0x2 */
  ushort W;                       /* 0x4 */
  ushort pad6;
} ROOM_BLK_PT;

void Set_room(void) {
  GAME_WORK *pG = &G;
  ulong Stage = pG->Stage_no;
  ulong Room = pG->Room_no;
  ENEMY_WORK *pPl = (ENEMY_WORK *)pG->Player;
  long i;
  ENEMY_WORK **ppEm;
  ROOM *pRdt;
  long Size;
  long j;
  long k;
  long Sub_reload;
  uchar Name[] = "Bio19/Data_j/rdt/R???.rdt";
  uchar Name_a[] = "Bio19/Data_aj/rdt/R???.rdt";

  {
    DPRINTF("Room set START\n");
    Name[18] = ascii_tbl[0][Stage + 1];
    Name[19] = ascii_tbl[0][Room >> 4];
    Name[20] = ascii_tbl[0][Room & 0xf];
    Name_a[19] = ascii_tbl[0][Stage + 1];
    Name_a[20] = ascii_tbl[0][Room >> 4];
    Name_a[21] = ascii_tbl[0][Room & 0xf];
    Name_a[12] = Lang_get();
    Name[11] = 'u';
    pG->pFree_work = pG->pRoom_data;
    pRdt = pG->pRoom = (ROOM *)pG->pFree_work;
    pG->Status_flg &= STAT_KEEP;
    pG->Room_enemy_flg = 0;
    pG->Room_player_flg = 0;
    *(ushort *)&G.Ctpage = Swap16(0xd05);
    Kage_work_init();
    Kage_work9_init();
    Memclr(pG->Em_default, 0x1fc);
    pG->pEnemy_end = &pG->pEnemy[2];
    pG->Em_cnt = 0;
    ppEm = &pG->pEnemy[1];
    i = 41;
    do {
      *ppEm = (ENEMY_WORK *)pG->Em_default;
      ppEm++;
    } while (--i > 0);
    pG->Em_bin_info[0].Use = 0;
    pG->Em_bin_info[1].Use = 0;
    pG->Em_bin_info[0].Id = 0xff;
    pG->Em_bin_info[1].Id = 0xff;
    pG->pObj_work_end = pG->Ob_model;
    for (i = 0; i < 32; i++) {
      pG->Ob_model->Be_flg = 0;
    }
    if (pPl->Id != pG->Change_player) {
      if (pG->Change_player >= 8) {
        if (pPl->Id < 8) {
          pPl->Life = 200;
          pPl->Status_flg = 0;
          pG->Pl_id_bak = pPl->Id;
        }
        G.Status_flg |= STAT_CARLOS;
        Snd_bank_load(0, 8, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
      } else {
        if (pPl->Id >= 8) {
          pPl->Life = 200;
          pPl->Status_flg = 0;
          pG->Change_player = pG->Pl_id_bak;
        } else {
          if (pG->Change_player == 1) {
            G.Item_list[0][0x12a] = 10;
          }
          if (pG->Pl_id_bak >= 2) {
            if (pG->Change_player <= 1) {
              pG->Change_player = pG->Pl_id_bak;
            }
          } else if (pG->Change_player >= 2) {
            pG->Pl_id_bak = pG->Change_player;
          }
        }
        G.Status_flg &= ~STAT_CARLOS;
        Snd_bank_load(0, 2, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
      }
      pPl->Id = pG->Change_player;
      pPl->Max_life = 200;
      St_chenge_pl(pG->Change_player);
      Player_set(pPl);
      *(ulong *)&pPl->Routine_0 = 0;
    }
    Snd_bgm_fade_wait();
    Sub_reload = 0;
    ssw.Main_on = 0;
    DPRINTF("Cd.Main_read : %x Snd.Snd_seq_data[MAIN_BGM].file_id : %x\n", Cd.Main_read, Snd.Snd_seq_data[0].file_id);
    if (Cd.Main_read != 0xff && Cd.Main_read != Snd.Snd_seq_data[0].file_id) {
      DPRINTF("MAIN BGM NO RELEASE\n");
      SndAllPop();
      Snd_bgm_load(0);
      SndSyncLoadBGM();
      if (get_sbb_mode() == 0) {
        Sub_reload = 1;
      }
    } else if (Cd.Main_read == 0xff) {
      if (ssw.Main_bank) {
        ssw.Main_on = 1;
      } else {
        ssw.Main_on = 0;
      }
      ssw.Main_bank = 0;
    }
    DPRINTF("Cd.Sub_read : %x Snd.Snd_seq_data[SUB0_BGM].file_id : %x\n", Cd.Sub_read, Snd.Snd_seq_data[1].file_id);
    if (Sub_reload == 1 || (Cd.Sub_read != 0xff && Cd.Sub_read != Snd.Snd_seq_data[1].file_id)) {
      if (ssw.Main_on) {
        DPRINTF("no main bgm. replace sub bgm. all data free\n");
        SndAllPop();
      } else {
        SndSubPop();
      }
      Snd_bgm_load(1);
      SndSyncLoadBGM();
    } else if (Cd.Sub_read == 0xff) {
      DPRINTF("no on memory main bgm.\n");
      ssw.Sub_bank = 0;
      if (get_sbb_mode() == 1) {
        SndCloseStream();
      }
    }
    if (Rdt_a_ck()) {
      Size = Size = File_load_prio((char *)Name_a, pRdt);
      DPRINTF("file name : %s\n", Name_a);
    } else {
      Size = File_load_prio((char *)Name, pRdt);
      DPRINTF("file name : %s\n", Name);
    }
  }
  Rdt_reloc(pRdt);
  DCStoreRange(pG->pFree_work, Size);
  pG->pFree_work += Size;
  Task_sleep(1);
  Esp_init_R();
  SndSEPop();
  Task_sleep(1);
  Snd_room_vb_load();
  Cut_change(pG->Cut_no);
  Oba_init();
  Psp_flg_init();
  Sce_model_init();
  Light_zone_init();
  if (G.System_flg & SYS_DEMO) {
    Random[0] = *(ulong *)(Game.Tbl + 0x714);
    G.Sce_random = *(short *)(Game.Tbl + 0x718);
    Sce.Rnd_ctr = 0;
  }
  Sce_scheduler_set();
  Rbj_load();
  Psp_init();
  Snd_emse_trans();
  if (G.System_flg & SYS_DEMO) {
    Random[0] = *(ulong *)(Game.Tbl + 0x714);
    G.Sce_random = *(short *)(Game.Tbl + 0x718);
    Sce.Rnd_ctr = 0;
    if (Game.No == 1) {
      for (j = 0; j < 6; j++) {
        Rnd();
      }
    } else if (Game.No == 2) {
      for (k = 0; k < 7; k++) {
        Rnd();
      }
    }
  }
  DPRINTF("Room set EXIT\n");
  DPRINTF("--------- Ota %d,%d\n");
  DPRINTF("%x < %x\n");
  Em_init_move();
  St_room_set(Stage, Room);
}

void Rdt_reloc(ROOM *pRdt) {
  LIGHT_DATA *pL;
  long i;
  long k;
  ushort *pF;
  short *pHed;
  SCA_DATA *pSca;
  ROOM_BLK *pBe;
  ushort *pBlk;
  ROOM_LZ_RECT *pZr;
  LIGHT_CUT *pC;
  ROOM_LZ_QUAD *pZq;
  ROOM_LZ_RECT *pZb;
  ulong *pLw;
  LIGHT_ZONE_DATA *pZd;
  float f;
  long Ofs_tbl[32];
  ulong *p;
  long j;
  SCA_DATA *pSca_end;
  VCUT *pV;
  long n;
  long Id;
  long Mode;
  ushort *pZc;
  ROOM_BLK_PT *pBp;

  DPRINTF(&j);
  pZq = pZq;
  for (i = 0; i < 32; i++) {
    G.Ob_model[i].Type = 0;
  }
  p = (ulong *)&pRdt->pad8;
  do {
    if (*p) {
      *p = (ulong)pRdt + Swap32(*p);
    }
    p++;
  } while (p < (ulong *)((ulong)pRdt + 0x60));
  for (i = 0; i < pRdt->nCut; i++) {
    pRdt->pRcut[i].pSp = (uchar *)((ulong)pRdt + Swap32((ulong)pRdt->pRcut[i].pSp));
    pRdt->pRcut[i].End_flg = Swap16(pRdt->pRcut[i].End_flg);
    pRdt->pRcut[i].ViewR = Swap16(pRdt->pRcut[i].ViewR);
    for (j = 0; j < 3; j++) {
      pRdt->pRcut[i].View_p[j] = Get_le32(&pRdt->pRcut[i].View_p[j]);
    }
    for (j = 0; j < 3; j++) {
      pRdt->pRcut[i].View_r[j] = Get_le32(&pRdt->pRcut[i].View_r[j]);
    }
  }
  for (i = 0; i < pRdt->nOmodel; i++) {
    pRdt->pOmodel[i].pModel = Swap32(pRdt->pOmodel[i].pModel);
    pRdt->pOmodel[i].pTmd = Swap32(pRdt->pOmodel[i].pTmd);
    pRdt->pOmodel[i].pModel += (ulong)pRdt;
    pRdt->pOmodel[i].pTmd += (ulong)pRdt;
  }
  pHed = (short *)pRdt->pSca;
  pSca = pRdt->pSca;
  if (pHed) {
    pHed[0] = Get_le16(&pHed[0]);
    pHed[1] = Get_le16(&pHed[1]);
    pHed[2] = Get_le16(&pHed[2]);
    pHed[3] = Get_le16(&pHed[3]);
    pHed[4] = Get_le16(&pHed[4]);
    pHed[5] = Get_le16(&pHed[5]);
    pHed[6] = Get_le16(&pHed[6]);
    pHed[7] = Get_le16(&pHed[7]);
    pSca_end = pSca + pHed[0];
    while (++pSca != pSca_end) {
      pSca->X = Get_le16(&pSca->X);
      pSca->Z = Get_le16(&pSca->Z);
      pSca->X2 = Get_le16(&pSca->X2);
      pSca->Z2 = Get_le16(&pSca->Z2);
      pSca->Id = Swap16(pSca->Id);
      pSca->Type = Swap16(pSca->Type);
      pSca->Floor = Swap32(pSca->Floor);
    }
  }
  pV = pRdt->pVcut;
  if (pV) {
    while (pV->Be_flg != 0xff) {
      for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
          pV->Xz[i][j] = Get_le16(&pV->Xz[i][j]);
        }
      }
      pV++;
    }
  }
  n = 0;
  Id = Room_id_get(0);
  pLw = (ulong *)pRdt->pLight;
  if (pLw) {
    *pLw = Get_le32(pLw);
    pL = (LIGHT_DATA *)((ulong)pRdt->pLight + *pLw);
    while (*(ulong *)pL != 0xffffffff) {
      if ((ulong)pL + 0x28 > (ulong)pRdt->pRcut->pSp) {
        break;
      }
      for (j = 0; j < 3; j++) {
        Mode = 0;
        switch (Id) {
        case 0x105:
          if (n == 15 && pL->Mode[j] == 0) {
            Mode = 1;
          }
          break;
        case 0x312:
          if (n == 0 && pL->Mode[j] == 0) {
            Mode = 1;
          }
          break;
        case 0x309:
          if (n == 4 && pL->Mode[j] == 0) {
            Mode = 1;
          }
          break;
        case 0x315:
          if (n == 0 && pL->Mode[j] == 0) {
            Mode = 1;
          }
          break;
        case 0x417:
          if (n == 0 && j == 0) {
            Mode = 1;
          }
          break;
        case 0x507:
          if (n == 0 && pL->Mode[j] == 0) {
            Mode = 1;
          }
          break;
        case 0x30d:
          if (pL->Col[j][0] <= pL->Col[j][1] || pL->Col[j][0] <= pL->Col[j][2]) {
            Mode = 1;
          }
          break;
        case 0x510:
          if (n != 6) {
            break;
          }
        case 0x402:
          if (pL->Col[j][1] > pL->Col[j][0] && pL->Col[j][1] > pL->Col[j][2]) {
            Mode = 4;
          } else {
            Mode = 3;
          }
          break;
        }
        for (k = 0; k < 3; k++) {
          pL->Pos[j][k] = Get_le16(&pL->Pos[j][k]);
          switch (Mode) {
          case 1:
            f = pL->Col[j][k];
            pL->Col[j][k] = 0.75f * f;
            break;
          case 2:
            f = pL->Col[j][k];
            f *= 1.25f;
            if (f > 255.0f) {
              f = 255.0f;
            }
            pL->Col[j][k] = f;
            break;
          case 3:
            f = pL->Col[j][k];
            pL->Col[j][k] = 0.45f * f;
            break;
          case 4:
            f = pL->Col[j][k];
            f *= 1.5f;
            if (f > 255.0f) {
              f = 255.0f;
            }
            pL->Col[j][k] = f;
            break;
          }
        }
        pL->L[j] = Swap16(pL->L[j]);
      }
      pL++;
      n++;
    }
    pLw++;
    pC = (LIGHT_CUT *)pLw;
    for (j = 0; j < pRdt->nCut; j++) {
      pC->n = Swap16(pC->n);
      pC->Ofs = Swap16(pC->Ofs);
      for (k = 0; k < j; k++) {
        if (pC->Ofs == Ofs_tbl[k]) {
          break;
        }
      }
      Ofs_tbl[j] = pC->Ofs;
      if (k == j) {
        pZr = (ROOM_LZ_RECT *)((ulong)pRdt->pLight + pC->Ofs);
        for (k = 0; k < pC->n; k++) {
          pZr->Flg = Swap32(pZr->Flg);
          pZr->X = Get_le16(&pZr->X);
          pZr->Z = Get_le16(&pZr->Z);
          pZr->W = Swap16(pZr->W);
          pZr->D = Swap16(pZr->D);
          pZr++;
        }
      }
      pC++;
    }
  }
  pZd = pRdt->pZone;
  if (pZd) {
    pZd->Num = Swap16(pZd->Num);
    pZd->Cut = Swap16(pZd->Cut);
    pLw = (ulong *)pZd->Ofs;
    for (j = 0; j < pZd->Cut; j++) {
      *pLw = Get_le32(pLw);
      pZc = (ushort *)((ulong)pZd + *pLw);
      pZc[0] = Swap16(pZc[0]);
      pZc[1] = Swap16(pZc[1]);
      pZq = (ROOM_LZ_QUAD *)(pZc + 2);
      for (i = 0; i < pZc[0]; i++) {
        pZq->Id = Swap16(pZq->Id);
        if (pZq->Quad) {
          for (k = 0; k < 4; k++) {
            pZq->Xz[k][0] = Get_le16(&pZq->Xz[k][0]);
            pZq->Xz[k][1] = Get_le16(&pZq->Xz[k][1]);
          }
          pZq++;
        } else {
          pZb = (ROOM_LZ_RECT *)pZq;
          pZb->X = Get_le16(&pZb->X);
          pZb->Z = Get_le16(&pZb->Z);
          pZb->W = Swap16(pZb->W);
          pZb->D = Swap16(pZb->D);
          pZb++;
          pZq = (ROOM_LZ_QUAD *)pZb;
        }
      }
      pLw++;
    }
  }
  pF = pRdt->pFloor;
  if (pF) {
    *pF = j = Get_le16(pF);
    pF++;
    for (i = 0; i < j; i++) {
      if (pF < (ushort *)pRdt->pScd) {
        pF[0] = Get_le16(&pF[0]);
      }
      if (&pF[1] < (ushort *)pRdt->pScd) {
        pF[1] = Get_le16(&pF[1]);
      }
      if (&pF[2] < (ushort *)pRdt->pScd) {
        pF[2] = Get_le16(&pF[2]);
      }
      if (&pF[3] < (ushort *)pRdt->pScd) {
        pF[3] = Get_le16(&pF[3]);
      }
      if (&pF[4] < (ushort *)pRdt->pScd) {
        pF[4] = Get_le16(&pF[4]);
      }
      if (&pF[5] < (ushort *)pRdt->pScd) {
        pF[5] = Get_le16(&pF[5]);
      }
      pF += 6;
    }
  }
  pBlk = (ushort *)pRdt->pBlock;
  pBe = (ROOM_BLK *)(pBlk + 4);
  if (pBlk) {
    pBlk[1] = Swap16(pBlk[1]);
    pBlk[2] = Swap16(pBlk[2]);
    pBlk[3] = Swap16(pBlk[3]);
    for (i = 0; i < *(uchar *)pBlk; i++) {
      pBe->X = Get_le16(&pBe->X);
      pBe->Z = Get_le16(&pBe->Z);
      pBe->W = Swap16(pBe->W);
      pBe->D = Swap16(pBe->D);
      pBe->unk28 = Swap16(pBe->unk28);
      pBe->unk2A = Swap16(pBe->unk2A);
      pBe++;
    }
    pBp = (ROOM_BLK_PT *)((ulong)pBlk + pBlk[2]);
    for (i = pBlk[2]; i < pBlk[3]; i += 8) {
      pBp->X = Get_le16(&pBp->X);
      pBp->Z = Get_le16(&pBp->Z);
      pBp->W = Swap16(pBp->W);
      pBp++;
    }
  }
}

void Set_stage(void) {
  ulong size;

  size = Prog_execute(2, G.Stage_no + 0x11) + 3;
  G.pRoom_data = (void *)(Free_work_buf + (size & ~3) + 0xbe100);
  Task_sleep(1);
}

void Rbj_load(void) {
  uchar i = 0;
  uchar *pTbl;
  ulong Bits;
  uchar *pRbj;
  uchar *pEnt;
  uchar nRbj;
  long Size;
  uchar Name[0x28] = "bio19/room/rbj/r????.rbj";

  if (Sce.Se_vol != 0xff) {
    Name[16] = G.Stage_no + '1';
    Name[17] = G.Room_no / 16 + '0';
    Name[18] = G.Room_no % 16 < 10 ? G.Room_no % 16 + '0' : G.Room_no % 16 + 'a' - 10;
    Name[19] = Sce.Se_vol + '0';
    Size = File_load_prio((char *)Name, G.pFree_work);
    G.pRoom->pRbj = G.pFree_work;
    G.pFree_work += Size;
    pRbj = G.pRoom->pRbj;
    pTbl = pRbj + Get_le32(G.pRoom->pRbj);
    nRbj = Get_le32(G.pRoom->pRbj + 4);
    do {
      pEnt = pRbj + Get_le32(pTbl);
      Bits = Get_le32(pEnt);
      if (Bits & 1) {
        PL->pRoom_kan_t_ptr = (ulong *)(pEnt + 4);
        PL->pRoom_seq_t_ptr = (ulong *)(pRbj + Get_le32(pTbl + 4));
      }
      Bits >>= 1;
      while (Bits != 0) {
        if (Bits & 1) {
          if (i < 15) {
            if (G.pEnemy[i + 1]->Be_flg & BE_ACTIVE) {
              G.pEnemy[i + 1]->pRoom_kan_t_ptr = (ulong *)(pEnt + 4);
              G.pEnemy[i + 1]->pRoom_seq_t_ptr = (ulong *)(pRbj + Get_le32(pTbl + 4));
            }
          } else if (i < 23) {
            G.pEnemy[i - 15]->pStairs_kan_t_ptr = (ulong *)(pEnt + 4);
            G.pEnemy[i - 15]->pStairs_seq_t_ptr = (ulong *)(pRbj + Get_le32(pTbl + 4));
          } else {
            G.pEnemy[i - 23]->pStairs_limb_kan_t_ptr = (ulong *)(pEnt + 4);
            G.pEnemy[i - 23]->pStairs_limb_seq_t_ptr = (ulong *)(pRbj + Get_le32(pTbl + 4));
          }
        }
        Bits >>= 1;
        i++;
      }
      pTbl += 8;
      i = 0;
    } while (--nRbj != 0);
  }
}

void Em_init_move(void) {
  ROOM_EM_WORK *pEm;
  ROOM_EM_WORK **ppEm;
  ulong D1;
  ulong D2;
  ulong D0;

  D0 = 0;
  if (G.Stop_flg & STOP_ENEMY) {
    G.Stop_flg &= ~STOP_ENEMY;
    D2 = 1;
  } else {
    D2 = 0;
  }
  Pl_room_init(PL);
  for (ppEm = (ROOM_EM_WORK **)&G.pEnemy[1]; ppEm != (ROOM_EM_WORK **)G.pEnemy_end; ppEm++) {
    pEm = *ppEm;
    G.pEm = (struct ENEMY_WORK *)pEm;
    if (pEm->Be_flg & BE_ACTIVE) {
      D1 = pEm->Timer0;
      G.Em_move_tbl[pEm->Id - 0x10]((struct ENEMY_WORK *)pEm);
      if (D1) {
        SET_ROUTINE_W(pEm, ((D1 & 0xff00) - 0x100) | RT_SCE);
        pEm->Move_no = D1;
        pEm->Move_cnt = 0;
        pEm->Sce_flg = pEm->Timer1;
        G.Em_move_tbl[pEm->Id - 0x10]((struct ENEMY_WORK *)pEm);
      }
      pEm->Type |= D0;
    }
  }
  if (D2) {
    G.Stop_flg |= STOP_ENEMY;
  }
}
