#include "d_put.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hvqm.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "sys.h"
#include "system.h"
#include "debug_print.h"
#include "shi_han.h"

/* HVQM4 movie player: the picture as an RGBA texture drawn by a task, the audio fed to the AI by DMA. */

typedef struct OSAlarm {
  void *handler;              /* 0x00 */
  ulong tag;                  /* 0x04 */
  long long fire;             /* 0x08 */
  struct OSAlarm *prev;       /* 0x10 */
  struct OSAlarm *next;       /* 0x14 */
  long long period;           /* 0x18 */
  long long start;            /* 0x20 */
} OSAlarm;

typedef struct MOVIE_TASK {
  GXTexObj *pTex;             /* 0x00 */
  long *pFlg;                 /* 0x04 */
  long Routine;               /* 0x08 */
} MOVIE_TASK;

/* Volume per movie file. */
typedef struct HVQM_MOVIE {
  char Name[0xE];             /* 0x00 */
  short Vol;                  /* 0x0E */
  short pad10[6];             /* 0x10 */
} HVQM_MOVIE;

long Hvqm_volume;
static OSThread *pSleep_thread[2];
long Hvqm_ready;
HVQM_WORK hmw;
static OSAlarm Sleep_alarm[2];
static char Hvqm_rcsid[] = "$Id: movie_sub_HVQM.c,v 1.1.1.1 2002/10/30 12:34:58 kawachi Exp $";

HVQM_MOVIE Hvqm_movie_tbl[14] = {
  { "opn.str", 620 },   { "ins01.str", 620 }, { "ins02.str", 550 }, { "ins03.str", 620 },
  { "ins04.str", 660 }, { "ins05.str", 630 }, { "ins06.str", 620 }, { "ins07.str", 620 },
  { "ins08.str", 620 }, { "ins09.str", 560 }, { "enda.str", 600 },  { "endb.str", 600 },
  { "roop.str", 435 },  { "roopne.str", 435 },
};

static inline void GXPosition2s16(s16 x, s16 y) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
}

static inline void GXTexCoord2u8(u8 s, u8 t) {
  GXWGFifo.u8 = s;
  GXWGFifo.u8 = t;
}

void Hvqm_dvd_cb(void *hv, long a, long status);
long Hvqm_draw_task(MOVIE_TASK *pT, ulong flg);
void *Hvqm_pic_thread(void);
void Hvqm_audio_start(struct PLAYER *p, void *arg);
void Hvqm_ai_cb(void);
void Hvqm_clamp_init(void);
void Hvqm_yuv_to_rgba(uchar *src, uchar *dst, long w, long h);
void *Hvqm_heap_alloc(ulong size);
void Hvqm_heap_free(void *p);
void Thread_sleep(long ms);
void Hvqm_dvd_sleep(long ms);
long Hvqm_stop(void);

#define ASSERT(line, cond, str) ((cond) ? (void)0 : __assert("movie_sub_HVQM.c", line, str))

long Hvqm_init(void) {
  void **pT;
  ulong size;
  long i;

  Sys_work.Flg |= SYSF_NO_RESET;
  DPRINTF("== InitHVQMMovieSys = start ==\n");
  memset(&hmw, 0, sizeof(hmw));
  DPRINTF("work addr : %x size : %d\n", &hmw, sizeof(hmw));
  if ((pT = Sys_task_add(20, Hvqm_draw_task, 12)) != 0) {
    pT[0] = hmw.Tex_obj;
    pT[1] = &hmw.Draw_end;
    pT[2] = 0;
    DPRINTF("Task work : %x\n", pT);
    hmw.pTask = pT;
  }
  HVQM4SetAllocFunc(Hvqm_heap_alloc);
  HVQM4SetFreeFunc(Hvqm_heap_free);
  hmw.Old_ai_cb = 0;
  hmw.Fb_size = (u16)(((u16)GXNtsc480IntDf.fbWidth + 15) & ~15) * GXNtsc480IntDf.xfbHeight * 2;
  DPRINTF("size : %d\n", hmw.Fb_size);
  hmw.Fb_width = GXNtsc480IntDf.fbWidth;
  hmw.Xfb_height = GXNtsc480IntDf.xfbHeight;
  hmw.Width = 0x140;
  hmw.Height = 0x140;
  size = (hmw.Width * hmw.Height * 4 + 0x3f) & ~0x3f;
  hmw.Pic_org = hmw.Pic = Sys_heap_alloc(&Sys_heap, size + 0x40);
  DPRINTF("malloc1\n");
  DPRINTF("pic_org : %x\n", hmw.Pic_org);
  ASSERT(150, hmw.Pic != 0, "hmw.pic!=NULL");
  hmw.Pic = (void *)(((ulong)hmw.Pic + 0x3f) & ~0x3f);
  memset(hmw.Pic, 0, size);
  DCFlushRangeNoSync(hmw.Pic, size);
  memset(hmw.Stack, 0, sizeof(hmw.Stack));
  i = OSCreateThread(&hmw.Thread, Hvqm_pic_thread, 0, hmw.Stack + 0xff4, 0xff4, 8, 1);
  if (i == 0) {
    DPRINTF("disp thread create failed!!!\n");
    ASSERT(162, i != 0, "i != 0");
  }
  OSResumeThread(&hmw.Thread);
  DPRINTF("thread no : %x\n", hmw.Thread);
  hmw.State = 1;
  hmw.Fade = 0;
  DPRINTF("== InitHVQMMovieSys = end ==\n");
  return 1;
}

long Hvqm_close(void) {
  DPRINTF("== QuitHVQMMovieSys = start ==\n");
  if (hmw.Skip == 2) {
    DPRINTF("now closing...\n");
    return 1;
  }
  if (hmw.State < 2) {
    DPRINTF("now open process?\n");
    return 1;
  }
  DPRINTF("free1 %x\n", hmw.Pic_org);
  if (hmw.Pic_org != 0) {
    Sys_heap_free(&Sys_heap, hmw.Pic_org);
    hmw.Pic_org = 0;
  }
  if (hmw.hv != 0) {
    hmw.Stop = 1;
    HVQM4PlayerClose(hmw.hv, 0);
    hmw.hv = 0;
  }
  hmw.Fade++;
  Sys_work.Flg &= ~SYSF_NO_RESET;
  DPRINTF("== QuitHVQMMovieSys =  end  ==\n");
  return 1;
}

long Hvqm_open(char *name) {
  long err;
  long i;
  char buf[0x100];

  DPRINTF("== OpenHVQMMovieSys = start ==\n");
  memset(buf, 0, sizeof(buf));
  strcpy(buf, name + 0x13);
  DPRINTF("check name : %s\n", buf);
  for (i = 0; i < 14; i++) {
    DPRINTF("%s == %s\n", buf, Hvqm_movie_tbl[i].Name);
    if (strcmp(buf, Hvqm_movie_tbl[i].Name) == 0) {
      DPRINTF("hit set volume %d\n", Hvqm_movie_tbl[i].Vol);
      Hvqm_volume = Hvqm_movie_tbl[i].Vol;
      break;
    }
  }
  hmw.hv = 0;
  DVDCheckDisk();
  Dvd_err_loop();
  DPRINTF("Movie file : %s\n", name);
  hmw.hv = HVQM4PlayerOpen(name, 12, 0x18, 0x2000, -1, Hvqm_dvd_cb, 0, &err);
  if (hmw.hv == 0) {
    DPRINTF("HVQM4PlayerExCreate failed! Error code : %x\n", err);
    Hvqm_stop();
    Hvqm_close();
    return 0;
  }
  DPRINTF("movie volume : %d\n", Hvqm_volume);
  HVQM4PlayerSetLoop(hmw.hv, 0);
  DPRINTF("InitYuv2Tpl start\n");
  Hvqm_clamp_init();
  DPRINTF("InitYuv2Tpl end\n");
  DPRINTF("SamplingRate change ok\n");
  hmw.Ai_buf_org = Sys_heap_alloc(&Sys_heap, 0xb40);
  DPRINTF("malloc2\n");
  ASSERT(295, hmw.Ai_buf_org != 0, "hmw.ai_buf_org!=NULL");
  memset(hmw.Ai_buf_org, 0, 0xb40);
  hmw.Ai_idx = 0;
  for (i = 0; i < 3; i++) {
    hmw.Ai_buf[i] = (short *)((uchar *)hmw.Ai_buf_org + i * 0x3c0);
    DPRINTF("ai buf[%d] %x\n", i, hmw.Ai_buf[i]);
  }
  HVQM4PlayerSetStartCallback(hmw.hv, Hvqm_audio_start, 0);
  hmw.Mode = 0;
  hmw.Stop = 0;
  hmw.Frame = 0;
  hmw.Draw_end = 0;
  hmw.Fade = 0;
  hmw.State++;
  DPRINTF("== OpenHVQMMovieSys =  end  ==\n");
  return 1;
}

long Hvqm_stop(void) {
  long i;

  i = 0;
  DPRINTF("== CloseHVQMMovieSys = start ==\n");
  if (hmw.Skip == 2) {
    return 1;
  }
  if (hmw.State < 2) {
    return 1;
  }
  Sys_work.Flg |= SYSF_NO_RESET;
  DPRINTF("player : %x\n", hmw.hv);
  DPRINTF("total frame : %d\n", hmw.Frame);
  hmw.Draw_end = -1;
  Sys_task_send(0x10000);
  if (hmw.pTask != 0) {
    Sys_task_call(hmw.pTask);
  }
  hmw.Skip = 2;
  hmw.Fade = 1;
  hmw.Mode = 1;
  hmw.Dvd_err = 0;
  if (hmw.hv != 0) {
    while (1) {
      if (hmw.Frame > 0) {
        break;
      }
      DPRINTF("wait! 1frame draw wait!\n");
      i++;
      Thread_sleep(20);
    }
    HVQM4PlayerStop(hmw.hv);
    DPRINTF("all close ready ok\n");
    hmw.Fade++;
    while (1) {
      DPRINTF("exit check %x %d %d\n", hmw.hv, hmw.State, OSCheckActiveThreads());
      Dvd_err_loop();
      if (HVQM4PlayerIsRunning(hmw.hv) == 0) {
        DPRINTF("all close ready ok\n");
        break;
      }
      i++;
      Thread_sleep(20);
    }
  }
  DPRINTF("wait : %d\n", i * 20);
  hmw.Mode = 2;
  DPRINTF("DMA CONTROL\n");
  if (hmw.Old_ai_cb != 0) {
    DPRINTF("DMA BACKUP FUNCTION START\n");
    AIRegisterDMACallback(hmw.Old_ai_cb);
    DPRINTF("START DMA!\n");
    AIStartDMA();
    hmw.Old_ai_cb = 0;
  }
  if (hmw.Ai_buf_org != 0 && hmw.Ai_buf_org != 0) {
    DPRINTF("FREE AI BUFFER\n");
    Sys_heap_free(&Sys_heap, hmw.Ai_buf_org);
    hmw.Ai_buf_org = 0;
  }
  hmw.Skip = 0;
  DPRINTF("== CloseHVQMMovieSys =  end  ==\n");
  return 1;
}

long Hvqm_start(void) {
  if (hmw.Mode == 0) {
    DPRINTF("PLAY!!!\n");
    if (HVQM4PlayerStart(hmw.hv) == 0) {
      DPRINTF("Play failed!!!\n");
    }
    hmw.Mode = 1;
    Sys_work.Flg &= ~SYSF_NO_RESET;
  }
  return 1;
}

long Hvqm_state_get(void) {
  if (hmw.hv == 0) {
    DPRINTF("??? StateCheckHVQMMovieSys DVD ERROR ???\n");
    return 2;
  }
  return HVQM4PlayerIsRunning(hmw.hv);
}

long Hvqm_is_open(void) {
  if (hmw.hv == 0) {
    return 0;
  }
  return 1;
}

void *Hvqm_pic_thread(void) {
  BUFV_ENTRY *pic;
  void *p;

  DPRINTF("-- DispThread --\n");
  for (;;) {
    if (hmw.Mode == 2) {
      DPRINTF("movie end ! end thread\n");
      break;
    }
    if (hmw.hv != 0 && HVQM4PlayerFrameCheck(hmw.hv) != 0 && (pic = HVQM4PlayerGetVideo(hmw.hv)) != 0) {
      p = HVQM4PlayerVideoData(pic);
      hmw.Width = HVQM4PlayerGetWidth(hmw.hv);
      hmw.Height = HVQM4PlayerGetHeight(hmw.hv);
      Hvqm_yuv_to_rgba(p, hmw.Pic, hmw.Width, hmw.Height);
      DCStoreRange(hmw.Pic, hmw.Width * hmw.Height * 4);
      HVQM4PlayerVideoSetUse(pic, 0);
      hmw.Frame++;
      DPRINTF("decode view : %d\n", hmw.Frame);
    }
    VIWaitForRetrace();
  }
  DPRINTF("-- DispThread end --\n");
  return 0;
}

void Hvqm_audio_start(struct PLAYER *p, void *arg) {
  long rate;

  DPRINTF("ReadyCallback ---\n");
  rate = HVQM4PlayerGetAudioFreq(hmw.hv);
  hmw.Audio_pkt = 0;
  hmw.Ai_rest = 0;
  hmw.Old_ai_cb = AIRegisterDMACallback(Hvqm_ai_cb);
  Hvqm_ai_cb();
  AIStartDMA();
  hmw.State++;
  Hvqm_ready = 1;
  DPRINTF("ReadyCallback --- end ---\n", rate);
}

void Hvqm_ai_cb(void) {
  short *p;
  short *end;
  void *pkt;
  short r;
  short l;
  long vr;
  long vl;

  switch (hmw.Mode) {
  case 0:
    DPRINTF("now no play.\n");
    return;
  case 1:
    break;
  case 2:
    DPRINTF("stoped movie. no dma trance\n");
    return;
  }
  p = hmw.Ai_buf[hmw.Ai_idx];
  end = hmw.Ai_buf[hmw.Ai_idx] + 0x1e0;
  while (p < end) {
    if (hmw.Ai_rest <= 0) {
      if (hmw.Audio_pkt != 0) {
        HVQM4PlayerAudioRelease(hmw.hv, hmw.Audio_pkt);
      }
      pkt = HVQM4PlayerGetAudio(hmw.hv);
      if (pkt == 0) {
        break;
      }
      hmw.Audio_pkt = pkt;
      hmw.pAudio = HVQM4PlayerAudioData(hmw.Audio_pkt);
      hmw.Ai_rest = HVQM4PlayerAudioSize(hmw.Audio_pkt);
    }
    if (hmw.Fade != 0) {
      l = hmw.pAudio[0];
      vl = l * Hvqm_volume / 1000;
      p[0] = vl;
      r = hmw.pAudio[1];
      vr = r * Hvqm_volume / 1000;
      p[1] = vr;
    } else {
      l = hmw.pAudio[0];
      vl = l * Hvqm_volume / 1000;
      p[0] = vl;
      r = hmw.pAudio[1];
      vr = r * Hvqm_volume / 1000;
      p[1] = vr;
    }
    hmw.pAudio += 2;
    hmw.Ai_rest -= 4;
    p += 2;
  }
  if (hmw.Fade != 0) {
    Hvqm_volume -= 50;
    if (Hvqm_volume < 0) {
      Hvqm_volume = 0;
    }
  }
  while (p < end) {
    *(long *)p = 0;
    p += 2;
  }
  DCFlushRange(hmw.Ai_buf[hmw.Ai_idx], 0x3c0);
  AIInitDMA(hmw.Ai_buf[hmw.Ai_idx], 0x3c0);
  hmw.Ai_idx++;
  hmw.Ai_idx = hmw.Ai_idx % 3;
}

void Hvqm_dvd_cb(void *hv, long a, long status) {
  long ret;

  if (status == DVD_STATE_FATAL_ERROR || status == DVD_STATE_COVER_OPEN || status == DVD_STATE_WRONG_DISK ||
      status == DVD_STATE_NO_DISK || status == DVD_STATE_RETRY) {
    hmw.Dvd_err = 1;
    DVDCheckDisk();
    Sys_work.Drive_status = DVDGetDriveStatus();
    ret = Dvd_status_ck();
    DPRINTF("DVDError STATE : %x tex flag : %d result : %d %d %d\n", status, hmw.Dvd_err, ret, hmw.State,
     hmw.Mode);
    while (ret != 0) {
      if (hmw.State == 1) {
        DPRINTF("now initialize...\n");
        Dvd_err_loop();
        ret = 0;
      } else if (hmw.Fade == 1) {
        DPRINTF("now close...\n");
        Dvd_err_loop();
        ret = 0;
      } else if (ret == -1) {
        DPRINTF("fatal error\n");
        ret = Dvd_status_ck();
        return;
      } else {
        DPRINTF("ERROR Wait %d\n", ret);
        Hvqm_dvd_sleep(30);
        ret = Dvd_status_ck();
      }
    }
    DPRINTF("ERROR OK?\n");
    hmw.Dvd_err = 0;
  }
}

static VTX_DESC Hvqm_vtx_desc[] = {
  {9, 1, 0, 3, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xff, 2, 0, 4, 0, 0, 0},
};

long Hvqm_draw_task(MOVIE_TASK *pT, ulong flg) {
  Mtx m;

  if (flg != 0) {
    if (flg & 0x10000) {
      pT->Routine = 0xf0;
      return 1;
    }
    if (flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  if (*pT->pFlg == -1) {
    *pT->pFlg = 0;
    if (pT->Routine != 0xf0) {
      pT->Routine = 0xf0;
      return 1;
    }
  }
  if (hmw.Dvd_err == 1) {
    return 1;
  }
  if (hmw.Frame <= 0) {
    return 1;
  }
  switch (pT->Routine) {
  case 0:
    if (hmw.Mode == 1) {
      pT->Routine++;
    }
    break;
  case 1:
    GXInitTexObj((GXTexObj *)hmw.Tex_obj, hmw.Pic, hmw.Width, hmw.Height, 6, 0, 0, 0);
    GXInvalidateTexAll();
    PSMTXTrans(m, 0.0f, 0.0f, -1.0f);
    GXSetCullMode(0);
    D_put_vtx_desc_set(0, Hvqm_vtx_desc);
    D_put_blend_set(0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
    GXLoadTexObj(pT->pTex, 0);
    GXInitTexObjLOD(pT->pTex, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, 0xe);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(m, 0);
    GXBegin(0x80, 0, 4);
    GXPosition2s16(0, 0x50);
    GXTexCoord2u8(0, 0);
    GXPosition2s16(0x27f, 0x50);
    GXTexCoord2u8(0x80, 0);
    GXPosition2s16(0x27f, 0x18f);
    GXTexCoord2u8(0x80, 0x80);
    GXPosition2s16(0, 0x18f);
    GXTexCoord2u8(0, 0x80);
    break;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    DPRINTF("movie draw task free\n");
    Sys_task_del(pT);
    DPRINTF("disp end\n");
    break;
  }
  return 1;
}

void Hvqm_clamp_init(void) {
  long i;
  long v;
  uchar c;

  for (i = 0, v = -0x80; i < 0x200; i++, v++) {
    c = (v < 0) ? 0 : ((v > 0xff) ? 0xff : v);
    hmw.Clamp[i] = c;
  }
}

void Hvqm_yuv_to_rgba(uchar *src, uchar *dst, long w, long h) {
  uchar *pU;
  uchar *pV;
  long hw;
  long hh;
  long w4;
  long cnt_x;
  long cnt_y;
  uchar *row;
  long v;
  long u;
  long x;
  long y;
  uchar *pY;
  uchar *pY0;
  uchar *pY1;
  long rv;
  long gv;
  long bv;
  uchar *d;
  uchar *d2;
  long yy;

  hw = w >> 1;
  hh = h >> 1;
  w4 = w << 2;
  x = 0;
  y = 0;
  pY = src;
  pU = src = src + w * h;
  pV = src = src + hw * hh;
  for (cnt_y = hh; cnt_y > 0; cnt_y--) {
    pY0 = pY;
    pY += w;
    pY1 = pY;
    row = dst + (((y >> 1) * w) << 4);
    row += (y & 1) ? 0x10 : 0;
    x = 0;
    for (cnt_x = hw; cnt_x > 0; cnt_x--) {
      v = *pV++ - 0x80;
      u = *pU++ - 0x80;
      rv = v * 0x66 + 0x2020;
      gv = u * -0x19 + v * -0x34 + 0x2020;
      bv = u * 0x81 + 0x2020;
      d = row + ((x >> 1) << 6);
      d += (x & 1) ? 4 : 0;
      d2 = d + 8;
      yy = (*pY0++ - 0x10) * 0x4a;
      d[0] = hmw.Clamp[3];
      d[1] = hmw.Clamp[(yy + rv) >> 6];
      d[0x20] = hmw.Clamp[(yy + gv) >> 6];
      d[0x21] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY0++ - 0x10) * 0x4a;
      d[2] = hmw.Clamp[3];
      d[3] = hmw.Clamp[(yy + rv) >> 6];
      d[0x22] = hmw.Clamp[(yy + gv) >> 6];
      d[0x23] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY1++ - 0x10) * 0x4a;
      d2[0] = hmw.Clamp[3];
      d2[1] = hmw.Clamp[(yy + rv) >> 6];
      d2[0x20] = hmw.Clamp[(yy + gv) >> 6];
      d2[0x21] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY1++ - 0x10) * 0x4a;
      d2[2] = hmw.Clamp[3];
      d2[3] = hmw.Clamp[(yy + rv) >> 6];
      d2[0x22] = hmw.Clamp[(yy + gv) >> 6];
      d2[0x23] = hmw.Clamp[(yy + bv) >> 6];
      x++;
    }
    y++;
    pY += w;
  }
}

void *Hvqm_heap_alloc(ulong size) {
  void *p;

  p = Sys_heap_alloc(&Sys_heap, size);
  DPRINTF("HVQM Alloc adr : %x size : %d\n", p, size);
  return p;
}

void Hvqm_heap_free(void *p) {
  DPRINTF("HVQM Free adr : %x\n", p);
  Sys_heap_free(&Sys_heap, p);
}

void Thread_sleep_cb(void) {
  OSResumeThread(pSleep_thread[0]);
}

void Thread_sleep(long ms) {
  memset(&Sleep_alarm[0], 0, sizeof(OSAlarm));
  pSleep_thread[0] = OSGetCurrentThread();
  OSSetAlarm(&Sleep_alarm[0], ms * ((*(ulong *)0x800000F8 >> 2) / 1000), Thread_sleep_cb);
  OSSuspendThread(pSleep_thread[0]);
}

void Hvqm_dvd_sleep_cb(void) {
  OSResumeThread(pSleep_thread[1]);
}

void Hvqm_dvd_sleep(long ms) {
  memset(&Sleep_alarm[1], 0, sizeof(OSAlarm));
  pSleep_thread[1] = OSGetCurrentThread();
  OSSetAlarm(&Sleep_alarm[1], ms * ((*(ulong *)0x800000F8 >> 2) / 1000), Hvqm_dvd_sleep_cb);
  OSSuspendThread(pSleep_thread[1]);
}
