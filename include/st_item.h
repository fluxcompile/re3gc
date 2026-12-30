#ifndef ST_ITEM_H
#define ST_ITEM_H

#include "types.h"

struct SPRT;
struct ST_WORK;

void St_init_item(struct ST_WORK *pSt);
void St_main_item(struct ST_WORK *pSt);
void St_item_exit(struct ST_WORK *pSt);
void St_item_tim_load(long a, uchar No);
void St_item_sld_set(uchar No, uchar Page, long Base, uchar *pBuf);
void St_box_sld_set(uchar No, uchar Page, long Base, uchar *pBuf);
void St_icon_load(uchar No);
void St_item_chng(uchar No, uchar Id);
void St_item_tim_copy(uchar No, uchar Id);
void St_item_spr_init(struct ST_WORK *pSt);
struct SPRT *St_num_set(struct SPRT *pPrim, short Num, ulong Pos, ulong Attr);

extern ushort St_item_pic_pos_tbl[13][2];
extern ushort St_file_id_tbl[30];

#endif
