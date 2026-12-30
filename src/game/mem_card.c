#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "debug_print.h"
#include "game_work.h"
#include "em_work.h"
#include "pad_key.h"
#include "mc_card.h"
#include "mc_main.h"
#include "mojidisp.h"
#include "monitor.h"
#include "sys_pad.h"
#include "byteorder.h"
#include "libgte.h"
#include "main.h"
#include "misc_bgm.h"
#include "sub.h"
#include "sys_frame.h"
#include "game_data.h"
#include "mc_info.h"
#include "sys_flg.h"
#include "pad.h"
#include "heap.h"
#include "tera.h"
#include "sound.h"
#include "gx_func.h"
#include "msl_func.h"
#include "sys.h"
#include "os_func.h"
#include "moji.h"
#include "xa.h"
#include "st_work.h"
#include "item_id.h"

/* Memory card screen: save and load. */

/* Save file header copy in MC_WORK (0x21C bytes). */
typedef struct MC_HEAD {
  uchar pad0[0x208];
  ulong Flg[3];          /* 0x208 */
  uchar pad214[2];
  ushort Clear_cnt;      /* 0x216 */
  uchar Save_cnt;        /* 0x218 */
  uchar pad219[2];
  uchar Save_area;       /* 0x21B */
} MC_HEAD;

/* Card screen work (0x3148 bytes). */
typedef struct MC_WORK {
  uchar Step;            /* 0x00: Card_acc_func / Card_disp_func index */
  uchar Sub;             /* 0x01 */
  uchar Mode;            /* 0x02: 1 LOAD (SYS_CARD_LOAD, set by the title), 0 SAVE */
  uchar Vloop_bak;       /* 0x03 */
  char Cursor;           /* 0x04 */
  uchar Cursor_old;      /* 0x05 */
  uchar Cursor_bak;      /* 0x06 */
  uchar Cursor_range;    /* 0x07 */
  char Cursor_x;         /* 0x08 */
  char Cursor_x_old;     /* 0x09 */
  uchar File_sel;        /* 0x0A */
  char Rep_wait;         /* 0x0B: key repeat delay */
  uchar Cdisp;           /* 0x0C: counts the frames; the cursor shows while & 0x30 */
  uchar Wait;            /* 0x0D */
  uchar Port;            /* 0x0E */
  uchar Mess_no;         /* 0x0F */
  uchar Scrl_ofs;        /* 0x10 */
  uchar unk11;           /* 0x11 */
  uchar unk12;           /* 0x12 */
  uchar Pad_stop;        /* 0x13 */
  uchar Equip_bak;       /* 0x14: G.pItem->Equip_no saved by Card_acc_09 */
  uchar Wait_cnt;        /* 0x15: Input_wait table index while typing */
  uchar Disp_flg;        /* 0x16 */
  uchar Input_wait;      /* 0x17: countdown in Card_acc_10 */
  uchar Exit_req;        /* 0x18 */
  uchar Type_step;       /* 0x19: the typed line: 0 room name, 1 done, 2 save count shown */
  uchar Exit_ok;         /* 0x1A: saved, or "Yes" to leaving without saving: exit without asking */
  uchar Access_wait;     /* 0x1B: frames to show "Saving..." or "Loading..." before the card is used */
  ushort Key_bak;        /* 0x1C */
  ushort Key_trg_bak;    /* 0x1E */
  uchar Slot_flg[0x10];  /* 0x20 */
  uchar File_no;         /* 0x30: files found */
  uchar Probe_flg;       /* 0x31: card state of both slots */
  uchar pad32[2];
  short Probe_wait;      /* 0x34 */
  uchar pad36[2];
  long Result;           /* 0x38 */
  uchar pad3C[0x190];    /* 0x3C */
  uchar unk1CC[0x980];   /* 0x1CC */
  uchar Ent[15][0x21C];  /* 0xB4C */
  uchar Stat[15][0x6C];  /* 0x2AF0 */
  void *pBuf;            /* 0x3144: Sys_heap buffer */
} MC_WORK;

/* Card check work, allocated from the heap while Card_boot_ck runs. */
typedef struct CHK_WORK {
  long Rtn;               /* 0x00 */
  uchar pad4[4];          /* 0x04 */
  short Stat[4];          /* 0x08: per port */
  uchar pad10[8];         /* 0x10 */
  long Size[4];           /* 0x18: two per port */
  uchar pad28[0x10];      /* 0x28 */
} CHK_WORK;

/* Memory card file header, as in mc_card.h. */

char lbl_80454200[0x41];
ulong lbl_80454244[0x63];
uchar lbl_804543D0[0x16];
char Card_item_bak[0x2A];
char Mcard[0x3148];
uchar Card_room_str[0x50];
uchar Card_count_str[0x10];

short Card_mes_center(ulong no, ulong prop);
/* texture staging area in Free_work_buf, as in config.c */
#define CARD_TEX_BUF (BG_ADR)
void Mem_card_init(void);
void Mem_card(void);
long Card_file_ck(MC_WORK *mp);
void Card_access(void);
long Card_cursor_move(MC_WORK *mp);
void Cardaccess_init(MC_WORK *);
void Cardaccess_exit(MC_WORK *);
void Card_acc_00(MC_WORK *);
void Card_acc_01(MC_WORK *);
void Card_acc_02(MC_WORK *);
void Card_acc_03(MC_WORK *);
void Card_acc_04(MC_WORK *);
void Card_acc_05(MC_WORK *);
void Card_acc_06(MC_WORK *);
void Card_acc_17(MC_WORK *mp);
void Card_acc_07(MC_WORK *mp);
void Card_acc_08(MC_WORK *);
void Card_acc_19(MC_WORK *);
void Card_acc_09(MC_WORK *mp);
void Card_acc_10(MC_WORK *);
void Card_acc_11(MC_WORK *);
void Card_acc_12(MC_WORK *);
void Card_acc_13(MC_WORK *);
void Card_acc_14(MC_WORK *mp);
void Card_acc_15(MC_WORK *mp);
void Card_acc_16(MC_WORK *);
void Card_acc_18(MC_WORK *);
void Card_acc_20(MC_WORK *);
void Card_acc_21(MC_WORK *);
void Card_disp_00(MC_WORK *);
void Card_disp_04(MC_WORK *);
void Card_disp_06(MC_WORK *mp);
void Card_disp_02(MC_WORK *mp);
void Card_disp_12(MC_WORK *);
void Card_disp_13(MC_WORK *);
void Card_disp_01(MC_WORK *);
void Card_disp_03(MC_WORK *mp);
void Card_disp_16(MC_WORK *);
void Card_disp_17(MC_WORK *mp);
void Card_disp_18(MC_WORK *);
void Card_cursor_put(long x, long y);
void Card_slot_title_put(ulong flg);
long Card_load_data(void *pDst, void *pSrc, ulong size, long flg);
ulong Card_pull_ck(long port);
void Save_push(void);
void Load_pop(void);
void Card_save_set(uchar *pBuf, void *pSave, uchar No);
long Card_save_write(void *pData, long port, void *pName, void *pBuf, ulong len);
void Card_boot_ck(void);

char Card_room_name[30][15] = {
  "Warehouse     ",
  "Alley         ",
  "Hall          ",
  "Dark Room     ",
  "Shopping Dist.",
  "Chapel        ",
  "Living Room   ",
  "Park          ",
  "Hospital      ",
  "Graveyard     ",
  "Resting Room  ",
  "Monitor Room  ",
  "Parking Lot   ",
  "Machinery Room",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "",
  "Next Game     ",
  "???           ",
};
uchar Card_mess_data[1954] = {0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0xFE, 0x00, 0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0xFE, 0x00, 0x2F, 0x48, 0x4B, 0x50, 0x00, 0x1D, 0xFE, 0x00, 0x2F, 0x48, 0x4B, 0x50, 0x00, 0x1E, 0xFE, 0x00, 0x22, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00, 0x2F, 0x3D, 0x52, 0x41, 0x00, 0x4B, 0x4A, 0x00, 0x53, 0x44, 0x45, 0x3F, 0x44, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x1B, 0xFE, 0x00, 0x2F, 0x50, 0x3D, 0x4E, 0x50, 0x00, 0x43, 0x3D, 0x49, 0x41, 0x00, 0x3D, 0x4A, 0x55, 0x53, 0x3D, 0x55, 0x1B, 0xFE, 0x00, 0x28, 0x4B, 0x3D, 0x40, 0x00, 0x42, 0x4E, 0x4B, 0x49, 0x00, 0x53, 0x44, 0x45, 0x3F, 0x44, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x1B, 0xFE, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0x01, 0xFE, 0x00, 0x1F, 0x44, 0x41, 0x3F, 0x47, 0x45, 0x4A, 0x43, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00, 0x2B, 0x52, 0x41, 0x4E, 0x53, 0x4E, 0x45, 0x50, 0x41, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x1B, 0xFE, 0x00, 0x35, 0x41, 0x4F, 0xFE, 0x00, 0x2A, 0x4B, 0xFE, 0x00, 0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x22, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0xFE, 0x00, 0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0xFE, 0x00, 0x4B, 0x4E, 0x00, 0x50, 0x44, 0x41, 0x00, 0x2C, 0x2B, 0x33, 0x21, 0x2E, 0x00, 0x1E, 0x51, 0x50, 0x50, 0x4B, 0x4A, 0x01, 0xFE, 0x00, 0x30, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x18, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x4A, 0x41, 0x41, 0x40, 0x00, 0x3D, 0x50, 0x00, 0x48, 0x41, 0x3D, 0x4F, 0x50, 0xFE, 0x00, 0x20, 0x4B, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x53, 0x3D, 0x4A, 0x50, 0x00, 0x50, 0x4B, 0x00, 0x40, 0x41, 0x48, 0x41, 0x50, 0x41, 0x1B, 0xFE, 0x00, 0x28, 0x4B, 0x3D, 0x40, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00, 0x1F, 0x2B, 0x2A, 0x30, 0x25, 0x2A, 0x31, 0x21, 0xFE, 0x00, 0x1D, 0x4E, 0x41, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x4F, 0x51, 0x4E, 0x41, 0x00, 0x50, 0x4B, 0x00, 0x41, 0x54, 0x45, 0x50, 0xFE, 0x00, 0x53, 0x45, 0x50, 0x44, 0x4B, 0x51, 0x50, 0x00, 0x4F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0x1B, 0xFE, 0x00, 0x30, 0x24, 0x21, 0x00, 0x29, 0x21, 0x2E, 0x1F, 0x21, 0x2A, 0x1D, 0x2E, 0x25, 0x21, 0x2F, 0xFE, 0x00, 0x2E, 0x21, 0x2F, 0x30, 0x1D, 0x2E, 0x30, 0xFE, 0x00, 0x2F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00, 0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x50, 0x4B, 0x51, 0x3F, 0x44, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x33, 0x44, 0x45, 0x3F, 0x44, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x53, 0x45, 0x48, 0x48, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x1B, 0xFE, 0x00, 0x33, 0x44, 0x41, 0x4A, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x00, 0x50, 0x44, 0x45, 0x4F, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x18, 0xFE, 0x00, 0x4F, 0x41, 0x48, 0x41, 0x3F, 0x50, 0x00, 0x2E, 0x21, 0x2F, 0x30, 0x1D, 0x2E, 0x30, 0x00, 0x50, 0x4B, 0x00, 0x51, 0x4F, 0x41, 0x00, 0x50, 0x44, 0x41, 0xFE, 0x00, 0x45, 0x50, 0x41, 0x49, 0x4F, 0x00, 0x55, 0x4B, 0x51, 0x3A, 0x52, 0x41, 0x00, 0x4C, 0x51, 0x4E, 0x3F, 0x44, 0x3D, 0x4F, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x4A, 0x41, 0x41, 0x40, 0x4F, 0x00, 0x50, 0x4B, 0x00, 0x3E, 0x41, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x00, 0x50, 0x44, 0x41, 0x00, 0x43, 0x3D, 0x49, 0x41, 0x01, 0xFE, 0x00, 0x22, 0x3D, 0x45, 0x48, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x01, 0xFE, 0x00, 0x1D, 0x3F, 0x3F, 0x41, 0x4F, 0x4F, 0x00, 0x41, 0x4E, 0x4E, 0x4B, 0x4E, 0x01, 0xFE, 0x00, 0x30, 0x44, 0x41, 0x4E, 0x41, 0x00, 0x45, 0x4F, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x41, 0x4A, 0x4B, 0x51, 0x43, 0x44, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x4F, 0x4C, 0x3D, 0x3F, 0x41, 0xFE, 0x00, 0x2A, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x42, 0x4B, 0x51, 0x4A, 0x40, 0x01, 0xFE, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x45, 0x4F, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x45, 0x4A, 0x4F, 0x41, 0x4E, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x22, 0x3D, 0x45, 0x48, 0x00, 0x45, 0x4A, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x01, 0xFE, 0x00, 0x22, 0x3D, 0x45, 0x48, 0x00, 0x45, 0x4A, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x01, 0xFE, 0x00, 0x21, 0x2C, 0x25, 0x28, 0x2B, 0x23, 0x31, 0x21, 0xFE, 0x00, 0x4B, 0x4A, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x01, 0xFE, 0x00, 0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x4A, 0x41, 0x41, 0x40, 0x4F, 0x00, 0x50, 0x4B, 0x00, 0x3E, 0x41, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x35, 0x4B, 0x51, 0x00, 0x3F, 0x3D, 0x4A, 0x4A, 0x4B, 0x50, 0x00, 0x51, 0x4F, 0x41, 0x00, 0x50, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x01, 0xFE, 0x00, 0x2F, 0x3D, 0x52, 0x41, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x45, 0x4F, 0x00, 0x3F, 0x4B, 0x4E, 0x4E, 0x51, 0x4C, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x1D, 0x4A, 0x4B, 0x50, 0x44, 0x41, 0x4E, 0x00, 0x40, 0x41, 0x52, 0x45, 0x3F, 0x41, 0x00, 0x45, 0x4A, 0xFE, 0x00, 0x30, 0x44, 0x41, 0x4E, 0x41, 0x00, 0x45, 0x4F, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x41, 0x4A, 0x4B, 0x51, 0x43, 0x44, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x4F, 0x4C, 0x3D, 0x3F, 0x41, 0xFE, 0x00, 0x4B, 0x4A, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0xFE, 0x00, 0x29, 0x3D, 0x4A, 0x3D, 0x43, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x2F, 0x48, 0x4B, 0x50, 0x01, 0xFE, 0x00, 0x3D, 0x00, 0x4A, 0x41, 0x53, 0x00, 0x42, 0x45, 0x48, 0x41, 0x01, 0xFE, 0x00, 0x21, 0x54, 0x45, 0x4F, 0x50, 0x45, 0x4A, 0x43, 0x00, 0x42, 0x45, 0x48, 0x41, 0x4F, 0x00, 0x3F, 0x3D, 0x4A, 0x00, 0x3E, 0x41, 0x00, 0x4B, 0x52, 0x41, 0x4E, 0x53, 0x4E, 0x45, 0x50, 0x50, 0x41, 0x4A, 0x01, 0xFE, 0x00, 0x26, 0x45, 0x48, 0x48, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x33, 0x3D, 0x4E, 0x41, 0x44, 0x4B, 0x51, 0x4F, 0x41, 0xFE, 0x00, 0x1D, 0x48, 0x48, 0x41, 0x55, 0xFE, 0x00, 0x24, 0x3D, 0x48, 0x48, 0xFE, 0x00, 0x20, 0x3D, 0x4E, 0x47, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00, 0x2F, 0x44, 0x4B, 0x4C, 0x4C, 0x45, 0x4A, 0x43, 0x00, 0x20, 0x45, 0x4F, 0x50, 0x01, 0xFE, 0x00, 0x1F, 0x44, 0x3D, 0x4C, 0x41, 0x48, 0xFE, 0x00, 0x28, 0x45, 0x52, 0x45, 0x4A, 0x43, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00, 0x2C, 0x3D, 0x4E, 0x47, 0xFE, 0x00, 0x24, 0x4B, 0x4F, 0x4C, 0x45, 0x50, 0x3D, 0x48, 0xFE, 0x00, 0x23, 0x4E, 0x3D, 0x52, 0x41, 0x55, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x2E, 0x41, 0x4F, 0x50, 0x45, 0x4A, 0x43, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00, 0x29, 0x4B, 0x4A, 0x45, 0x50, 0x4B, 0x4E, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00, 0x2C, 0x3D, 0x4E, 0x47, 0x45, 0x4A, 0x43, 0x00, 0x28, 0x4B, 0x50, 0xFE, 0x00, 0x29, 0x3D, 0x3F, 0x44, 0x45, 0x4A, 0x41, 0x4E, 0x55, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE, 0x00, 0x2A, 0x41, 0x54, 0x50, 0x00, 0x23, 0x3D, 0x49, 0x41, 0xFE, 0x00, 0x1B, 0x1B, 0x1B, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x0C, 0x0C, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x38, 0x0C, 0x0C, 0x39, 0x34, 0x34, 0xFE, 0x00, 0x2A, 0x4B, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0xFE, 0x00, 0x2B, 0x50, 0x44, 0x41, 0x4E, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0xFE, 0x00, 0x1F, 0x4B, 0x4A, 0x50, 0x45, 0x4A, 0x51, 0x41, 0x00, 0x53, 0x45, 0x50, 0x44, 0x4B, 0x51, 0x50, 0x00, 0x4F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0xFE, 0x00, 0x2E, 0x41, 0x50, 0x4E, 0x55, 0xFE, 0x00, 0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x45, 0x4F, 0x00, 0x40, 0x3D, 0x49, 0x3D, 0x43, 0x41, 0x40, 0xFE, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x3F, 0x3D, 0x4A, 0x4A, 0x4B, 0x50, 0x00, 0x3E, 0x41, 0x00, 0x51, 0x4F, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0xFE, 0x00, 0x3D, 0x4E, 0x41, 0x00, 0x4E, 0x41, 0x4D, 0x51, 0x45, 0x4E, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x01, 0xFE, 0x00, 0x29, 0x3D, 0x4A, 0x3D, 0x43, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x4F, 0x00, 0x4B, 0x4A, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00, 0x4F, 0x3F, 0x4E, 0x41, 0x41, 0x4A, 0x01, 0xFE, 0x00, 0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x45, 0x4F, 0x00, 0x3F, 0x4B, 0x4E, 0x4E, 0x51, 0x4C, 0x50, 0x00, 0x3D, 0x4A, 0x40, 0xFE, 0x00, 0x4A, 0x41, 0x41, 0x40, 0x4F, 0x00, 0x50, 0x4B, 0x00, 0x3E, 0x41, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0xFE, 0x00, 0x3D, 0x4E, 0x41, 0x00, 0x4E, 0x41, 0x4D, 0x51, 0x45, 0x4E, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x00, 0x3D, 0x00, 0x4A, 0x41, 0x53, 0x00, 0x42, 0x45, 0x48, 0x41, 0x01, 0xFE, 0x00, 0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x45, 0x4F, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x41, 0x40, 0xFE, 0x00, 0x42, 0x4B, 0x4E, 0x00, 0x3D, 0x4A, 0x4B, 0x50, 0x44, 0x41, 0x4E, 0x00, 0x49, 0x3D, 0x4E, 0x47, 0x41, 0x50, 0x01, 0xFE, 0x00, 0x35, 0x4B, 0x51, 0x00, 0x53, 0x45, 0x48, 0x48, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x3E, 0x41, 0x00, 0x3D, 0x3E, 0x48, 0x41, 0x00, 0x50, 0x4B, 0xFE, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x00, 0x55, 0x4B, 0x51, 0x4E, 0x00, 0x4C, 0x4E, 0x4B, 0x43, 0x4E, 0x41, 0x4F, 0x4F, 0x01, 0xFE, 0x00};
ushort Card_mess_ofs[122] = {0x0, 0xD, 0x1A, 0x22, 0x2A, 0x3B, 0x57, 0x6B, 0x89, 0xA8, 0xC3, 0xDE, 0xE3, 0xE7, 0xF9, 0x101, 0x110, 0x126, 0x142, 0x15A, 0x168, 0x172, 0x188, 0x199, 0x1AA, 0x1B3, 0x1C0, 0x1DE, 0x1F9, 0x213, 0x22E, 0x247, 0x25F, 0x276, 0x289, 0x298, 0x2B8, 0x2CE, 0x2EC, 0x2FB, 0x30A, 0x314, 0x329, 0x33B, 0x353, 0x375, 0x38E, 0x3A1, 0x3C1, 0x3DD, 0x3F1, 0x404, 0x411, 0x435, 0x43B, 0x441, 0x447, 0x44D, 0x453, 0x459, 0x45F, 0x465, 0x46B, 0x471, 0x47C, 0x483, 0x489, 0x494, 0x4A4, 0x4AC, 0x4B9, 0x4BF, 0x4C9, 0x4D4, 0x4E2, 0x4F0, 0x4FD, 0x50D, 0x517, 0x521, 0x52B, 0x535, 0x53F, 0x549, 0x553, 0x55D, 0x567, 0x571, 0x57B, 0x585, 0x58F, 0x599, 0x5A4, 0x5A9, 0x5B1, 0x5B9, 0x5C1, 0x5C9, 0x5D1, 0x5D9, 0x5E1, 0x5E9, 0x5F1, 0x5F9, 0x601, 0x60A, 0x616, 0x62F, 0x636, 0x653, 0x668, 0x686, 0x69D, 0x6BE, 0x6C7, 0x6E8, 0x700, 0x71E, 0x740, 0x75F, 0x774, 0x78D};
MC_INFO Card_head = {
  "RESIDENTEVIL 3",
  "Survival Horror",
  "RESIDENTEVIL 3 for GameCube Ver. 0.0  (C)2002 CAPCOM",
};
char Card_file_name[0x20] = "bu?0:";
/* Wait before each typed character, in units of 2 frames */
uchar Input_wait_tbl[0x18] = {0x07, 0x06, 0x04, 0x05, 0x03, 0x04, 0x07, 0x05, 0x0A, 0x06, 0x07, 0x05,
                            0x05, 0x06, 0x04, 0x05, 0x03, 0x05, 0x06, 0x08, 0x05, 0x03, 0x04, 0x05};
MC_WORK *Mcard_p = (MC_WORK *)Mcard;
uchar Mes_ctrl_tbl[6] = {0xFE, 0xFD, 0xFB, 0xFA, 0xF9, 0xF8};
long Save_cnt_bak;
ulong Type_skip_flg;
long Card_format_err;
long Card_boot_st;

void Mem_card_init(void) {
  memset(lbl_80454200, 0, sizeof(lbl_80454200));
  strcpy(Card_file_name, "bu?0:");
  memset(lbl_80454244, 0, sizeof(lbl_80454244));
  memset(lbl_804543D0, 0, sizeof(lbl_804543D0));
  memset(Card_item_bak, 0, 0x28);
  memset(Mcard, 0, sizeof(Mcard));
  Type_skip_flg = 0;
  memset(Card_room_str, 0, sizeof(Card_room_str));
  memset(Card_count_str, 0, 0x50);
  Mcard_p = (MC_WORK *)Mcard;
}

void Mem_card(void) {
  DPRINTF("--- Mem_card ---\n");
  if (Task_status(0) == 1) {
    Task_suspend(0);
    Card_access();
    Task_signal(0);
    Task_exit();
  }
}

char Card_name_base[] = "RESIDENTEVIL3 -";
void (*Card_acc_func[22])() = {Card_acc_00, Card_acc_01, Card_acc_02, Card_acc_03, Card_acc_04, Card_acc_05, Card_acc_06, Card_acc_07, Card_acc_08, Card_acc_09, Card_acc_10, Card_acc_11, Card_acc_12, Card_acc_13, Card_acc_14, Card_acc_15, Card_acc_16, Card_acc_17, Card_acc_18, Card_acc_19, Card_acc_20, Card_acc_21};
void (*Card_disp_func[22])() = {Card_disp_00, Card_disp_01, Card_disp_02, Card_disp_03, Card_disp_04, Card_disp_04, Card_disp_06, Card_disp_06, Card_disp_06, Card_disp_06, Card_disp_06, Card_disp_06, Card_disp_12, Card_disp_13, Card_disp_06, Card_disp_06, Card_disp_16, Card_disp_17, Card_disp_18, Card_disp_06, Card_disp_12, Card_disp_06};

long Card_file_ck(MC_WORK *mp) {
  long No;
  long v;
  uchar c;
  long i;
  uchar *pStat;
  long n;
  uchar *pDst;
  char *p;
  long ret;
  ulong sum;
  ulong sum_old;
  long hex;

  pStat = mp->Stat[mp->File_no];
  n = 2;
  p = (char *)pStat + strlen(Card_name_base);
  hex = n >> 16;
  n &= 0xFFFF;
  v = 0;
  for (i = 0; i < n; i++) {
    c = p[i];
    if (hex) {
      if (i) {
        v <<= 4;
      }
      if (c >= 'a') {
        v += c - '0';
      } else if (c >= 'A') {
        v += c - '0';
      } else if (c >= '0') {
        v += c - '0';
      }
    } else {
      if (i) {
        v *= 10;
      }
      v += c - '0';
    }
  }
  No = v;
  mp->Slot_flg[No] = mp->File_no;
  if (*(ulong *)&pStat[0x38] == -1) {
    mp->Slot_flg[No] |= 0x20;
    return 1;
  }
  Sys_work.Flg |= SYSF_NO_RESET;
  mp->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(mp->Port));
  if (mp->pBuf == 0) {
    mp->Slot_flg[No] |= 0x20;
    return 1;
    pStat = mp->Stat[mp->File_no];
  }
  if (Mc_main_open(mp->Port, (char *)pStat, 1)) {
    mp->Slot_flg[No] |= 0x20;
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  Mc_main_read((long)mp->Port, (long)mp->pBuf, 1, 0);
  if (Mc_get_error(mp->Port)) {
    mp->Slot_flg[No] |= 0x20;
    Mc_close(mp->Port);
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  while ((ret = Mc_main_read_wait((long)mp->Port, (long)mp->pBuf, 1, 0)) != 0) {
    if (ret != 0x16) {
      mp->Slot_flg[No] |= 0x20;
      Mc_close(mp->Port);
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Sys_work.Flg &= ~SYSF_NO_RESET;
      return 1;
    }
  }
  Mc_close(mp->Port);
  sum = Mc_sum(mp->pBuf, Mc_get_sector_size(mp->Port) - 4);
  sum_old = *(ulong *)((uchar *)mp->pBuf + 0x1FFC);
  if (sum != sum_old) {
    mp->Slot_flg[No] |= 0x20;
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  pDst = mp->Ent[No];
  memcpy(pDst, (uchar *)mp->pBuf + 0x1600, 0x21C);
  DCStoreRange(pDst, 0x21C);
  Sys_heap_free(&Sys_heap, mp->pBuf);
  mp->pBuf = NULL;
  Sys_work.Flg &= ~SYSF_NO_RESET;
  return 0;
}

void Card_access(void) {
  MC_WORK *mp = Mcard_p;

  Cardaccess_init(mp);
  mp->Exit_ok = 0;
  while (1) {
    Print_mode_set(0xFF, 0, 0);
    mp->unk11 = 0;
    mp->Key_bak = G.Key_trg;
    mp->Key_trg_bak = G.Padd_trg;
    Card_cursor_move(mp);
    do {
      mp->Disp_flg = 0;
      Card_acc_func[mp->Step](mp);
      if (mp->Disp_flg) {
        Card_disp_func[mp->Step](mp);
        Task_sleep(1);
      }
    } while (mp->Disp_flg);
    if (mp->Exit_req) {
      if (!(G.System_flg & SYS_ENDING) || mp->Mode || mp->Exit_ok) {
        break;
      }
      mp->Exit_req = 0;
      mp->Step = 0x10;
      mp->Cursor = mp->Cursor_old = 1;
    }
    Card_disp_func[mp->Step](mp);
    mp->unk12 = 0;
    G.Key_trg = mp->Key_bak;
    G.Padd_trg = mp->Key_trg_bak;
    Task_sleep(1);
  }
  Cardaccess_exit(mp);
}

#define MC_KEY (G.Padd)

long Card_cursor_move(MC_WORK *mp) {
  if (mp->Pad_stop) {
    return 0;
  }
  if (mp->Cursor_range == 0) {
    mp->Cdisp--;
    return 0;
  }
  if (MC_KEY & (PADD_UP | PADD_DOWN)) {
    if (G.Padd_trg & (PADD_UP | PADD_DOWN)) {
      mp->Rep_wait = 0x14;
    } else {
      if (mp->Rep_wait > 0) {
        goto wait;
      }
      mp->Rep_wait = 4;
    }
    if (MC_KEY & PADD_UP) {
      mp->Cursor--;
    }
    if (MC_KEY & PADD_DOWN) {
      mp->Cursor++;
    }
    switch (mp->Step) {
    case 6:
      if (mp->Cursor == -1) {
        if (G.Padd_trg & PADD_UP) {
          mp->Cursor = 0xE;
          mp->Scrl_ofs = 0xA;
        } else {
          mp->Cursor = 0;
          mp->Scrl_ofs = 0;
        }
      }
      if (mp->Cursor == 0xF) {
        if (G.Padd_trg & PADD_DOWN) {
          mp->Cursor = 0;
          mp->Scrl_ofs = 0;
        } else {
          mp->Cursor = 0xE;
          mp->Scrl_ofs = 0xA;
        }
      }
      if (mp->Cursor < mp->Scrl_ofs) {
        mp->Scrl_ofs--;
      }
      if (mp->Cursor > mp->Scrl_ofs + 4) {
        mp->Scrl_ofs++;
      }
      break;
    case 0x11:
      if (mp->Cursor < 0) {
        mp->Cursor = mp->Cursor_range;
      }
      if (mp->Cursor > mp->Cursor_range) {
        mp->Cursor = 0;
      }
      break;
    case 2:
      if (mp->Cursor < 0) {
        mp->Cursor = mp->Cursor_range;
      }
      if (mp->Cursor > mp->Cursor_range) {
        mp->Cursor = 0;
      }
      if (mp->Probe_flg && mp->Cursor_range) {
        if (mp->Probe_flg == 0x11) {
          mp->Cursor = 2;
        } else if (MC_KEY & PADD_UP) {
          if (mp->Probe_flg == 0x10 && mp->Cursor == 1) {
            mp->Cursor--;
          } else if (mp->Probe_flg == 1 && mp->Cursor == 0) {
            mp->Cursor = mp->Cursor_range;
          }
        } else if (MC_KEY & PADD_DOWN) {
          if (mp->Probe_flg == 0x10 && mp->Cursor == 1) {
            mp->Cursor++;
          } else if (mp->Probe_flg == 1 && mp->Cursor == 0) {
            mp->Cursor++;
          }
        }
      }
      break;
    default:
      mp->Cursor = mp->Cursor < 0 ? 0 : mp->Cursor > mp->Cursor_range ? mp->Cursor_range : mp->Cursor;
      break;
    }
    if (mp->Cursor != mp->Cursor_old) {
      G.Key_trg &= ~KEY_CONFIRM;
      G.Padd_trg &= ~PADD_START;
      mp->Cdisp = 0;
      mp->Cursor_old = mp->Cursor;
      Snd_se_stad(4, 0, 0, 0);
    }
    goto end;
  wait:
    mp->Rep_wait--;
  }
end:
  mp->Cdisp--;
  return 0;
}

void Cardaccess_init(MC_WORK *mp) {
  Mc_init(1);
  Memclr(mp, sizeof(MC_WORK));
  if (G.System_flg & SYS_CARD_LOAD) {
    mp->Mode = 1;
  } else {
    mp->Mode = 0;
  }
  mp->Vloop_bak = Main.Vloop;
  Main.Vloop = 1;
  File_load("Bio19/Data/Etc/type00.pix", CARD_TEX_BUF + 0xA00);
  *(ulong *)(CARD_TEX_BUF + 0x9EC) = 0x10000000;
  *(ulong *)(CARD_TEX_BUF + 0x9F0) = 0x2000000;
  *(ulong *)(CARD_TEX_BUF + 0x9F4) = Swap32(0x2580C);
  *(ulong *)(CARD_TEX_BUF + 0x9F8) = 0;
  *(ulong *)(CARD_TEX_BUF + 0x9FC) = Swap32(0xF00140);
  if (Tera_tex_load(0xBB, CARD_TEX_BUF + 0x9EC, 1, 0) == 0) {
    DPRINTF("failed.\n");
  }
  Main.Scrl_type = 0;
  Bg_set_mode(2, 0);
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 12);
  while (Fade_status(0)) {
    Task_sleep(1);
  }
  mp->Pad_stop = 1;
  mp->Exit_req = 0;
  mp->unk12 = 0;
  mp->Step = 0;
  mp->Sub = 0;
}

void Cardaccess_exit(MC_WORK *mp) {
  Card_format_err = 0;
  Mc_unmount(mp->Port);
  Tera_tex_clr(0xBB);
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 12);
  while (!(Fade_status(0) & 4)) {
    Task_sleep(1);
  }
  Main.Vloop = mp->Vloop_bak;
  if (!mp->Mode && !(G.System_flg & SYS_ENDING)) {
    Main.Bg_chg_flg = 2;
  }
}

void Card_acc_00(MC_WORK *mp) {
  switch (mp->Sub) {
  case 0:
    mp->Wait = 6;
    mp->Sub = 1;
  case 1:
    if (--mp->Wait == 0) {
      mp->Step = 2;
      mp->Sub = 0;
      mp->Pad_stop = 0;
      mp->Cursor = -1;
      mp->Wait_cnt = 10;
      if (Card_format_err == 2) {
        Card_format_err = 1;
      } else {
        Card_format_err = 0;
      }
    }
  }
}

void Card_acc_01(MC_WORK *mp) {
  mp->Cursor_range = 1;
  if (G.Key_trg & KEY_CONFIRM) {
    Snd_se_stad(6, 0, 0, 0);
    if (mp->Cursor == 1) {
      mp->Exit_req = 1;
    } else {
      mp->Step = 0;
      mp->Sub = 0;
      mp->Pad_stop = 1;
      mp->Cursor = 0;
    }
  } else if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
    mp->Step = 0;
    mp->Sub = 0;
    mp->Pad_stop = 1;
    mp->Cursor = 0;
  }
}

void Card_acc_02(MC_WORK *mp) {
  long State;

  State = Mc_main_probe(0);
  State |= Mc_main_probe(1) << 4;
  mp->Cursor_range = 2;
  if (mp->Probe_flg != State) {
    Card_format_err = 0;
    mp->Probe_flg = State;
    if (mp->Probe_flg == 0x11) {
      mp->Cursor = 2;
    } else if ((mp->Probe_flg & 1) == 0) {
      mp->Cursor = 0;
    } else {
      mp->Cursor = 1;
    }
    mp->Wait_cnt = 10;
  } else if (mp->Cursor == -1) {
    if (mp->Probe_flg == 0x11) {
      mp->Cursor = 2;
    } else if ((mp->Probe_flg & 1) == 0) {
      mp->Cursor = 0;
    } else {
      mp->Cursor = 1;
    }
  }
  if (mp->Wait_cnt) {
    mp->Wait_cnt--;
    return;
  }
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    mp->Wait_cnt = 10;
    Snd_se_stad(6, 0, 0, 0);
    if (mp->Cursor != 2) {
      mp->Port = mp->Cursor;
      mp->Pad_stop = 1;
      mp->Step = 4;
      mp->Probe_wait = 30;
      return;
    }
  } else {
    if (!(G.Key_trg & KEY_CANCEL)) {
      return;
    }
    Snd_se_stad(5, 0, 0, 0);
  }
  mp->Exit_req = 1;
}

void Card_acc_03(MC_WORK *mp) {
  if (mp->Mess_no == 4) {
    if (Mc_main_probe(mp->Port) == 0) {
      mp->Step = 0;
      mp->Sub = 0;
      return;
    }
  } else if (Mc_main_probe_ck(mp->Port)) {
    mp->Mess_no = 4;
  }
  mp->Cursor_range = 0;
  mp->Cursor = 0;
  if ((G.Key_trg & (KEY_CONFIRM | KEY_CANCEL)) || (G.Padd_trg & PADD_START)) {
    if (Card_format_err) {
      Card_format_err = 2;
    }
    Snd_se_stad(5, 0, 0, 0);
    mp->Step = 2;
    mp->Pad_stop = 0;
    mp->Cursor = -1;
    mp->Wait_cnt = 10;
  }
}

void Card_acc_04(MC_WORK *mp) {
  if (--mp->Probe_wait > 0 && Mc_main_probe(mp->Port)) {
    return;
  }
  if (Mc_insert_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if (mp->Result = Mc_main_mount(mp->Port)) {
    mp->Step = 3;
    switch (mp->Result) {
    case 0x2E:
      if (Card_format_err) {
        mp->Mess_no = 0xB;
      } else if (Mc_broken_ck(mp->Port)) {
        mp->Mess_no = 0x9B;
      } else {
        mp->Mess_no = 9;
      }
      break;
    case 0x44:
      mp->Mess_no = 0xCB;
      break;
    case 0x45:
      mp->Mess_no = 0xD;
      break;
    case 0x46:
    case 0x48:
      mp->Mess_no = 0xB;
      break;
    default:
      mp->Mess_no = 1;
      break;
    }
    if (mp->Mode == 0) {
      switch (mp->Result) {
      case 0x2E:
        if (Card_format_err == 0) {
          mp->Pad_stop = 0;
          mp->Step = 0xC;
          mp->Cursor = 0;
        }
        break;
      case 0x44:
        mp->Pad_stop = 0;
        mp->Step = 0x14;
        mp->Cursor = 0;
        break;
      }
    }
    DEBUG_NOP();
  } else {
    mp->Step = 5;
  }
}

void Card_acc_05(MC_WORK *mp) {
  long i;
  long j;

  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
    return;
  }
  mp->Cursor_range = 0;
  mp->Pad_stop = 0;
  mp->File_no = 0;
  for (i = 0; i < 0x10; i++) {
    mp->Slot_flg[i] = 0x80;
  }
  for (i = 0; i < 0xF; i++) {
    memset(mp->Ent[i], 0, 0x21C);
  }
  for (j = 0; j < 0x7F; j++) {
    while ((mp->Result = CARDGetStatus(mp->Port, j, (CARDStat *)mp->Stat[mp->File_no])) == -1) {
    }
    if (mp->Result == 0) {
      mp->Result = 0;
      if (strstr((char *)mp->Stat[mp->File_no], Card_name_base)) {
        mp->Result = 1;
      }
      if (mp->Result) {
        Card_file_ck(mp);
        mp->File_no++;
        if (mp->File_no >= 0xF) {
          break;
        }
      }
    }
  }
  mp->Step = 6;
  mp->Cursor = G.Save_cursor;
  if (mp->Cursor > 4) {
    mp->Scrl_ofs = mp->Cursor - 4;
  } else {
    mp->Scrl_ofs = 0;
  }
}

void Card_acc_06(MC_WORK *mp) {
  mp->Cursor_range = 0xE;
  G.Save_cursor = mp->Cursor;
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    mp->File_sel = mp->Cursor;
    Snd_se_stad(6, 0, 0, 0);
    mp->Pad_stop = 1;
    mp->Step = 7;
  } else if (G.Key_trg & KEY_CANCEL) {
    Mc_unmount(mp->Port);
    Snd_se_stad(5, 0, 0, 0);
    mp->Cdisp = 0;
    mp->Cursor = 0;
    mp->Step = 0;
    mp->Sub = 0;
    return;
  }
}

void Card_acc_17(MC_WORK *mp) {
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
    return;
  }
  if (Flg_ck(&G.Bonus_flg, BONUS_EASY)) {
    mp->Cursor_range = 3;
  } else {
    mp->Cursor_range = 4;
  }
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    Snd_se_stad(6, 0, 0, 0);
    G.System_flg &= ~SYS_CARD_LOAD;
    G.System_flg &= ~SYS_RESTART;
    switch (mp->Cursor) {
    case 0:
      if (G.Save_area == 0x1C) {
        G.System_flg |= SYS_RESTART;
      }
      break;
    case 1:
      G.System_flg |= SYS_RESTART;
      break;
    case 2:
      G.System_flg |= SYS_MERCENARIES;
      Mem_copy(Card_save.Card_head, G.Card_head, 0x908);
      Card_save.Pl_id = PL->Id;
      Card_save.Pl_pos_x = PL->Pos_x;
      Card_save.Pl_pos_y = PL->Pos_y;
      Card_save.Pl_pos_z = PL->Pos_z;
      Card_save.Pl_dir = PL->Cdir_y;
      Card_save.Pl_life = PL->Life;
      if (PL->Status_flg & ACT_POISON) {
        Card_save.Pl_poison = PL_FP(PL)->Poison_down | 0x80;
      } else {
        Card_save.Pl_poison = 0;
      }
      break;
    case 3:
      if (Flg_ck(&G.Bonus_flg, BONUS_EASY)) {
        goto back;
      }
      G.Byte_2115 = 1;
      break;
    case 4:
      goto back;
    }
    Mc_unmount(mp->Port);
    mp->Mess_no = 0;
    mp->Exit_req = 1;
  } else if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
  back:
    G.System_flg |= SYS_CARD_LOAD;
    mp->Cdisp = 0;
    mp->Cursor = mp->Cursor_old = G.Save_cursor;
    mp->Step = 6;
    mp->Sub = 0;
    return;
  }
}

void Card_acc_07(MC_WORK *mp) {
  long No;
  ulong Gold;
  ulong All;
  ulong Clear;
  ulong Icon;

  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
    return;
  }
  mp->Cursor = mp->File_sel;
  if (mp->Mode == 0) {
    Save_cnt_bak = G.Save_cnt;
    if ((G.Save_cnt < 99 || (G.System_flg & SYS_ENDING)) && !(G.System_flg & SYS_MERCENARIES)) {
      G.Save_cnt++;
    }
    No = mp->Cursor;
    sprintf((char *)Card_file_name, "%s%02d", Card_name_base, No);
    mp->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(mp->Port));
    if (mp->pBuf == 0) {
      Mc_unmount(mp->Port);
      mp->Mess_no = 5;
      mp->Step = 3;
      mp->Cursor_bak = mp->Cursor;
      if (!(G.System_flg & SYS_MERCENARIES)) {
        G.Save_cnt = Save_cnt_bak;
      }
      return;
    }
    memset(mp->pBuf, 0, Mc_get_sector_size(mp->Port));
    if (G.System_flg & SYS_ENDING) {
      Gold = All = Clear = 0;
      if (G.Bonus_flg & BONUS_BIT(BONUS_EXTRA_GAME)) {
        Gold = 1;
      }
      if ((G.Bonus_flg & BONUS_COSTUMES) == BONUS_COSTUMES) {
        All = 1;
      }
      if ((G.Bonus_flg & BONUS_SHOP) == BONUS_SHOP) {
        Clear = 1;
      }
      if (Gold == 0) {
        Icon = 0;
      } else if (All == 1 && Clear == 1) {
        Icon = 3;
      } else if (All == 1 || Clear == 1) {
        Icon = 2;
      } else {
        Icon = 1;
      }
      Mc_save_icon_load(&Card_head, Icon);
    } else {
      Mc_save_icon_load(&Card_head, 0);
    }
    Card_save_set((uchar *)lbl_80454200, G.Card_head, mp->Cursor);
    mp->Result = Mc_head_make(&Card_head, mp->pBuf, 0x1600, 0);
    Mc_tpl_free();
    if (mp->Result) {
      Mc_unmount(mp->Port);
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = 0;
      mp->Mess_no = 5;
      mp->Step = 3;
      mp->Cursor_bak = mp->Cursor;
      if (!(G.System_flg & SYS_MERCENARIES)) {
        G.Save_cnt = Save_cnt_bak;
      }
      return;
    }
    if (mp->Slot_flg[mp->Cursor] < 0xF || (mp->Slot_flg[mp->Cursor] & 0x20)) {
      mp->Cursor_bak = mp->Cursor;
      mp->Cursor = mp->Cursor_old = 1;
      mp->Pad_stop = 0;
      mp->Step = 0xF;
      return;
    }
    Mc_space_ck(mp->Port, 1);
    if (Mc_get_error(mp->Port)) {
      switch (Mc_get_error(mp->Port)) {
      case 0x11:
      case 0x12:
        if (mp->File_no) {
          mp->Mess_no = 0xFE;
        } else {
          mp->Mess_no = 0x2E;
        }
        break;
      case 1:
        if (Mc_broken_ck(mp->Port)) {
          mp->Mess_no = 0xB;
        } else {
          mp->Mess_no = 1;
        }
        break;
      }
      Mc_unmount(mp->Port);
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = 0;
      mp->Step = 3;
      mp->Cursor_bak = mp->Cursor;
      if (!(G.System_flg & SYS_MERCENARIES)) {
        G.Save_cnt = Save_cnt_bak;
      }
      return;
    }
    mp->Step = 8;
    Mess_print(Card_mes_center(0x19, 1), 178, &Card_mess_data[Card_mess_ofs[0x19]], 0x102);
    Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
    Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
    mp->Access_wait = 1;
    return;
  }
  if (mp->Slot_flg[mp->Cursor] & 0xC0) {
    mp->Mess_no = 3;
    mp->Step = 0xE;
    mp->Pad_stop = 0;
    mp->Cursor_bak = mp->Cursor;
    return;
  }
  if (mp->Slot_flg[mp->Cursor] & 0x20) {
    mp->Step = 0x15;
    mp->Pad_stop = 0;
    mp->Cursor_bak = mp->Cursor;
    mp->Cursor = mp->Cursor_old = 1;
    return;
  }
  Mess_print(Card_mes_center(0x13, 1), 186, &Card_mess_data[Card_mess_ofs[0x13]], 0x102);
  Mess_print(Card_mes_center(0x1A, 1), 200, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
  Mess_print(Card_mes_center(0x10, 1), 214, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
  mp->Access_wait = 1;
  mp->Step = 0x13;
}

void Card_acc_08(MC_WORK *mp) {
  if (Card_pull_ck(mp->Port)) {
    Mc_unmount(mp->Port);
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = 0;
    mp->Step = 3;
    mp->Mess_no = 4;
    if (!(G.System_flg & SYS_MERCENARIES)) {
      G.Save_cnt = Save_cnt_bak;
    }
    DEBUG_NOP();
  } else {
    Mess_print(Card_mes_center(0x19, 1), 178, &Card_mess_data[Card_mess_ofs[0x19]], 0x102);
    Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
    Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
    if (mp->Access_wait-- == 0) {
      Sys_work.Flg |= SYSF_NO_RESET;
      if ((mp->Result = Mc_main_create(mp->Port, Card_file_name, 1)) != 0) {
        switch (mp->Result) {
        case 0x38:
        case 0x3A:
          mp->Mess_no = 2;
          break;
        case 0x46:
          mp->Mess_no = 0xB;
          break;
        default:
          mp->Mess_no = 1;
          break;
        }
        Mc_unmount(mp->Port);
        Sys_heap_free(&Sys_heap, mp->pBuf);
        mp->pBuf = 0;
        Sys_work.Flg &= ~SYSF_NO_RESET;
        mp->Step = 3;
        if (!(G.System_flg & SYS_MERCENARIES)) {
          G.Save_cnt = Save_cnt_bak;
        }
        DEBUG_NOP();
      } else {
        mp->Step = 9;
      }
    }
  }
}

void Card_acc_19(MC_WORK *mp) {
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else {
    Mess_print(Card_mes_center(0x13, 1), 186, &Card_mess_data[Card_mess_ofs[0x13]], 0x102);
    Mess_print(Card_mes_center(0x1A, 1), 200, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
    Mess_print(Card_mes_center(0x10, 1), 214, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
    if (!mp->Access_wait--) {
      mp->Step = 0xB;
    }
  }
}

void Card_acc_09(MC_WORK *mp) {
  long i;
  long j;

  mp->Cursor = mp->File_sel;
  mp->Equip_bak = ((uchar *)G.pItem)[0x128];
  Mem_copy(Card_item_bak, (uchar *)G.pItem, 0x28);
  if (!(G.System_flg & SYS_ENDING) && !(G.System_flg & SYS_MERCENARIES)) {
    Item_decrease(Search_item_id(ITEM_INK_RIBBON, 0), 1, 0);
  }
  Save_push();
  mp->Mess_no = Card_save_write(G.Card_head, mp->Port, Card_file_name, lbl_80454200, 0x980);
  Sys_work.Flg &= ~SYSF_NO_RESET;
  Mess_print(Card_mes_center(0x19, 1), 178, &Card_mess_data[Card_mess_ofs[0x19]], 0x102);
  Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
  Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
  mp->Step = 9;
  if (mp->Mess_no == 0) {
    mp->File_no = 0;
    for (i = 0; i < 0x10; i++) {
      mp->Slot_flg[i] = 0x80;
    }
    for (i = 0; i < 0xF; i++) {
      memset(mp->Ent[i], 0, 0x21C);
    }
    for (j = 0; j < 0x7F; j++) {
      while ((mp->Result = CARDGetStatus(mp->Port, j, (CARDStat *)mp->Stat[mp->File_no])) == -1) {
      }
      if (mp->Result == 0) {
        mp->Result = 0;
        if (strstr((char *)mp->Stat[mp->File_no], Card_name_base)) {
          mp->Result = 1;
        }
        if (mp->Result) {
          Card_file_ck(mp);
          mp->File_no++;
          if (mp->File_no >= 0xF) {
            break;
          }
        }
      }
    }
    Mc_unmount(mp->Port);
    if (Card_pull_ck(mp->Port)) {
      mp->Exit_ok = 1;
      mp->Exit_req = 1;
    } else {
      mp->Cursor_x = -1;
      mp->Wait_cnt = 0;
      mp->Input_wait = Input_wait_tbl[0] << 1;
      mp->Step = 0xA;
      mp->Type_step = 0;
      mp->Disp_flg = 1;
      mp->Exit_ok = 1;
    }
  } else {
    Mc_unmount(mp->Port);
    if (!(G.System_flg & SYS_MERCENARIES)) {
      G.Save_cnt = Save_cnt_bak;
    }
    Mem_copy((uchar *)G.pItem, Card_item_bak, 0x28);
    ((uchar *)G.pItem)[0x128] = mp->Equip_bak;
    mp->Pad_stop = 0;
    mp->Step = 3;
  }
}

void Card_acc_10(MC_WORK *mp) {
  uchar *pMes;

  pMes = &Card_mess_data[Card_mess_ofs[G.Save_area + 0x3F]];
  Mess_print(Card_mes_center(0x19, 1), 178, &Card_mess_data[Card_mess_ofs[0x19]], 0x102);
  Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
  Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
  if (--mp->Input_wait == 0) {
    if (mp->Type_step == 1) {
      mp->Type_step = 2;
      mp->Cursor_x = 0;
    } else {
      mp->Cursor_x++;
    }
    Type_skip_flg = 0;
    if (mp->Cursor_x < 0) {
      mp->Mess_no = 0;
      if (G.System_flg & SYS_MERCENARIES) {
        mp->Step = 0x12;
      } else {
        mp->Exit_req = 1;
      }
      DEBUG_NOP();
    } else {
      mp->Wait_cnt++;
      mp->Input_wait = Input_wait_tbl[mp->Wait_cnt] << 1;
    }
  }
}

void Card_acc_11(MC_WORK *mp) {
  mp->Cursor = mp->File_sel;
  mp->Mess_no = Card_load_data(mp->unk1CC, mp->Stat[mp->Slot_flg[mp->Cursor]], 0x980, 0);
  if (mp->Mess_no) {
    mp->Step = 0xE;
    mp->Cursor_bak = mp->Cursor;
    mp->Pad_stop = 0;
  } else {
    Load_pop();
    if (Flg_ck(&G.Bonus_flg, BONUS_EXTRA_GAME)) {
      mp->Pad_stop = 0;
      mp->Cursor = mp->Cursor_old = 0;
      mp->Step = 0x11;
    } else {
      Mc_unmount(mp->Port);
      G.System_flg &= ~SYS_CARD_LOAD;
      mp->Mess_no = 0;
      mp->Exit_req = 1;
    }
  }
}

void Card_acc_12(MC_WORK *mp) {
  mp->Cursor_range = 1;
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    if (mp->Cursor) {
      Snd_se_stad(5, 0, 0, 0);
      Mc_unmount(mp->Port);
      mp->Step = 2;
      mp->Pad_stop = 0;
      mp->Cursor = -1;
      mp->Wait_cnt = 10;
    } else {
      Snd_se_stad(6, 0, 0, 0);
      mp->Step = 0xD;
      mp->Wait_cnt = 1;
    }
    DEBUG_NOP();
  } else if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
    Mc_unmount(mp->Port);
    mp->Step = 2;
    mp->Pad_stop = 0;
    mp->Cursor = -1;
    mp->Wait_cnt = 10;
  }
}

void Card_acc_13(MC_WORK *mp) {
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if (mp->Wait_cnt) {
    mp->Wait_cnt--;
  } else {
    if (mp->Result = Mc_main_format(mp->Port)) {
      Card_format_err = 2;
      mp->Mess_no = 0xB0;
      mp->Cursor = 0;
      mp->Step = 3;
    } else {
      mp->Step = 4;
      G.Save_cursor = 0;
      mp->Pad_stop = 1;
    }
    Mc_unmount(mp->Port);
  }
}

void Card_acc_14(MC_WORK *mp) {
  if (mp->Mess_no == 4) {
    if (Mc_main_probe(mp->Port) == 0) {
      mp->Step = 0;
      mp->Sub = 0;
      return;
    }
  } else if (Mc_main_probe_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
    return;
  }
  mp->Cursor = mp->Cursor_range = 0;
  if ((G.Key_trg & (KEY_CONFIRM | KEY_CANCEL)) || (G.Padd_trg & PADD_START)) {
    mp->Pad_stop = 0;
    Snd_se_stad(4, 0, 0, 0);
    mp->Cursor_range = mp->Cursor = mp->Cursor_bak;
    mp->Step = 6;
    mp->Cdisp = 0;
  }
  switch (mp->Mess_no) {
  case 2:
    Mess_print(Card_mes_center(0x23, 1), 168, &Card_mess_data[Card_mess_ofs[0x23]], 0x112);
    Mess_print(Card_mes_center(0x29, 1), 182, &Card_mess_data[Card_mess_ofs[0x29]], 0x112);
    Mess_print(Card_mes_center(0x11, 1), 196, &Card_mess_data[Card_mess_ofs[0x11]], 0x112);
    Mess_print(Card_mes_center(0x8, 1), 210, &Card_mess_data[Card_mess_ofs[0x8]], 0x112);
    break;
  case 9:
    Mess_print(Card_mes_center(0x2A, 1), 196, &Card_mess_data[Card_mess_ofs[0x2A]], 0x112);
    Mess_print(Card_mes_center(0x2B, 1), 210, &Card_mess_data[Card_mess_ofs[0x2B]], 0x112);
    break;
  case 11:
    Mess_print(Card_mes_center(0x6C, 1), 168, &Card_mess_data[Card_mess_ofs[0x6C]], 0x112);
    Mess_print(Card_mes_center(0x6D, 1), 182, &Card_mess_data[Card_mess_ofs[0x6D]], 0x112);
    Mess_print(Card_mes_center(0x78, 1), 196, &Card_mess_data[Card_mess_ofs[0x78]], 0x112);
    Mess_print(Card_mes_center(0x79, 1), 210, &Card_mess_data[Card_mess_ofs[0x79]], 0x112);
    break;
  case 13:
    Mess_print(Card_mes_center(0x2E, 1), 196, &Card_mess_data[Card_mess_ofs[0x2E]], 0x112);
    Mess_print(Card_mes_center(0x32, 1), 210, &Card_mess_data[Card_mess_ofs[0x32]], 0x112);
    break;
  default:
    Mess_print(Card_mes_center(mp->Mess_no + 0x21, 1), 196, &Card_mess_data[Card_mess_ofs[mp->Mess_no + 0x21]], 0x112);
  }
}

void Card_acc_15(MC_WORK *mp) {
  mp->Cursor_range = 1;
  if (Card_pull_ck(mp->Port)) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    if (mp->Cursor == 0) {
      Snd_se_stad(6, 0, 0, 0);
      mp->Cdisp = 0;
      mp->Pad_stop = 1;
      Sys_work.Flg |= SYSF_NO_RESET;
      if (mp->Result = Mc_main_open(mp->Port, Card_file_name, 1)) {
        switch (mp->Result) {
        case 0x46:
          mp->Mess_no = 0xB;
          break;
        default:
          mp->Mess_no = 5;
          break;
        }
        Mc_unmount(mp->Port);
        Sys_heap_free(&Sys_heap, mp->pBuf);
        mp->pBuf = NULL;
        Sys_work.Flg &= ~SYSF_NO_RESET;
        mp->Cursor = mp->Cursor_bak;
        mp->Step = 3;
        if (!(G.System_flg & SYS_MERCENARIES)) {
          G.Save_cnt = Save_cnt_bak;
        }
        return;
      }
      mp->Step = 9;
      Mess_print(Card_mes_center(0x19, 1), 178, &Card_mess_data[Card_mess_ofs[0x19]], 0x102);
      Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
      Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
      Mc_set_comment_address(mp->Port, -1);
      Mc_set_status(mp->Port);
      if (Mc_get_error(mp->Port)) {
        Mc_close(mp->Port);
        Mc_unmount(mp->Port);
        mp->Mess_no = 5;
        Sys_heap_free(&Sys_heap, mp->pBuf);
        mp->pBuf = NULL;
        Sys_work.Flg &= ~SYSF_NO_RESET;
        mp->Cursor = mp->Cursor_bak;
        mp->Step = 3;
        if (!(G.System_flg & SYS_MERCENARIES)) {
          G.Save_cnt = Save_cnt_bak;
        }
        return;
      }
    } else {
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Snd_se_stad(5, 0, 0, 0);
      mp->Step = 6;
      mp->Cdisp = 0;
      if (!(G.System_flg & SYS_MERCENARIES)) {
        G.Save_cnt = Save_cnt_bak;
      }
    }
    mp->Cursor_range = mp->Cursor = mp->Cursor_bak;
  } else if (G.Key_trg & KEY_CANCEL) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Snd_se_stad(5, 0, 0, 0);
    mp->Step = 6;
    mp->Cdisp = 0;
    mp->Cursor_range = mp->Cursor = mp->Cursor_bak;
    if (!(G.System_flg & SYS_MERCENARIES)) {
      G.Save_cnt = Save_cnt_bak;
    }
  }
}

void Card_acc_16(MC_WORK *mp) {
  mp->Cursor_range = 1;
  if (G.Key_trg & KEY_CONFIRM) {
    if (mp->Cursor == 0) {
      Snd_se_stad(6, 0, 0, 0);
      mp->Exit_ok = 1;
      mp->Exit_req = 1;
      return;
    }
    mp->Cursor = 0;
    Snd_se_stad(6, 0, 0, 0);
    mp->Step = 0;
    mp->Sub = 0;
  }
  if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
    mp->Step = 0;
    mp->Sub = 0;
  }
}

void Card_acc_18(MC_WORK *mp) {
  if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START) || (G.Key_trg & KEY_CANCEL)) {
    mp->Exit_req = 1;
  }
}

void Card_acc_20(MC_WORK *mp) {
  mp->Cursor_range = 1;
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    if (mp->Cursor) {
      Snd_se_stad(5, 0, 0, 0);
      Mc_unmount(mp->Port);
      mp->Step = 2;
      mp->Pad_stop = 0;
      mp->Cursor = -1;
      mp->Wait_cnt = 10;
    } else {
      Snd_se_stad(6, 0, 0, 0);
      mp->Step = 0xD;
      mp->Wait_cnt = 1;
    }
    DEBUG_NOP();
  } else if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
    Mc_unmount(mp->Port);
    mp->Step = 2;
    mp->Pad_stop = 0;
    mp->Cursor = -1;
    mp->Wait_cnt = 10;
  }
}

void Card_acc_21(MC_WORK *mp) {
  char Name[0x30];

  mp->Cursor_range = 1;
  if (Card_pull_ck(mp->Port)) {
    mp->Step = 3;
    mp->Mess_no = 4;
  } else if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
    if (mp->Cursor == 0) {
      Snd_se_stad(6, 0, 0, 0);
      mp->Cdisp = 0;
      sprintf(Name, "%s%02d", Card_name_base, mp->Cursor_bak);
      if (Mc_delete(mp->Port, Name)) {
        mp->Step = 3;
        mp->Mess_no = 1;
        return;
      }
      mp->Step = 6;
      mp->Slot_flg[mp->Cursor_bak] = 0x80;
    } else {
      Snd_se_stad(5, 0, 0, 0);
      mp->Step = 6;
      mp->Cdisp = 0;
    }
    mp->Cursor_range = mp->Cursor = mp->Cursor_bak;
  } else if (G.Key_trg & KEY_CANCEL) {
    Snd_se_stad(5, 0, 0, 0);
    mp->Step = 6;
    mp->Cdisp = 0;
    mp->Cursor_range = mp->Cursor = mp->Cursor_bak;
  }
}

void Card_disp_00(MC_WORK *mp) {
}

void Card_disp_04(MC_WORK *mp) {
  Mess_print(Card_mes_center(9, 1), 178, &Card_mess_data[Card_mess_ofs[9]], 0x102);
  Mess_print(Card_mes_center(0x1A, 1), 192, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
  Mess_print(Card_mes_center(0x10, 1), 206, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
}

char Card_no_fmt[] = "%2d%c";
char Card_cursor_str[] = "&";

void Card_disp_06(MC_WORK *mp) {
  ulong i;
  ulong No;
  MC_HEAD *pStat;
  ulong Attr;
  ulong Flg;
  uchar *p;
  short Rect[4];

  for (i = 0; i < 5; i++) {
    No = mp->Scrl_ofs + i;
    Print_mode_set(0xFF, 0, 0);
    Print14(29, i * 20 + 56, Card_no_fmt, No + 1, '%');
    if (mp->Slot_flg[No] < 15) {
      pStat = (MC_HEAD *)mp->Ent[No];
      if (pStat->Clear_cnt < 100) {
        Memcpy(Card_count_str, &Card_mess_data[Card_mess_ofs[0x5D]], 10);
        if (pStat->Clear_cnt == 0) {
          Card_count_str[3] = 0xFE;
        } else {
          Card_count_str[4] += pStat->Clear_cnt / 10;
          Card_count_str[5] += pStat->Clear_cnt % 10;
        }
      } else {
        Memcpy(Card_count_str, &Card_mess_data[Card_mess_ofs[0x5E]], 10);
      }
      Card_count_str[1] += pStat->Save_cnt / 10;
      Card_count_str[2] += pStat->Save_cnt % 10;
      Memcpy(Card_room_str, &Card_mess_data[Card_mess_ofs[pStat->Save_area + 63]], 24);
      if (Flg_ck(pStat->Flg, 0x1F)) {
        Attr = 8;
      } else {
        Attr = 0;
      }
      if (mp->Step == 10 && No == mp->Cursor) {
        Flg = 0;
        if (mp->Type_step == 0) {
          p = Card_room_str;
        } else {
          p = Card_count_str;
        }
        if (mp->Cursor_x >= 0 && p[mp->Cursor_x] >= 0xEA && p[mp->Cursor_x] <= 0xF0 && Type_skip_flg == 0) {
          mp->Cursor_x++;
          Type_skip_flg = 1;
        }
        if (mp->Input_wait == 1 && p[mp->Cursor_x + 1] == 0xFE) {
          if (mp->Type_step == 0) {
            mp->Type_step = 1;
          } else {
            Flg = 1;
          }
        }
        if (mp->Cursor_x >= 0) {
          if (mp->Cursor_x_old != mp->Cursor_x) {
            if (p[mp->Cursor_x]) {
              Snd_se_stad(0x222, 0, 0, 0);
            } else {
              Snd_se_stad(0x224, 0, 0, 0);
              mp->Input_wait = 10;
            }
          }
          mp->Cursor_x_old = mp->Cursor_x;
          p[mp->Cursor_x + 1] = 0xFE;
        } else {
          p[0] = 0xFE;
        }
        if (mp->Cursor_x >= 0) {
          Mess_print(69, i * 20 + 56, Card_room_str, Attr << 3 | 2 | 0x100);
          if (mp->Type_step == 2) {
            Mess_print(217, i * 20 + 56, Card_count_str, 0x102);
          }
        }
        if (Flg) {
          mp->Cursor_x = -2;
        }
      } else {
        Mess_print(69, i * 20 + 56, Card_room_str, Attr << 3 | 2 | 0x100);
        Mess_print(217, i * 20 + 56, Card_count_str, 0x102);
      }
    } else if (mp->Slot_flg[No] & 0x80) {
      Mess_print(69, i * 20 + 56, &Card_mess_data[Card_mess_ofs[0x68]], 0x102);
    } else if (mp->Slot_flg[No] & 0x20) {
      Mess_print(69, i * 20 + 56, &Card_mess_data[Card_mess_ofs[0x5C]], 0x102);
    } else {
      Mess_print(69, i * 20 + 56, &Card_mess_data[Card_mess_ofs[0x69]], 0x132);
    }
  }
  Card_slot_title_put(mp->Port);
  mp->Wait--;
  if (mp->Wait & 0x30) {
    Card_room_str[1] = 0xFE;
    if (mp->Scrl_ofs) {
      Card_room_str[0] = 25;
      Mess_print(153, 47, Card_room_str, 0x102);
    }
    if (mp->Scrl_ofs < 10) {
      Card_room_str[0] = 11;
      Mess_print(153, 145, Card_room_str, 0x102);
    }
  }
  Rect[0] = 23;
  Rect[1] = 50;
  Rect[2] = 276;
  Rect[3] = 106;
  Fade_set(1, 4, 0, 1, 0x101010, 0x101010, 0);
  Fade_rect_set(1, Rect);
  if (mp->Step != 15 && mp->Step != 21 && mp->Step != 14 && mp->Step != 10) {
    Card_cursor_put(20, (mp->Cursor - mp->Scrl_ofs) * 20 + 56);
  }
  if (mp->Step == 14 && (mp->Mess_no == 2 || mp->Mess_no == 3 || mp->Mess_no == 7 || mp->Mess_no == 8)) {
    Print_mode_set(0xFF, 0, 0);
    Print14(20, (mp->Cursor_bak - mp->Scrl_ofs) * 20 + 56, Card_cursor_str);
  }
  if (mp->Step == 15) {
    Mess_print(Card_mes_center(10, 1), 170, &Card_mess_data[Card_mess_ofs[10]], 0x112);
    Mess_print(139, 188, &Card_mess_data[Card_mess_ofs[11]], 0x102);
    Mess_print(139, 206, &Card_mess_data[Card_mess_ofs[12]], 0x102);
    Card_cursor_put(123, mp->Cursor * 18 + 188);
    Print_mode_set(0xFF, 0, 0);
    Print14(20, (mp->Cursor_bak - mp->Scrl_ofs) * 20 + 56, Card_cursor_str);
  }
  if (mp->Step == 21) {
    Mess_print(Card_mes_center(45, 1), 158, &Card_mess_data[Card_mess_ofs[45]], 0x112);
    Mess_print(Card_mes_center(18, 1), 174, &Card_mess_data[Card_mess_ofs[18]], 0x112);
    Mess_print(139, 190, &Card_mess_data[Card_mess_ofs[11]], 0x102);
    Mess_print(139, 206, &Card_mess_data[Card_mess_ofs[12]], 0x102);
    Card_cursor_put(123, mp->Cursor * 16 + 190);
    Print_mode_set(0xFF, 0, 0);
    Print14(20, (mp->Cursor_bak - mp->Scrl_ofs) * 20 + 56, Card_cursor_str);
  }
}

void Card_disp_02(MC_WORK *mp) {
  if (mp->Mode == 0) {
    Mess_print(Card_mes_center(5, 1), 48, &Card_mess_data[Card_mess_ofs[5]], 0x102);
    Mess_print(Card_mes_center(2, 1), 144, &Card_mess_data[Card_mess_ofs[0]], 0x102);
    if (mp->Probe_flg & 1) {
      Mess_print(Card_mes_center(2, 1), 96, &Card_mess_data[Card_mess_ofs[2]], 0x132);
    } else {
      Mess_print(Card_mes_center(2, 1), 96, &Card_mess_data[Card_mess_ofs[2]], 0x102);
    }
    if (mp->Probe_flg & 0x10) {
      Mess_print(Card_mes_center(2, 1), 120, &Card_mess_data[Card_mess_ofs[3]], 0x132);
    } else {
      Mess_print(Card_mes_center(2, 1), 120, &Card_mess_data[Card_mess_ofs[3]], 0x102);
    }
    Card_cursor_put(Card_mes_center(2, 1) - 16, mp->Cursor * 24 + 96);
  } else {
    Mess_print(Card_mes_center(7, 1), 48, &Card_mess_data[Card_mess_ofs[7]], 0x102);
    Mess_print(Card_mes_center(2, 1), 144, &Card_mess_data[Card_mess_ofs[1]], 0x102);
    if (mp->Probe_flg & 1) {
      Mess_print(Card_mes_center(2, 1), 96, &Card_mess_data[Card_mess_ofs[2]], 0x132);
    } else {
      Mess_print(Card_mes_center(2, 1), 96, &Card_mess_data[Card_mess_ofs[2]], 0x102);
    }
    if (mp->Probe_flg & 0x10) {
      Mess_print(Card_mes_center(2, 1), 120, &Card_mess_data[Card_mess_ofs[3]], 0x132);
    } else {
      Mess_print(Card_mes_center(2, 1), 120, &Card_mess_data[Card_mess_ofs[3]], 0x102);
    }
    Card_cursor_put(Card_mes_center(2, 1) - 16, mp->Cursor * 24 + 96);
  }
}

void Card_disp_12(MC_WORK *mp) {
  Card_slot_title_put(mp->Port);
  Mess_print(Card_mes_center(0xD, 1), 50, &Card_mess_data[Card_mess_ofs[0xD]], 0x112);
  Mess_print(Card_mes_center(0x1F, 1), 64, &Card_mess_data[Card_mess_ofs[0x1F]], 0x112);
  Mess_print(Card_mes_center(0xF, 1), 96, &Card_mess_data[Card_mess_ofs[0xE]], 0x102);
  Mess_print(Card_mes_center(0xF, 1), 120, &Card_mess_data[Card_mess_ofs[0xF]], 0x102);
  Card_cursor_put(Card_mes_center(0xF, 1) - 16, mp->Cursor * 24 + 96);
}

void Card_disp_13(MC_WORK *mp) {
  Card_slot_title_put(mp->Port);
  Mess_print(Card_mes_center(4, 1), 96, &Card_mess_data[Card_mess_ofs[4]], 0x102);
  Mess_print(Card_mes_center(0x1A, 1), 110, &Card_mess_data[Card_mess_ofs[0x1A]], 0x102);
  Mess_print(Card_mes_center(0x10, 1), 124, &Card_mess_data[Card_mess_ofs[0x10]], 0x102);
}

void Card_disp_01(MC_WORK *mp) {
  Mess_print(Card_mes_center(0x6A, 1), 82, &Card_mess_data[Card_mess_ofs[0x6A]], 0x112);
  if (mp->Cursor_range == 1) {
    Mess_print(Card_mes_center(0xB, 1), 120, &Card_mess_data[Card_mess_ofs[0xB]], 0x102);
    Mess_print(Card_mes_center(0xB, 1), 144, &Card_mess_data[Card_mess_ofs[0xC]], 0x102);
    Card_cursor_put(Card_mes_center(0xB, 1) - 16, mp->Cursor * 24 + 120);
  } else {
    Mess_print(Card_mes_center(0xB, 1), 120, &Card_mess_data[Card_mess_ofs[0xB]], 0x102);
    Mess_print(Card_mes_center(0xB, 1), 144, &Card_mess_data[Card_mess_ofs[0xC]], 0x102);
    Mess_print(Card_mes_center(0x31, 1), 168, &Card_mess_data[Card_mess_ofs[0x31]], 0x102);
    switch (mp->Cursor) {
    default:
      Card_cursor_put(Card_mes_center(0xB, 1) - 16, mp->Cursor * 24 + 120);
      break;
    case 1:
      Card_cursor_put(Card_mes_center(0xB, 1) - 16, mp->Cursor * 24 + 120);
      break;
    case 2:
      Card_cursor_put(Card_mes_center(0x31, 1) - 16, mp->Cursor * 24 + 120);
      break;
    }
  }
}

void Card_disp_03(MC_WORK *mp) {
  uchar a;
  uchar b;
  uchar y;

  a = mp->Mess_no & 0xf;
  b = (mp->Mess_no >> 4) & 0xf;
  Card_slot_title_put(mp->Port);
  if (a == 0xb && b == 9) {
    Mess_print(Card_mes_center(0x72, 1), 96, &Card_mess_data[Card_mess_ofs[0x72]], 0x112);
    Mess_print(Card_mes_center(0x73, 1), 110, &Card_mess_data[Card_mess_ofs[0x73]], 0x112);
  } else if (a == 0xe) {
    if (b == 2) {
      Mess_print(Card_mes_center(0x23, 1), 68, &Card_mess_data[Card_mess_ofs[0x23]], 0x112);
      Mess_print(Card_mes_center(0x29, 1), 82, &Card_mess_data[Card_mess_ofs[0x29]], 0x112);
      Mess_print(Card_mes_center(0x6e, 1), 96, &Card_mess_data[Card_mess_ofs[0x6e]], 0x112);
      Mess_print(Card_mes_center(0x6f, 1), 110, &Card_mess_data[Card_mess_ofs[0x6f]], 0x112);
      Mess_print(Card_mes_center(0x78, 1), 124, &Card_mess_data[Card_mess_ofs[0x78]], 0x112);
      Mess_print(Card_mes_center(0x79, 1), 138, &Card_mess_data[Card_mess_ofs[0x79]], 0x112);
    } else {
      Mess_print(Card_mes_center(0x2f, 1), 68, &Card_mess_data[Card_mess_ofs[0x2f]], 0x112);
      Mess_print(Card_mes_center(0x30, 1), 82, &Card_mess_data[Card_mess_ofs[0x30]], 0x112);
      Mess_print(Card_mes_center(0x33, 1), 96, &Card_mess_data[Card_mess_ofs[0x33]], 0x112);
      Mess_print(Card_mes_center(0x74, 1), 110, &Card_mess_data[Card_mess_ofs[0x74]], 0x112);
      Mess_print(Card_mes_center(0x75, 1), 124, &Card_mess_data[Card_mess_ofs[0x75]], 0x112);
      Mess_print(Card_mes_center(0x34, 1), 138, &Card_mess_data[Card_mess_ofs[0x34]], 0x112);
    }
  } else if (a == 0 && b == 0xb) {
    Mess_print(Card_mes_center(0x21, 1), 96, &Card_mess_data[Card_mess_ofs[0x21]], 0x112);
    Mess_print(Card_mes_center(0x6c, 1), 110, &Card_mess_data[Card_mess_ofs[0x6c]], 0x112);
    Mess_print(Card_mes_center(0x6d, 1), 124, &Card_mess_data[Card_mess_ofs[0x6d]], 0x112);
  } else if (a == 0xb && b == 0xc) {
    Mess_print(Card_mes_center(0x76, 1), 96, &Card_mess_data[Card_mess_ofs[0x76]], 0x112);
    Mess_print(Card_mes_center(0x77, 1), 110, &Card_mess_data[Card_mess_ofs[0x77]], 0x112);
  } else {
    y = 14;
    switch (a) {
    case 2:
      Mess_print(Card_mes_center(0x23, 1), 96, &Card_mess_data[Card_mess_ofs[0x23]], 0x112);
      Mess_print(Card_mes_center(0x29, 1), 110, &Card_mess_data[Card_mess_ofs[0x29]], 0x112);
      Mess_print(Card_mes_center(0x11, 1), 124, &Card_mess_data[Card_mess_ofs[0x11]], 0x112);
      Mess_print(Card_mes_center(0x8, 1), 138, &Card_mess_data[Card_mess_ofs[0x8]], 0x112);
      break;
    case 9:
      Mess_print(Card_mes_center(0x2a, 1), 96, &Card_mess_data[Card_mess_ofs[0x2a]], 0x112);
      Mess_print(Card_mes_center(0x2b, 1), y + 96, &Card_mess_data[Card_mess_ofs[0x2b]], 0x112);
      y = 28;
      break;
    case 0xb:
      Mess_print(Card_mes_center(0x6c, 1), 96, &Card_mess_data[Card_mess_ofs[0x6c]], 0x112);
      Mess_print(Card_mes_center(0x6d, 1), 110, &Card_mess_data[Card_mess_ofs[0x6d]], 0x112);
      Mess_print(Card_mes_center(0x78, 1), 124, &Card_mess_data[Card_mess_ofs[0x78]], 0x112);
      Mess_print(Card_mes_center(0x79, 1), 138, &Card_mess_data[Card_mess_ofs[0x79]], 0x112);
      break;
    case 0xd:
      Mess_print(Card_mes_center(0x2e, 1), 96, &Card_mess_data[Card_mess_ofs[0x2e]], 0x112);
      Mess_print(Card_mes_center(0x32, 1), y + 96, &Card_mess_data[Card_mess_ofs[0x32]], 0x112);
      y = 28;
      break;
    default:
      Mess_print(Card_mes_center(a + 0x21, 1), 96, &Card_mess_data[Card_mess_ofs[a + 0x21]], 0x112);
      break;
    }
    if (b != 0) {
      Mess_print(Card_mes_center(b + 0x21, 1), y + 96, &Card_mess_data[Card_mess_ofs[b + 0x21]], 0x112);
      if (b == 9) {
        Mess_print(Card_mes_center(0x2b, 1), y + 110, &Card_mess_data[Card_mess_ofs[0x2b]], 0x112);
      }
      if (b == 0xd) {
        Mess_print(Card_mes_center(0x32, 1), y + 110, &Card_mess_data[Card_mess_ofs[0x32]], 0x112);
      }
    }
  }
}

void Card_disp_16(MC_WORK *mp) {
  Mess_print(Card_mes_center(0x15, 1), 66, &Card_mess_data[Card_mess_ofs[0x15]], 0x10A);
  Mess_print(Card_mes_center(0x16, 1), 84, &Card_mess_data[Card_mess_ofs[0x16]], 0x10A);
  Mess_print(Card_mes_center(0xC, 1), 116, &Card_mess_data[Card_mess_ofs[0xB]], 0x102);
  Mess_print(Card_mes_center(0xC, 1), 140, &Card_mess_data[Card_mess_ofs[0xC]], 0x102);
  Card_cursor_put(Card_mes_center(0xC, 1) - 16, mp->Cursor * 24 + 116);
}

void Card_disp_17(MC_WORK *mp) {
  if (Flg_ck(&G.Bonus_flg, BONUS_EASY)) {
    Mess_print(Card_mes_center(0x1B, 1), 64, &Card_mess_data[Card_mess_ofs[0x1B]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 96, &Card_mess_data[Card_mess_ofs[0x14]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 120, &Card_mess_data[Card_mess_ofs[0x18]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 144, &Card_mess_data[Card_mess_ofs[0x17]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 168, &Card_mess_data[Card_mess_ofs[0x20]], 0x102);
    Card_cursor_put(Card_mes_center(0x17, 1) - 8, mp->Cursor * 24 + 96);
  } else {
    Mess_print(Card_mes_center(0x1B, 1), 54, &Card_mess_data[Card_mess_ofs[0x1B]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 86, &Card_mess_data[Card_mess_ofs[0x14]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 108, &Card_mess_data[Card_mess_ofs[0x18]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 130, &Card_mess_data[Card_mess_ofs[0x17]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 152, &Card_mess_data[Card_mess_ofs[0x28]], 0x102);
    Mess_print(Card_mes_center(0x17, 1) + 8, 174, &Card_mess_data[Card_mess_ofs[0x20]], 0x102);
    Card_cursor_put(Card_mes_center(0x17, 1) - 8, mp->Cursor * 22 + 86);
  }
}

void Card_disp_18(MC_WORK *mp) {
  Mess_print(Card_mes_center(0x1D, 1) + 8, 86, &Card_mess_data[Card_mess_ofs[0x1C]], 0x102);
  Mess_print(Card_mes_center(0x1D, 1) + 8, 106, &Card_mess_data[Card_mess_ofs[0x1D]], 0x102);
  Mess_print(Card_mes_center(0x1D, 1) + 8, 126, &Card_mess_data[Card_mess_ofs[0x1E]], 0x102);
}

void Card_cursor_put(long x, long y) {
  if (Mcard_p->Cdisp & 0x30) {
    Print_mode_set(0xFF, 0, 0);
    Print14(x, y, Card_cursor_str);
  }
}

void Card_slot_title_put(ulong flg) {
  if (flg) {
    Mess_print(Card_mes_center(2, 1), 20, &Card_mess_data[Card_mess_ofs[3]], 0x102);
  } else {
    Mess_print(Card_mes_center(3, 1), 20, &Card_mess_data[Card_mess_ofs[2]], 0x102);
  }
}

long Card_load_data(void *pDst, void *pSrc, ulong size, long flg) {
  MC_WORK *mp;
  ulong len;
  ulong sum;
  ulong sum_old;

  mp = Mcard_p;
  if (Card_pull_ck(mp->Port)) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Mc_close(mp->Port);
    return 4;
  }
  Sys_work.Flg |= SYSF_NO_RESET;
  if (mp->Result = Mc_main_open(mp->Port, pSrc, 1)) {
    Sys_work.Flg &= ~SYSF_NO_RESET;
    switch (mp->Result) {
    case 0x23:
      return 3;
    case 0x42:
      return 1;
    case 0x43:
    case 0x44:
      return 0xB;
    }
  }
  if (*(ulong *)&mp->Stat[mp->Slot_flg[mp->Cursor]][0x38] == -1) {
    return 0xC;
  }
  mp->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(mp->Port));
  if (mp->pBuf == 0) {
    Mc_close(mp->Port);
    return 1;
  }
  mp->Result = Mc_main_read((long)mp->Port, (long)mp->pBuf, 1, 0);
  if (mp->Result != 0) {
    Mc_close(mp->Port);
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    switch (mp->Result) {
    case 0x46:
      return 0xB;
    default:
      return 6;
    }
  }
  do {
    if (Card_pull_ck(mp->Port)) {
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Mc_close(mp->Port);
      Sys_work.Flg &= ~SYSF_NO_RESET;
      return 4;
    }
    mp->Result = Mc_main_read_wait((long)mp->Port, (long)mp->pBuf, 1, 0);
    if (mp->Result != 0x16 && mp->Result != 0) {
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Mc_close(mp->Port);
      Sys_work.Flg &= ~SYSF_NO_RESET;
      switch (mp->Result) {
      case 0x46:
        return 0xB;
      default:
        return 6;
      }
    }
  } while (mp->Result != 0);
  Mc_close(mp->Port);
  Sys_work.Flg &= ~SYSF_NO_RESET;
  sum = Mc_sum(mp->pBuf, Mc_get_sector_size(mp->Port) - 4);
  sum_old = *(ulong *)((uchar *)mp->pBuf + 0x1FFC);
  if (sum != sum_old) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    return 0xC;
  }
  len = (uchar *)&G + 0x7F00 - G.Card_head;
  memcpy(G.Card_head, (uchar *)mp->pBuf + 0x1600, len);
  DCStoreRange(G.Card_head, len);
  Sys_heap_free(&Sys_heap, mp->pBuf);
  mp->pBuf = NULL;
  return 0;
}

ulong Card_pull_ck(long port) {
  if (Mc_pull_ck(port)) {
    return 1;
  }
  return 0;
}

void Save_push(void) {
  MC_WORK *mp = Mcard_p;
  GAME_WORK *gp = &G;
  ulong t;

  if (!(G.System_flg & SYS_MERCENARIES)) {
    if (G.System_flg & SYS_ENDING) {
      gp->Game_time = 0;
    } else {
      t = VSync(-1);
      gp->Game_time = gp->Game_time + (t - gp->Vsync_21e4);
      gp->Vsync_21e4 = t;
    }
  }
  gp->Pl_id = ((ENEMY_WORK *)gp->Player)->Id;
  gp->Pl_pos_x = ((ENEMY_WORK *)gp->Player)->Pos_x;
  gp->Pl_pos_y = ((ENEMY_WORK *)gp->Player)->Pos_y;
  gp->Pl_pos_z = ((ENEMY_WORK *)gp->Player)->Pos_z;
  gp->Pl_dir = ((ENEMY_WORK *)gp->Player)->Cdir_y;
  gp->Pl_life = ((ENEMY_WORK *)gp->Player)->Life;
  if (PL->Status_flg & ACT_POISON) {
    gp->Pl_poison = PL_FP(PL)->Poison_down | 0x80;
  } else {
    gp->Pl_poison = 0;
  }
  gp->Se_vol = Snd.Se_vol;
  gp->Bgm_vol = Snd.Bgm_vol;
  gp->Mono = Snd.Mono;
  gp->Key_idx = Main.Key_idx;
  gp->Ctrl_flg = Main.Ctrl_flg;
}

void Load_pop(void) {
  MC_WORK *mp = Mcard_p;
  GAME_WORK *gp = &G;

  gp->Next_cut_no = gp->Cut_no;
  ((ENEMY_WORK *)gp->Player)->Id = gp->Pl_id;
  ((ENEMY_WORK *)gp->Player)->Pos_x = gp->Pl_pos_x;
  ((ENEMY_WORK *)gp->Player)->Pos_y = gp->Pl_pos_y;
  ((ENEMY_WORK *)gp->Player)->Pos_z = gp->Pl_pos_z;
  ((ENEMY_WORK *)gp->Player)->Cdir_y = gp->Pl_dir;
  ((ENEMY_WORK *)gp->Player)->nFloor = gp->Pl_pos_y / -1800;
  ((ENEMY_WORK *)gp->Player)->Life = gp->Pl_life;
  if (gp->Pl_poison & 0x80) {
    PL_FP((ENEMY_WORK *)gp->Player)->Poison_down = gp->Pl_poison & 0x7F;
    ((ENEMY_WORK *)gp->Player)->Status_flg |= ACT_POISON;
  } else {
    PL_FP((ENEMY_WORK *)gp->Player)->Poison_down = 0;
    ((ENEMY_WORK *)gp->Player)->Status_flg &= ~ACT_POISON;
  }
  Snd.Se_vol = gp->Se_vol;
  Snd.Bgm_vol = gp->Bgm_vol;
  if (!OSGetSoundMode()) {
    Snd.Mono = 1;
  } else {
    Snd.Mono = 0;
  }
  Main.Key_idx = gp->Key_idx;
  Main.Ctrl_flg = gp->Ctrl_flg;
  G.pItem = (struct ITEM_LIST *)G.Item_list[G.Item_list_no];
  Set_volume(Cd.Vol);
}

void Card_save_set(uchar *pBuf, void *pSave, uchar No) {
  GAME_WORK *pG;
  uchar *pTmp;
  uchar *pCom;

  pG = &G;
  pCom = (uchar *)&Card_head;
  pBuf = (uchar *)&Card_head + 0x20;
  No++;
  Memcpy(pCom, "RESIDENT EVIL3 ", 0xF);
  Memcpy(pBuf, "00.", 3);
  Memcpy(pBuf + 3, (char *)Card_room_name + pG->Save_area * 0xF, 0xE);
  Memcpy(pBuf + 0x11, "/00-00", 6);
  if (No > 9) {
    pBuf[0] += No / 10;
  } else {
    Memcpy(pBuf, " ", 1);
  }
  pBuf[1] += No % 10;
  pBuf[0x12] += pG->Save_cnt / 10;
  pBuf[0x13] += pG->Save_cnt % 10;
  if (pG->Clear_cnt != 0) {
    if (pG->Clear_cnt < 100) {
      pBuf[0x15] += pG->Clear_cnt / 10;
      pBuf[0x16] += pG->Clear_cnt % 10;
    } else {
      Memcpy(pBuf + 0x15, "XX", 2);
    }
    pTmp = pCom + 0xF;
  } else {
    Memcpy(pBuf + 0x14, "   ", 3);
    pTmp = pCom + 0xF;
  }
  if (Flg_ck(&G.Bonus_flg, BONUS_EASY)) {
    Memcpy(pTmp, " EASY ", 6);
  } else {
    Memcpy(pTmp, " HARD ", 6);
  }
}

long Card_save_write(void *pData, long port, void *pName, void *pBuf, ulong len) {
  MC_WORK *mp;
  ulong size;
  ulong sum;

  mp = Mcard_p;
  if (Card_pull_ck(mp->Port)) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Mc_close(mp->Port);
    return 4;
  }
  Mc_stat_icon_set(mp->Port, &Card_head);
  size = (uchar *)&G + 0x7F00 - G.Card_head;
  memcpy((uchar *)mp->pBuf + 0x1600, G.Card_head, size);
  sum = Mc_sum(mp->pBuf, Mc_get_sector_size(mp->Port) - 4);
  *(ulong *)((uchar *)mp->pBuf + 0x1FFC) = sum;
  Mc_xfer_bytes(mp->Port, 1);
  DCStoreRange(mp->pBuf, Mc_get_sector_size(mp->Port));
  mp->Result = Mc_main_write((long)mp->Port, (long)mp->pBuf, 1, 0);
  if (mp->Result != 0) {
    Sys_heap_free(&Sys_heap, mp->pBuf);
    mp->pBuf = NULL;
    Mc_close(mp->Port);
    Mc_main_check(mp->Port);
    Mc_delete(mp->Port, (char *)Card_file_name);
    switch (mp->Result) {
    case 0x46:
      return 0xB;
    default:
      return 5;
    }
  }
  do {
    if (Card_pull_ck(mp->Port)) {
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Mc_close(mp->Port);
      return 4;
    }
    mp->Result = Mc_main_write_wait((long)mp->Port, mp->pBuf, 1, 0);
    if (mp->Result != 0x16 && mp->Result != 0) {
      Sys_heap_free(&Sys_heap, mp->pBuf);
      mp->pBuf = NULL;
      Mc_close(mp->Port);
      Mc_main_check(mp->Port);
      Mc_delete(mp->Port, (char *)Card_file_name);
      switch (mp->Result) {
      case 0x46:
        return 0xB;
      default:
        return 5;
      }
    }
  } while (mp->Result != 0);
  Sys_heap_free(&Sys_heap, mp->pBuf);
  mp->pBuf = NULL;
  Mc_set_status(mp->Port);
  if (Mc_get_error(mp->Port)) {
    Mc_close(mp->Port);
    Mc_main_check(mp->Port);
    Mc_delete(mp->Port, (char *)Card_file_name);
    return 5;
  }
  Mc_close(mp->Port);
  return 0;
}

short Card_mes_center(ulong no, ulong prop) {
  uchar *p;
  ulong i;
  ulong w;

  p = &Card_mess_data[Card_mess_ofs[no]];
  w = 0;
  while (1) {
    if (*p >= 0xEA) {
      for (i = 0; i < 6; i++) {
        if (*p == Mes_ctrl_tbl[i]) {
          if (i == 0) {
            goto exit;
          }
          p++;
          break;
        }
      }
    } else if (prop && *p <= 0x56) {
      w += Prop_tbl[*p * 2 + 1];
    } else {
      w += 14;
    }
    p++;
  }
exit:
  return (320 - w) >> 1;
}

void Card_boot_ck(void) {
  MC_WORK *mp;
  CHK_WORK *pW;
  long i;
  long Mode;

  mp = Mcard_p;
  if (Card_boot_st == 0) {
    Card_boot_st = 1;
    pW = Sys_heap_alloc(&Sys_heap, sizeof(CHK_WORK));
    for (i = 0; i < 4; i++) {
      pW->Stat[i] = -1;
    }
    for (i = 0; i < 4; i++) {
      pW->Size[i] = 0;
    }
    pW->Rtn = 0;
    Mode = 0;
    while (pW) {
      Moji_init();
      Sys_work.Frame_rest = 0;
      Sys_frame_wait(0);
      if (!(Sys_work.Flg & (SYSF_NO_RESET | SYSF_BUSY)) && (Sys_work.Flg & SYSF_RESET) && pW->Rtn < 35) {
        pW->Rtn = 35;
      }
      Pad_status_read();
      Moji_mode_init();
      switch (pW->Rtn) {
      case 0:
        Mc_init(1);
        Memclr(mp, sizeof(MC_WORK));
        mp->Vloop_bak = Main.Vloop;
        Main.Vloop = 1;
        mp->Exit_ok = 0;
        pW->Rtn++;
      case 1:
        if (Card_format_err == 2) {
          Card_format_err = 1;
        } else {
          Card_format_err = 0;
        }
        mp->Port = 0;
        mp->Step = Mode;
        mp->Wait_cnt = 10;
        mp->Probe_wait = 30;
        while (--mp->Probe_wait > 0) {
          if (Mc_main_probe(0) == 0) {
            break;
          }
          VIWaitForRetrace();
        }
        if (Mc_insert_ck(0)) {
          pW->Stat[0] = 4;
        } else {
          pW->Stat[0] = -1;
        }
        mp->Probe_wait = 30;
        while (--mp->Probe_wait > 0) {
          if (Mc_main_probe(1) == 0) {
            break;
          }
          VIWaitForRetrace();
        }
        if (Mc_insert_ck(1)) {
          pW->Stat[1] = 4;
        } else {
          pW->Stat[1] = -1;
        }
        pW->Rtn++;
      case 2:
        mp->Cursor = 0;
        mp->Step = Mode;
        pW->Rtn++;
      case 3:
        if (Mc_insert_ck(mp->Port)) {
          pW->Stat[mp->Port] = 4;
          pW->Rtn = 28;
          break;
        }
        if ((mp->Result = Mc_main_mount(mp->Port)) != 0) {
          pW->Rtn = 28;
          switch (mp->Result) {
          case 0x2E:
            if (Card_format_err) {
              pW->Stat[mp->Port] = 0xB;
            } else if (Mc_broken_ck(mp->Port)) {
              pW->Stat[mp->Port] = 0x9B;
            } else {
              pW->Stat[mp->Port] = 9;
            }
            break;
          case 0x44:
            pW->Stat[mp->Port] = 0xCB;
            break;
          case 0x45:
            pW->Stat[mp->Port] = 0xD;
            break;
          case 0x46:
          case 0x48:
            pW->Stat[mp->Port] = 0xB;
            break;
          default:
            pW->Stat[mp->Port] = 1;
            break;
          }
          break;
        }
        pW->Rtn++;
      case 4:
        mp->File_no = 0;
        for (i = 0; i < 127; i++) {
          while ((mp->Result = CARDGetStatus(mp->Port, i, (CARDStat *)mp->Stat)) == -1) {
          }
          if (mp->Result == 0 && strstr((char *)mp->Stat, Card_name_base)) {
            mp->File_no++;
          }
        }
        if (mp->File_no) {
          pW->Rtn = 33;
          break;
        }
        pW->Stat[mp->Port] = 1;
        pW->Rtn = 5;
        break;
      case 5:
        if (Mc_free_space(mp->Port, &pW->Size[mp->Port * 2], &pW->Size[mp->Port * 2 + 1])) {
          pW->Stat[mp->Port] = 1;
          pW->Rtn = 28;
          break;
        }
        if (pW->Size[mp->Port * 2] && pW->Size[mp->Port * 2 + 1]) {
          pW->Rtn = 35;
          break;
        }
        pW->Stat[mp->Port] = 2;
        pW->Rtn = 28;
        break;
      case 21:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Down & PAD_BUTTON_A) {
          Snd_se_stad(6, 0, 0, 0);
          mp->Wait_cnt = 20;
          mp->Step = 0xC;
          mp->Cursor = 0;
          mp->Cursor_range = 1;
          pW->Rtn = 22;
        }
        break;
      case 22:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
          if (mp->Cursor > 0) {
            mp->Cursor--;
            Snd_se_stad(4, 0, 0, 0);
          }
        } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
          if (mp->Cursor < mp->Cursor_range) {
            mp->Cursor++;
            Snd_se_stad(4, 0, 0, 0);
          }
        }
        if (Pad_status[0].Down & PAD_BUTTON_A) {
          if (mp->Cursor) {
            Snd_se_stad(5, 0, 0, 0);
            Mc_unmount(mp->Port);
            mp->Step = 1;
            mp->Cursor = 0;
            mp->Cursor_range = 1;
            mp->Wait_cnt = 20;
            pW->Rtn = 31;
          } else {
            Snd_se_stad(6, 0, 0, 0);
            mp->Step = 0xD;
            pW->Rtn = 23;
          }
        } else if (Pad_status[0].Down & PAD_BUTTON_B) {
          Snd_se_stad(5, 0, 0, 0);
          Mc_unmount(mp->Port);
          mp->Step = 1;
          mp->Cursor = 0;
          mp->Cursor_range = 1;
          mp->Wait_cnt = 20;
          pW->Rtn = 31;
        }
        break;
      case 23:
        if (Mc_pull_ck(mp->Port)) {
          pW->Rtn = 1;
          break;
        }
        Sys_work.Flg |= SYSF_NO_RESET;
        if ((mp->Result = Mc_main_format(mp->Port)) != 0) {
          Mc_main_check(mp->Port);
          Mc_unmount(mp->Port);
          mp->Step = 3;
          mp->Mess_no = 0xB0;
          Card_format_err = 2;
          pW->Stat[mp->Port] = 0;
          pW->Rtn = 29;
        } else {
          Mc_unmount(mp->Port);
          pW->Rtn = 1;
        }
        Sys_work.Flg &= ~SYSF_NO_RESET;
        break;
      case 24:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Down & PAD_BUTTON_A) {
          Snd_se_stad(6, 0, 0, 0);
          mp->Wait_cnt = 20;
          mp->Step = 0xC;
          mp->Cursor = 0;
          mp->Cursor_range = 1;
          pW->Rtn = 22;
        }
        break;
      case 28:
        Mc_main_check(mp->Port);
        if (mp->Port == 0) {
          mp->Port++;
          pW->Rtn = 2;
          break;
        }
        Mode = 4;
        mp->Step = 3;
        if (pW->Stat[0] == pW->Stat[1]) {
          mp->Port = 0;
          mp->Mess_no = pW->Stat[0];
          Mc_unmount(1);
        } else if (pW->Stat[0] == 4) {
          mp->Port = 1;
          mp->Mess_no = pW->Stat[1];
          Mc_unmount(0);
        } else {
          mp->Port = 0;
          mp->Mess_no = pW->Stat[0];
          Mc_unmount(1);
        }
        if (mp->Mess_no == 0xCB) {
          pW->Rtn = 24;
          break;
        }
        if (mp->Mess_no == 9) {
          pW->Rtn = 21;
          break;
        }
        if (mp->Mess_no == 0x9B) {
          pW->Rtn = 21;
          break;
        }
        Mc_unmount(mp->Port);
        pW->Rtn++;
      case 29:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Down & PAD_BUTTON_A) {
          Snd_se_stad(6, 0, 0, 0);
          mp->Wait_cnt = 20;
          mp->Step = 1;
          mp->Cursor = 0;
          if (mp->Mess_no == 2) {
            mp->Cursor_range = 2;
          } else {
            mp->Cursor_range = 1;
          }
          pW->Rtn = 31;
        }
        break;
      case 31:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
          if (mp->Cursor > 0) {
            mp->Cursor--;
            Snd_se_stad(4, 0, 0, 0);
          }
        } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
          if (mp->Cursor < mp->Cursor_range) {
            mp->Cursor++;
            Snd_se_stad(4, 0, 0, 0);
          }
        }
        if (Pad_status[0].Down & PAD_BUTTON_A) {
          switch (mp->Cursor) {
          default:
            Snd_se_stad(6, 0, 0, 0);
            pW->Rtn = 35;
            break;
          case 1:
            if (Card_format_err) {
              Card_format_err = 2;
            }
            Snd_se_stad(5, 0, 0, 0);
            pW->Rtn = 1;
            break;
          case 2:
            Sys_render(0);
            Sys_render(0);
            GXFlush();
            OSResetSystem(OS_RESET_HOTRESET, 0, 1);
            break;
          }
        } else if (Pad_status[0].Down & PAD_BUTTON_B) {
          if (Card_format_err) {
            Card_format_err = 2;
          }
          Snd_se_stad(5, 0, 0, 0);
          pW->Rtn = 1;
        }
        break;
      case 34:
        for (i = 0; i < 2; i++) {
          if (pW->Stat[i] == 4) {
            if (Mc_main_probe(i) == 0) {
              pW->Rtn = 1;
              break;
            }
          } else if (Mc_main_probe_ck(i)) {
            pW->Rtn = 1;
            break;
          }
        }
        if (mp->Wait_cnt) {
          mp->Wait_cnt--;
          break;
        }
        if (Pad_status[0].Down & (PAD_BUTTON_B | PAD_BUTTON_A)) {
          pW->Rtn = 35;
        }
        break;
      case 33:
        if (Mc_free_space(mp->Port, &pW->Size[mp->Port * 2], &pW->Size[mp->Port * 2 + 1])) {
          Mc_unmount(mp->Port);
          Mode = 4;
          mp->Step = 3;
          mp->Mess_no = 1;
          pW->Rtn = 29;
          break;
        }
        if (!pW->Size[mp->Port * 2] || !pW->Size[mp->Port * 2 + 1]) {
          Mc_unmount(mp->Port);
          mp->Wait_cnt = 10;
          mp->Step = 3;
          mp->Mess_no = 0xFE;
          pW->Rtn = 34;
          break;
        }
        pW->Rtn = 35;
      case 35:
        Card_format_err = 0;
        Mc_unmount(mp->Port);
        Sys_work.Flg &= ~SYSF_NO_RESET;
        Main.Vloop = mp->Vloop_bak;
        pW->Rtn++;
        break;
      case 36:
        if (pW) {
          Sys_heap_free(&Sys_heap, pW);
          pW = 0;
          pW = 0;
        }
        break;
      }
      Card_disp_func[mp->Step](mp);
      Mcard_p->Cdisp++;
      Moji_trans_main();
      Sys_render(0);
    }
    Moji_init();
    if (Sys_work.Flg & SYSF_RESET) {
      Sys_reset_ck(0);
    }
  }
}
