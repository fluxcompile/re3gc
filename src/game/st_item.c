#include "types.h"
#include "debug_print.h"
#include "em_work.h"
#include "st_work.h"
#include "byteorder.h"
#include "gxt.h"
#include "tera.h"
#include "prim.h"
#include "game_data.h"
#include "moji_work.h"
#include "sys_flg.h"
#include "libgte.h"
#include "pl_wep.h"
#include "sound.h"
#include "misc_bgm.h"
#include "esp.h"
#include "pl_mv05.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "status.h"
#include "moji.h"
#include "st_map.h"
#include "st_box.h"
#include "sub.h"
#include "pad_key.h"
#include "item_id.h"

/* Status screen modes 1-3: the items. */

/* One entry of the combine table. */
typedef struct ST_MIX_TBL {
  uchar Type;               /* 0x0: MIX_* */
  uchar Id0;                /* 0x1: 0xFF ends the table */
  uchar Id1;                /* 0x2 */
  uchar Result_item;        /* 0x3 */
  uchar Num;                /* 0x4: how many are made; MIX_LAUNCHER: the rounds given back */
  uchar pad5[3];
} ST_MIX_TBL;

/* One entry of the table at St_inspect_tbl. */
typedef struct ST_ITEM_TBL {
  uchar Type;               /* 0x0: 0 CHECK turns the item into Chg_id, 1 CHECK opens a file */
  uchar Id;                 /* 0x1: 0xFF ends the table */
  uchar Chg_id;             /* 0x2 */
  uchar File_no;            /* 0x3: index into St_file_id_tbl */
} ST_ITEM_TBL;

/* Source position and size of each item tim (St_item_pic_pos_tbl). */
extern ushort St_item_pic_pos_tbl[13][2];
extern void (*St_item_func[14])(ST_WORK *pSt);
extern void (*St_mix_func[6])(ST_WORK *pSt);

uchar St_com_slide(ST_WORK *pSt, ulong Type);
void St_mix_set(ST_WORK *pSt);
ST_MIX_TBL *St_mix_search(ST_WORK *pSt, uchar Id0, uchar Id1);
ST_ITEM_TBL *St_inspect_search(ST_WORK *pSt, uchar Id);

void St_item_tim_copy(uchar No, uchar Id);
void St_item_pix_load(uchar No);
void St_item_pix_set(uchar No);
void St_icon_load(uchar No);
void St_item_chng(uchar No, uchar Id);
void St_item_tim_load(long a, uchar No);
void St_disp_file_icon(ST_WORK *pSt);
long St_disp_itp(ST_WORK *pSt);
SPRT *St_num_set(SPRT *pPrim, short Num, ulong Pos, ulong Attr);
void St_disp_ECG(ST_WORK *pSt);
void St_item_select(ST_WORK *pSt);
void St_com_open(ST_WORK *);
void St_com_select(ST_WORK *pSt);
void St_com_close(ST_WORK *);
void St_item_to_map(ST_WORK *pSt);
void St_file_select(ST_WORK *pSt);
void St_com_use_equip(ST_WORK *);
void St_com_mix(ST_WORK *);
void St_com_inspect(ST_WORK *pSt);
void St_com_fire_mode(ST_WORK *pSt);
void St_item_pack(ST_WORK *pSt);
void St_get_item(ST_WORK *);
void St_inspect_chg(ST_WORK *pSt);
void St_inspect_file(ST_WORK *pSt);
void St_mix_init(ST_WORK *);
void St_mix_select(ST_WORK *pSt);
void St_mix_mess_wait(ST_WORK *);
void St_mix_exec(ST_WORK *pSt);
void St_mix_bow_ask(ST_WORK *);
void St_mix_enh_ask(ST_WORK *);
void St_init_item(ST_WORK *);
void St_main_item(ST_WORK *);
void St_item_exit(ST_WORK *);
void St_item_sld_set(uchar No, uchar Page, long Base, uchar *pBuf);
void St_box_sld_set(uchar No, uchar Page, long Base, uchar *pBuf);
void St_item_spr_init(ST_WORK *pSt);

uchar lbl_80217E10[0x10C] = {0xE3, 0x14, 0x14, 0x16, 0x72, 0x15, 0x17, 0x17, 0x17, 0x17, 0xE3, 0x15, 0x14, 0x70, 0xFC, 0xFC, 0x67, 0x14, 0x16, 0x72, 0x14, 0xB7, 0x88, 0xE3, 0xE3, 0xE3, 0xE3, 0xE3, 0x70, 0xE3, 0x52, 0xE3, 0x88, 0xE3, 0xE3, 0xEF, 0x51, 0x51, 0x51, 0x51, 0x51, 0x51, 0xFF, 0xE3, 0xD9, 0x79, 0xFE, 0x69, 0x0C, 0x7F, 0xE3, 0xE3, 0x31, 0x72, 0x4F, 0xEE, 0x69, 0xDD, 0xFF, 0x1B, 0xE3, 0xE3, 0x0C, 0x72, 0x16, 0xE3, 0x6C, 0x59, 0xE3, 0xE3, 0xE3, 0xE3, 0xE3, 0x8A, 0x94, 0x94, 0xEF, 0x00, 0x8A, 0x2A, 0xC9, 0xE3, 0xE3, 0x14, 0x14, 0xE3, 0x14, 0x14, 0x8A, 0x16, 0x15, 0x31, 0x16, 0x14, 0x8A, 0x54, 0x2B, 0x16, 0x16, 0x08, 0x16, 0x16, 0x16, 0x16, 0x16, 0xCA, 0xCA, 0xCA, 0xCA, 0xCA, 0xE0, 0xE3, 0xE3, 0x14, 0xE3, 0xE3, 0x6C, 0x00, 0xE3, 0xE3, 0xE3, 0x15, 0x14, 0x34, 0x57, 0xD2, 0x08, 0x08, 0xC9, 0xE2, 0x61, 0xEE, 0xE4, 0xE3, 0xC8, 0x16, 0x3A, 0x03, 0x18, 0x78, 0xD3, 0xD3, 0xD3, 0xD3, 0xCD, 0xD8, 0xA0, 0xA4, 0x8A, 0x8A, 0x68, 0x3A, 0x03, 0x18, 0xA0, 0x5D, 0x7A, 0x7E, 0x60, 0x0E, 0xC0, 0x35, 0x3E, 0x7E, 0xDC, 0xA6, 0x81, 0x9B, 0x78, 0x54, 0x9D, 0xE2, 0xF6, 0x52, 0xA4, 0x48, 0x0E, 0x5C, 0x83, 0xF5, 0xCE, 0x9E, 0x0C, 0xB5, 0x2D, 0xFF, 0x31, 0x34, 0xE5, 0x34, 0x8A, 0x73, 0xA7, 0x8C, 0xD2, 0xB5, 0x12, 0xF5, 0x82, 0xAC, 0xFE, 0x7B, 0xE0, 0x3C, 0x01, 0x87, 0x72, 0x66, 0x4C, 0xDB, 0xA8, 0x19, 0x01, 0xAB, 0xBE, 0x0F, 0xF4, 0x3A, 0x3A, 0x22, 0x3A, 0x3A, 0x82, 0x2A, 0x5E, 0x4D, 0x8C, 0x3A, 0x1B, 0x8D, 0x62, 0xE3, 0x66, 0xE3, 0x83, 0x54, 0x4C, 0x1A, 0xAF, 0x4D, 0x88, 0x72, 0x60, 0x27, 0x55, 0xBC, 0x7B, 0xD8, 0xBB, 0xCD, 0x33, 0x7E, 0x18, 0xAC, 0x20, 0x96, 0x3A, 0xEA, 0xCD, 0x2A, 0x34, 0x39, 0xCB, 0xAE, 0xB8, 0xDA, 0xE4, 0xCB};
long St_sld_ofs_tbl[134] = {0x0, 0xC8, 0x25C, 0x47C, 0x6B4, 0x898, 0xAB4, 0xD00, 0xF4C, 0x1198, 0x13E4, 0x15FC, 0x1868, 0x1AF8, 0x1DC8, 0x1FD0, 0x21D8, 0x23E4, 0x2604, 0x283C, 0x2A20, 0x2CB0, 0x2F10, 0x3160, 0x33E0, 0x3640, 0x3898, 0x3B00, 0x3D38, 0x3F3C, 0x41CC, 0x441C, 0x46A8, 0x481C, 0x4A80, 0x4CD0, 0x4F44, 0x5150, 0x536C, 0x5588, 0x57A4, 0x59D8, 0x5C04, 0x5F04, 0x6064, 0x62E4, 0x6568, 0x67C0, 0x6A34, 0x6C14, 0x6E94, 0x6F8C, 0x71A0, 0x7408, 0x7644, 0x77F8, 0x7A08, 0x7C7C, 0x7F5C, 0x81D0, 0x83F0, 0x85B8, 0x8740, 0x89B8, 0x8C34, 0x8E3C, 0x90B0, 0x92A0, 0x9524, 0x9764, 0x9970, 0x9AE8, 0x9C50, 0x9DF8, 0xA070, 0xA298, 0xA504, 0xA7A4, 0xAA58, 0xAD60, 0xB014, 0xB320, 0xB530, 0xB6DC, 0xB8FC, 0xBB1C, 0xBD20, 0xBF40, 0xC160, 0xC3E4, 0xC698, 0xC904, 0xCAE0, 0xCD14, 0xCF34, 0xD1D0, 0xD37C, 0xD5C8, 0xD7A0, 0xD994, 0xDB7C, 0xDD5C, 0xDF64, 0xE164, 0xE36C, 0xE554, 0xE790, 0xE9E8, 0xEC50, 0xEEAC, 0xF0E0, 0xF400, 0xF5B0, 0xF7E8, 0xF97C, 0xFB70, 0xFDE8, 0x10008, 0x101F8, 0x10424, 0x105C8, 0x10778, 0x10A44, 0x10C64, 0x10DF8, 0x10FE8, 0x111A8, 0x11394, 0x11580, 0x116F8, 0x11968, 0x11C18, 0x11E74, 0x120B4};
ST_SPRT_POS2 St_face_cond_tbl[2] = {{0, 0, 64, 64, 8, 16}, {0, 64, 96, 56, 72, 20}};
ST_SPRT_POS2 St_face_pl_tbl[1] = {{0, 192, 40, 56, 18, 22}};
ST_SPRT_POS2 St_face_carlos_tbl[1] = {{40, 192, 40, 56, 18, 22}};
ST_SPRT_POS2 lbl_80218164[1] = {{80, 192, 40, 56, 18, 22}};
ST_SPRT_POS2 St_item_frame_tbl[5] = {{64, 0, 64, 64, 160, 16}, {0, 120, 88, 56, 224, 16}, {96, 72, 8, 136, 216, 80}, {104, 64, 8, 144, 304, 72}, {0, 176, 96, 8, 216, 216}};
ST_SPRT_POS2 St_item_plate_rpd_tbl[7] = {{112, 64, 16, 16, 216, 184}, {112, 160, 16, 16, 232, 184}, {112, 160, 16, 16, 280, 184}, {112, 80, 16, 16, 296, 184}, {112, 96, 16, 16, 248, 184}, {112, 112, 16, 16, 264, 184}, {0, 176, 96, 8, 216, 200}};
ST_SPRT_POS2 St_item_plate_ubcs_tbl[7] = {{112, 64, 16, 16, 216, 184}, {112, 160, 16, 16, 232, 184}, {112, 160, 16, 16, 280, 184}, {112, 80, 16, 16, 296, 184}, {112, 128, 16, 16, 248, 184}, {112, 144, 16, 16, 264, 184}, {0, 176, 96, 8, 216, 200}};
ST_SPRT_POS2 St_item_bar_tbl[3] = {{92, 120, 4, 4, 216, 80}, {92, 124, 4, 76, 216, 84}, {92, 128, 4, 4, 216, 160}};
ST_SPRT_POS2 St_item_list_tbl[3] = {{0, 72, 80, 120, 224, 66}, {80, 72, 40, 30, 224, 186}, {80, 102, 40, 30, 264, 186}};
ST_SPRT_POS2 St_file_icon_tbl[32] = {{0, 0, 32, 32, 16, 88}, {32, 0, 32, 32, 48, 88}, {64, 0, 32, 32, 80, 88}, {96, 0, 32, 32, 112, 88}, {0, 32, 32, 32, 144, 88}, {32, 32, 32, 32, 16, 120}, {64, 32, 32, 32, 48, 120}, {96, 32, 32, 32, 80, 120}, {0, 64, 32, 32, 112, 120}, {32, 64, 32, 32, 144, 120}, {64, 64, 32, 32, 16, 152}, {96, 64, 32, 32, 48, 152}, {0, 96, 32, 32, 80, 152}, {32, 96, 32, 32, 112, 152}, {64, 96, 32, 32, 144, 152}, {96, 96, 32, 32, 224, 88}, {0, 128, 32, 32, 256, 88}, {32, 128, 32, 32, 288, 88}, {64, 128, 32, 32, 320, 88}, {96, 128, 32, 32, 352, 88}, {0, 160, 32, 32, 224, 120}, {32, 160, 32, 32, 256, 120}, {64, 160, 32, 32, 288, 120}, {96, 160, 32, 32, 320, 120}, {0, 192, 32, 32, 352, 120}, {32, 192, 32, 32, 224, 152}, {64, 192, 32, 32, 256, 152}, {96, 192, 32, 32, 288, 152}, {0, 224, 32, 32, 320, 152}, {32, 224, 32, 32, 352, 152}, {64, 224, 32, 32, 0, 0}, {96, 224, 32, 32, 16, 88}};
ST_SPRT_POS2 St_file_arrow_l_tbl[1] = {{28, 0, 12, 12, 26, 130}};
ST_SPRT_POS2 St_file_arrow_r_tbl[1] = {{42, 0, 12, 12, 186, 130}};
ST_SPRT_POS2 St_file_mask_tbl[2] = {{0, 0, 8, 96, 0, 88}, {0, 0, 200, 96, 216, 88}};
ST_SPRT_POS2 St_check_pic_tbl[2] = {{0, 0, 112, 72, 56, 88}, {0, 0, 0, 0, 0, 0}};
ST_SPRT_POS2 St_equip_frame_tbl[1] = {{80, 132, 40, 30, 172, 37}};
ST_SPRT_POS2 St_com_wep_tbl[4] = {{0, 208, 72, 48, 148, 80}, {72, 220, 56, 36, 148, 128}, {112, 176, 16, 16, 204, 128}, {112, 192, 16, 22, 204, 145}};
ST_SPRT_POS2 St_com_tbl[4] = {{0, 208, 72, 48, 148, 80}, {72, 220, 56, 36, 148, 108}, {112, 176, 16, 16, 204, 108}, {112, 192, 16, 22, 204, 125}};
ST_SPRT_POS2 St_com_btn0_tbl[1] = {{24, 184, 64, 24, 155, 80}};
ST_SPRT_POS2 St_com_btn1_tbl[1] = {{24, 184, 64, 24, 155, 100}};
ST_SPRT_POS2 St_com_btn2_tbl[1] = {{24, 184, 64, 24, 155, 120}};
ST_SPRT_POS2 St_com_btn3_tbl[1] = {{24, 184, 64, 24, 155, 140}};
ST_SPRT_POS2 St_check_frame_tbl[8] = {{0, 184, 8, 8, 8, 80}, {16, 184, 8, 8, 208, 80}, {0, 200, 8, 8, 8, 160}, {16, 200, 8, 8, 208, 160}, {8, 184, 192, 8, 16, 80}, {0, 192, 8, 72, 8, 88}, {16, 192, 8, 72, 208, 88}, {8, 200, 192, 8, 16, 160}};
ST_SPRT_POS2 St_file_frame_tbl[8] = {{0, 184, 8, 8, 8, 80}, {16, 184, 8, 8, 208, 80}, {0, 200, 8, 8, 8, 184}, {16, 200, 8, 8, 208, 184}, {8, 184, 192, 8, 16, 80}, {0, 192, 8, 96, 8, 88}, {16, 192, 8, 96, 208, 88}, {8, 200, 192, 8, 16, 184}};
ST_SPRT_POS2 St_file_mess_frame_tbl[8] = {{0, 184, 8, 8, 8, 192}, {16, 184, 8, 8, 208, 192}, {0, 200, 8, 8, 8, 216}, {16, 200, 8, 8, 208, 216}, {8, 184, 192, 8, 16, 192}, {0, 192, 8, 16, 8, 200}, {16, 192, 8, 16, 208, 200}, {8, 200, 192, 8, 16, 216}};
ST_SPRT_POS2 St_mess_frame_tbl[8] = {{0, 184, 8, 8, 8, 168}, {16, 184, 8, 8, 208, 168}, {0, 200, 8, 8, 8, 216}, {16, 200, 8, 8, 208, 216}, {8, 184, 192, 8, 16, 168}, {0, 192, 8, 40, 8, 176}, {16, 192, 8, 40, 208, 176}, {8, 200, 192, 8, 16, 216}};
ST_SPRT_POS2 St_file_btn_tbl[4] = {{88, 200, 38, 8, 224, 45}, {88, 208, 38, 9, 224, 53}, {88, 184, 38, 8, 224, 45}, {88, 192, 38, 9, 224, 53}};
ST_SPRT_POS2 St_map_btn_tbl[4] = {{88, 200, 38, 8, 266, 45}, {88, 208, 38, 9, 266, 53}, {88, 184, 38, 8, 266, 45}, {88, 192, 38, 9, 266, 53}};
ST_SPRT_POS2 St_exit_btn_tbl[4] = {{88, 200, 80, 8, 224, 25}, {88, 208, 80, 9, 224, 33}, {88, 184, 80, 8, 224, 25}, {88, 192, 80, 9, 224, 33}};
ST_SPRT_POS2 St_com_sel0_tbl[4] = {{88, 200, 56, 8, 159, 84}, {88, 208, 56, 9, 159, 92}, {88, 184, 56, 8, 159, 84}, {88, 192, 56, 9, 159, 92}};
ST_SPRT_POS2 St_com_sel1_tbl[4] = {{88, 200, 56, 8, 159, 104}, {88, 208, 56, 9, 159, 112}, {88, 184, 56, 8, 159, 104}, {88, 192, 56, 9, 159, 112}};
ST_SPRT_POS2 St_com_sel2_tbl[4] = {{88, 200, 56, 8, 159, 124}, {88, 208, 56, 9, 159, 132}, {88, 184, 56, 8, 159, 124}, {88, 192, 56, 9, 159, 132}};
ST_SPRT_POS2 St_com_sel3_tbl[4] = {{88, 200, 56, 8, 159, 144}, {88, 208, 56, 9, 159, 152}, {88, 184, 56, 8, 159, 144}, {88, 192, 56, 9, 159, 152}};
ST_SPRT_POS2 St_check_fill_tbl[1] = {{8, 192, 200, 80, 12, 84}};
ST_SPRT_POS2 lbl_802187DC[1] = {{8, 192, 200, 136, 12, 84}};
ST_SPRT_POS2 St_file_mess_bg_tbl[1] = {{8, 192, 200, 24, 12, 196}};
ST_SPRT_POS2 St_mess_bg_tbl[1] = {{8, 192, 200, 48, 12, 172}};
ST_SPRT_POS2 St_item_plate_fill_tbl[1] = {{0, 0, 96, 24, 216, 200}};
ST_SPRT_POS2 St_item_cursor_tbl[1] = {{120, 0, 40, 30, 224, 66}};
ST_SPRT_POS2 St_item_cursor2_tbl[1] = {{160, 0, 40, 30, 224, 66}};
ST_SPRT_POS2 St_file_cursor_tbl[1] = {{200, 0, 32, 32, 16, 88}};
ST_SPRT_POS2 St_com_equip_tbl[1] = {{0, 56, 48, 16, 163, 84}};
ST_SPRT_POS2 St_com_use_tbl[1] = {{48, 56, 48, 16, 163, 84}};
ST_SPRT_POS2 St_com_combine_tbl[1] = {{96, 56, 48, 16, 163, 104}};
ST_SPRT_POS2 St_com_pieces_tbl[1] = {{144, 56, 48, 16, 163, 104}};
ST_SPRT_POS2 St_com_check_tbl[1] = {{192, 56, 48, 16, 163, 124}};
ST_SPRT_POS2 St_menu_name_tbl[3] = {{0, 40, 32, 16, 226, 44}, {72, 40, 32, 16, 268, 44}, {32, 40, 40, 16, 247, 24}};
ST_SPRT_POS2 St_com_auto_tbl[1] = {{112, 40, 48, 16, 163, 144}};
ST_SPRT_POS2 St_com_manual_tbl[1] = {{160, 40, 48, 16, 163, 144}};
ST_SPRT_POS2 St_cond_tbl[6] = {{0, 32, 24, 8, 121, 25}, {24, 32, 40, 8, 113, 25}, {64, 32, 40, 8, 113, 25}, {104, 32, 40, 8, 113, 25}, {144, 32, 32, 8, 115, 25}, {184, 32, 32, 8, 120, 25}};
ushort St_item_pic_pos_tbl[13][2] = {{0x280, 0x148}, {0x294, 0x148}, {0x280, 0x166}, {0x294, 0x166}, {0x280, 0x184}, {0x294, 0x184}, {0x280, 0x1A2}, {0x294, 0x1A2}, {0x2A8, 0x148}, {0x2A8, 0x166}, {0x2A8, 0x184}, {0x2A8, 0x1A2}, {0x1C0, 0x148}};
/* Screen position of each item slot (10, then the equipped slot). */
ushort St_item_slot_pos_tbl[12][2] = {{226, 84}, {266, 84}, {226, 114}, {266, 114}, {226, 144}, {266, 144}, {226, 174}, {266, 174}, {226, 204}, {266, 204}, {174, 55}, {0, 0}};
ushort St_file_id_tbl[30] = {0x0, 0x1C, 0x1B, 0x16, 0x4, 0x5, 0x11, 0x2, 0x6, 0x17, 0x18, 0x7, 0x10, 0x12, 0x3, 0x1, 0x8, 0xA, 0x9, 0xD, 0x1A, 0x13, 0x19, 0xC, 0xB, 0x14, 0xE, 0xF, 0x15, 0x1D};
uchar St_mix_kind_tbl[0x14] = {
    ITEM_HANDGUN_BULLETS, 0x00, ITEM_HANDGUN_BULLETS_E, 0x00, ITEM_SHOTGUN_SHELLS, 0x01, ITEM_SHOTGUN_SHELLS_E, 0x01,
    ITEM_MAGNUM_BULLETS, 0x02, ITEM_GRENADE_ROUNDS, 0x03, ITEM_ACID_ROUNDS, 0x03, ITEM_FLAME_ROUNDS, 0x03,
    ITEM_FREEZE_ROUNDS, 0x03, 0xFF, 0xFF
};
void (*St_item_func[14])(ST_WORK *pSt) = {St_item_select, St_com_open, St_com_select, St_com_close, St_item_to_map, St_file_select, St_com_use_equip, St_com_mix, St_com_inspect, St_com_fire_mode, St_item_pack, St_get_item, St_inspect_chg, St_inspect_file};

void St_init_item(ST_WORK *pSt) {
  switch (pSt->St_type) {
  case 1:
    pSt->Mode++;
    pSt->Sub_rtn = 0xB;
    pSt->Sub_rtn2 = 0;
    break;
  case 0:
    pSt->Disp_flg |= ST_DISP_NAME;
    pSt->Disp_flg |= ST_DISP_ITEM;
    pSt->Pos[3].X = 72;
    pSt->Pos[4].X = 72;
    pSt->Pos[5].X = 72;
    pSt->Pos[6].X = 72;
    pSt->Pos[7].X = 72;
    pSt->Pos[8].X = -216;
    pSt->Pos[9].X = -216;
    pSt->Pos[14].X = -216;
    pSt->Pos[24].X = -216;
    pSt->Pos[10].Y = 48;
    pSt->Mode++;
    pSt->Sub_rtn = 0;
    pSt->Blink = 0;
    pSt->Blink_dir = 0;
    break;
  }
}

void St_main_item(ST_WORK *pSt) {
  St_item_func[pSt->Sub_rtn](pSt);
}

void St_item_select(ST_WORK *pSt) {
  uchar Snd;
  ITEM_SLOT *pSlot;

  if ((G.Key_trg & KEY_STATUS) | (G.Key_trg & KEY_CANCEL)) {
    pSt->Mode++;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    if (pSt->Cursor >= 0) {
      pSlot = &G.pItem->Slot[pSt->Cursor];
      if (pSlot->Id) {
        pSt->Sub_rtn = 1;
        pSt->Mcursol1 = 4;
        pSt->Disp_flg &= ~ST_DISP_NAME;
        Snd_se_stad(6, 0, 0, 0);
        pSt->unk2A = pSlot->Attr;
      } else {
        Snd_se_stad(7, 0, 0, 0);
      }
    }
    if (pSt->Cursor == -1) {
      pSt->Sub_rtn = 4;
      pSt->Sub_rtn2 = 0;
      pSt->Cnt = 0;
      Snd_se_stad(9, 0, 0, 0);
    }
    if (pSt->Cursor == -2) {
      pSt->Sub_rtn = 5;
      pSt->Sub_rtn2 = 0;
      pSt->Cnt = 0;
      pSt->Pos[24].X = -216;
      Snd_se_stad(9, 0, 0, 0);
    }
    if (pSt->Cursor <= -3) {
      pSt->Mode++;
      Snd_se_stad(5, 0, 0, 0);
    }
    DEBUG_NOP();
  } else {
    Snd = 0;
    if ((G.Padd_rep & PADD_UP) && pSt->Cursor > -3) {
      pSt->Cursor -= 2;
      Snd = 1;
    }
    if ((G.Padd_rep & PADD_DOWN) && pSt->Cursor < G.pItem->Num - 2) {
      pSt->Cursor += 2;
      Snd = 1;
    }
    if ((G.Padd_rep & PADD_LEFT) && (pSt->Cursor & 1)) {
      pSt->Cursor--;
      if (pSt->Cursor >= -2) {
        Snd = 1;
      }
    }
    if ((G.Padd_rep & PADD_RIGHT) && !(pSt->Cursor & 1)) {
      pSt->Cursor++;
      if (pSt->Cursor >= -2) {
        Snd = 1;
      }
    }
    if (Snd == 1) {
      Snd_se_stad(4, 0, 0, 0);
    }
    if (pSt->Cursor >= 0) {
      pSt->Pos[12].X = (pSt->Cursor & 1) * 0x28;
      pSt->Pos[12].Y = (pSt->Cursor >> 1) * 0x1E;
    }
  }
}

void St_com_open(ST_WORK *pSt) {
  if (St_com_slide(pSt, 0)) {
    pSt->Sub_rtn = 2;
    pSt->Mcursol1 = 0;
  }
}

void St_com_select(ST_WORK *pSt) {
  ITEM_SLOT *pSlot;
  uchar Max;

  pSlot = &G.pItem->Slot[pSt->Cursor];
  if (pSlot->Attr & 0x10) {
    Max = 4;
  } else {
    Max = 3;
  }
  if (G.Key_trg & KEY_CANCEL) {
    pSt->Sub_rtn = 3;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    if (pSt->Mcursol1 == 0 && (pSlot->Id == ITEM_GAME_INST_A || pSlot->Id == ITEM_GAME_INST_B)) {
      pSt->Sub_rtn = 8;
    } else {
      pSt->Sub_rtn = pSt->Mcursol1 + 6;
    }
    pSt->Sub_rtn2 = 0;
    pSt->Cnt = 0;
    Snd_se_stad(6, 0, 0, 0);
  } else {
    if (G.Padd_rep & PADD_UP) {
      pSt->Mcursol1--;
    }
    if (G.Padd_rep & PADD_DOWN) {
      pSt->Mcursol1++;
    }
    if (pSt->Mcursol1 < 0) {
      pSt->Mcursol1 = Max - 1;
    }
    if (pSt->Mcursol1 >= Max) {
      pSt->Mcursol1 = 0;
    }
    if ((G.Padd_rep & PADD_UP) || (G.Padd_rep & PADD_DOWN)) {
      Snd_se_stad(4, 0, 0, 0);
    }
  }
}

void St_com_close(ST_WORK *pSt) {
  if (St_com_slide(pSt, 1)) {
    pSt->Sub_rtn = 0;
    pSt->Disp_flg |= ST_DISP_NAME;
    pSt->Blink = 0;
    pSt->Blink_dir = 0;
  }
}

void St_item_to_map(ST_WORK *pSt) {
  switch (pSt->Sub_rtn2) {
  case 0:
    pSt->Disp_flg &= ~ST_DISP_NAME;
    if (pSt->Cnt < 12) {
      pSt->Pos[11].Y += 6;
      pSt->Pos[0].X -= 14;
      pSt->Pos[1].X += 14;
      pSt->Pos[2].X += 14;
      pSt->Pos[3].X += 14;
      pSt->Pos[4].X += 14;
      pSt->Pos[5].X += 14;
      pSt->Pos[6].X += 14;
      pSt->Pos[7].X += 14;
      pSt->Pos[12].X += 14;
      pSt->Cnt++;
    } else {
      pSt->Mode = 4;
      pSt->Disp_flg &= ~ST_DISP_ITEM;
      St_map_pl_room_set(pSt);
    }
    break;
  case 1:
    if (pSt->Cnt < 12) {
      pSt->Pos[11].Y -= 6;
      pSt->Pos[0].X += 14;
      pSt->Pos[1].X -= 14;
      pSt->Pos[2].X -= 14;
      pSt->Pos[3].X -= 14;
      pSt->Pos[4].X -= 14;
      pSt->Pos[5].X -= 14;
      pSt->Pos[6].X -= 14;
      pSt->Pos[7].X -= 14;
      pSt->Pos[12].X -= 14;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn = 0;
      pSt->Disp_flg |= ST_DISP_NAME;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    break;
  }
}

void St_file_select(ST_WORK *pSt) {
  uchar Moved;
  uchar No;

  switch (pSt->Sub_rtn2) {
  case 0:
    File_load("bio19/data_u/etc2/fileiu.tim", pSt->pBuf);
    *(ushort *)&G.Ctpage = Swap16(0x917);
    if (Tera_tex_load(0x13, pSt->pBuf, 1, G.Cclut << 6) == 0) {
      DPRINTF("k_SprTimFileLoad failed.\n");
    }
    Mapping_tim(pSt->pBuf);
    pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
    pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
    pSt->F_sel_page = 0;
    pSt->Arrow_blink = 0;
    pSt->Sub_rtn2++;
    pSt->Cnt = 0;
    break;
  case 1:
    pSt->Disp_flg &= ~ST_DISP_NAME;
    if (pSt->Cnt < 12) {
      pSt->Pos[11].Y += 6;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
      pSt->Disp_flg |= ST_DISP_BOOKS;
    }
    break;
  case 2:
    if (pSt->Cnt < 12) {
      pSt->Pos[9].X += 18;
      pSt->Pos[14].X += 18;
      pSt->Pos[24].X += 18;
      pSt->Pos[10].Y -= 4;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
      pSt->Disp_flg |= ST_DISP_BOOK_CURSOR;
      pSt->Pos[14].X = 0;
      pSt->Pos[14].Y = 0;
      pSt->F_sel_book = 0;
    }
    break;
  case 3:
    if (G.Key_trg & KEY_CANCEL) {
      pSt->Sub_rtn2 = 6;
      Snd_se_stad(5, 0, 0, 0);
      pSt->Disp_flg &= ~ST_DISP_BOOK_CURSOR;
      pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
      pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
    } else if (G.Key_trg & KEY_CONFIRM) {
      No = St_file_id_tbl[pSt->F_sel_book];
      if (G.File_cnt == 0x1E && pSt->F_sel_book == 0) {
        No = 0x1E;
      }
      if (Flg_ck(G.File_flg, No)) {
        pSt->Sub_rtn2++;
        pSt->Cnt = 0;
        pSt->Disp_flg &= ~ST_DISP_BOOK_CURSOR;
        pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
        pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
        Snd_se_stad(6, 0, 0, 0);
        pSt->F_book = No;
        pSt->F_page = 0;
      } else {
        Snd_se_stad(7, 0, 0, 0);
      }
      return;
    } else {
      Moved = 0;
      if (pSt->F_sel_page == 0) {
        if ((G.Padd_rep & PADD_RIGHT) && pSt->F_sel_book % 5 == 4) {
          pSt->F_sel_book += 11;
          Moved = 1;
          pSt->F_sel_page = 1;
          pSt->Sub_rtn2 = 8;
        }
      } else if ((G.Padd_rep & PADD_LEFT) && pSt->F_sel_book % 5 == 0) {
        pSt->F_sel_book -= 11;
        Moved = 1;
        pSt->F_sel_page = 0;
        pSt->Sub_rtn2 = 9;
      }
      if (Moved) {
        pSt->Cnt = 0;
        pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
        pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
        pSt->Disp_flg &= ~ST_DISP_BOOK_CURSOR;
        pSt->Pos[14].X = (pSt->F_sel_book % 5) << 5;
        pSt->Pos[14].Y = (pSt->F_sel_book % 15 / 5) << 5;
        if (pSt->F_sel_page) {
          pSt->Pos[14].X += 32;
        }
        Snd_se_stad(4, 0, 0, 0);
        break;
      }
      if (!Moved) {
        if ((G.Padd_rep & PADD_UP) && pSt->F_sel_book % 15 >= 5) {
          pSt->F_sel_book -= 5;
          Moved = 1;
        }
        if ((G.Padd_rep & PADD_DOWN) && pSt->F_sel_book % 15 < 10) {
          pSt->F_sel_book += 5;
          Moved = 1;
        }
        if ((G.Padd_rep & PADD_LEFT) && pSt->F_sel_book % 5 != 0) {
          pSt->F_sel_book--;
          Moved = 1;
        }
        if ((G.Padd_rep & PADD_RIGHT) && pSt->F_sel_book % 5 != 4) {
          pSt->F_sel_book++;
          Moved = 1;
        }
      }
      if (Moved == 1) {
        Snd_se_stad(4, 0, 0, 0);
      }
      pSt->Pos[14].X = (pSt->F_sel_book % 5) << 5;
      pSt->Pos[14].Y = (pSt->F_sel_book % 15 / 5) << 5;
      if (pSt->F_sel_page) {
        pSt->Pos[14].X += 32;
      }
      pSt->Arrow_blink++;
      if (pSt->Arrow_blink > 20) {
        pSt->Arrow_blink = -20;
      }
      if (pSt->Arrow_blink >= 0) {
        pSt->Pos[23].X = -1;
        pSt->Pos[22].X = 1;
      } else {
        pSt->Pos[23].X = 0;
        pSt->Pos[22].X = 0;
      }
      pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
      pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
      if (pSt->F_sel_page) {
        pSt->Disp_flg |= ST_DISP_BOOK_PREV;
      } else {
        pSt->Disp_flg |= ST_DISP_BOOK_NEXT;
      }
    }
    break;
  case 4:
    if (pSt->Cnt < 12) {
      pSt->Pos[9].X -= 18;
      pSt->Pos[14].X -= 18;
      pSt->Pos[24].X -= 18;
      pSt->Pos[10].Y += 4;
      pSt->Pos[0].X -= 14;
      pSt->Pos[1].X += 14;
      pSt->Pos[2].X += 14;
      pSt->Pos[3].X += 14;
      pSt->Pos[4].X += 14;
      pSt->Pos[5].X += 14;
      pSt->Pos[6].X += 14;
      pSt->Pos[7].X += 14;
      pSt->Pos[12].X += 14;
      pSt->Cnt++;
    } else {
      pSt->Mode = 7;
    }
    break;
  case 5:
    if (pSt->Cnt < 12) {
      pSt->Pos[9].X += 18;
      pSt->Pos[14].X += 18;
      pSt->Pos[24].X += 18;
      pSt->Pos[10].Y -= 4;
      pSt->Pos[0].X += 14;
      pSt->Pos[1].X -= 14;
      pSt->Pos[2].X -= 14;
      pSt->Pos[3].X -= 14;
      pSt->Pos[4].X -= 14;
      pSt->Pos[5].X -= 14;
      pSt->Pos[6].X -= 14;
      pSt->Pos[7].X -= 14;
      pSt->Pos[12].X -= 14;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2 = 3;
      pSt->Cnt = 0;
      pSt->Disp_flg |= ST_DISP_BOOK_CURSOR;
    }
    break;
  case 6:
    if (pSt->Cnt < 12) {
      pSt->Pos[9].X -= 18;
      pSt->Pos[14].X -= 18;
      pSt->Pos[24].X -= 18;
      pSt->Pos[10].Y += 4;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
      pSt->Disp_flg &= ~ST_DISP_BOOKS;
    }
    break;
  case 7:
    if (pSt->Cnt < 12) {
      pSt->Pos[11].Y -= 6;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn = 0;
      pSt->Disp_flg |= ST_DISP_NAME;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    break;
  case 8:
    if (pSt->Cnt < 16) {
      pSt->Pos[24].X -= 11;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2 = 3;
      pSt->Cnt = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
      pSt->Disp_flg |= ST_DISP_BOOK_CURSOR;
    }
    break;
  case 9:
    if (pSt->Cnt < 16) {
      pSt->Pos[24].X += 11;
      pSt->Cnt++;
    } else {
      pSt->Sub_rtn2 = 3;
      pSt->Cnt = 0;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
      pSt->Disp_flg |= ST_DISP_BOOK_CURSOR;
    }
    break;
  }
}

void St_com_use_equip(ST_WORK *pSt) {
  GAME_WORK *pG;
  ITEM_SLOT *pSlot;
  ENEMY_WORK *pPl;
  uchar *pTbl;

  pG = &G;
  pSlot = &pG->pItem->Slot[pSt->Cursor];
  pTbl = &Item_data_tbl[pSlot->Id * 4];
  switch (pTbl[0]) {
  case ITEM_TYPE_WEAPON:
    if (pG->pItem->Equip_no != pSt->Cursor) {
      pG->pItem->Equip_id = pSlot->Id;
      pG->pItem->Equip_no = pSt->Cursor;
      St_item_tim_copy(10, pG->pItem->Equip_no);
    } else {
      pG->pItem->Equip_id = 0;
      pG->pItem->Equip_no = 0xFF;
      St_item_tim_copy(10, 11);
    }
    pSt->Sub_rtn = 3;
    break;
  case ITEM_TYPE_AMMO:
    switch (pSt->Sub_rtn2) {
    case 0:
      Mess_set(0, MESA_SRC_SUB, (uchar *)(5), 0);
      pSt->Sub_rtn2++;
      break;
    case 1:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        pSt->Sub_rtn = 3;
        Snd_se_stad(5, 0, 0, 0);
      }
      break;
    }
    break;
  case ITEM_TYPE_HEAL:
    switch (pSt->Sub_rtn2) {
    case 0:
      pSt->Cure_flg = 0;
      switch (pSlot->Id) {
      case ITEM_GREEN_HERB:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life >> 2;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_BLUE_HERB:
      pSt->Add_life = 0;
      pSt->Cure_flg = 1;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_RED_HERB:
        Mess_set(0, MESA_SRC_SUB, (uchar *)(7), 0);
        pSt->Sub_rtn2 = 1;
        break;
      case ITEM_MIXED_HERB_GG:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life >> 1;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_MIXED_HERB_GB:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life >> 2;
      pSt->Cure_flg = 1;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_MIXED_HERB_GR:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_MIXED_HERB_GGG:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_MIXED_HERB_GGB:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life >> 1;
      pSt->Cure_flg = 1;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_MIXED_HERB_GRB:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life;
      pSt->Cure_flg = 1;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_FIRST_AID_SPRAY:
      pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life;
      pSt->Sub_rtn2 = 2;
      break;
      case ITEM_FIRST_AID_BOX:
        if (pSlot->Num) {
          pSt->Add_life = ((ENEMY_WORK *)pG->Player)->Max_life;
          pSt->Sub_rtn2 = 2;
          break;
        }
        Mess_set(0, MESA_SRC_SUB, (uchar *)(0xE), 0);
        pSt->Sub_rtn2 = 1;
        break;
      }
      break;
    case 1:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        pSt->Sub_rtn = 3;
        Snd_se_stad(5, 0, 0, 0);
      }
      break;
    case 2:
      pSt->Scroll = -0x20;
      pSt->Disp_flg |= ST_DISP_ECG_SWEEP;
      pSt->Sub_rtn2 = 3;
      break;
    case 3:
      if (pSt->Scroll > 0x50) {
        if (pSt->Cure_flg) {
          PL->Status_flg &= ~ACT_POISON;
        }
        pSt->Scroll = -0x20;
        pSt->Disp_flg &= ~ST_DISP_ECG_SWEEP;
        ((ENEMY_WORK *)pG->Player)->Life += pSt->Add_life;
        pG->Cure_cnt += pSt->Add_life;
        if (((ENEMY_WORK *)pG->Player)->Life > ((ENEMY_WORK *)pG->Player)->Max_life) {
          ((ENEMY_WORK *)pG->Player)->Life = ((ENEMY_WORK *)pG->Player)->Max_life;
        }
        if (pSlot->Id != ITEM_FIRST_AID_BOX) {
          pSt->Sub_rtn = 10;
          pSt->Sub_rtn2 = pSt->Cursor;
          pSt->Cnt = 2;
          pSlot->Id = 0;
          pSlot->Num = 0;
          pSlot->Attr = 0;
          St_item_tim_copy(pSt->Cursor, 11);
        } else {
          pSlot->Num--;
          pSt->Sub_rtn = 3;
        }
      }
      break;
    }
    break;
  case ITEM_TYPE_KEY_ITEM:
  case ITEM_TYPE_KEY:
  case ITEM_TYPE_TOOL:
    if (Flg_ck(pG->Use_flg, pSlot->Id)) {
      pG->Use_id = pSlot->Id;
      if (pSlot->Attr & 0x20) {
        pSt->Box_flg = 1;
        pSt->Box_equip_no = G.pItem->Equip_no;
        pSt->Box_equip_id = G.pItem->Equip_id;
        G.pItem->Equip_no = 0xFF;
        G.pItem->Equip_id = 0;
        pPl = PL;
        pPl->Type &= ~PL_TYPE_WEAPON_MASK;
        Weapon_cls(pPl);
        Plw_load(pPl);
      }
      pSt->Mode++;
    } else {
      switch (pSt->Sub_rtn2) {
      case 0:
        Mess_set(0, MESA_SRC_SUB, (uchar *)(7), 0);
        pSt->Sub_rtn2++;
        break;
      case 1:
        if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
          pSt->Sub_rtn = 3;
          Snd_se_stad(5, 0, 0, 0);
        }
        break;
      }
    }
    break;
  default:
    pSt->Sub_rtn = 3;
    break;
  }
}

void (*St_mix_func[6])(ST_WORK *pSt) = {St_mix_init, St_mix_select, St_mix_mess_wait, St_mix_exec, St_mix_bow_ask, St_mix_enh_ask};
void St_com_mix(ST_WORK *pSt) {
  GAME_WORK *pG = &G;

  St_mix_func[pSt->Sub_rtn2](pSt);
}

void St_mix_init(ST_WORK *pSt) {
  pSt->Cursor_old = pSt->Cursor;
  pSt->Pos[13].X = (pSt->Cursor_old & 1) * 40;
  pSt->Pos[13].Y = (pSt->Cursor_old >> 1) * 30;
  pSt->Disp_flg |= ST_DISP_MIX_CURSOR;
  pSt->Disp_flg |= ST_DISP_NAME;
  pSt->Blink = 0;
  pSt->Blink_dir = 0;
  pSt->Sub_rtn2++;
}

void St_mix_select(ST_WORK *pSt) {
  ITEM_SLOT *pSlot;
  ST_MIX_TBL *pMix;
  GAME_WORK *pG;
  uchar Snd;
  long i;
  ITEM_SLOT *pSlot2;
  short Max;
  uchar Kind;

  pG = &G;
  Max = 0;
  pSlot = &pG->pItem->Slot[pSt->Cursor];
  if (G.Key_trg & KEY_CANCEL) {
    pSt->Sub_rtn = 3;
    pSt->Disp_flg &= ~ST_DISP_MIX_CURSOR;
    pSt->Disp_flg &= ~ST_DISP_NAME;
    Snd_se_stad(5, 0, 0, 0);
  } else if (G.Key_trg & KEY_CONFIRM) {
    pSlot = &pG->pItem->Slot[pSt->Cursor];
    pSlot2 = &pG->pItem->Slot[pSt->Cursor_old];
    pMix = St_mix_search(pSt, pSlot->Id, pSlot2->Id);
    pSt->pSlot0 = pSlot;
    pSt->pSlot1 = pSlot2;
    pSt->pMix = (uchar *)pMix;
    if (pMix != (ST_MIX_TBL *)-1 && pSt->Cursor != pSt->Cursor_old) {
      switch (pMix->Type) {
      case MIX_TOOL:
        for (i = 0; ((char *)St_mix_kind_tbl)[i * 2] != -1; i++) {
          if (pMix->Result_item == ((char *)St_mix_kind_tbl)[i * 2]) {
            break;
          }
        }
        Kind = ((char *)&St_mix_kind_tbl[i * 2])[1];
        pSt->Mix_kind = Kind;
        switch (Kind) {
        case 0:
        case 1:
          Max = 6;
          break;
        }
        if (Max != 0 && pG->pItem->Mix_cnt[Kind] > Max) {
          Mess_set(0, MESA_SRC_SUB | 0x400, (uchar *)(0xD), 0);
          pSt->Sub_rtn2 = 5;
          pSt->Disp_flg &= ~ST_DISP_NAME;
          return;
        }
        break;
      case MIX_RELOAD:
        if (pMix->Id0 == ITEM_MINE_THROWER) {
          if (pSlot->Id != ITEM_MINE_THROWER) {
            pSlot = pSlot2;
          }
          if (pSlot->Num == 0) {
            if (pl_bow_cnt()) {
              Mess_set(0, MESA_SRC_SUB | 0x400, (uchar *)(9), 0);
              pSt->Sub_rtn2 = 4;
              pSt->Disp_flg &= ~ST_DISP_NAME;
              return;
            }
            pl_bow_clr(PL);
            Bow_lamp_init();
            St_mix_set(pSt);
            return;
          }
          Mess_set(0, MESA_SRC_SUB, (uchar *)(0xA), 0);
          pSt->Sub_rtn2 = 2;
          pSt->Disp_flg &= ~ST_DISP_NAME;
          Snd_se_stad(7, 0, 0, 0);
          return;
        }
        break;
      case MIX_MAKE:
        break;
      }
      St_mix_set(pSt);
    } else {
      Snd_se_stad(7, 0, 0, 0);
    }
    DEBUG_NOP();
  } else {
    Snd = 0;
    if ((G.Padd_rep & PADD_UP) && pSt->Cursor_old > 1) {
      pSt->Cursor_old -= 2;
      Snd = 1;
    }
    if ((G.Padd_rep & PADD_DOWN) && pSt->Cursor_old < G.pItem->Num - 2) {
      pSt->Cursor_old += 2;
      Snd = 1;
    }
    if ((G.Padd_rep & PADD_LEFT) && (pSt->Cursor_old & 1)) {
      pSt->Cursor_old--;
      Snd = 1;
    }
    if ((G.Padd_rep & PADD_RIGHT) && !(pSt->Cursor_old & 1)) {
      pSt->Cursor_old++;
      Snd = 1;
    }
    if (Snd == 1) {
      Snd_se_stad(4, 0, 0, 0);
    }
    pSt->Pos[13].X = (pSt->Cursor_old & 1) * 0x28;
    pSt->Pos[13].Y = (pSt->Cursor_old >> 1) * 0x1E;
  }
}

#define ST_CMB_CLR(pSlot) \
  (pSlot)->Id = 0;        \
  (pSlot)->Num = 0;       \
  (pSlot)->Attr = 0

#define ST_CMB_SLIDE(pSt, pNo, pNo_old)                                   \
  (pSt)->Sub_rtn2 = 3;                                                    \
  (pSt)->Cnt = 0;                                                         \
  (pSt)->Add_cp_x = ((*(pNo) & 1) - (*(pNo_old) & 1)) * 40 / 5;              \
  (pSt)->Add_cp_y = (*(pNo) / 2 - *(pNo_old) / 2) * 30 / 5;                  \
  Snd_se_stad(6, 0, 0, 0);                                                \
  (pSt)->Disp_flg &= ~ST_DISP_NAME

void St_mix_set(ST_WORK *pSt) {
  ITEM_SLOT *pSlot1;
  char *pNo_old;
  char *pNo;
  uchar *pCmb;
  ITEM_SLOT *pSlot0;
  GAME_WORK *pG;
  uchar i;
  uchar *pTbl0;
  uchar Swap;
  uchar Kind;
  uchar Mul;
  uchar Diff;
  uchar *pTbl1;

  pG = &G;
  pSlot0 = pSt->pSlot0;
  pSlot1 = pSt->pSlot1;
  pCmb = pSt->pMix;
  switch (pCmb[0]) {
  case MIX_TOOL:
    Kind = pSt->Mix_kind;
    pSt->Mix_num = pCmb[4];
    for (i = 0; i < 4; i++) {
      if ((St_mix_bonus_tbl + Kind * 20)[i * 4] >= pG->pItem->Mix_cnt[Kind]) {
        break;
      }
    }
    Mul = (St_mix_bonus_tbl + Kind * 20 + i * 4)[1];
    switch (pCmb[3]) {
    case ITEM_HANDGUN_BULLETS_E:
    case ITEM_SHOTGUN_SHELLS_E:
      switch (Mul) {
      case 0:
      case 1:
      case 3:
        Mul = 1;
        break;
      case 5:
        Mul = 3;
        break;
      case 7:
        Mul = 5;
        break;
      }
      break;
    }
    pSt->Mix_num = pCmb[4] + pCmb[4] * Mul / 10;
    if (pCmb[4] * Mul % 10 >= 5) {
      pSt->Mix_num++;
    }
    if (Flg_ck(&G.System_flg, SYS_EASY_NO)) {
      pSt->Mix_num += pSt->Mix_num;
    }
    pG->pItem->Mix_cnt[Kind]++;
    if (pSlot0->Id == pCmb[1]) {
      if (pSlot0->Num == 1) {
        pSt->Mix_type = 3;
      } else {
        pSt->Mix_type = 4;
      }
      Swap = 1;
    } else if (pSlot1->Num == 1) {
      pSt->Mix_type = 3;
      Swap = 1;
    } else {
      pSt->Mix_type = 4;
      Swap = 0;
    }
    break;
  case MIX_ROUNDS:
    Kind = 3;
    pSt->Mix_num = pCmb[4];
    for (i = 0; i < 4; i++) {
      if ((St_mix_bonus_tbl + Kind * 20)[i * 4] >= pG->pItem->Mix_cnt[Kind]) {
        break;
      }
    }
    Mul = (St_mix_bonus_tbl + Kind * 20 + i * 4)[1];
    pSt->Mix_num = pCmb[4] + pCmb[4] * Mul / 10;
    if (Flg_ck(&G.System_flg, SYS_EASY_NO)) {
      pSt->Mix_num += pSt->Mix_num;
    }
    pG->pItem->Mix_cnt[Kind]++;
    if (pSlot0->Id == pCmb[1]) {
      if (pSlot0->Num <= 6) {
        pSt->Mix_num = pSt->Mix_num * pSlot0->Num / 6;
        pSt->Mix_type = 3;
      } else {
        pSt->Mix_type = 4;
      }
      Swap = 1;
    } else if (pSlot1->Num <= 6) {
      pSt->Mix_num = pSt->Mix_num * pSlot1->Num / 6;
      pSt->Mix_type = 3;
      Swap = 1;
    } else {
      pSt->Mix_type = 4;
      Swap = 0;
    }
    break;
  default:
    if (pSlot0->Id == pCmb[1]) {
      if (pCmb[1] == pCmb[2]) {
        Swap = 1;
      } else {
        Swap = 0;
      }
    } else {
      Swap = 1;
    }
    break;
  }
  if (Swap) {
    pSlot1 = &pG->pItem->Slot[pSt->Cursor];
    pSlot0 = &pG->pItem->Slot[pSt->Cursor_old];
    pNo_old = &pSt->Cursor;
    pNo = &pSt->Cursor_old;
  } else {
    pSlot0 = &pG->pItem->Slot[pSt->Cursor];
    pSlot1 = &pG->pItem->Slot[pSt->Cursor_old];
    pNo = &pSt->Cursor;
    pNo_old = &pSt->Cursor_old;
  }
  pTbl0 = &Item_data_tbl[pSlot0->Id * 4];
  pTbl1 = &Item_data_tbl[pSlot1->Id * 4];
  pSt->pSlot0 = pSlot0;
  pSt->pSlot1 = pSlot1;
  pSt->pTbl0 = pTbl0;
  pSt->pTbl1 = pTbl1;
  pSt->pMix = pCmb;
  pSt->pNo = pNo;
  pSt->pNo_old = pNo_old;
  switch (pCmb[0]) {
  case MIX_RELOAD:
    if ((pSlot0->Attr & 3) == 3) {
      pSlot0->Num = 0;
    }
    if (pTbl0[1] <= pSlot0->Num) {
      if (pTbl0[0] == ITEM_TYPE_WEAPON) {
        Mess_set(0, MESA_SRC_SUB, (uchar *)(2), 0);
        pSt->Sub_rtn2 = 2;
        pSt->Disp_flg &= ~ST_DISP_NAME;
        Snd_se_stad(7, 0, 0, 0);
      } else {
        Mess_set(0, MESA_SRC_SUB, (uchar *)(3), 0);
        pSt->Sub_rtn2 = 2;
        pSt->Disp_flg &= ~ST_DISP_NAME;
        Snd_se_stad(7, 0, 0, 0);
      }
      break;
    }
    Diff = pTbl0[1] - pSlot0->Num;
    if (Diff >= pSlot1->Num) {
      pSt->Mix_num = pSlot1->Num;
      ST_CMB_CLR(pSlot1);
      St_item_tim_copy(*pNo_old, 0xB);
      pSt->Mix_type = 1;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    } else {
      pSt->Mix_num = Diff;
      if ((pSlot1->Attr & 3) != 3) {
        pSlot1->Num -= Diff;
      }
      pSt->Mix_type = 2;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    }
    break;
  case MIX_MAKE:
    ST_CMB_CLR(pSlot1);
    St_item_tim_copy(*pNo_old, 0xB);
    St_item_pix_load(pCmb[3]);
    pSt->Mix_type = 0;
    ST_CMB_SLIDE(pSt, pNo, pNo_old);
    break;
  case MIX_TOOL:
    switch (pSt->Mix_type) {
    case 3:
      ST_CMB_CLR(pSlot1);
      St_item_tim_copy(*pNo_old, 0xB);
      St_item_pix_load(pCmb[3]);
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
      break;
    case 4:
      St_item_pix_load(pCmb[3]);
      if ((pSlot1->Attr & 3) != 3) {
        pSlot1->Num--;
      }
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
      break;
    }
    break;
  case MIX_AMMO_TYPE:
    if ((pSlot0->Attr & 3) == 3 && pSlot0->Num != 0) {
      switch (pSlot0->Id) {
      case ITEM_MERCS_HANDGUN:
        St_item_pix_load(ITEM_HANDGUN_BULLETS);
        break;
      case ITEM_HANDGUN:
        St_item_pix_load(ITEM_HANDGUN_BULLETS);
        break;
      case ITEM_SHOTGUN:
        St_item_pix_load(ITEM_SHOTGUN_SHELLS);
        break;
      case ITEM_SIGPRO_E:
        St_item_pix_load(ITEM_HANDGUN_BULLETS_E);
        break;
      case ITEM_M92F_E:
        St_item_pix_load(ITEM_HANDGUN_BULLETS_E);
        break;
      case ITEM_BENELLI_M3S_E:
        St_item_pix_load(ITEM_SHOTGUN_SHELLS_E);
        break;
      }
      pSt->Mix_num = pSlot1->Num;
      pSt->Mix_type = 7;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
      break;
    }
    if (pSlot0->Num != 0) {
      Mess_set(0, MESA_SRC_SUB, (uchar *)(8), 0);
      pSt->Sub_rtn2 = 2;
      pSt->Disp_flg &= ~ST_DISP_NAME;
      Snd_se_stad(7, 0, 0, 0);
      break;
    }
    Diff = pTbl0[1] - pSlot0->Num;
    if (Diff >= pSlot1->Num) {
      pSt->Mix_num = pSlot1->Num;
      ST_CMB_CLR(pSlot1);
      St_item_tim_copy(*pNo_old, 0xB);
      pSt->Mix_type = 1;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    } else {
      pSt->Mix_num = Diff;
      if ((pSlot1->Attr & 3) != 3) {
        pSlot1->Num -= Diff;
      }
      pSt->Mix_type = 2;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    }
    break;
  case MIX_LAUNCHER:
    if (pSlot0->Num != 0) {
      St_item_pix_load(pCmb[4]);
      pSt->Mix_num = pSlot1->Num;
      pSt->Mix_type = 5;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    } else {
      pSt->Mix_num = pSlot1->Num;
      ST_CMB_CLR(pSlot1);
      St_item_tim_copy(*pNo_old, 0xB);
      pSt->Mix_type = 1;
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
    }
    break;
  case MIX_ROUNDS:
    switch (pSt->Mix_type) {
    case 3:
      ST_CMB_CLR(pSlot1);
      St_item_tim_copy(*pNo_old, 0xB);
      St_item_pix_load(pCmb[3]);
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
      break;
    case 4:
      St_item_pix_load(pCmb[3]);
      if ((pSlot1->Attr & 3) != 3) {
        pSlot1->Num -= 6;
      }
      ST_CMB_SLIDE(pSt, pNo, pNo_old);
      break;
    }
    break;
  case MIX_INF_BULLETS:
    ST_CMB_CLR(pSlot1);
    St_item_tim_copy(*pNo_old, 0xB);
    pSt->Mix_type = 6;
    ST_CMB_SLIDE(pSt, pNo, pNo_old);
    break;
  }
}

void St_mix_mess_wait(ST_WORK *pSt) {
  if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
    pSt->Sub_rtn = 3;
    Snd_se_stad(5, 0, 0, 0);
    pSt->Disp_flg &= ~ST_DISP_MIX_CURSOR;
  }
}

void St_mix_bow_ask(ST_WORK *pSt) {
  if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
    switch (G.Select) {
    case 0:
      pl_bow_clr(PL);
      Bow_lamp_init();
      St_mix_set(pSt);
      break;
    case 1:
      pSt->Sub_rtn = 3;
      pSt->Disp_flg &= ~ST_DISP_MIX_CURSOR;
      Snd_se_stad(5, 0, 0, 0);
      break;
    }
  }
}

void St_mix_enh_ask(ST_WORK *pSt) {
  if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
    switch (G.Select) {
    case 0:
      pSt->pMix += 8;
      St_mix_set(pSt);
      break;
    case 1:
      St_mix_set(pSt);
      break;
    }
  }
}

#define ST_CMB_POS(pSt, No)                  \
  (pSt)->Pos[12].X = (*(No) & 1) * 40;        \
  (pSt)->Pos[12].Y = (*(No) >> 1) * 30

void St_mix_exec(ST_WORK *pSt) {
  GAME_WORK *pG;
  ushort Attr;
  ITEM_SLOT *pSlot0;
  ITEM_SLOT *pSlot1;
  uchar *pTbl0;
  uchar *pTbl1;
  uchar *pCmb;
  char *pNo;
  char *pNo_old;
  uchar *pTbl;

  pG = &G;
  Attr = 0;
  pSlot0 = pSt->pSlot0;
  pSlot1 = pSt->pSlot1;
  pTbl0 = pSt->pTbl0;
  pTbl1 = pSt->pTbl1;
  pCmb = pSt->pMix;
  pNo = pSt->pNo;
  pNo_old = pSt->pNo_old;
  if (pSt->Cnt < 5) {
    if (pSlot0->Id == 0xFF) {
      pSt->Pos[13].X += pSt->Add_cp_x;
      pSt->Pos[13].Y += pSt->Add_cp_y;
      pSt->Pos[12].X += pSt->Add_cp_x;
      pSt->Pos[12].Y += pSt->Add_cp_y;
    } else if (&pSt->Cursor_old == pNo_old) {
      pSt->Pos[13].X += pSt->Add_cp_x;
      pSt->Pos[13].Y += pSt->Add_cp_y;
    } else {
      pSt->Pos[12].X += pSt->Add_cp_x;
      pSt->Pos[12].Y += pSt->Add_cp_y;
    }
    pSt->Cnt++;
    return;
  }
  pSt->Disp_flg &= ~ST_DISP_MIX_CURSOR;
  if ((pSlot0->Attr & 3) == 3) {
    Attr = 3;
  }
  switch (pSt->Mix_type) {
  case 0:
    pSt->Sub_rtn = 10;
    pSt->Sub_rtn2 = *pNo_old;
    pSt->Cnt = 2;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    pSlot0->Id = pCmb[3];
    pSlot0->Num = pCmb[4];
    pTbl = &Item_data_tbl[pSlot0->Id * 4];
    pSlot0->Attr = pTbl[3];
    if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO)) {
      switch (pSlot0->Id) {
      case ITEM_EAGLE_6_0:
      case ITEM_WESTERN_CUSTOM:
        pSlot0->Attr |= 3;
        break;
      }
    }
    St_item_pix_set(*pNo);
    break;
  case 1:
    pSt->Sub_rtn = 10;
    pSt->Sub_rtn2 = *pNo_old;
    pSt->Cnt = 2;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    if (pCmb[0] == MIX_AMMO_TYPE || pCmb[0] == MIX_LAUNCHER) {
      pSlot0->Id = pCmb[3];
      pTbl = &Item_data_tbl[pCmb[3] * 4];
      pSlot0->Attr = pTbl[3] | (pSlot0->Attr & 0xFF00);
      if (pG->pItem->Equip_no == *pNo) {
        pG->pItem->Equip_id = pCmb[3];
      }
    }
    pSlot0->Num += pSt->Mix_num;
    break;
  case 2:
    pSt->Sub_rtn = 3;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    if (pCmb[0] == MIX_AMMO_TYPE) {
      pSlot0->Id = pCmb[3];
      pTbl = &Item_data_tbl[pCmb[3] * 4];
      pSlot0->Attr = pTbl[3] | (pSlot0->Attr & 0xFF00);
      if (pG->pItem->Equip_no == *pNo) {
        pG->pItem->Equip_id = pCmb[3];
      }
    }
    pSlot0->Num += pSt->Mix_num;
    break;
  case 3:
    pSt->Sub_rtn = 10;
    pSt->Sub_rtn2 = *pNo_old;
    pSt->Cnt = 2;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    pSlot0->Id = pCmb[3];
    pSlot0->Num = pSt->Mix_num;
    pTbl = &Item_data_tbl[pSlot0->Id * 4];
    pSlot0->Attr = pTbl[3];
    St_item_pix_set(*pNo);
    break;
  case 4:
    pSt->Sub_rtn = 3;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    pSlot0->Id = pCmb[3];
    pSlot0->Num = pSt->Mix_num;
    pTbl = &Item_data_tbl[pSlot0->Id * 4];
    pSlot0->Attr = pTbl[3];
    St_item_pix_set(*pNo);
    break;
  case 5:
    pSt->Sub_rtn = 3;
    ST_CMB_POS(pSt, pNo);
    pSlot1->Id = pCmb[4];
    pTbl = &Item_data_tbl[pCmb[4] * 4];
    pSlot1->Attr = pTbl[3] | (pSlot1->Attr & 0xFF00);
    pSlot1->Num = pSlot0->Num;
    St_item_pix_set(*pNo_old);
    pSlot0->Id = pCmb[3];
    pTbl = &Item_data_tbl[pCmb[3] * 4];
    pSlot0->Attr = pTbl[3] | (pSlot0->Attr & 0xFF00);
    if (pG->pItem->Equip_no == *pNo) {
      pG->pItem->Equip_id = pCmb[3];
    }
    pSlot0->Num = pSt->Mix_num;
    *pNo_old = *pNo;
    break;
  case 6:
    pSt->Sub_rtn = 10;
    pSt->Sub_rtn2 = *pNo_old;
    pSt->Cnt = 2;
    *pNo_old = *pNo;
    ST_CMB_POS(pSt, pNo);
    pSlot0->Attr |= 3;
    if (pSlot0->Id == ITEM_MINE_THROWER) {
      pSlot0->Id = ITEM_MINE_THROWER_E;
      pSlot0->Attr = 7;
      pG->pItem->Equip_id = pSlot0->Id;
      pl_bow_clr(PL);
      Bow_lamp_init();
    }
    break;
  case 7:
    pSt->Sub_rtn = 3;
    ST_CMB_POS(pSt, pNo);
    switch (pSlot0->Id) {
    case ITEM_MERCS_HANDGUN:
      pSlot1->Id = ITEM_HANDGUN_BULLETS;
      break;
    case ITEM_HANDGUN:
      pSlot1->Id = ITEM_HANDGUN_BULLETS;
      break;
    case ITEM_SHOTGUN:
      pSlot1->Id = ITEM_SHOTGUN_SHELLS;
      break;
    case ITEM_SIGPRO_E:
      pSlot1->Id = ITEM_HANDGUN_BULLETS_E;
      break;
    case ITEM_M92F_E:
      pSlot1->Id = ITEM_HANDGUN_BULLETS_E;
      break;
    case ITEM_BENELLI_M3S_E:
      pSlot1->Id = ITEM_SHOTGUN_SHELLS_E;
      break;
    }
    pTbl = &Item_data_tbl[pSlot1->Id * 4];
    pSlot1->Attr = pTbl[3] | (pSlot1->Attr & 0xFF00);
    pSlot1->Num = pSlot0->Num;
    St_item_pix_set(*pNo_old);
    pSlot0->Id = pCmb[3];
    pTbl = &Item_data_tbl[pCmb[3] * 4];
    pSlot0->Attr = pTbl[3] | (pSlot0->Attr & 0xFF00);
    if (pG->pItem->Equip_no == *pNo) {
      pG->pItem->Equip_id = pCmb[3];
    }
    pSlot0->Num = pSt->Mix_num;
    *pNo_old = *pNo;
    break;
  }
  pSlot0->Attr |= Attr;
}

void St_com_inspect(ST_WORK *pSt) {
  uchar *pTbl;
  GAME_WORK *pG;
  ST_ITEM_TBL *pIt;
  ITEM_SLOT *pSlot;

  pG = &G;
  switch (pSt->Sub_rtn2) {
  case 0:
    pSlot = &pG->pItem->Slot[pSt->Cursor];
    pTbl = &Item_data_tbl[pSlot->Id * 4];
    DPRINTF("TPAGE : %d\n", &G.Ctpage);
    DPRINTF("--- St_icon_load ---\n");
    St_icon_load(pSlot->Id);
    pSt->Com_closed = 0;
    pSt->Sub_rtn2++;
    pSt->Cnt = 0;
    break;
  case 1:
    if (pSt->Cnt < 12) {
      pSt->Pos[8].X += 18;
    } else {
      pSlot = &pG->pItem->Slot[pSt->Cursor];
      pTbl = &Item_data_tbl[pSlot->Id * 4];
      Flg_on(G.Item_c_flg, pTbl[2]);
      Mess_set(0, MESA_SRC_SUB | MESA_PROP, (uchar *)(pSlot->Id + 0x10), 0);
      pSt->Sub_rtn2++;
    }
    pSt->Cnt++;
    if (!pSt->Com_closed && St_com_slide(pSt, 1)) {
      pSt->Com_closed = 1;
    }
    break;
  case 2:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
      pSlot = &pG->pItem->Slot[pSt->Cursor];
      pTbl = &Item_data_tbl[pSlot->Id * 4];
      pIt = St_inspect_search(pSt, pSlot->Id);
      pSt->pIt = pIt;
      if (pIt != (ST_ITEM_TBL *)-1) {
        switch (pIt->Type) {
        case 1:
          pSt->Chg_item_id = pIt->Chg_id;
          pSt->Chg_item_no = pSt->Cursor;
          pSt->Sub_rtn = 0xD;
          pSt->Sub_rtn2 = 0;
          pSt->Cnt = 0;
          Snd_se_stad(6, 0, 0, 0);
          return;
        }
      }
      Snd_se_stad(5, 0, 0, 0);
    }
    break;
  case 3:
    if (pSt->Cnt < 12) {
      pSt->Pos[8].X -= 18;
    } else {
      pSlot = &pG->pItem->Slot[pSt->Cursor];
      pTbl = &Item_data_tbl[pSlot->Id * 4];
      pIt = St_inspect_search(pSt, pSlot->Id);
      pSt->pIt = pIt;
      if (pIt != (ST_ITEM_TBL *)-1) {
        switch (pIt->Type) {
        case 0:
          pSt->Chg_item_id = pIt->Chg_id;
          pSt->Chg_item_no = pSt->Cursor;
          pSt->Sub_rtn = 0xC;
          pSt->Sub_rtn2 = 0;
          break;
        }
      } else {
        pSt->Sub_rtn = 0;
        pSt->Sub_rtn2 = 0;
        pSt->Disp_flg |= ST_DISP_NAME;
        pSt->Blink = 0;
        pSt->Blink_dir = 0;
      }
    }
    pSt->Cnt++;
    break;
  }
}

void St_com_fire_mode(ST_WORK *pSt) {
  ITEM_SLOT *pSlot;
  GAME_WORK *pG;
  uchar *pTbl;
  uchar Id;
  ushort Attr;

  pG = &G;
  pSlot = &pG->pItem->Slot[pSt->Cursor];
  Id = pSlot->Id;
  Attr = pSlot->Attr;
  if (pSlot->Attr & 0x100) {
    pSlot->Attr &= ~0x100;
    pSlot->Id = ITEM_ASSAULT_RIFLE_AUTO;
  } else {
    pSlot->Attr |= 0x100;
    pSlot->Id = ITEM_ASSAULT_RIFLE_MANUAL;
  }
  pTbl = &Item_data_tbl[pSlot->Id * 4];
  pSlot->Attr = pTbl[3] | (pSlot->Attr & 0xFF00);
  if ((Attr & 3) == 3) {
    pSlot->Attr |= 3;
  }
  if (Id == pG->pItem->Equip_id && pSt->Cursor == pG->pItem->Equip_no) {
    pG->pItem->Equip_id = pSlot->Id;
  }
  pSt->Sub_rtn = 2;
}

uchar St_com_slide(ST_WORK *pSt, ulong Type) {
  POLY_FT4 *pPrim;
  ulong i;
  ushort Attr;

  if (Type == 0) {
    pSt->Slot = G.pItem->Slot[pSt->Cursor];
    Attr = pSt->Slot.Attr;
    switch (pSt->Com_tex_step) {
    case 0:
      pPrim = (POLY_FT4 *)(WORK_TOP - 0x50000);
      pPrim = (POLY_FT4 *)((uchar *)pPrim + 0x2F94);
      if (G.Cbuf_id) {
        pPrim++;
      }
      for (i = 0; i < 3; i++) {
        pPrim->v0 += 0x10;
        pPrim->v1 += 0x10;
        pPrim->v2 += 0x10;
        pPrim->v3 += 0x10;
        pPrim += 2;
      }
      if (++pSt->Com_tex_cnt >= 4) {
        pSt->Com_tex_step++;
        pSt->Com_tex_cnt = 0;
      }
    }
    switch (pSt->Com_slide_step) {
    case 0:
      if (pSt->Com_slide_cnt >= 0 && pSt->Com_slide_cnt < 3) {
        pSt->Pos[3].X -= 24;
      }
      if (pSt->Com_slide_cnt >= 1 && pSt->Com_slide_cnt < 4) {
        pSt->Pos[4].X -= 24;
      }
      if (pSt->Com_slide_cnt >= 2 && pSt->Com_slide_cnt < 5) {
        pSt->Pos[5].X -= 24;
      }
      if (pSt->Com_slide_cnt >= 3 && pSt->Com_slide_cnt < 6) {
        pSt->Pos[6].X -= 24;
      }
      if (Attr & 0x10) {
        if (pSt->Com_slide_cnt >= 4 && pSt->Com_slide_cnt < 7) {
          pSt->Pos[7].X -= 24;
        }
        if (++pSt->Com_slide_cnt >= 8) {
          pSt->Com_tex_step = 0;
          pSt->Com_slide_step = 0;
          pSt->Com_tex_cnt = 0;
          pSt->Com_slide_cnt = 0;
          return 1;
        }
      } else if (++pSt->Com_slide_cnt >= 7) {
        pSt->Com_tex_step = 0;
        pSt->Com_slide_step = 0;
        pSt->Com_tex_cnt = 0;
        pSt->Com_slide_cnt = 0;
        return 1;
      }
    }
    return 0;
  }
  Attr = pSt->Slot.Attr;
  switch (pSt->Com_tex_step) {
  case 0:
    if (++pSt->Com_tex_cnt >= 4) {
      pSt->Com_tex_step++;
      pSt->Com_tex_cnt = 0;
    }
    break;
  case 1:
    pPrim = (POLY_FT4 *)(WORK_TOP - 0x50000);
    pPrim = (POLY_FT4 *)((uchar *)pPrim + 0x2F94);
    if (G.Cbuf_id) {
      pPrim++;
    }
    for (i = 0; i < 3; i++) {
      pPrim->v0 -= 0x10;
      pPrim->v1 -= 0x10;
      pPrim->v2 -= 0x10;
      pPrim->v3 -= 0x10;
      pPrim += 2;
    }
    if (++pSt->Com_tex_cnt >= 4) {
      pSt->Com_tex_step = 0;
      pSt->Com_slide_step = 0;
      pSt->Com_tex_cnt = 0;
      pSt->Com_slide_cnt = 0;
      return 1;
    }
    break;
  }
  switch (pSt->Com_slide_step) {
  case 0:
    if (pSt->Com_slide_cnt >= 0 && pSt->Com_slide_cnt < 3) {
      pSt->Pos[4].X += 24;
    }
    if (pSt->Com_slide_cnt >= 1 && pSt->Com_slide_cnt < 4) {
      pSt->Pos[5].X += 24;
    }
    if (pSt->Com_slide_cnt >= 2 && pSt->Com_slide_cnt < 5) {
      pSt->Pos[6].X += 24;
    }
    if (Attr & 0x10) {
      if (pSt->Com_slide_cnt >= 3 && pSt->Com_slide_cnt < 6) {
        pSt->Pos[7].X += 24;
      }
      if (pSt->Com_slide_cnt >= 4 && pSt->Com_slide_cnt < 7) {
        pSt->Pos[3].X += 24;
      }
      if (++pSt->Com_slide_cnt >= 8) {
        pSt->Com_slide_step++;
      }
    } else {
      if (pSt->Com_slide_cnt >= 3 && pSt->Com_slide_cnt < 6) {
        pSt->Pos[3].X += 24;
      }
      if (++pSt->Com_slide_cnt >= 6) {
        pSt->Com_slide_step++;
      }
    }
  }
  return 0;
}

void St_item_pack(ST_WORK *pSt) {
  uchar No;

  if (pSt->Cnt == 0) {
    No = pSt->Sub_rtn2;
    if (pSt->Sub_rtn2 >= G.pItem->Num - 1) {
      pSt->Sub_rtn = 3;
      return;
    }
    G.pItem->Slot[No].Id = G.pItem->Slot[No + 1].Id;
    G.pItem->Slot[No].Num = G.pItem->Slot[No + 1].Num;
    G.pItem->Slot[No].Attr = G.pItem->Slot[No + 1].Attr;
    G.pItem->Slot[No + 1].Id = 0;
    G.pItem->Slot[No + 1].Num = 0;
    G.pItem->Slot[No + 1].Attr = 0;
    St_item_chng(No, No + 1);
    if (G.pItem->Equip_no == No + 1) {
      G.pItem->Equip_no--;
      G.pItem->Equip_id = G.pItem->Slot[G.pItem->Equip_no].Id;
    }
    if (pSt->Cursor == No + 1) {
      pSt->Cursor--;
      pSt->Pos[12].X = (pSt->Cursor & 1) * 0x28;
      pSt->Pos[12].Y = (pSt->Cursor >> 1) * 0x1E;
    }
    pSt->Sub_rtn2++;
    if (G.pItem->Slot[No + 2].Id == 0) {
      pSt->Sub_rtn = 3;
    }
    pSt->Cnt = 2;
  }
  pSt->Cnt--;
}

void St_get_item(ST_WORK *pSt) {
  ushort *pData;
  ITEM_SLOT *pSlot;
  char No;
  uchar *pTbl;
  uchar Id;
  uchar Obj;
  uchar *p0;
  short X;
  short Y;
  uchar Zero;

  p0 = (uchar *)G.pAot_data;
  pData = (ushort *)G.pAot_dat2;
  switch (pSt->Sub_rtn2) {
  case 0:
    No = 0;
    pSt->Same_id_flg = 0;
    pTbl = &Item_data_tbl[Swap16(pData[0]) * 4];
    Id = Swap16(pData[0]);
    switch (pTbl[0]) {
    case ITEM_TYPE_HEAL:
      if (Id != ITEM_FIRST_AID_SPRAY) {
        break;
      }
      Id = ITEM_FIRST_AID_BOX;
    case ITEM_TYPE_AMMO:
    case ITEM_TYPE_KEY:
    case ITEM_TYPE_TOOL:
      while (1) {
        No = Search_item_id(Id, No);
        if (No == -1) {
          break;
        }
        pSlot = &G.pItem->Slot[No];
        pTbl = &Item_data_tbl[pSlot->Id * 4];
        if (pTbl[1] >= pSlot->Num + Swap16(pData[1])) {
          pSt->Same_id_work_no = No;
          pSt->Same_id_flg = 1;
          Moji.Mess_item = Swap16(pData[0]);
          Mess_set(0, MESA_SRC_SUB | 0x400, 0, 0);
          pSt->Sub_rtn2 = 2;
          break;
        }
        No++;
      }
      break;
    }
    if (pSt->Same_id_flg == 0) {
      No = Search_item_id(0, 0);
      if (No == -1) {
        Mess_set(0, MESA_SRC_SUB, (uchar *)(1), 0);
        pSt->Sub_rtn2 = 1;
        break;
      }
      pSt->Same_id_work_no = No;
      if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO) && (Swap16(pData[0]) & 0xFF) == ITEM_MINE_THROWER) {
        Moji.Mess_item = ITEM_MINE_THROWER_E;
      } else {
        Moji.Mess_item = Swap16(pData[0]);
      }
      Mess_set(0, MESA_SRC_SUB | 0x400, 0, 0);
      pSt->Sub_rtn2 = 2;
    }
    break;
  case 1:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pSt->Mode++;
      Snd_se_stad(5, 0, 0, 0);
    }
    break;
  case 2:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      switch (G.Select) {
      case 0:
        Snd_se_stad(6, 0, 0, 0);
        pSt->Sub_rtn2 = 3;
        pSt->Cnt = 0;
        pSt->Pix_w = 0x38;
        pSt->Pix_h = 0x24;
        pSt->Pos[15].X = 112;
        pSt->Pos[15].Y = 124;
        X = (pSt->Same_id_work_no & 1) * 0x14 + 0xF4;
        Y = (pSt->Same_id_work_no / 2) * 30 + 81;
        pSt->Pix_dx = (X - pSt->Pos[15].X) / 10;
        pSt->Pix_dy = (Y - pSt->Pos[15].Y) / 10;
        pSt->Disp_flg |= ST_DISP_PICK_FLY;
        break;
      case 1:
        pSt->Mode++;
        Snd_se_stad(5, 0, 0, 0);
        break;
      }
    }
    break;
  case 3:
    if (pSt->Cnt < 10) {
      pSt->Pos[15].X += pSt->Pix_dx;
      pSt->Pos[15].Y += pSt->Pix_dy;
      pSt->Pix_w -= 3;
      pSt->Pix_h -= 2;
    } else {
      pSlot = &G.pItem->Slot[pSt->Same_id_work_no];
      switch (pSt->Same_id_flg) {
      case 0:
        St_item_tim_copy(pSt->Same_id_work_no, 0xFF);
        pTbl = &Item_data_tbl[Swap16(pData[0]) * 4];
        pSlot->Id = Swap16(pData[0]);
        pSlot->Num = Swap16(pData[1]);
        pSlot->Attr = pTbl[3];
        if (pSlot->Id == ITEM_ASSAULT_RIFLE_MANUAL) {
          pSlot->Attr |= 0x100;
        }
        if (Flg_ck(&G.Bonus_flg, BONUS_INF_AMMO) && pSlot->Id >= ITEM_MERCS_HANDGUN &&
            pSlot->Id < ITEM_HANDGUN_BULLETS) {
          pSlot->Attr |= 3;
          if (pSlot->Id == ITEM_MINE_THROWER) {
            pSlot->Id = ITEM_MINE_THROWER_E;
            pSlot->Attr = 7;
          }
        }
        break;
      case 1:
        G.pItem->Slot[pSt->Same_id_work_no].Num += Swap16(pData[1]);
        break;
      }
      G.Get_id = Swap16(pData[0]);
      *p0 = 0;
      Obj = Swap16(pData[3]);
      if (G.Stage_no < 2 || G.Stage_no >= 5) {
        Flg_on(G.Item_flg, Swap16(pData[2]));
      } else {
        Flg_on(G.Item_flg2, Swap16(pData[2]));
      }
      Esp_kill(0x705, (MATRIX *)G.Ob_model[Obj].M);
      Esp_kill(0x905, 0);
      if (!(Obj & 0x80)) {
        G.Ob_model[Obj].Be_flg = 0;
      }
      if (Swap16(pData[2]) >= 0xF0) {
        Zero = 0;
        G.Drop_rec[Swap16(pData[2]) - 0xF0].Flg = Zero;
      }
      Mess_set(0, MESA_SRC_SUB, (uchar *)(6), 0);
      pSt->Sub_rtn2 = 1;
      pSt->Disp_flg &= ~ST_DISP_PICK_FLY;
    }
    pSt->Cnt++;
    break;
  }
}

void St_inspect_chg(ST_WORK *pSt) {
  short X;
  short Y;
  uchar *pTbl;
  GAME_WORK *pG;
  ITEM_SLOT *pSlot;

  pG = &G;
  switch (pSt->Sub_rtn2) {
  case 0:
    pSlot = &pG->pItem->Slot[pSt->Chg_item_no];
    pTbl = &Item_data_tbl[pSt->Chg_item_id * 4];
    DPRINTF("TPAGE : %d\n", &G.Ctpage);
    DPRINTF("--- St_icon_load ---\n");
    St_icon_load(pSt->Chg_item_id);
    St_item_tim_load(0xC, pSt->Chg_item_id);
    pSt->Sub_rtn2++;
    pSt->Cnt = 0;
    Snd_se_stad(6, 0, 0, 0);
    break;
  case 1:
    if (pSt->Cnt < 12) {
      pSt->Pos[8].X += 18;
    } else {
      pSt->Sub_rtn2++;
      pSt->Disp_flg |= ST_DISP_NAME;
      pSlot = &pG->pItem->Slot[pSt->Chg_item_no];
      pTbl = &Item_data_tbl[pSt->Chg_item_id * 4];
      pSlot->Id = pSt->Chg_item_id;
    }
    pSt->Cnt++;
    break;
  case 2:
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      Snd_se_stad(6, 0, 0, 0);
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
      pSt->Pix_w = 0x38;
      pSt->Pix_h = 0x24;
      pSt->Pos[15].X = 112;
      pSt->Pos[15].Y = 124;
      X = (pSt->Chg_item_no & 1) * 0x14 + 0xF4;
      Y = (pSt->Chg_item_no / 2) * 30 + 81;
      pSt->Pix_dx = (X - pSt->Pos[15].X) / 10;
      pSt->Pix_dy = (Y - pSt->Pos[15].Y) / 10;
      pSt->Disp_flg |= ST_DISP_PICK_FLY;
      pSt->Disp_flg &= ~ST_DISP_NAME;
    }
    break;
  case 3:
    if (pSt->Cnt < 10) {
      pSt->Pos[15].X += pSt->Pix_dx;
      pSt->Pos[15].Y += pSt->Pix_dy;
      pSt->Pix_w -= 3;
      pSt->Pix_h -= 2;
      pSt->Cnt++;
    } else {
      pSlot = &pG->pItem->Slot[pSt->Chg_item_no];
      pTbl = &Item_data_tbl[pSt->Chg_item_id * 4];
      St_item_tim_copy(pSt->Chg_item_no, 0xFF);
      pSlot->Id = pSt->Chg_item_id;
      pSlot->Num = pTbl[1];
      pSlot->Attr = pTbl[3];
      pSt->Sub_rtn2++;
      pSt->Disp_flg &= ~ST_DISP_PICK_FLY;
    }
    break;
  case 4:
    if ((G.Key_trg & KEY_CONFIRM) || (G.Key_trg & KEY_CANCEL)) {
      Snd_se_stad(5, 0, 0, 0);
      pSt->Sub_rtn2++;
      pSt->Cnt = 0;
    }
    break;
  case 5:
    if (pSt->Cnt < 12) {
      pSt->Pos[8].X -= 18;
    } else {
      pSt->Sub_rtn = 0;
      pSt->Sub_rtn2 = 0;
      pSt->Disp_flg |= ST_DISP_NAME;
      pSt->Blink = 0;
      pSt->Blink_dir = 0;
    }
    pSt->Cnt++;
    break;
  }
}

void St_inspect_file(ST_WORK *pSt) {
  GAME_WORK *pG;
  ulong i;
  char No;
  ST_ITEM_TBL *pIt;

  pG = &G;
  if (pSt->Cnt < 12) {
    pSt->Pos[8].X -= 18;
    pSt->Pos[11].Y += 6;
    pSt->Pos[0].X -= 14;
    pSt->Pos[1].X += 14;
    pSt->Pos[2].X += 14;
    pSt->Pos[3].X += 14;
    pSt->Pos[4].X += 14;
    pSt->Pos[5].X += 14;
    pSt->Pos[6].X += 14;
    pSt->Pos[7].X += 14;
    pSt->Pos[12].X += 14;
    pSt->Cnt++;
  } else {
    pIt = pSt->pIt;
    pSt->F_sel_book = pIt->File_no;
    No = St_file_id_tbl[pSt->F_sel_book];
    pSt->Disp_flg &= ~ST_DISP_BOOK_CURSOR;
    pSt->Disp_flg &= ~ST_DISP_BOOK_PREV;
    pSt->Disp_flg &= ~ST_DISP_BOOK_NEXT;
    pSt->Disp_flg |= ST_DISP_BOOKS;
    pSt->F_book = No;
    pSt->F_page = 0;
    pSt->F_sel_page = pIt->File_no / 15;
    pSt->Mode = 7;
    pSt->Sub_rtn = 0;
    pSt->Sub_rtn2 = 0;
    pSt->Cnt = 0;
    pSt->Pos[24].X = -216;
    pSt->Pos[14].X = -216;
    pSt->Pos[14].Y = 0;
    pSt->Pos[14].X += (pSt->F_sel_book % 5) * 32;
    pSt->Pos[14].Y += ((pSt->F_sel_book % 15) / 5) * 32;
    if (pSt->F_sel_page) {
      pSt->Pos[14].X += 32;
    }
    Sort_item(pSt->Cursor);
    Flg_on(G.File_flg, pIt->Chg_id - 0x85);
    for (i = 0; i < 0x1E; i++) {
      if (pSt->F_book == St_file_id_tbl[i]) {
        break;
      }
    }
    if (G.File_cnt == i) {
      G.File_cnt++;
    }
    St_item_tim_copy(pSt->Cursor, 0xB);
    for (No = pSt->Cursor; No < 9; No++) {
      St_item_chng(No, No + 1);
    }
    pSt->Cursor = -2;
  }
}

void St_item_exit(ST_WORK *pSt) {
  pSt->Mode = 0xD;
  pSt->Sub_rtn = 0;
}

/* The combine table entry for items Id0 and Id1, in either order, or -1. */
ST_MIX_TBL *St_mix_search(ST_WORK *pSt, uchar Id0, uchar Id1) {
  ST_MIX_TBL *pTbl;

  for (pTbl = (ST_MIX_TBL *)St_mix_tbl; pTbl->Id0 != 0xFF; pTbl++) {
    if (pTbl->Id0 == Id0 && pTbl->Id1 == Id1) {
      return pTbl;
    }
    if (pTbl->Id0 == Id1 && pTbl->Id1 == Id0) {
      return pTbl;
    }
  }
  return (ST_MIX_TBL *)-1;
}

ST_ITEM_TBL *St_inspect_search(ST_WORK *pSt, uchar Id) {
  ST_ITEM_TBL *pTbl;

  for (pTbl = (ST_ITEM_TBL *)St_inspect_tbl; pTbl->Id != 0xFF; pTbl++) {
    if (pTbl->Id == Id) {
      return pTbl;
    }
  }
  return (ST_ITEM_TBL *)-1;
}

/* Load item tim No from itemi.pix and send it to the texture memory. */
void St_item_tim_load(long a, uchar No) {
  ST_WORK *pSt;
  ST_RECT Rect;

  pSt = &St;
  File_load_part("bio19/data/etc/itemi.pix", pSt->pBuf + 0x14, No << 11, 0x800);
  Rect.X = 0;
  Rect.Y = 0;
  Rect.W = 0x14;
  Rect.H = 0x20;
  ((ulong *)pSt->pBuf)[0] = 0x10000000;
  ((ulong *)pSt->pBuf)[1] = 0x1000000;
  ((ulong *)pSt->pBuf)[2] = Swap32(0x50C);
  ((ulong *)pSt->pBuf)[3] = Swap32(Rect.X | (Rect.Y << 16));
  ((ulong *)pSt->pBuf)[4] = Swap32(0x200014);
  Gxt_vram_load_pos((long)pSt->pBuf, 0, 0, Rect.X, Rect.Y, 0, 1, 0x7900);
}

/* Load item tim No from itemi.pix into the buffer. */
void St_item_pix_load(uchar No) {
  ST_WORK *pSt;

  pSt = &St;
  File_load_part("bio19/data/etc/itemi.pix", pSt->pBuf + 0x14, No << 11, 0x800);
}

/* Send tim No of the item sheet in the buffer to the texture memory. */
void St_item_pix_set(uchar No) {
  ST_WORK *pSt;
  ST_RECT Rect;

  pSt = &St;
  Rect.X = 0;
  Rect.Y = 0;
  Rect.W = 0x14;
  Rect.H = 0x20;
  ((ulong *)pSt->pBuf)[0] = 0x10000000;
  ((ulong *)pSt->pBuf)[1] = 0x1000000;
  ((ulong *)pSt->pBuf)[2] = Swap32(0x50C);
  ((ulong *)pSt->pBuf)[3] = Swap32(Rect.X | (Rect.Y << 16));
  ((ulong *)pSt->pBuf)[4] = Swap32(0x200014);
  Gxt_vram_load_pos((long)pSt->pBuf, 0, 0, Rect.X, Rect.Y, 0, 1, 0x7900);
  Rect.H = 0x1E;
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
}

/* Unpack tim Page of the packed file at Base into pBuf and send it, then copy it to the place of item tim No. */
void St_item_sld_set(uchar No, uchar Page, long Base, uchar *pBuf) {
  ST_WORK *pSt;
  uchar *pSrc;
  ST_RECT Rect;

  pSt = &St;
  pSrc = (uchar *)(Base + St_sld_ofs_tbl[Page]);
  Melt(pSrc, pBuf + 0x14);
  Rect.X = 0;
  Rect.Y = 0;
  Rect.W = 0x14;
  Rect.H = 0x20;
  ((ulong *)pBuf)[0] = 0x10000000;
  ((ulong *)pBuf)[1] = 0x1000000;
  ((ulong *)pBuf)[2] = Swap32(0x50C);
  ((ulong *)pBuf)[3] = Swap32(Rect.X | (Rect.Y << 16));
  ((ulong *)pBuf)[4] = Swap32(0x200014);
  Gxt_vram_load_pos((long)pBuf, 0, 0, Rect.X, Rect.Y, 0, 1, 0x7900);
  Rect.H = 0x1E;
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
}

void St_box_sld_set(uchar No, uchar Page, long Base, uchar *pBuf) {
  ST_WORK *pSt;
  uchar *pSrc;
  ulong Tmp[2];
  ST_RECT Rect;

  pSt = &St;
  pSrc = (uchar *)(Base + St_sld_ofs_tbl[Page]);
  DPRINTF("id : %x adr : %x\n", Page, &pBuf);
  Melt(pSrc, pBuf + 0x14);
  Rect.X = 0;
  Rect.Y = 0;
  Rect.W = 0x14;
  Rect.H = 0x20;
  DPRINTF("xy : %d %d\n", Rect.X, Rect.Y);
  DPRINTF("wh : %d %d\n", Rect.W, Rect.H);
  ((ulong *)pBuf)[0] = 0x10000000;
  ((ulong *)pBuf)[1] = 0x1000000;
  ((ulong *)pBuf)[2] = Swap32(0x50C);
  ((ulong *)pBuf)[3] = Swap32(Rect.X | (Rect.Y << 16));
  ((ulong *)pBuf)[4] = Swap32(0x200014);
  Gxt_vram_load_pos((long)pBuf, (long)Tmp, 0, Rect.X, Rect.Y, 0, 1, 0x7900);
  Rect.H = 0x1E;
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_box_pic_pos_tbl[No % 8][0], St_box_pic_pos_tbl[No % 8][1]);
}

/* Load page No of itemg.pix as texture 0x12. */
void St_icon_load(uchar No) {
  ST_WORK *pSt;

  pSt = &St;
  File_load_part("bio19/data/etc/itemg.pix", pSt->pBuf, No * 0x2800, 0x2800);
  *(ushort *)&G.Ctpage = Swap16(0x817);
  DPRINTF("G.Cclut : %x\n", &G.Ctpage);
  DPRINTF("--- St_icon_load ---\n");
  if (Tera_tex_load(0x12, pSt->pBuf, 1, (G.Cclut + 0x1E0) << 6 | 0x8000) == 0) {
    DEBUG_NOP();
  }
  Mapping_tim(pSt->pBuf);
  (&St)->Pic_clut = 8;
}

void St_item_chng(uchar No, uchar Id) {
  ST_WORK *pSt;
  ST_RECT Rect;
  ST_RECT Rect0;

  pSt = &St;
  Rect.X = St_item_pic_pos_tbl[No][0];
  Rect.Y = St_item_pic_pos_tbl[No][1];
  Rect.W = 0x14;
  Rect.H = 0x1E;
  Gxt_vram_copy2((GXT_RECT *)&Rect, 0, 0);
  DrawSync(0);
  DPRINTF("store : %d %d\n", Rect.X, Rect.Y);
  Rect.X = St_item_pic_pos_tbl[Id][0];
  Rect.Y = St_item_pic_pos_tbl[Id][1];
  DPRINTF("Move %d %d -> %d %d\n", Rect.X, Rect.Y, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
  DrawSync(0);
  Rect.X = St_item_pic_pos_tbl[Id][0];
  Rect.Y = St_item_pic_pos_tbl[Id][1];
  Rect0.X = 0;
  Rect0.Y = 0;
  Rect0.W = 0x14;
  Rect0.H = 0x1E;
  DPRINTF("load : %d %d\n", Rect.X, Rect.Y);
  Gxt_vram_copy2((GXT_RECT *)&Rect0, Rect.X, Rect.Y);
  DrawSync(0);
}

/* Copy the item tim Id (0xFF: the empty one) to the place of item tim No. */
void St_item_tim_copy(uchar No, uchar Id) {
  ST_RECT Rect;

  if (Id == 0xFF) {
    Rect.X = 0;
    Rect.Y = 0;
  } else {
    Rect.X = St_item_pic_pos_tbl[Id][0];
    Rect.Y = St_item_pic_pos_tbl[Id][1];
  }
  Rect.W = 0x14;
  Rect.H = 0x1E;
  St_item_pic_pos_tbl[No];
  St_item_pic_pos_tbl[No];
  Gxt_vram_copy2((GXT_RECT *)&Rect, St_item_pic_pos_tbl[No][0], St_item_pic_pos_tbl[No][1]);
  DrawSync(0);
}

#define ST_BUF(o) (WORK_TOP - 0x50000 + (o))

void St_item_spr_init(ST_WORK *pSt) {
  void St_init_disp_ECG();
  uchar Tp;
  ulong i;
  uchar Page;

  for (i = 0; i < 8; i++) {
    Tp = 0x1B;
    SetDrawTPage((DR_TPAGE *)pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  }
  for (i = 8; i < 16; i++) {
    Tp = 0x1A;
    SetDrawTPage((DR_TPAGE *)pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  }
  for (i = 16; i < 24; i++) {
    Tp = 0x1A;
    SetDrawTPage((DR_TPAGE *)pSt->Dm[0][i], 0, 0, GetTPage(0, 1, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)pSt->Dm[1][i], 0, 0, GetTPage(0, 1, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  }
  for (i = 24; i < 32; i++) {
    Tp = 0x17;
    SetDrawTPage((DR_TPAGE *)pSt->Dm[0][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)pSt->Dm[1][i], 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  }
  for (i = 32; i < 40; i++) {
    Tp = 0x17;
    SetDrawTPage((DR_TPAGE *)pSt->Dm[0][i], 0, 0, GetTPage(0, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
    SetDrawTPage((DR_TPAGE *)pSt->Dm[1][i], 0, 0, GetTPage(0, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  }
  Page = pSt->Frame_clut;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x9EC), St_face_cond_tbl, Page << 8 | 0x2);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xBA4), St_item_frame_tbl, Page << 8 | 0x5);
  switch (PL->Id) {
  case PL_CARLOS:
  case PL_MIKHAIL:
  case PL_NICHOLAI:
    St_init_sprt(pSt, (SPRT *)ST_BUF(0xC6C), St_item_plate_ubcs_tbl, Page << 8 | 0x7);
    break;
  default:
    St_init_sprt(pSt, (SPRT *)ST_BUF(0xC6C), St_item_plate_rpd_tbl, Page << 8 | 0x7);
    break;
  }
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1464), St_com_wep_tbl, Page << 8 | 0x4);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1504), St_com_tbl, Page << 8 | 0x4);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x15A4), St_com_btn0_tbl, Page << 8 | 0x1);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x15CC), St_com_btn1_tbl, Page << 8 | 0x1);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x15F4), St_com_btn2_tbl, Page << 8 | 0x1);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x161C), St_com_btn3_tbl, Page << 8 | 0x1);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x2594), St_check_frame_tbl, Page << 8 | 0x8 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x2814), St_file_frame_tbl, Page << 8 | 0x8 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x2A94), St_file_mess_frame_tbl, Page << 8 | 0x8 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x2D14), St_mess_frame_tbl, Page << 8 | 0x8 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x2F94), St_item_bar_tbl, Page << 8 | 0x3 | 0x4000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3084), St_file_btn_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x31C4), St_map_btn_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3304), St_exit_btn_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3494), St_com_sel0_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x35D4), St_com_sel1_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3714), St_com_sel2_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3854), St_com_sel3_tbl, Page << 8 | 0x4 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3994), St_check_fill_tbl, Page << 8 | 0x1 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x39E4), lbl_802187DC, Page << 8 | 0x1 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3A34), St_file_mess_bg_tbl, Page << 8 | 0x1 | 0x7000000);
  St_init_ft4(pSt, (POLY_FT4 *)ST_BUF(0x3A84), St_mess_bg_tbl, Page << 8 | 0x1 | 0x7000000);
  St_init_tile(pSt, (struct ST_SPRT *)ST_BUF(0x3ED4), (struct ST_SPRT_POS *)St_item_plate_fill_tbl, 1);
  St_init_tile(pSt, (struct ST_SPRT *)ST_BUF(0x3EF4), (struct ST_SPRT_POS *)St_file_mask_tbl, 2);
  Page = pSt->Item_clut;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xD84), St_item_list_tbl, Page << 8 | 0x3);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xE4C), St_equip_frame_tbl, Page << 8 | 0x1);
  Page = pSt->Face_clut;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xA3C), St_face_pl_tbl, Page << 8 | 0x1);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xA64), St_face_carlos_tbl, (uchar)(Page + 1) << 8 | 0x1);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xA8C), lbl_80218164, (uchar)(Page + 2) << 8 | 0x1);
  Page = pSt->Num_clut + 2;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1414), St_item_cursor2_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x2544), St_file_arrow_l_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x251C), St_file_arrow_r_tbl, Page << 8 | 0x1 | 0x10000);
  Page = pSt->Num_clut + 3;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x13EC), St_item_cursor_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x143C), St_file_cursor_tbl, Page << 8 | 0x1 | 0x10000);
  Page = pSt->Num_clut + 0;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xE74), St_menu_name_tbl, Page << 8 | 0x3 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1644), St_com_equip_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x166C), St_com_use_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1694), St_com_combine_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x16BC), St_com_pieces_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x16E4), St_com_check_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x170C), St_com_auto_tbl, Page << 8 | 0x1 | 0x10000);
  St_init_sprt(pSt, (SPRT *)ST_BUF(0x1734), St_com_manual_tbl, Page << 8 | 0x1 | 0x10000);
  Page = pSt->Num_clut + 1;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xAB4), St_cond_tbl, Page << 8 | 0x6 | 0x10000);
  Page = pSt->Pic_clut;
  St_init_sprt(pSt, (SPRT *)ST_BUF(0xDFC), St_check_pic_tbl, Page << 8 | 0x2);
  St_init_disp_ECG(pSt);
}

void St_disp_item(ST_WORK *pSt) {
  SPRT *pP;
  ITEM_SLOT *pSlot;
  ST_SPRT_POS2 *pTbl;
  SPRT *pP2;
  ulong k;
  ulong i;
  GAME_WORK *pG;
  uchar *pName;
  ushort x;
  ushort y;
  uchar a;
  uchar b;
  uchar Id;

  pG = &G;
  k = 8;
  pP = (SPRT *)ST_BUF(0x13EC);
  if (pSt->Sub_rtn == 0) {
    if (G.Cbuf_id) {
      pP++;
    }
    setRGB0(pP, pSt->Blink + 0x40, pSt->Blink + 0x40, pSt->Blink + 0x40);
  } else {
    setRGB0(pP, 128, 128, 128);
    setRGB0(&pP[1], 128, 128, 128);
  }
  pP = (SPRT *)ST_BUF(0x1414);
  if (pSt->Sub_rtn == 7 && pSt->Sub_rtn2 == 1) {
    if (G.Cbuf_id) {
      pP++;
    }
    setRGB0(pP, pSt->Blink + 0x40, pSt->Blink + 0x40, pSt->Blink + 0x40);
  } else {
    setRGB0(pP, 128, 128, 128);
    setRGB0(&pP[1], 128, 128, 128);
  }
  pP = (SPRT *)ST_BUF(0x143C);
  if (pSt->Sub_rtn == 5 && pSt->Sub_rtn2 == 3) {
    if (G.Cbuf_id) {
      pP++;
    }
    setRGB0(pP, pSt->Blink + 0x40, pSt->Blink + 0x40, pSt->Blink + 0x40);
  } else {
    setRGB0(pP, 128, 128, 128);
    setRGB0(&pP[1], 128, 128, 128);
  }
  pSlot = &G.pItem->Slot[pSt->Cursor];
  pName = &Item_data_tbl[pSlot->Id * 4];
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x9EC), St_face_cond_tbl, 0x30002);
  switch (G.Item_list_no) {
  case 0:
    St_sprt_set(pSt, (SPRT *)ST_BUF(0xA3C), St_face_pl_tbl, (uchar)(k + 4) << 16 | 1);
    break;
  case 1:
    St_sprt_set(pSt, (SPRT *)ST_BUF(0xA64), St_face_carlos_tbl, (uchar)(k + 4) << 16 | 1);
    break;
  case 2:
    St_sprt_set(pSt, (SPRT *)ST_BUF(0xA8C), lbl_80218164, (uchar)(k + 4) << 16 | 1);
    break;
  }
  pTbl = &St_cond_tbl[pSt->Condition];
  pP = (SPRT *)((uchar *)(WORK_TOP - 0x50000) + pSt->Condition * 2 * 0x14);
  pP = (SPRT *)((uchar *)pP + 0xAB4);
  St_sprt_set(pSt, pP, pTbl, (uchar)(k * 2 + 2) << 16 | 1);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0xBA4), St_item_frame_tbl, 0x30105);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0xD84), St_item_list_tbl, (uchar)(k + 2) << 16 | 0x103);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0xE74), St_menu_name_tbl, (uchar)(k * 2 + 2) << 16 | 0x103);
  St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x2F94), St_item_bar_tbl, 0x70103);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0xE4C), St_equip_frame_tbl, (uchar)(k + 2) << 16 | 0x101);
  St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x2594), St_check_frame_tbl, 0x70808);
  St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x3994), St_check_fill_tbl, 0x70801);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0xDFC), St_check_pic_tbl, (uchar)(k * 3 + 1) << 16 | 0x802);
  if (pSt->Disp_flg & ST_DISP_BOOKS) {
    St_tile_set(pSt, (TILE *)ST_BUF(0x3EF4), St_file_mask_tbl, 0x70902);
    St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x2814), St_file_frame_tbl, 0x70908);
    St_disp_file_icon(pSt);
    if (pSt->Disp_flg & ST_DISP_BOOK_PREV) {
      St_sprt_set(pSt, (SPRT *)ST_BUF(0x2544), St_file_arrow_l_tbl, (uchar)(k * 2 + 1) << 16 | 0x1701);
    }
    if (pSt->Disp_flg & ST_DISP_BOOK_NEXT) {
      St_sprt_set(pSt, (SPRT *)ST_BUF(0x251C), St_file_arrow_r_tbl, (uchar)(k * 2 + 1) << 16 | 0x1601);
    }
    if (pSt->Disp_flg & ST_DISP_BOOK_CURSOR) {
      St_sprt_set(pSt, (SPRT *)ST_BUF(0x143C), St_file_cursor_tbl, (uchar)(k * 2 + 1) << 16 | 0xE01);
      Id = St_file_id_tbl[pSt->F_sel_book];
      if (G.File_cnt == 0x1E && pSt->F_sel_book == 0) {
        Id = 0x1E;
      }
      if (Flg_ck(G.File_flg, Id)) {
        Name_disp(14, 200, 0x501, Id + 0x85);
      }
    }
    St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x2A94), St_file_mess_frame_tbl, 0x70A08);
    St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x3A34), St_file_mess_bg_tbl, 0x70A01);
  }
  if (pSt->Disp_flg & ST_DISP_PICK_FLY) {
    St_disp_itp(pSt);
  }
  St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x2D14), St_mess_frame_tbl, 0x70B08);
  St_ft4_set(pSt, (POLY_FT4 *)ST_BUF(0x3A84), St_mess_bg_tbl, 0x70B01);
  if (pSt->Slot.Attr & 0x10) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x1464), St_com_wep_tbl, 0x60304);
  } else {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x1504), St_com_tbl, 0x60304);
  }
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x15A4), St_com_btn0_tbl, 0x40401);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x15CC), St_com_btn1_tbl, 0x40501);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x15F4), St_com_btn2_tbl, 0x40601);
  if (pSt->Slot.Attr & 0x10) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x161C), St_com_btn3_tbl, 0x40701);
  }
  if (pName[0] == ITEM_TYPE_WEAPON) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x1644), St_com_equip_tbl, (uchar)(k * 2 + 4) << 16 | 0x401);
  } else {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x166C), St_com_use_tbl, (uchar)(k * 2 + 4) << 16 | 0x401);
  }
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x1694), St_com_combine_tbl, (uchar)(k * 2 + 4) << 16 | 0x501);
  St_sprt_set(pSt, (SPRT *)ST_BUF(0x16E4), St_com_check_tbl, (uchar)(k * 2 + 4) << 16 | 0x601);
  if (pSt->Slot.Attr & 0x10) {
    if (pSlot->Attr & 0x100) {
      St_sprt_set(pSt, (SPRT *)ST_BUF(0x1734), St_com_manual_tbl, (uchar)(k * 2 + 4) << 16 | 0x701);
    } else {
      St_sprt_set(pSt, (SPRT *)ST_BUF(0x170C), St_com_auto_tbl, (uchar)(k * 2 + 4) << 16 | 0x701);
    }
  }
  pTbl = St_com_sel0_tbl;
  pP2 = (SPRT *)ST_BUF(0x3494);
  if (pSt->Mcursol1 == 0) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x50402);
  pTbl = St_com_sel1_tbl;
  pP2 = (SPRT *)ST_BUF(0x35D4);
  if (pSt->Mcursol1 == 1) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x50502);
  pTbl = St_com_sel2_tbl;
  pP2 = (SPRT *)ST_BUF(0x3714);
  if (pSt->Mcursol1 == 2) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x50602);
  if (pSt->Slot.Attr & 0x10) {
    pTbl = St_com_sel3_tbl;
    pP2 = (SPRT *)ST_BUF(0x3854);
    if (pSt->Mcursol1 == 3) {
      pTbl += 2;
      pP2 += 8;
    }
    St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x50702);
  }
  pP = (SPRT *)ST_BUF(0x175C);
  if (G.Cbuf_id) {
    pP++;
  }
  for (i = 0; i < G.Item_list[0][0x12A]; i++) {
    pSlot = &pG->pItem->Slot[i];
    a = pSlot->Attr & 3;
    b = pSt->Num_clut + ((pSlot->Attr & 0xC) >> 2) + 2;
    x = pSt->Pos[1].X + St_item_slot_pos_tbl[i][0];
    y = pSt->Pos[1].Y + St_item_slot_pos_tbl[i][1];
    pP = St_num_set(pP, pSlot->Num, x | y << 16, b | a << 8 | (uchar)(k * 2 + 2) << 16);
  }
  i = pG->pItem->Equip_no;
  if (i != 0xFF) {
    pSlot = &pG->pItem->Slot[i];
    a = pSlot->Attr & 3;
    b = pSt->Num_clut + ((pSlot->Attr & 0xC) >> 2) + 2;
    x = St_item_slot_pos_tbl[10][0] + pSt->Pos[1].X;
    y = St_item_slot_pos_tbl[10][1] + pSt->Pos[1].Y;
    pP = St_num_set(pP, pSlot->Num, x | y << 16, b | a << 8 | (uchar)(k * 2 + 2) << 16);
  }
  pTbl = St_file_btn_tbl;
  pP2 = (SPRT *)ST_BUF(0x3084);
  if (pSt->Cursor == -2) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x40102);
  pTbl = St_map_btn_tbl;
  pP2 = (SPRT *)ST_BUF(0x31C4);
  if (pSt->Cursor == -1) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x40102);
  pTbl = St_exit_btn_tbl;
  pP2 = (SPRT *)ST_BUF(0x3304);
  if (pSt->Cursor <= -3) {
    pTbl += 2;
    pP2 += 8;
  }
  St_ft4_set(pSt, (POLY_FT4 *)pP2, pTbl, 0x40102);
  if ((pSt->Disp_flg & ST_DISP_CURSOR) && pSt->Cursor >= 0) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x13EC), St_item_cursor_tbl, (uchar)(k * 2 + 1) << 16 | 0xC01);
  }
  pSlot = &G.pItem->Slot[pSt->Cursor];
  pName = &Item_data_tbl[pSlot->Id * 4];
  if (pSt->Disp_flg & ST_DISP_MIX_CURSOR) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0x1414), St_item_cursor2_tbl, (uchar)(k * 2 + 1) << 16 | 0xD01);
  }
  if (G.pItem->Num == 8) {
    St_sprt_set(pSt, (SPRT *)ST_BUF(0xC6C), St_item_plate_rpd_tbl, 0x10207);
    St_tile_set(pSt, (TILE *)ST_BUF(0x3ED4), St_item_plate_fill_tbl, 0x10201);
  }
  if (pSt->Disp_flg & ST_DISP_NAME) {
    if (pSt->Disp_flg & ST_DISP_MIX_CURSOR) {
      pSlot = &G.pItem->Slot[pSt->Cursor_old];
      pName = &Item_data_tbl[pSlot->Id * 4];
      if (pSt->Cursor_old >= 0) {
        Name_disp(14, 173, 0x501, pSlot->Id);
      }
    } else {
      pSlot = &G.pItem->Slot[pSt->Cursor];
      pName = &Item_data_tbl[pSlot->Id * 4];
      if (pSt->Cursor >= 0) {
        Name_disp(14, 173, 0x501, pSlot->Id);
      }
    }
  }
  St_disp_ECG(pSt);
}

long St_disp_itp(ST_WORK *pSt) {
  POLY_FT4 *pPrim;
  long X;
  long Y;
  long W;
  long H;
  long Tp;
  long U;
  char Flg;

  pPrim = (POLY_FT4 *)(WORK_TOP - 0x50000);
  pPrim = (POLY_FT4 *)((uchar *)pPrim + 0x3444);
  if (G.Cbuf_id) {
    pPrim++;
  }
  Tp = 0x17;
  Flg = 1;
  memset(pPrim, 0, sizeof(POLY_FT4));
  setRGB0(pPrim, 128, 128, 128);
  pPrim->u0 = 0;
  pPrim->v0 = 0;
  pPrim->u1 = 112;
  pPrim->v1 = 0;
  pPrim->u2 = 0;
  pPrim->v2 = 72;
  pPrim->u3 = 112;
  pPrim->v3 = 72;
  pPrim->tpage = GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4);
  pPrim->clut = (pSt->Pic_clut + 0x1E0) << 6;
  X = (short)(pSt->Pos[15].X + pSt->Pos[8].X);
  Y = (short)(pSt->Pos[15].Y + pSt->Pos[8].Y);
  W = pSt->Pix_w;
  H = pSt->Pix_h;
  pPrim->x0 = X - W;
  pPrim->y0 = Y - H;
  pPrim->x1 = X + W;
  pPrim->y1 = Y - H;
  pPrim->x2 = X - W;
  pPrim->y2 = Y + H;
  pPrim->x3 = X + W;
  pPrim->y3 = Y + H;
  U = 0x21;
  Tera_ft4s_set(5, 0x41 - U, pPrim, 0x12, 10.0f, pPrim->clut);
  return 0;
}

uchar Ecg_col_tbl[0x26] = {0x20, 0xFF, 0x20, 0x01, 0x08, 0x01, 0xFF, 0xFF, 0x20, 0x08, 0x08, 0x01, 0xFF, 0x80, 0x20, 0x08, 0x04, 0x01, 0xFF, 0x20, 0x20, 0x08, 0x01, 0x01, 0xFF, 0x20, 0xFF, 0x08, 0x01, 0x08, 0xFF, 0x20, 0xFF, 0x08, 0x01, 0x08, 0x00, 0x00};
void *Ecg_line_tbl[6] = {Ecg_normal_tbl, Ecg_caution0_tbl, Ecg_caution1_tbl, Ecg_danger_tbl, Ecg_poison_tbl, Ecg_poison_tbl};

void St_disp_ECG(ST_WORK *pSt) {
  LINE_F2 *pPrim;
  short i;
  uchar *pCol;
  uchar *pTbl;
  uchar Cnt;
  long Y;
  uchar j;
  uchar Type;
  ulong Pri;
  long X;
  short Ot;
  LINE_G2 l;

  pPrim = (LINE_F2 *)(WORK_TOP - 0x50000);
  pPrim = (LINE_F2 *)((uchar *)pPrim + 0x3AD4);
  j = 0;
  Type = pSt->Condition;
  pTbl = Ecg_line_tbl[Type];
  Pri = 1;
  if (pSt->Disp_flg & ST_DISP_ECG_SWEEP) {
    Cnt = 0x1C;
  } else {
    Cnt = 0x20;
  }
  if (G.Cbuf_id) {
    pPrim++;
  }
  X = pSt->Pos[j].X + 75;
  Y = pSt->Pos[j].Y + 37;
  pCol = &Ecg_col_tbl[Type * 6];
  for (i = 0; i < Cnt; pPrim += 2, i++) {
    if (pSt->Scroll + i < 0 || pSt->Scroll + i >= 0x4A) {
      continue;
    }
    setRGB0(pPrim, pCol[0] - pCol[3] * (Cnt - i - 1),
            pCol[1] - pCol[4] * (Cnt - i - 1),
            pCol[2] - pCol[5] * (Cnt - i - 1));
    pPrim->x0 = X + pSt->Scroll + i;
    pPrim->x1 = X + pSt->Scroll + i;
    if (pSt->Disp_flg & ST_DISP_ECG_SWEEP) {
      pPrim->y0 = Y + 2;
      pPrim->y1 = Y + 0x1D;
    } else {
      pPrim->y0 = Y + *(pTbl + (pSt->Scroll + i) * 2);
      pPrim->y1 = Y + *(pTbl + (pSt->Scroll + i) * 2) + *(pTbl + (pSt->Scroll + i) * 2 + 1);
    }
    memset(&l, 0, sizeof(LINE_G2));
    l.tag = 0;
    setXY0(&l, pPrim->x0 * 2, pPrim->y0 * 2);
    l.x1 = pPrim->x1 * 2;
    l.y1 = pPrim->y1 * 2;
    l.r0 = l.r1 = pPrim->r0;
    l.g0 = l.g1 = pPrim->g0;
    l.b0 = l.b1 = pPrim->b0;
    l.code = l.p1 = 2;
    Ot = (Pri >> 3) + (0x23 - (Pri & 7) * 5);
    Tera_line_set(&l, Ot, 10.0f);
  }
}

SPRT *St_num_set(SPRT *pPrim, short Num, ulong Pos, ulong Attr) {
  ST_WORK *pSt;
  char Dig[4];
  uchar i;
  ushort X;
  uchar Pri;
  ushort Y;
  uchar Clut;
  uchar Type;
  uchar Ot;

  pSt = &St;
  X = Pos;
  Y = Pos >> 16;
  Clut = Attr;
  Type = (Attr >> 8) & 0xFF;
  Pri = (Attr >> 16) & 0xFF;
  switch (Type) {
  case 0:
    return pPrim;
  case 1:
    Dig[0] = Num / 100;
    if (Dig[0] == 0) {
      Dig[0] = -1;
    }
    Num %= 100;
    Dig[1] = Num / 10;
    if (Dig[1] == 0 && Dig[0] == -1) {
      Dig[1] = -1;
    }
    Num %= 10;
    Dig[2] = Num;
    Dig[3] = -1;
    break;
  case 2:
    Dig[0] = Num / 100;
    if (Dig[0] == 0) {
      Dig[0] = -1;
    }
    Num %= 100;
    Dig[1] = Num / 10;
    if (Dig[1] == 0 && Dig[0] == -1) {
      Dig[1] = -1;
    }
    Num %= 10;
    Dig[2] = Num;
    Dig[3] = 10;
    break;
  case 3:
    Dig[0] = 11;
    Dig[1] = 12;
    Dig[2] = -1;
    Dig[3] = -1;
    break;
  }
  for (i = 0; i < 4; i++) {
    if (Dig[i] == -1) {
      continue;
    }
    memset(pPrim, 0, sizeof(SPRT));
    setRGB0(pPrim, 128, 128, 128);
    setUV0(pPrim, Dig[i] * 8 + 4, 19);
    setWH(pPrim, 8, 11);
    pPrim->clut = ((Clut + 0x1E0) << 6) | 0x13;
    setXY0(pPrim, X, Y);
    Ot = Pri / 8 + (0x23 - (Pri % 8) * 5);
    pPrim->code = 0xFF;
    Tera_sprt_set(5, 0x41 - Ot, pPrim, 10.0f, 0, 1.0f, 0x11, pPrim->clut);
    pPrim += 2;
    X += 8;
  }
  return pPrim;
}

void St_disp_file_icon(ST_WORK *pSt) {
  SPRT *pPrim;
  ulong i;
  ST_SPRT_POS2 *pTbl;
  uchar j;
  DR_TPAGE *pTp;
  long X;
  long Y;
  uchar Tp;
  uchar Abr;

  pPrim = (SPRT *)(WORK_TOP - 0x50000);
  pPrim = (SPRT *)((uchar *)pPrim + 0xEEC);
  j = 0x18;
  Abr = 0x1F;
  pTp = &pSt->File_icon_tpage[0];
  if (G.Cbuf_id) {
    pTp++;
  }
  Tp = 0x17;
  SetDrawTPage(pTp, 0, 0, GetTPage(1, 0, (Tp & 0xF) << 6, (Tp & 0x10) << 4));
  if (G.Cbuf_id) {
    pPrim++;
  }
  for (i = 0; i < 0x1E; pPrim += 2, i++) {
    pTbl = &St_file_icon_tbl[St_file_id_tbl[i]];
    memset(pPrim, 0, sizeof(SPRT));
    setRGB0(pPrim, 128, 128, 128);
    setWH(pPrim, pTbl->W, pTbl->H);
    pPrim->clut = (pSt->File_icon_clut + 0x1E0) << 6;
    if (Flg_ck(G.File_flg, St_file_id_tbl[i])) {
      setUV0(pPrim, pTbl->U, pTbl->V);
    } else {
      setUV0(pPrim, St_file_icon_tbl[31].U, St_file_icon_tbl[31].V);
    }
    if (G.File_cnt == 0x1E && i == 0) {
      setUV0(pPrim, St_file_icon_tbl[30].U, St_file_icon_tbl[30].V);
    }
    if (i < 0xF) {
      X = pSt->Pos[j].X + 16 + (i % 5) * 32;
      Y = pSt->Pos[j].Y + 88 + (i / 5) * 32;
    } else {
      X = pSt->Pos[j].X + 16 + (i % 5) * 32 + 208;
      Y = pSt->Pos[j].Y + 88 + ((i - 15) / 5) * 32;
    }
    setXY0(pPrim, X, Y);
    pPrim->code = 0xFF;
    Tera_sprt_set(5, 0x41, pPrim, 10.0f, 0, 1.0f, 0x13, pPrim->clut);
  }
}
