#include "debug_print.h"
#include "hvqm.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"

/* HVQM4 movie stream reader: reads the file through a ring buffer with async DVD reads. */

#define RING_SIZE 0x210000
#define READ_SIZE 0x18000

long HVQM4ReaderAbort[2];

long HVQM4ReaderRead(void *dst, long size, READER *r);
long HVQM4ReaderIsBusy(READER *r);
long HVQM4ReaderSeek(READER *r, ulong pos);
ulong HVQM4ReaderTell(READER *r);
long HVQM4ReaderGetStatus(READER *r);
long HVQM4ReaderClose(READER *r);
READER *HVQM4ReaderOpen(char *path, void *cb, void *arg0, void *arg1);
void HVQM4ReaderUpdateStatus(READER *r);
void HVQM4ReaderReadCallback(long result, DVDFileInfo *fi);

static inline long Read_start(READER *r) {
  ulong base;
  ulong size;
  ulong ofs;

  if (r->Stop != 0) {
    r->State = 1;
    return 0;
  }
  if (r->Req_pos >= r->Length) {
    r->State = 2;
    return 0;
  }
  base = r->Pos;
  base /= READ_SIZE;
  base *= READ_SIZE;
  if (r->Req_pos >= base + RING_SIZE) {
    r->State = 1;
    return 0;
  }
  size = r->Length - r->Req_pos;
  if (size > READ_SIZE) {
    size = READ_SIZE;
  } else {
    size += 0x1f;
    size >>= 5;
    size <<= 5;
  }
  ofs = r->Req_pos;
  ofs = ofs % RING_SIZE;
  r->pReq = r->pTop + ofs;
  r->Req_end = r->Req_pos + size;
  r->State = 0;
  if (!DVDReadAsyncPrio(&r->Fi, r->pReq, size, r->Req_pos, HVQM4ReaderReadCallback, 2)) {
    r->State = -1;
    return 0;
  }
  return 1;
}

void HVQM4ReaderReadCallback(long result, DVDFileInfo *fi) {
  READER *r;

  r = (READER *)fi;
  HVQM4ReaderUpdateStatus(r);
  if (r->State == 0) {
    if (result < 0) {
      r->State = -1;
    } else if (result == r->Req_end - r->Req_pos) {
      if (HVQM4ReaderAbort[0] != 0) {
        r->State = -1;
      } else {
        r->Req_pos = r->Req_end;
        Read_start(r);
      }
      return;
    }
  }
}

void HVQM4ReaderUpdateStatus(READER *r) {
  long status;
  long level;

  level = OSDisableInterrupts();
  status = DVDGetCommandBlockStatus((DVDFileInfo *)&r->Fi.cb);
  if (status == r->Status) {
    OSRestoreInterrupts(level);
    return;
  }
  r->Status = status;
  OSRestoreInterrupts(level);
  if (r->Callback != NULL) {
    r->Callback(r->pArg0, r->pArg1, status);
  }
}

READER *HVQM4ReaderOpen(char *path, void *cb, void *arg0, void *arg1) {
  READER *r;
  ulong *p;
  ulong *end;

  if (HVQM4ReaderAbort[0] != 0) {
    return NULL;
  }
  r = HVQM4Alloc(0x80);
  if (r == NULL) {
    return NULL;
  }
  if ((r->pRaw = HVQM4Alloc(RING_SIZE + 0x80)) == NULL) {
    HVQM4Free(r);
    return NULL;
  }
  r->pTop = (uchar *)(((ulong)r->pRaw + 0x40) & ~0x3f);
  p = (ulong *)r->pTop;
  end = (ulong *)((uchar *)p + RING_SIZE);
  while (p < end) {
    *p = 0;
    p++;
  }
  DCFlushRange(r->pTop, RING_SIZE);
  if (!DVDOpen(path, &r->Fi)) {
    HVQM4Free(r->pRaw);
    HVQM4Free(r);
    return NULL;
  }
  r->pRead = r->pTop;
  r->pEnd = r->pTop + RING_SIZE;
  r->Status = 0;
  r->Length = r->Fi.length;
  r->Pos = 0;
  r->Req_end = 0;
  r->Req_pos = 0;
  r->State = 1;
  r->Stop = 0;
  r->Length = r->Fi.length;
  r->Callback = cb;
  r->pArg0 = arg0;
  r->pArg1 = arg1;
  if (!Read_start(r)) {
    HVQM4Free(r->pRaw);
    HVQM4Free(r);
    return NULL;
  }
  HVQM4ReaderUpdateStatus(r);
  return r;
}

long HVQM4ReaderClose(READER *r) {
  HVQM4ReaderUpdateStatus(r);
  while (r->State == 0) {
    if (HVQM4ReaderAbort[0] != 0) {
      DVDCancel(&r->Fi.cb);
    }
    HVQM4ReaderUpdateStatus(r);
  }
  DVDClose(&r->Fi);
  HVQM4Free(r->pRaw);
  HVQM4Free(r);
  if (HVQM4ReaderAbort[0] != 0) {
    return 0;
  }
  return 1;
}

long HVQM4ReaderIsBusy(READER *r) {
  HVQM4ReaderUpdateStatus(r);
  if (r->State == 0) {
    return 1;
  }
  return 0;
}

long HVQM4ReaderRead(void *dst, long size, READER *r) {
  uchar *p;
  long total;
  long n;

  p = dst;
  total = 0;
  while (total < size) {
    n = r->Req_pos - r->Pos;
    if (n > size - total) {
      n = size - total;
    }
    HVQM4ReaderUpdateStatus(r);
    if (r->State == 1) {
      Read_start(r);
    }
    if (r->State == -1) {
      return -1;
    }
    if (HVQM4ReaderAbort[0] != 0) {
      DVDCancel(&r->Fi.cb);
      n = 0;
    }
    if (n > 0) {
      if (p == NULL) {
        uchar *rp;
        uchar *top;
        uchar *end;

        rp = r->pRead;
        top = r->pTop;
        end = r->pEnd;
        rp += n;
        if (rp >= end) {
          rp = top + (rp - end);
        }
        r->pRead = rp;
      } else {
        uchar *src;
        uchar *top;
        uchar *end;
        uchar *last;

        src = r->pRead;
        top = r->pTop;
        end = r->pEnd;
        last = p + n;
        while (p < last) {
          *p = *src;
          p++;
          src++;
          if (src == end) {
            src = top;
          }
        }
        r->pRead = src;
      }
      r->Pos += n;
      total += n;
    }
  }
  if (r->State == 1) {
    Read_start(r);
  }
  if (r->State == -1) {
    return -1;
  }
  HVQM4ReaderUpdateStatus(r);
  return total;
}

long HVQM4ReaderSeek(READER *r, ulong pos) {
  ulong base;
  long n;

  if (r->State == -1) {
    return 0;
  }
  if (pos == r->Pos) {
    return 1;
  }
  if (r->Req_pos > pos && pos >= r->Pos) {
    n = pos - r->Pos;
    if (n != HVQM4ReaderRead(NULL, n, r)) {
      return 0;
    }
    return 1;
  }
  r->Stop = 1;
  while (r->State == 0) {
    HVQM4ReaderUpdateStatus(r);
  }
  r->Stop = 0;
  base = pos / READ_SIZE * READ_SIZE;
  r->pRead = r->pTop + base % RING_SIZE;
  r->Pos = base;
  r->Req_end = 0;
  r->Req_pos = base;
  if (r->State == 2) {
    r->State = 1;
  }
  n = pos - base;
  if (n != HVQM4ReaderRead(NULL, n, r)) {
    return 0;
  }
  return 1;
}

ulong HVQM4ReaderTell(READER *r) {
  return r->Pos;
}

long HVQM4ReaderGetStatus(READER *r) {
  long status;

  status = DVDGetCommandBlockStatus((DVDFileInfo *)&r->Fi.cb);
  return status;
}
