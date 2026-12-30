#ifndef SND_EMU_H
#define SND_EMU_H

#include "types.h"
#include "game_work.h"
#include "os_types.h"
#include "snd_work.h"

struct SpuReverbAttr;
struct SpuVoiceAttr;

/* Work of the sound player (snd_emu.c, snd_sub.c). */

typedef struct SND_HOOKS {
  void *(*malloc)(ulong len);
  void (*free)(void *addr);
} SND_HOOKS;

typedef struct SSW_VOICE {
  long Vol_l;      /* 0x00 */
  long Vol_r;      /* 0x04 */
  ulong Id;        /* 0x08 MusyX voice id */
  uchar Vol;       /* 0x0C */
  uchar pad0D[3];
  long Pitch;      /* 0x10 */
  long Pan;        /* 0x14 */
  long Prog;       /* 0x18 */
  signed char Stat; /* 0x1C */
  uchar Restart;   /* 0x1D restart after SndAllKeyOffSE */
  short Rs_vol;    /* 0x1E */
  long Rs_prog;    /* 0x20 */
} SSW_VOICE;

typedef struct SSW_BGM {
  char Name[0xE];    /* 0x00 sound bank name */
  uchar Sbb_no;      /* 0x0E, 0 sub0, 1 sub1 (get_sbb_no) */
  char Flag;         /* 0x0F zero-volume start */
  signed char State; /* 0x10 fade state */
  signed char Timer; /* 0x11 */
  uchar pad12[2];
  ulong Id;          /* 0x14 */
  ushort Data_id;    /* 0x18 */
  short Base_vol;    /* 0x1A */
  short Vol;         /* 0x1C */
  short Vol_save;    /* 0x1E */
  short Fade_step;   /* 0x20 */
  short Fade_vol;    /* 0x22 */
  long Pan;          /* 0x24 */
} SSW_BGM;

/* Fields of another work used here. */
typedef struct SSW_STREAM {
  uchar pad00[0xDC];
  void *pBuf0;     /* 0x0DC */
  uchar padE0[0x28];
  long Status;     /* 0x108 2 while playing */
  long Base_vol;   /* 0x10C */
  long Vol;        /* 0x110 */
  long Vol_save;   /* 0x114 */
  long Pan;        /* 0x118 */
  long Flag;       /* 0x11C zero-volume start */
  long Sbb_no;     /* 0x120, as in the sub BGM: 0 sub0, 1 sub1 (get_sbb_no) */
  ulong Id_l;      /* 0x124 left sndStream id */
  uchar pad128[8];
  void *pBuf1;     /* 0x130 */
  ulong Id_r;      /* 0x134 right sndStream id */
  uchar pad138[8];
  void *pBuf2;     /* 0x140 */
  uchar pad144[4];
} SSW_STREAM;

typedef struct SSW_MUSYX {
  long Flag;       /* 0x00 loaded */
  ulong Size;      /* 0x04 */
  char Name[0x40]; /* 0x08 */
  void *pool;      /* 0x48 */
  void *Proj;      /* 0x4C */
  void *Sdir;      /* 0x50 */
  uchar pad54[4];
} SSW_MUSYX;

/* Argument of the load thread. */
typedef struct SSW_LOAD {
  char Name[0x104];        /* 0x000 */
  long Type;               /* 0x104 */
  long Prio;               /* 0x108 */
  long No;                 /* 0x10C */
  ulong *pSize;            /* 0x110 */
  void *Result;            /* 0x114 */
} SSW_LOAD;

/* Sound system work. */
typedef struct SSW {
  long Init;               /* 0x0000 */
  long Read_err;           /* 0x0004 */
  long Se_id_no;           /* 0x0008 */
  long Se_fade;            /* 0x000C */
  uchar pad0010[4];
  long Se_fade_vol;        /* 0x0014 */
  long Se_id[48];          /* 0x0018 */
  ulong Read_pos;          /* 0x00D8 */
  DVDFileInfo Fi;          /* 0x00DC */
  OSThread Thread;         /* 0x0118 load thread */
  SSW_LOAD Load;           /* 0x0428 its argument */
  uchar Stack[0x1000];     /* 0x0540 its stack */
  long Rev_mode;           /* 0x1540 */
  long Rev_on;             /* 0x1544 */
  long Rev_depth_l;        /* 0x1548 */
  long Rev_depth_r;        /* 0x154C */
  SSW_VOICE voice[24];     /* 0x1550 */
  uchar Vol_tbl[0x100];    /* 0x18B0 volume per request no */
  long Bgm_no[4];          /* 0x19B0 */
  long Sub_stream;         /* 0x19C0 */
  long Main_bank;          /* 0x19C4 */
  long Sub_bank;           /* 0x19C8 */
  long Main_on;            /* 0x19CC */
  SSW_BGM bgm[3];          /* 0x19D0 main BGMs */
  SSW_BGM sub[4];          /* 0x1A48 sub BGMs */
  SSW_STREAM st[2];        /* 0x1AE8 */
  signed char Suspend[3];  /* 0x1D78 main BGMs */
  signed char Sub_suspend[4]; /* 0x1D7B sub BGMs */
  char Main_file[0xE];     /* 0x1D7F */
  char Sub_file[0xF];      /* 0x1D8D */
  long Master_vol;         /* 0x1D9C */
  long Bgm_vol;            /* 0x1DA0 */
  long Se_vol;             /* 0x1DA4 */
  long Fade_out;           /* 0x1DA8 */
  long Fade_cnt;           /* 0x1DAC */
  long Fade_vol;           /* 0x1DB0 */
  long Load_flg[5];        /* 0x1DB4 */
  uchar pad1DC8[0x1DE8 - 0x1DC8];
  void *Buf;               /* 0x1DE8 read buffer */
  SSW_MUSYX musyx[13];     /* 0x1DEC */
  long *Id_tbl[9];         /* 0x2264 request table per load type */
  long Pop_cnt;            /* 0x2288 */
  long Voice_loaded;       /* 0x228C */
  long Voice_no;           /* 0x2290 */
  ulong Voice_id;          /* 0x2294 */
  uchar pad2298[8];
} SSW;

extern SSW ssw;
void SpuInit(void);
void SpuSetCommonAttr(void *pAttr);
void SpuSetTransferMode(long mode);
long SpuSetReverbModeParam(struct SpuReverbAttr *attr);
long SpuSetReverb(long on_off);
long SpuReserveReverbWorkArea(long a);
long SpuClearReverbWorkArea(long Mode);
long SpuSetReverbDepth(struct SpuReverbAttr *attr);
void SpuSetVoiceVolume(long voice, short l, short r);
long SpuGetKeyStatusRange(long min, long max, char *status);
void SpuSetKey(long on, ulong voice_bit);
long SpuSetReverbVoice(long On, ulong Voice);
void SpuSetVoiceAttr(struct SpuVoiceAttr *attr);
void SpuSetVoicePitch(long voice, ushort pitch);
long SpuSetTransferStartAddr(uchar *addr);
long SpuWrite(void *pAddr, ulong Size);
long SpuIsTransferCompleted(long Flag);
long SndPlayBGM(long type, long no);
long SndPauseBGM(long type);
long SndFadeMove(long mode, long Unused);
long Murphy_bgm_fade(void);
long SndSetPan(long type, long no, long pan);
long SndAllBGMSuspend(void);
long SndAllBGMResume(void);
long PSE_SeqChannelSetVolume(long ch, long vol);

#endif
