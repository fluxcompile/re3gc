#include "types.h"
#include "game_work.h"
#include "em_work.h"
#include "debug_print.h"
#include "snd_work.h"
#include "byteorder.h"
#include "libgte.h"
#include "angle.h"
#include "monitor.h"
#include "pad.h"
#include "prim.h"
#include "sub.h"
#include "game_data.h"
#include "room.h"
#include "msl_func.h"
#include "main.h"
#include "misc_bgm.h"
#include "esp.h"
#include "sca.h"
#include "snd_sub.h"
#include "sub_bgm.h"
#include "select.h"
#include "snd_emu.h"
#include "sys_flg.h"

/* Sound player interface: sequence/voice bookkeeping between the game and the sound player. */

/* The volumes at Snd+0x7C0: current values and the last ones applied. */
typedef struct SND_VOL {
  uchar pad0[4];            /* 0x00 */
  short Master;             /* 0x04 */
  short unk6;               /* 0x06 */
  short Se;                 /* 0x08 */
  short Bgm;                /* 0x0A */
  short Master2;            /* 0x0C */
  short unkE;               /* 0x0E */
  short Se2;                /* 0x10 */
  short Bgm2;               /* 0x12 */
} SND_VOL;

/* A VAB tone attribute (0x20 bytes, byte-swapped shorts). */
typedef struct SND_TONE {
  uchar Prior;              /* 0x00 */
  uchar Mode;               /* 0x01 */
  uchar Vol;                /* 0x02 */
  uchar Pan;                /* 0x03 */
  uchar Center;             /* 0x04 */
  uchar Shift;              /* 0x05 */
  uchar Min;                /* 0x06 */
  uchar Max;                /* 0x07 */
  uchar VibW;               /* 0x08 */
  uchar VibT;               /* 0x09 */
  uchar PorW;               /* 0x0A */
  uchar PorT;               /* 0x0B */
  uchar Pbmin;              /* 0x0C */
  uchar Pbmax;              /* 0x0D */
  uchar Reserved1;          /* 0x0E */
  uchar Reserved2;          /* 0x0F */
  ushort Adsr1;             /* 0x10 */
  ushort Adsr2;             /* 0x12 */
  short Prog;               /* 0x14 */
  short Vag;                /* 0x16 */
  short Reserved[4];        /* 0x18 */
} SND_TONE;

typedef struct SND_PATH {
  uchar s[0x50];
} SND_PATH;

typedef struct SND_NAME {
  char s[0x50];
} SND_NAME;

short Snd_se_dir_ck(long B_x, long B_z, long T_x, long T_z);
uchar *Snd_vag_addr_get(long Bank, short Vag);
long Snd_pitch_get(long Note, long Fine);
long Snd_se_vol_get();
void Snd_pan_vol_set(SND_VOICE *pV, short Vol, ulong Pan);
void Snd_note_off(SND_BGM *, SND_CH *);
void Snd_key_off();
void Snd_note_on(SND_BGM *pTrk, SND_CH *pCh);
void Snd_ctrl_change(SND_BGM *, SND_CH *);
void Snd_prog_change(SND_BGM *, SND_CH *);
void Snd_pitch_bend(SND_BGM *, SND_CH *);
void Snd_meta_event(SND_BGM *, SND_CH *);
void Snd_event_non(SND_BGM *pTrk);
ulong Snd_delta_time(uchar **pp);
ulong Snd_tone_ck(uchar *p, uchar *q, uchar Num);
long Snd_voice_get(long, ulong);
ulong Snd_voice_search(ulong Seq, ulong Prog, ulong Tone, ulong Note);
void Snd_bgm_play(ulong Ch, uchar *pData, ulong Bank, long Arg);
void Snd_bgm_stop(short No);
void Snd_bgm_stop_all(void);
void Snd_bgm_pause(long No);
void Snd_bgm_restart(ulong No);
void Snd_se_enem(ulong Id, void *pEm);

void Sel_spr_uv_set(SEL_SP *pDst, SEL_SP_TBL *pSrc, ulong Code);
void Snd_sys_init(void);
void Snd_sys_init2(void);
void Snd_work_init(void);
void Snd_se_call(void);
void Snd_cd_vol_set(ulong);
void Snd_se_stad(ulong Id, SND_POS *pPos, short a, short b);
void Snd_req_se(SND_REQ *pReq);
void Snd_req_bgm(SND_REQ *);
void Snd_bgm_fade_in(SND_BGM *pBgm);
void Snd_bgm_fade_out(SND_BGM *pBgm);
void Snd_se_voice_set(SND_REQ *pReq, ushort Id, uchar *p, long Bank);
void Snd_se_voice_attr(SND_VOICE *pV, char No);
long Snd_se_pri_ck(uchar *pSe, long No, SND_REQ *pReq);
long Snd_bank_search(ulong Id);
void Snd_se_3D(SND_REQ *pReq, ushort Vol, ushort *pL, ushort *pR, short Dist);

/* The two enemy sound types of each enemy bank (E_00 to E_56), 0xFF at the end. */
uchar Snd_emse_tbl[0xaf] = {
    0x01, 0x02, 0x39, 0x00, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10,
    0x11, 0x12, 0x02, 0x00, 0x01, 0x53, 0x04, 0x13, 0x11, 0x13, 0x01, 0x13, 0x0B, 0x13, 0x05, 0x13,
    0x04, 0x0A, 0x07, 0x00, 0x00, 0x5C, 0x00, 0x52, 0x0B, 0x50, 0x0B, 0x5C, 0x00, 0x5F, 0x00, 0x60,
    0x07, 0x13, 0x04, 0x00, 0x03, 0x0A, 0x04, 0x05, 0x03, 0x12, 0x03, 0x04, 0x03, 0x00, 0x04, 0x0C,
    0x20, 0x00, 0x21, 0x00, 0x22, 0x00, 0x23, 0x00, 0x24, 0x00, 0x25, 0x00, 0x04, 0x60, 0x05, 0x5F,
    0x20, 0x62, 0x0A, 0x5E, 0x05, 0x50, 0x0B, 0x63, 0x37, 0x18, 0x34, 0x63, 0x34, 0x17, 0x34, 0x04,
    0x34, 0x03, 0x33, 0x00, 0x34, 0x5F, 0x34, 0x60, 0x34, 0x00, 0x34, 0x11, 0x34, 0x0D, 0x34, 0x12,
    0x34, 0x20, 0x35, 0x5C, 0x36, 0x00, 0x32, 0x00, 0x32, 0x03, 0x30, 0x00, 0x31, 0x00, 0x34, 0x21,
    0x19, 0x60, 0x1A, 0x00, 0x1A, 0x60, 0x34, 0x26, 0x13, 0x00, 0x32, 0x25, 0x32, 0x23, 0x32, 0x31,
    0x32, 0x13, 0x38, 0x00, 0x26, 0x00, 0x04, 0x1F, 0x34, 0x1F, 0x27, 0x00, 0x32, 0x27, 0x32, 0x1A,
    0x1A, 0x1B, 0x1C, 0x00, 0x21, 0x62, 0x3A, 0x00, 0x3A, 0x0D, 0x3B, 0x00, 0x28, 0x00, 0xFF,
};

char Snd_rcsid[] = "$Id: snd.c,v 1.4 2002/11/05 00:23:54 kawachi Exp $";

/* SPU address of each bank type's VB. */
uchar *Snd_vb_addr_tbl[7] = {Spu_core_vb, Spu_arms_vb, Spu_room_vb, Spu_enem_vb,
                             Spu_door_vb, Spu_main_vb, Spu_rev_work};

uchar LRVT[0x80] = {
    127, 127, 127, 127, 127, 127, 126, 126, 126, 126, 126, 125, 125, 125, 125, 124,
    124, 124, 123, 123, 123, 122, 122, 121, 121, 120, 119, 118, 117, 116, 115, 114,
    113, 112, 111, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101, 100, 99, 98,
    97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82,
    81, 80, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66,
    65, 64, 63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50,
    49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34,
    33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18,
};

uchar PANVT[0x80] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 35, 36, 36, 37,
    37, 38, 38, 39, 39, 40, 40, 41, 41, 41, 42, 42, 42, 43, 43, 43,
    44, 44, 44, 45, 45, 45, 46, 46, 46, 47, 47, 47, 48, 48, 48, 49,
    49, 49, 50, 50, 50, 51, 51, 51, 52, 52, 52, 53, 53, 53, 54, 54,
    54, 55, 55, 55, 56, 56, 56, 57, 57, 57, 58, 58, 58, 59, 59, 59,
    60, 60, 60, 61, 61, 61, 62, 62, 62, 63, 63, 63, 64, 64, 64, 65,
    65, 65, 66, 66, 66, 67, 67, 67, 68, 68, 68, 69, 69, 69, 69, 70,
};

SpuReverbAttr Snd_rev_attr[2] = {
    {7, 0, {0x7FFF, 0x7FFF}, 0, 0},
    {7, 3, {0x3FFF, 0x3FFF}, 0, 0},
};

uchar nroom[6] = {0x00, 0x26, 0x42, 0x5A, 0x72, 0x83};
uchar Snd_edt_num_tbl[6] = {0x10, 0x20, 0x30, 0x20, 0x04, 0x00};
void (*Snd_req_tbl[2])() = {Snd_req_se, Snd_req_bgm};
void (*Snd_fade_tbl[2])() = {Snd_bgm_fade_in, Snd_bgm_fade_out};

extern uchar Snd_edt_num_tbl[6];

typedef struct SND_EXT {
  char *s[4];
} SND_EXT;

void Sel_spr_uv_set(SEL_SP *pDst, SEL_SP_TBL *pSrc, ulong Code) {
  SPRT *p;

  p = &pDst->Sp[0];
  p->w = pSrc->W;
  p->h = pSrc->H;
  p->u0 = pSrc->U;
  p->v0 = pSrc->V;
  p = &pDst->Sp[1];
  p->w = pSrc->W;
  p->h = pSrc->H;
  p->u0 = pSrc->U;
  p->v0 = pSrc->V;
}

void Snd_sys_init(void) {
  void SpuSetCommonAttr();
  SND_WORK *pW;
  SpuCommonAttr *pA;
  SpuReverbAttr Rv;

  pW = &Snd;
  pA = &Snd.Attr;
  SpuInit();
  pA->mask = 0x2CF;
  pA->mvol.left = pA->mvol.right = 16383;
  pA->mvolmode.left = pA->mvolmode.right = 0;
  pA->cd.volume.left = pA->cd.volume.right = 8191;
  pA->cd.mix = 1;
  SpuSetCommonAttr(pA);
  SpuSetTransferMode(0);
  pW->Master_vol = 127;
  pW->unk7C6 = 0x7F;
  pW->Se_vol = 127;
  pW->Bgm_vol = 127;
  pW->Master_vol2 = pW->Master_vol;
  pW->unk7CE = pW->unk7C6;
  pW->Se_vol2 = pW->Se_vol;
  pW->Bgm_vol2 = pW->Bgm_vol;
  Snd_work_init();
  pW->Rev_req = 0;
  pW->Rev_mode = 0;
  pW->Rev_step = 0;
  Rv.mask = 1;
  Rv.mode = 0;
  SpuSetReverbModeParam(&Rv);
  SpuSetReverb(0);
  pW->Rev_req = 2;
  pW->Bgm_play = 0;
}

void Snd_sys_init2(void) {
  Snd_bgm_stop_all();
  Snd_work_init();
}

void Snd_work_init(void) {
  SND_WORK *pW;
  long i;
  long j;

  pW = &Snd;
  for (i = 0; i < 8; i++) {
    pW->Vb[i].Id = -1;
  }
  for (i = 0; i < 3; i++) {
    pW->Snd_seq_data[i].file_id = 0xFF;
    pW->Bgm[i].Req_flg = 0;
    pW->Bgm[i].Fade = 0;
    for (j = 0; j < 16; j++) {
      pW->Bgm[i].Ch[j].Voice_mask = 0;
    }
  }
  for (i = 0; i < 24; i++) {
    pW->Voice[i].Busy = 0;
    pW->Voice[i].Pri = 0;
    pW->Voice[i].Age = 0;
    pW->Req[i].Note_add = 0;
    pW->Req[i].Vol_add = 0;
  }
  pW->Fade_mask = 0;
  pW->Fade_vol = 0;
  pW->Fade_step = 0;
  pW->Reverb_lv = 0;
  pW->Pause_flg = 0;
  pW->Bgm_on_flg = 0;
  pW->Call_flg = 1;
  pW->pReq = pW->Req;
}

void Snd_se_call(void) {
  SND_WORK *pW;
  SND_VOL *pVol;
  ulong Mask;
  long i;
  SND_WORK *pW2;
  SND_VOICE *pV;
  SND_REQ *pR;
  SND_BGM *pB;

  pW = &Snd;
  pVol = (SND_VOL *)&pW->Rev_req;
  Mask = 0;
  if (pW->Call_flg & 1) {
    if (pW->Rev_req != 0 && pW->Rev_req != pW->Rev_mode) {
      pW2 = &Snd;
      if (pW2->Rev_step == 0) {
        SpuReserveReverbWorkArea(1);
        SpuClearReverbWorkArea(Snd_rev_attr[pW2->Rev_req - 1].mode);
        pW2->Rev_wait = 0x1E;
        pW2->Rev_step++;
      } else {
        pW2->Rev_wait--;
        if (pW2->Rev_wait == 0) {
          SpuSetReverbModeParam(&Snd_rev_attr[pW2->Rev_req - 1]);
          SpuSetReverbDepth(&Snd_rev_attr[pW2->Rev_req - 1]);
          SpuSetReverb(1);
          pW2->Rev_mode = pW2->Rev_req;
          pW2->Rev_req = pW2->Rev_step = 0;
        }
      }
    }
    if (pW->Fade_mask != 0) {
      if (pW->Fade_step >= 0) {
        if (pW->Fade_vol <= pW->Fade_step) {
          pW->Fade_vol = 0;
          pW->Fade_step = 0;
        } else {
          pW->Fade_vol -= pW->Fade_step;
        }
      } else {
        if (pW->Fade_vol >= pW->Fade_step + 16383) {
          pW->Fade_vol = 16383;
          pW->Fade_step = 0;
        } else {
          pW->Fade_vol -= pW->Fade_step;
        }
      }
      Mask = pW->Fade_mask;
    }
    SndFadeMove(0, 0);
    if (pVol->Master != pVol->Master2) {
      pVol->Master2 = pVol->Master;
      Mask = 0xFFFFFF;
    } else {
      if (pVol->Se != pVol->Se2) {
        pVol->Se2 = pVol->Se;
        Mask = 0xFF;
      }
      if (pVol->Bgm != pVol->Bgm2) {
        pVol->Bgm2 = pVol->Bgm;
        Mask = 0xFFFF00;
      }
    }
    if (Mask != 0) {
      for (pV = pW->Voice, i = 0; Mask != 0; pV++, Mask >>= 1, i++) {
        if (Mask & 1) {
          pV->VolR = pV->Base_volR * pVol->Master / 127;
          pV->VolL = pV->Base_volL * pVol->Master / 127;
          if (i < 8) {
            if (pW->Fade_mask == 0) {
              pV->VolR = pV->Base_volR * pVol->Se / 127;
              pV->VolL = pV->Base_volL * pVol->Se / 127;
            } else {
              pV->VolR = pV->Base_volR * pW->Fade_vol / 16383;
              pV->VolL = pV->Base_volL * pW->Fade_vol / 16383;
            }
          } else {
            pV->VolR = pV->Base_volR * pVol->Bgm / 127;
            pV->VolL = pV->Base_volL * pVol->Bgm / 127;
          }
          SpuSetVoiceVolume(i, pV->VolL, pV->VolR);
        }
      }
      if (pW->Fade_vol == 0 || pW->Fade_vol == 16383) {
        pW->Fade_mask = 0;
      }
    }
    pR = pW->Req;
    pW->Se_key_on = pW->Se_key_off = pW->Rev_voice = 0;
    SpuGetKeyStatusRange(0, 0x17, (char *)pW->Key_stat);
    while (pR != pW->pReq) {
      Snd_req_tbl[pR->Vab_id >= 5](pR);
      pR++;
    }
    pW->pReq = pW->Req;
    for (pB = pW->Bgm, i = 0; i < 3; pB++, i++) {
      if (pB->Play != 0 && pB->Stop != 0) {
        pB->Play = pB->Stop = 0;
      }
      if (pB->Req_flg == 1) {
        Snd_bgm_play(pB->Req_ch, pB->pReq_data, pB->Req_bank, pB->Req_repeat);
        pB->Req_flg = 0;
      }
      if (pB->Fade != 0) {
        Snd_fade_tbl[pB->Fade - 1](pB);
      }
      if (pB->Play == 1 && pB->Stop == 0) {
        Misc_BgmResetPosition(i);
      }
    }
    SpuSetKey(0, pW->Se_key_off);
    for (pV = pW->Voice, Mask = pW->Se_key_on, i = 0; i < 8; Mask >>= 1, pV++, i++) {
      if (Mask & 1) {
        Snd_se_voice_attr(pV, i);
      }
    }
    SpuSetKey(1, pW->Se_key_on);
  }
}

void Snd_cd_vol_set(ulong Flg) {
  void SpuSetCommonAttr();
  SpuCommonAttr *pAttr;

  DEBUG_PRINT("", Flg);
  pAttr = &Snd.Attr;
  if (Flg) {
    pAttr->mask |= 0x2C0;
    pAttr->cd.volume.left = pAttr->cd.volume.right = 32767;
    pAttr->cd.mix = 1;
  } else {
    long m = ~0x2C0;

    pAttr->mask &= m;
    pAttr->cd.volume.left = 0;
    pAttr->cd.volume.right = 0;
    pAttr->cd.mix = 0;
  }
  SpuSetCommonAttr(pAttr);
}

void Snd_se_stad(ulong Id, SND_POS *pPos, short a, short b) {
  SND_WORK *pW;

  pW = &Snd;
  if (pW->pReq == (SND_REQ *)&pW->pReq) {
    return;
  }
  if ((G.System_flg & SYS_DEMO) && ((Id >> 8) & 0xFF) >= 5) {
    return;
  }
  if ((Id >> 16) == 4 && (Id & 0xFF) == 3) {
    DPRINTF("door ?????????\n");
    return;
  }
  if (G.Stage_no == 0 && G.Room_no == 4 && G.Cut_no == 7 &&
      ((Id >> 8) & 0xFF) == 2 && (Id & 0xFF) == 0x11) {
    DPRINTF("104:7: drop se...no play...?????\n");
    return;
  }
  pW->pReq->Pan_type = (Id >> 16) & 0xFF;
  pW->pReq->Vab_id = (Id >> 8) & 0xFF;
  pW->pReq->Se_no = Id & 0xFF;
  if (pPos) {
    pW->pReq->Pos = *pPos;
  } else {
    SND_POS Pos = {0, 0, 0, 0};

    pW->pReq->Pos = Pos;
  }
  pW->pReq->Vol_add = a;
  pW->pReq->Note_add = b;
  pW->pReq++;
}

void Snd_req_se(SND_REQ *pReq) {
  ulong *p;
  long Bank;
  ushort Id;

  p = Snd.pEdt[pReq->Vab_id] + pReq->Se_no;
  if (Snd.pEdt[pReq->Vab_id] == 0 || *p == 0xFFFFFFFF) {
    DPRINTF("no edt %x %x %d %d\n", Snd.pEdt[pReq->Vab_id], p, pReq->Vab_id, pReq->Se_no);
    return;
  }
  Bank = Snd_bank_search(pReq->Vab_id);
  if (Bank == -1) {
    DPRINTF("no vab id %d\n", pReq->Vab_id);
    return;
  }
  Bank = Snd_bank_search((*(uchar *)p & 0xE) >> 1);
  if (Bank == -1) {
    DPRINTF("no vab id SFT %d\n", (*(uchar *)p & 0xE) >> 1);
    return;
  }
  Id = Snd.Vb[Bank].Id;
  DPRINTF("--- call_seq_sub %d %d ---\n");
  Snd_se_voice_set(pReq, Id, (uchar *)p, Bank);
}

void Snd_req_bgm(SND_REQ *pReq) {
  SND_WORK *pW;
  long n;
  long Bank;
  SND_BGM *pBgm;

  pW = &Snd;
  n = pReq->Vab_id - 5;
  Bank = Snd_bank_search((n != 0) + 5);
  if (Bank == -1) {
    DPRINTF("no vab file\n");
    return;
  }
  pBgm = &pW->Bgm[n];
  pBgm->Bank = Bank;
  pBgm->No = n;
  if (pBgm->Play) {
    pBgm->Req_flg = 1;
  } else {
    pBgm->Req_flg = 1;
  }
  pBgm->pVh = pW->Vh[(n != 0) + 5].p;
  pBgm->Req_ch = pBgm->No;
  pBgm->pReq_data = pW->Snd_seq_data[n].p;
  pBgm->Req_bank = pW->Vb[(n != 0) + 5].Id;
  pBgm->Req_repeat = 0;
}

void Snd_bgm_fade_in(SND_BGM *pBgm) {
  if (pBgm->Play) {
    if (pBgm->Vol >= 16383 - pBgm->Step) {
      pBgm->Vol = 16383;
      pBgm->Fade = 0;
    } else {
      pBgm->Vol += pBgm->Step;
    }
    Misc_BgmFadeVol(pBgm->No, pBgm->Vol, 0);
  }
}

void Snd_bgm_fade_out(SND_BGM *pBgm) {
  SND_WORK *pW;
  ulong Max;

  DPRINTF("play? : %d\n", pBgm->Play);
  if (pBgm->Play) {
    DPRINTF("%d <= %d\n", pBgm->Vol, pBgm->Step);
    if (pBgm->Vol <= pBgm->Step) {
      DPRINTF("no fade out?\n");
      pBgm->Vol = 0;
      pBgm->Fade = 0;
      pBgm->Stop = 1;
    } else {
      pBgm->Vol -= pBgm->Step;
    }
    pW = &Snd;
    if (pW->Vh[pBgm->No + 5].p == 0) {
      Max = pBgm->Vol;
      DPRINTF("vol0 : %d\n", Max);
    } else {
      DPRINTF("vol1 : %d\n", ((SND_VH *)pW->Vh[pBgm->No + 5].p)->Vol);
      Max = SndGetMaxBGMVolume(pBgm->No);
      Max = Max * Max;
      DPRINTF("vol : %d s_ptr->fade_vol : %d\n", Max, ((SND_VH *)pW->Vh[pBgm->No + 5].p)->Vol);
    }
    if (Max < pBgm->Vol) {
      DPRINTF("are??? vol<0???\n");
      return;
    }
    Misc_BgmFadeVol(pBgm->No, pBgm->Vol, 1);
    if (pBgm->Stop == 1) {
      Misc_BgmPause(pBgm->No);
    }
  }
}

void Snd_se_voice_set(SND_REQ *pReq, ushort Id, uchar *p, long Bank) {
  SND_WORK *pW;
  uchar Flg;
  char i;
  long No;
  uchar Mask;
  SND_VOICE *pV;
  SND_VH *pVh;
  SND_TONE *pT;
  long Vol;

  pW = &Snd;
  Flg = 0;
  i = 0;
  if (!(p[2] & 0x80)) {
    No = p[2] & 0x1F;
  } else {
    No = p[2] & 0x1F;
    Mask = p[3];
    for (i = 0; i < 8; i++) {
      if (Mask & 1) {
        if (pW->Key_stat[No + i] == 0 || pW->Key_stat[No + i] == 3) {
          No += i;
          break;
        }
      }
      Mask >>= 1;
    }
  }
  DPRINTF("setting voice no : %d\n", No);
  if (G.Stage_no == 4 && G.Room_no == 0xE && G.Cut_no == 2 && pReq->Vab_id == 2 && pReq->Se_no == 3) {
    DPRINTF("50e:2:last heli(carlos) heri se.... envelop problem???\n");
    No = 6;
  }
  p[0] &= 0x3F;
  i = 0;
  do {
    if (Snd_se_pri_ck(p, No, pReq) == 0) {
      pV = &pW->Voice[No + i];
      pV->Prog = p[0] & 1;
      pV->Tone = ((p[1] & 0xF0) >> 4) + i;
      pV->Pri = p[1] & 7;
      pV->Bank = Bank;
      pV->Vab_id = Id;
      pVh = (SND_VH *)pW->Vh[pV->Bank].p;
      pT = (SND_TONE *)pW->Vh[Bank].pVag_attr + (pV->Prog * pVh->Tone_max + pV->Tone);
      pV->Note = pT->Min;
      if (pReq->Note_add != 0) {
        pV->Note += pReq->Note_add;
        pReq->Note_add = 0;
      }
      if (!(p[0] & 0x20)) {
        Vol = Snd_se_vol_get(pT, pV);
        if (pReq->Vol_add != 0) {
          Vol += pReq->Vol_add;
          pReq->Vol_add = 0;
        }
        Snd_se_3D(pReq, Vol, (ushort *)&pV->VolL, (ushort *)&pV->VolR, pW->Se_dist[No]);
      } else {
        Vol = Snd_se_vol_get(pT, pV);
        if (pReq->Vol_add != 0) {
          Vol += pReq->Vol_add;
          pReq->Vol_add = 0;
        }
        Snd_pan_vol_set(pV, Vol, pT->Pan);
        pV->VolL = (pV->VolL * pV->VolL * 0x2080F) >> 17;
        pV->VolR = (pV->VolR * pV->VolR * 0x2080F) >> 17;
      }
      pV->Bend = 0;
      pV->Base_volL = pV->VolL;
      pV->Base_volR = pV->VolR;
      pW->Se_key_on |= 1 << (No + i);
      pW->Se_key_off |= 1 << (No + i);
      pW->Key_stat[No + i] = 1;
      SndSetRequest(pReq->Vab_id, pReq->Se_no, No + i);
      if (pReq->Vab_id == 2 && pReq->Se_no == 0) {
        DPRINTF("se stop se\n");
        pV->VolL = pV->VolR = 0;
      }
    }
    i++;
  } while (i < ((p[0] & 0xC0) >> 6) + 1);
}

void Snd_se_voice_attr(SND_VOICE *pV, char No) {
  SND_WORK *pW;
  SND_TONE *pT;
  SND_VH *pVh;
  long Fine;
  long Note;
  ulong Pitch;
  long Bend;
  SpuVoiceAttr Attr;

  pW = &Snd;
  pVh = (SND_VH *)pW->Vh[pV->Bank].p;
  pT = (SND_TONE *)pW->Vh[pV->Bank].pVag_attr + (pV->Prog * pVh->Tone_max + pV->Tone);
  pW->Rev_voice = 0;
  if (pV->Bank < 5) {
    if (pT->Mode & pW->Reverb_lv) {
      pW->Rev_voice |= 1 << No;
      SpuSetReverbVoice(1, pW->Rev_voice);
    } else {
      pW->Rev_voice |= 1 << No;
      SpuSetReverbVoice(0, pW->Rev_voice);
    }
  }
  Attr.voice = 1 << No;
  Attr.mask = 0x60093;
  Attr.addr = (ulong)Snd_vag_addr_get(pV->Bank, ((pT->Vag & 0xFF) << 8) | ((pT->Vag & 0xFF00U) >> 8));
  Fine = pT->Shift;
  Note = pV->Note;
  Pitch = (Note << 7) | Fine;
  if (pV->Bend > 8192) {
    Bend = (pV->Bend - 8192) * (pT->Pbmax << 7) / 8191;
    Pitch += Bend;
  }
  if (pV->Bend < 8192) {
    Bend = (8192 - pV->Bend) * (pT->Pbmin << 7) / 8191;
    Pitch -= Bend;
  }
  Note = ((Pitch & 0x3F80) >> 7) - pT->Center;
  Fine = Pitch & 0x7F;
  Attr.pitch = Snd_pitch_get(Note, Fine);
  Attr.adsr1 = pT->Adsr1;
  Attr.adsr2 = pT->Adsr2;
  Attr.ar = (Attr.adsr1 & 0x7F00) >> 8;
  Attr.dr = (Attr.adsr1 & 0xF0) >> 4;
  Attr.sl = Attr.adsr1 & 0xF;
  Attr.rr = Attr.adsr2 & 0x1F;
  Attr.sr = (Attr.adsr2 & 0x1FC0) >> 6;
  if (Attr.adsr1 & 0x8000) {
    Attr.a_mode = 5;
  } else {
    Attr.a_mode = 1;
  }
  if (Attr.adsr2 & 0x20) {
    Attr.r_mode = 7;
  } else {
    Attr.r_mode = 3;
  }
  Attr.s_mode = ((Attr.adsr2 & 0xC000) >> 14) + 1;
  Attr.volume.left = pV->VolL;
  Attr.volume.right = pV->VolR;
  if (Attr.volume.left != 0 || Attr.volume.right != 0) {
    SpuSetVoiceAttr(&Attr);
  }
}

long Snd_se_pri_ck(uchar *pSe, long No, SND_REQ *pReq) {
  SND_WORK *pW;
  SND_VOICE *pV;
  long Dx;
  long Dz;
  long Dist;
  long Dy;
  uchar Pri;

  pW = &Snd;
  Dist = 0;
  pV = &pW->Voice[No];
  if (pW->Key_stat[No] == 1 || pW->Key_stat[No] == 2) {
    Pri = pSe[1] & 7;
    if (pV->Pri >= Pri) {
      if (pV->Pri == Pri) {
        if (pSe[1] & 8) {
          DPRINTF("no play0\n");
          return -1;
        }
      } else {
        DPRINTF("no play1\n");
        return -1;
      }
    }
  }
  if (pReq->Pan_type == 0) {
    return 0;
  }
  pW->Cam_pos.x = G.pRoom->pRcut[G.Cut_no].View_p[0];
  pW->Cam_pos.y = G.pRoom->pRcut[G.Cut_no].View_p[1];
  pW->Cam_pos.z = G.pRoom->pRcut[G.Cut_no].View_p[2];
  Dx = (pW->Cam_pos.x - pReq->Pos.x) >> 1;
  Dy = (pW->Cam_pos.y - pReq->Pos.y) >> 1;
  Dz = (pW->Cam_pos.z - pReq->Pos.z) >> 1;
  Dist = SquareRoot0(Dy * Dy + SquareRoot0(Dx * Dx + Dz * Dz) * SquareRoot0(Dx * Dx + Dz * Dz)) << 1;
  if (Dist >= 60000) {
    Dist = 59999;
  }
  pW->Se_dist[No] = Dist;
  return 0;
}

long Snd_bank_search(ulong Id) {
  long i;

  for (i = 0; i < 8; i++) {
    if (Snd.Vb[i].Id == Id) {
      return i;
    }
  }
  return -1;
}

void Snd_se_3D(SND_REQ *pReq, ushort Vol, ushort *pL, ushort *pR, short Dist) {
  SND_WORK *pW;
  long Att;
  SND_POS *pPos;
  ROOM_CUT *pCut;
  long D[3];
  long Dir;
  long Dir2;
  long Sub;
  long Cam;
  uchar Lf;
  uchar Rf;

  pW = &Snd;
  Vol = Vol * Vol * 0x2080F >> 17;
  switch (pReq->Pan_type) {
  case 0:
    DPRINTF("no 3d pan? original volume %d\n", Vol);
    if (pReq->Pan > 0) {
      *pL = Vol * (128 - (ushort)pReq->Pan) / 128;
      *pR = Vol;
    } else {
      *pL = Vol;
      *pR = Vol * (ushort)(pReq->Pan + 128) / 128;
    }
    if (pW->Mono != 0) {
      if (*pL > *pR) {
        *pR = *pL;
      } else {
        *pL = *pR;
      }
    }
    *pL = *pL * (128 - pReq->Att) / 128;
    *pR = *pR * (128 - pReq->Att) / 128;
    Dist = 0;
    break;
  case 1:
    if (Dist == 0) {
      *pL = *pR = Vol;
      return;
    }
    Att = 0;
    pPos = &pReq->Pos;
    pCut = &G.pRoom->pRcut[G.Cut_no];
    D[0] = __abs(pCut->View_p[0] - pPos->x);
    D[1] = __abs(pCut->View_p[1] - pPos->y);
    D[2] = __abs(pCut->View_p[2] - pPos->z);
    Att = SquareRoot0(D[1] * D[1] + SquareRoot0(D[0] * D[0] + D[2] * D[2]) * SquareRoot0(D[0] * D[0] + D[2] * D[2])) / 250;
    if (Att > 127) {
      Att = 127;
    }
    Dir = Snd_se_dir_ck(pCut->View_p[0], pCut->View_p[2], pPos->x, pPos->z);
    Cam = Snd_se_dir_ck(pCut->View_p[0], pCut->View_p[2], pCut->View_r[0], pCut->View_r[2]);
    Dir -= Snd_se_dir_ck(0, 0, pCut->View_p[0], pCut->View_p[2]);
    Cam -= Snd_se_dir_ck(0, 0, pCut->View_p[0], pCut->View_p[2]);
    if (Dir < Cam) {
      Sub = ANG_360 - Cam + Dir;
    } else {
      Sub = Dir - Cam;
    }
    if (Sub == 0 || Sub == ANG_360 || Sub == ANG_180) {
      *pL = *pR = 127;
    } else {
      if (Sub & 0x800) {
        Lf = 1;
        Rf = 0;
      } else {
        Lf = 0;
        Rf = 1;
      }
      Sub &= 0x7FF;
      if (Sub & 0x400) {
        Sub = ANG_180 - Sub;
      }
      Sub /= 8;
      Dir = 0x7F;
      Cam = LRVT[Sub];
      *pR = Lf * Cam + Rf * Dir;
      *pL = Lf * Dir + Rf * Cam;
    }
    Dir2 = Sub;
    DPRINTF("", Dir2);
    if (*pL > PANVT[Att]) {
      *pL -= PANVT[Att];
    }
    if (*pR > PANVT[Att]) {
      *pR -= PANVT[Att];
    }
    D[0] = pPos->x;
    D[1] = pPos->y - 0x5DC;
    D[2] = pPos->z;
    if (Sca_ck_line((VECTOR *)pCut->View_p, (VECTOR *)D, 0x8400, 1)) {
      *pL = *pL * 65 / 100;
      *pR = *pR * 65 / 100;
    }
    if (*pL > 127) {
      *pL = 127;
    }
    if (*pR > 127) {
      *pR = 127;
    }
    if (pW->Mono != 0) {
      if (*pL > *pR) {
        *pR = *pL;
      } else {
        *pL = *pR;
      }
    }
    *pL = Vol * *pL / 127;
    *pR = Vol * *pR / 127;
    if (Dist < 0) {
      Dist *= -1;
    }
    *pL = *pL * (60000 - Dist) / 60000;
    *pR = *pR * (60000 - Dist) / 60000;
    if (*pL + *pR < 1024) {
      if (*pL == *pR) {
        *pL = *pR = 512;
      } else if (*pL < *pR) {
        *pL = *pL + *pL * ((1024 - (*pL + *pR)) / (*pL + *pR));
        *pR = 1024 - *pL;
      } else {
        *pR = *pR + *pR * ((1024 - (*pL + *pR)) / (*pL + *pR));
        *pL = 1024 - *pR;
      }
    }
    break;
  }
  *pL = *pL * pW->Master_vol / 127;
  *pR = *pR * pW->Master_vol / 127;
  *pL = *pL * pW->Se_vol / 127;
  *pR = *pR * pW->Se_vol / 127;
}

short Snd_se_dir_ck(long B_x, long B_z, long T_x, long T_z) {
  long Dir;

  T_x -= B_x;
  T_z -= B_z;
  if (T_x != 0) {
    Dir = catan((T_z << 12) / T_x);
    return ((ANG_360 - ((ulong)T_x >> 31 << 11) - Dir) & 0xfff);
  }
  return (((T_z > 0) << 11) + ANG_90);
}

uchar *Snd_vag_addr_get(long Bank, short Vag) {
  ushort *p;

  p = (ushort *)Snd.Vh[Bank].p;
  p = &p[(((SND_VH *)p)->Vag_ofs >> 1) + (Vag - 1)];
  return Snd.Vb[Bank].p + *p * 8;
}

long Snd_pitch_up_tbl[12] = {
    0x10000, 0x10f39, 0x11f5a, 0x13070,
    0x1428a, 0x155b9, 0x16a0a, 0x17f91,
    0x19660, 0x1ae8a, 0x1c824, 0x1e343,
};

long Snd_pitch_down_tbl[12] = {
    0x10000, 0xf1a2, 0xe412, 0xd745,
    0xcb30, 0xbfc9, 0xb505, 0xaadc,
    0xa145, 0x9835, 0x8fad, 0x879c,
};

static inline long Snd_note_pitch(long Note) {
  long Pitch;
  long Oct;
  long *pTbl;

  Pitch = 0x1000;
  if (Note >= 0) {
    Oct = Note / 12;
    Pitch <<= Oct;
    pTbl = (long *)Snd_pitch_up_tbl;
    Pitch *= pTbl[Note % 12];
  } else {
    Note *= -1;
    Oct = Note / 12;
    Pitch >>= Oct;
    pTbl = (long *)Snd_pitch_down_tbl;
    Pitch *= pTbl[Note % 12];
  }
  return Pitch >> 16;
}

long Snd_pitch_get(long Note, long Fine) {
  long P0;
  long P1;

  P0 = Snd_note_pitch(Note);
  P1 = Snd_note_pitch(Note + 1);
  P1 -= P0;
  P0 += P1 * Fine / 128;
  return P0;
}

long Snd_se_vol_get(uchar *a, SND_VOICE *pV) {
  SND_WORK *pW;
  long Vol;
  SND_VH *pVh;
  SND_PROG *pProg;
  long MVol;

  pW = &Snd;
  pVh = (SND_VH *)pW->Vh[pV->Bank].p;
  pProg = &((SND_VH *)pW->Vh[pV->Bank].p)->Prog[pV->Prog];
  MVol = pVh->Vol;
  Vol = MVol * (short)pProg->Vol / 127;
  Vol = Vol * (short)a[2] / 127;
  Vol = Vol * pW->Se_vol / 127;
  return Vol;
}

void Snd_pan_vol_set(SND_VOICE *pV, short Vol, ulong Pan) {
  Vol = Vol;
  if (pV->Bank == 0 && pV->Prog == 0 && pV->Tone == 0) {
    DPRINTF("title call pan change\n");
    Pan = 64;
  }
  if (G.Stage_no == 4 && G.Room_no == 8 && G.Cut_no == 8 &&
      pV->Bank == 2 && pV->Prog == 1 && pV->Tone == 1) {
    DPRINTF("death event %d\n", Pan);
    Pan = 64;
  }
  pV->VolR = pV->VolL = Vol;
  if (Pan < 64) {
    pV->VolR = Vol * (short)Pan / 63;
  }
  if (Pan > 64) {
    pV->VolL = Vol * (short)(127 - Pan) / 63;
  }
}

void Snd_note_off(SND_BGM *pTrk, SND_CH *pCh) {
  SND_WORK *pW;
  SND_VH *pVh;
  uchar *p;
  short Vel;
  ulong Mask;

  pW = &Snd;
  pCh->Key = *pTrk->p;
  pTrk->p++;
  Vel = *pTrk->p;
  pTrk->p++;
  pVh = (SND_VH *)pW->Vh[pCh->Seq].p;
  pCh->Velo_vol = pW->Bgm_vol * pVh->Vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * pCh->Cc_vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * pCh->Vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * pW->Master_vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * Vel / 127;
  p = pW->Vh[pCh->Seq].pVag_attr + pCh->Prog * pVh->Tone_max * 32;
  Mask = Snd_tone_ck(p, (uchar *)pCh, pVh->Prog[pCh->Prog].Tones);
  Snd_key_off(pTrk, pCh, Mask);
  pTrk->Time = Snd_delta_time(&pTrk->p);
}

void Snd_key_off(SND_BGM *pBgm, SND_CH *pCh, ulong Mask) {
  uchar v;

  for (pCh->Tone = 0; Mask != 0; Mask >>= 1, pCh->Tone++) {
    if (Mask & 1) {
      v = Snd_voice_search(pBgm->No, pCh->Prog, pCh->Tone, pCh->Key);
      if (v != 0xFF) {
        Snd.Seq_key_off |= 1 << v;
        Snd.Seq_rev_off |= 1 << v;
        pCh->Voice_mask &= (1 << v) ^ 0xFFFFFFFF;
      }
    }
  }
}

void Snd_note_on(SND_BGM *pTrk, SND_CH *pCh) {
  SND_VOICE V;
  SND_WORK *pW;
  SND_VH *pVh;
  SND_VOICE *pV;
  uchar *p;
  long Pan;
  long Vel;
  ulong Mask;
  ulong v;
  short Rev;

  pW = &Snd;
  pCh->Key = *pTrk->p;
  pTrk->p++;
  Vel = *pTrk->p;
  pTrk->p++;
  pVh = (SND_VH *)pW->Vh[pCh->Seq].p;
  pCh->Velo_vol = pW->Bgm_vol * pVh->Vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * pCh->Vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * pW->Master_vol / 127;
  pCh->Velo_vol = pCh->Velo_vol * (short)Vel / 127;
  Rev = pCh->Cc_vol;
  pCh->Velo_vol = pCh->Velo_vol * pCh->Cc_vol / 127;
  p = pW->Vh[pCh->Seq].pVag_attr + pCh->Prog * pVh->Tone_max * 32;
  Mask = Snd_tone_ck(p, (uchar *)pCh, pVh->Prog[pCh->Prog].Tones);
  if (Vel != 0) {
    Pan = pCh->Pan + (pCh->Cc_pan - 64);
    for (pCh->Tone = 0; Mask != 0; Mask >>= 1, pCh->Tone++) {
      if (Mask & 1) {
        p = pW->Vh[pCh->Seq].pVag_attr + pCh->Prog * pVh->Tone_max * 32 + pCh->Tone * 32;
        Snd_pan_vol_set(&V, pCh->Velo_vol * (short)p[2] / 127, p[3] - 64 + Pan);
        V.VolL = V.VolL * V.VolL * 0x2080F >> 17;
        V.VolR = V.VolR * V.VolR * 0x2080F >> 17;
        if (pTrk->Fade) {
          V.VolL = V.VolL * pTrk->Vol / 16383;
          V.VolR = V.VolR * pTrk->Vol / 16383;
        }
        if (V.VolL | V.VolR) {
          v = Snd_voice_get(8, 24);
          if (v != 0xFF) {
            pV = &pW->Voice[v];
            pV->Busy = 1;
            pV->Prog = pCh->Prog;
            pV->Tone = pCh->Tone;
            pV->Note = pCh->Key;
            pV->Bend = pCh->Bend;
            pV->Bank = pCh->Seq;
            pV->Vab_id = pCh->Vab_id;
            pV->Seq = pTrk->No;
            pV->Age = 0;
            if (pW->Mono) {
              if (V.VolR > V.VolL) {
                V.VolL = V.VolR;
              } else {
                V.VolR = V.VolL;
              }
            }
            pV->VolL = pV->Base_volL = V.VolL;
            pV->VolR = pV->Base_volR = V.VolR;
            pV->pSe = p;
            pV->Ch_vol = Rev;
            pV->Pan = Pan;
            if (p[1]) {
              pW->Seq_rev_on |= 1 << v;
            } else {
              pW->Seq_rev_off |= 1 << v;
            }
            pW->Seq_key_on |= 1 << v;
            pW->Seq_key_off |= 1 << v;
            pCh->Voice_mask |= 1 << v;
          }
        }
      }
    }
  } else {
    Snd_key_off(pTrk, pCh, Mask);
  }
  pTrk->Time = Snd_delta_time(&pTrk->p);
}

void Snd_ctrl_change(SND_BGM *pTrk, SND_CH *pCh) {
  SND_VOICE *pV;
  char i;

  switch (*pTrk->p) {
  case 0x00:
    pTrk->p++;
    pCh->Seq = *pTrk->p;
    pTrk->p++;
    break;
  case 0x06:
    pTrk->p++;
    if (pTrk->Nrpn == 0x14) {
      pTrk->Loop_flg = 1;
      pTrk->Loop_cnt = *pTrk->p;
    }
    pTrk->p++;
    break;
  case 0x07:
    pTrk->p++;
    pCh->Cc_vol = *pTrk->p;
    for (i = 8; i < 24; i++) {
      if (pCh->Voice_mask == 0) {
        break;
      }
      if (pCh->Voice_mask & (1 << i)) {
        pV = &Snd.Voice[i];
        if (pV->Busy != 0 && pV->Age != 0) {
          if (pV->Ch_vol != 0) {
            pV->VolL = pV->VolL * pCh->Cc_vol / pV->Ch_vol;
            pV->VolR = pV->VolR * pCh->Cc_vol / pV->Ch_vol;
            if (Snd.Mono != 0) {
              if (pV->VolR > pV->VolL) {
                pV->VolL = pV->VolR;
              } else {
                pV->VolR = pV->VolL;
              }
            }
            pV->Base_volL = pV->VolL;
            pV->Base_volR = pV->VolR;
            pV->Ch_vol = pCh->Cc_vol;
            SpuSetVoiceVolume(i, pV->VolL, pV->VolR);
          } else {
            SpuSetVoiceVolume(i, 0, 0);
          }
        }
      }
    }
    pTrk->p++;
    break;
  case 0x0A:
    pTrk->p++;
    pCh->Cc_pan = *pTrk->p;
    pTrk->p++;
    break;
  case 0x0B:
  case 0x40:
  case 0x5B:
  case 0x62:
    pTrk->p += 2;
    break;
  case 0x63:
    pTrk->p++;
    pTrk->Nrpn = *pTrk->p;
    pTrk->p++;
    if (pTrk->Nrpn == 0x1E) {
      pTrk->Loop_flg = 2;
    }
    break;
  case 0x64:
  case 0x65:
  case 0x79:
    pTrk->p += 2;
    break;
  }
  pTrk->Time = Snd_delta_time(&pTrk->p);
}

void Snd_prog_change(SND_BGM *pTrk, SND_CH *pCh) {
  SND_VH *pVh;

  pVh = (SND_VH *)Snd.Vh[pCh->Seq].p;
  pCh->Prog = *pTrk->p;
  pCh->Vol = pVh->Vol * pVh->Prog[pCh->Prog].Vol / 127;
  pCh->Pan = pVh->Pan + (pVh->Prog[pCh->Prog].Pan - 64);
  pTrk->p++;
  pTrk->Time = Snd_delta_time(&pTrk->p);
}

void Snd_pitch_bend(SND_BGM *pTrk, SND_CH *pCh) {
  long i;
  SND_VOICE *pV;
  SND_VH *pVh;
  uchar *pTone;
  ulong Fine;
  ulong Note;
  ulong Val;
  long Ofs;

  pCh->Bend = *pTrk->p;
  pTrk->p++;
  pCh->Bend |= *pTrk->p << 7;
  pTrk->p++;
  if (pCh->Voice_mask != 0) {
    for (i = 8; i < 24; i++) {
      if (pCh->Voice_mask & (1 << i)) {
        pV = &Snd.Voice[i];
        if (pV->Busy != 0 && pV->Age != 0) {
          pV->Bend = pCh->Bend;
          pVh = (SND_VH *)Snd.Vh[pV->Bank].p;
          pTone = Snd.Vh[pV->Bank].pVag_attr + (pV->Tone + pV->Prog * pVh->Tone_max) * 32;
          Fine = pTone[5];
          Note = pV->Note;
          Val = (Note << 7) | Fine;
          if (pV->Bend > 8192) {
            Ofs = (pV->Bend - 8192) * (pTone[0xD] << 7) / 8191;
            Val += Ofs;
          }
          if (pV->Bend < 8192) {
            Ofs = (8192 - pV->Bend) * (pTone[0xC] << 7) / 8191;
            Val -= Ofs;
          }
          Note = ((Val & 0x3F80) >> 7) - pTone[4];
          Fine = Val & 0x7F;
          SpuSetVoicePitch(i, Snd_pitch_get(Note, Fine));
        }
      }
    }
  }
  pTrk->Time = Snd_delta_time(&pTrk->p);
}

void Snd_meta_event(SND_BGM *pTrk, SND_CH *pCh) {
  SND_WORK *pW = &Snd;
  char i;
  ulong Tempo;

  if (pTrk->Ch_no == 0xF) {
    if (*pTrk->p == 0x51) {
      i = 0;
      Tempo = i;
      while (i++ <= 2) {
        pTrk->p++;
        Tempo |= *pTrk->p << ((3 - i) * 8);
      }
      pTrk->Tick_ns = Tempo * 1000 / pTrk->Resolution;
      pTrk->Tick_ns2 = pTrk->Tick_ns;
      pTrk->p++;
      pTrk->Time = Snd_delta_time(&pTrk->p);
    } else if (*pTrk->p == 0x2F && pTrk->p[1] == 0) {
      if (pTrk->Repeat == 0) {
        if (pTrk->Loop_flg == 2) {
          if (pTrk->Loop_cnt != 0x7F) {
            pTrk->Loop_cnt--;
            if (pTrk->Loop_cnt != 0) {
              pTrk->p = pTrk->pLoop;
            }
          } else {
            pTrk->p = pTrk->pLoop;
          }
          pTrk->Loop_flg = 0;
        } else {
          pTrk->Play = 0;
          pW->Bgm_play &= (1 << pTrk->No) ^ 0xFF;
          pW->Pause_flg &= (1 << pTrk->No) ^ 0xFF;
        }
      } else {
        pTrk->p = pTrk->pTop;
      }
      if (pTrk->Play == 0) {
        pTrk->Time = 1;
      } else {
        pTrk->Time = 0;
      }
    }
  }
}

void Snd_event_non(SND_BGM *pTrk) {
  pTrk->Time = 1;
}

ulong Snd_delta_time(uchar **pp) {
  ulong Val;
  ulong c;
  ulong i;

  Val = 0;
  i = 4;
  while (i-- != 0) {
    Val <<= 7;
    c = **pp;
    (*pp)++;
    Val |= c & 0x7f;
    if (!(c & 0x80)) {
      break;
    }
  }
  return Val;
}

ulong Snd_tone_ck(uchar *p, uchar *q, uchar Num) {
  ulong Mask;
  ulong i;

  Mask = 0;
  for (i = 0; i < Num; i++) {
    if (p[6] <= q[12] && p[7] >= q[12]) {
      Mask |= 1 << i;
    }
    p += 0x20;
  }
  return Mask;
}

long Snd_voice_get(long Start, ulong End) {
  uchar Stat[24];
  char i;
  SND_VOICE *pV;
  ulong Min;
  char No;

  SpuGetKeyStatusRange(Start, End - 1, (char *)Stat);
  pV = &Snd.Voice[Start];
  for (i = Start; i < End; pV++, i++) {
    if (Stat[i] == 0 && pV->Busy == 0) {
      return i;
    }
  }
  pV = &Snd.Voice[Start];
  Min = 1;
  No = -1;
  for (i = Start; i < End; pV++, i++) {
    if (Stat[i] == 3) {
      return i;
    }
    if (Min <= pV->Age) {
      Min = pV->Age;
      No = i;
    }
  }
  return No;
}

ulong Snd_voice_search(ulong Seq, ulong Prog, ulong Tone, ulong Note) {
  SND_VOICE *pV;
  ulong i;

  pV = &Snd.Voice[8];
  for (i = 8; i < 24; i++) {
    if (pV->Prog == Prog && pV->Tone == Tone && pV->Note == Note && pV->Busy && Seq == pV->Seq) {
      pV->Busy = 0;
      return i;
    }
    pV++;
  }
  return 0xff;
}

void (*Snd_event_tbl[8])() = {Snd_note_off, Snd_note_on, Snd_event_non, Snd_ctrl_change,
                              Snd_prog_change, Snd_event_non, Snd_pitch_bend, Snd_meta_event};

void Snd_bgm_play(ulong Ch, uchar *pData, ulong Bank, long Arg) {
  SND_WORK *pW;
  SND_BGM *pB;
  SND_CH *pCh;
  SND_VOICE *pV;
  uchar *pHead;
  ulong Tempo;
  ulong i;
  long Sub;
  long Vol;

  pW = &Snd;
  pB = &pW->Bgm[Ch];
  pB->Repeat = Arg;
  pB->Vab_id = pB->Bank = Bank;
  pHead = pData;
  pHead = pHead;
  pV = &pW->Voice[8];
  pB->p = pB->pTop = pData + 12;
  Tempo = ((ulong *)pHead)[1];
  pB->Resolution = *(ushort *)(pHead + 8);
  pB->Tick_ns = Tempo * 1000 / pB->Resolution;
  pB->Tick_ns2 = pB->Tick_ns;
  pB->Time = 0;
  for (pCh = pB->Ch, i = 0; i < 16; pCh++, pV++, i++) {
    pCh->Cc_vol = 127;
    pCh->Cc_pan = 64;
    pCh->Bend = 8192;
    pCh->Voice_mask = 0;
    pCh->Vab_id = pCh->Seq = Bank;
    if (!pV->Busy) {
      pV->Bend = 8192;
    }
  }
  pB->Fade = 0;
  pB->Step = 0;
  pB->Vol = 0;
  pW->Bgm_play |= 1 << pB->No;
  pW->Pause_flg &= (1 << Ch) ^ 0xFF;
  pB->Play = 1;
  pB->Stop = 0;
  DPRINTF("!!!!!!!!!!!!!! play bgm !! %d %x %d %d !!!!!!!!!!!!!!!!!!\n", Ch, pData, Bank, Arg);
  DPRINTF("Stage : %d Room : %x Cut : %d\n", G.Stage_no, G.Room_no, G.Cut_no);
  Misc_BgmSetPosition(pB->No, -1, 0);
  Sub = -1;
  Vol = -1;
  if (G.Stage_no == 1 && G.Room_no == 7 && G.Cut_no == 8 && Snd.Snd_seq_data[0].file_id == 0x13) {
    DPRINTF("207 carlos chaser event\n");
    Vol = 16129;
    ((SND_VH *)pW->Vh[5].p)->Prog[0].Vol = 127;
  }
  if (G.Stage_no == 3 && G.Room_no == 0x15) {
    DPRINTF("415 boss battle.\n");
    Sub = 1;
    Vol = 7225;
    ((uchar *)&ssw)[0x1A07] = 0;
  }
  if (G.Stage_no == 4 && G.Room_no == 10 && G.Cut_no == 0 && Bank == 6 && Ch == 1 &&
      Snd.Snd_seq_data[1].file_id == 0x15) {
    Sub = 0;
    Vol = 4900;
    ((uchar *)&ssw)[0x1A57] = 0;
    ((SND_VH *)pW->Vh[6].p)->Prog[0].Vol = 70;
  }
  if (Bank == 5 && Ch == 0 && Snd.Snd_seq_data[0].file_id == 0x2C) {
    Sub = 1;
    Vol = 16129;
    if (*(short *)((uchar *)&ssw + 0x19EC) == 0) {
      DPRINTF("fade out???\n");
      Misc_BgmSetVol(pB->No, 0, 16129);
    }
  }
  if (G.Stage_no == 1 && G.Room_no == 0x12 && Snd.Snd_seq_data[1].file_id == 0) {
    DPRINTF("212:water room\n");
    ((uchar *)&ssw)[0x19DF] = 0;
    Vol = 6400;
    Misc_BgmSetVol(pB->No, 0, Vol);
  }
  if (G.Stage_no == 1 && G.Room_no == 0x12) {
    if (Flg_ck(G.Scenario_flg, SCE_CHASE_20F) || Flg_ck(G.Scenario_flg, SCE_CHASE_211)) {
      DPRINTF("212:water room ... 20f chaser event only!\n");
      if (Flg_ck(G.Enemy_flg, 0x7A) || Flg_ck(G.Enemy_flg, 0x27)) {
        DPRINTF("chaser off\n");
        Misc_BgmSetVol(pB->No, 0, 6400);
        Misc_BgmSetVol(pB->No, 1, 0);
      } else if (Flg_ck(G.Scenario_flg, 0xE)) {
        if (Cd.Sub_read == 0xFF) {
          DPRINTF("hide under %d\n", Bank);
          Misc_BgmSetVol(0, 0, 6400);
          Misc_BgmSetVol(0, 1, 0);
        }
        if (pB->No == 6) {
          Misc_BgmSetVol(pB->No, 0, 6400);
          Misc_BgmSetVol(pB->No, 1, 6400);
        }
      } else {
        DPRINTF("Chaser remove\n");
        Misc_BgmSetVol(pB->No, 0, 6400);
        Misc_BgmSetVol(pB->No, 1, 0);
      }
    }
  }
  Misc_BgmSetVol(pB->No, Sub, Vol);
  if (G.Stage_no == 3 && Bank == 5 && (G.Room_no == 0xE || G.Room_no == 0xF) && Flg_ck(G.Enemy_flg2, 0x52)) {
    DPRINTF("40e:after rain\n");
    ((uchar *)&ssw)[0x1A07] = 0;
    Misc_BgmSetVol(pB->No, 1, 7225);
  }
  if (G.Stage_no == 3 && G.Room_no == 0xF && G.Cut_no == 9 && Flg_ck(G.Enemy_flg2, 0x52)) {
    DPRINTF("510->40f\n");
    Misc_BgmSetVol(0, 1, 7225);
  }
  Sub = -1;
  if (G.Stage_no == 1 && G.Room_no == 0xC) {
    Sub = 0;
  }
  if (G.Stage_no == 1 && G.Room_no == 0x15 && Bank == 5) {
    Sub = 1;
  }
  if (G.Stage_no == 4 && G.Room_no == 8 && G.Cut_no == 6 && Bank == 6 && Ch == 2) {
    Sub = 1;
  }
  Misc_BgmPlay(Ch, Sub);
}

void Snd_bgm_stop(short No) {
  SND_WORK *pW = &Snd;

  if (Snd.Bgm[No].Play) {
    pW->Bgm[No].Stop = 1;
    pW->Bgm[No].Fade = 0;
  }
  Misc_BgmPause(No);
}

void Snd_bgm_stop_all(void) {
  short i;
  SND_WORK *pW;

  for (i = 0; i < 3; i++) {
    pW = &Snd;
    if (Snd.Bgm[i].Play) {
      pW->Bgm[i].Stop = 1;
      pW->Bgm[i].Fade = 0;
    }
    Misc_BgmPause(i);
  }
}

void Snd_bgm_pause(long No) {
  SND_WORK *pW;
  uchar i;
  uchar j;
  ulong Mask;
  uchar Flg;
  SpuVoiceAttr Attr;

  pW = &Snd;
  Mask = 0;
  DPRINTF("--- Snd_bgm_pause ---\n");
  DPRINTF("before : %x\n", pW->Pause_flg);
  pW->Pause_flg &= ~(1 << No);
  if (pW->Bgm[No].Play) {
    pW->Pause_flg |= 1 << No;
    DPRINTF("after : %x\n", pW->Pause_flg);
    pW->Bgm[No].Play = 0;
    for (i = 0; i < 16; i++) {
      if (pW->Bgm[No].Ch[i].Voice_mask) {
        for (j = 8; j < 24; j++) {
          if (pW->Bgm[No].Ch[i].Voice_mask & (1 << j)) {
            Mask |= 1 << j;
          }
        }
      }
    }
    Flg = 0;
    Attr.mask = 3;
    Attr.voice = Mask;
    Attr.volume.left = 0;
    Attr.volume.right = 0;
    SpuSetVoiceAttr(&Attr);
    Misc_BgmPause(No);
  }
  DPRINTF("pause_flg : %x\n");
}

void Snd_bgm_restart(ulong No) {
  long i;
  SND_WORK *pW;
  long n;

  pW = &Snd;
  DPRINTF("Snd_bgm_restart %d %x %d:%x\n", No, G.Stage_no, G.Room_no, G.Cut_no);
  if (G.Stage_no == 4 && G.Room_no == 2 && G.Cut_no == 6 && No == 1) {
    if (Flg_ck(G.Scenario_flg, 0xD7) == 0) {
      DPRINTF("502 no restart sub0 bgm\n");
      return;
    }
    play_sbb(1);
    Snd.Bgm[2].Play = 1;
    return;
  }
  if (pW->Pause_flg & (1 << No)) {
    pW->Bgm[No].Play = 1;
    i = 0;
    n = 3;
    if (G.Stage_no == 1 && G.Room_no == 0x15 && No == 0) {
      i = 1;
      n = 2;
    }
    for (; i < n; i++) {
      Misc_BgmPlay(No, i);
    }
  } else {
    DPRINTF("no restart type\n");
  }
}

void Snd_se_enem(ulong Id, void *pEm) {
  long Pos[3];

  Pos[0] = ((ENEMY_WORK *)pEm)->Pos_x;
  Pos[1] = ((ENEMY_WORK *)pEm)->Pos_y;
  Pos[2] = ((ENEMY_WORK *)pEm)->Pos_z;
  if (((ENEMY_WORK *)pEm)->Se_type == Cd.pSed[3]) {
    Id += 0x10;
  }
  Snd_se_stad(Id | 0x10300, (SND_POS *)Pos, 0, 0);
}

void Snd_se_walk(ulong Foot, ulong Parts, ENEMY_WORK *pEm);
ulong Floor_check(long X, long Z, ulong Type);
void Snd_bgm_ck(void);
void Snd_bgm_fade_wait(void);
void Snd_bgm_play_ck(void);
long Snd_bank_load(ulong Type, ulong No, ulong *pBuf, uchar *pData);
void Snd_bgm_load(ulong Ch);
void Snd_room_vb_load(void);
void Snd_seq_adrs_set(ulong Ch, ulong No, uchar *pBuf);
void Snd_vh_set(long Type, ulong *p);
void Snd_vb_trans(ulong Type, ulong Size, uchar *pSrc);
void Snd_emse_trans(void);

void Snd_se_walk(ulong Foot, ulong Parts, ENEMY_WORK *pEm) {
  long Pos[3];
  SVECTOR Ofs;
  SVECTOR Rot;
  ushort Kind;
  PARTS_W *pP;

  pP = &pEm->pSin_parts_ptr[Parts];
  Kind = (uchar)Floor_check(pP->Workm.t[0], pP->Workm.t[2], pEm->nFloor);
  Kind &= 0x7F;
  DPRINTF("floor_data : %d\n", Kind);
  if (pEm->Water) {
    if (pEm->Water == 1) {
      Kind = 0x17;
      Ofs.vx = 0;
      Ofs.vy = 0;
      Ofs.vz = 0;
      Rot.vx = ANG_90;
      Rot.vy = 0;
      Rot.vz = 0;
      Esp_call(0xE, (ushort)PL->Cdir_y | 0x10000000, &pP->Workm, &Ofs, &Rot);
    } else {
      Kind = 0x1A;
      pP--;
      Ofs.vy = pEm->Water - pP->Workm.t[1];
      if (Parts < 0xC) {
        Ofs.vz = -160;
      } else {
        Ofs.vz = 160;
      }
      if (pEm->Id == 0xF) {
        if (Ofs.vy < 500 && pEm->Id < 0x10) {
          if (Foot == 0) {
            Rumble_ramp(1, 130, 100, 0);
            Rumble_ramp(9, 85, 10, 1);
          }
          if (Foot == 1) {
            Rumble_ramp(3, 50, 100, 0);
            Rumble_ramp(5, 85, 0, 3);
          }
        }
        Ofs.vy += 100;
        if (Foot == 0) {
          Ofs.vx = -100;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_180) | 0xE000000, &pP->Workm, &Ofs, 0);
          Ofs.vx = 0;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_90) | 0xC000000, &pP->Workm, &Ofs, 0);
          Esp_call(0x61C, (ushort)(PL->Cdir_y + ANG_90) | 0xC000000, &pP->Workm, &Ofs, 0);
        }
        if (Foot == 1) {
          Ofs.vx = -300;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_180) | 0x15000000, &pP->Workm, &Ofs, 0);
          Ofs.vx = 0;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_90) | 0x10000000, &pP->Workm, &Ofs, 0);
          Esp_call(0x61C, (ushort)(PL->Cdir_y + ANG_90) | 0x10000000, &pP->Workm, &Ofs, 0);
        }
      } else {
        if (Ofs.vy < 1200 && pEm->Id < 0x10) {
          if (Foot == 0) {
            Rumble_ramp(1, 130, 100, 0);
            Rumble_ramp(9, 85, 10, 1);
          }
          if (Foot == 1) {
            Rumble_ramp(3, 50, 100, 0);
            Rumble_ramp(5, 85, 10, 3);
          }
        }
        if (Foot == 0) {
          Ofs.vx = -200;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_180) | 0xE000000, &pP->Workm, &Ofs, 0);
          Ofs.vx = 0;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_90) | 0xC000000, &pP->Workm, &Ofs, 0);
          Esp_call(0x61C, (ushort)(PL->Cdir_y + ANG_90) | 0xC000000, &pP->Workm, &Ofs, 0);
        }
        if (Foot == 1) {
          Ofs.vx = -600;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_180) | 0x17000000, &pP->Workm, &Ofs, 0);
          Ofs.vx = 0;
          Esp_call(0x61C, (ushort)(PL->Cdir_y - ANG_90) | 0x14000000, &pP->Workm, &Ofs, 0);
          Esp_call(0x61C, (ushort)(PL->Cdir_y + ANG_90) | 0x14000000, &pP->Workm, &Ofs, 0);
        }
      }
    }
  }
  if (pEm->Step_se_flg) {
    Foot = 0x2D;
  } else {
    Foot += Kind;
  }
  Pos[0] = pP->Workm.t[0];
  Pos[1] = pP->Workm.t[1];
  Pos[2] = pP->Workm.t[2];
  if (pEm == G.pEnemy[0]) {
    Snd_se_stad(Foot | 0x10200, (SND_POS *)Pos, 0, 0);
  } else {
    Snd_se_stad(Foot | 0x10200, (SND_POS *)Pos, -10, -2);
  }
}

ulong Floor_check(long X, long Z, ulong Type) {
  short *p;
  ulong n;
  ulong Attr;
  struct {
    long x, y, z;
    uchar padC[0x10];
  } Pos;

  DEBUG_PRINT("", X, Z, Type);

  p = *(short **)((uchar *)G.pRoom + 0x34);
  n = *p++;
  p += n * 6;
  Pos.x = X;
  Pos.z = Z;
  while (n-- != 0) {
    p -= 6;
    if (G.Stage_no == 2 && G.Room_no == 11) {
      Attr = (short)Get_le16(p + 5);
    } else {
      Attr = p[5];
    }
    if (!(Attr & 0x100) && Type == (Attr & 0x7F) && Hit_ck_box((long *)&Pos, (HIT_BOX *)p)) {
      return (uchar)p[4];
    }
  }
  return 0x1D;
}

void Snd_bgm_ck(void) {
  SND_WORK *pW;
  XA_WORK *pX;
  short St;
  ushort No;
  uchar Flg;

  pW = &Snd;
  pX = &Cd;
  Flg = 0;
  St = G.Stage_no;
  if (St >= 5) {
    St -= 5;
  }
  No = G.Bgm_tbl[nroom[St] + G.Room_no];
  pW->Fade_mask = 0xFF;
  pW->Fade_vol = 15360;
  pW->Fade_step = 1024;
  DPRINTF("--- Snd_bgm_check ---\n");
  DPRINTF("bgm_no %x %d %x %d\n", No, G.Stage_no, G.Room_no, G.Cut_no, Flg);
  if (G.Stage_no == 3 && G.Room_no == 0xE && G.Cut_no == 0) {
    pW->Bgm[1].Play = pW->Bgm[2].Play = 0;
  }
  if (G.Stage_no == 4 && G.Room_no == 0xC && G.Cut_no == 0) {
    pW->Bgm[1].Play = pW->Bgm[2].Play = 0;
  }
  if ((No >> 8) != 0xFF) {
    pW->Bgm_on_flg = No >> 15;
    DPRINTF("main bgm flag : %x %x\n", No >> 15);
  }
  if ((No & 0xFF) != 0xFF) {
    pW->Bgm_on_flg |= (No >> 5) & 6;
    DPRINTF("sub bgm flag : %x %x\n", (No >> 5) & 6);
  }
  pX->Main_read = (No >> 8) & 0x3F;
  DPRINTF("MAIN BGM:Bgm_on_flg %x Snd_seq_data %d Cd %d\n");
  if (!(pW->Bgm_on_flg & 1) && pW->Snd_seq_data[0].file_id == pX->Main_read || pW->Snd_seq_data[0].file_id != pX->Main_read) {
    if (pW->Bgm[0].Play != 0 && pW->Bgm[0].Stop == 0) {
      if (pW->Bgm[0].Fade != 2) {
        DPRINTF("set main bgm fade out\n");
        pW->Bgm[0].Fade = 2;
        pW->Bgm[0].Vol = 16128;
      }
      pW->Bgm[0].Step = 256;
    }
  } else if (pW->Bgm[0].Play != 0) {
    pW->Bgm_on_flg &= 6;
  }
  if (pX->Main_read == 0x3F) {
    pX->Main_read = 0xFF;
    pW->Snd_seq_data[0].file_id = 0xFF;
  }
  pX->Sub_read = No & 0x3F;
  DPRINTF("SUB BGM:Bgm_on_flg %x Snd_seq_data %d Cd %d\n");
  if (!(pW->Bgm_on_flg & 2) && pW->Snd_seq_data[1].file_id == pX->Sub_read || pW->Snd_seq_data[1].file_id != pX->Sub_read) {
    if (pW->Bgm[1].Play != 0 && pW->Bgm[1].Stop == 0) {
      if (pW->Bgm[1].Fade != 2) {
        pW->Bgm[1].Fade = 2;
        pW->Bgm[1].Vol = 16128;
      }
      pW->Bgm[1].Step = 256;
    }
  } else if (pW->Bgm[1].Play != 0) {
    pW->Bgm_on_flg &= 5;
  }
  if (!(pW->Bgm_on_flg & 4) && pW->Snd_seq_data[1].file_id == pX->Sub_read || pW->Snd_seq_data[1].file_id != pX->Sub_read) {
    if (pW->Bgm[2].Play != 0 && pW->Bgm[2].Stop == 0) {
      if (pW->Bgm[2].Fade != 2) {
        pW->Bgm[2].Fade = 2;
        pW->Bgm[2].Vol = 16128;
      }
      pW->Bgm[2].Step = 256;
    }
  } else if (pW->Bgm[2].Play != 0) {
    pW->Bgm_on_flg &= 3;
  }
  if (pX->Sub_read == 0x3F) {
    pX->Sub_read = 0xFF;
    pW->Snd_seq_data[1].file_id = 0xFF;
    pW->Snd_seq_data[2].file_id = 0xFF;
  }
  DPRINTF("flag : %x\n");
}

void Snd_bgm_fade_wait(void) {
  SND_WORK *pW = &Snd;
  uchar i = 0;
  volatile uchar Busy;

  do {
    Busy = pW->Bgm[0].Fade + pW->Bgm[1].Fade + pW->Bgm[2].Fade + pW->Fade_mask;
    if (i++ >= 0x80) {
      break;
    }
    Task_sleep(1);
  } while (Busy);
}

void Snd_bgm_play_ck(void) {
  SND_WORK *pW;
  uchar i;
  XA_WORK *pX;
  short St;
  ushort No;

  pW = &Snd;
  pX = &Cd;
  St = G.Stage_no;
  if (St >= 5) {
    St -= 5;
  }
  No = G.Bgm_tbl[nroom[St] + G.Room_no];
  DPRINTF("--- Snd_bgm_check - %x ---\n", No);
  DPRINTF("fade wait %d\n");
  DPRINTF("%d %x %d\n", G.Stage_no, G.Room_no, G.Cut_no);
  DPRINTF("stop flag : %x on flag : %x\n");
  if (G.Stage_no == 3 && G.Room_no == 0xC && G.Cut_no == 4) {
    pW->Bgm_on_flg |= 1;
  }
  if (G.Stage_no == 5 && G.Room_no == 0x23) {
    DPRINTF("mercenaries only\n");
    *(short *)((uchar *)&ssw + 0x1A64) = 0;
  }
  if (G.Stage_no == 5 && G.Room_no == 0x23 && G.Cut_no == 0x10) {
    DPRINTF("macro6/7?\n");
    Misc_BgmSetVol(1, 0, 0);
  }
  if (G.Stage_no == 0 && G.Room_no == 0xE && Snd.Snd_seq_data[0].file_id == 0x26) {
    Misc_BgmSetVol(0, 1, 0);
  }
  for (i = 0; i < 3; i++) {
    DPRINTF("flag check before : %x\n");
    if (pW->Bgm_stop_flg & (1 << i)) {
      pW->Bgm_on_flg &= (1 << i) ^ 7;
    }
    pW->Bgm_stop_flg &= (1 << i) ^ 0xFF;
    DPRINTF("flag check after : %x\n");
  }
  if (pW->Bgm_on_flg == 0) {
    return;
  }
  if ((pW->Bgm_on_flg & 1) && pX->Main_read != 0xFF) {
    DPRINTF("sub0 %d %d\n");
    Snd_se_stad(0x500, 0, 0, 0);
  }
  if (pX->Sub_read != 0xFF) {
    if ((pW->Bgm_on_flg & 2) && pW->Bgm[1].Play == 0) {
      DPRINTF("o? flg %x play %x\n");
      Snd_se_stad(0x600, 0, 0, 0);
    }
    if ((pW->Bgm_on_flg & 4) && pW->Bgm[2].Play == 0) {
      DPRINTF("sub1 %d %d\n");
      Snd_se_stad(0x700, 0, 0, 0);
    }
  }
  pW = pW = pW;
  pW->Bgm_on_flg = 0;
}

long Snd_bank_load(ulong Type, ulong No, ulong *pBuf, uchar *pData) {
  long SndSetLoadNo(ulong Type, uchar No);
  SND_EXT Ext = {"C_00", "A_00", "R_000", "E_00"};
  SND_NAME Path = {"bio19/sound/vah/"};
  char *pName;
  ulong Len;
  ulong Size;
  uchar d;
  char n;
  ulong *p;
  ulong *q;
  long Ret;

  DPRINTF("-- Snd_se_load - start --\n");
  if (Type == 1 && No == 0) {
    DPRINTF("no! arms no is 1--- ?\n");
    return 0;
  }
  p = pBuf;
  q = p;
  for (n = Snd_edt_num_tbl[Type]; n > 0; n--) {
    *q++ = 0xFFFFFFFF;
  }
  *(ulong *)((uchar *)&ssw + Type * 4 + 0x1DB4) = No;
  strcat(Path.s, Ext.s[Type]);
  Len = strlen(Path.s);
  DPRINTF("create file name se type : %x no : %x\n", Type, No, Len);
  if (Type == 2) {
    d = No & 0xF;
    if (d > 9) {
      Path.s[0x14] = d + 0x57;
    } else {
      Path.s[0x14] += d;
    }
    d = (No & 0xF0) >> 4;
    if (d > 9) {
      Path.s[0x13] = d + 0x57;
    } else {
      Path.s[0x13] += d;
    }
    Path.s[0x12] += (No & 0xF00) >> 8;
  } else {
    d = No & 0xF;
    if (d > 9) {
      Path.s[0x13] = d + 0x57;
    } else {
      Path.s[0x13] += d;
    }
    d = (No & 0xF0) >> 4;
    if (d > 9) {
      Path.s[0x12] = d + 0x57;
    } else {
      Path.s[0x12] += d;
    }
  }
  strcat(Path.s, ".vh");
  pName = Path.s;
  DPRINTF("VAH FILE NAME %s\n", pName);
  DPRINTF("\202\273\202\361\202\310\202r\202d\202\315\202\310\202\242\202\313\202\361\201I\n");
  SndSetLoadNo(Type, No);
  if ((Ret = File_load_prio(pName, p)) == 0) {
    return 0;
  }
  Snd_vh_set(Type, pBuf);
  pData = SndLoadData(Type, (uchar)No, &Size);
  if (Type == SND_LOAD_ROOM || Type == SND_LOAD_ENEMY) {
    pData = SndSyncLoadData(&Size);
  }
  if (pData != 0) {
    Snd_vb_trans(Type, Size, pData);
  }
  if (Ret < 0) {
    return 0;
  }
  return Ret;
}

void Snd_bgm_load(ulong Ch) {
  uchar *Buf[2] = {Bgm_main_buf, Bgm_sub_buf};
  char *Ext[2] = {"main00", "sub_00"};
  SND_WORK *pW = &Snd;
  SND_NAME Path = {"bio19/SOUND/bgm/"};
  ushort No;
  long Ret;
  char d;
  uchar *pVb;
  long Len;
  long Size;
  char *pName;
  short St;

  pVb = Snd_vb_buf;
  St = G.Stage_no;
  if (St >= 5) {
    St -= 5;
  }
  No = G.Bgm_tbl[nroom[St] + G.Room_no];
  DPRINTF("no : %x Stage : %d Room : %d\n", No, G.Stage_no, G.Room_no);
  DPRINTF("BGM_TBL : %x\n", G.Bgm_tbl[nroom[St] + G.Room_no]);
  if (Ch == 0) {
    No = No >> 8;
    Snd.Bgm[0].Play = Snd.Bgm[0].Stop = 0;
  } else {
    No = No & 0xFF;
    Snd.Bgm[1].Play = Snd.Bgm[2].Play = 0;
    Snd.Bgm[1].Stop = Snd.Bgm[2].Stop = 0;
  }
  if (No == 0xFF) {
    pW->Snd_seq_data[Ch].file_id = 0;
    pW->Snd_seq_data[Ch].unk1 = 0;
    return;
  }
  No = No & 0x3F;
  strcat(Path.s, Ext[Ch]);
  Len = Len = strlen(Path.s);
  Path.s[0x14] += (No & 0xF0) >> 4;
  d = No & 0xF;
  if (d > 9) {
    Path.s[0x15] = d + 0x57;
  } else {
    Path.s[0x15] += d;
  }
  strcat(Path.s, ".bgm");
  pName = Path.s;
  Ret = File_load_prio(pName, Buf[Ch]);
  DPRINTF("no : %x\n", Ret);
  Snd_seq_adrs_set(Ch, No, Buf[Ch]);
  strcpy(pName + Len, ".vb");
  Size = File_load_prio(pName, pVb);
  if (Size == -1) {
    DPRINTF("\202\273\202\361\202\310\202a\202f\202l\202\315\202\313\201[\202\346\201I\n");
    return;
  }
  DPRINTF("=== BGM REQUEST NO %d ===\n", No);
  Snd_vb_trans(Ch + 5, Size, pVb);
  Misc_BgmFileRead(pName, Ch);
}

void Snd_room_vb_load(void) {
  ulong Size;
  uchar n;
  ulong *p;
  SND_WORK *pW = &Snd;
  uchar *pBuf;

  p = *(ulong **)((uchar *)G.pRoom + 8);
  if (p == 0) {
    pW->Vb[2].Id = -1;
    return;
  }
  Cd.pSed = (uchar *)p;
  pW->Reverb_lv = *((uchar *)G.pRoom + 6) << 2;
  while (*p != 0xFFFFFFFF) {
    p++;
  }
  p++;
  Snd_vh_set(SND_LOAD_ROOM, p);
  if (*(ulong *)((uchar *)G.pRoom + 8) != 0) {
    G.pFree_work = (uchar *)(((ulong)pW->Vh[2].p + ((SND_VH *)pW->Vh[2].p)->Vh_size + 3) & ~3);
  }
  {
    SND_PATH Path = {"bio19/data/sound/r_000.vb"};

    Path.s[0x13] += G.Stage_no + 1;
    Path.s[0x14] += (G.Room_no & 0xF0) >> 4;
    n = G.Room_no & 0xF;
    if (n > 9) {
      Path.s[0x15] = n + 0x57;
    } else {
      Path.s[0x15] += n;
    }
    p += 0x30;
    Size = *p;
    DPRINTF("STAGE : %d ROOM : %x\n", G.Stage_no, G.Room_no);
    SndLoadData(SND_LOAD_ROOM, ((G.Stage_no + 1) << 8) + G.Room_no, &Size);
    pBuf = SndSyncLoadData(&Size);
    if (pBuf != 0) {
      Snd_vb_trans(2, Size, pBuf);
    }
  }
}

#define SND_SWAP32(x) (((x) & 0xFF) << 24 | (((x) & 0xFF00) << 8 | (((x) & 0xFF000000) >> 24 | ((x) & 0xFF0000) >> 8)))
#define SND_SWAP16(x) (((x) & 0xFF) << 8 | ((x) & 0xFF00U) >> 8)

void Snd_seq_adrs_set(ulong Ch, ulong No, uchar *pBuf) {
  SND_WORK *pW;
  ulong *p;
  ulong Vh;
  uchar *q;

  pW = &Snd;
  p = (ulong *)pBuf;
  Vh = Ch + 5;
  DPRINTF("--- Snd_seq_adrs_set - %d %d ---\n", Ch, No);
  pW->Snd_seq_data[Ch].file_id = No;
  pW->Snd_seq_data[Ch].unk1 = 0;
  pW->Snd_seq_data[Ch].p = (uchar *)p;
  if (Ch != 0) {
    pBuf += Swap32(*p);
    p = (ulong *)pBuf;
    pW->Snd_seq_data[Ch + 1].file_id = No;
    pW->Snd_seq_data[Ch + 1].unk1 = 0;
    pW->Snd_seq_data[Ch + 1].p = pBuf;
  }
  pW->Vh[Vh].p = pBuf + Swap32(*p);
  ((SND_VH *)pW->Vh[Vh].p)->Vb_size = SND_SWAP32(((SND_VH *)pW->Vh[Vh].p)->Vb_size);
  ((SND_VH *)pW->Vh[Vh].p)->Vh_size = SND_SWAP32(((SND_VH *)pW->Vh[Vh].p)->Vh_size);
  ((SND_VH *)pW->Vh[Vh].p)->Vag_ofs = SND_SWAP32(((SND_VH *)pW->Vh[Vh].p)->Vag_ofs);
  ((SND_VH *)pW->Vh[Vh].p)->Tone_max = SND_SWAP32(((SND_VH *)pW->Vh[Vh].p)->Tone_max);
  ((SND_VH *)pW->Vh[Vh].p)->Ps = SND_SWAP16(((SND_VH *)pW->Vh[Vh].p)->Ps);
  ((SND_VH *)pW->Vh[Vh].p)->Ts = SND_SWAP16(((SND_VH *)pW->Vh[Vh].p)->Ts);
  ((SND_VH *)pW->Vh[Vh].p)->Vs = SND_SWAP16(((SND_VH *)pW->Vh[Vh].p)->Vs);
  q = pW->Vh[Vh].p + 0x20;
  pW->Vh[Vh].pVag_attr = (uchar *)(q + ((SND_VH *)pW->Vh[Vh].p)->Ps * 16);
}

static inline SND_WORK *Snd_work_get(void) {
  return &Snd;
}

void Snd_vh_set(long Type, ulong *p) {
  SND_WORK *pW;
  uchar *q;

  pW = Snd_work_get();
  DPRINTF("vh set type %d %x %02x %02x %02x %02x\n", Type, p, ((uchar *)p)[0], ((uchar *)p)[1], ((uchar *)p)[2], ((uchar *)p)[3]);
  pW->pEdt[Type] = p;
  pW->Vh[Type].p = (uchar *)(pW->pEdt[Type] + Snd_edt_num_tbl[Type]);
  ((SND_VH *)pW->Vh[Type].p)->Vb_size = SND_SWAP32(((SND_VH *)pW->Vh[Type].p)->Vb_size);
  ((SND_VH *)pW->Vh[Type].p)->Vh_size = SND_SWAP32(((SND_VH *)pW->Vh[Type].p)->Vh_size);
  ((SND_VH *)pW->Vh[Type].p)->Vag_ofs = SND_SWAP32(((SND_VH *)pW->Vh[Type].p)->Vag_ofs);
  ((SND_VH *)pW->Vh[Type].p)->Tone_max = SND_SWAP32(((SND_VH *)pW->Vh[Type].p)->Tone_max);
  ((SND_VH *)pW->Vh[Type].p)->Ps = SND_SWAP16(((SND_VH *)pW->Vh[Type].p)->Ps);
  ((SND_VH *)pW->Vh[Type].p)->Ts = SND_SWAP16(((SND_VH *)pW->Vh[Type].p)->Ts);
  ((SND_VH *)pW->Vh[Type].p)->Vs = SND_SWAP16(((SND_VH *)pW->Vh[Type].p)->Vs);
  q = pW->Vh[Type].p + 0x20;
  pW->Vh[Type].pVag_attr = (uchar *)(q + ((SND_VH *)pW->Vh[Type].p)->Ps * 16);
  DPRINTF("pVag_attr : %x %x + %x\n", q, pW->Vh[Type].pVag_attr, ((SND_VH *)pW->Vh[Type].p)->Tone_max);
}

void Snd_vb_trans(ulong Type, ulong Size, uchar *pSrc) {
  long SpuWrite();
  long SpuIsTransferCompleted();
  SND_WORK *pW;

  pW = &Snd;
  Size = (Size + 0x3F) & ~0x3F;
  pW->Vb[Type].Id = Type;
  pW->Vb[Type].Size = Size >> 6;
  DPRINTF("vab_id : %d size : %d\n", pW->Vb[Type].Id, pW->Vb[Type].Size);
  if (Type < 5) {
    if (Type != 3) {
      DPRINTF("addr : %x\n", Snd_vb_addr_tbl[Type]);
      pW->Vb[Type].p = Snd_vb_addr_tbl[Type];
    } else {
      pW->Vb[Type].p = Spu_ram + 0x3DC50 - Size;
    }
  } else if (Type - 5 == 0) {
    pW->Vb[Type].p = Snd_vb_addr_tbl[Type];
  } else {
    pW->Vb[Type].p = Spu_ram + 0x7B7C0 - Size;
  }
  SpuSetTransferMode(0);
  SpuSetTransferStartAddr(pW->Vb[Type].p);
  SpuWrite(pSrc, Size);
  while (SpuIsTransferCompleted(0) == 0) {
    Task_sleep(1);
  }
}

void Snd_emse_trans(void) {
  uchar Ids[2];
  uchar i;
  uchar Flg;
  uchar Sel;
  uchar *pFound;

  DPRINTF("--- Snd_emse_trans - %d ---\n", G.pOt0);
  if (G.Em_cnt) {
    pFound = 0;
    Ids[0] = Ids[1] = Flg = Sel = 0;
    if (G.pEnemy[1]->Be_flg && G.pEnemy[1]->Se_type) {
      Ids[0] = G.pEnemy[1]->Se_type;
      Flg = 1;
    }
    for (i = 2; &G.pEnemy[i] != G.pEnemy_end; i++) {
      if (G.pEnemy[i]->Se_type != Ids[0] && G.pEnemy[i]->Be_flg) {
        Ids[Flg] = G.pEnemy[i]->Se_type;
        if (Flg) {
          break;
        }
        Flg = 1;
      }
    }
    i = 0;
    Flg = 0;
    while (*(ushort *)Cd.pSed != 0xFFFF) {
      if (Cd.pSed[2] == Ids[0]) {
        if (Cd.pSed[3] == Ids[1]) {
          Flg = 1;
          break;
        }
        pFound = Cd.pSed;
      } else if (Cd.pSed[3] == Ids[0]) {
        if (Cd.pSed[2] == Ids[1]) {
          Flg = 1;
          break;
        }
        pFound = Cd.pSed;
      }
      Cd.pSed += 4;
    }
    if (Flg || pFound != NULL) {
      if (!Flg) {
        Cd.pSed = pFound;
      }
      DPRINTF("pSed->emse_no : %x\n", Swap16(*(ushort *)Cd.pSed));
      Snd_bank_load(3, Swap16(*(ushort *)Cd.pSed), (ulong *)(Free_work_buf + 0x1E0C00), Snd_vb_buf);
    } else {
      i = 0;
      Flg = 0;
      while (Snd_emse_tbl[i] != 0xFF) {
        if (Snd_emse_tbl[i] == Ids[0]) {
          if (Snd_emse_tbl[i + 1] == Ids[1]) {
            break;
          }
          if (!Flg) {
            Sel = i;
            Flg = 1;
          }
        } else if (Snd_emse_tbl[i + 1] == Ids[0]) {
          if (Snd_emse_tbl[i] == Ids[1]) {
            break;
          }
          if (!Flg) {
            Sel = i;
            Flg = 1;
          }
        }
        i += 2;
      }
      if (Snd_emse_tbl[i] != 0xFF) {
        DPRINTF("are? %x\n", i / 2);
        Snd_bank_load(3, i / 2, (ulong *)(Free_work_buf + 0x1E0C00), Snd_vb_buf);
        Cd.pSed = &Snd_emse_tbl[i - 2];
      } else {
        DPRINTF("dummy : %x\n", Sel / 2);
        Snd_bank_load(3, Sel / 2, (ulong *)(Free_work_buf + 0x1E0C00), Snd_vb_buf);
        Cd.pSed = &Snd_emse_tbl[Sel - 2];
      }
    }
  } else {
    Snd.Vb[3].Id = -1;
    DPRINTF("--- Snd_emse_trans ---\n");
  }
}

void Snd_bgm_tbl_set(uchar Type, uchar No, ushort Val) {
  short t = Type;

  DPRINTF("*** stage no %d room no %d bgm tbl %d ***\n", No, Val, t);

  if (t >= 5) {
    t -= 5;
  }
  G.Bgm_tbl[nroom[t] + No] = Val;
}
