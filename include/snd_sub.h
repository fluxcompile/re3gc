#ifndef SND_SUB_H
#define SND_SUB_H

#include "types.h"

void *Snd_malloc(ulong len);
void Snd_free(void *addr);
long Snd_common_load_wait(void);
long SndLoadBGM(long type, long no);
long SndSyncLoadBGM(void);
long SndLoadVoice(char *name);
long SndOutputMode(long mono);
long SndPlayVoice(void);
long SndStopVoice(void);
long SndCheckPlayVoice(void);
long SndUpdateBgmParam(long type);
long SndAllKeyOffSE(void);
long SndChangeBGMVolume(void);
long SndGetMaxBGMVolume(long type);
long SndClearZeroFlag(long type, long no);
long SndSetLoadNo(long type, long no);
long SndSetRequest(long type, long idx, long ch);
long SndAllPop(void);
long SndSubPop(void);
long SndSEPop(void);
long SndLoadThreadWait(void);
void *SndLoadData(long type, long no, ulong *pSize);
void *SndSyncLoadData(ulong *pSize);
long SndAllFadeOutSE(void);
void *Snd_upload_cb(ulong offset, ulong bytes);

#endif
