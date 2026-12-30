#ifndef MISC_BGM_H
#define MISC_BGM_H

#include "types.h"
#include "gte_types.h"

void Mem_copy(void *dst, void *src, ulong n);
long Life_bonus_ck(void);
char Lang_get(void);
long Blood_off_ck(void);
long Head_lost_ck(void);
void fn_8000D260(void);
void CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void Melt(uchar *pSrc, uchar *pDst);
void Memclr(void *p, long n);
void Memcpy(void *dst, void *src, ulong n);
long Jill_costume_get(void);
long Rdt_a_ck(void);
long Region_ck(void);
void Prog_init_non(void);
long Misc_CutVolumeChange(long Room, long No, long Type);
void Misc_BgmFileRead(char *pName, long Type);
void Misc_BgmPlay(long Type, long No);
void Misc_BgmPause(long Type);
void Misc_BgmSetPosition(long Type, long No, long Pos);
long Misc_BgmSetVol(long Type, long No, long Vol);
void Misc_BgmGetVol(long Type, long No, long Vol);
void Misc_BgmFadeVol(long Type, long Vol, long Mode);
void Misc_BgmResetPosition(long Type);
void Misc_BgmEventCheck(long Flg);
void fn_8000D25C(void);

#endif
