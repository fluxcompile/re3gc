#ifndef SOUND_H
#define SOUND_H

#include "os_types.h"

struct ENEMY_WORK;
struct SND_POS;

/* SND.c */
void Snd_sys_init(void);
void Snd_sys_init2(void);
void Snd_bgm_ck(void);
void Snd_bgm_play_ck(void);
void Snd_bgm_tbl_set(uchar Type, uchar No, ushort Val);
void Snd_se_stad(ulong Id, struct SND_POS *pPos, short a, short b);
void Snd_se_enem(ulong Id, void *pEm);
void Snd_se_walk(unsigned long Foot, unsigned long Parts, struct ENEMY_WORK *pEm);
void Snd_se_call(void);
void Snd_bgm_pause(long);

/* xa.c */
void Xa_play(ulong Type, long No);
void Xa_stop(void);

/* snd_load.c */
long Dvd_load_alloc(char *name, void **out);
long Dvd_load_copy(char *name, void *dst);
void Ambient_scale_set(uchar r, uchar g, uchar b);

/* snd_sub.c */
long Snd_common_load(void);

#endif
