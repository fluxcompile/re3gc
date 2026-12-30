#ifndef MOVIE_SUB_HVQM_H
#define MOVIE_SUB_HVQM_H

#include "types.h"

void Thread_sleep(long ms);
long Hvqm_is_open(void);

extern long Hvqm_volume;
extern long Hvqm_ready;

#endif
