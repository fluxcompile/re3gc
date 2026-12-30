#ifndef STREAM2_H
#define STREAM2_H

#include "types.h"

struct STREAM2;

long StreamOpen2(struct STREAM2 *sw, char *name);
long StreamClose2(struct STREAM2 *sw);
long StreamPlay2(struct STREAM2 *sw);
long StreamStop2(struct STREAM2 *sw);

#endif
