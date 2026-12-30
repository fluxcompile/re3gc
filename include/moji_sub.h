#ifndef MOJI_SUB_H
#define MOJI_SUB_H

#include "types.h"

struct POLY_FT4;

void Eff_sprt_trans(void);
long Esp_ft4_z_put(struct POLY_FT4 *pP, long n, float z, long Clut);

extern ulong Esp_zone_no;

#endif
