#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"

struct ENEMY_WORK;

void Player_set(struct ENEMY_WORK *pEm);
void Player_move(struct ENEMY_WORK *pEm);
void Pl_room_init(struct ENEMY_WORK *pEm);

extern uchar Pl_mot_lv[4][3];

#endif
