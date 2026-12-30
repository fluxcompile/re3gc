#ifndef OM_TILE_H
#define OM_TILE_H

#include "types.h"

struct OM_WORK;

uchar *Om_tile_init(struct OM_WORK *pOm, uchar *pFree);
void Om_tile_trans(struct OM_WORK *pOm, ulong Mode);

#endif
