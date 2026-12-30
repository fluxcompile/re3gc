#ifndef SPL_SCE_H
#define SPL_SCE_H

#include "types.h"

struct ENEMY_WORK;

void Spl_Scenario(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
uchar Spl_sce_hokan_move(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Flg);
void Spl_sce_hokan_set(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sce00(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sce14(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);
long Spl_stairs_walk_dir(struct ENEMY_WORK *pEm, long Flg);
long Spl_stairs_run_dir(struct ENEMY_WORK *pEm, long Flg);

#endif
