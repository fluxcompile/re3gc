#ifndef GEARBOX_H
#define GEARBOX_H

#include "types.h"

void Gearbox(void);

extern uchar Drive_path[0x40] __attribute__((aligned(8)));
extern uchar ascii_tbl[2][17];
extern uchar Rnd_tbl[0x100];
extern long Title_ex_cur;

#endif
