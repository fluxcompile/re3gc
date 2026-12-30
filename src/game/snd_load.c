#include "debug_print.h"
#include "heap.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "sound.h"
#include "os_types.h"
#include "system.h"
#include "shi_han.h"
#include "monitor.h"

/* Whole-file DVD loaders and the ambient light scale. Built as part of tmd.c, which includes
   this file at its end (it reads tmd.c's static Ambient_scale). */

/* DVDFileInfo of the Dolphin SDK, padded to 0x40. */
typedef struct DVD_LOAD_INFO {
  uchar cb[0x30];         /* 0x00 DVDCommandBlock */
  ulong startAddr;        /* 0x30 */
  long length;            /* 0x34 */
  void *callback;         /* 0x38 */
  uchar pad3C[4];         /* 0x3C */
} DVD_LOAD_INFO;            /* 0x40 */

long Dvd_read_prio(DVDFileInfo *fi, void *addr, long len, long offset, void *cb);

DVD_LOAD_INFO Dvd_load_info;

long Dvd_load_alloc(char *name, void **out) {
  long wait;
  ulong t;
  void *p;
  ulong alen;
  long len;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, (DVDFileInfo *)&Dvd_load_info) == 0) {
    DPRINTF("open error %s wait %d", name, wait);
    return 0;
  }
  len = Dvd_load_info.length;
  alen = (len + 31) & ~31;
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DVDClose((DVDFileInfo *)&Dvd_load_info);
    return 0;
  }
  Dvd_read((DVDFileInfo *)&Dvd_load_info, p, alen, 0, 0);
  DVDClose((DVDFileInfo *)&Dvd_load_info);
  *out = p;
  Pad_queue_flush(0);
  return len;
}

long Dvd_load_copy(char *name, void *dst) {
  long wait;
  ulong t;
  void *p;
  ulong alen;
  long len;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, (DVDFileInfo *)&Dvd_load_info) == 0) {
    DPRINTF("open error %s wait %d", name, wait);
    return 0;
  }
  len = Dvd_load_info.length;
  alen = (len + 31) & ~31;
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DPRINTF("no memory for %08x", dst);
    DVDClose((DVDFileInfo *)&Dvd_load_info);
    return 0;
  }
  Dvd_read((DVDFileInfo *)&Dvd_load_info, p, alen, 0, 0);
  DVDClose((DVDFileInfo *)&Dvd_load_info);
  memcpy(dst, p, len);
  Sys_heap_free(&Sys_heap, p);
  Pad_queue_flush(0);
  return len;
}

/* Dvd_load_copy reading through Dvd_read_prio. */
long Dvd_load_copy_prio(char *name, void *dst) {
  long wait;
  ulong t;
  void *p;
  ulong alen;
  long len;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, (DVDFileInfo *)&Dvd_load_info) == 0) {
    DPRINTF("open error %s wait %d", name, wait);
    return 0;
  }
  len = Dvd_load_info.length;
  alen = (len + 31) & ~31;
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DPRINTF("no memory for %08x", dst);
    DVDClose((DVDFileInfo *)&Dvd_load_info);
    return 0;
  }
  Dvd_read_prio((DVDFileInfo *)&Dvd_load_info, p, alen, 0, 0);
  DVDClose((DVDFileInfo *)&Dvd_load_info);
  memcpy(dst, p, len);
  Sys_heap_free(&Sys_heap, p);
  Pad_queue_flush(0);
  return len;
}

/* Dvd_read that keeps the sound player fed while it waits. */
long Dvd_read_prio(DVDFileInfo *fi, void *addr, long len, long offset, void *cb) {
  ulong own;
  long retry;
  ulong t;

  retry = 30;
  if (Sys_work.Flg & SYSF_BUSY) {
    own = 0;
  } else {
    own = 1;
    Sys_work.Flg |= SYSF_BUSY;
  }
  Pad_rumble_off();
  while (DVDReadAsyncPrio(fi, addr, len, offset, cb, 2) != 1) {
    t = VIGetRetraceCount();
    while (t == VIGetRetraceCount()) {
    }
    if (--retry < 0) {
      return -1;
    }
  }
  if (cb == 0) {
    while ((Sys_work.Drive_status = DVDGetCommandBlockStatus(fi)) != DVD_STATE_END) {
      Task_sleep(1);
      Dvd_err_loop();
    }
    len = DVDGetTransferredSize(fi);
  }
  if (own) {
    Sys_work.Flg &= ~SYSF_BUSY;
  }
  return len;
}

/* Copies size bytes at offset ofs of a file to dst. */
long Dvd_load_part(char *name, void *dst, long offset, long size) {
  long wait;
  ulong t;
  ulong base;
  void *p;
  ulong alen;
  ulong ofs = offset;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, (DVDFileInfo *)&Dvd_load_info) == 0) {
    DPRINTF("open error %s wait %d", name, wait);
    return 0;
  }
  base = ofs & ~31;
  ofs -= base;
  alen = ((Dvd_load_info.length + 31) & ~31) - base;
  if (size != 0) {
    alen = (size + ofs + 31) & ~31;
  }
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DVDClose((DVDFileInfo *)&Dvd_load_info);
    return 0;
  }
  Dvd_read((DVDFileInfo *)&Dvd_load_info, p, alen, base, 0);
  DVDClose((DVDFileInfo *)&Dvd_load_info);
  memcpy(dst, (uchar *)p + ofs, size);
  Sys_heap_free(&Sys_heap, p);
  Pad_queue_flush(0);
  return size;
}

void Ambient_scale_set(uchar r, uchar g, uchar b) {
  float f;

  f = r;
  f *= Ambient_scale[0];
  if (f > 255.0f) {
    f = 255.0f;
  }
  r = f;
  f = g;
  f *= Ambient_scale[1];
  if (f > 255.0f) {
    f = 255.0f;
  }
  g = f;
  f = b;
  f *= Ambient_scale[2];
  if (f > 255.0f) {
    f = 255.0f;
  }
  b = f;
  Light_amb_set(r, g, b, 255);
}
