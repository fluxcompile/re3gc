#include "types.h"
#include "snd_work.h"
#include "byteorder.h"
#include "msl_func.h"
#include "musyx_func.h"
#include "os_func.h"
#include "os_types.h"
#include "snd_emu.h"
#include "system.h"
#include "debug_print.h"
#include "shi_han.h"
#include "snd_load.h"

/* Second stream player: a stereo BGM .dat file (two interleaved channels) on two sndStream voices. */

/* One channel's stream voice. */
typedef struct STREAM2_CH {
  ulong id;               /* 0x00 sndStream id */
  long size;              /* 0x04 */
  long ofs;               /* 0x08 */
  void *buf;              /* 0x0C ARAM-side buffer */
} STREAM2_CH;

typedef struct STREAM2 {
  char name[0x20];        /* 0x000 */
  char fname[0x80];       /* 0x020 */
  DVDFileInfo fi;         /* 0x0A0 */
  uchar *buf;             /* 0x0DC read buffer */
  long read_size;         /* 0x0E0 */
  long read_ofs;          /* 0x0E4 */
  long size;              /* 0x0E8 */
  long pack_size;         /* 0x0EC */
  long loop_num;          /* 0x0F0 */
  long read_cnt;          /* 0x0F4 */
  long pos;               /* 0x0F8 */
  long loop_start;        /* 0x0FC */
  long loop_ofs;          /* 0x100 */
  long flag;              /* 0x104 */
  long status;            /* 0x108 */
  long vol;               /* 0x10C */
  long vol2;              /* 0x110 */
  long unk114;            /* 0x114 */
  long pan;               /* 0x118 */
  long unk11C;            /* 0x11C */
  long unk120;            /* 0x120 */
  STREAM2_CH pp[2];       /* 0x124 */
  long busy;              /* 0x144 */
} STREAM2;

#define STREAM2_OPEN 0x10
#define TRUE 1

STREAM2 *Stream2_read_sw;

void StreamReadCb2(long result, DVDFileInfo *fi);

ulong StreamUpdate2_l(void *buf1, ulong len1, void *buf2, ulong len2, ulong user);
ulong StreamUpdate2_r(void *buf1, ulong len1, void *buf2, ulong len2, ulong user);
void StreamRead2(STREAM2 *sw);

static char Rcsid[] = "$Id: stream2.c,v 1.1.1.1 2002/10/30 12:34:58 kawachi Exp $";

long StreamOpen2(STREAM2 *sw, char *name) {
  DVDFileInfo fi;
  ulong hdr[8] __attribute__((aligned(32)));
  char fname[0x100];
  long ret;

  DPRINTF("--- StreamOpen2 - name %s ---\n", name);
  strcpy(sw->name, name);
  sprintf(fname, "bio19/SOUND/bgm/%s.dat", name);
  strcpy(sw->fname, fname);
  DPRINTF("name  : %s\nfname : %s\n", sw->name, sw->fname);
  ret = DVDOpen(fname, &fi);
  if (ret == 0) {
    DPRINTF("stream file not found!\n");
    return 0;
  }
  ret = Dvd_read(&fi, hdr, 0x20, 0, 0);
  if (ret < 0) {
    DPRINTF("FileHeader read failed.\n");
    return 0;
  }
  DVDClose(&fi);
  hdr[0] = Swap32(hdr[0]);
  hdr[1] = Swap32(hdr[1]);
  hdr[2] = Swap32(hdr[2]);
  hdr[3] = Swap32(hdr[3]);
  hdr[4] = Swap32(hdr[4]);
  hdr[5] = Swap32(hdr[5]);
  DPRINTF("pack size       : %d\ninterleave size : %d\nread size       : %d\nnumber of loop  : %d\nloop start      : %d\n",
   hdr[0], hdr[1], hdr[2], hdr[3], hdr[4]);
  sw->read_size = hdr[2];
  sw->size = hdr[1];
  sw->loop_num = hdr[3];
  sw->read_cnt = 0;
  sw->read_ofs = 0x20;
  sw->loop_ofs = hdr[4];
  sw->loop_start = hdr[5];
  sw->pack_size = sw->size;
  sw->pp[0].ofs = 0;
  sw->pp[1].ofs = 0;
  sw->pp[0].id = sndStreamAllocEx(0xFF, sw->pp[0].buf, sw->pack_size, 32000, 0x7F, 0x40, 0x40, 0, 0, 0, 0x30000,
                                  StreamUpdate2_l, (ulong)sw, 0);
  (sw->pp[0].id != -1) ? (void)0 : __assert("stream2.c", 112, "sw->pp[0].id != SND_ID_ERROR");
  sndStreamFrq(sw->pp[0].id, 32000);
  sw->pp[1].id = sndStreamAllocEx(0xFF, sw->pp[1].buf, sw->pack_size, 32000, 0x7F, 0x40, 0x40, 0, 0, 0, 0x30000,
                                  StreamUpdate2_r, (ulong)sw, 0);
  (sw->pp[1].id != -1) ? (void)0 : __assert("stream2.c", 115, "sw->pp[1].id != SND_ID_ERROR");
  sndStreamFrq(sw->pp[1].id, 32000);
  DPRINTF("ID[0] : %d\nID[1] : %d\n", sw->pp[0].id, sw->pp[1].id);
  ret = DVDOpen(sw->fname, &sw->fi);
  Dvd_read_prio(&sw->fi, sw->buf, sw->read_size, sw->read_ofs, 0);
  sw->read_ofs += sw->read_size;
  memcpy(sw->pp[0].buf, sw->buf, sw->size);
  memcpy(sw->pp[1].buf, sw->buf + sw->size, sw->size);
  sndStreamARAMUpdate(sw->pp[0].id, 0, sw->size / 2, 0, 0);
  sndStreamARAMUpdate(sw->pp[1].id, 0, sw->size / 2, 0, 0);
  sw->pp[0].size = sw->size;
  sw->pp[1].size = sw->size;
  sw->pos = 0;
  sw->read_cnt++;
  DVDClose(&sw->fi);
  sw->vol = 0x46;
  sw->vol2 = 0x7F;
  sw->pan = 0x40;
  sw->flag = 1;
  sw->status = 1;
  DPRINTF("--- StreamOpen2 - end ---\n");
  return 1;
}

long StreamClose2(STREAM2 *sw) {
  DPRINTF("--- StreamClose2 ---\n");
  if (sw->status == 0) {
    DPRINTF("now no use!\n");
    return 1;
  }
  if (sw->flag & STREAM2_OPEN) {
    DVDClose(&sw->fi);
    sw->flag &= ~STREAM2_OPEN;
    DPRINTF("DVDClose\n");
  }
  if (sw->status != 3) {
    sndStreamDeactivate(sw->pp[0].id);
    sndStreamDeactivate(sw->pp[1].id);
    sndStreamFree(sw->pp[0].id);
    sndStreamFree(sw->pp[1].id);
  }
  sw->status = 0;
  DPRINTF("--- StreamClose2 - end ---\n");
  return 1;
}

long StreamPlay2(STREAM2 *sw) {
  long result;
  long vol;

  DPRINTF("--- StreamPlay2 ---\n");
  if (sw->status == 3) {
    StreamOpen2(sw, sw->name);
  }
  if (sw->status != 1) {
    DPRINTF("not play status\n");
    return 0;
  }
  if (sw->status == 2) {
    DPRINTF("now playing...\n");
    return 1;
  }
  result = sndStreamActivate(sw->pp[0].id);
  (result == TRUE) ? (void)0 : __assert("stream2.c", 220, "result == TRUE");
  result = sndStreamActivate(sw->pp[1].id);
  (result == TRUE) ? (void)0 : __assert("stream2.c", 222, "result == TRUE");
  vol = Snd.Bgm_vol * (sw->vol * sw->vol2 / 127) / 127;
  vol = vol * ssw.Bgm_vol / 127;
  DPRINTF("play volume : %d\n", vol);
  sndStreamMixParameter(sw->pp[0].id, vol, 0, 0, 0);
  sndStreamMixParameter(sw->pp[1].id, vol, 0x7F, 0x7F, 0);
  sw->status = 2;
  DPRINTF("--- StreamPlay2 - end ---\n");
  return 1;
}

long StreamStop2(STREAM2 *sw) {
  DPRINTF("--- StreamStop2 ---\n");
  if (sw->status != 2) {
    DPRINTF("now no play stream...\n");
    return 1;
  }
  if (sw->flag & STREAM2_OPEN) {
    DVDClose(&sw->fi);
    sw->flag &= ~STREAM2_OPEN;
    DPRINTF("DVDClose\n");
  }
  sndStreamDeactivate(sw->pp[0].id);
  sndStreamDeactivate(sw->pp[1].id);
  sndStreamFree(sw->pp[0].id);
  sndStreamFree(sw->pp[1].id);
  sw->status = 3;
  return 1;
}

ulong StreamUpdate2_l(void *buf1, ulong len1, void *buf2, ulong len2, ulong user) {
  long level;
  long pos;
  STREAM2 *sw;

  level = OSDisableInterrupts();
  sw = (STREAM2 *)user;
  pos = sw->pos + 0x280;
  if (pos >= sw->pack_size) {
    pos -= sw->pack_size;
  }
  if (pos < sw->pos) {
    if ((sw->pack_size >= len1 && len1 > sw->pos) || pos >= len1) {
      sw->pos = -1;
      StreamRead2(sw);
    }
  } else if (pos >= len1 && len1 > sw->pos) {
    sw->pos = -1;
    StreamRead2(sw);
  }
  OSRestoreInterrupts(level);
  return 0;
}

ulong StreamUpdate2_r(void *buf1, ulong len1, void *buf2, ulong len2, ulong user) {
  return 0;
}

void StreamRead2(STREAM2 *sw) {
  Sys_work.Flg |= SYSF_STREAM_READ;
  if (sw->flag & STREAM2_OPEN) {
    DVDClose(&sw->fi);
    sw->flag &= ~STREAM2_OPEN;
  }
  sw->size = sw->pack_size;
  sw->pp[0].ofs = 0;
  sw->pp[1].ofs = 0;
  if (sw->read_cnt >= sw->loop_num) {
    sw->read_cnt = 0;
    if (sw->loop_ofs == 0) {
      sw->read_ofs = 0x20;
      sw->pp[0].ofs = 0;
      sw->pp[1].ofs = 0;
    } else {
      sw->read_ofs = sw->loop_start * sw->read_size + 0x20;
      sw->size = sw->pack_size * (sw->loop_start + 1) - sw->loop_ofs * 2;
      sw->pp[0].ofs = sw->loop_ofs * 2 - sw->loop_start * sw->pack_size;
      sw->pp[1].ofs = sw->loop_ofs * 2 - sw->loop_start * sw->pack_size;
      sw->read_cnt += sw->loop_start;
    }
  }
  DVDOpen(sw->fname, &sw->fi);
  Dvd_log_add(&sw->fi, "stream2.c", 391);
  memset(sw->buf, 0, sw->read_size);
  DVDReadAsyncPrio(&sw->fi, sw->buf, sw->read_size, sw->read_ofs, StreamReadCb2, 2);
  Stream2_read_sw = sw;
  sw->flag |= STREAM2_OPEN;
  sw->read_cnt++;
  sw->read_ofs += sw->read_size;
  sw->busy = 1;
}

/* DVD read callback for StreamRead2: copies the two channels out of the read buffer into the
   stream voices' buffers (wrapping at twice the pack size) and updates ARAM. */
void StreamReadCb2(long result, DVDFileInfo *fi) {
  STREAM2 *sw;
  long len1;
  long len2;
  long ofs1;
  long ofs2;

  sw = Stream2_read_sw;
  switch (result) {
  case -1:
    Sys_work.Flg &= ~SYSF_STREAM_READ;
    break;
  case -3:
    Sys_work.Flg &= ~SYSF_STREAM_READ;
    break;
  default:
    Sys_work.Flg &= ~SYSF_STREAM_READ;
    len1 = sw->size;
    len2 = 0;
    ofs1 = sw->pp[0].size;
    ofs2 = 0;
    sw->pos = sw->pp[0].size / 2;
    if (sw->pos > sw->pack_size) {
      sw->pos -= sw->pack_size;
    }
    if (sw->pack_size * 2 < sw->pp[0].size + sw->size) {
      len2 = sw->pp[0].size + sw->size - sw->pack_size * 2;
      len1 = sw->size - len2;
      sw->pp[0].size = len2;
      sw->pp[1].size = len2;
    } else {
      sw->pp[0].size += sw->size;
      if (sw->pp[0].size >= sw->pack_size * 2) {
        sw->pp[0].size = 0;
      }
      sw->pp[1].size += sw->size;
      if (sw->pp[1].size >= sw->pack_size * 2) {
        sw->pp[1].size = 0;
      }
    }
    memcpy((uchar *)sw->pp[0].buf + ofs1, sw->buf + sw->pp[0].ofs, len1);
    memcpy((uchar *)sw->pp[1].buf + ofs1, sw->buf + sw->pp[1].ofs + sw->pack_size, len1);
    if (len2 != 0) {
      memcpy((uchar *)sw->pp[0].buf + ofs2, sw->buf + sw->pp[0].ofs + len1, len2);
      memcpy((uchar *)sw->pp[1].buf + ofs2, sw->buf + sw->pp[1].ofs + len1 + sw->pack_size, len2);
    }
    sndStreamARAMUpdate(sw->pp[0].id, ofs1 / 2, len1 / 2, ofs2 / 2, len2 / 2);
    sndStreamARAMUpdate(sw->pp[1].id, ofs1 / 2, len1 / 2, ofs2 / 2, len2 / 2);
    sw->busy = 0;
    break;
  }
}
