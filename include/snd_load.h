#ifndef SND_LOAD_H
#define SND_LOAD_H

#include "types.h"
#include "os_types.h"

long Dvd_load_alloc(char *name, void **out);
long Dvd_load_copy_prio(char *name, void *dst);
long Dvd_read_prio(DVDFileInfo *fi, void *addr, long len, long offset, void *cb);
long Dvd_load_part(char *name, void *dst, long offset, long size);

#endif
