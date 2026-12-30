#ifndef TRANS_H
#define TRANS_H

#include "types.h"

struct TRANS_WORK;

void Shake_ck(void);
void Trans_ot_end(void);
void Trans_ot_start(long Type, long No);
void Trans_work_clr(void);
void Ltsout_main(void);
void Draw_wait_add(long a);
void Draw_wait_set(long a);

extern struct TRANS_WORK Trans_work;

#endif
