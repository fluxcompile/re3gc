#ifndef ST_MAP_H
#define ST_MAP_H

#include "types.h"

struct ST_WORK;

void fn_80138C24(void *pBuf);
void St_chenge_pl(long No);
void St_map_pl_room_set(struct ST_WORK *pSt);
void St_init_map(struct ST_WORK *pSt);
void St_main_map(struct ST_WORK *pSt);
void St_exit_map(struct ST_WORK *pSt);
void St_room_set(uchar Stage, uchar Room);

#endif
