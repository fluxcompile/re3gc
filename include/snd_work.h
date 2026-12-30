#ifndef SND_WORK_H
#define SND_WORK_H

/* The sound player work (Snd, 0xB94 bytes): banks, BGM sequences, voices and requests. */

#include "types.h"

typedef struct SND_PTR {
  uchar *p;                 /* 0x00 */
  uchar *pVag_attr;         /* 0x04 */
} SND_PTR;

typedef struct SND_VAB {
  short Id;                 /* 0x00 */
  ushort Size;              /* 0x02 */
  uchar *p;                 /* 0x04 */
} SND_VAB;

typedef struct SND_CH {
  ulong Voice_mask;         /* 0x00 */
  ushort Bend;              /* 0x04 */
  uchar Prog;               /* 0x06 */
  uchar Vol;                /* 0x07 */
  uchar Cc_pan;             /* 0x08 */
  uchar Pan;                /* 0x09 */
  uchar Cc_vol;             /* 0x0A */
  uchar Velo_vol;           /* 0x0B */
  uchar Key;                /* 0x0C */
  uchar Tone;               /* 0x0D */
  uchar Vab_id;             /* 0x0E */
  uchar Seq;                /* 0x0F */
} SND_CH;

/* A VH program entry (0x10 bytes). */
typedef struct SND_PROG {
  uchar Tones;              /* 0x00 */
  uchar Vol;                /* 0x01 */
  uchar Prior;              /* 0x02 */
  uchar Mode;               /* 0x03 */
  uchar Pan;                /* 0x04 */
  uchar Reserved0;          /* 0x05 */
  short Attr;               /* 0x06 */
  ulong Reserved1;          /* 0x08 */
  ulong Reserved2;          /* 0x0C */
} SND_PROG;

typedef struct SND_VH {
  ulong Vb_size;            /* 0x00, bytes of the .vb file */
  ulong Vh_size;            /* 0x04, bytes of this header */
  ulong Vag_ofs;            /* 0x08, offset of the sample address table */
  ulong Tone_max;           /* 0x0C, tone slots per program */
  ushort Reserved0;         /* 0x10 */
  ushort Ps;                /* 0x12, programs */
  ushort Ts;                /* 0x14, tones */
  ushort Vs;                /* 0x16, samples */
  uchar Vol;                /* 0x18 */
  uchar Pan;                /* 0x19 */
  uchar Attr1;              /* 0x1A */
  uchar Attr2;              /* 0x1B */
  ulong Reserved1;          /* 0x1C */
  SND_PROG Prog[128];       /* 0x20 */
} SND_VH;

typedef struct SND_BGM {
  uchar *pVh;               /* 0x00 */
  uchar *p;                 /* 0x04, sequence read pointer */
  uchar *pTop;              /* 0x08 */
  ulong Time;               /* 0x0C, delta time to the next event */
  ulong Tick_ns;            /* 0x10, nanoseconds per tick */
  ulong Tick_ns2;           /* 0x14, copy of Tick_ns */
  ulong Repeat;             /* 0x18 */
  uchar pad1C[4];           /* 0x1C */
  long Bank;                /* 0x20 */
  short Vab_id;             /* 0x24 */
  short No;                 /* 0x26 */
  uchar pad28[3];           /* 0x28 */
  uchar Ch_no;              /* 0x2B, channel of the current event */
  uchar Play;               /* 0x2C */
  uchar Stop;               /* 0x2D */
  uchar Nrpn;               /* 0x2E */
  uchar Loop_flg;           /* 0x2F */
  uchar Loop_cnt;           /* 0x30 */
  uchar pad31[3];           /* 0x31 */
  uchar *pLoop;             /* 0x34 */
  uchar Fade;               /* 0x38 */
  uchar pad39[3];           /* 0x39 */
  ulong Vol;                /* 0x3C */
  ulong Step;               /* 0x40 */
  uchar *pReq_data;         /* 0x44 */
  long Req_ch;              /* 0x48 */
  long Req_bank;            /* 0x4C */
  long Req_repeat;          /* 0x50 */
  uchar Req_flg;            /* 0x54 */
  uchar pad55;              /* 0x55 */
  ushort Resolution;        /* 0x56 */
  uchar pad58[4];           /* 0x58 */
  SND_CH Ch[16];            /* 0x5C */
} SND_BGM;

typedef struct SND_BGM_BANK {
  uchar file_id;            /* 0x00 */
  uchar unk1;               /* 0x01 */
  uchar pad2[2];            /* 0x02 */
  uchar *p;                 /* 0x04 */
} SND_BGM_BANK;

typedef struct SND_POS {
  long x;                   /* 0x00 */
  long y;                   /* 0x04 */
  long z;                   /* 0x08 */
  long pad;                 /* 0x0C */
} SND_POS;

typedef struct SND_REQ {
  long Pan;                 /* 0x00 */
  long Att;                 /* 0x04 */
  SND_POS Pos;              /* 0x08 */
  short Note_add;           /* 0x18 */
  short Vol_add;            /* 0x1A */
  ushort Se_no;             /* 0x1C */
  uchar Pan_type;           /* 0x1E */
  uchar Vab_id;             /* 0x1F */
} SND_REQ;

typedef struct SND_VOICE {
  uchar *pSe;               /* 0x00 */
  ulong Age;                /* 0x04, the oldest voice is reused first */
  short VolR;               /* 0x08 */
  short VolL;               /* 0x0A */
  short Base_volL;          /* 0x0C */
  short Base_volR;          /* 0x0E */
  short Ch_vol;             /* 0x10 */
  short Vab_id;             /* 0x12 */
  ushort Bend;              /* 0x14 */
  uchar Pan;                /* 0x16 */
  uchar Prog;               /* 0x17 */
  uchar Tone;               /* 0x18 */
  uchar Note;               /* 0x19 */
  uchar Pri;                /* 0x1A */
  uchar Bank;               /* 0x1B */
  uchar Seq;                /* 0x1C */
  uchar Busy;               /* 0x1D */
  uchar pad1E[2];           /* 0x1E */
} SND_VOICE;

typedef struct SpuVolume {
  short left;               /* 0x00 */
  short right;              /* 0x02 */
} SpuVolume;

typedef struct SpuExtAttr {
  SpuVolume volume;         /* 0x00 */
  long reverb;              /* 0x04 */
  long mix;                 /* 0x08 */
} SpuExtAttr;

typedef struct SpuCommonAttr {
  ulong mask;               /* 0x00 */
  SpuVolume mvol;           /* 0x04 */
  SpuVolume mvolmode;       /* 0x08 */
  SpuVolume mvolx;          /* 0x0C */
  SpuExtAttr cd;            /* 0x10 */
  SpuExtAttr ext;           /* 0x1C */
} SpuCommonAttr;

typedef struct SpuReverbAttr {
  ulong mask;               /* 0x00 */
  long mode;                /* 0x04 */
  SpuVolume depth;          /* 0x08 */
  long delay;               /* 0x0C */
  long feedback;            /* 0x10 */
} SpuReverbAttr;

typedef struct SpuVoiceAttr {
  ulong voice;              /* 0x00 */
  ulong mask;               /* 0x04 */
  SpuVolume volume;         /* 0x08 */
  SpuVolume volmode;        /* 0x0C */
  SpuVolume volumex;        /* 0x10 */
  ushort pitch;             /* 0x14 */
  ushort note;              /* 0x16 */
  ushort sample_note;       /* 0x18 */
  short envx;               /* 0x1A */
  ulong addr;               /* 0x1C */
  ulong loop_addr;          /* 0x20 */
  long a_mode;              /* 0x24 */
  long s_mode;              /* 0x28 */
  long r_mode;              /* 0x2C */
  ushort ar;                /* 0x30 */
  ushort dr;                /* 0x32 */
  ushort sr;                /* 0x34 */
  ushort rr;                /* 0x36 */
  ushort sl;                /* 0x38 */
  ushort adsr1;             /* 0x3A */
  ushort adsr2;             /* 0x3C */
} SpuVoiceAttr;

/* What the sound loader reads (bio19/sound); 7 reads nothing */
#define SND_LOAD_CORE 0
#define SND_LOAD_ARMS 1
#define SND_LOAD_ROOM 2
#define SND_LOAD_ENEMY 3
#define SND_LOAD_DOOR 4
#define SND_LOAD_MAIN_BGM 5
#define SND_LOAD_SUB_BGM 6
#define SND_LOAD_VOICE 8

/* BGM bank parameters by bank name. */
typedef struct SND_BANK_PARAM {
  char Name[0xE];   /* 0x00 */
  short Vol;        /* 0x0E */
  short Base_vol;   /* 0x10 */
  char Zero;        /* 0x12 */
  uchar pad13;      /* 0x13 */
  long unk14;       /* 0x14 */
  long unk18;       /* 0x18 */
} SND_BANK_PARAM;

/* A sub-BGM table range (bgm_tbl.c). */
typedef struct SND_SUB_RANGE {
  ushort Sub0_id;          /* 0x00, the first sub0 Data_id */
  ushort Sub1_id;          /* 0x02, the first sub1 Data_id, 0xFFFF none */
} SND_SUB_RANGE;

typedef struct SND_WORK {
  ulong *pEdt[5];           /* 0x000 */
  SND_PTR Vh[8];            /* 0x014 */
  SND_VAB Vb[8];            /* 0x054 */
  SND_BGM_BANK Snd_seq_data[3]; /* 0x094, by MAIN_BGM 0, SUB0_BGM 1 */
  SND_BGM Bgm[3];           /* 0x0AC */
  SND_VOICE Voice[24];      /* 0x4C0 */
  uchar Rev_req;            /* 0x7C0 */
  uchar Rev_mode;           /* 0x7C1 */
  uchar Rev_step;           /* 0x7C2 */
  char Rev_wait;            /* 0x7C3 */
  short Master_vol;         /* 0x7C4 */
  short unk7C6;             /* 0x7C6 */
  short Se_vol;             /* 0x7C8 */
  short Bgm_vol;            /* 0x7CA */
  short Master_vol2;        /* 0x7CC */
  short unk7CE;             /* 0x7CE */
  short Se_vol2;            /* 0x7D0 */
  short Bgm_vol2;           /* 0x7D2 */
  SND_REQ Req[24];          /* 0x7D4 */
  SND_REQ *pReq;            /* 0xAD4 */
  SND_POS Cam_pos;          /* 0xAD8, camera position for the 3D SE */
  SpuCommonAttr Attr;       /* 0xAE8 */
  uchar padB10[0x18];       /* 0xB10 */
  ulong Se_key_on;          /* 0xB28, voices keyed on this frame */
  ulong Se_key_off;         /* 0xB2C */
  ulong Rev_voice;          /* 0xB30 */
  ulong Fade_mask;          /* 0xB34 */
  ulong Fade_vol;           /* 0xB38 */
  long Fade_step;           /* 0xB3C */
  ulong Seq_key_on;         /* 0xB40 */
  ulong Seq_key_off;        /* 0xB44 */
  ulong Seq_rev_on;         /* 0xB48, voices to play with reverb */
  ulong Seq_rev_off;        /* 0xB4C */
  ulong Call_flg;           /* 0xB50, 1: Snd_se_call runs */
  long Se_dist[8];          /* 0xB54, SE distance per voice */
  uchar Key_stat[0x18];     /* 0xB74, key status per voice */
  uchar Bgm_play;           /* 0xB8C */
  uchar Mono;               /* 0xB8D */
  uchar Pause_flg;          /* 0xB8E */
  uchar Bgm_on_flg;         /* 0xB8F, BGMs to start: 1 main, 2 sub 0, 4 sub 1 */
  uchar Reverb_lv;          /* 0xB90, the room's (RDT +6) << 2, tested against the tone's Mode */
  uchar Bgm_stop_flg;       /* 0xB91, clears Bgm_on_flg bits */
  uchar padB92[2];          /* 0xB92 */
} SND_WORK;

extern SND_WORK Snd;
/* The XA work (Cd, 0x8E0 bytes). */
typedef struct XA_WORK {
  uchar pad0[0x4];
  uchar Atv[4];     /* 0x004, the four volume bytes passed to DsMix */
  ulong Vol;        /* 0x008 */
  uchar padC[0x10 - 0xC];
  uchar Cd_rtn_no;  /* 0x010 */
  uchar Rtn;        /* 0x011, index into Xa_control_tbl */
  uchar pad12[0x30 - 0x12];
  ulong Current_sector; /* 0x030 */
  ulong End_sector; /* 0x034 */
  uchar pad38[0x854 - 0x38];
  uchar Use_mode;   /* 0x854 */
  uchar Limit_break; /* 0x855 */
  uchar pad856;
  uchar Status;     /* 0x857 */
  uchar pad858[0x8C2 - 0x858];
  uchar Main_read;  /* 0x8C2, main BGM number of the room */
  uchar Sub_read;   /* 0x8C3, sub BGM number */
  uchar pad8C4[0x8D2 - 0x8C4];
  uchar Fade_flg;   /* 0x8D2 */
  uchar Fade_step;  /* 0x8D3 */
  uchar pad8D4[0x8D8 - 0x8D4];
  uchar *pSed;      /* 0x8D8 */
  uchar pad8DC[0x8E0 - 0x8DC];
} XA_WORK;

extern XA_WORK Cd;

/* Sound bank (.vb) load buffer, passed to Snd_bank_load and Snd_vb_trans. */
extern uchar *Snd_vb_buf;
/* First BGM table entry of each stage (SND.c): G.Bgm_tbl[nroom[stage] + room]. */
extern uchar nroom[];

#endif
