#ifndef GAME_SND_H
#define GAME_SND_H

#include "types.h"

struct ENEMY_WORK;
struct SND_POS;
struct SEL_SP;
struct SEL_SP_TBL;

long Snd_bank_load(ulong, ulong, ulong *, uchar *);
void Snd_se_stad(ulong Id, struct SND_POS *pPos, short a, short b);
void Snd_se_walk(ulong, ulong, struct ENEMY_WORK *);
void Snd_sys_init2(void);
void Snd_seq_adrs_set(ulong, ulong, uchar *);
void Snd_vb_trans(ulong, ulong, uchar *);
void Sel_spr_uv_set(struct SEL_SP *pDst, struct SEL_SP_TBL *pSrc, ulong Code);
void Snd_sys_init(void);
void Snd_se_call(void);
void Snd_cd_vol_set(ulong Flg);
void Snd_bgm_stop(short No);
void Snd_bgm_restart(ulong No);
void Snd_bgm_fade_wait(void);
void Snd_bgm_load(ulong Ch);
void Snd_room_vb_load(void);
void Snd_vh_set(long Type, ulong *p);
void Snd_emse_trans(void);

#endif
