#ifndef SCE0_H
#define SCE0_H

#include "types.h"

struct SCE_TASK;

typedef struct SCE_EXT {
  ulong Data;             /* 0x0 */
  uchar pad4;
  uchar Id;               /* 0x5 */
  uchar pad6[2];
} SCE_EXT;

extern SCE_EXT Sce_ext[5];

void Event_exec(ulong Task_level, ulong Evt_no);
ulong Em_kind_search(ulong Id);
ulong Em_share_search(ulong Id);
ulong Sce_ext_search(ulong Id);
void Sce_model_init(void);
void Sce_work_clr_set(void);
void Sce_rnd_set(void);
void Event_init(struct SCE_TASK *pSce, ulong Evt_no);
void Sce_scheduler_set(void);
void Sce_scheduler(void);

#endif
