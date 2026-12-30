#ifndef HVQM_READER_H
#define HVQM_READER_H

#include "types.h"

struct READER;

void HVQM4ReaderUpdateStatus(struct READER *r);
struct READER *HVQM4ReaderOpen(char *path, void *cb, void *arg0, void *arg1);
long HVQM4ReaderClose(struct READER *r);
long HVQM4ReaderIsBusy(struct READER *r);
long HVQM4ReaderRead(void *dst, long size, struct READER *r);
long HVQM4ReaderSeek(struct READER *r, ulong pos);
ulong HVQM4ReaderTell(struct READER *r);
long HVQM4ReaderGetStatus(struct READER *r);

extern long HVQM4ReaderAbort[2];

#endif
