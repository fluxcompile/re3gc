#ifndef PAD_H
#define PAD_H

#include "pad_button.h"
#include "system.h"
#include "types.h"

/* Key repeat: which pad bits repeat and how fast. */
typedef struct PAD_REP {
  ulong Stp_bak;          /* 0x0, Stop_flg of the last frame */
  uchar Wait_first;       /* 0x4 */
  uchar Wait;             /* 0x5 */
  uchar Num;              /* 0x6 */
  uchar pad7;
  struct PAD_REP_KEY {
    uchar Bit;
    uchar Cnt;
  } Key[8];               /* 0x8 */
} PAD_REP;

typedef struct PAD_STATUS {
  ulong unk0;             /* 0x00 */
  float Stick[4];         /* 0x04 */
  float Trigger[2];       /* 0x14 */
  ulong Last;             /* 0x1C */
  ulong Trg;              /* 0x20, new presses with repeat */
  ulong Button;           /* 0x24 */
  ulong Down;             /* 0x28, new presses */
  ulong Up;               /* 0x2C */
  long unk30;             /* 0x30 */
  long unk34;             /* 0x34 */
  long Err;               /* 0x38 */
  long Reset_cnt;         /* 0x3C */
  /* 0x40 bytes: Pad_status[i] is indexed with a 0x40 stride in m_start.c. */
} PAD_STATUS;

/* HSD_PadLibData */
typedef struct PAD_LIB {
  uchar Qnum;             /* 0x00 */
  uchar Qread;            /* 0x01 */
  uchar Qwrite;           /* 0x02 */
  uchar Qcount;           /* 0x03 */
  uchar Qtype;            /* 0x04 */
  void *pQueue;           /* 0x08 */
  long Repeat_start;      /* 0x0C */
  long Repeat_interval;   /* 0x10 */
  uchar Adc_type;         /* 0x14 */
  signed char Adc_th;     /* 0x15 */
  float Adc_angle;        /* 0x18 */
  uchar Clamp_stick[4];   /* 0x1C */
  uchar Clamp_lr[3];      /* 0x20 */
  uchar Clamp_ab[3];      /* 0x23 */
  uchar Scale_stick;      /* 0x26 */
  uchar Scale_lr;         /* 0x27 */
  uchar Scale_ab;         /* 0x28 */
  uchar Cross_dir;        /* 0x29 */
} PAD_LIB;

extern PAD_STATUS Pad_status[4];
extern PAD_STATUS Pad_status_all;

extern long D_sce_at_10B2C;
extern ulong D_status_10B30;
extern PAD_LIB HSD_PadLibData;

/* Motor pulse state kept by the pad update. */
typedef struct RUMBLE_MOTOR {
  uchar Cnt;     /* 0x0 */
  uchar Time;    /* 0x1 */
} RUMBLE_MOTOR;

/* pad.c */
void Pad_set(void);
void Pad_rep_set(ulong Mask, ushort Data);
void Rumble_pulse(ulong Time, ulong Delay);
void Rumble_set(ulong Time, ulong Power, ulong Delay);
void Rumble_ramp(ulong Time, long From, long To, ulong Delay);
void Rumble_clear(void);
void Rumble_play(ushort *Tbl, ulong No);

extern PAD_REP Pad_rep;
extern RUMBLE_MOTOR Rumble_motor;

/* sys_pad.c */
void Pad_lib_init(void);
void Vi_retrace_cb(void);
long Pad_mode_select(ulong Mode);
void Pad_queue_flush(long n);
void Pad_status_read(void);
void Pad_rumble_off(void);
void Sys_conf_init(SYS_CONF_WORK *p);
void Sys_work_init(void);
void Sys_hsd_init(void);

#endif
