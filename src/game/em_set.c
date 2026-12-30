#include "types.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_work.h"
#include "game_work.h"
#include "sys_flg.h"
#include "misc_bgm.h"
#include "tmd.h"
#include "monitor.h"
#include "game_data.h"
#include "em_move.h"
#include "sub.h"
#include "shi_tsk.h"
#include "msl_func.h"
#include "gxt.h"
#include "md_sub.h"
#include "sub_limb.h"
#include "em_id.h"

/* File names patched in place: [0x11]/[0x12] are the enemy id in hex. */
uchar Em_set_tim_name[0x28] = "bio19/room/emd/em10.tim";
uchar Em_set_emd_name[0x28] = "bio19/room/emd/em10.emd";
uchar Em_set_emd08_name[0x28] = "bio19/room/emd08/em10.emd"; /* [0x13]/[0x14] are the id */
/* Variants of enemies 0x5B and 0x5F. */
void Em_set_name_var(long Id, uchar *pName) {
  ulong Var;

  if (Id == EM_JILL2 || Id == EM_JILL) {
    Var = Jill_costume_get();
    switch (Var) {
    case 1:
      pName[0x11] = '6';
      pName[0x12] = '2';
      break;
    case 2:
      pName[0x11] = '6';
      pName[0x12] = '3';
      break;
    case 3:
      pName[0x11] = '6';
      pName[0x12] = '4';
      break;
    case 4:
      pName[0x11] = '6';
      pName[0x12] = '5';
      break;
    case 5:
      pName[0x11] = '6';
      pName[0x12] = '6';
      break;
    case 6:
      pName[0x11] = '7';
      pName[0x12] = '0';
      break;
    case 7:
      pName[0x11] = '7';
      pName[0x12] = '1';
      break;
    }
  } else {
    return;
  }
}

ulong Emd_load_d(ulong Id, ENEMY_WORK *pEm, ulong Mem_top, ENEMY_WORK *pOrg) {
  ulong pHead;
  ulong Hex;
  long nShift;
  GAME_WORK *pG;
  ulong Size;
  ulong Size2;
  ulong Ofs;
  long H;
  long W;
  char Buf[0x28];

  pG = &G;
  Em_set_tim_name[0x11] = '0';
  Em_set_tim_name[0x12] = '0';
  Em_set_tim_name[0x11] += Id >> 4;
  Hex = Id & 0xf;
  if (Hex > 9) {
    Hex += 0x57;
  } else {
    Hex += 0x30;
  }
  Em_set_tim_name[0x12] = Hex;
  Em_set_name_var(Id, Em_set_tim_name);
  File_load_prio((char *)Em_set_tim_name, (void *)Mem_top);
  pEm->Clut = pG->Cclut;
  pEm->Tpage = pG->Ctpage;
  Gxt_tpage_pos_get(pEm->Tpage, &H, &W);
  Gxt_vram_load_ofs(Mem_top, 0, 0, H, W, 1, 1, pEm->Clut << 6);
  Mapping_tim((void *)Mem_top);
  DPRINTF("tim mapping ok\n");
  if (pEm->Id == EM_TUISEKI3) {
    strcpy(Buf, (char *)Em_set_tim_name);
    strcpy(&Buf[0x13], "_.tim");
    File_load_prio((char *)Buf, (void *)Mem_top);
    Gxt_vram_load(Mem_top, 0, 0, 1, 0);
  }
  Task_sleep(1);
  DPRINTF("task_sleep end\n");
  if (PL->Id < 8) {
    Em_set_emd_name[0x11] = '0';
    Em_set_emd_name[0x12] = '0';
    Em_set_emd_name[0x11] += Id >> 4;
    Hex = Id & 0xf;
    if (Hex > 9) {
      Hex += 0x57;
    } else {
      Hex += 0x30;
    }
    Em_set_emd_name[0x12] = Hex;
    Em_set_name_var(Id, Em_set_emd_name);
    Size = File_load_prio((char *)Em_set_emd_name, (void *)Mem_top);
  } else {
    Em_set_emd08_name[0x13] = '0';
    Em_set_emd08_name[0x14] = '0';
    Em_set_emd08_name[0x13] += Id >> 4;
    Hex = Id & 0xf;
    if (Hex > 9) {
      Hex += 0x57;
    } else {
      Hex += 0x30;
    }
    Em_set_emd08_name[0x14] = Hex;
    if (Em_set_emd08_name[0x13] < '5') {
      Size = File_load_prio((char *)Em_set_emd08_name, (void *)Mem_top);
    } else {
      Em_set_emd_name[0x11] = '0';
      Em_set_emd_name[0x12] = '0';
      Em_set_emd_name[0x11] += Id >> 4;
      Hex = Id & 0xf;
      if (Hex > 9) {
        Hex += 0x57;
      } else {
        Hex += 0x30;
      }
      Em_set_emd_name[0x12] = Hex;
      Em_set_name_var(Id, Em_set_emd_name);
      Size = File_load_prio((char *)Em_set_emd_name, (void *)Mem_top);
    }
  }
  pHead = Mem_top + Get_le32((void *)Mem_top);
  pEm->pSkin_pos = (ulong *)(Mem_top + Get_le32((void *)pHead));
  pEm->pSa_dat = (ulong *)(Mem_top + Get_le32((void *)(pHead + 4)));
  pEm->pSeq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 8)));
  pEm->pLink_kan_t_ptr = pEm->pKan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0xc)));
  pEm->pSub0_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x10)));
  pEm->pSub0_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x14)));
  pEm->pSub1_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x18)));
  pEm->pSub1_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x1c)));
  pEm->pLimb_len = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x20)));
  pEm->pWep_limb_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x24)));
  pEm->pWep_limb_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x28)));
  pEm->pWep_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x2c)));
  pEm->pWep_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x30)));
  Limb_len_conv((short *)pEm->pLimb_len);
  pEm->pTmd = Mem_top + Get_le32((void *)(pHead + 0x38));
  pEm->Poly_rgb = 0x808080;
  pEm->pTex = (uchar *)(Mem_top + Get_le32((void *)(pHead + 0x34)));
  if (*(ulong *)pEm->pTex != 0) {
    Tmd_swap((ulong)pEm->pTex);
    Mapping_tmd((ulong)pEm->pTex, pEm->Tpage, pEm->Clut);
    pEm->pTex += 8;
  }
  Size2 = Size - Get_le32((void *)(pHead + 0x38));
  if (pEm->Model_type & 0x80) {
    Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 0x10))),
                (void *)(Mem_top + Get_le32((void *)(pHead + 0x38))), Size2);
    pEm->pTmd = Mem_top + Get_le32((void *)(pHead + 0x10));
    pEm->pSub0_kan_t_ptr = pOrg->pSub0_kan_t_ptr;
    pEm->pSub0_seq_t_ptr = pOrg->pSub0_seq_t_ptr;
    pEm->pSub1_kan_t_ptr = pOrg->pSub1_kan_t_ptr;
    pEm->pSub1_seq_t_ptr = pOrg->pSub1_seq_t_ptr;
  }
  if (pEm->Model_type & 0x40) {
    Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 8))),
                (void *)(Mem_top + Get_le32((void *)(pHead + 0x10))),
                Size - Get_le32((void *)(pHead + 0x10)));
    nShift = Get_le32((void *)(pHead + 0x10)) - Get_le32((void *)(pHead + 8));
    nShift >>= 2;
    pEm->pTmd -= nShift << 2;
    pEm->pSub0_seq_t_ptr -= nShift;
    pEm->pSub0_kan_t_ptr -= nShift;
    pEm->pSub1_seq_t_ptr -= nShift;
    pEm->pSub1_kan_t_ptr -= nShift;
    pEm->pSeq_t_ptr = ((ENEMY_WORK *)pG->Player)->pSeq_t_ptr;
    pEm->pLink_kan_t_ptr = pEm->pKan_t_ptr = ((ENEMY_WORK *)pG->Player)->pKan_t_ptr;
  }
  if (pEm->Model_type & 0x20) {
    nShift = Mem_top + Get_le32((void *)(pHead + 0xc));
    Ofs = Get_le32((void *)nShift) >> 16;
    Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 0xc)) + Ofs),
                (void *)(Mem_top + Get_le32((void *)(pHead + 0x38))), Size2);
    pEm->pTmd = Mem_top + Get_le32((void *)(pHead + 0xc)) + Ofs;
    pEm->pKan_t_ptr = pOrg->pKan_t_ptr;
    pEm->pSeq_t_ptr = pOrg->pSeq_t_ptr;
    pEm->pSub0_seq_t_ptr = pOrg->pSub0_seq_t_ptr;
    pEm->pSub0_kan_t_ptr = pOrg->pSub0_kan_t_ptr;
    pEm->pSub1_seq_t_ptr = pOrg->pSub1_seq_t_ptr;
    pEm->pSub1_kan_t_ptr = pOrg->pSub1_kan_t_ptr;
    pEm->pLimb_len = pOrg->pLimb_len;
    pEm->pWep_limb_seq_t_ptr = pOrg->pWep_limb_seq_t_ptr;
    pEm->pWep_limb_kan_t_ptr = pOrg->pWep_limb_kan_t_ptr;
    pEm->pWep_seq_t_ptr = pOrg->pWep_seq_t_ptr;
    pEm->pWep_kan_t_ptr = pOrg->pWep_kan_t_ptr;
  }
  if (pEm->Id >= 0x50 && (G.Status_flg & STAT_EM_MOT_BUF)) {
    G.Status_flg &= ~STAT_EM_MOT_BUF;
    nShift = Get_le32((void *)(pHead + 0x10)) - Get_le32((void *)(pHead + 8));
    Mem_copy(&Free_work_buf[0xA4100], (void *)(Mem_top + Get_le32((void *)(pHead + 8))), nShift);
    pEm->pSeq_t_ptr = (ulong *)&Free_work_buf[0xA4100];
    pEm->pLink_kan_t_ptr = pEm->pKan_t_ptr =
        (ulong *)(Free_work_buf + (Get_le32((void *)(pHead + 0xc)) - Get_le32((void *)(pHead + 8))) + 0xA4100);
    nShift >>= 2;
    Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 8))),
                (void *)(Mem_top + Get_le32((void *)(pHead + 0x10))),
                Size - Get_le32((void *)(pHead + 0x10)));
    pEm->pTmd -= nShift << 2;
    pEm->pSub0_seq_t_ptr -= nShift;
    pEm->pSub0_kan_t_ptr -= nShift;
    pEm->pSub1_seq_t_ptr -= nShift;
    pEm->pSub1_kan_t_ptr -= nShift;
    pEm->pLimb_len -= nShift;
    pEm->pWep_limb_seq_t_ptr -= nShift;
    pEm->pWep_limb_kan_t_ptr -= nShift;
    pEm->pWep_seq_t_ptr -= nShift;
    pEm->pWep_kan_t_ptr -= nShift;
  }
  Tmd_swap(pEm->pTmd);
  Mapping_tmd(pEm->pTmd, pEm->Tpage, pEm->Clut);
  pEm->pTmd += 8;
  return (ulong)((ulong *)pEm->pTmd + (Size2 >> 2) - 2);
}

void Em_move_tbl_set(void) {
  GAME_WORK *pG = &G;

  pG->Em_bin_info[0].Id = 0xff;
  pG->Em_bin_info[1].Id = 0xff;
  pG->Em_ov_mtbl[0][EM_ZON_NOR - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_WOMAN - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_DEBU - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_WOMAN2 - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_POL - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_BK - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_SWT - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_NOR2 - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_GUCHO - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MANY3 - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MSA - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MDOC - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_WOMAN3 - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MANYPOL - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MANY2 - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_ZON_MANY - 0x10] = Em116;
  pG->Em_ov_mtbl[0][EM_DOG - 0x10] = Em120;
  pG->Em_ov_mtbl[0][EM_KARASU - 0x10] = Em121;
  pG->Em_ov_mtbl[0][EM_HUNTER - 0x10] = Em122;
  pG->Em_ov_mtbl[0][EM_NEW_ENEMY - 0x10] = Em123;
  pG->Em_ov_mtbl[0][EM_HUNTER_S - 0x10] = Em122;
  pG->Em_ov_mtbl[0][EM_KUMO - 0x10] = Em125;
  pG->Em_ov_mtbl[0][EM_KOKUMO - 0x10] = Em126;
  pG->Em_ov_mtbl[0][EM_DD_EGG - 0x10] = Em127;
  pG->Em_ov_mtbl[0][EM_DD2 - 0x10] = Em123;
  pG->Em_ov_mtbl[0][EM_YOUHEI - 0x10] = Em12c;
  pG->Em_ov_mtbl[0][EM_ZON_HAND - 0x10] = Em12d;
  pG->Em_ov_mtbl[0][EM_ZON_MURPHY - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_ZON_MARVIN - 0x10] = Em110;
  pG->Em_ov_mtbl[0][EM_MIMIZU - 0x10] = Em130;
  pG->Em_ov_mtbl[0][EM_MIMIZU_S - 0x10] = Em132;
  pG->Em_ov_mtbl[0][EM_MIMIZU0 - 0x10] = Em133;
  pG->Em_ov_mtbl[0][EM_TUISEKI - 0x10] = Em134;
  pG->Em_ov_mtbl[0][EM_TUISEKI12 - 0x10] = Em134;
  pG->Em_ov_mtbl[0][EM_TUISEKI2 - 0x10] = Em136;
  pG->Em_ov_mtbl[0][EM_TUISEKI_SYO - 0x10] = Em137;
  pG->Em_ov_mtbl[0][EM_TUISEKI3 - 0x10] = Em138;
  pG->Em_ov_mtbl[0][EM_TUISEKI3_SYO - 0x10] = Em139;
  pG->Em_ov_mtbl[0][EM_TUISEKI2_TEN - 0x10] = Em136;
  pG->Em_ov_mtbl[0][EM_TUISEKI12_SYO - 0x10] = Em137;
  pG->Em_ov_mtbl[0][EM_HELI_NOR - 0x10] = Em13e;
  pG->Em_ov_mtbl[0][EM_HELI - 0x10] = Em13e;
  pG->Em_ov_mtbl[0][EM_CODE - 0x10] = Em140;
  pG->Em_ov_mtbl[1][EM_ZON_NOR - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_WOMAN - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_DEBU - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_WOMAN2 - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_POL - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_BK - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_SWT - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_NOR2 - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_GUCHO - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MANY3 - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MSA - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MDOC - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_WOMAN3 - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MANYPOL - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MANY2 - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_ZON_MANY - 0x10] = Em116;
  pG->Em_ov_mtbl[1][EM_DOG - 0x10] = Em120;
  pG->Em_ov_mtbl[1][EM_KARASU - 0x10] = Em121;
  pG->Em_ov_mtbl[1][EM_HUNTER - 0x10] = Em122;
  pG->Em_ov_mtbl[1][EM_NEW_ENEMY - 0x10] = Em123;
  pG->Em_ov_mtbl[1][EM_HUNTER_S - 0x10] = Em122;
  pG->Em_ov_mtbl[1][EM_KUMO - 0x10] = Em125;
  pG->Em_ov_mtbl[1][EM_KOKUMO - 0x10] = Em126;
  pG->Em_ov_mtbl[1][EM_DD_EGG - 0x10] = Em127;
  pG->Em_ov_mtbl[1][EM_DD2 - 0x10] = Em123;
  pG->Em_ov_mtbl[1][EM_YOUHEI - 0x10] = Em12c;
  pG->Em_ov_mtbl[1][EM_ZON_HAND - 0x10] = Em12d;
  pG->Em_ov_mtbl[1][EM_ZON_MURPHY - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_ZON_MARVIN - 0x10] = Em110;
  pG->Em_ov_mtbl[1][EM_MIMIZU - 0x10] = Em130;
  pG->Em_ov_mtbl[1][EM_MIMIZU_S - 0x10] = Em132;
  pG->Em_ov_mtbl[1][EM_MIMIZU0 - 0x10] = Em133;
  pG->Em_ov_mtbl[1][EM_TUISEKI - 0x10] = Em134;
  pG->Em_ov_mtbl[1][EM_TUISEKI12 - 0x10] = Em134;
  pG->Em_ov_mtbl[1][EM_TUISEKI2 - 0x10] = Em136;
  pG->Em_ov_mtbl[1][EM_TUISEKI_SYO - 0x10] = Em137;
  pG->Em_ov_mtbl[1][EM_TUISEKI3 - 0x10] = Em138;
  pG->Em_ov_mtbl[1][EM_TUISEKI3_SYO - 0x10] = Em139;
  pG->Em_ov_mtbl[1][EM_TUISEKI2_TEN - 0x10] = Em136;
  pG->Em_ov_mtbl[1][EM_TUISEKI12_SYO - 0x10] = Em137;
  pG->Em_ov_mtbl[1][EM_HELI_NOR - 0x10] = Em13e;
  pG->Em_ov_mtbl[1][EM_HELI - 0x10] = Em13e;
  pG->Em_ov_mtbl[1][EM_CODE - 0x10] = Em140;
}

uchar Em_bin_name[] = "bio19/prog/em00_0.bin";

/* Picks the overlay slot of an enemy's move routine; ids sharing a binary share a slot. */
void Em_bin_load(ulong Id) {
  GAME_WORK *pG = &G;
  ulong k;
  long n;
  ulong Hex;

  if (!pG->Em_ov_mtbl[0][Id - 16]) {
    return;
  }
  if ((Id & 0xe0) && Id != EM_ZON_MURPHY && Id != EM_ZON_MARVIN) {
    k = Id;
    if (k == EM_HUNTER_S) {
      k = EM_HUNTER;
    }
    if (k == EM_DD2) {
      k = EM_NEW_ENEMY;
    }
    if (k == EM_TUISEKI12) {
      k = EM_TUISEKI;
    }
    if (k == EM_TUISEKI12_SYO) {
      k = EM_TUISEKI_SYO;
    }
    if (k == EM_TUISEKI2_TEN) {
      k = EM_TUISEKI2;
    }
    if (k == EM_HELI_NOR) {
      k = EM_HELI;
    }
  } else {
    k = EM_ZON_NOR;
    if (Id == EM_ZON_MANY || Id == EM_ZON_MANY2 || Id == EM_ZON_MANYPOL ||
        Id == EM_ZON_WOMAN3 || Id == EM_ZON_MDOC || Id == EM_ZON_MSA ||
        Id == EM_ZON_MANY3 || Id == EM_ZON_GUCHO || Id == EM_ZON_SWT) {
      k = EM_ZON_MANY;
    }
  }
  for (n = 0; n < 2; n++) {
    if (pG->Em_bin_info[n].Id == k) {
      pG->Em_bin_info[n].Use = 1;
      pG->Em_move_tbl[Id - 16] = pG->Em_ov_mtbl[n][Id - 16];
      return;
    }
  }
  if (!pG->Em_bin_info[1].Use) {
    n = 1;
  } else if (!pG->Em_bin_info[0].Use) {
    n = 0;
  }
  pG->Em_bin_info[n].Use = 1;
  pG->Em_bin_info[n].Id = k;
  pG->Em_move_tbl[Id - 16] = pG->Em_ov_mtbl[n][Id - 16];
  Em_bin_name[0xd] = (k >> 4) + '0';
  if ((k & 0xf) < 10) {
    Hex = (k & 0xf) + '0';
  } else {
    Hex = (k & 0xf) + 'W';
  }
  Em_bin_name[0xe] = Hex;
  Em_bin_name[0x10] = n + '0';
}
