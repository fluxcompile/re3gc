#ifndef STATUS_H
#define STATUS_H

#include "types.h"

struct POLY_FT4;
struct SPRT;
struct ST_SPRT;
struct ST_SPRT_POS;
struct ST_SPRT_POS2;
struct ST_WORK;
struct TILE;

void Sort_item(uchar No);
char Tama_decrease_i(uchar Flg);
short Tama_ck_i(uchar Flg);
void Init_item_set(void);
void St_tim_load(void);
void Status(void);
void St_init_sprt(struct ST_WORK *pSt, struct SPRT *pSp, struct ST_SPRT_POS2 *pPos, ulong n);
void St_init_ft4(struct ST_WORK *pSt, struct POLY_FT4 *pFt, struct ST_SPRT_POS2 *pPos, ulong n);
void St_init_tile(struct ST_WORK *pSt, struct ST_SPRT *pSp, struct ST_SPRT_POS *pPos, ulong n);
void St_init_disp_ECG(struct ST_WORK *pSt);
void St_sprt_set(struct ST_WORK *pSt, struct SPRT *pSp, struct ST_SPRT_POS2 *pPos, ulong n);
void St_ft4_set(struct ST_WORK *pSt, struct POLY_FT4 *pFt, struct ST_SPRT_POS2 *pPos, ulong n);
void St_tile_set(struct ST_WORK *pSt, struct TILE *pTl, struct ST_SPRT_POS2 *pPos, ulong n);

#endif
