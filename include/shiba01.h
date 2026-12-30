#ifndef SHIBA01_H
#define SHIBA01_H

#include "types.h"

struct SHIBA_TASK;

long Efb_copy_task(struct SHIBA_TASK *pT, ulong Flg);
void Efb_copy_move(struct SHIBA_TASK *pT);
struct SHIBA_TASK *Shiba_pl_task_set(long a, struct SHIBA_TASK *pLink, long Start);
struct SHIBA_TASK *Shiba_em_task_set(long a, struct SHIBA_TASK *pLink, long Start);

#endif
