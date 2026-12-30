#ifndef EM_SET_H
#define EM_SET_H

#include "types.h"

struct ENEMY_WORK;

ulong Emd_load_d(ulong Id, struct ENEMY_WORK *pEm, ulong Mem_top, struct ENEMY_WORK *pOrg);
void Em_move_tbl_set(void);
void Em_bin_load(ulong Id);

#endif
