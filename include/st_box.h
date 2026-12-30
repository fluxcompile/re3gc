#ifndef ST_BOX_H
#define ST_BOX_H

#include "types.h"

struct ST_WORK;

void St_init_box(struct ST_WORK *pSt);
void St_main_box(struct ST_WORK *pSt);
void St_exit_box(struct ST_WORK *pSt);
void St_box_spr_init(struct ST_WORK *pSt);

extern ushort St_box_pic_pos_tbl[8][2];

#endif
