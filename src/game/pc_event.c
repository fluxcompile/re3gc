#include "types.h"
#include "main_work.h"
#include "byteorder.h"
#include "pc.h"
#include "game_work.h"
#include "pad_key.h"
#include "moji_sub.h"
#include "monitor.h"
#include "sub.h"
#include "esp.h"
#include "libgte.h"
#include "sound.h"
#include "joint.h"
#include "misc_bgm.h"
#include "msl_func.h"
#include "tmd.h"
#include "om.h"
#include "light.h"

/* The computer screens: the password terminals and their messages. */

void Computer00(void);
void Computer01(void);
void Computer_init(ulong Cut_no, ulong Open_flg);
void Computer_exit(ulong Close_flg);
void Computer_main(void);

typedef struct PC_DATA {
  ushort pad0;
  ushort Type;                    /* 0x2 */
  ushort Cut_no;                  /* 0x4 */
} PC_DATA;

ulong Pc00_pass_no;
ulong Pc00_pM1;
ulong Pc00_pM2;
ulong lbl_805D93CC;
ulong lbl_805D93C8;
ulong Pc01_pass_no;
ulong Pc01_pM1;
ulong Pc01_pM2;
ulong lbl_805D93B8;
uchar Pc01_Key_type;
ulong Pc01_Mend;
ulong Pc01_Kend;
uchar Pc00_Key_type;
ulong Pc00_Mend;
ulong Pc00_Kend;

/* The message text, and the offset of each message in it. */
static uchar Pc_mes_data[0x1D2] = {
  0x09, 0xED, 0x35, 0xED, 0x36, 0xED, 0x37, 0xED, 0x38, 0xED, 0x35, 0xC8,
  0xD4, 0xE4, 0x3B, 0x73, 0x6F, 0xED, 0xD2, 0xEB, 0x8A, 0xED, 0x9C, 0xEB,
  0xA2, 0x0A, 0x00, 0xFE, 0x00, 0x09, 0xEB, 0xA3, 0xEA, 0x2E, 0xED, 0x9C,
  0xEB, 0xA4, 0x6C, 0x68, 0x5D, 0xED, 0x35, 0xED, 0x36, 0xED, 0x37, 0xED,
  0x38, 0xED, 0x35, 0xAB, 0xC2, 0xEA, 0x05, 0xB3, 0x00, 0xFE, 0x00, 0x00,
  0x6F, 0xAC, 0xD6, 0x70, 0xED, 0xB9, 0xEB, 0xA5, 0xED, 0xED, 0xED, 0xA5,
  0xEE, 0x1D, 0x6C, 0xEE, 0x1C, 0xED, 0x85, 0x62, 0x75, 0x62, 0x66, 0x0A,
  0xFE, 0x00, 0x09, 0xEE, 0x1C, 0xED, 0x85, 0xEE, 0x1D, 0x6F, 0xED, 0x4F,
  0xED, 0x68, 0x6F, 0xEB, 0x7E, 0xEB, 0xA6, 0xEB, 0xA7, 0xEB, 0xA8, 0x70,
  0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x11, 0x0D, 0x0F, 0x92, 0x63,
  0x0A, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x0C, 0x0D, 0x0F, 0x0D, 0x92, 0x63, 0x0A, 0xFE, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0C,
  0x0D, 0x0D, 0x92, 0x63, 0x0A, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0F, 0x0D, 0x0E, 0x92, 0x63,
  0x0A, 0xFE, 0x00, 0x09, 0xA7, 0xD4, 0xE6, 0xD0, 0xCD, 0xB4, 0xAD, 0xEA,
  0x0A, 0xCE, 0xB9, 0xEA, 0x05, 0x3B, 0xB2, 0xB3, 0xB9, 0xC7, 0x0A, 0xFE,
  0x00, 0x09, 0xED, 0x94, 0xEB, 0xB8, 0xEB, 0x6F, 0xEB, 0x70, 0xED, 0xED,
  0xED, 0xF6, 0xED, 0x7B, 0xEE, 0x1C, 0xED, 0x85, 0xEB, 0x73, 0x16, 0xED,
  0x5B, 0xEB, 0x73, 0xED, 0x85, 0xED, 0x57, 0xED, 0xE4, 0x0A, 0xFE, 0x00,
  0x00, 0x00, 0x00, 0x09, 0xEB, 0x82, 0xF0, 0x18, 0x6F, 0xEA, 0x31, 0xEA,
  0x32, 0x16, 0xD1, 0xEA, 0x0C, 0xAE, 0xED, 0xE4, 0x0A, 0x00, 0x00, 0x00,
  0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0xE9, 0xB3, 0xD2, 0x3B, 0xE3,
  0x16, 0xEB, 0xB9, 0xEB, 0xBA, 0x0A, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x09, 0xED, 0x5B, 0xEB, 0x73, 0xF0, 0x13, 0xEB,
  0x86, 0x16, 0xEB, 0xB9, 0xEB, 0xBA, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09, 0xD1, 0xEA, 0x0C, 0xAE, 0xEE,
  0x15, 0xEB, 0xBB, 0x62, 0x75, 0x63, 0x0A, 0x00, 0x00, 0x00, 0x00, 0xFE,
  0x00, 0x00, 0x00, 0x00, 0x09, 0xEB, 0x82, 0xF0, 0x18, 0x6F, 0xEA, 0x31,
  0xEA, 0x32, 0x16, 0xED, 0xBA, 0xEB, 0x7F, 0xED, 0xE4, 0x0A, 0x00, 0x00,
  0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x09, 0xE9, 0xB3, 0xD2, 0x3B,
  0xE3, 0x85, 0xED, 0xA0, 0x58, 0x75, 0x63, 0x0A, 0x00, 0x00, 0x00, 0xFE,
  0x00, 0x09, 0x79, 0x59, 0xED, 0x94, 0xED, 0xCC, 0xE9, 0xB3, 0xD2, 0x3B,
  0xE3, 0x83, 0xED, 0x5B, 0xED, 0xC0, 0x62, 0x66, 0xEB, 0x3B, 0x00, 0x00,
  0xFE, 0x00, 0x00, 0xCE, 0xB6, 0x3B, 0xD4, 0xAD, 0x3B, 0x83, 0xED, 0xB9,
  0x62, 0x69, 0x5E, 0x8F, 0x61, 0x58, 0x00, 0x0A, 0x00, 0xFE, 0x00, 0x00,
  0x09, 0xB2, 0xB3, 0xB9, 0xC7, 0xB3, 0xB9, 0x3B, 0xB6, 0xB3, 0x16, 0xEB,
  0xBC, 0xEA, 0x25, 0x6B, 0x62, 0x0A, 0x00, 0xFE, 0x00, 0x00,
};
static ushort Pc_mes_ofs[19] = {0x0, 0x1D, 0x3B, 0x56, 0x73, 0x87, 0x9B, 0xAF, 0xC3, 0xD9, 0xFC, 0x116, 0x12C, 0x146, 0x15D, 0x178, 0x18D, 0x1A6, 0x1BB};

void Computer00(void) {
  COM_WORK *pCom;
  long Rtn;

  pCom = pCom_work;
  if (Wframe_in_out() == 0) {
    switch (Pc00_Key_type) {
    case 0:
      if (Pc00_Mend && (G.Key & KEY_CONFIRM)) {
        Pc00_Kend = 1;
      }
      break;
    case 1:
      if (Pc00_Mend && (G.Padd_trg & (PADD_Z | PADD_A | PADD_B | PADD_X))) {
        Pc00_Kend = 1;
      }
      if (Pc00_Mend && (G.Padd_trg & (PADD_AIM_BOTH | PADD_R_FULL | PADD_L | PADD_R))) {
        Pc00_Kend = 1;
      }
      break;
    }
    if (Pc00_Kend) {
      Pc00_pM1 = Pc00_pM2 = lbl_805D93CC = lbl_805D93C8 = 0;
    }
    Rtn = G.Up_eve_rtn;
    switch (G.Up_eve_rtn) {
    case 0:
      pCom = pCom_work = (COM_WORK *)G.pFree_work;
      G.pFree_work += sizeof(COM_WORK);
      Computer_init(Swap16(((PC_DATA *)G.pAot_dat2)->Cut_no), 1);
      Pc00_pass_no = 0;
      if (Flg_ck(G.Scenario_flg, 8)) {
        if (Flg_ck(G.Scenario_flg, 0x3B)) {
          if (Flg_ck(G.Scenario_flg, 0x3C)) {
            Pc00_pass_no = 3;
          } else {
            Pc00_pass_no = 2;
          }
        } else if (Flg_ck(G.Scenario_flg, 0x3C)) {
          Pc00_pass_no = 1;
        } else {
          Pc00_pass_no = 0;
        }
      } else {
        if (G.Sce_random & 0x200) {
          Flg_on(G.Scenario_flg, 0x3B);
          if (G.Sce_random & 0x40) {
            Pc00_pass_no = 3;
            Flg_on(G.Scenario_flg, 0x3C);
          } else {
            Pc00_pass_no = 2;
          }
        } else if (G.Sce_random & 0x40) {
          Pc00_pass_no = 1;
          Flg_on(G.Scenario_flg, 0x3C);
        } else {
          Pc00_pass_no = 0;
        }
        Flg_on(G.Scenario_flg, 8);
      }
      Pc00_Kend = Pc00_Mend = 0;
      G.Up_eve_rtn = 1;
      break;
    case 1:
      Pc00_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[0]);
      Cprint(1, (uchar *)"NOTICE TO STARS PERSONNEL]", &Pc00_Mend);
      if (Pc00_Mend & Pc00_Kend) {
        G.Up_eve_rtn = 2;
      }
      break;
    case 2:
      Cprint(1, (uchar *)".[025.[025.]", &Pc00_Mend);
      if (Pc00_Mend) {
        G.Up_eve_rtn = 3;
      }
      break;
    case 3:
      Pc00_pM1 = (ulong)(Pc_mes_data + Pc_mes_ofs[1]);
      Pc00_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[2]);
      Cprint(1, (uchar *)"Due to the emergency, the]", &Pc00_Mend);
      if (Pc00_Mend) {
        G.Up_eve_rtn = 4;
      }
      break;
    case 4:
      Pc00_pM1 = (ulong)(Pc_mes_data + Pc_mes_ofs[1]);
      Pc00_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[2]);
      Cprint(1, (uchar *)"key to the STARS Office has]been moved to the evidence]room.]]", &Pc00_Mend);
      if (Pc00_Mend & Pc00_Kend) {
        G.Up_eve_rtn = 5;
      }
      break;
    case 5:
      Pc00_pM1 = (ulong)(Pc_mes_data + Pc_mes_ofs[3]);
      Pc00_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[Pc00_pass_no + 4]);
      Cprint(1, (uchar *)"Today's password for the]safe is ", &Pc00_Mend);
      if (Pc00_Mend) {
        G.Up_eve_rtn = 6;
      }
      break;
    case 6:
      Pc00_pM1 = (ulong)(Pc_mes_data + Pc_mes_ofs[3]);
      Pc00_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[Pc00_pass_no + 4]);
      switch (Pc00_pass_no) {
      case 0:
        Cprint(1, (uchar *)"|20513|0.]", &Pc00_Mend);
        break;
      case 1:
        Cprint(1, (uchar *)"|20131|0.]", &Pc00_Mend);
        break;
      case 2:
        Cprint(1, (uchar *)"|24011|0.]", &Pc00_Mend);
        break;
      case 3:
        Cprint(1, (uchar *)"|24312|0.]", &Pc00_Mend);
        break;
      default:
        Cprint(1, (uchar *)"****.]", &Pc00_Mend);
        break;
      }
      if (Pc00_Mend & Pc00_Kend) {
        Computer_exit(1);
      }
    case 7:
      if (G.Padd_trg & PADD_A) {
        Computer_exit(1);
      }
      break;
    }
  }
  if ((Pc00_Kend & Pc00_Mend) || Rtn != G.Up_eve_rtn) {
    Pc00_Kend = Pc00_Mend = 0;
    Pc00_pM1 = Pc00_pM2 = lbl_805D93CC = lbl_805D93C8 = 0;
  }
  Console_trans(1);
  Sprite_Trans(364);
}

char Pc01_password[] = "ADRAVIL";

void Computer01(void) {
  COM_WORK *pCom = pCom_work;
  SVECTOR Pos = {-19780, -2466, -13500, 0};
  SVECTOR Rot = {0, -640, 0, 0};
  long Rtn;
  long i;

  if (Wframe_in_out() == 0) {
    switch (Pc01_Key_type) {
    case 0:
      if (Pc01_Mend && (G.Key & KEY_CONFIRM)) {
        Pc01_Kend = 1;
      }
      break;
    case 1:
      if (Pc01_Mend && (G.Padd_trg & (PADD_Z | PADD_A | PADD_B | PADD_X))) {
        Pc01_Kend = 1;
      }
      if (Pc01_Mend && (G.Padd_trg & (PADD_AIM_BOTH | PADD_R_FULL | PADD_L | PADD_R))) {
        Pc01_Kend = 1;
      }
      break;
    }
    if (Pc01_Kend) {
      Pc01_pM1 = Pc01_pM2 = lbl_805D93B8 = 0;
    }
    Rtn = G.Up_eve_rtn;
    switch (G.Up_eve_rtn) {
    case 0:
      pCom = pCom_work = (COM_WORK *)G.pFree_work;
      G.pFree_work += sizeof(COM_WORK);
      Memclr(pCom, sizeof(COM_WORK));
      Computer_init(Swap16(((PC_DATA *)G.pAot_dat2)->Cut_no), 1);
      Pc01_Kend = Pc01_Mend = 0;
      G.Up_eve_rtn = 1;
      if (Flg_ck(G.Scenario_flg, 0xA3)) {
        Pc01_pass_no = 0;
        if (Flg_ck(G.Scenario_flg, 0xA8)) {
          Pc01_pass_no = 1;
        }
        if (Flg_ck(G.Scenario_flg, 0xA9)) {
          Pc01_pass_no = 2;
        }
        Flg_on(G.Scenario_flg, 0xAA);
      } else {
        Pc01_pass_no = G.Sce_random % 3;
        switch (Pc01_pass_no) {
        case 0:
          Flg_off(G.Scenario_flg, 0xA8);
          Flg_off(G.Scenario_flg, 0xA9);
          break;
        case 1:
          Flg_on(G.Scenario_flg, 0xA8);
          Flg_off(G.Scenario_flg, 0xA9);
          break;
        case 2:
          Flg_off(G.Scenario_flg, 0xA8);
          Flg_on(G.Scenario_flg, 0xA9);
          break;
        default:
          Flg_on(G.Scenario_flg, 0xA8);
          Flg_off(G.Scenario_flg, 0xA9);
          Pc01_pass_no = 1;
          break;
        }
        Flg_on(G.Scenario_flg, 0xA3);
      }
      break;
    case 1:
      G.Up_eve_rtn = 2;
      break;
    case 2:
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[8]);
      Cprint(1, (uchar *)"Umbrella Security System]", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 3;
      }
      break;
    case 3:
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[9]);
      Cprint(1, (uchar *)"First Class ]Medical Storage Room:] Security Authorization]", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        if (Flg_ck(G.Key_flg, 0x1B)) {
          G.Up_eve_rtn = 15;
        } else {
          G.Up_eve_rtn = 4;
        }
      }
      break;
    case 4:
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[10]);
      Cprint(1, (uchar *)"Current Status: |1Locked|0]", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 5;
      }
      break;
    case 5:
      Cprint(1, (uchar *)"Please enter password and ]then press the RETURN key.]", &Pc01_Mend);
      if (Pc01_Mend) {
        G.Up_eve_rtn = 6;
      }
      break;
    case 6:
      Cprint(1, (uchar *)"Enter Password:", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 7;
        G.Up_key_rtn = 1;
      }
      break;
    case 7:
      if (Keyboard_Input(8, 0)) {
        G.Up_key_rtn = 3;
        switch (Pc01_pass_no) {
        case 0:
          if (strcmp((const char *)pCom->In_buf, Pc01_password) == 0) {
            G.Up_eve_rtn = 10;
            Console_clr();
          } else {
            G.Up_eve_rtn = 8;
          }
          break;
        case 1:
          if (strcmp((const char *)pCom->In_buf, "SAFSPRIN") == 0) {
            G.Up_eve_rtn = 10;
            Console_clr();
          } else {
            G.Up_eve_rtn = 8;
          }
          break;
        case 2:
          if (strcmp((const char *)pCom->In_buf, "AQUACURE") == 0) {
            G.Up_eve_rtn = 10;
            Console_clr();
          } else {
            G.Up_eve_rtn = 8;
          }
          break;
        }
      }
      break;
    case 8:
      Cprint(1, (uchar *)"|1ERROR...[020]ERROR...[020]", &Pc01_Mend);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[15]);
      if (Pc01_Mend) {
        G.Up_eve_rtn = 9;
      }
      break;
    case 9:
      Cprint(1, (uchar *)"|1Invalid password.]Please re-enter password and ]then press the RETURN key.|0]", &Pc01_Mend);
      Pc01_pM1 = (ulong)(Pc_mes_data + Pc_mes_ofs[16]);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[17]);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 6;
      }
      break;
    case 10:
      Cprint(1, (uchar *)"Password: Confirmed]", &Pc01_Mend);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[11]);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 11;
      }
      break;
    case 11:
      Cprint(1, (uchar *)"Room Access: Confirmed]", &Pc01_Mend);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[12]);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 12;
      }
      break;
    case 12:
      Cprint(1, (uchar *)"Deactivating lock. ]Please wait[010.[010.[010.]", &Pc01_Mend);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[13]);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 13;
      }
      break;
    case 13:
      Cprint(1, (uchar *)"Current Status: Unlocked]", &Pc01_Mend);
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[14]);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 14;
      }
      break;
    case 14:
      Main.Vloop = 2;
      Flg_on(G.Key_flg, 0x1B);
      G.Next_cut_no = 4;
      Main.Bg_chg_flg = 1;
      for (i = 0; i < 30; i++) {
        G.pLz = &((LZ_BLOCK *)G.pFree_work)[G.Cbuf_id];
        Light_zone_set();
        Om_move();
        Esp_move();
        Om_trans();
        Eff_sprt_trans();
        Task_sleep(1);
      }
      Esp_kill(0x1010000, 0);
      Esp_call(ESP_BIT(1, 1, 0, 0x15), ESP_MAG_DIR(0x500, 0), &IDMATRIX, &Pos, &Rot);
      Snd_se_stad(0x204, 0, 0, 0);
      for (i = 0; i < 40; i++) {
        G.pLz = &((LZ_BLOCK *)G.pFree_work)[G.Cbuf_id];
        Light_zone_set();
        Om_move();
        Esp_move();
        Om_trans();
        Eff_sprt_trans();
        Task_sleep(1);
      }
      Esp_kill(0x1010000, 0);
      Esp_call(ESP_BIT(2, 1, 0, 0x15), ESP_MAG_DIR(0x500, 0), &IDMATRIX, &Pos, &Rot);
      Snd_se_stad(0x225, 0, 0, 0);
      for (i = 0; i < 60; i++) {
        G.pLz = &((LZ_BLOCK *)G.pFree_work)[G.Cbuf_id];
        Light_zone_set();
        Om_move();
        Esp_move();
        Om_trans();
        Eff_sprt_trans();
        Task_sleep(1);
      }
      G.Next_cut_no = 9;
      Main.Bg_chg_flg = 1;
      G.Up_eve_rtn = 17;
      Main.Vloop = 1;
      break;
    case 15:
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[14]);
      Cprint(1, (uchar *)"Current Status: Unlocked]", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 16;
      }
      break;
    case 16:
      Pc01_pM2 = (ulong)(Pc_mes_data + Pc_mes_ofs[18]);
      Cprint(1, (uchar *)"System Status: Normal]", &Pc01_Mend);
      if (Pc01_Mend & Pc01_Kend) {
        G.Up_eve_rtn = 17;
      }
      break;
    case 17:
      Computer_exit(0);
      return;
    }
    if (pCom->Moji_code == 1) {
      pCom->Moji_code = 0;
      G.Up_eve_rtn = 17;
    }
  }
  if ((Pc01_Kend & Pc01_Mend) || Rtn != G.Up_eve_rtn) {
    Pc01_Kend = Pc01_Mend = 0;
    Pc01_pM1 = Pc01_pM2 = lbl_805D93B8 = 0;
  }
  Console_trans(1);
  Sprite_Trans(364);
}

void Computer_init(ulong Cut_no, ulong Open_flg) {
  COM_WORK *pCom;
  ulong i;

  pCom = pCom_work;
  Main.Vloop = 1;
  Console_clr();
  for (i = 0; i < 364; i++) {
    Set_sp_work(&pCom->Sp_work[i], &Init_work_tbl[i]);
  }
  pCom->Kx = pCom->Ky = 0;
  pCom->Cursor_disp = 0;
  pCom->nMoji = 0;
  pCom->Kcursor_disp = 0x40;
  pCom->Kcursor_add = 4;
  pCom->Key_timer = 0;
  pCom->Cut_no_old = G.Next_cut_no;
  G.Next_cut_no = Cut_no;
  Main.Bg_chg_flg = 1;
  Task_sleep(1);
  if (Open_flg) {
    Snd_se_stad(0x206, 0, 0, 0);
    G.Up_wnd_rtn = 0;
    while (Wframe_move(12, 10, 252, 139)) {
      Sprite_Trans(364);
      Task_sleep(1);
    }
  }
}

void Computer_exit(ulong Close_flg) {
  COM_WORK *pCom;

  pCom = pCom_work;
  if (Close_flg) {
    Snd_se_stad(0x207, 0, 0, 0);
    G.Up_wnd_rtn = 1;
    while (Wframe_move(12, 10, 252, 139)) {
      Task_sleep(1);
    }
  }
  G.Up_event_no = 0;
  G.Up_eve_rtn = 0;
  G.pFree_work -= sizeof(COM_WORK);
  G.Next_cut_no = pCom->Cut_no_old;
  Main.Bg_chg_flg = 1;
  Main.Vloop = 2;
  Task_signal(0);
  Task_exit();
}

void Computer_main(void) {
  Task_suspend(0);
  DrawSync(0);
  Gxt_tlut_col_set(0, 0x1ed, 0xc0, 0x222);
  Gxt_tlut_col_set(0, 0x1ed, 0xd0, 0x222);
  Gxt_tlut_col_set(0, 0x1ed, 0xe0, 0x222);
  while (1) {
    switch (Swap16(((PC_DATA *)G.pAot_dat2)->Type)) {
      case 0:
        Computer00();
        break;
      case 1:
        Computer01();
        break;
    }
    Task_sleep(1);
  }
}
