#ifndef EM_MOVE_H
#define EM_MOVE_H

#include "types.h"

struct ENEMY_WORK;

/* Enemy entry points (the em_set.c table) and the enemy files' shared data. */

void Em110(struct ENEMY_WORK *pEm);
void Em116(struct ENEMY_WORK *pEm);
void Em120(struct ENEMY_WORK *pEm);
void Em121(struct ENEMY_WORK *pEm);
void Em122(struct ENEMY_WORK *pEm);
void Em123(struct ENEMY_WORK *pEm);

extern ushort Em25_life[16];
extern ushort Em25_life_easy[16];
void Em125(struct ENEMY_WORK *pEm);
void Em126(struct ENEMY_WORK *pEm);
void Em127(struct ENEMY_WORK *pEm);
void Em12c(struct ENEMY_WORK *pEm);
void Em12d(struct ENEMY_WORK *pEm);
void Em130(struct ENEMY_WORK *pEm);
void Em132(struct ENEMY_WORK *pEm);
void Em133(struct ENEMY_WORK *pEm);
void Em134(struct ENEMY_WORK *pEm);
void Em136(struct ENEMY_WORK *pEm);
void Em137(struct ENEMY_WORK *pEm);
void Em138(struct ENEMY_WORK *pEm);
void Em139(struct ENEMY_WORK *pEm);
void Em13e(struct ENEMY_WORK *pEm);
void Em140(struct ENEMY_WORK *pEm);

#endif
