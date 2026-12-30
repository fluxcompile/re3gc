#ifndef LIGHT_H
#define LIGHT_H

#include "types.h"

void Light_zone_set(void);
void *Light_zone_get(long *pPos);
void Light_zone_init(void);

extern ulong Light_zone_no;

#endif
