#include "types.h"
#include "game_work.h"
#include "em_work.h"
#include "snd_work.h"
#include "debug_print.h"
#include "gte_types.h"
#include "byteorder.h"
#include "sys_flg.h"
#include "libgte.h"
#include "sound.h"
#include "snd_sub.h"
#include "msl_func.h"
#include "snd_emu.h"
#include "sub_bgm.h"
#include "os_func.h"

/* BGM control (the Misc_* functions), the Melt decompressor and small helpers. */

/* One BGM file entry in the tables below (three per file). */
typedef struct {
  char *Name;
  short Condition;
  short Loop_flg;
  long Loop_start; /* in samples at 44100 Hz */
  long Loop_end;
} BGM_FILE; /* 0x10 */

/* BGM control: three groups of three at Bgm_ctl_work (main, sub 0, sub 1). */
typedef struct {
  short No;
  short Condition;
  short Position;
  short Mode;
  short Loop_flg;
  long Loop_start; /* in bytes (16-bit samples) */
  long Loop_end;
  long Vol;
  ulong Play_ret; /* 0: the BGM did not start */
} BGM_CTL; /* 0x1C */

#define Bgm_ctl ((BGM_CTL (*)[3])Bgm_ctl_work)

void CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void Melt(uchar *pSrc, uchar *pDst);
void Memclr(void *p, long n);
void Mem_copy(void *dst, void *src, ulong n);
void Memcpy(void *dst, void *src, ulong n);
long Jill_costume_get(void);
long Life_bonus_ck(void);
long Rdt_a_ck(void);
char Lang_get(void);
long Blood_off_ck(void);
long Head_lost_ck(void);
long Region_ck(void);
void Prog_init_non(void);
long Misc_CutVolumeChange(long Room, long No, long Type);
void Misc_BgmFileRead(char *pName, long Type);
void Misc_BgmCtlInit(long Type);
void Misc_set_tbl(long Type, long No, long unk);
long Misc_Change_hextodec(char *p);
void Misc_BgmPlay(long Type, long No);
void Misc_BgmPause(long Type);
void Misc_BgmSetPosition(long Type, long No, long Pos);
long Misc_BgmSetVol(long Type, long No, long Vol);
void Misc_BgmGetVol(long Type, long No, long Vol);
void Misc_BgmFadeVol(long Type, long Vol, long Mode);
void Misc_BgmResetPosition(long Type);
void Misc_SetFile(long Type, BGM_FILE *pFile, BGM_CTL *pCtl, long No);
void Misc_BgmEventCheck(long Flg);
void fn_8000D25C(void);
void fn_8000D260(void);

extern unsigned char Bgm_ctl_work[];
extern long Misc_BgmEventCnt;

/* One entry per BGM number: three files each. */
BGM_FILE Bgm_main_tbl[0x40][3] = {
  {{"MAIN00", 0, 1, 0xb7425, 0x2c0277}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN01", 0, 1, 0x0, 0x3e1a0a}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN02", 0, 1, 0x0, 0x31c583}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN03", 0, 1, 0x0, 0x31c50f}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN04", 0, 1, 0x0, 0x71dba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN05", 0, 1, 0xdc77, 0xfd76d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN06", 0, 1, 0x0, 0x1f8140}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN07", 0, 1, 0x0, 0x201878}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN08", 0, 1, 0x0, 0x5660}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"OTHER_01", 1, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN0A", 0, 1, 0x0, 0x3607b6}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0B", 0, 1, 0xa19aa, 0x3277e0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0B", 0, 1, 0xa19aa, 0x3277e0}, {"MAIN14", 1, 1, 0x9fa, 0x1c647}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN0D", 0, 1, 0x25de, 0x6e0e0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0E", 0, 1, 0xa1c3f, 0x328024}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0F_0", 0, 1, 0x6b39e, 0x7b245}, {"MAIN0F_1", 0, 1, 0xc64, 0x10b0b}, {"", 0, 0, 0x0, 0x0}},
  {{"SBB_17", 0, 1, 0x0, 0x1cbd60}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN11", 0, 1, 0xb19a, 0xfd820}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN05", 0, 1, 0xdc77, 0xfd76d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN13", 0, 1, 0x0, 0x167740}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN14", 1, 1, 0x9fa, 0x1c647}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0D", 0, 1, 0x25de, 0x6e0e0}, {"OTHER_02", 1, 1, 0x2a90, 0x25932}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN16_0", 1, 1, 0x3c7, 0x17b61}, {"MAIN16_1", 1, 1, 0x2119, 0x18ba7}, {"MAIN16_2", 1, 1, 0x225a, 0x1a20f}},
  {{"MAIN17", 0, 1, 0x8f781, 0x2cdc8d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN18", 0, 1, 0x0, 0x246059}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN19", 0, 1, 0x31f42, 0x34d44b}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN1A", 0, 1, 0x0, 0x403a6c}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN1B", 0, 1, 0x0, 0x143500}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"OTHER_03", 1, 1, 0xcd3, 0x8ed6}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN1D", 0, 1, 0x0, 0x316500}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"OTHER_01", 1, 1, 0x2422, 0x6dbba}, {"OTHER_03", 1, 1, 0xcd3, 0x8ed6}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"OTHER_01", 1, 1, 0x2422, 0x6dbba}, {"OTHER_03", 1, 1, 0xcd3, 0x8ed6}},
  {{"MAIN20_0", 1, 1, 0xf8aa, 0xfa276}, {"MAIN20_1", 1, 1, 0x579, 0xe38c}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN21", 0, 1, 0x56b, 0xe288}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 0, 1, 0x7de5, 0xf6300}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN23", 1, 1, 0xe745, 0xb3f97}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN24_0", 1, 1, 0x0, 0x2055c}, {"MAIN24_1", 1, 1, 0x0, 0x2055a}, {"", 0, 0, 0x0, 0x0}},
  {{"OTHER_01", 2, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"OTHER_03", 1, 1, 0xcd3, 0x8ed6}, {"", 0, 0, 0x0, 0x0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"SBB_44", 1, 1, 0x80c, 0x68d1}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN05", 1, 1, 0xdc77, 0xfd76d}, {"OTHER_04", 1, 1, 0x6490, 0x101b82}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN29", 0, 1, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN2A_0", 1, 1, 0x2a85, 0x29913b}, {"MAIN2A_1", 1, 1, 0x1f28, 0x28587b}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN2B_0", 1, 1, 0xc3f, 0xb8ce}, {"MAIN2B_1", 1, 1, 0x2046, 0x224a6}, {"", 0, 0, 0x0, 0x0}},
  {{"MAIN2C", 0, 1, 0x0, 0x27824a}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN2D", 0, 1, 0x0, 0x2acad4}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_01", 2, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_01", 2, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN30_0", 0, 1, 0x26a38, 0x2959d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 0, 1, 0x7de5, 0xf6300}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN32", 0, 1, 0x0, 0xe5e30}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN33", 0, 1, 0x0, 0x163377}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN34", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN35", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN36", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN37", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN38", 0, 1, 0x0, 0xd9d34}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN39", 0, 1, 0x0, 0x15784d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3A", 0, 1, 0x0, 0x1c1f5a}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3B", 0, 1, 0x49a60, 0x287438}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3C", 0, 1, 0x0, 0xe54ae}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3D", 0, 1, 0x0, 0xd79c7}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3E", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN3F", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
};

BGM_FILE Bgm_sub0_tbl[0x2d][3] = {
  {{"SBB_00", 0, 1, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_02", 0, 1, 0x14d7a6, 0x29abf9}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_03", 0, 1, 0x0, 0xf6561}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_05", 0, 1, 0x1b8135, 0x43d971}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN0b", 0, 1, 0xa19aa, 0x3277e0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN04", 0, 1, 0x0, 0x71dba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_09", 0, 1, 0x73f33, 0xd227d}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_01", 1, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_0E", 0, 1, 0x80d8f, 0x183bd1}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_12", 0, 1, 0x0, 0x6bc75}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN14", 1, 1, 0x9fa, 0x1c647}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN04", 0, 1, 0x0, 0x71dba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_17", 0, 1, 0x0, 0x1cbd60}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3F", 0, 1, 0x75cac, 0x15b425}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_1B", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_1C", 0, 1, 0xa5830, 0x112f7a}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_33", 0, 1, 0x4b200, 0x1c1ca8}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_27", 0, 1, 0x1edc, 0x31916}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_20", 4, 1, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_00", 1, 1, 0x7de5, 0xf6300}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN01", 0, 1, 0x0, 0x3e1a0a}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_23", 0, 1, 0x0, 0x93f09}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_25", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN23", 1, 1, 0xe745, 0xb3f97}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_00", 0, 1, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_2A", 0, 1, 0x931a2, 0x178d40}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_44", 1, 1, 0x80c, 0x68d1}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_1E_0", 0, 1, 0x23e, 0x5e80}, {"SBB_1E_1", 0, 1, 0x39, 0x18b47}, {"", 0, 0, 0x0, 0x0}},
  {{"SBB_2E_0", 1, 1, 0x0, 0xf71fc}, {"SBB_2E_1", 1, 1, 0x0, 0x10ada8}, {"", 0, 0, 0x0, 0x0}},
  {{"SBB_1A", 0, 1, 0x52405, 0x19ab5b}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_30", 0, 1, 0x568a0, 0x1033f1}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_44", 1, 1, 0x80c, 0x68d1}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_36", 1, 1, 0x2891, 0x392d0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3D", 0, 1, 0x19c0a, 0x20ea4}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_31", 0, 1, 0x0, 0x23eddb}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_39", 0, 1, 0x7324c, 0x16ef40}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_35", 0, 1, 0x0, 0x148051}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3B", 0, 1, 0x198fa9, 0x3f3e74}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN14", 1, 1, 0x9fa, 0x1c647}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_01", 1, 1, 0x2422, 0x6dbba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_41", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_10", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"OTHER_03", 0, 1, 0xcd3, 0x8ed6}, {"", 0, 0, 0x0, 0x0}, {0}},
};

BGM_FILE Bgm_sub1_tbl[0x2d][3] = {
  {{"SBB_01", 0, 1, 0x2694, 0xd11c0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN21", 0, 1, 0x56b, 0xe288}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_06_0", 0, 0, 0x0, 0x0}, {"SBB_06_1", 0, 1, 0x0, 0x24a9fc}, {"", 0, 0, 0x0, 0x0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_0A", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_0C", 0, 1, 0x0, 0xc9bc8}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"MAIN04", 0, 1, 0x0, 0x71dba}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_0F", 0, 1, 0x0, 0xe5cdb}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_01", 0, 1, 0x2694, 0xd11c0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_16", 0, 1, 0x5855, 0x267a5}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_18", 0, 1, 0x0, 0x15afd6}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_40", 0, 1, 0x2f6d, 0x13ddf0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_1D", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3A", 0, 1, 0x12635, 0x5aef8}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_11", 0, 1, 0x142, 0x4d37}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_24", 0, 1, 0x344f7, 0x1cbeaf}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_29", 0, 1, 0x2523, 0x138479}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_2B", 0, 1, 0x748a8, 0x1aef01}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_01", 0, 1, 0x2694, 0xd11c0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_1F", 1, 1, 0x1a8, 0x2cad}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_2F", 1, 1, 0x1ad8, 0xfd78}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_29", 0, 1, 0x2523, 0x138479}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3E", 1, 1, 0x85d, 0x7af7}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_38_1", 0, 1, 0x34230, 0x4ced2}, {"SBB_38_0", 0, 0, 0x0, 0x0}, {"SBB_38_2", 0, 0, 0x0, 0x0}},
  {{"SBB_37", 0, 1, 0x2284, 0x29398f}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_34", 0, 1, 0x0, 0x2594d4}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_3C", 0, 1, 0x0, 0x127327}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_42", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_19", 0, 0, 0x0, 0x0}, {"", 0, 0, 0x0, 0x0}, {0}},
  {{"SBB_44", 0, 1, 0x80c, 0x68d1}, {"", 0, 0, 0x0, 0x0}, {0}},
};

/* Cut volume changes: room, then three values per Type (see Misc_CutVolumeChange). */
short Misc_bgm_tbl[0x4B][10] = {
  {0x65, 0x1, 0x0, 0x2, 0x0, -1, -1, -1, -1, -1},
  {0x66, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x67, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x68, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x69, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x6a, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x6b, -1, -1, -1, -1, -1, -1, 0x0, -1, -1},
  {0x6c, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x6d, 0x1, 0x0, 0x2, -1, -1, 0x0, -1, -1, -1},
  {0x6e, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x6f, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x71, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x72, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x74, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x7f, -1, -1, -1, -1, -1, -1, 0x0, 0x1, -1},
  {0x81, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x82, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x83, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x84, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x85, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x86, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x87, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x88, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x89, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xc9, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0xcd, 0x1, 0x0, -1, -1, -1, -1, -1, -1, -1},
  {0xce, 0x1, 0x0, -1, -1, -1, -1, -1, -1, -1},
  {0xd0, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xd1, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xd2, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xd3, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xd5, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0xd6, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xd7, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0xd8, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0xda, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0xdb, 0x0, 0x1, 0x2, -1, -1, -1, -1, -1, -1},
  {0xdc, 0x0, 0x1, 0x2, -1, -1, -1, -1, -1, -1},
  {0xdf, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xe0, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0xe2, 0x1, 0x0, 0x2, -1, -1, -1, -1, -1, -1},
  {0x131, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x134, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x137, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x138, 0x0, 0x1, -1, -1, -1, 0x0, -1, -1, -1},
  {0x139, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x13b, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x13d, 0x0, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x140, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x143, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x190, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x19b, -1, -1, -1, 0x0, 0x1, -1, -1, -1, 0x0},
  {0x19c, 0x0, 0x1, -1, -1, 0x0, -1, 0x0, -1, -1},
  {0x19d, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x19e, 0x0, 0x1, -1, -1, 0x0, 0x1, 0x0, -1, -1},
  {0x19f, 0x0, 0x1, -1, -1, 0x0, 0x1, 0x0, -1, -1},
  {0x1a0, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x1a1, 0x0, 0x1, -1, -1, -1, 0x1, -1, -1, -1},
  {0x1a5, 0x1, 0x0, -1, -1, -1, -1, -1, -1, -1},
  {0x1a7, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x1f6, -1, -1, -1, 0x0, -1, -1, 0x0, -1, -1},
  {0x1f7, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x1f8, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x1fa, 0x0, 0x1, -1, -1, -1, -1, -1, -1, -1},
  {0x1fb, -1, -1, -1, 0x0, -1, -1, 0x0, -1, -1},
  {0x1fc, -1, -1, -1, -1, -1, -1, -1, -1, 0x2},
  {0x1fe, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x200, 0x0, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x202, 0x0, -1, -1, -1, -1, -1, -1, -1, -1},
  {0x204, 0x1, 0x0, -1, 0x0, -1, -1, -1, -1, -1},
  {0x27b, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x27c, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x2c7, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x2cb, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
  {0x2cc, -1, -1, -1, 0x0, -1, -1, -1, -1, -1},
};

unsigned char Bgm_ctl_work[0x100];

long Misc_BgmEventCnt;

uchar *Snd_vb_buf;

void CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2) {
  CompMatrix(m0, m1, m2);
}

void Melt(uchar *pSrc, uchar *pDst) {
  long c;
  long Ofs;
  uchar *pBack;
  long Size;
  long Count;
  uchar *p;

  Size = Get_le32(pSrc);
  p = pSrc + 4;
  Count = 0;
  DPRINTF("--- Melt - nLoop : %d pIn : %x ---\n", Size, p);
  while (Size != 0) {
    c = *p;
    p++;
    Size--;
    if (c & 0x80) {
      c &= ~0xFF80;
      do {
        c--;
        Count++;
        *pDst++ = *p++;
      } while (c != 0);
    } else {
      c <<= 8;
      c |= *p;
      p++;
      Ofs = c & ~0xF800;
      Ofs = (long)(pDst - Ofs);
      pBack = (uchar *)Ofs - 4;
      c = (c >> 11) + 2;
      do {
        c--;
        Count++;
        *pDst++ = *pBack++;
      } while (c != 0);
    }
  }
  DPRINTF("ct : %d\n", Count);
  DCFlushRange(pDst, Count);
}

char lbl_801FAA01[0x400] = {0};

char Misc_dbg_text[] = "main %d %d %d\n\0sub0 %d %d %d\n\0sub1 %d %d %d\n";

void Memclr(void *p, long n) {
  uchar *q = p;

  while (n-- > 0) {
    *q++ = 0;
  }
}

void Mem_copy(void *dst, void *src, ulong n) {
  Memcpy(dst, src, n);
}

void Memcpy(void *dst, void *src, ulong n) {
  memcpy(dst, src, n);
}

long Jill_costume_get(void) {
  return G.Jill_costume;
}

long Life_bonus_ck(void) {
  char Lang;
  long Ret;

  Lang = Lang_get();
  Ret = 1;
  if (Lang == 'j' && G.Life_bonus_flg == 0) {
    Ret = 0;
  }
  return Ret;
}

long Rdt_a_ck(void) {
  return G.Rdt_a_flg;
}

char Lang_get(void) {
  return 'u';
}

long Blood_off_ck(void) {
  return 0;
}

long Head_lost_ck(void) {
  return 1;
}

long Region_ck(void) {
  char Lang;
  long Ret;
  long Jp;

  Lang = 'u';
  Ret = 1;
  Jp = 1;
  if (Lang != 'j' && Lang != 'e') {
    Jp = 0;
  }
  if (!Jp && Lang != 'u') {
    Ret = 0;
  }
  return Ret;
}

void Prog_init_non(void) {
}

long Misc_CutVolumeChange(long Room, long No, long Type) {
  ulong i;
  long St;

  DPRINTF("--- Misc_CutVolumeChange - %d %d %d ---\n", Room, No, Type);
  St = G.Stage_no;
  if (St >= 5) {
    St -= 5;
  }
  if (Room == 0xD3 && (G.Bgm_tbl[nroom[St] + G.Room_no] & 0x3F00) >> 8 == 0x25) {
    DPRINTF("battle---\n");
    return 0;
  }
  if (Room == 0xD7 && Snd.Snd_seq_data[1].file_id == 0xC && Type == 1 && No == 0) {
    DPRINTF("ROOM 20f Macro 0\n");
    return 0;
  }
  if (Room == 0x87 && No == 2 && Type == 0 && Snd.Snd_seq_data[0].file_id == 0x26) {
    DPRINTF("123 chaser event(macro6/7) water\n");
    return 1;
  }
  for (i = 0; i < 0x4B; i++) {
    if (Room == Misc_bgm_tbl[i][0]) {
      if (Type == 0) {
        return (&Misc_bgm_tbl[i][No])[1];
      } else if (Type == 1) {
        return (&Misc_bgm_tbl[i][No])[4];
      } else if (Type == 2) {
        return (&Misc_bgm_tbl[i][No])[7];
      }
    }
  }
  return -2;
}

void Misc_BgmFileRead(char *pName, long Type) {
  long i;
  long No = -1;
  long unk = -1;
  char Buf[0x80] = {0};

  DPRINTF("--- Misc_BgmFileRead - %s %d ---\n", pName, Type);
  Misc_BgmCtlInit(Type);
  for (i = strlen(pName); i > 0; i--) {
    if (pName[i] == '.') {
      memcpy(Buf, pName + i - 2, 2);
    }
  }
  No = Misc_Change_hextodec(Buf);
  Misc_set_tbl(Type, No, unk);
}

void Misc_BgmCtlInit(long Type) {
  long i;
  BGM_CTL Init = {-1, -1, -1, -1, -1, -1, -1, -1, 0};

  if (Type == 0) {
    for (i = 0; i < 3; i++) {
      memcpy(&Bgm_ctl[0][i], &Init, sizeof(BGM_CTL));
    }
  } else {
    for (i = 0; i < 3; i++) {
      memcpy(&Bgm_ctl[1][i], &Init, sizeof(BGM_CTL));
      memcpy(&Bgm_ctl[2][i], &Init, sizeof(BGM_CTL));
    }
  }
}

void Misc_set_tbl(long Type, long No, long unk) {
  BGM_FILE *pFile;
  BGM_CTL *pCtl;
  DPRINTF("--- Misc_set_tbl - %d %d %d ---\n", Type, No, unk);
  if (Type == 0) {
    if (No <= 0x3F) {
      pFile = Bgm_main_tbl[No];
      pCtl = Bgm_ctl[0];
      Misc_SetFile(Type, pFile, pCtl, No);
      DPRINTF("main bgm file name : %s\n", pFile->Name);
    }
  } else if (Type == 1 && No <= 0x2C) {
    pFile = Bgm_sub0_tbl[No];
    pCtl = Bgm_ctl[1];
    Misc_SetFile(Type, pFile, pCtl, No);
    pFile = Bgm_sub1_tbl[No];
    pCtl = Bgm_ctl[2];
    Misc_SetFile(Type + 1, pFile, pCtl, No);
  }
}

long Misc_Change_hextodec(char *p) {
  char c;
  long Ret;
  long Mul;
  long i;

  DPRINTF("--- Misc_Change_hextodec - %s ---\n", p);
  Ret = 0;
  Mul = 0x10;
  for (i = 0; i < 2; i++) {
    c = *p;
    if (c >= '0' && c <= '9') {
      c = c - '0';
      Ret += c * Mul;
    } else if (c >= 'A' && c <= 'F') {
      c = c - 'A';
      Ret += (c + 10) * Mul;
    } else if (c >= 'a' && c <= 'f') {
      c = c - 'a';
      Ret += (c + 10) * Mul;
    }
    p++;
    Mul = 1;
  }
  return Ret;
}

void Misc_BgmPlay(long Type, long No) {
  BGM_CTL *pCtl;
  long i;

  DPRINTF("--- Misc_BgmPlay - %d %d ---\n", Type, No);
  if (Type == 0) {
    pCtl = Bgm_ctl[0];
    DPRINTF("taget MAIN BGM\n");
  } else if (Type == 1) {
    pCtl = Bgm_ctl[1];
    DPRINTF("target SUB0 BGM\n");
  } else if (Type == 2) {
    pCtl = Bgm_ctl[2];
    DPRINTF("target SUB1 BGM\n");
  }
  if (No == -1) {
    for (i = 0; i < 3; i++) {
      DPRINTF("condition : %d\n", pCtl->Condition);
      DPRINTF("position  : %d\n", pCtl->Position);
      DPRINTF("mode      : %d\n", pCtl->Mode);
      DPRINTF("volume : %d bgm count : %d\n", pCtl->Vol, i);
      if ((pCtl->Mode != 1 && pCtl->Position >= 0 && pCtl->Condition >= 0) || (pCtl->Mode == 1 && pCtl->Condition == 2)) {
        if ((pCtl->Play_ret = SndPlayBGM(Type, i)) == 0) {
          DPRINTF("bgm play failed.\n");
        }
        pCtl->Mode = 1;
      } else if (pCtl->Mode == 1) {
        PSE_SeqChannelSetVolume(i + Type * 3 + 1, -1);
      } else {
        DPRINTF("no play %d %d %d %d %d\n", i, pCtl->Mode != 1, pCtl->Position >= 0, pCtl->Mode == 1, pCtl->Condition == 2);
      }
      pCtl++;
    }
  } else {
    for (i = 0; i < No; i++) {
      pCtl++;
    }
    if ((pCtl->Mode != 1 && pCtl->Position >= 0 && pCtl->Condition >= 0) || (pCtl->Mode == 1 && pCtl->Condition == 2)) {
      if ((pCtl->Play_ret = SndPlayBGM(Type, i)) == 0) {
        DPRINTF("bgm play failed.\n");
      }
      pCtl->Mode = 1;
    } else if (pCtl->Mode == 1) {
      PSE_SeqChannelSetVolume(No + Type * 3 + 1, -1);
    }
  }
}

void Misc_BgmPause(long Type) {
  BGM_CTL *pCtl;
  long i;

  DPRINTF("--- Misc_BgmPause - %d ---\n", Type);
  if (Type == 0) {
    pCtl = Bgm_ctl[0];
  } else if (Type == 1) {
    pCtl = Bgm_ctl[1];
  } else if (Type == 2) {
    pCtl = Bgm_ctl[2];
  }
  for (i = 0; i < 3; i++) {
    if (pCtl->Condition > -1 && pCtl->Mode == 1) {
      DPRINTF("bgm pause\n");
      SndPauseBGM(Type);
      pCtl->Mode = 0;
    }
    pCtl++;
  }
  if ((Bgm_ctl[2][0].No == 0 || Bgm_ctl[2][0].No == 0xF || Bgm_ctl[2][0].No == 0xC || Bgm_ctl[2][0].No == 0x1A ||
       Bgm_ctl[2][0].No == 0x1C) &&
      Type == 2 && PL->Life > 0) {
    DPRINTF("%d %x %d??????????????????????????????????????????????????????????\n", G.Stage_no, G.Room_no, G.Cut_no);
    if (G.Stage_no == 1 && G.Room_no == 0xF && G.Cut_no == 4) {
      set_sbb_vol(1, 75, 127);
    }
    pCtl = Bgm_ctl[1];
    DPRINTF("bctl->index : %d\n", pCtl->No);
    if (pCtl->No == 0 || pCtl->No == 0x1A) {
      PSE_SeqChannelSetVolume(4, -1);
    } else {
      PSE_SeqChannelSetVolume(4, -1);
    }
    Snd.Bgm[1].Play = 0;
    Snd.Bgm[1].Stop = 0;
    pCtl->Mode = 2;
  }
}

void Misc_BgmSetPosition(long Type, long No, long Pos) {
  BGM_CTL *pCtl;
  long i;

  DPRINTF("--- Misc_BgmSetPosition - %d %d %d ---\n", Type, No, Pos);
  switch (Type) {
  case 0:
    pCtl = Bgm_ctl[0];
    break;
  case 1:
    pCtl = Bgm_ctl[1];
    break;
  case 2:
    pCtl = Bgm_ctl[2];
    break;
  }
  if (No == -1) {
    for (i = 0; i < 3; i++) {
      pCtl->Position = Pos;
      pCtl++;
    }
  } else {
    pCtl += No;
    pCtl->Position = Pos;
  }
}

long Misc_BgmSetVol(long Type, long No, long Vol) {
  BGM_CTL *pCtl;
  long Ret;

  DPRINTF("--- Misc_BgmSetVol - %d %d %d ---\n", Type, No, Vol);
  if (Type == 0) {
    pCtl = Bgm_ctl[0];
  } else if (Type == 1) {
    pCtl = Bgm_ctl[1];
  } else if (Type == 2) {
    pCtl = Bgm_ctl[2];
  }
  if (No > 0) {
    pCtl += No;
  }
  if (pCtl->Condition < 0) {
    DPRINTF("no read\n");
    return 0;
  }
  if (pCtl->Position == 1 && No == -1) {
    DPRINTF("set scr\n");
    return 0;
  }
  pCtl->Position = No >= 0 ? 1 : 0;
  if (pCtl->Position == 1) {
    Vol = PSE_SeqChannelSetVolume(No + 1 + Type * 3, Vol);
    Vol = Vol * Vol;
    Ret = 1;
  } else {
    Vol = PSE_SeqChannelSetVolume(Type * 3 + 1, Vol);
    Vol = Vol * Vol;
    Ret = 0;
  }
  DPRINTF("bgm volume : type %d vol %d result volume? %d\n", Type, Vol, Vol * 0x7F / 0x3FFE);
  pCtl->Vol = Vol;
  return Ret;
}

void Misc_BgmGetVol(long Type, long No, long Vol) {
  BGM_CTL *pCtl;

  DEBUG_PRINT("--- Misc_BgmGet(set)Vol - %d %d ---\n", Type, No);
  switch (Type) {
  case 0:
    pCtl = &Bgm_ctl[0][No];
    break;
  case 1:
    pCtl = &Bgm_ctl[1][No];
    break;
  case 2:
    pCtl = &Bgm_ctl[2][No];
    break;
  }
  DPRINTF("Misc_BgmGet(set)Vol : %d[%d] = %d\n", Type, No, Vol * Vol);
  pCtl->Vol = Vol * Vol;
}

void Misc_BgmFadeVol(long Type, long Vol, long Mode) {
  BGM_CTL *pCtl;
  long i;

  DPRINTF("--- Misc_BgmFadeVol - %d %d %d ---\n", Type, Vol, Mode);
  if (Type == 0) {
    pCtl = Bgm_ctl[0];
  } else if (Type == 1) {
    pCtl = Bgm_ctl[1];
  } else if (Type == 2) {
    pCtl = Bgm_ctl[2];
  }
  for (i = 0; i < 3; i++) {
    if (pCtl->Condition > -1 && pCtl->Mode == 1) {
      if ((Mode == 0 && pCtl->Vol < Vol) || (Mode == 1 && pCtl->Vol > Vol)) {
        DPRINTF("bctl->vol : %d vol : %d\n", pCtl->Vol, Vol);
        DPRINTF("fade volume : %d\n", Vol);
        PSE_SeqChannelSetVolume(i + 1 + Type * 3, Vol);
        pCtl->Vol = Vol;
      }
    }
    pCtl++;
  }
}

void Misc_BgmResetPosition(long Type) {
  BGM_CTL *pCtl;
  long i;

  if (Type == 0) {
    pCtl = Bgm_ctl[0];
  } else if (Type == 1) {
    pCtl = Bgm_ctl[1];
  } else if (Type == 2) {
    pCtl = Bgm_ctl[2];
  }
  for (i = 0; i < 3; i++) {
    if ((pCtl->Mode == 1 && pCtl->Loop_flg == 1) || (pCtl->Mode == -1 && pCtl->Position == 1)) {
      pCtl->Loop_flg == 1;
      if (pCtl->Mode == 1) {
        pCtl->Mode = 1;
      }
      pCtl->Position = 0;
    }
    pCtl++;
  }
}

void Misc_SetFile(long Type, BGM_FILE *pFile, BGM_CTL *pCtl, long No) {
  long i;
  char *pDir = "/data_a/sound/";
  long Bank[3] = {SND_LOAD_MAIN_BGM, SND_LOAD_SUB_BGM, 7};

  DPRINTF("--- Misc_SetFile - %d %d ---\n", Type, No);
  SndLoadBGM(Bank[Type], No);
  for (i = 0; i < 3; i++) {
    pCtl->No = No;
    pCtl->Condition = pFile->Condition;
    pCtl->Loop_flg = pFile->Loop_flg;
    pCtl->Loop_start = pFile->Loop_start * 2;
    pCtl->Loop_end = pFile->Loop_end * 2;
    pFile++;
    pCtl++;
  }
}

void Misc_BgmEventCheck(long Flg) {
  DPRINTF("--- Misc_BgmEventCheck - %d %d %d ---\n", Flg);
  if (Flg == 0) {
    Misc_BgmEventCnt = 0;
  }
  if (Misc_BgmEventCnt >= 0) {
    if (Misc_BgmEventCnt > 3) {
      if (!(G.System_flg & SYS_DOOR_DEMO)) {
        Snd_se_stad(0x20B, 0, 0, 0);
      }
      Misc_BgmEventCnt = 0;
    } else {
      Misc_BgmEventCnt++;
    }
  }
}

void fn_8000D25C(void) {
}

void fn_8000D260(void) {
}
