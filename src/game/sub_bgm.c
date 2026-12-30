#include "msl_func.h"
#include "snd_work.h"
#include "musyx_func.h"
#include "snd_emu.h"
#include "debug_print.h"
#include "stream2.h"

/* The sub BGM ("sbb") player: MusyX sounds (ssw.sub) or stream2.c streams (ssw.st), by ssw.Sub_stream. */

typedef struct STREAM2 STREAM2;

/* Same layout as snd_emu.c's Snd_tbl. */
short Sub_bgm_tbl[75][10] = {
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

static char Rcsid[] = "$Id: sub_bgm.c,v 1.1.1.1 2002/10/30 12:34:58 kawachi Exp $";

long SndLoadStream(long no) {
  DPRINTF("--- SndLoadStream - %d ---\n", no);
  switch (no) {
  case 0:
    StreamOpen2((STREAM2 *)&ssw.st[0], "sbb_00");
    ssw.st[0].Base_vol = 70;
    ssw.st[0].Vol = 127;
    ssw.st[0].Vol_save = 127;
    ssw.st[0].Pan = 64;
    ssw.st[0].Flag = 0;
    ssw.st[0].Sbb_no = 0;
    StreamOpen2((STREAM2 *)&ssw.st[1], "sbb_01");
    ssw.st[1].Base_vol = 70;
    ssw.st[1].Vol = 127;
    ssw.st[1].Vol_save = 127;
    ssw.st[1].Pan = 64;
    ssw.st[1].Flag = 0;
    ssw.st[1].Sbb_no = 1;
    sprintf(ssw.Sub_file, "sub00.dat");
    break;
  case 0x1A:
    StreamOpen2((STREAM2 *)&ssw.st[0], "sbb_00");
    ssw.st[0].Base_vol = 70;
    ssw.st[0].Vol = 127;
    ssw.st[0].Vol_save = 127;
    ssw.st[0].Pan = 64;
    ssw.st[0].Flag = 0;
    ssw.st[0].Sbb_no = 0;
    StreamOpen2((STREAM2 *)&ssw.st[1], "sbb_29");
    ssw.st[1].Base_vol = 70;
    ssw.st[1].Vol = 127;
    ssw.st[1].Vol_save = 127;
    ssw.st[1].Pan = 64;
    ssw.st[1].Flag = 0;
    ssw.st[1].Sbb_no = 1;
    sprintf(ssw.Sub_file, "sub19.dat");
    break;
  case 0x26:
    StreamOpen2((STREAM2 *)&ssw.st[0], "sbb_35");
    ssw.st[0].Base_vol = 55;
    ssw.st[0].Vol = 127;
    ssw.st[0].Vol_save = 127;
    ssw.st[0].Pan = 64;
    ssw.st[0].Flag = 0;
    ssw.st[0].Sbb_no = 0;
    StreamOpen2((STREAM2 *)&ssw.st[1], "sbb_34");
    ssw.st[1].Base_vol = 75;
    ssw.st[1].Vol = 127;
    ssw.st[1].Vol_save = 127;
    ssw.st[1].Pan = 64;
    ssw.st[1].Flag = 0;
    ssw.st[1].Sbb_no = 1;
    sprintf(ssw.Sub_file, "sub26.dat");
    break;
  }
  DPRINTF("--- SndLoadStream - end ---\n");
  return 1;
}

long SndCloseStream(void) {
  DPRINTF("--- SndCloseStream ---\n");
  StreamClose2((STREAM2 *)&ssw.st[0]);
  StreamClose2((STREAM2 *)&ssw.st[1]);
  return 1;
}

long get_sbb_vol(long no, long *pBase, long *pVol) {
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX Data Work overflow!!!!!!!!! ===\n");
      return 0;
    }
    *pBase = ssw.sub[no].Base_vol;
    *pVol = ssw.sub[no].Vol;
  } else {
    if (no > 1) {
      return 0;
    }
    *pBase = ssw.st[no].Base_vol;
    *pVol = ssw.st[no].Vol;
  }
  return 1;
}

long get_sbb_vol_save(long no) {
  long vol;

  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!!!!!! ===\n");
      return 0;
    }
    vol = ssw.sub[no].Vol_save;
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!!!!! ===\n");
      return 0;
    }
    vol = ssw.st[no].Vol_save;
  }
  return vol;
}

long set_sbb_vol(long no, long base, long vol) {
  if (base >= 128 || vol >= 128) {
    DPRINTF("volume parameter over flow!!!!!!! %d %d\n", base, vol);
    return 0;
  }
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow !!!!!!!! ===\n");
      return 0;
    }
    ssw.sub[no].Base_vol = base;
    ssw.sub[no].Vol = vol;
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow !!!!!! ===\n");
      return 0;
    }
    ssw.st[no].Base_vol = base;
    ssw.st[no].Vol = vol;
  }
  return 1;
}

long set_sbb_pan(long no, long pan) {
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!!!!!!!! ===\n");
      return 0;
    }
    ssw.sub[no].Pan = pan;
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!!!! ===\n");
      return 0;
    }
    ssw.st[no].Pan = pan;
  }
  DPRINTF("musyx pan[%d] : %d\n", no, pan);
  DPRINTF("stream pan[%d] : %d\n", no, pan);
  return 1;
}

long get_sbb_no(long no) {
  long ret = 0;

  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!!! ===");
      return -1;
    }
    ret = (signed char)ssw.sub[no].Sbb_no;
  } else {
    if (no > 1) {
      DPRINTF("=== stream data work overflow !!! ===\n");
      return -1;
    }
    ret = ssw.st[no].Sbb_no;
  }
  DPRINTF("--- get_sbb_no - result %d ---\n", ret);
  return ret;
}

static long get_sbb_flag(long no) {
  long flag;

  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      return -1;
    }
    flag = *(signed char *)&ssw.sub[no].Flag;
  } else {
    if (no > 1) {
      return -1;
    }
    flag = ssw.st[no].Flag;
  }
  return flag;
}

long clear_sbb_flag(long no) {
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!! ===\n");
      return -1;
    }
    ssw.sub[no].Flag = 0;
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!! ===\n");
      return -1;
    }
    ssw.st[no].Flag = 0;
  }
  DPRINTF("clear no : %d\n", no);
  return 1;
}

ulong check_sbb(long no) {
  long id;

  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      return 0;
    }
    if (sndFXCheck(ssw.sub[no].Id) != -1) {
      id = ssw.sub[no].Id;
    } else {
      id = -1;
    }
  } else {
    if (no > 1) {
      return 0;
    }
    if (ssw.st[no].Status == 2) {
      id = 0;
    } else {
      id = -1;
    }
  }
  return id;
}

long get_sbb_mode(void) {
  return ssw.Sub_stream;
}

long play_sbb(long no) {
  long vol;

  DPRINTF("--- play_sbb - %d ---\n", no);
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!! ===\n");
      return 0;
    }
    DPRINTF("snd_id : %d\n", ssw.sub[no].Data_id);
    if (get_sbb_flag(no) == 1) {
      vol = 0;
      clear_sbb_flag(no);
      DPRINTF("volume zero start\n");
    } else {
      vol = ssw.sub[no].Base_vol * ssw.sub[no].Vol / 127;
    }
    vol = vol * Snd.Bgm_vol / 127;
    vol = vol * ssw.Bgm_vol / 127;
    DPRINTF("play volume : %d volume : %d base : %d\n", vol, ssw.sub[no].Vol, ssw.sub[no].Base_vol);
    if ((ssw.sub[no].Id = sndFXStartEx(ssw.sub[no].Data_id, 0xFF, 0xFF, 0)) == -1) {
      DPRINTF("play failed.\n");
    }
    if (sndFXCtrl(ssw.sub[no].Id, 10, ssw.sub[no].Pan) == 0) {
      DPRINTF("set pan failed.\n");
    }
    if (sndFXCtrl(ssw.sub[no].Id, 7, vol) == 0) {
      DPRINTF("set vol failed.\n");
    }
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!! ===\n");
      return 0;
    }
    StreamPlay2((STREAM2 *)&ssw.st[no]);
  }
  return 1;
}

long stop_sbb(long no) {
  DPRINTF("--- stop_sbb - %d ---\n", no);
  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!! ===\n");
      return 0;
    }
    DPRINTF("stop voice no : %d\n", ssw.sub[no].Id);
    if (sndFXCtrl(ssw.sub[no].Id, 7, 0) == 0) {
      DPRINTF("zero volume failed.\n");
    }
    if (sndFXKeyOff(ssw.sub[no].Id) == 0) {
      DPRINTF("key off failed.\n");
    }
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!! ===\n");
      return 0;
    }
    StreamStop2((STREAM2 *)&ssw.st[no]);
  }
  return 1;
}

long update_sbb(long no) {
  long vol;
  long l;
  long r;
  long ret;

  if (ssw.Sub_stream == 0) {
    if (no > 3) {
      DPRINTF("=== MusyX data work overflow!!!!!! ===\n");
      return 0;
    }
    DPRINTF("musyx data no %d voice id : %d snd id : %d\n", no, ssw.sub[no].Id, ssw.sub[no].Data_id);
    vol = ssw.sub[no].Base_vol * ssw.sub[no].Vol / 127;
    vol = vol * Snd.Bgm_vol / 127;
    vol = vol * ssw.Bgm_vol / 127;
    ret = ssw.sub[no].Vol;
    DPRINTF("update volume %d volume %d base %d\n", vol, ssw.sub[no].Vol, ssw.sub[no].Base_vol);
    DPRINTF("update pan[%d] : %d\n", no, ssw.sub[no].Pan);
    if (ssw.sub[no].Id == -1) {
      DPRINTF("now no play\n");
      return ret;
    }
    if (sndFXCtrl(ssw.sub[no].Id, 7, vol) == 0) {
      DPRINTF("volume set failed.\n");
    }
    if (sndFXCtrl(ssw.sub[no].Id, 10, ssw.sub[no].Pan) == 0) {
      DPRINTF("panning set failed.\n");
    }
  } else {
    if (no > 1) {
      DPRINTF("=== Stream data work overflow!!! ===\n");
      return 0;
    }
    vol = ssw.st[no].Base_vol * ssw.st[no].Vol / 127;
    vol = vol * Snd.Bgm_vol / 127;
    vol = vol * ssw.Bgm_vol / 127;
    ret = ssw.st[no].Vol;
    DPRINTF("stream data id %d %d\nupdate volume %d volume %d base %d\n", ssw.st[no].Id_l,
            ssw.st[no].Id_r, vol, ssw.st[no].Vol, ssw.st[no].Base_vol);
    l = ssw.st[no].Pan - 64;
    if (l < 0) {
      l = 0;
    }
    r = ssw.st[no].Pan + 63;
    if (r > 127) {
      r = 127;
    }
    DPRINTF("pan : %d lr : %d %d\n", ssw.st[no].Pan, l, r);
    if (ssw.st[no].Status != 2) {
      return ret;
    }
    sndStreamMixParameterEx(ssw.st[no].Id_l, vol, l, 0, 0, 0);
    sndStreamMixParameterEx(ssw.st[no].Id_r, vol, r, 127, 0, 0);
  }
  return ret;
}
