#ifndef MAIN_H
#define MAIN_H

#include "types.h"
#include "gte_types.h"

struct ROOM_CCUT;
struct SCE_TASK;

void Bg_set_mode(ulong Mode, ulong Rgb);
void Bio3_main(void);
void Bg_draw(void);
void Fade_set(ulong No, ulong Hrate, ulong Mode, ulong Abr, ulong Rgb0, ulong Rgb1, ulong Time);
void Fade_rect_set(ulong No, short *pRect);
void Fade_off(ulong No);
long Fade_status(ulong No);
ulong Cut_check(ulong Flg);
void Cut_change(ulong Cut);
struct ROOM_CCUT *Ccut_serach(ulong Cut);

extern uchar *Bg_tex_buf;
extern uchar *Load_buf;
extern long Trans_sleep_counter;
extern MATRIX Gxm_bomb_mtx;
extern ulong (*Sce_jmp_work[0x100])(struct SCE_TASK *pSce);
extern uchar Bgm_main_buf[0x28C00];
extern uchar Bgm_sub_buf[0x5800];
extern MATRIX GsIDMATRIX;

#endif
