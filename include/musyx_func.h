#ifndef MUSYX_FUNC_H
#define MUSYX_FUNC_H

#include "types.h"

struct SND_HOOKS;

typedef unsigned long bool;
typedef u32 SND_VOICEID;
typedef u16 SND_FXID;

typedef enum SND_OUTPUTMODE {
  SND_OUTPUTMODE_MONO = 0,
  SND_OUTPUTMODE_STEREO,
  SND_OUTPUTMODE_SURROUND
} SND_OUTPUTMODE;

SND_VOICEID sndFXCheck(SND_VOICEID vid);
bool sndFXCtrl(SND_VOICEID vid, u8 ctrl, u8 value);
bool sndFXCtrl14(SND_VOICEID vid, u8 ctrl, u16 value);
bool sndFXKeyOff(SND_VOICEID vid);
SND_VOICEID sndFXStartEx(SND_FXID fid, u8 vol, u8 pan, u8 studio);
long sndInit(uchar voices, uchar music, uchar sfx, uchar studios, ulong flags, ulong aramSize);
void sndMasterVolume(uchar volume, ushort time, uchar music, uchar fx);
void sndOutputMode(SND_OUTPUTMODE output);
int sndPopGroup(void);
bool sndPushGroup(void *prj_data, u16 gid, void *samples, void *sdir, void *pool);
void sndQuit(void);
void sndSetHooks(struct SND_HOOKS *hooks);
void sndSetSampleDataUploadCallback(void *(*callback)(ulong, ulong), ulong chunkSize);
void sndStreamARAMUpdate(u32 stid, u32 off1, u32 len1, u32 off2, u32 len2);
ulong sndStreamActivate(ulong id);
ulong sndStreamAllocEx(uchar prio, void *buf, ulong samples, ulong frq, uchar vol, uchar pan, uchar span, uchar auxa,
                       uchar auxb, uchar studio, ulong flags, ulong (*cb)(void *, ulong, void *, ulong, ulong),
                       ulong user, void *adpcm);
ulong sndStreamAllocLength(ulong frq, ulong flags);
void sndStreamDeactivate(ulong id);
void sndStreamFree(ulong id);
void sndStreamFrq(ulong id, ulong frq);
void sndStreamMixParameter(ulong id, uchar vol, uchar pan, uchar span, uchar auxa);
void sndStreamMixParameterEx(ulong id, uchar vol, uchar pan, uchar span, uchar auxa, uchar auxb);
void sndVolume(uchar volume, ushort time, uchar group);

#endif
