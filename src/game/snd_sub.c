#include "heap.h"
#include "snd_work.h"
#include "msl_func.h"
#include "musyx_func.h"
#include "os_func.h"
#include "snd_emu.h"
#include "system.h"
#include "debug_print.h"
#include "movie_sub_HVQM.h"
#include "sub_bgm.h"
#include "monitor.h"
#include "shi_han.h"
#include "bgm_tbl.h"

/* Sound player data loading: BGM and SE banks, voices, the load thread. */

/* Same layout as snd_emu.c's Snd_tbl. */
short Snd_sub_tbl[75][10] = {
  { 101, 1, 0, 2, 0, -1, -1, -1, -1, -1 },
  { 102, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 103, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 104, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 105, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 106, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 107, -1, -1, -1, -1, -1, -1, 0, -1, -1 },
  { 108, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 109, 1, 0, 2, -1, -1, 0, -1, -1, -1 },
  { 110, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 111, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 113, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 114, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 116, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 127, -1, -1, -1, -1, -1, -1, 0, 1, -1 },
  { 129, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 130, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 131, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 132, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 133, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 134, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 135, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 136, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 137, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 201, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 205, 1, 0, -1, -1, -1, -1, -1, -1, -1 },
  { 206, 1, 0, -1, -1, -1, -1, -1, -1, -1 },
  { 208, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 209, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 210, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 211, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 213, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 214, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 215, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 216, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 218, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 219, 0, 1, 2, -1, -1, -1, -1, -1, -1 },
  { 220, 0, 1, 2, -1, -1, -1, -1, -1, -1 },
  { 223, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 224, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 226, 1, 0, 2, -1, -1, -1, -1, -1, -1 },
  { 305, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 308, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 311, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 312, 0, 1, -1, -1, -1, 0, -1, -1, -1 },
  { 313, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 315, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 317, 0, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 320, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 323, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 400, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 411, -1, -1, -1, 0, 1, -1, -1, -1, 0 },
  { 412, 0, 1, -1, -1, 0, -1, 0, -1, -1 },
  { 413, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 414, 0, 1, -1, -1, 0, 1, 0, -1, -1 },
  { 415, 0, 1, -1, -1, 0, 1, 0, -1, -1 },
  { 416, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 417, 0, 1, -1, -1, -1, 1, -1, -1, -1 },
  { 421, 1, 0, -1, -1, -1, -1, -1, -1, -1 },
  { 423, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 502, -1, -1, -1, 0, -1, -1, 0, -1, -1 },
  { 503, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 504, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 506, 0, 1, -1, -1, -1, -1, -1, -1, -1 },
  { 507, -1, -1, -1, 0, -1, -1, 0, -1, -1 },
  { 508, -1, -1, -1, -1, -1, -1, -1, -1, 2 },
  { 510, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 512, 0, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 514, 0, -1, -1, -1, -1, -1, -1, -1, -1 },
  { 516, 1, 0, -1, 0, -1, -1, -1, -1, -1 },
  { 635, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 636, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 711, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 715, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
  { 716, -1, -1, -1, 0, -1, -1, -1, -1, -1 },
};

static char Rcsid[] = "$Id: snd_sub.c,v 1.2 2002/10/31 01:09:51 kawachi Exp $";

/* Load thread priority per load type. */
long Snd_load_prio[9] = { -1, -1, 4, 3, -1, 6, 5, 5, 7 };

extern long Snd_core_req_tbl[][20];
extern long Snd_door_req_tbl[][5];
extern long Snd_arms_req_tbl[][32];
long SndSetVolumeTable(void);
void *SELoadFunc(void *arg);

/* A file in a sound pack. */
typedef struct SND_PACK {
  char Name[0x10];  /* 0x00 */
  ulong Pool_size;  /* 0x10, the parts as sndPushGroup takes them */
  ulong Proj_size;  /* 0x14 */
  ulong Sdir_size;  /* 0x18 */
  ulong Samp_size;  /* 0x1C */
} SND_PACK;
extern SND_PACK Snd_pack_arms[];
extern SND_PACK Snd_pack_door[];
extern SND_PACK Snd_pack_core[];
extern SND_PACK Snd_pack_enem[];
extern SND_PACK Snd_pack_room[];
extern SND_PACK Snd_pack_main[];
extern SND_PACK Snd_pack_sub[];
extern SND_PACK Snd_pack_voice[];

short get_base_volume(char *name);
short get_volume(char *name);
char get_zero_flag(char *name);
void *Snd_bgm_load_thread(void *arg);
void *Snd_load_func(void *arg);
long load_push(char *name, long type, long prio);
extern long __float_nan[];
extern long __float_huge[];

extern inline double sqrt(double x) {
  if (x > 0.0) {
    double guess = __frsqrte(x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    return x * guess;
  } else if (x == 0.0) {
    return 0.0;
  } else if (x) {
    return *(float *)__float_nan;
  }
  return *(float *)__float_huge;
}

void *Snd_malloc(ulong len) {
  return Sys_heap_alloc(&Sys_heap, len);
}

void Snd_free(void *addr) {
  Sys_heap_free(&Sys_heap, addr);
}

/* Unused: only their strings are left. */
void SndLoadCORE(void) {
  DPRINTF("-- SndLoadCORE - start --\n");
  DPRINTF("bio19/sound/core.dat");
  DPRINTF("-- SndLoadCORE -  end  --\n");
}

void SndLoadARMS(void) {
  DPRINTF("-- SndLoadARMS - start --\n");
  DPRINTF("bio19/sound/arms.dat");
  DPRINTF("-- SndLoadARMS -  end  --\n");
}

void SndLoadDOOR(void) {
  DPRINTF("-- SndLoadDOOR - start --\n");
  DPRINTF("bio19/sound/door.dat");
  DPRINTF("-- SndLoadDOOR -  end  --\n");
}

/* Starts the resident-data load thread. */
long Snd_common_load(void) {
  Sys_work.Flg |= SYSF_NO_RESET;
  memset(ssw.Stack, 0, sizeof(ssw.Stack));
  OSCreateThread(&ssw.Thread, Snd_load_func, 0, &ssw.Stack[0xffc], 0xffc, 0x18, 1);
  OSResumeThread(&ssw.Thread);
  return 1;
}

long Snd_common_load_wait(void) {
  volatile long end;

  do {
    Task_sleep(1);
    Dvd_err_loop();
    end = OSIsThreadTerminated(&ssw.Thread);
  } while (end == 0);
  Sys_work.Flg &= ~SYSF_NO_RESET;
  return 1;
}

void SndLoadWait(long n) {
  DPRINTF("load wait : %d\n", n);
}

/* Starts a thread that reads a BGM bank (SND_LOAD_MAIN_BGM or _SUB_BGM). */
long SndLoadBGM(long type, long no) {
  long i;
  char path[0x104];

  DPRINTF("--- SndLoadBGM - %d %d ---\n", type, no);
  memset(path, 0, sizeof(path));
  switch (type) {
  case SND_LOAD_SUB_BGM:
    if (no == 0 || no == 0x1a || no == 0x26) {
      ssw.Sub_stream = 1;
      SndLoadStream(no);
      ssw.Sub_bank = 0;
      return 1;
    }
    DPRINTF("--- SndLoadBGM ---\n");
    memset(ssw.sub, 0, sizeof(ssw.sub));
    ssw.Sub_stream = 0;
    for (i = 0; i < 4; i++) {
      if (strcmp("", Snd_sub_bgm_tbl[no][i]) == 0) {
        break;
      }
      strcpy(ssw.sub[i].Name, Snd_sub_bgm_tbl[no][i]);
      DPRINTF("include bgm : %s\n", ssw.sub[i].Name);
      ssw.sub[i].Data_id = i + 0x100;
      ssw.sub[i].Pan = 64;
      ssw.sub[i].Flag = get_zero_flag(Snd_sub_bgm_tbl[no][i]);
      ssw.sub[i].Vol = get_base_volume(Snd_sub_bgm_tbl[no][i]);
      ssw.sub[i].Vol_save = get_base_volume(Snd_sub_bgm_tbl[no][i]);
      ssw.sub[i].Base_vol = get_volume(Snd_sub_bgm_tbl[no][i]);
      ssw.sub[i].Id = -1;
      DPRINTF("%d < %d\n", ssw.sub[i].Data_id, Snd_sub_range[no].Sub1_id);
      if (ssw.sub[i].Data_id < Snd_sub_range[no].Sub1_id) {
        DPRINTF("sub0 : %d\n", ssw.sub[i].Data_id);
        ssw.sub[i].Sbb_no = 0;
      } else {
        DPRINTF("sub1 : %d\n", ssw.sub[i].Data_id);
        ssw.sub[i].Sbb_no = 1;
      }
    }
    sprintf(ssw.Sub_file, "sub%02x.dat", no);
    sprintf(path, "bio19/sound/bgm/sub%02x.dat", no);
    break;
  case SND_LOAD_MAIN_BGM:
    memset(ssw.bgm, 0, sizeof(ssw.bgm));
    for (i = 0; i < 3; i++) {
      DPRINTF("no : %d index : %d\n", Snd_main_bgm_tbl[1], i);
      if (strcmp("", Snd_main_bgm_tbl[no][i]) == 0) {
        break;
      }
      strcpy(ssw.bgm[i].Name, Snd_main_bgm_tbl[no][i]);
      DPRINTF("no : %d\n", no);
      ssw.bgm[i].Data_id = i + 0x104;
      ssw.bgm[i].Pan = 64;
      ssw.bgm[i].Flag = get_zero_flag(Snd_main_bgm_tbl[no][i]);
      ssw.bgm[i].Vol = get_base_volume(Snd_main_bgm_tbl[no][i]);
      ssw.bgm[i].Vol_save = get_base_volume(Snd_main_bgm_tbl[no][i]);
      ssw.bgm[i].Base_vol = get_volume(Snd_main_bgm_tbl[no][i]);
      ssw.bgm[i].Id = -1;
    }
    sprintf(ssw.Main_file, "main%02x.dat", no);
    sprintf(path, "bio19/sound/bgm/main%02x.dat", no);
    break;
  case 7:
    break;
  }
  if (type == SND_LOAD_SUB_BGM || type == SND_LOAD_MAIN_BGM) {
    memset(&ssw.Load, 0, sizeof(ssw.Load));
    memset(ssw.Stack, 0, sizeof(ssw.Stack));
    strcpy(ssw.Load.Name, path);
    ssw.Load.Type = type;
    ssw.Load.Prio = Snd_load_prio[type];
    DPRINTF("read bgm file %s\n", path);
    OSCreateThread(&ssw.Thread, Snd_bgm_load_thread, &ssw.Load, &ssw.Stack[0xffc], 0xffc, 0x1a, 1);
    DPRINTF("ssw.thread_id : %x\n", OSResumeThread(&ssw.Thread), ssw.Thread);
  }
  return 1;
}

/* Waits for the BGM load thread. */
long SndSyncLoadBGM(void) {
  volatile long end;

  do {
    Task_sleep(1);
    end = OSIsThreadTerminated(&ssw.Thread);
  } while (end == 0);
  DPRINTF("--- SndSyncLoadBGM - load end! ---\n");
  return 1;
}

/* Reads the voice bank /bio19/sound/voice/<name>.DAT, dropping the one loaded before. */
long SndLoadVoice(char *name) {
  char path[0x104];

  DPRINTF("--- SndLoadVoice - %s ---\n", name);
  if (ssw.Voice_loaded == 1) {
    DPRINTF("one pop\n");
    if (sndFXCheck(ssw.Voice_id) != -1) {
      DPRINTF("######## now playing! #########\n");
    }
    sndPopGroup();
    ssw.Voice_loaded = 0;
    ssw.Pop_cnt--;
    ssw.musyx[ssw.Voice_no].Flag = 0;
  }
  sprintf(path, "/bio19/sound/voice/%s.DAT", name);
  DPRINTF("file name : %s\n", path);
  do {
    ssw.Voice_no = load_push(path, SND_LOAD_VOICE, Snd_load_prio[SND_LOAD_VOICE]);
  } while (ssw.Voice_no < 0);
  if (ssw.Voice_no != 0xffff) {
    ssw.Voice_loaded = 1;
  }
  DPRINTF("--- SndLoadVoice ---\n");
  return 1;
}

long SndOutputMode(long mono) {
  if (mono) {
    sndOutputMode(0);
  } else {
    sndOutputMode(1);
  }
  return 1;
}

long SndPlayVoice(void) {
  long vol;

  DPRINTF("--- SndPlayVoice ---\n");
  if (ssw.Voice_loaded == 0) {
    DPRINTF("data no load???\n");
    return 0;
  }
  if ((ssw.Voice_id = sndFXStartEx(0x107, 0xff, 0x40, 0)) == -1) {
    DPRINTF("sndFXStart Failed.\n");
    return 0;
  }
  vol = ssw.Se_vol * Snd.Se_vol / 127;
  if (vol > 127) {
    vol = 127;
  }
  DPRINTF("play volume : %d\n", vol);
  sndFXCtrl(ssw.Voice_id, 7, vol);
  return 1;
}

long SndStopVoice(void) {
  DPRINTF("--- SndStopVoice - st ---\n");
  if (sndFXCheck(ssw.Voice_id) == -1) {
    DPRINTF("no play or now stoped\n");
    return 1;
  }
  if (sndFXCtrl(ssw.Voice_id, 7, 0) == 0) {
    DPRINTF("zero volume failed.\n");
  }
  if (sndFXKeyOff(ssw.Voice_id) == 0) {
    DPRINTF("stop failed\n");
  }
  DPRINTF("--- SndStopVoice - ed ---\n");
  return 1;
}

long SndCheckPlayVoice(void) {
  if (sndFXCheck(ssw.Voice_id) == -1) {
    ssw.Voice_id = -1;
    DPRINTF("--- SndCheckPlayVoice - paly end ---\n");
    return 0;
  }
  return 1;
}

/* Reapplies volume and pan to the playing BGMs of a type. */
long SndUpdateBgmParam(long type) {
  long i;
  long vol;

  DPRINTF("--- SndUpdateBgmParam - %d ---\n", type);
  switch (type) {
  case 0:
    for (i = 0; i < 3; i++) {
      if (sndFXCheck(ssw.bgm[i].Id) != -1) {
        vol = ssw.bgm[i].Base_vol * ssw.bgm[i].Vol / 127;
        vol = vol * Snd.Bgm_vol / 127;
        vol = vol * ssw.Bgm_vol / 127;
        DPRINTF("set volume %d : %d(%d %d) pan : %d\n", i, vol, ssw.bgm[i].Base_vol, ssw.bgm[i].Vol,
         ssw.bgm[i].Pan);
        sndFXCtrl(ssw.bgm[i].Id, 7, vol);
        sndFXCtrl(ssw.bgm[i].Id, 10, ssw.bgm[i].Pan);
      }
    }
    break;
  case 1:
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 0) {
        update_sbb(i);
        DPRINTF("sub0 change param : %d\n", i);
      }
    }
    break;
  case 2:
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 1) {
        update_sbb(i);
        DPRINTF("sub1 change param : %d\n", i);
      }
    }
    break;
  }
  return 1;
}

/* Keys off every playing SE, marking the ones to restart in SndAllRestartSE. */
long SndAllKeyOffSE(void) {
  long i;

  DPRINTF("--- SndAllKeyOffSE - start ---\n");
  for (i = 0; i < 24; i++) {
    if (sndFXCheck(ssw.voice[i].Id) != -1) {
      DPRINTF("stop channel no %d voice %d request %d lr %d %d\n", i, ssw.voice[i].Id, ssw.voice[i].Prog,
       ssw.voice[i].Vol_l, ssw.voice[i].Vol_r);
      if (sndFXCtrl(ssw.voice[i].Id, 7, 0) == 0) {
        DPRINTF("??? zero volume failed.\n");
      }
      if (sndFXKeyOff(ssw.voice[i].Id) == 0) {
        DPRINTF("??? key off failed.\n");
      }
      if (ssw.voice[i].Prog >= 0xb0 && ssw.voice[i].Stat == 0) {
        DPRINTF("set restart\n");
        ssw.voice[i].Restart = 1;
        ssw.voice[i].Rs_vol = sqrt((ssw.voice[i].Vol_l + ssw.voice[i].Vol_r) / 2);
        ssw.voice[i].Rs_prog = ssw.voice[i].Prog;
      } else {
        ssw.voice[i].Restart = 0;
      }
    } else {
      ssw.voice[i].Restart = 0;
    }
  }
  DPRINTF("--- SndAllKeyOffSE -  end  ---\n");
  return 1;
}

/* Unused: only its strings are left. */
long SndAllRestartSE(void) {
  long i;

  DPRINTF("--- SndAllRestartSE - start ---\n");
  for (i = 0; i < 24; i++) {
    if (ssw.voice[i].Restart == 1) {
      DPRINTF("restart! ");
      if (ssw.voice[i].Stat) {
        DPRINTF("resident se! no restart...\n");
        continue;
      }
      DPRINTF("request : %d vol : %d pan : %d\n", ssw.voice[i].Rs_prog, ssw.voice[i].Rs_vol, ssw.voice[i].Pan);
      ssw.voice[i].Id = sndFXStartEx(ssw.voice[i].Rs_prog, ssw.voice[i].Rs_vol, ssw.voice[i].Pan, 0);
    }
  }
  DPRINTF("--- SndAllRestartSE -  end  ---\n");
  return 1;
}

/* Reapplies the BGM volume option to the main BGMs. */
long SndChangeBGMVolume(void) {
  long i;
  long vol;

  DPRINTF("--- SndChangeBGMVolume - %d ---\n", Snd.Bgm_vol);
  update_sbb(0);
  update_sbb(1);
  update_sbb(2);
  update_sbb(3);
  for (i = 0; i < 3; i++) {
    if (i == 1 && Snd.Snd_seq_data[0].file_id == 0x2c) {
      DPRINTF("--- SndChangeBGMVolume - %d ---\n", i);
      continue;
    }
    if (sndFXCheck(ssw.bgm[i].Id) != -1) {
      vol = ssw.bgm[i].Vol * ssw.bgm[i].Base_vol / 127;
      vol = vol * Snd.Bgm_vol / 127;
      DPRINTF("main bgm[%d] Volume : %d\n", i, vol);
      sndFXCtrl(ssw.bgm[i].Id, 7, vol);
    }
  }
  return 1;
}

/* Highest volume among the BGMs of a type. */
long SndGetMaxBGMVolume(long type) {
  long i;
  long max;
  long vol;
  long ofs;

  max = 0;
  DPRINTF("--- SndGetMaxBGMVolume - %d ---\n", type);
  switch (type) {
  case 0:
    for (i = 0; i < 3; i++) {
      if (max < ssw.bgm[i].Vol) {
        max = ssw.bgm[i].Vol;
      }
    }
    break;
  case 1:
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 0) {
        get_sbb_vol(i, &vol, &ofs);
        if (max < ofs) {
          max = ofs;
        }
      }
    }
    break;
  case 2:
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 1) {
        get_sbb_vol(i, &vol, &ofs);
        if (max < ofs) {
          max = ofs;
        }
      }
    }
    break;
  }
  DPRINTF("result - %d\n", max);
  return max;
}

short get_base_volume(char *name) {
  long i;
  short vol;

  vol = 127;
  DPRINTF("--- get_base_volume - %s ---\n", name);
  for (i = 0; Snd_bank_param[i].Name[0] != 0; i++) {
    if (strcmp(Snd_bank_param[i].Name, name) == 0) {
      DPRINTF("hit : %d\n", Snd_bank_param[i].Base_vol);
      vol = Snd_bank_param[i].Base_vol;
    }
  }
  return vol;
}

short get_volume(char *name) {
  long i;
  short vol;

  vol = 127;
  DPRINTF("--- get_volume - %s ---\n", name);
  for (i = 0; Snd_bank_param[i].Name[0] != 0; i++) {
    if (strcmp(Snd_bank_param[i].Name, name) == 0) {
      DPRINTF("hit : %d\n", Snd_bank_param[i].Vol);
      vol = Snd_bank_param[i].Vol;
    }
  }
  return vol;
}

char get_zero_flag(char *name) {
  long i;
  char flag;

  flag = 0;
  DPRINTF("--- get_zero_flag - %s ---\n", name);
  for (i = 0; Snd_bank_param[i].Name[0] != 0; i++) {
    if (strcmp(Snd_bank_param[i].Name, name) == 0) {
      DPRINTF("hit : %d\n", Snd_bank_param[i].Zero);
      flag = Snd_bank_param[i].Zero;
    }
  }
  return flag;
}

/* Clears the zero-volume start flag of a BGM. */
long SndClearZeroFlag(long type, long no) {
  long i;

  switch (type) {
  case 0:
    ssw.bgm[no].Flag = 0;
    break;
  case 1:
    clear_sbb_flag(no);
    break;
  case 2:
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 1) {
        break;
      }
    }
    if (i < 4) {
      clear_sbb_flag(no + i);
    }
    break;
  }
  return 1;
}

/* Picks the request table of a load type for data no. */
long SndSetLoadNo(long type, long no) {
  DPRINTF("-- SndSetLoadNo - start --\n");
  DPRINTF("   type : %d no : %d\n", type, no);
  ssw.Id_tbl[type] = 0;
  switch (type) {
  case SND_LOAD_CORE:
    ssw.Id_tbl[type] = Snd_core_req_tbl[no];
    break;
  case SND_LOAD_ARMS:
    ssw.Id_tbl[type] = Snd_arms_req_tbl[no];
    break;
  case SND_LOAD_DOOR:
    ssw.Id_tbl[type] = Snd_door_req_tbl[no];
    break;
  case SND_LOAD_VOICE:
    break;
  }
  DPRINTF("-- SndSetLoadNo -  end  --\n");
  return 1;
}

/* Sets the request no of a voice from a load type's table. */
long SndSetRequest(long type, long idx, long ch) {
  DPRINTF("ID_TBL : TYPE %d REQUEST %x INDEX %d\n", type, idx, ch);
  switch (type) {
  case SND_LOAD_ROOM:
    ssw.voice[ch].Prog = idx + 0xd0;
    break;
  case SND_LOAD_ENEMY:
    ssw.voice[ch].Prog = idx + 0xb0;
    break;
  default:
    if (ssw.Id_tbl[type] == 0) {
      DPRINTF("id_tbl null!!!!!!!!!!!!!!!!!!!!!!!\n");
      return 0;
    }
    ssw.voice[ch].Prog = ssw.Id_tbl[type][idx];
    break;
  }
  ssw.voice[ch].Vol = ssw.Vol_tbl[ssw.voice[ch].Prog];
  return 1;
}

/* Drops every loaded SE bank and closes the sub BGM stream. */
long SndAllPop(void) {
  long i;

  for (i = 3; i < 13; i++) {
    DPRINTF("no : %d flag : %d\n", i, ssw.musyx[i].Flag);
    if (ssw.musyx[i].Flag == 1) {
      ssw.musyx[i].Flag = 0;
      ssw.musyx[i].Name[0] = 0;
    }
  }
  DPRINTF("POP COUNT : %d\n", ssw.Pop_cnt);
  for (i = ssw.Pop_cnt; i > 0; i--) {
    sndPopGroup();
    ssw.Pop_cnt--;
  }
  DPRINTF("add count : %d\n", ssw.Pop_cnt);
  if (get_sbb_mode() == 1 && Cd.Sub_read != Snd.Snd_seq_data[1].file_id) {
    DPRINTF("stream close\n");
    SndCloseStream();
  }
  ssw.Main_bank = 0;
  ssw.Sub_bank = 0;
  if (ssw.Voice_loaded == 1) {
    ssw.musyx[ssw.Voice_no].Flag = 0;
    ssw.Voice_loaded = 0;
  }
  return 1;
}

/* Drops the banks loaded after the BGM banks. */
long SndSubPop(void) {
  long i;
  long cnt;

  DPRINTF("--- SndSubPop - %d --- \n", ssw.Sub_bank);
  if (get_sbb_mode() == 1) {
    DPRINTF("chaser event end.close stream.\n");
    SndCloseStream();
  }
  if (ssw.Sub_bank < 3) {
    if (ssw.Pop_cnt == 0) {
      DPRINTF("first? no initialize?\n");
      return 1;
    }
    ssw.Sub_bank = 3;
    if (ssw.Main_bank != 0) {
      DPRINTF("before stage no sub bgm?\n");
      ssw.Sub_bank = ssw.Main_bank + 1;
    }
    if (ssw.Main_on == 1) {
      DPRINTF("on main bgm\n");
      ssw.Sub_bank++;
    }
  }
  cnt = 0;
  for (i = ssw.Sub_bank; i < 13; i++) {
    DPRINTF("no : %d flag : %d ", i, ssw.musyx[i].Flag);
    if (ssw.musyx[i].Flag != 0) {
      ssw.musyx[i].Flag = 0;
      ssw.musyx[i].Name[0] = 0;
      cnt++;
    }
  }
  if (ssw.Voice_loaded == 1) {
    ssw.musyx[ssw.Voice_no].Flag = 0;
  }
  DPRINTF("total pop count : %d\n", cnt);
  for (i = cnt; i > 0; i--) {
    sndPopGroup();
    ssw.Pop_cnt--;
  }
  DPRINTF("remain add count : %d\n", ssw.Pop_cnt);
  (ssw.Pop_cnt >= 0) ? (void)0 : __assert("snd_sub.c", 1112, "ssw.add>=0");
  ssw.Voice_loaded = 0;
  return 1;
}

/* Drops the SE banks, keeping the BGM banks. */
long SndSEPop(void) {
  long start;
  long i;
  long cnt;

  DPRINTF("--- SndSEPop ---\n");
  start = ssw.Sub_bank + 1;
  if (ssw.Sub_bank < 3) {
    if (ssw.Main_bank < 3) {
      DPRINTF("no all bgm?\n");
      start = 3;
    } else {
      DPRINTF("no sub bgm?\n");
      start = ssw.Main_bank + 1;
    }
  }
  cnt = 0;
  for (i = start; i < 13; i++) {
    DPRINTF("no : %d flag : %d ", i, ssw.musyx[i].Flag);
    if (ssw.musyx[i].Flag != 0) {
      ssw.musyx[i].Flag = 0;
      ssw.musyx[i].Name[0] = 0;
      cnt++;
    }
  }
  DPRINTF("total pop count : %d\n", cnt);
  if (ssw.Voice_loaded == 1) {
    DPRINTF("pop voice data\n");
    ssw.musyx[ssw.Voice_no].Flag = 0;
  }
  for (i = cnt; i > 0; i--) {
    sndPopGroup();
    ssw.Pop_cnt--;
  }
  DPRINTF("remain add count : %d\n", ssw.Pop_cnt);
  (ssw.Pop_cnt >= 0) ? (void)0 : __assert("snd_sub.c", 1179, "ssw.add >= 0");
  for (i = 1; i < 5; i++) {
    ssw.Load_flg[i] = 0;
  }
  ssw.Voice_loaded = 0;
  return 1;
}

/* Waits for the load thread before SndAllPop. */
long SndLoadThreadWait(void) {
  long end;

  if (OSIsThreadTerminated(&ssw.Thread) == 1) {
    DPRINTF("load thread is terminat.\n");
  } else {
    DPRINTF("now running load thread... end wait!\n");
    do {
      Thread_sleep(20);
      DVDCheckDisk();
      Dvd_err_loop();
      end = OSIsThreadTerminated(&ssw.Thread);
    } while (end == 0);
    DPRINTF("wait ok next SndAllPop()!\n");
  }
  return 1;
}

/* Starts loading SE data. Types 0, 1 and 4 are resident and returned at once. */
void *SndLoadData(long type, long no, ulong *pSize) {
  DPRINTF("--- SndLoadData - type %d no %d ---\n", type, no);
  SndSetVolumeTable();
  if (type == SND_LOAD_CORE || type == SND_LOAD_ARMS || type == SND_LOAD_DOOR) {
    switch (type) {
    case SND_LOAD_CORE:
      DPRINTF("resident data... no read...\n");
      *pSize = ssw.musyx[0].Size;
      return ssw.musyx[0].pool;
    case SND_LOAD_ARMS:
      *pSize = ssw.musyx[1].Size;
      return ssw.musyx[1].pool;
    case SND_LOAD_DOOR:
      *pSize = ssw.musyx[2].Size;
      return ssw.musyx[2].pool;
    }
  }
  ssw.Load.Type = type;
  ssw.Load.Prio = Snd_load_prio[type];
  ssw.Load.No = no;
  ssw.Load.pSize = pSize;
  OSCreateThread(&ssw.Thread, SELoadFunc, &ssw.Load, &ssw.Stack[0xffc], 0xffc, 0x1a, 1);
  OSResumeThread(&ssw.Thread);
  DPRINTF("--- SndLoadData ---\n", ssw.Load);
  return 0;
}

/* Waits for SndLoadData. */
void *SndSyncLoadData(ulong *pSize) {
  volatile long end;

  do {
    Task_sleep(1);
    end = OSIsThreadTerminated(&ssw.Thread);
  } while (end == 0);
  *pSize = *ssw.Load.pSize;
  return ssw.Load.Result;
}

long SndAllFadeOutSE(void) {
  DPRINTF("--- SndAllFadeOutSE ---\n");
  ssw.Se_fade = 1;
  ssw.Se_fade_vol = 0x80;
  return 1;
}

/* Finds a file in a sound pack's directory. out gets its three part sizes. */
ulong get_pack_size(char *name, ulong type, ulong *out) {
  SND_PACK *tbl;
  long i;
  ulong size;
  char buf[0xE];

  size = 0;
  DPRINTF("--- get_paka_size - %s ---\n", name);
  memset(buf, 0, sizeof(buf));
  for (i = strlen(name); i > 0; i--) {
    if (name[i] == '\\' || name[i] == '/') {
      strcpy(buf, name + i + 1);
      break;
    }
  }
  if (i == 0) {
    strcpy(buf, name);
  }
  DPRINTF("check name : %s\n", buf);
  switch (type) {
  case SND_LOAD_CORE:
    tbl = Snd_pack_core;
    break;
  case SND_LOAD_ARMS:
    tbl = Snd_pack_arms;
    break;
  case SND_LOAD_ROOM:
    tbl = Snd_pack_room;
    break;
  case SND_LOAD_ENEMY:
    tbl = Snd_pack_enem;
    break;
  case SND_LOAD_DOOR:
    tbl = Snd_pack_door;
    break;
  case SND_LOAD_MAIN_BGM:
    tbl = Snd_pack_main;
    break;
  case SND_LOAD_SUB_BGM:
    tbl = Snd_pack_sub;
    break;
  case 7:
    tbl = Snd_pack_sub;
    break;
  case SND_LOAD_VOICE:
    tbl = Snd_pack_voice;
    break;
  }
  for (i = 0; tbl != 0; i++) {
    if (tbl[i].Name[0] == 0) {
      DPRINTF("no hit...\n--- get_pack_size ---\n");
      size = 0;
      out[0] = out[1] = out[2] = size;
      return size;
    }
    if (strcmp(tbl[i].Name, buf) == 0) {
      out[0] = tbl[i].Pool_size;
      out[1] = tbl[i].Proj_size;
      out[2] = tbl[i].Sdir_size;
      size = out[0] + out[1] + out[2] + tbl[i].Samp_size + 12;
      DPRINTF("--- get_pack_size ---\n");
      break;
    }
  }
  return size;
}

/* MusyX sample upload callback: reads the next part of the open sound file. */
void *Snd_upload_cb(ulong offset, ulong bytes) {
  if (ssw.Read_err != 0) {
    return ssw.Buf;
  }
  memset(ssw.Buf, 0, bytes);
  DPRINTF("read size : %d offset : %d\n", bytes, ssw.Read_pos);
  if (DVDReadAsyncPrio(&ssw.Fi, ssw.Buf, bytes, ssw.Read_pos, 0, 2) < 0) {
    DPRINTF("DVDRead failed.\n");
  }
  while ((Sys_work.Drive_status = DVDGetCommandBlockStatus(&ssw.Fi)) != DVD_STATE_END) {
    if (Sys_work.Drive_status == DVD_STATE_FATAL_ERROR || Sys_work.Drive_status == DVD_STATE_NO_DISK ||
        Sys_work.Drive_status == DVD_STATE_COVER_OPEN || Sys_work.Drive_status == DVD_STATE_RETRY ||
        Sys_work.Drive_status == DVD_STATE_WRONG_DISK) {
      ssw.Read_err = 1;
      break;
    }
  }
  ssw.Read_pos += bytes;
  return ssw.Buf;
}

/* 0 on a drive error. */
long Snd_drive_ck(void) {
  long ret;
  long status;

  status = DVDGetDriveStatus();
  switch (status) {
  case DVD_STATE_FATAL_ERROR:
    DPRINTF("DVD Drive Status FATAL ERROR!!!!!!!!!!!!!!!!!!!\n");
    ret = 0;
    break;
  case DVD_STATE_NO_DISK:
    DPRINTF("DVD Drive Status NO DISC ERROR!!!!!!!!!!!!!!!!!!!\n");
    ret = 0;
    break;
  case DVD_STATE_COVER_OPEN:
    DPRINTF("DVD Drive Status COVER OPEN ERROR!!!!!!!!!!!!!!!!!!!\n");
    ret = 0;
    break;
  case DVD_STATE_WRONG_DISK:
    DPRINTF("DVD Drive Status WRONG DISC ERROR!!!!!!!!!!!!!!!!!!!\n");
    ret = 0;
    break;
  case DVD_STATE_RETRY:
    DPRINTF("DVD Drive Status RETRY ERROR!!!!!!!!!!!!!!!!!!!\n");
    ret = 0;
    break;
  default:
    ret = 1;
    break;
  }
  return ret;
}

/* Sets the volume of each request no, with room-specific changes. */
long SndSetVolumeTable(void) {
  long i;

  for (i = 0; i < 0x100; i++) {
    ssw.Vol_tbl[i] = 127;
  }
  ssw.Vol_tbl[9] = 133;
  ssw.Vol_tbl[10] = 130;
  ssw.Vol_tbl[11] = 127;
  ssw.Vol_tbl[12] = 132;
  ssw.Vol_tbl[13] = 125;
  ssw.Vol_tbl[14] = 150;
  ssw.Vol_tbl[15] = 150;
  ssw.Vol_tbl[16] = 105;
  ssw.Vol_tbl[29] = 145;
  ssw.Vol_tbl[34] = 145;
  ssw.Vol_tbl[53] = 135;
  ssw.Vol_tbl[54] = 135;
  ssw.Vol_tbl[55] = 135;
  ssw.Vol_tbl[56] = 135;
  ssw.Vol_tbl[57] = 135;
  ssw.Vol_tbl[58] = 135;
  ssw.Vol_tbl[59] = 135;
  ssw.Vol_tbl[60] = 135;
  ssw.Vol_tbl[61] = 180;
  ssw.Vol_tbl[62] = 150;
  ssw.Vol_tbl[63] = 180;
  ssw.Vol_tbl[64] = 135;
  ssw.Vol_tbl[65] = 135;
  ssw.Vol_tbl[66] = 175;
  ssw.Vol_tbl[67] = 135;
  ssw.Vol_tbl[68] = 135;
  ssw.Vol_tbl[69] = 135;
  ssw.Vol_tbl[70] = 135;
  ssw.Vol_tbl[71] = 135;
  ssw.Vol_tbl[72] = 180;
  ssw.Vol_tbl[73] = 135;
  ssw.Vol_tbl[74] = 150;
  ssw.Vol_tbl[75] = 150;
  ssw.Vol_tbl[76] = 135;
  ssw.Vol_tbl[77] = 185;
  ssw.Vol_tbl[78] = 130;
  ssw.Vol_tbl[79] = 175;
  ssw.Vol_tbl[80] = 185;
  ssw.Vol_tbl[81] = 175;
  ssw.Vol_tbl[82] = 175;
  ssw.Vol_tbl[83] = 135;
  ssw.Vol_tbl[84] = 185;
  ssw.Vol_tbl[85] = 185;
  ssw.Vol_tbl[86] = 150;
  ssw.Vol_tbl[87] = 150;
  ssw.Vol_tbl[88] = 160;
  ssw.Vol_tbl[89] = 150;
  ssw.Vol_tbl[90] = 170;
  ssw.Vol_tbl[91] = 135;
  ssw.Vol_tbl[92] = 135;
  ssw.Vol_tbl[93] = 170;
  ssw.Vol_tbl[94] = 165;
  ssw.Vol_tbl[95] = 150;
  ssw.Vol_tbl[96] = 150;
  ssw.Vol_tbl[97] = 170;
  ssw.Vol_tbl[98] = 170;
  ssw.Vol_tbl[99] = 170;
  ssw.Vol_tbl[100] = 170;
  ssw.Vol_tbl[101] = 135;
  ssw.Vol_tbl[115] = 250;
  ssw.Vol_tbl[116] = 150;
  ssw.Vol_tbl[118] = 140;
  ssw.Vol_tbl[122] = 210;
  ssw.Vol_tbl[123] = 210;
  ssw.Vol_tbl[124] = 240;
  ssw.Vol_tbl[127] = 170;
  ssw.Vol_tbl[128] = 150;
  ssw.Vol_tbl[134] = 155;
  ssw.Vol_tbl[135] = 155;
  ssw.Vol_tbl[135] = 155;
  ssw.Vol_tbl[140] = 150;
  ssw.Vol_tbl[141] = 150;
  ssw.Vol_tbl[144] = 115;
  ssw.Vol_tbl[146] = 200;
  ssw.Vol_tbl[150] = 250;
  ssw.Vol_tbl[152] = 160;
  ssw.Vol_tbl[167] = 160;
  ssw.Vol_tbl[168] = 150;
  ssw.Vol_tbl[169] = 135;
  if (ssw.Load_flg[3] == 0x22 || ssw.Load_flg[3] == 0x24 || ssw.Load_flg[3] == 0x56) {
    ssw.Vol_tbl[176] = 160;
    ssw.Vol_tbl[177] = 160;
    ssw.Vol_tbl[178] = 170;
    ssw.Vol_tbl[179] = 150;
    ssw.Vol_tbl[180] = 150;
    ssw.Vol_tbl[181] = 160;
    ssw.Vol_tbl[182] = 140;
    ssw.Vol_tbl[183] = 190;
    ssw.Vol_tbl[184] = 140;
    ssw.Vol_tbl[185] = 140;
    ssw.Vol_tbl[186] = 140;
    ssw.Vol_tbl[187] = 140;
  }
  if (ssw.Load_flg[3] == 0x24) {
    ssw.Vol_tbl[191] = 160;
  }
  if (ssw.Load_flg[3] == 10 ||
      ssw.Load_flg[3] == 0x12 ||
      ssw.Load_flg[3] == 0x13 ||
      ssw.Load_flg[3] == 0x14 ||
      ssw.Load_flg[3] == 0x15 ||
      ssw.Load_flg[3] == 0x16 ||
      ssw.Load_flg[3] == 0x17 ||
      ssw.Load_flg[3] == 0x26 ||
      ssw.Load_flg[3] == 0x27 ||
      ssw.Load_flg[3] == 0x28 ||
      ssw.Load_flg[3] == 0x29 ||
      ssw.Load_flg[3] == 0x2a ||
      ssw.Load_flg[3] == 0x2b ||
      ssw.Load_flg[3] == 0x40 ||
      ssw.Load_flg[3] == 0x52 ||
      ssw.Load_flg[3] == 0x2d ||
      ssw.Load_flg[3] == 0x32 ||
      ssw.Load_flg[3] == 0x33 ||
      ssw.Load_flg[3] == 0x39 ||
      ssw.Load_flg[3] == 0x42) {
    ssw.Vol_tbl[207] = 175;
  }
  if (ssw.Load_flg[3] == 0x2b) {
    ssw.Vol_tbl[207] = 150;
  }
  if (ssw.Load_flg[3] == 0x39) {
    ssw.Vol_tbl[207] = 240;
  }
  if (G.Stage_no != 4 && G.Room_no != 10 && G.Stage_no != 4 && G.Room_no != 13) {
    ssw.Vol_tbl[228] = 135;
    ssw.Vol_tbl[229] = 240;
  }
  if (G.Stage_no == 0 && G.Room_no == 13) {
    ssw.Vol_tbl[211] = 200;
    ssw.Vol_tbl[212] = 200;
  }
  if (G.Stage_no == 3 && G.Room_no == 0x16) {
    ssw.Vol_tbl[209] = 200;
    ssw.Vol_tbl[211] = 150;
    ssw.Vol_tbl[212] = 200;
    ssw.Vol_tbl[232] = 160;
  }
  if (G.Stage_no == 0 && G.Room_no == 0x14) {
    ssw.Vol_tbl[209] = 200;
  }
  if (G.Stage_no == 1 && G.Room_no == 1) {
    ssw.Vol_tbl[209] = 160;
    ssw.Vol_tbl[210] = 200;
  }
  if (G.Stage_no == 1 && G.Room_no == 0x15) {
    ssw.Vol_tbl[220] = 75;
  }
  if (G.Stage_no == 4 && G.Room_no == 13) {
    ssw.Vol_tbl[214] = 200;
    ssw.Vol_tbl[227] = 200;
  }
  if (G.Stage_no == 4 && G.Room_no == 10) {
    ssw.Vol_tbl[221] = 250;
  }
  if (G.Stage_no == 0 && G.Room_no == 0) {
    G.Cut_no == 0;
  }
  return 1;
}

/* Thread of SndLoadBGM. */
void *Snd_bgm_load_thread(void *arg) {
  SSW_LOAD *p;
  long i;
  long result;

  p = arg;
  do {
    result = load_push(p->Name, p->Type, p->Prio);
  } while (result < 0);
  DPRINTF("result : %d\n", result);
  if (p->Type == SND_LOAD_MAIN_BGM) {
    DPRINTF("load ok. set play information\n");
    ssw.Main_bank = result;
    ssw.Sub_bank = 0;
    for (i = 0; i < 4; i++) {
      ssw.sub[i].Data_id = 0;
    }
    memset(ssw.Sub_file, 0, sizeof(ssw.Sub_file) - 1);
  }
  if (p->Type == SND_LOAD_SUB_BGM) {
    ssw.Sub_bank = result;
  }
  DPRINTF("bgm load process end.exit thread.\n");
  return 0;
}

/* Thread of Snd_common_load: loads the resident banks. */
void *Snd_load_func(void *arg) {
  long res;

  DPRINTF("--- load func - start ---\n");
  do {
    res = load_push("bio19/sound/core.dat", SND_LOAD_CORE, 0);
  } while (res < 0);
  DPRINTF("next arms\n");
  do {
    res = load_push("bio19/sound/arms.dat", SND_LOAD_ARMS, 1);
  } while (res < 0);
  DPRINTF("next door\n");
  do {
    res = load_push("bio19/sound/door.dat", SND_LOAD_DOOR, 2);
  } while (res < 0);
  DPRINTF("--- load func - end -\n");
  return 0;
}

/* Reads a sound pack file into a free bank and pushes it to MusyX. Returns the bank, or -1. */
long load_push(char *name, long type, long prio) {
  SSW_MUSYX *p;
  long res;
  DVDFileInfo fi;
  ulong sizes[3];
  ulong size;
  long total;
  long i;

  DPRINTF("-- load_push - %s - start --\n", name);
  for (i = 0; i < 13; i++) {
    if (ssw.musyx[i].Flag == 0) {
      p = &ssw.musyx[i];
      break;
    }
  }
  if (i >= 13) {
    DPRINTF("overflow load buffer!!!!!!! wait free...\n");
    return -1;
  }
  DPRINTF("hit! no ... %d\n", i);
  size = get_pack_size(name, type, sizes);
  DPRINTF("size : %d %d %d %d\n", size, sizes[0], sizes[1], sizes[2]);
  if (size == 0) {
    DPRINTF("no data?\n");
    return -1;
  }
  strcpy(ssw.musyx[i].Name, name);
  if (DVDOpen(name, &ssw.Fi) == 0) {
    DPRINTF("sound pack file not found.\n");
    return -1;
  }
  total = sizes[0] + sizes[1] + sizes[2];
  total = (total + 0x1f) & ~0x1f;
  DPRINTF("read size : %d\n", total);
  memset(p->pool, 0, 0x8000);
  if (type == SND_LOAD_VOICE) {
    res = Dvd_read(&ssw.Fi, p->pool, total, 0xc, 0);
    if (res < 0) {
      DPRINTF("DVD READ ERROR...HEADER INFO...\n");
      DVDClose(&fi);
      return -1;
    }
  } else {
    res = DVDReadPrio(&ssw.Fi, p->pool, total, 0xc, 2);
    if (res < 0) {
      DVDClose(&fi);
      return -1;
    }
  }
  p->Proj = (char *)p->pool + sizes[0];
  p->Sdir = (char *)p->Proj + sizes[1];
  ssw.Buf = Sys_heap_alloc(&Sys_heap, 0xa000);
  (ssw.Buf != 0) ? (void)0 : __assert("snd_sub.c", 1909, "ssw.buf!=NULL");
  ssw.Read_pos = 12 + sizes[0] + sizes[1] + sizes[2];
  DPRINTF("read sampling data request size : %d offset : %d\n", ssw.Read_pos, 12 + sizes[0] + sizes[1] + sizes[2], ssw.Buf);
  ssw.Read_err = 0;
  DPRINTF("push start no %d\n", i);
  DPRINTF("data addr : %x %x %x %x\n", p->Proj, p->Sdir, p->pool, i);
  if (sndPushGroup(p->Proj, prio, 0, p->Sdir, p->pool) == 0) {
    DPRINTF("sndPushGroup failed!!!!\n");
    Sys_heap_free(&Sys_heap, ssw.Buf);
    return -1;
  }
  if (DVDClose(&ssw.Fi) == 0) {
    DPRINTF("DVDClose failed.\n");
    Sys_heap_free(&Sys_heap, ssw.Buf);
    return 0;
  }
  Sys_heap_free(&Sys_heap, ssw.Buf);
  if (ssw.Read_err != 0) {
    DPRINTF("dvd read error... load_push restart!\n");
    sndPopGroup();
    return -1;
  }
  DPRINTF("   sndPushGroup success\n");
  if (type != SND_LOAD_DOOR && type != SND_LOAD_ARMS && type != SND_LOAD_CORE) {
    ssw.Pop_cnt++;
  }
  ssw.musyx[i].Flag = 1;
  DPRINTF("-- load_push -  end  --\n");
  return i;
}

/* Thread of SndLoadData: room and enemy SE banks. */
void *SELoadFunc(void *arg) {
  SSW_LOAD *p;
  long id;
  long ret;
  char path[0x104];
  long type;
  long no;

  p = arg;
  type = p->Type;
  no = p->No;
  DPRINTF("--- SELoadFunc - type %d no %d ---\n", type, no);
  switch (type) {
  case SND_LOAD_ROOM:
    sprintf(path, "bio19/sound/room/s%03x.dat", no);
    break;
  case SND_LOAD_ENEMY:
    sprintf(path, "bio19/sound/enem/em%02x.dat", no + 1);
    /* falls into case 4, which only had a debug print */
  case SND_LOAD_DOOR:
    DPRINTF("bio19/sound/enem/em%02x.dat");
    break;
  case SND_LOAD_MAIN_BGM:
  case SND_LOAD_SUB_BGM:
  case 7:
  case SND_LOAD_VOICE:
    break;
  }
  DPRINTF("FILE NAME : %s\n", path);
  ret = 0;
  do {
    id = load_push(path, type, Snd_load_prio[type]);
  } while (id < 0);
  *p->pSize = ssw.musyx[id].Size;
  p->Result = ssw.musyx[id].pool;
  return (void *)ret;
}

/* Request no tables for SndSetLoadNo, and the sound pack directories of get_pack_size. */

long Snd_core_req_tbl[14][20] __attribute__((aligned(8))) = {
  { 14, 255, 255, 255, 10, 12, 11, 9, 255, 13, 255, 255, 13, 255, 254, 255, 255, 255, 255, 255 },
  { 15, 255, 255, 255, 10, 12, 11, 9, 255, 13, 255, 255, 13, 255, 254, 255, 255, 255, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 7, 8, 35, 6, 10, 12, 11, 9, 16, 13, 254, 5, 13, 52, 254, 255, 255, 2, 255, 255 },
  { 2, 3, 4, 1, 10, 12, 11, 9, 16, 13, 255, 0, 13, 36, 254, 36, 255, 255, 255, 255 },
  { 51, 47, 50, 48, 10, 12, 11, 9, 16, 13, 255, 49, 13, 36, 254, 36, 255, 255, 255, 255 },
  { 46, 42, 45, 43, 10, 12, 11, 9, 16, 13, 255, 44, 13, 36, 254, 36, 255, 255, 255, 255 },
  { 34, 255, 255, 255, 10, 12, 11, 9, 255, 255, 38, 41, 255, 40, 255, 255, 34, 255, 255, 255 },
  { 255, 29, 30, 31, 255, 28, 33, 32, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 255, 255, 255, 255, 10, 12, 11, 9, 255, 255, 39, 41, 40, 38, 255, 255, 255, 255, 255, 255 },
};

long Snd_door_req_tbl[78][5] = {
  { 165, 166, 172, 255, 255 },
  { 109, 110, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 165, 166, 234, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 107, 108, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 115, 116, 255, 255, 255 },
  { 171, 171, 255, 255, 255 },
  { 120, 121, 175, 173, 255 },
  { 122, 123, 255, 255, 255 },
  { 122, 123, 255, 255, 255 },
  { 103, 102, 255, 255, 255 },
  { 161, 162, 255, 255, 255 },
  { 165, 166, 234, 255, 255 },
  { 124, 174, 255, 255, 255 },
  { 126, 125, 255, 255, 255 },
  { 127, 128, 255, 255, 255 },
  { 118, 119, 255, 255, 255 },
  { 131, 132, 255, 255, 255 },
  { 165, 166, 173, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 115, 116, 255, 255, 255 },
  { 107, 108, 255, 255, 255 },
  { 120, 121, 255, 255, 255 },
  { 120, 121, 255, 255, 255 },
  { 134, 135, 255, 255, 255 },
  { 136, 137, 255, 255, 255 },
  { 136, 137, 255, 255, 255 },
  { 144, 145, 255, 255, 255 },
  { 165, 166, 255, 255, 255 },
  { 120, 121, 255, 255, 255 },
  { 113, 114, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 141, 140, 255, 255, 255 },
  { 163, 163, 255, 255, 255 },
  { 169, 169, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 146, 147, 255, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 148, 149, 255, 255, 255 },
  { 165, 166, 173, 255, 255 },
  { 164, 164, 255, 255, 255 },
  { 150, 151, 255, 255, 255 },
  { 152, 153, 255, 255, 255 },
  { 154, 154, 255, 255, 255 },
  { 169, 169, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 165, 166, 255, 255, 255 },
  { 167, 168, 255, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 163, 163, 255, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 113, 114, 255, 255, 255 },
  { 111, 112, 255, 255, 255 },
  { 130, 129, 255, 255, 255 },
  { 133, 155, 255, 255, 255 },
  { 130, 129, 174, 255, 255 },
  { 165, 166, 174, 255, 255 },
  { 156, 156, 255, 255, 255 },
  { 157, 157, 255, 255, 255 },
  { 158, 158, 255, 255, 255 },
  { 159, 159, 255, 255, 255 },
  { 160, 160, 255, 255, 255 },
  { 142, 143, 255, 255, 255 },
  { 164, 164, 255, 255, 255 },
  { 107, 108, 255, 255, 255 },
  { 165, 166, 175, 173, 255 },
  { 120, 121, 175, 173, 255 },
  { 170, 170, 255, 255, 255 },
  { 104, 104, 255, 255, 255 },
  { 105, 105, 255, 255, 255 },
  { 106, 107, 255, 255, 255 },
  { 255, 255, 255, 255, 255 },
  { 144, 145, 255, 255, 255 },
};

long Snd_arms_req_tbl[21][32] = {
  { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 255, 255, 255, 255, 255, 255, 55, 101, 56, 54, 53, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 61, 60, 62, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 63, 60, 62, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 66, 65, 255, 67, 64, 255, 255, 255, 255, 255, 255, 255, 255, 68, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 72, 71, 62, 69, 70, 73, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 77, 76, 255, 75, 74, 255, 255, 255, 255, 255, 255, 255, 255, 255, 78, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 80, 76, 255, 75, 74, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 79, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 80, 76, 255, 75, 74, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 81, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 80, 76, 255, 75, 74, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 82, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 84, 83, 255, 255, 255, 255, 255, 255, 255, 255, 85, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 88, 255, 89, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 86, 87, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 90, 91, 255, 255, 255, 92, 255, 255, 255, 255, 255, 255, 255, 68, 255, 255, 255, 255, 255, 255, 255, 254, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 93, 60, 62, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 94, 91, 95, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 94, 91, 95, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 97, 65, 255, 96, 96, 255, 255, 255, 255, 255, 255, 255, 255, 68, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 98, 60, 62, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 99, 60, 62, 57, 59, 58, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 100, 65, 255, 67, 64, 255, 255, 255, 255, 255, 255, 255, 255, 68, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
  { 90, 91, 255, 255, 255, 92, 255, 255, 255, 255, 255, 255, 255, 68, 255, 255, 255, 255, 255, 255, 255, 254, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 },
};

SND_PACK Snd_pack_arms[2] = {
  { "arms.dat", 0x944, 0x230, 0xDCC, 0x785E0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_door[2] = {
  { "door.dat", 0xDF4, 0x328, 0x14D4, 0x21DAA0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_core[2] = {
  { "core.dat", 0xB74, 0x258, 0x100C, 0x15BE00 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_enem[88] = {
  { "em01.dat", 0x3D4, 0x184, 0x5A4, 0x57D00 },
  { "em02.dat", 0x3A4, 0x184, 0x55C, 0x4E100 },
  { "em03.dat", 0x3D4, 0x184, 0x5A4, 0x56200 },
  { "em04.dat", 0x3D4, 0x184, 0x5A4, 0x59460 },
  { "em05.dat", 0x3D4, 0x184, 0x5A4, 0x58B80 },
  { "em06.dat", 0x3D4, 0x184, 0x5A4, 0x55BE0 },
  { "em07.dat", 0x3D4, 0x184, 0x5A4, 0x59200 },
  { "em08.dat", 0x3D4, 0x184, 0x5A4, 0x58380 },
  { "em09.dat", 0x3D4, 0x184, 0x5A4, 0x50440 },
  { "em0a.dat", 0x314, 0x184, 0x484, 0x3BF60 },
  { "em0b.dat", 0x4F4, 0x184, 0x754, 0x4C860 },
  { "em0c.dat", 0x3D4, 0x184, 0x5A4, 0x52B40 },
  { "em0d.dat", 0x3D4, 0x184, 0x5A4, 0x4F500 },
  { "em0e.dat", 0x3D4, 0x184, 0x5A4, 0x55560 },
  { "em0f.dat", 0x3D4, 0x184, 0x5A4, 0x55B20 },
  { "em10.dat", 0x3D4, 0x184, 0x5A4, 0x53820 },
  { "em11.dat", 0x3D4, 0x184, 0x5A4, 0x55100 },
  { "em12.dat", 0x344, 0x184, 0x4CC, 0x45600 },
  { "em13.dat", 0x74, 0x184, 0x94, 0x4240 },
  { "em14.dat", 0x74, 0x184, 0x94, 0x3B60 },
  { "em15.dat", 0x374, 0x184, 0x514, 0x3D780 },
  { "em16.dat", 0x374, 0x184, 0x514, 0x3BCC0 },
  { "em17.dat", 0x74, 0x184, 0x94, 0x3C60 },
  { "em18.dat", 0x74, 0x184, 0x94, 0x21A0 },
  { "em19.dat", 0x3D4, 0x184, 0x5A4, 0x56DA0 },
  { "em1a.dat", 0x314, 0x184, 0x484, 0x36B40 },
  { "em1b.dat", 0x3D4, 0x184, 0x5A4, 0x54160 },
  { "em1c.dat", 0x3D4, 0x184, 0x5A4, 0x50BA0 },
  { "em1d.dat", 0x3D4, 0x184, 0x5A4, 0x52AE0 },
  { "em1e.dat", 0x3D4, 0x184, 0x5A4, 0x4EF20 },
  { "em1f.dat", 0x314, 0x184, 0x484, 0x35BA0 },
  { "em20.dat", 0x3D4, 0x184, 0x5A4, 0x52C00 },
  { "em21.dat", 0x254, 0x184, 0x364, 0x295E0 },
  { "em22.dat", 0x164, 0x184, 0x1FC, 0x13DA0 },
  { "em23.dat", 0x2E4, 0x184, 0x43C, 0x22460 },
  { "em24.dat", 0x2B4, 0x184, 0x3F4, 0x2F660 },
  { "em25.dat", 0x314, 0x184, 0x484, 0x26580 },
  { "em26.dat", 0x1C4, 0x184, 0x28C, 0x13140 },
  { "em27.dat", 0x374, 0x184, 0x514, 0x38CE0 },
  { "em28.dat", 0x374, 0x184, 0x514, 0x3B480 },
  { "em29.dat", 0x2B4, 0x184, 0x3F4, 0x2B780 },
  { "em2a.dat", 0x374, 0x184, 0x514, 0x3DF20 },
  { "em2b.dat", 0x374, 0x184, 0x514, 0x3B480 },
  { "em2c.dat", 0x374, 0x184, 0x514, 0x3BCC0 },
  { "em2d.dat", 0x554, 0x188, 0x7E4, 0x72200 },
  { "em2e.dat", 0x344, 0x188, 0x4CC, 0x4AE20 },
  { "em2f.dat", 0x5E4, 0x188, 0x8BC, 0x7E820 },
  { "em30.dat", 0x5E4, 0x188, 0x8BC, 0x7F7C0 },
  { "em31.dat", 0x614, 0x184, 0x904, 0x82000 },
  { "em32.dat", 0x2E4, 0x188, 0x43C, 0x48C80 },
  { "em33.dat", 0x344, 0x188, 0x4CC, 0x4C8E0 },
  { "em34.dat", 0x344, 0x188, 0x4CC, 0x4AE20 },
  { "em35.dat", 0x2E4, 0x188, 0x43C, 0x48C80 },
  { "em36.dat", 0x5B4, 0x188, 0x874, 0x76240 },
  { "em37.dat", 0x5E4, 0x188, 0x8BC, 0x82CC0 },
  { "em38.dat", 0x5E4, 0x188, 0x8BC, 0x83380 },
  { "em39.dat", 0x524, 0x188, 0x79C, 0x72240 },
  { "em3a.dat", 0x344, 0x188, 0x4CC, 0x4C380 },
  { "em3b.dat", 0x314, 0x184, 0x484, 0x45A80 },
  { "em3c.dat", 0xA4, 0x184, 0xDC, 0xDD40 },
  { "em3d.dat", 0x3A4, 0x184, 0x55C, 0x438E0 },
  { "em3e.dat", 0x1F4, 0x184, 0x2D4, 0x49080 },
  { "em3f.dat", 0x1C4, 0x184, 0x28C, 0x1D920 },
  { "em40.dat", 0x434, 0x188, 0x634, 0x5CA20 },
  { "em41.dat", 0x374, 0x184, 0x514, 0x38CE0 },
  { "em42.dat", 0x314, 0x184, 0x484, 0x3E480 },
  { "em43.dat", 0x374, 0x184, 0x514, 0x40620 },
  { "em44.dat", 0x314, 0x188, 0x484, 0x4A8C0 },
  { "em45.dat", 0x314, 0x184, 0x484, 0x397C0 },
  { "em46.dat", 0x254, 0x184, 0x364, 0x20E80 },
  { "em47.dat", 0x344, 0x184, 0x4CC, 0x3D3A0 },
  { "em48.dat", 0x254, 0x184, 0x364, 0x2B660 },
  { "em49.dat", 0x3A4, 0x184, 0x55C, 0x47500 },
  { "em4a.dat", 0x344, 0x184, 0x4CC, 0x50000 },
  { "em4b.dat", 0x44, 0x180, 0x4C, 0x1C60 },
  { "em4c.dat", 0x3A4, 0x184, 0x55C, 0x43540 },
  { "em4d.dat", 0x434, 0x188, 0x634, 0x6FF60 },
  { "em4e.dat", 0x314, 0x184, 0x484, 0x33000 },
  { "em4f.dat", 0x3A4, 0x184, 0x55C, 0x40D40 },
  { "em50.dat", 0x3A4, 0x184, 0x55C, 0x4C1C0 },
  { "em51.dat", 0x3D4, 0x184, 0x5A4, 0x5A480 },
  { "em52.dat", 0x314, 0x184, 0x484, 0x3B620 },
  { "em53.dat", 0x1C4, 0x184, 0x28C, 0x15F40 },
  { "em54.dat", 0x314, 0x184, 0x484, 0x4D9C0 },
  { "em55.dat", 0x614, 0x184, 0x904, 0x87A00 },
  { "em56.dat", 0x314, 0x184, 0x484, 0x45A80 },
  { "em57.dat", 0x2E4, 0x184, 0x43C, 0x24760 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_room[171] = {
  { "s000.dat", 0xA4, 0x224, 0xDC, 0x4600 },
  { "s100.dat", 0x1C4, 0x224, 0x28C, 0x1ACC0 },
  { "s101.dat", 0x2E4, 0x224, 0x43C, 0x2D980 },
  { "s102.dat", 0x134, 0x224, 0x1B4, 0xB7E0 },
  { "s103.dat", 0x284, 0x224, 0x3AC, 0x2BD60 },
  { "s104.dat", 0x224, 0x224, 0x31C, 0x1DC60 },
  { "s105.dat", 0x194, 0x224, 0x244, 0x11240 },
  { "s106.dat", 0x344, 0x224, 0x4CC, 0x34960 },
  { "s107.dat", 0x274, 0x224, 0x3AC, 0x1DE60 },
  { "s108.dat", 0x314, 0x224, 0x484, 0x3BA40 },
  { "s109.dat", 0xF4, 0x224, 0x16C, 0xB8E0 },
  { "s10a.dat", 0x244, 0x224, 0x364, 0x1FE80 },
  { "s10b.dat", 0x154, 0x224, 0x1FC, 0x13840 },
  { "s10c.dat", 0x194, 0x224, 0x244, 0x1C480 },
  { "s10d.dat", 0x224, 0x224, 0x31C, 0x254A0 },
  { "s10e.dat", 0x154, 0x224, 0x1FC, 0xEB00 },
  { "s10f.dat", 0x104, 0x224, 0x16C, 0xE680 },
  { "s110.dat", 0xF4, 0x224, 0x16C, 0xC140 },
  { "s111.dat", 0x2B4, 0x224, 0x3F4, 0x2E000 },
  { "s112.dat", 0x124, 0x224, 0x1B4, 0xE540 },
  { "s113.dat", 0x154, 0x224, 0x1FC, 0x13D80 },
  { "s114.dat", 0xF4, 0x224, 0x16C, 0x133E0 },
  { "s115.dat", 0x124, 0x224, 0x1B4, 0x124E0 },
  { "s116.dat", 0x194, 0x224, 0x244, 0xF340 },
  { "s117.dat", 0x224, 0x224, 0x31C, 0x202E0 },
  { "s118.dat", 0x154, 0x224, 0x1FC, 0x19EE0 },
  { "s119.dat", 0x184, 0x224, 0x244, 0x18440 },
  { "s11a.dat", 0x1F4, 0x224, 0x2D4, 0x2F020 },
  { "s11b.dat", 0x494, 0x224, 0x6C4, 0x3CEA0 },
  { "s11c.dat", 0x2CC, 0x224, 0x3F4, 0x57620 },
  { "s11d.dat", 0x134, 0x224, 0x1B4, 0xB7E0 },
  { "s11e.dat", 0x284, 0x224, 0x3AC, 0x2BD60 },
  { "s11f.dat", 0x1C4, 0x224, 0x28C, 0x172C0 },
  { "s120.dat", 0x214, 0x224, 0x31C, 0x1FA00 },
  { "s121.dat", 0x2A4, 0x224, 0x3F4, 0x1D9A0 },
  { "s122.dat", 0x2A4, 0x224, 0x3F4, 0x24F20 },
  { "s123.dat", 0x2A4, 0x224, 0x3F4, 0x54040 },
  { "s124.dat", 0x244, 0x224, 0x364, 0x1FE80 },
  { "s125.dat", 0xF4, 0x224, 0x16C, 0xEFC0 },
  { "s200.dat", 0x314, 0x224, 0x484, 0x4AF20 },
  { "s201.dat", 0x52C, 0x224, 0x7E4, 0x5AFA0 },
  { "s202.dat", 0x244, 0x22C, 0x364, 0x1E960 },
  { "s203.dat", 0x244, 0x224, 0x364, 0x20FA0 },
  { "s204.dat", 0x2A4, 0x224, 0x3F4, 0x26920 },
  { "s205.dat", 0x334, 0x224, 0x4CC, 0x344A0 },
  { "s206.dat", 0x244, 0x224, 0x364, 0x1E380 },
  { "s207.dat", 0x364, 0x224, 0x514, 0x43B60 },
  { "s208.dat", 0x33C, 0x224, 0x514, 0x31260 },
  { "s209.dat", 0x1E4, 0x224, 0x2D4, 0x169C0 },
  { "s20a.dat", 0x3DC, 0x224, 0x5EC, 0x5B9A0 },
  { "s20b.dat", 0x3A4, 0x224, 0x55C, 0x39120 },
  { "s20c.dat", 0x2B4, 0x230, 0x3F4, 0x2F340 },
  { "s20d.dat", 0x314, 0x224, 0x484, 0x512C0 },
  { "s20e.dat", 0x2E4, 0x224, 0x43C, 0x30540 },
  { "s20f.dat", 0x1B4, 0x224, 0x28C, 0x212E0 },
  { "s210.dat", 0x334, 0x224, 0x4CC, 0x3EB40 },
  { "s211.dat", 0x42C, 0x228, 0x67C, 0x4C600 },
  { "s212.dat", 0x1F4, 0x224, 0x2D4, 0x39000 },
  { "s213.dat", 0x124, 0x224, 0x1B4, 0xC160 },
  { "s214.dat", 0x3C4, 0x224, 0x5A4, 0x4A3E0 },
  { "s215.dat", 0x2A4, 0x224, 0x3F4, 0x39F00 },
  { "s216.dat", 0x194, 0x224, 0x244, 0x1C480 },
  { "s217.dat", 0x3A4, 0x224, 0x55C, 0x76A40 },
  { "s218.dat", 0x244, 0x224, 0x364, 0x24CC0 },
  { "s219.dat", 0x274, 0x224, 0x3AC, 0x21760 },
  { "s21a.dat", 0x1E4, 0x224, 0x2D4, 0x195A0 },
  { "s21b.dat", 0x194, 0x224, 0x244, 0x19DC0 },
  { "s300.dat", 0x314, 0x224, 0x484, 0x34760 },
  { "s301.dat", 0x214, 0x224, 0x31C, 0x224A0 },
  { "s302.dat", 0x214, 0x224, 0x31C, 0x1AD40 },
  { "s303.dat", 0x194, 0x224, 0x244, 0xF160 },
  { "s304.dat", 0x214, 0x224, 0x31C, 0x203E0 },
  { "s305.dat", 0x3A4, 0x224, 0x55C, 0x32F80 },
  { "s306.dat", 0x284, 0x224, 0x3AC, 0x24580 },
  { "s307.dat", 0x254, 0x224, 0x364, 0x19AE0 },
  { "s308.dat", 0x154, 0x224, 0x1FC, 0x13100 },
  { "s309.dat", 0x344, 0x224, 0x55C, 0x43E20 },
  { "s30a.dat", 0x124, 0x224, 0x1B4, 0x186A0 },
  { "s30b.dat", 0x394, 0x228, 0x55C, 0x4D1E0 },
  { "s30c.dat", 0x564, 0x224, 0x8BC, 0x13BD40 },
  { "s30d.dat", 0x3F4, 0x224, 0x5EC, 0x3C2E0 },
  { "s30e.dat", 0x2D4, 0x224, 0x43C, 0x40BE0 },
  { "s30f.dat", 0x364, 0x224, 0x514, 0x40000 },
  { "s310.dat", 0x2B4, 0x224, 0x3F4, 0x29900 },
  { "s311.dat", 0x2B4, 0x224, 0x3F4, 0x18B20 },
  { "s312.dat", 0x2D4, 0x224, 0x43C, 0x3BC40 },
  { "s313.dat", 0x244, 0x224, 0x364, 0x34540 },
  { "s314.dat", 0x1E4, 0x224, 0x2D4, 0x2CFC0 },
  { "s315.dat", 0x1C4, 0x224, 0x28C, 0x20120 },
  { "s316.dat", 0x394, 0x224, 0x55C, 0x575C0 },
  { "s317.dat", 0x2D4, 0x224, 0x43C, 0x3D5E0 },
  { "s400.dat", 0x314, 0x224, 0x484, 0x2DEA0 },
  { "s401.dat", 0x254, 0x224, 0x364, 0x241A0 },
  { "s402.dat", 0x314, 0x224, 0x484, 0x35400 },
  { "s403.dat", 0x194, 0x224, 0x244, 0x181A0 },
  { "s404.dat", 0x2E4, 0x224, 0x43C, 0x47780 },
  { "s405.dat", 0x1F4, 0x224, 0x2D4, 0x237E0 },
  { "s406.dat", 0x224, 0x224, 0x31C, 0x20380 },
  { "s407.dat", 0x104, 0x224, 0x16C, 0x9620 },
  { "s408.dat", 0x284, 0x224, 0x3AC, 0x2F640 },
  { "s409.dat", 0x194, 0x224, 0x244, 0x1ECE0 },
  { "s40a.dat", 0x2B4, 0x224, 0x3F4, 0x2A9C0 },
  { "s40b.dat", 0x2EC, 0x224, 0x484, 0x413C0 },
  { "s40c.dat", 0x254, 0x224, 0x364, 0x22060 },
  { "s40d.dat", 0x474, 0x224, 0x67C, 0x88C00 },
  { "s40e.dat", 0x314, 0x224, 0x484, 0x2C7A0 },
  { "s40f.dat", 0x1F4, 0x224, 0x2D4, 0x1CCE0 },
  { "s410.dat", 0x2B4, 0x224, 0x3F4, 0x5E600 },
  { "s411.dat", 0x2B4, 0x224, 0x3F4, 0x259E0 },
  { "s412.dat", 0x224, 0x224, 0x31C, 0x5DA20 },
  { "s413.dat", 0x194, 0x224, 0x244, 0x18A60 },
  { "s414.dat", 0x104, 0x224, 0x16C, 0x6860 },
  { "s415.dat", 0x43C, 0x224, 0x67C, 0x552E0 },
  { "s417.dat", 0x314, 0x224, 0x484, 0x2C740 },
  { "s500.dat", 0x37C, 0x224, 0x55C, 0x40380 },
  { "s501.dat", 0x224, 0x22C, 0x31C, 0x24A60 },
  { "s502.dat", 0x3D4, 0x224, 0x5A4, 0x42640 },
  { "s503.dat", 0x31C, 0x224, 0x4CC, 0x3F720 },
  { "s504.dat", 0x2D4, 0x22C, 0x43C, 0x30000 },
  { "s505.dat", 0x224, 0x224, 0x31C, 0x21CC0 },
  { "s506.dat", 0x344, 0x224, 0x4CC, 0x2AB60 },
  { "s507.dat", 0x254, 0x224, 0x364, 0x28440 },
  { "s508.dat", 0x36C, 0x228, 0x55C, 0x59C60 },
  { "s509.dat", 0x34C, 0x224, 0x55C, 0x5E9C0 },
  { "s50a.dat", 0x55C, 0x224, 0x82C, 0x6A0E0 },
  { "s50b.dat", 0x194, 0x224, 0x244, 0x32860 },
  { "s50c.dat", 0x164, 0x224, 0x1FC, 0x1DFE0 },
  { "s50d.dat", 0x6B4, 0x224, 0xA24, 0x7B580 },
  { "s50e.dat", 0x1A4, 0x228, 0x2D4, 0x4E880 },
  { "s50f.dat", 0x1C4, 0x224, 0x28C, 0x177E0 },
  { "s510.dat", 0x374, 0x224, 0x514, 0x30160 },
  { "s600.dat", 0xA4, 0x228, 0xDC, 0x3F60 },
  { "s601.dat", 0x164, 0x234, 0x1FC, 0x12920 },
  { "s607.dat", 0x194, 0x234, 0x244, 0xE200 },
  { "s60b.dat", 0x104, 0x224, 0x16C, 0x9A60 },
  { "s60e.dat", 0x134, 0x224, 0x1B4, 0xB3C0 },
  { "s61b.dat", 0x194, 0x224, 0x244, 0xF880 },
  { "s61c.dat", 0xA4, 0x234, 0xDC, 0x8240 },
  { "s61d.dat", 0x104, 0x224, 0x16C, 0x8F00 },
  { "s61e.dat", 0x134, 0x224, 0x1B4, 0xC080 },
  { "s61f.dat", 0x194, 0x224, 0x244, 0x12000 },
  { "s620.dat", 0x184, 0x224, 0x244, 0x15B40 },
  { "s621.dat", 0x1C4, 0x224, 0x28C, 0x11480 },
  { "s622.dat", 0x284, 0x224, 0x3AC, 0x21480 },
  { "s623.dat", 0x194, 0x224, 0x244, 0x149A0 },
  { "s624.dat", 0x1F4, 0x224, 0x2D4, 0x15C00 },
  { "s700.dat", 0x1E4, 0x224, 0x2D4, 0x19A20 },
  { "s701.dat", 0x2E4, 0x224, 0x43C, 0x2E420 },
  { "s702.dat", 0x194, 0x224, 0x244, 0xF2A0 },
  { "s703.dat", 0x1B4, 0x224, 0x28C, 0x127C0 },
  { "s704.dat", 0x1F4, 0x224, 0x2D4, 0x12D00 },
  { "s705.dat", 0x1F4, 0x224, 0x2D4, 0x197E0 },
  { "s706.dat", 0x194, 0x224, 0x244, 0xF2A0 },
  { "s707.dat", 0x194, 0x224, 0x244, 0xF2A0 },
  { "s708.dat", 0x1F4, 0x224, 0x2D4, 0x1B2E0 },
  { "s709.dat", 0x194, 0x224, 0x244, 0xF2A0 },
  { "s70a.dat", 0xA4, 0x224, 0xDC, 0x5B80 },
  { "s70b.dat", 0x284, 0x224, 0x3AC, 0x15A60 },
  { "s70c.dat", 0x134, 0x224, 0x1B4, 0x107A0 },
  { "s70d.dat", 0x134, 0x230, 0x1B4, 0xD720 },
  { "s70e.dat", 0x194, 0x224, 0x244, 0xF2A0 },
  { "s70f.dat", 0xA4, 0x230, 0xDC, 0x3F60 },
  { "s710.dat", 0x194, 0x224, 0x244, 0x13820 },
  { "s711.dat", 0x1C4, 0x224, 0x28C, 0x117E0 },
  { "s712.dat", 0x134, 0x22C, 0x1B4, 0x18CC0 },
  { "s713.dat", 0x104, 0x224, 0x16C, 0x8A20 },
  { "s714.dat", 0x134, 0x22C, 0x1B4, 0xD720 },
  { "s718.dat", 0x124, 0x224, 0x1B4, 0xD1A0 },
  { "s71a.dat", 0x194, 0x224, 0x244, 0xEE20 },
  { "s71b.dat", 0x194, 0x224, 0x244, 0x19DC0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_main[59] = {
  { "main00.dat", 0xE4, 0x64, 0x124, 0x400B00 },
  { "main01.dat", 0xC4, 0x64, 0x94, 0x340EC0 },
  { "main02.dat", 0xC4, 0x64, 0x94, 0x29D500 },
  { "main03.dat", 0xC4, 0x64, 0x94, 0x29D4C0 },
  { "main04.dat", 0xB4, 0x64, 0x94, 0x67580 },
  { "main05.dat", 0xE4, 0x64, 0x124, 0x1A1E40 },
  { "main06.dat", 0xB4, 0x64, 0x94, 0x1AAF20 },
  { "main07.dat", 0xB4, 0x64, 0x94, 0x1B2C80 },
  { "main08.dat", 0xB4, 0x64, 0x94, 0xD660 },
  { "main09.dat", 0x114, 0x64, 0x1B4, 0x1F9400 },
  { "main0a.dat", 0x104, 0x64, 0x124, 0x5BC960 },
  { "main0b.dat", 0xF4, 0x64, 0x124, 0x4BE320 },
  { "main0c.dat", 0x134, 0x64, 0x1B4, 0x51FCC0 },
  { "main0d.dat", 0xE4, 0x64, 0x124, 0xBD800 },
  { "main0e.dat", 0xF4, 0x64, 0x124, 0x4BEEA0 },
  { "main0f.dat", 0x9C, 0x64, 0x124, 0x501A0 },
  { "main10.dat", 0x94, 0x64, 0x94, 0x186400 },
  { "main11.dat", 0xD4, 0x64, 0x124, 0x1A42C0 },
  { "main12.dat", 0xE4, 0x64, 0x124, 0x1A1E40 },
  { "main13.dat", 0xA4, 0x64, 0x94, 0x133080 },
  { "main14.dat", 0x54, 0x60, 0x94, 0x619C0 },
  { "main15.dat", 0x1A4, 0x64, 0x244, 0x1028C0 },
  { "main16.dat", 0x254, 0x64, 0x364, 0x92C20 },
  { "main17.dat", 0xE4, 0x64, 0x124, 0x438740 },
  { "main18.dat", 0xA4, 0x64, 0x94, 0x1EB940 },
  { "main19.dat", 0xF4, 0x64, 0x124, 0x5596C0 },
  { "main1a.dat", 0xB4, 0x64, 0x94, 0x35D240 },
  { "main1b.dat", 0xA4, 0x64, 0x94, 0x1150A0 },
  { "main1c.dat", 0x114, 0x64, 0x1B4, 0x1BB780 },
  { "main1d.dat", 0xB4, 0x64, 0x94, 0x298500 },
  { "main1e.dat", 0x154, 0x64, 0x244, 0x21A000 },
  { "main1f.dat", 0x114, 0x64, 0x1B4, 0x15A180 },
  { "main20.dat", 0x114, 0x64, 0x1B4, 0x1CE020 },
  { "main21.dat", 0x54, 0x60, 0x94, 0x32E00 },
  { "main22.dat", 0x94, 0x64, 0x94, 0xDAD00 },
  { "main23.dat", 0xD4, 0x64, 0x124, 0x127720 },
  { "main24.dat", 0x134, 0x64, 0x124, 0x47780 },
  { "main25.dat", 0x54, 0x60, 0x94, 0x5E880 },
  { "main26.dat", 0x114, 0x64, 0x1B4, 0x1BB780 },
  { "main27.dat", 0x114, 0x64, 0x1B4, 0x1B4160 },
  { "main28.dat", 0x1A4, 0x64, 0x244, 0x3510C0 },
  { "main29.dat", 0xD4, 0x64, 0x124, 0x1F080 },
  { "main2a.dat", 0x194, 0x64, 0x244, 0x88BC40 },
  { "main2b.dat", 0x194, 0x64, 0x244, 0x5B960 },
  { "main2c.dat", 0x124, 0x64, 0x124, 0x2272A0 },
  { "main2d.dat", 0xA4, 0x64, 0x94, 0x240B60 },
  { "main2e.dat", 0x54, 0x60, 0x94, 0x5E880 },
  { "main2f.dat", 0x54, 0x60, 0x94, 0x5E880 },
  { "main30.dat", 0x54, 0x60, 0x94, 0x4D8A0 },
  { "main31.dat", 0xD4, 0x64, 0x124, 0x19AB80 },
  { "main32.dat", 0xA4, 0x64, 0x94, 0xC7900 },
  { "main33.dat", 0xA4, 0x64, 0x94, 0x12F800 },
  { "main38.dat", 0xA4, 0x64, 0x94, 0xBD900 },
  { "main39.dat", 0xA4, 0x64, 0x94, 0x125CC0 },
  { "main3a.dat", 0xA4, 0x64, 0x94, 0x17E100 },
  { "main3b.dat", 0xD4, 0x64, 0x124, 0x3FD640 },
  { "main3c.dat", 0xA4, 0x64, 0x94, 0xC7120 },
  { "main3d.dat", 0xA4, 0x64, 0x94, 0xBBB80 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_sub[74] = {
  { "sub00.dat", 0x164, 0x6C, 0x1B4, 0x288C00 },
  { "sub01.dat", 0xD4, 0x6C, 0x124, 0x346500 },
  { "sub02.dat", 0xE4, 0x6C, 0x124, 0x108140 },
  { "sub03.dat", 0x1F4, 0x6C, 0x244, 0x8A90E0 },
  { "sub04.dat", 0xF4, 0x6C, 0x124, 0x4BE320 },
  { "sub05.dat", 0xB4, 0x6C, 0x94, 0x67580 },
  { "sub06.dat", 0x154, 0x6C, 0x1B4, 0x169940 },
  { "sub07.dat", 0xA4, 0x6C, 0x94, 0xB0380 },
  { "sub08.dat", 0x94, 0x6C, 0x94, 0xDAD00 },
  { "sub09.dat", 0xF4, 0x6C, 0x124, 0xC5E00 },
  { "sub0a.dat", 0x164, 0x6C, 0x1B4, 0x2E8AA0 },
  { "sub0b.dat", 0xA4, 0x6C, 0x94, 0x624C0 },
  { "sub0c.dat", 0x114, 0x6C, 0x1B4, 0x1C35C0 },
  { "sub0d.dat", 0x174, 0x6C, 0x1B4, 0xAB840 },
  { "sub0e.dat", 0x134, 0x6C, 0x124, 0x2AEEC0 },
  { "sub0f.dat", 0x194, 0x6C, 0x244, 0x3FCDC0 },
  { "sub10.dat", 0x94, 0x6C, 0x94, 0x51DE0 },
  { "sub11.dat", 0x154, 0x6C, 0x1B4, 0x189320 },
  { "sub12.dat", 0x194, 0x6C, 0x244, 0x345240 },
  { "sub13.dat", 0x114, 0x6C, 0x1B4, 0x6DE20 },
  { "sub14.dat", 0xB4, 0x6C, 0x94, 0x278A80 },
  { "sub15.dat", 0xE4, 0x6C, 0x124, 0x1A1E40 },
  { "sub16.dat", 0xC4, 0x6C, 0x94, 0x340EC0 },
  { "sub17.dat", 0x164, 0x6C, 0x1B4, 0x35B1C0 },
  { "sub18.dat", 0x94, 0x6C, 0x94, 0x4D920 },
  { "sub19.dat", 0xD4, 0x6C, 0x124, 0x127720 },
  { "sub1a.dat", 0x164, 0x6C, 0x1B4, 0x333F20 },
  { "sub1b.dat", 0x194, 0x6C, 0x244, 0x472F80 },
  { "sub1c.dat", 0x114, 0x6C, 0x1B4, 0x17B1E0 },
  { "sub1d.dat", 0xD4, 0x6C, 0x1B4, 0x7BC80 },
  { "sub1e.dat", 0x174, 0x6C, 0x1B4, 0x1F2580 },
  { "sub1f.dat", 0xD4, 0x6C, 0x124, 0x26DE80 },
  { "sub20.dat", 0xD4, 0x6C, 0x124, 0x16F240 },
  { "sub21.dat", 0x114, 0x6C, 0x1B4, 0x2264E0 },
  { "sub22.dat", 0xD4, 0x6C, 0x124, 0x65A60 },
  { "sub23.dat", 0x194, 0x6C, 0x244, 0x3F6C0 },
  { "sub24.dat", 0x264, 0x6C, 0x2D4, 0x295E40 },
  { "sub25.dat", 0x194, 0x6C, 0x244, 0x671E00 },
  { "sub26.dat", 0x194, 0x6C, 0x244, 0x67ECA0 },
  { "sub27.dat", 0x174, 0x6C, 0x1B4, 0x641CC0 },
  { "sub28.dat", 0x54, 0x68, 0x94, 0x619C0 },
  { "sub29.dat", 0x54, 0x68, 0x94, 0x5E880 },
  { "sub2a.dat", 0x114, 0x6C, 0x124, 0x372C0 },
  { "sub2b.dat", 0x114, 0x6C, 0x124, 0x204040 },
  { "sub2c.dat", 0x94, 0x6C, 0x124, 0x3A1E0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};

SND_PACK Snd_pack_voice[436] = {
  { "M101A010.DAT", 0x44, 0x4C, 0x4C, 0xAAE0 },
  { "M101A020.DAT", 0x44, 0x4C, 0x4C, 0xCF60 },
  { "M101A030.DAT", 0x44, 0x4C, 0x4C, 0xCF60 },
  { "M101A040.DAT", 0x44, 0x4C, 0x4C, 0x174A0 },
  { "M101A050.DAT", 0x44, 0x4C, 0x4C, 0x1B620 },
  { "M101A060.DAT", 0x44, 0x4C, 0x4C, 0xCF00 },
  { "M101A070.DAT", 0x44, 0x4C, 0x4C, 0x1EFC0 },
  { "M101A080.DAT", 0x44, 0x4C, 0x4C, 0xBC60 },
  { "M101A090.DAT", 0x44, 0x4C, 0x4C, 0x62C0 },
  { "M101A100.DAT", 0x44, 0x4C, 0x4C, 0x9C80 },
  { "M101B010.DAT", 0x44, 0x4C, 0x4C, 0x14E40 },
  { "M107A010.DAT", 0x44, 0x4C, 0x4C, 0x3B00 },
  { "M107A020.DAT", 0x44, 0x4C, 0x4C, 0x3560 },
  { "M107B010.DAT", 0x44, 0x4C, 0x4C, 0xE6A0 },
  { "M107B020.DAT", 0x44, 0x4C, 0x4C, 0x12CC0 },
  { "M107B030.DAT", 0x44, 0x4C, 0x4C, 0x12000 },
  { "M107B040.DAT", 0x44, 0x4C, 0x4C, 0x13C00 },
  { "M107B050.DAT", 0x44, 0x4C, 0x4C, 0x6300 },
  { "M107B060.DAT", 0x44, 0x4C, 0x4C, 0x4760 },
  { "M107B070.DAT", 0x44, 0x4C, 0x4C, 0xD6E0 },
  { "M107C010.DAT", 0x44, 0x4C, 0x4C, 0x14940 },
  { "M107C020.DAT", 0x44, 0x4C, 0x4C, 0x9CE0 },
  { "M107C030.DAT", 0x44, 0x4C, 0x4C, 0x124E0 },
  { "M11A_010.DAT", 0x44, 0x4C, 0x4C, 0x338A0 },
  { "M11BA010.DAT", 0x44, 0x4C, 0x4C, 0x37A0 },
  { "M11BA020.DAT", 0x44, 0x4C, 0x4C, 0x57E0 },
  { "M11BA030.DAT", 0x44, 0x4C, 0x4C, 0xF800 },
  { "M11BA040.DAT", 0x44, 0x4C, 0x4C, 0xC880 },
  { "M11BA050.DAT", 0x44, 0x4C, 0x4C, 0xB0C0 },
  { "M11BA060.DAT", 0x44, 0x4C, 0x4C, 0x7C40 },
  { "M11BA070.DAT", 0x44, 0x4C, 0x4C, 0x13000 },
  { "M11BB010.DAT", 0x44, 0x4C, 0x4C, 0x5DC0 },
  { "M11BB020.DAT", 0x44, 0x4C, 0x4C, 0x98A0 },
  { "M11BC010.DAT", 0x44, 0x4C, 0x4C, 0x2E80 },
  { "M11BC020.DAT", 0x44, 0x4C, 0x4C, 0xEE40 },
  { "M11BC030.DAT", 0x44, 0x4C, 0x4C, 0x18900 },
  { "M11BC040.DAT", 0x44, 0x4C, 0x4C, 0x3A20 },
  { "M11BC050.DAT", 0x44, 0x4C, 0x4C, 0x104C0 },
  { "M11BC060.DAT", 0x44, 0x4C, 0x4C, 0x108E0 },
  { "M11BC070.DAT", 0x44, 0x4C, 0x4C, 0x25C0 },
  { "M11BC080.DAT", 0x44, 0x4C, 0x4C, 0x1E0A0 },
  { "M11BC090.DAT", 0x44, 0x4C, 0x4C, 0x6E40 },
  { "M11BC100.DAT", 0x44, 0x4C, 0x4C, 0x58A0 },
  { "M11BC110.DAT", 0x44, 0x4C, 0x4C, 0x11AA0 },
  { "M11BC120.DAT", 0x44, 0x4C, 0x4C, 0xE9E0 },
  { "M11BC130.DAT", 0x44, 0x4C, 0x4C, 0x3F20 },
  { "M11BD010.DAT", 0x44, 0x4C, 0x4C, 0x9EE0 },
  { "M11BE010.DAT", 0x44, 0x4C, 0x4C, 0x1ACA0 },
  { "M11BE020.DAT", 0x44, 0x4C, 0x4C, 0x1ACA0 },
  { "M11BE030.DAT", 0x44, 0x4C, 0x4C, 0x1ACA0 },
  { "M11CA010.DAT", 0x44, 0x4C, 0x4C, 0x8140 },
  { "M123A010.DAT", 0x34, 0x4C, 0x4C, 0x3420 },
  { "M205A010.DAT", 0x44, 0x4C, 0x4C, 0xB180 },
  { "M205A020.DAT", 0x44, 0x4C, 0x4C, 0x1DD00 },
  { "M205A030.DAT", 0x44, 0x4C, 0x4C, 0x1A320 },
  { "M205A040.DAT", 0x44, 0x4C, 0x4C, 0x7F20 },
  { "M205A050.DAT", 0x44, 0x4C, 0x4C, 0x5280 },
  { "M205A060.DAT", 0x44, 0x4C, 0x4C, 0xD500 },
  { "M205A070.DAT", 0x44, 0x4C, 0x4C, 0xD140 },
  { "M205A080.DAT", 0x44, 0x4C, 0x4C, 0x13120 },
  { "M205A090.DAT", 0x44, 0x4C, 0x4C, 0x14140 },
  { "M205A100.DAT", 0x44, 0x4C, 0x4C, 0x70E0 },
  { "M205A110.DAT", 0x44, 0x4C, 0x4C, 0xE340 },
  { "M205A120.DAT", 0x44, 0x4C, 0x4C, 0x10EE0 },
  { "M205B010.DAT", 0x44, 0x4C, 0x4C, 0x6200 },
  { "M205B020.DAT", 0x44, 0x4C, 0x4C, 0x8CE0 },
  { "M205B030.DAT", 0x44, 0x4C, 0x4C, 0x9660 },
  { "M205B040.DAT", 0x44, 0x4C, 0x4C, 0x48C0 },
  { "M205B050.DAT", 0x44, 0x4C, 0x4C, 0x10800 },
  { "M205B060.DAT", 0x44, 0x4C, 0x4C, 0xE040 },
  { "M205B070.DAT", 0x44, 0x4C, 0x4C, 0x1B3E0 },
  { "M207A010.DAT", 0x44, 0x4C, 0x4C, 0xD880 },
  { "M207A020.DAT", 0x44, 0x4C, 0x4C, 0xD280 },
  { "M207A030.DAT", 0x44, 0x4C, 0x4C, 0x5720 },
  { "M207A040.DAT", 0x44, 0x4C, 0x4C, 0xA600 },
  { "M207A050.DAT", 0x44, 0x4C, 0x4C, 0xFB00 },
  { "M207A060.DAT", 0x44, 0x4C, 0x4C, 0x14300 },
  { "M207A070.DAT", 0x44, 0x4C, 0x4C, 0x14160 },
  { "M207A080.DAT", 0x44, 0x4C, 0x4C, 0x4A60 },
  { "M207A090.DAT", 0x44, 0x4C, 0x4C, 0x5FE0 },
  { "M207A100.DAT", 0x44, 0x4C, 0x4C, 0xB8C0 },
  { "M207A110.DAT", 0x44, 0x4C, 0x4C, 0xE7E0 },
  { "M20BA010.DAT", 0x44, 0x4C, 0x4C, 0x5140 },
  { "M20CA010.DAT", 0x44, 0x4C, 0x4C, 0x16820 },
  { "M20CA020.DAT", 0x44, 0x4C, 0x4C, 0xB3E0 },
  { "M20CA030.DAT", 0x44, 0x4C, 0x4C, 0x124C0 },
  { "M20CA040.DAT", 0x44, 0x4C, 0x4C, 0x3C60 },
  { "M20CA050.DAT", 0x44, 0x4C, 0x4C, 0xA620 },
  { "M20CA060.DAT", 0x44, 0x4C, 0x4C, 0x3D80 },
  { "M20CA070.DAT", 0x44, 0x4C, 0x4C, 0xB800 },
  { "M20CB010.DAT", 0x44, 0x4C, 0x4C, 0x8FC0 },
  { "M20CB020.DAT", 0x44, 0x4C, 0x4C, 0xD040 },
  { "M20CB030.DAT", 0x44, 0x4C, 0x4C, 0x1AA60 },
  { "M20CB040.DAT", 0x44, 0x4C, 0x4C, 0xA600 },
  { "M20CB050.DAT", 0x44, 0x4C, 0x4C, 0x8520 },
  { "M20CB060.DAT", 0x44, 0x4C, 0x4C, 0xCFA0 },
  { "M20CC010.DAT", 0x44, 0x4C, 0x4C, 0xB660 },
  { "M20CC020.DAT", 0x44, 0x4C, 0x4C, 0x9E20 },
  { "M20CC030.DAT", 0x44, 0x4C, 0x4C, 0x4980 },
  { "M20CC040.DAT", 0x44, 0x4C, 0x4C, 0x7680 },
  { "M20CC050.DAT", 0x44, 0x4C, 0x4C, 0xF520 },
  { "M20CC060.DAT", 0x44, 0x4C, 0x4C, 0x16220 },
  { "M20CC070.DAT", 0x44, 0x4C, 0x4C, 0xE0C0 },
  { "M20CC080.DAT", 0x44, 0x4C, 0x4C, 0x10D40 },
  { "M20CC090.DAT", 0x44, 0x4C, 0x4C, 0x16800 },
  { "M20CC100.DAT", 0x44, 0x4C, 0x4C, 0x141C0 },
  { "M20CC110.DAT", 0x44, 0x4C, 0x4C, 0x14100 },
  { "M20CC120.DAT", 0x44, 0x4C, 0x4C, 0x10D00 },
  { "M20CC130.DAT", 0x44, 0x4C, 0x4C, 0x107E0 },
  { "M20CC140.DAT", 0x44, 0x4C, 0x4C, 0x14A60 },
  { "M20CC150.DAT", 0x44, 0x4C, 0x4C, 0xC3A0 },
  { "M20CC160.DAT", 0x44, 0x4C, 0x4C, 0x8180 },
  { "M20CC170.DAT", 0x44, 0x4C, 0x4C, 0x5120 },
  { "M20CD010.DAT", 0x44, 0x4C, 0x4C, 0x16520 },
  { "M20CE010.DAT", 0x44, 0x4C, 0x4C, 0xB400 },
  { "M20CE020.DAT", 0x44, 0x4C, 0x4C, 0x9880 },
  { "M20CE030.DAT", 0x44, 0x4C, 0x4C, 0xEC20 },
  { "M20CE040.DAT", 0x44, 0x4C, 0x4C, 0x18960 },
  { "M20CE050.DAT", 0x44, 0x4C, 0x4C, 0xF320 },
  { "M20CF010.DAT", 0x44, 0x4C, 0x4C, 0xCD80 },
  { "M20CG010.DAT", 0x44, 0x4C, 0x4C, 0xC980 },
  { "M20CG020.DAT", 0x44, 0x4C, 0x4C, 0x16C00 },
  { "M20CG030.DAT", 0x44, 0x4C, 0x4C, 0x99C0 },
  { "M20CG040.DAT", 0x44, 0x4C, 0x4C, 0x9BC0 },
  { "M20CH010.DAT", 0x44, 0x4C, 0x4C, 0x2CC0 },
  { "M20CH020.DAT", 0x44, 0x4C, 0x4C, 0xDD20 },
  { "M20CH030.DAT", 0x44, 0x4C, 0x4C, 0x7A60 },
  { "M20CH040.DAT", 0x44, 0x4C, 0x4C, 0x6100 },
  { "M20CH050.DAT", 0x44, 0x4C, 0x4C, 0x18FC0 },
  { "M20CI010.DAT", 0x44, 0x4C, 0x4C, 0x3F60 },
  { "M20CI020.DAT", 0x44, 0x4C, 0x4C, 0x2FA0 },
  { "M20CJ010.DAT", 0x44, 0x4C, 0x4C, 0x7480 },
  { "M20CJ020.DAT", 0x44, 0x4C, 0x4C, 0x3460 },
  { "M20CJ030.DAT", 0x44, 0x4C, 0x4C, 0x7360 },
  { "M20CK010.DAT", 0x44, 0x4C, 0x4C, 0xAD40 },
  { "M20CK020.DAT", 0x44, 0x4C, 0x4C, 0x6DE0 },
  { "M20CK030.DAT", 0x44, 0x4C, 0x4C, 0x6040 },
  { "M20CK040.DAT", 0x44, 0x4C, 0x4C, 0xA780 },
  { "M20CK050.DAT", 0x44, 0x4C, 0x4C, 0x3A60 },
  { "M20CL010.DAT", 0x44, 0x4C, 0x4C, 0x6580 },
  { "M20CM010.DAT", 0x44, 0x4C, 0x4C, 0x6BA0 },
  { "M20CM020.DAT", 0x44, 0x4C, 0x4C, 0x41C0 },
  { "M20CM030.DAT", 0x44, 0x4C, 0x4C, 0x35A0 },
  { "M20CN010.DAT", 0x44, 0x4C, 0x4C, 0x3CA0 },
  { "M20DA010.DAT", 0x44, 0x4C, 0x4C, 0x5200 },
  { "M20DA020.DAT", 0x44, 0x4C, 0x4C, 0x4F60 },
  { "M20DA030.DAT", 0x44, 0x4C, 0x4C, 0x3820 },
  { "M20DB010.DAT", 0x44, 0x4C, 0x4C, 0xA500 },
  { "M20DB020.DAT", 0x44, 0x4C, 0x4C, 0x3340 },
  { "M20DB030.DAT", 0x44, 0x4C, 0x4C, 0x9BC0 },
  { "M20DB040.DAT", 0x44, 0x4C, 0x4C, 0x2620 },
  { "M20DB050.DAT", 0x44, 0x4C, 0x4C, 0x3320 },
  { "M20DB060.DAT", 0x44, 0x4C, 0x4C, 0x2940 },
  { "M20DB070.DAT", 0x44, 0x4C, 0x4C, 0xA4C0 },
  { "M20DB080.DAT", 0x44, 0x4C, 0x4C, 0x6620 },
  { "M20DB100.DAT", 0x44, 0x4C, 0x4C, 0xA640 },
  { "M20DB110.DAT", 0x44, 0x4C, 0x4C, 0x52C0 },
  { "M20DB120.DAT", 0x44, 0x4C, 0x4C, 0x4200 },
  { "M20DB130.DAT", 0x44, 0x4C, 0x4C, 0x4400 },
  { "M20DB140.DAT", 0x44, 0x4C, 0x4C, 0x3AA0 },
  { "M20DB150.DAT", 0x44, 0x4C, 0x4C, 0x2CC0 },
  { "M20DB160.DAT", 0x44, 0x4C, 0x4C, 0xF360 },
  { "M20DB170.DAT", 0x44, 0x4C, 0x4C, 0x5020 },
  { "M20DB180.DAT", 0x44, 0x4C, 0x4C, 0x1D7E0 },
  { "M20DC010.DAT", 0x44, 0x4C, 0x4C, 0x11220 },
  { "M20DC020.DAT", 0x44, 0x4C, 0x4C, 0xB2C0 },
  { "M20DC030.DAT", 0x44, 0x4C, 0x4C, 0x9C60 },
  { "M20DD010.DAT", 0x44, 0x4C, 0x4C, 0xC660 },
  { "M20DD020.DAT", 0x44, 0x4C, 0x4C, 0x11780 },
  { "M20DD030.DAT", 0x44, 0x4C, 0x4C, 0x9A00 },
  { "M20DD040.DAT", 0x44, 0x4C, 0x4C, 0x10D20 },
  { "M20DD050.DAT", 0x44, 0x4C, 0x4C, 0x1BD00 },
  { "M20DD060.DAT", 0x44, 0x4C, 0x4C, 0xBAE0 },
  { "M20DD070.DAT", 0x44, 0x4C, 0x4C, 0x15740 },
  { "M20DD080.DAT", 0x44, 0x4C, 0x4C, 0xB3A0 },
  { "M20DE010.DAT", 0x44, 0x4C, 0x4C, 0x2A60 },
  { "M20DE020.DAT", 0x44, 0x4C, 0x4C, 0x2980 },
  { "M20DF010.DAT", 0x44, 0x4C, 0x4C, 0x133A0 },
  { "M20FA010.DAT", 0x44, 0x4C, 0x4C, 0x1E00 },
  { "M20FA020.DAT", 0x44, 0x4C, 0x4C, 0x9260 },
  { "M20FA030.DAT", 0x44, 0x4C, 0x4C, 0x7FC0 },
  { "M20FA040.DAT", 0x44, 0x4C, 0x4C, 0x131E0 },
  { "M20FA050.DAT", 0x44, 0x4C, 0x4C, 0xD740 },
  { "M20FA060.DAT", 0x44, 0x4C, 0x4C, 0x12240 },
  { "M20FA070.DAT", 0x44, 0x4C, 0x4C, 0x5720 },
  { "M20FA080.DAT", 0x44, 0x4C, 0x4C, 0x21A0 },
  { "M20FA090.DAT", 0x44, 0x4C, 0x4C, 0x1EC40 },
  { "M20FA100.DAT", 0x44, 0x4C, 0x4C, 0x61C0 },
  { "M20FA110.DAT", 0x44, 0x4C, 0x4C, 0x147A0 },
  { "M20FA120.DAT", 0x44, 0x4C, 0x4C, 0x2A20 },
  { "M20FA130.DAT", 0x44, 0x4C, 0x4C, 0x2D20 },
  { "M20FB010.DAT", 0x44, 0x4C, 0x4C, 0x5880 },
  { "M20FB020.DAT", 0x44, 0x4C, 0x4C, 0x2980 },
  { "M20FD010.DAT", 0x44, 0x4C, 0x4C, 0x2F00 },
  { "M20FF010.DAT", 0x44, 0x4C, 0x4C, 0x6E20 },
  { "M20FF020.DAT", 0x44, 0x4C, 0x4C, 0xE940 },
  { "M20FF030.DAT", 0x44, 0x4C, 0x4C, 0xFEC0 },
  { "M20FG010.DAT", 0x44, 0x4C, 0x4C, 0x47A0 },
  { "M210A010.DAT", 0x34, 0x4C, 0x4C, 0x132E0 },
  { "M211A010.DAT", 0x44, 0x4C, 0x4C, 0x8A60 },
  { "M211A020.DAT", 0x44, 0x4C, 0x4C, 0x2000 },
  { "M211A030.DAT", 0x44, 0x4C, 0x4C, 0x9E40 },
  { "M211A040.DAT", 0x44, 0x4C, 0x4C, 0x135E0 },
  { "M211A050.DAT", 0x44, 0x4C, 0x4C, 0x4140 },
  { "M211A060.DAT", 0x44, 0x4C, 0x4C, 0x13340 },
  { "M211A070.DAT", 0x44, 0x4C, 0x4C, 0xE000 },
  { "M211A080.DAT", 0x44, 0x4C, 0x4C, 0x9080 },
  { "M211A090.DAT", 0x44, 0x4C, 0x4C, 0xC7A0 },
  { "M211B010.DAT", 0x44, 0x4C, 0x4C, 0x3F20 },
  { "M211B020.DAT", 0x44, 0x4C, 0x4C, 0xD520 },
  { "M211C010.DAT", 0x44, 0x4C, 0x4C, 0x2900 },
  { "M211C020.DAT", 0x44, 0x4C, 0x4C, 0x6740 },
  { "M211C030.DAT", 0x44, 0x4C, 0x4C, 0x5480 },
  { "M211D010.DAT", 0x34, 0x4C, 0x4C, 0xD020 },
  { "M211D020.DAT", 0x34, 0x4C, 0x4C, 0x203A0 },
  { "M211D030.DAT", 0x44, 0x4C, 0x4C, 0x47A0 },
  { "M214A010.DAT", 0x44, 0x4C, 0x4C, 0x132E0 },
  { "M300A010.DAT", 0x44, 0x4C, 0x4C, 0xC2A0 },
  { "M300A020.DAT", 0x44, 0x4C, 0x4C, 0xBE00 },
  { "M300A030.DAT", 0x44, 0x4C, 0x4C, 0xE860 },
  { "M300A040.DAT", 0x44, 0x4C, 0x4C, 0xBEC0 },
  { "M300A050.DAT", 0x44, 0x4C, 0x4C, 0xC560 },
  { "M300A060.DAT", 0x44, 0x4C, 0x4C, 0xC840 },
  { "M300A070.DAT", 0x44, 0x4C, 0x4C, 0x1ACE0 },
  { "M300A080.DAT", 0x44, 0x4C, 0x4C, 0xE3C0 },
  { "M300A090.DAT", 0x44, 0x4C, 0x4C, 0xC520 },
  { "M300A100.DAT", 0x44, 0x4C, 0x4C, 0xBF40 },
  { "M300B010.DAT", 0x44, 0x4C, 0x4C, 0x21660 },
  { "M300C010.DAT", 0x44, 0x4C, 0x4C, 0x6FC0 },
  { "M300C020.DAT", 0x44, 0x4C, 0x4C, 0xECE0 },
  { "M300C030.DAT", 0x44, 0x4C, 0x4C, 0xC240 },
  { "M300C040.DAT", 0x44, 0x4C, 0x4C, 0x20120 },
  { "M300C050.DAT", 0x44, 0x4C, 0x4C, 0x6660 },
  { "M300C060.DAT", 0x44, 0x4C, 0x4C, 0xBD20 },
  { "M300C070.DAT", 0x44, 0x4C, 0x4C, 0x6860 },
  { "M300C080.DAT", 0x44, 0x4C, 0x4C, 0xFD40 },
  { "M300C090.DAT", 0x44, 0x4C, 0x4C, 0x4B20 },
  { "M300C100.DAT", 0x44, 0x4C, 0x4C, 0x199A0 },
  { "M300D010.DAT", 0x44, 0x4C, 0x4C, 0x8020 },
  { "M300D020.DAT", 0x44, 0x4C, 0x4C, 0xF600 },
  { "M300D030.DAT", 0x44, 0x4C, 0x4C, 0xEA00 },
  { "M300D040.DAT", 0x44, 0x4C, 0x4C, 0xAE60 },
  { "M300D050.DAT", 0x44, 0x4C, 0x4C, 0xA100 },
  { "M300D060.DAT", 0x44, 0x4C, 0x4C, 0x15D60 },
  { "M300D070.DAT", 0x44, 0x4C, 0x4C, 0x8BA0 },
  { "M300D080.DAT", 0x44, 0x4C, 0x4C, 0x7640 },
  { "M300D090.DAT", 0x44, 0x4C, 0x4C, 0x1F220 },
  { "M300D100.DAT", 0x44, 0x4C, 0x4C, 0x9860 },
  { "M300D110.DAT", 0x44, 0x4C, 0x4C, 0x1B940 },
  { "M300E010.DAT", 0x44, 0x4C, 0x4C, 0xB9E0 },
  { "M300E020.DAT", 0x44, 0x4C, 0x4C, 0xDEE0 },
  { "M300E030.DAT", 0x44, 0x4C, 0x4C, 0x2CC0 },
  { "M302_010.DAT", 0x44, 0x4C, 0x4C, 0x95C0 },
  { "M302_020.DAT", 0x44, 0x4C, 0x4C, 0xA780 },
  { "M302_030.DAT", 0x44, 0x4C, 0x4C, 0xC4A0 },
  { "M302_040.DAT", 0x44, 0x4C, 0x4C, 0x13480 },
  { "M302_050.DAT", 0x44, 0x4C, 0x4C, 0x18900 },
  { "M302_060.DAT", 0x44, 0x4C, 0x4C, 0x10540 },
  { "M302_070.DAT", 0x44, 0x4C, 0x4C, 0xFCE0 },
  { "M302_080.DAT", 0x44, 0x4C, 0x4C, 0x1680 },
  { "M302_090.DAT", 0x44, 0x4C, 0x4C, 0xB920 },
  { "M302_100.DAT", 0x44, 0x4C, 0x4C, 0x4220 },
  { "M302_110.DAT", 0x44, 0x4C, 0x4C, 0xE200 },
  { "M304A010.DAT", 0x34, 0x4C, 0x4C, 0x37440 },
  { "M304A020.DAT", 0x34, 0x4C, 0x4C, 0x3A6A0 },
  { "M307_010.DAT", 0x44, 0x4C, 0x4C, 0x3320 },
  { "M307_020.DAT", 0x44, 0x4C, 0x4C, 0x2940 },
  { "M307_030.DAT", 0x44, 0x4C, 0x4C, 0x86A0 },
  { "M307_040.DAT", 0x44, 0x4C, 0x4C, 0xA0E0 },
  { "M307_050.DAT", 0x44, 0x4C, 0x4C, 0x110E0 },
  { "M307_060.DAT", 0x44, 0x4C, 0x4C, 0xEFA0 },
  { "M307_070.DAT", 0x44, 0x4C, 0x4C, 0x41C0 },
  { "M30DA020.DAT", 0x44, 0x4C, 0x4C, 0x22A0 },
  { "M30DA040.DAT", 0x44, 0x4C, 0x4C, 0x1BE0 },
  { "M30DA050.DAT", 0x44, 0x4C, 0x4C, 0x10B80 },
  { "M30DA060.DAT", 0x44, 0x4C, 0x4C, 0x2620 },
  { "M30DA070.DAT", 0x44, 0x4C, 0x4C, 0x4020 },
  { "M30DA080.DAT", 0x44, 0x4C, 0x4C, 0x9B00 },
  { "M30DB010.DAT", 0x44, 0x4C, 0x4C, 0x5460 },
  { "M30DB020.DAT", 0x44, 0x4C, 0x4C, 0x8880 },
  { "M30DB030.DAT", 0x44, 0x4C, 0x4C, 0x5300 },
  { "M30DB040.DAT", 0x44, 0x4C, 0x4C, 0x12C80 },
  { "M30DC010.DAT", 0x44, 0x4C, 0x4C, 0x7820 },
  { "M30E_010.DAT", 0x44, 0x4C, 0x4C, 0x16980 },
  { "M30F_010.DAT", 0x44, 0x4C, 0x4C, 0xB380 },
  { "M313A010.DAT", 0x44, 0x4C, 0x4C, 0x3D00 },
  { "M408_010.DAT", 0x44, 0x4C, 0x4C, 0x3480 },
  { "M408_020.DAT", 0x44, 0x4C, 0x4C, 0x41C0 },
  { "M408_030.DAT", 0x44, 0x4C, 0x4C, 0x9C60 },
  { "M408_040.DAT", 0x44, 0x4C, 0x4C, 0x5E60 },
  { "M408_050.DAT", 0x44, 0x4C, 0x4C, 0x4D60 },
  { "M408_060.DAT", 0x44, 0x4C, 0x4C, 0x125E0 },
  { "M408_070.DAT", 0x44, 0x4C, 0x4C, 0x2E20 },
  { "M40B_010.DAT", 0x44, 0x4C, 0x4C, 0x14680 },
  { "M40B_020.DAT", 0x44, 0x4C, 0x4C, 0x8AE0 },
  { "M40B_030.DAT", 0x44, 0x4C, 0x4C, 0x1AD40 },
  { "M40B_040.DAT", 0x44, 0x4C, 0x4C, 0x6400 },
  { "M40B_050.DAT", 0x44, 0x4C, 0x4C, 0x1ACC0 },
  { "M40B_060.DAT", 0x44, 0x4C, 0x4C, 0x152C0 },
  { "M40B_070.DAT", 0x44, 0x4C, 0x4C, 0x6760 },
  { "M40B_080.DAT", 0x44, 0x4C, 0x4C, 0x6360 },
  { "M412_010.DAT", 0x44, 0x4C, 0x4C, 0xD7A0 },
  { "M412_020.DAT", 0x44, 0x4C, 0x4C, 0x17F60 },
  { "M412_030.DAT", 0x44, 0x4C, 0x4C, 0xB3C0 },
  { "M412_040.DAT", 0x44, 0x4C, 0x4C, 0x9480 },
  { "M412_050.DAT", 0x44, 0x4C, 0x4C, 0x8220 },
  { "M412_060.DAT", 0x44, 0x4C, 0x4C, 0x19B20 },
  { "M412_070.DAT", 0x44, 0x4C, 0x4C, 0x18840 },
  { "M412_080.DAT", 0x44, 0x4C, 0x4C, 0x257A0 },
  { "M412_090.DAT", 0x44, 0x4C, 0x4C, 0xF9A0 },
  { "M412_100.DAT", 0x44, 0x4C, 0x4C, 0x1B20 },
  { "M412_110.DAT", 0x44, 0x4C, 0x4C, 0x2F20 },
  { "M412_120.DAT", 0x44, 0x4C, 0x4C, 0x5500 },
  { "M414A010.DAT", 0x44, 0x4C, 0x4C, 0x221C0 },
  { "M500A010.DAT", 0x44, 0x4C, 0x4C, 0x3700 },
  { "M500A020.DAT", 0x44, 0x4C, 0x4C, 0xA380 },
  { "M500_010.DAT", 0x44, 0x4C, 0x4C, 0x11520 },
  { "M501_010.DAT", 0x44, 0x4C, 0x4C, 0x3A60 },
  { "M501_020.DAT", 0x44, 0x4C, 0x4C, 0x9DA0 },
  { "M501_030.DAT", 0x44, 0x4C, 0x4C, 0x12BA0 },
  { "M501_040.DAT", 0x44, 0x4C, 0x4C, 0xCFE0 },
  { "M501_050.DAT", 0x44, 0x4C, 0x4C, 0x48E0 },
  { "M501_060.DAT", 0x44, 0x4C, 0x4C, 0xBCA0 },
  { "M501_070.DAT", 0x44, 0x4C, 0x4C, 0xAF80 },
  { "M501_080.DAT", 0x44, 0x4C, 0x4C, 0xB240 },
  { "M504_010.DAT", 0x44, 0x4C, 0x4C, 0xDF40 },
  { "M504_020.DAT", 0x44, 0x4C, 0x4C, 0xCD60 },
  { "M504_030.DAT", 0x44, 0x4C, 0x4C, 0x7CA0 },
  { "M504_040.DAT", 0x44, 0x4C, 0x4C, 0x13DA0 },
  { "M504_050.DAT", 0x44, 0x4C, 0x4C, 0xB880 },
  { "M504_060.DAT", 0x44, 0x4C, 0x4C, 0xEDA0 },
  { "M504_070.DAT", 0x44, 0x4C, 0x4C, 0xCD20 },
  { "M504_080.DAT", 0x44, 0x4C, 0x4C, 0x10860 },
  { "M508A010.DAT", 0x44, 0x4C, 0x4C, 0x98E0 },
  { "M508A020.DAT", 0x44, 0x4C, 0x4C, 0x5B40 },
  { "M508_010.DAT", 0x44, 0x4C, 0x4C, 0x10560 },
  { "M508_020.DAT", 0x44, 0x4C, 0x4C, 0x105E0 },
  { "M508_030.DAT", 0x44, 0x4C, 0x4C, 0x207E0 },
  { "M508_040.DAT", 0x44, 0x4C, 0x4C, 0xDB60 },
  { "M508_050.DAT", 0x44, 0x4C, 0x4C, 0x10A80 },
  { "M508_060.DAT", 0x44, 0x4C, 0x4C, 0x19B80 },
  { "M508_070.DAT", 0x44, 0x4C, 0x4C, 0x1A180 },
  { "M509A010.DAT", 0x34, 0x4C, 0x4C, 0x5D00 },
  { "M509A020.DAT", 0x34, 0x4C, 0x4C, 0xA7E0 },
  { "M509_010.DAT", 0x44, 0x4C, 0x4C, 0x20D60 },
  { "M50AA010.DAT", 0x44, 0x4C, 0x4C, 0x9060 },
  { "M50AA020.DAT", 0x44, 0x4C, 0x4C, 0xE780 },
  { "M50AB010.DAT", 0x44, 0x4C, 0x4C, 0x4540 },
  { "M50AB020.DAT", 0x44, 0x4C, 0x4C, 0xFFC0 },
  { "M50AB030.DAT", 0x44, 0x4C, 0x4C, 0x36A0 },
  { "M50AB040.DAT", 0x44, 0x4C, 0x4C, 0x1A3C0 },
  { "M50AB050.DAT", 0x44, 0x4C, 0x4C, 0x4040 },
  { "M50AB060.DAT", 0x44, 0x4C, 0x4C, 0x15E00 },
  { "M50AB070.DAT", 0x44, 0x4C, 0x4C, 0x19A60 },
  { "M50AD010.DAT", 0x44, 0x4C, 0x4C, 0x7140 },
  { "M50AD020.DAT", 0x44, 0x4C, 0x4C, 0xB8C0 },
  { "M50AF010.DAT", 0x44, 0x4C, 0x4C, 0x247E0 },
  { "M50AF020.DAT", 0x44, 0x4C, 0x4C, 0x23E60 },
  { "M50AF030.DAT", 0x44, 0x4C, 0x4C, 0x9520 },
  { "M50AF040.DAT", 0x44, 0x4C, 0x4C, 0x44A0 },
  { "M50AG010.DAT", 0x44, 0x4C, 0x4C, 0x4840 },
  { "M50AG020.DAT", 0x44, 0x4C, 0x4C, 0x6160 },
  { "M50AH010.DAT", 0x44, 0x4C, 0x4C, 0x5E20 },
  { "M50AK010.DAT", 0x44, 0x4C, 0x4C, 0x59E0 },
  { "M50AK020.DAT", 0x44, 0x4C, 0x4C, 0xAA20 },
  { "M50AL010.DAT", 0x44, 0x4C, 0x4C, 0x4ACE0 },
  { "M50AM010.DAT", 0x44, 0x4C, 0x4C, 0xCDC0 },
  { "M50AM020.DAT", 0x44, 0x4C, 0x4C, 0x4080 },
  { "M50AM030.DAT", 0x44, 0x4C, 0x4C, 0xD380 },
  { "M50AN010.DAT", 0x44, 0x4C, 0x4C, 0xDB20 },
  { "M50AN020.DAT", 0x44, 0x4C, 0x4C, 0xFBC0 },
  { "M50AN030.DAT", 0x44, 0x4C, 0x4C, 0x20340 },
  { "M50AN040.DAT", 0x44, 0x4C, 0x4C, 0xA840 },
  { "M50AN050.DAT", 0x44, 0x4C, 0x4C, 0x10A40 },
  { "M50AN060.DAT", 0x44, 0x4C, 0x4C, 0x1CC60 },
  { "M50AN070.DAT", 0x44, 0x4C, 0x4C, 0x178C0 },
  { "M50AO010.DAT", 0x44, 0x4C, 0x4C, 0x11300 },
  { "M50AO020.DAT", 0x44, 0x4C, 0x4C, 0x11E20 },
  { "M50AO030.DAT", 0x44, 0x4C, 0x4C, 0xAD60 },
  { "M50AP010.DAT", 0x44, 0x4C, 0x4C, 0x5BE0 },
  { "M50AP030.DAT", 0x44, 0x4C, 0x4C, 0x15500 },
  { "M50AP040.DAT", 0x44, 0x4C, 0x4C, 0x13C60 },
  { "M50AP050.DAT", 0x44, 0x4C, 0x4C, 0xC680 },
  { "M50AP070.DAT", 0x44, 0x4C, 0x4C, 0xDB20 },
  { "M50AQ010.DAT", 0x44, 0x4C, 0x4C, 0x2980 },
  { "M50DA010.DAT", 0x44, 0x4C, 0x4C, 0x14D60 },
  { "M50DA020.DAT", 0x44, 0x4C, 0x4C, 0x7740 },
  { "M50DA030.DAT", 0x44, 0x4C, 0x4C, 0x168A0 },
  { "M50DA040.DAT", 0x44, 0x4C, 0x4C, 0x7540 },
  { "M50DA050.DAT", 0x44, 0x4C, 0x4C, 0x157E0 },
  { "M50DA090.DAT", 0x44, 0x4C, 0x4C, 0x9DA0 },
  { "M50DC010.DAT", 0x44, 0x4C, 0x4C, 0x1B100 },
  { "M50DD010.DAT", 0x44, 0x4C, 0x4C, 0x27E0 },
  { "M50DD030.DAT", 0x44, 0x4C, 0x4C, 0xD180 },
  { "M50EA010.DAT", 0x44, 0x4C, 0x4C, 0xB9E0 },
  { "M50EA020.DAT", 0x44, 0x4C, 0x4C, 0x3E20 },
  { "M50EB010.DAT", 0x44, 0x4C, 0x4C, 0x52C0 },
  { "M50EB020.DAT", 0x44, 0x4C, 0x4C, 0x9540 },
  { "M50EB030.DAT", 0x44, 0x4C, 0x4C, 0xD7A0 },
  { "M50EB040.DAT", 0x44, 0x4C, 0x4C, 0xE620 },
  { "M50EB050.DAT", 0x44, 0x4C, 0x4C, 0xCF80 },
  { "M50EB060.DAT", 0x44, 0x4C, 0x4C, 0x22A0 },
  { "M50EB070.DAT", 0x44, 0x4C, 0x4C, 0x6020 },
  { "M600A010.DAT", 0x44, 0x4C, 0x4C, 0x24200 },
  { "M70CA010.DAT", 0x44, 0x4C, 0x4C, 0x77640 },
  { "S000A010.DAT", 0xA4, 0x50, 0x94, 0x44040 },
  { "S000A020.DAT", 0xA4, 0x50, 0x94, 0x4F5C0 },
  { "S000A040.DAT", 0xA4, 0x50, 0x94, 0x302C0 },
  { "S000A050.DAT", 0x44, 0x4C, 0x4C, 0x157A0 },
  { "S000A060.DAT", 0xA4, 0x50, 0x94, 0x1D240 },
  { "S000A070.DAT", 0x84, 0x50, 0x94, 0x24D60 },
  { "S000A080.DAT", 0x44, 0x4C, 0x4C, 0xB680 },
  { "S000A100.DAT", 0xA4, 0x50, 0x94, 0x50F80 },
  { "S000A110.DAT", 0xA4, 0x50, 0x94, 0x5D880 },
  { "S000A120.DAT", 0xA4, 0x50, 0x94, 0x66080 },
  { "S000A130.DAT", 0xA4, 0x50, 0x94, 0x334C0 },
  { "S000A140.DAT", 0xA4, 0x50, 0x94, 0x35D80 },
  { "S000A150.DAT", 0xA4, 0x50, 0x94, 0x11000 },
  { "S000A160.DAT", 0xA4, 0x50, 0x94, 0x6BB40 },
  { "S000A170.DAT", 0xA4, 0x50, 0x94, 0x287C0 },
  { "S000A180.DAT", 0xA4, 0x50, 0x94, 0x24D60 },
  { "S000S180.DAT", 0xA4, 0x50, 0x94, 0x2E980 },
  { "S001A010.DAT", 0xB4, 0x50, 0x94, 0x1EABC0 },
  { "S001A020.DAT", 0xB4, 0x50, 0x94, 0x24E560 },
  { "S001A030.DAT", 0xB4, 0x50, 0x94, 0x431CA0 },
  { "S001A040.DAT", 0x44, 0x4C, 0x4C, 0x77640 },
  { "S001A050.DAT", 0x44, 0x4C, 0x4C, 0x24200 },
  { "S001A060.DAT", 0xB4, 0x50, 0x94, 0x1F920 },
  { "S001A070.DAT", 0x34, 0x4C, 0x4C, 0xF220 },
  { "S001A080.DAT", 0x34, 0x4C, 0x4C, 0xE5C0 },
  { "S001A090.DAT", 0xB4, 0x50, 0x94, 0x32580 },
  { "S001A100.DAT", 0xB4, 0x50, 0x94, 0x302C0 },
  { "S001A110.DAT", 0xB4, 0x50, 0x94, 0x11000 },
  { "S001A120.DAT", 0x44, 0x4C, 0x4C, 0x10A80 },
  { "S001A130.DAT", 0xB4, 0x50, 0x94, 0x3A4C0 },
  { "", 0x0, 0x0, 0x0, 0x0 },
};
