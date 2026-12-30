#ifndef OBA_H
#define OBA_H

#include "types.h"

struct ENEMY_WORK;
struct OM_ATD;
struct OM_ATD_HEAD;
struct OM_HIT;

long Oba_init(void);
uchar Oba_add(struct OM_ATD *pAt, long No);
long Em_no_get(struct ENEMY_WORK *pEm);
long Oba_move(void);
void Oba_pos_reset(struct OM_ATD *pAt);
ulong Oma_obj_ck_all(void *pPos, struct ENEMY_WORK *pEm);
void Oba_box_set(struct OM_ATD *pAt, struct OM_HIT *pHit);

extern struct OM_ATD_HEAD Oba_work;

#endif
