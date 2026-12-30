#include "heap.h"
#include "snd_work.h"
#include "msl_func.h"
#include "musyx_func.h"
#include "os_func.h"
#include "snd_emu.h"
#include "system.h"
#include "debug_print.h"
#include "sub_bgm.h"
#include "misc_bgm.h"
#include "snd_sub.h"
#include "movie_sub_HVQM.h"
#include "sys_flg.h"

/* Sound player on MusyX: voices, reverb and BGM control. */

/* Per-sound-ID settings, 20 bytes each. */
short Snd_tbl[75][10] = {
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

static char Rcsid[] = "$Id: snd_emu.c,v 1.2 2002/10/31 06:42:15 kawachi Exp $";

extern long __float_nan[];
extern long __float_huge[];
SSW ssw;
uchar Ai_buf[2][0x3C0];
long Ai_buf_no;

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

long PSE_SeqChannelSetVolume(long ch, long vol);

void SpuInit(void) {
  SND_HOOKS hooks = { Snd_malloc, Snd_free };
  long i;

  if (ssw.Init == 0) {
    "-- SpuInit - start %d --\n";
    memset(&ssw, 0, 0x2298);
    ssw.bgm[0].Id = ssw.bgm[1].Id = ssw.bgm[2].Id = ssw.sub[0].Id = ssw.sub[1].Id = ssw.sub[2].Id = ssw.sub[3].Id = -1;
    ssw.Master_vol = 131;
    ssw.Bgm_vol = 127;
    ssw.Se_vol = 100;
    Hvqm_volume = 1000;
    for (i = 0; i < 24; i++) {
      ssw.voice[i].Id = -1;
    }
    "    GC Library init\n";
    ARInit(NULL, 0);
    ARQInit();
    AIInit(NULL);
    AIInitDMA(Ai_buf[Ai_buf_no], 0x3C0);
    AISetDSPSampleRate(0);
    AIStartDMA();
    "    MusyX Init\n";
    sndSetHooks(&hooks);
    sndInit(48, 0, 48, 1, 0, 0x1000000);
    sndVolume(127, 0, 255);
    sndMasterVolume(127, 0, 0, 0);
    "    all heap allocate\n";
    for (i = 0; i < 13; i++) {
      ssw.musyx[i].pool = Sys_heap_alloc(&Sys_heap, 0x10000);
      (ssw.musyx[i].pool != 0) ? (void)0 : __assert("snd_emu.c", 128, "ssw.musyx[i].pool!=NULL");
      memset(ssw.musyx[i].pool, 0, 0x10000);
    }
    for (i = 0; i < 2; i++) {
      ssw.st[i].pBuf0 = Sys_heap_alloc(&Sys_heap, 0x57800);
      ssw.st[i].pBuf1 = Sys_heap_alloc(&Sys_heap, 0x57800);
      ssw.st[i].pBuf2 = Sys_heap_alloc(&Sys_heap, 0x57800);
    }
    for (i = 0; i < 48; i++) {
      ssw.Se_id[i] = -1;
    }
    ssw.Se_id_no = 0;
    sndSetSampleDataUploadCallback(Snd_upload_cb, 0xA000);
    ssw.Init = 1;
    "-- SpuInit -  end  --\n";
  }
}

void SpuSetCommonAttr(void *pAttr) {
}

void SpuSetTransferMode(long mode) {
}

long SpuSetReverbModeParam(SpuReverbAttr *attr) {
  if (attr->mask == 1) {
    ssw.Rev_mode = attr->mode;
  }
  return 0;
}

long SpuSetReverb(long on_off) {
  ssw.Rev_on = on_off;
  return 0;
}

long SpuReserveReverbWorkArea(long a) {
  if (a == 1) {
    return a;
  }
  return 0;
}

long SpuClearReverbWorkArea(long Mode) {
  return 0;
}

long SpuSetReverbDepth(SpuReverbAttr *attr) {
  ssw.Rev_depth_l = attr->depth.left >> 8;
  ssw.Rev_depth_r = attr->depth.right >> 8;
  DPRINTF("reverb depth : %d %d\n", ssw.Rev_depth_l, ssw.Rev_depth_r);
  return 0;
}

void SpuSetVoiceVolume(long voice, short l, short r) {
  ssw.voice[voice].Vol_l = l;
  ssw.voice[voice].Vol_r = r;
  DPRINTF("SpuSetVoiceVolume : %d %d\n", l, r);
}

/* Fills status[min..max] with 1 for each voice that is playing. */
long SpuGetKeyStatusRange(long min, long max, char *status) {
  long i;

  status += min;
  for (i = min; i <= max; i++) {
    if (i == 7 && ssw.voice[i].Prog == 0xfe) {
      if (sndFXCheck(ssw.voice[i].Id) != -1) {
        DPRINTF("now playing...???\n");
      }
      sndFXKeyOff(ssw.voice[i].Id);
      ssw.voice[i].Id = -1;
      ssw.voice[i].Prog = 0;
    }
    if (sndFXCheck(ssw.voice[i].Id) == -1) {
      if (status == 0) {
        DPRINTF("null!!!! %d\n", i);
      }
      *status = 0;
    } else {
      if (status == 0) {
        DPRINTF("NULL!!!! %d\n", i);
      }
      *status = 1;
    }
    status++;
  }
  return 0;
}

/* Starts (on) or stops the voices in voice_bit. */
void SpuSetKey(long on, ulong voice_bit) {
  long i;
  long vol;
  long j;

  if (on == 0) {
    for (i = 0; i < 24; i++) {
      if (((voice_bit >> i) & 1) == 1) {
        if (ssw.voice[i].Prog == 0xd0) {
          DPRINTF("type 2 id 0 se!!![key off]\n");
          return;
        }
        if (sndFXCheck(ssw.voice[i].Id) != -1) {
          DPRINTF("key off now playing...\n");
          if (i != 7) {
            return;
          }
          sndFXCtrl(ssw.voice[i].Id, 7, 0);
          sndFXKeyOff(ssw.voice[i].Id);
          ssw.voice[i].Id = -1;
          return;
        }
        ssw.voice[i].Id = -1;
      }
    }
    return;
  }
  for (i = 0; i < 24; i++) {
    if (((voice_bit >> i) & 1) == 1) {
      if (ssw.voice[i].Prog == 0xffff) {
        DPRINTF("table no 7!!!!!\n");
        DPRINTF("unknow code!!!!!!!! flag : %x id : %x ct : %d\n", on, voice_bit, i);
        return;
      }
      if (ssw.voice[i].Prog == 0xd0) {
        DPRINTF("type 2 id 0 se!!! se fade-out start!\n");
        ssw.Fade_out = 1;
        ssw.Fade_cnt = 16;
        ssw.Fade_vol = 127;
        for (j = 0; j < 24; j++) {
          ssw.voice[i].Stat = 0;
          if (sndFXCheck(ssw.voice[i].Id) != -1) {
            ssw.voice[i].Stat = 1;
          }
        }
        break;
      }
      if (G.Stage_no == 4 && G.Room_no == 10 && G.Cut_no == 19) {
        DPRINTF("heli abo-n\n");
        return;
      }
      if (G.Stage_no == 1 && G.Room_no == 0x15 && ssw.voice[i].Prog == 0xdc) {
        DPRINTF("heli abo-n\n");
        ssw.voice[i].Pan = 90;
      }
      vol = (ssw.voice[i].Vol_l + ssw.voice[i].Vol_r) / 2;
      vol = sqrt(vol);
      if (vol > 127) {
        vol = 127;
      }
      if (ssw.voice[i].Vol) {
        vol = vol * ssw.voice[i].Vol / 127;
      }
      vol = vol * ssw.Master_vol / 127;
      if (vol > 127) {
        vol = 127;
      }
      if (i == 7 && sndFXCheck(ssw.voice[i].Id) != -1) {
        DPRINTF("table 7! key on now playing... %d %d %d %d\n", i, ssw.voice[i].Prog, ssw.voice[i].Vol_l,
         sndFXCheck(ssw.voice[i].Id));
        break;
      }
      ssw.voice[i].Id = sndFXStartEx(ssw.voice[i].Prog, vol, ssw.voice[i].Pan, 0);
      if (ssw.voice[i].Id == -1) {
        DPRINTF("sndFXStart failed!\n");
      }
      sndFXCtrl(ssw.voice[i].Id, 0x5b, ssw.Rev_depth_r - ssw.Rev_depth_l + 0x40);
      if (ssw.Se_fade == 0 || i == 7) {
        DPRINTF("asign : %d %d %d\n", G.System_flg & SYS_PL_DEAD, ssw.voice[i].Prog, i);
        ssw.Se_id[ssw.Se_id_no] = ssw.voice[i].Id;
        ssw.Se_id_no++;
        if (ssw.Se_id_no >= 48) {
          ssw.Se_id_no = 0;
        }
      }
      DPRINTF("[%d]snd id : %d voice id : %d vol : %d %d/%d Pan : %d\n", i, ssw.voice[i].Prog, ssw.voice[i].Id,
       vol, ssw.voice[i].Vol_l, ssw.voice[i].Vol_r, ssw.voice[i].Pan);
    }
  }
  if (ssw.Fade_out) {
    ssw.Fade_vol = ssw.Fade_vol * 80 / 100;
    vol = ssw.Fade_vol;
    for (i = 0; i < 24; i++) {
      if (ssw.voice[i].Id != 0 && ssw.voice[i].Stat != 0 && sndFXCheck(ssw.voice[i].Id) != -1) {
        DPRINTF("set volume[%d]req:%d %d %d %d %d:%d %d\n", i, ssw.voice[i].Prog, ssw.voice[i].Id, ssw.voice[i].Vol,
         ssw.voice[i].Vol_l, ssw.voice[i].Vol_r, ssw.Fade_vol, vol);
        sndFXCtrl(ssw.voice[i].Id, 7, vol);
      }
    }
    ssw.Fade_cnt--;
    if (ssw.Fade_cnt == 0) {
      ssw.Fade_out = 0;
      DPRINTF("fade out end.all stop\n");
      for (i = 0; i < 24; i++) {
        if (ssw.voice[i].Id != 0 && ssw.voice[i].Stat != 0 && sndFXCheck(ssw.voice[i].Id) != -1) {
          sndFXCtrl(ssw.voice[i].Id, 7, 0);
          sndFXKeyOff(ssw.voice[i].Id);
          DPRINTF("stop %d\n", i);
        }
        ssw.voice[i].Stat = 0;
      }
    }
  }
}

long SpuSetReverbVoice(long On, ulong Voice) {
  return 0;
}

/* Sets volume, pan and pitch of the voices in attr->voice. */
void SpuSetVoiceAttr(SpuVoiceAttr *attr) {
  long i;
  long r;
  long l;

  "***************** WARNING!WARNING! *** pitch change ***********\n";
  for (i = 0; i < 24; i++) {
    if (((attr->voice >> i) & 1) == 1) {
      r = sqrt(attr->volume.right);
      l = sqrt(attr->volume.left);
      ssw.voice[i].Pan = r * 100 / (l + r) * 127 / 100;
      ssw.voice[i].Vol_r = attr->volume.right;
      ssw.voice[i].Vol_l = attr->volume.left;
      ssw.voice[i].Pitch = attr->pitch;
    }
  }
}

void SpuSetVoicePitch(long voice, ushort pitch) {
}

long SpuSetTransferStartAddr(uchar *addr) {
  return 0;
}

long SpuWrite(void *pAddr, ulong Size) {
  return 0;
}

long SpuIsTransferCompleted(long Flag) {
  return 1;
}

/* Starts a BGM: type 0 is the main BGM, 1 and 2 the two sub BGMs. */
long SndPlayBGM(long type, long no) {
  long vol;
  long pan;
  long n;
  long ofs0;
  long ofs1;
  ushort id;
  ulong *p;

  switch (type) {
  case 0:
    n = no;
    DPRINTF("MAIN BGM PLAY\n");
    id = ssw.bgm[n].Data_id;
    if (ssw.bgm[n].Flag == 1) {
      vol = 0;
      ssw.bgm[n].Flag = 0;
      if (Snd.Snd_seq_data[0].file_id == 0x2c && n == 1) {
        DPRINTF("alart bgm!!! abo-n\n");
        ssw.bgm[n].Flag = 1;
      }
      DPRINTF("zero start bgm\n");
    } else {
      vol = ssw.bgm[n].Vol * ssw.bgm[n].Base_vol / 127;
    }
    DPRINTF("first vol : %d volume : %d base : %d\n", vol, ssw.bgm[n].Vol, ssw.bgm[n].Base_vol);
    vol = vol * Snd.Bgm_vol / 127;
    vol = vol * ssw.Bgm_vol / 127;
    pan = ssw.bgm[n].Pan;
    p = &ssw.bgm[n].Id;
    DPRINTF("data id : %d\n", id);
    DPRINTF("play vol : %d\n", vol);
    DPRINTF("pan : %d\n", pan);
    ssw.Bgm_no[0] = n;
    if (*p == -1) {
      DPRINTF("bgm play!\n");
      *p = sndFXStartEx(id, 0xff, 0xff, 0);
      if (*p == -1) {
        DPRINTF("play failed.\n");
        return 0;
      }
    }
    DPRINTF("change volume and pan\n");
    if (sndFXCtrl(*p, 7, vol) == 0) {
      DPRINTF("sndFXVolume failed.\n");
    }
    if (sndFXCtrl(*p, 10, pan) == 0) {
      DPRINTF("sndFXPanning failed.\n");
    }
    DPRINTF("voice id : %d\n", *p);
    if (vol == 0) {
      Misc_BgmGetVol(type, no, 0);
    } else {
      Misc_BgmGetVol(type, no, ssw.bgm[n].Vol);
    }
    break;
  case 1:
    n = no;
    if (get_sbb_no(n)) {
      return 1;
    }
    play_sbb(n);
    ssw.Bgm_no[1] = n;
    get_sbb_vol(n, &vol, &ofs0);
    DPRINTF("SUB BGM 0 PLAY - offset %d\n", ofs0);
    DPRINTF("no sub 0 bgm.\n", no);
    Misc_BgmGetVol(type, no, ofs0);
    break;
  case 2:
    for (n = 0; n < 4; n++) {
      if (get_sbb_no(n) == 1) {
        ssw.Bgm_no[3] = n;
        break;
      }
    }
    play_sbb(n + no);
    ssw.Bgm_no[2] = n;
    get_sbb_vol(n, &vol, &ofs1);
    DPRINTF("SUB BGM 1 PLAY - offset %d\n", ofs1);
    DPRINTF("sub 1 top : %d\n", n);
    Misc_BgmGetVol(type, no, ofs1);
    break;
  }
  return 1;
}

long SndPauseBGM(long type) {
  long i;

  DPRINTF("--- SndPauseBGM - %d ---\n", type);
  switch (type) {
  case 0:
    DPRINTF("main type\n");
    for (i = 0; i < 3; i++) {
      sndFXCtrl(ssw.bgm[i].Id, 7, 0);
      sndFXKeyOff(ssw.bgm[i].Id);
      ssw.bgm[i].Id = -1;
      PSE_SeqChannelSetVolume(i + 1, -2);
    }
    break;
  case 1:
    DPRINTF("sub 0 type\n");
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 0) {
        DPRINTF("stop : %d\n", i);
        stop_sbb(i);
      }
    }
    break;
  case 2:
    DPRINTF("sub 1 type\n");
    for (i = 0; i < 4; i++) {
      if (get_sbb_no(i) == 1) {
        stop_sbb(i);
      }
    }
    break;
  }
  return 1;
}

/* Runs the BGM fade-outs and the SE fade-out. */
long SndFadeMove(long mode, long Unused) {
  long i;
  long vol;

  switch (mode) {
  case 0:
    for (i = 0; i < 3; i++) {
      switch (ssw.bgm[i].State) {
      case 0:
        break;
      case 1:
        if (ssw.bgm[i].Vol == 0) {
          ssw.bgm[i].State = 0;
        }
        ssw.bgm[i].Fade_step = ssw.bgm[i].Vol * 500 / 90;
        ssw.bgm[i].Fade_vol = ssw.bgm[i].Vol * 500;
        ssw.bgm[i].Timer = 90;
        ssw.bgm[i].State++;
        break;
      case 2:
        ssw.bgm[i].Timer--;
        ssw.bgm[i].Fade_vol -= ssw.bgm[i].Fade_step;
        vol = ssw.bgm[i].Fade_vol / 500;
        vol = vol * vol;
        PSE_SeqChannelSetVolume(i + 1, vol);
        if (ssw.bgm[i].Timer == 0) {
          ssw.bgm[i].State++;
        }
        break;
      case 3:
        vol = 0;
        PSE_SeqChannelSetVolume(i + 1, vol);
        ssw.bgm[i].State = 0;
        break;
      }
    }
    break;
  case 1:
  case 2:
    break;
  }
  if (ssw.Se_fade == 1) {
    ssw.Se_fade_vol -= 2;
    if (ssw.Se_fade_vol == 0) {
      ssw.Se_fade = 0;
    }
    ssw.Se_fade_vol;
    for (i = 0; i < 48; i++) {
      if (sndFXCheck(ssw.Se_id[i]) != -1) {
        ssw.Se_id[i], ssw.Se_fade_vol;
        sndFXCtrl(ssw.Se_id[i], 7, ssw.Se_fade_vol);
        if (ssw.Se_fade_vol == 0) {
          sndFXKeyOff(ssw.Se_id[i]);
        }
      }
    }
  }
  return 1;
}

/* Unused: only its strings are left. */
void SndSeFadeOut(long time) {
  long i;

  ssw.Se_fade = 1;
  ssw.Se_fade_vol = time;
  DPRINTF("se volume : %d\n", ssw.Se_fade_vol);
  for (i = 0; i < 48; i++) {
    DPRINTF("fade out %d %d\n", i, ssw.Se_id[i]);
  }
}

long Murphy_bgm_fade(void) {
  if (Snd.Snd_seq_data[1].file_id == 3 && check_sbb(1) != -1) {
    DPRINTF("calros murphy event play sbb_16_0. fade out...\n");
    Snd.Bgm[2].Play = 1;
    Snd.Bgm[2].Fade = 2;
    Snd.Bgm[2].Vol = 16383;
    Snd.Bgm[2].Step = 183;
    Snd.Bgm[2].Bank = 6;
    Snd.Bgm[2].No = 2;
  }
  return 1;
}

/* Sets the pan of one BGM (no 1..), or of all of a type (no 0). */
long SndSetPan(long type, long no, long pan) {
  long i;

  DPRINTF("--- SndSetPan - %d %d %d ---\n", type, no, pan);
  if (pan == 0xff) {
    DPRINTF("pan no set\n");
    return 1;
  }
  switch (type) {
  case 0:
    if (no == 0) {
      for (i = 0; i < 3; i++) {
        ssw.bgm[i].Pan = pan;
      }
    } else {
      no--;
      ssw.bgm[no].Pan = pan;
    }
    break;
  case 1:
    if (no == 0) {
      for (i = 0; i < 4; i++) {
        if (get_sbb_no(i) == 0) {
          set_sbb_pan(i, pan);
        }
      }
    } else {
      no--;
      set_sbb_pan(no, pan);
    }
    break;
  case 2:
    if (no == 0) {
      for (i = 0; i < 4; i++) {
        if (get_sbb_no(i) == 1) {
          set_sbb_pan(i, pan);
        }
      }
    } else {
      no--;
      for (i = 0; i < 4; i++) {
        if (get_sbb_no(i) == 1) {
          break;
        }
      }
      DPRINTF("offset : %d progno : %d\n", i, no);
      if (i + no < 4) {
        set_sbb_pan(no + i, pan);
      } else {
        DPRINTF("*** Warning * sub bgm table overflow * %d %d ***\n", i, no);
      }
    }
    break;
  }
  return 1;
}

long SndAllBGMSuspend(void) {
  long i;

  DPRINTF("--- SndAllBGMSuspend - start ---\n");
  for (i = 0; i < 3; i++) {
    if (sndFXCheck(ssw.bgm[i].Id) != -1) {
      DPRINTF("main[%d]:play\n", i);
      ssw.Suspend[i] = 1;
      sndFXCtrl(ssw.bgm[i].Id, 7, 0);
      sndFXKeyOff(ssw.bgm[i].Id);
    } else {
      DPRINTF("main[%d]:no play\n", i);
      ssw.Suspend[i] = 0;
    }
  }
  for (i = 0; i < 4; i++) {
    if (check_sbb(i) != -1) {
      DPRINTF("sub[%d]:play\n", i);
      ssw.Sub_suspend[i] = 1;
      stop_sbb(i);
    } else {
      DPRINTF("sub[%d]:no play\n", i);
      ssw.Sub_suspend[i] = 0;
    }
  }
  DPRINTF("--- SndAllBGMSuspend - end ---\n");
  return 1;
}

long SndAllBGMResume(void) {
  long i;
  long vol;
  long pan;

  DPRINTF("--- SndAllBGMResume - start ---\n");
  for (i = 0; i < 3; i++) {
    if (ssw.Suspend[i] == 1) {
      DPRINTF("main[%d]:resume(restart)\n", i);
      ssw.Suspend[i] = 0;
      vol = ssw.bgm[i].Base_vol * ssw.bgm[i].Vol / 127;
      vol = vol * Snd.Bgm_vol / 127;
      vol = vol * ssw.Bgm_vol / 127;
      pan = ssw.bgm[i].Pan;
      DPRINTF("play state : id %d vol %d pan %d\n", ssw.bgm[i].Data_id, vol, pan);
      if ((ssw.bgm[i].Id = sndFXStartEx(ssw.bgm[i].Data_id, 0xff, 0xff, 0)) == -1) {
        DPRINTF("bgm start failed.[%d]\n", i);
      }
      if (sndFXCtrl(ssw.bgm[i].Id, 7, vol) == 0) {
        DPRINTF("volume set failed.[%d]\n", i);
      }
      if (sndFXCtrl(ssw.bgm[i].Id, 10, pan) == 0) {
        DPRINTF("pan set failed.[%d]\n", i);
      }
    }
  }
  for (i = 0; i < 4; i++) {
    if (ssw.Sub_suspend[i] == 1) {
      if (play_sbb(i) == 0) {
        DPRINTF("resume failed[%d]\n", i);
      }
    }
  }
  DPRINTF("--- SndAllBGMResume - end ---\n");
  return 1;
}

/* Sets a BGM channel's volume: 1-3 main, 4-6 sub 0, 7- sub 1.
   vol -2 restores the saved volume, -1 keeps it. Returns the volume. */
long PSE_SeqChannelSetVolume(long ch, long vol) {
  long j;
  long v;
  long ofs;

  DPRINTF("--- PSE_SeqChannelSetVolume - %d %d ---\n", ch, vol);
  if (ch <= 3) {
    ch--;
    DPRINTF("main bgm %d\n", ch);
    if (ch < 0) {
      DPRINTF("channel under flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (ch > 2) {
      DPRINTF("channel over flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    switch (vol) {
    case -2:
      ssw.bgm[ch].Vol = ssw.bgm[ch].Vol_save;
      break;
    case -1:
      break;
    default:
      ssw.bgm[ch].Vol = sqrt(vol);
      ssw.bgm[ch].Vol_save = ssw.bgm[ch].Vol;
      break;
    }
    DPRINTF("base_volume : %d\n", ssw.bgm[ch].Base_vol);
    if (sndFXCheck(ssw.bgm[ch].Id) != -1) {
      v = ssw.bgm[ch].Vol * ssw.bgm[ch].Base_vol / 127;
      v = v * Snd.Bgm_vol / 127;
      v = v * ssw.Bgm_vol / 127;
      DPRINTF("main volume change %d\n", v);
      sndFXCtrl(ssw.bgm[ch].Id, 7, v);
      sndFXCtrl(ssw.bgm[ch].Id, 10, ssw.bgm[ch].Pan);
    }
    v = ssw.bgm[ch].Vol;
  } else if (ch <= 6) {
    ch -= 3;
    DPRINTF("sub bgm 0\n");
    ch--;
    DPRINTF("channel : %d\n", ch);
    if (ch < 0) {
      DPRINTF("channel under flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (ch > 3) {
      DPRINTF("channel over flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    get_sbb_vol(ch, &v, &ofs);
    switch (vol) {
    case -1:
      DPRINTF("channel : %d\n", ch);
      break;
    case -2:
      ofs = get_sbb_vol_save(ch);
      DPRINTF("ORG VOLUME CP %d\n", ofs);
      break;
    default:
      ofs = sqrt(vol);
      break;
    }
    DPRINTF("set volume %d -> %d\n", v, ofs);
    set_sbb_vol(ch, v, ofs);
    v = update_sbb(ch);
  } else {
    DPRINTF("sub bgm 1 %d\n", ssw.Bgm_no[3]);
    ch -= 7;
    for (j = 0; j < 4; j++) {
      if (get_sbb_no(j) == 1) {
        break;
      }
    }
    ch += j;
    DPRINTF("channel : %d offset : %d\n", ch, j);
    if (ch < 0) {
      DPRINTF("channel under flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    if (ch > 3) {
      DPRINTF("channel over flow!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
    }
    get_sbb_vol(ch, &v, &ofs);
    switch (vol) {
    case -1:
      DPRINTF("channel : %d\n", ch);
      break;
    case -2:
      ofs = get_sbb_vol_save(ch);
      break;
    default:
      ofs = sqrt(vol);
      break;
    }
    set_sbb_vol(ch, v, ofs);
    v = update_sbb(ch);
  }
  return v;
}
