/* Start-up of the Dolphin OS, the game heap, the sin/atan tables, and the table atan2. */

#include "heap.h"
#include "msl_func.h"
#include "os_func.h"
#include "types.h"

#pragma fp_contract on

float *pSin_tbl;
ushort *pAtan_tbl;
/* Only the first word is used. */
void *pSys_heap_buf[2];

void Sys_os_init(void) {
  OSInit();
  VIInit();
  DVDInit();
}

void Sys_os_exit(void) {
}

void Sys_heap_create(ulong Size) {
  void *lo;
  void *hi;

  lo = OSGetArenaLo();
  hi = OSGetArenaHi();
  lo = OSInitAlloc(lo, hi, 4);
  OSSetArenaLo(lo);
  pSys_heap_buf[0] = OSAllocFromArenaLo(Size, 4);
  Sys_heap_init(&Sys_heap, pSys_heap_buf[0], Size);
  OSGetArenaLo();
  OSGetArenaHi();
}

void Sys_trig_tbl_init(void) {
  long i;
  float s;
  float a;

  pSin_tbl = Sys_heap_alloc(&Sys_heap, 0x10000);
  pAtan_tbl = Sys_heap_alloc(&Sys_heap, 0x1002);
  for (i = 0; i < 0x4000; i++) {
    s = sin(0.017453292f * ((360.0f * i) / 16384.0f));
    pSin_tbl[i] = s;
  }
  for (i = 0; i < 0x800; i++) {
    a = atan(i / 2048.0f);
    pAtan_tbl[i] = 10430.378f * a;
  }
  pAtan_tbl[0x800] = 0x2000;
}

long Sys_round_unused(float f) {
  return f + 0.5f;
}

#define ATAN_IDX(r) ((2048.0f * (r)) > 0.0f ? (long)(2048.0f * (r) + 0.5f) : (long)(2048.0f * (r) - 0.5f))

static inline long Atan_tbl(long i) {
  return pAtan_tbl[i];
}

long Atan2_ang(float y, float x) {
  if (y >= 0.0f) {
    if (x >= 0.0f) {
      if (y >= x) {
        if (0.0f == y) {
          return 0;
        }
        return 0x4000 - Atan_tbl(ATAN_IDX(x / y));
      }
      if (0.0f == x) {
        return 0x4000;
      }
      return Atan_tbl(ATAN_IDX(y / x));
    }
    if (y >= -x) {
      if (0.0f == y) {
        return 0;
      }
      return Atan_tbl(ATAN_IDX(-x / y)) + 0x4000;
    }
    return 0x8000 - Atan_tbl(ATAN_IDX(y / -x));
  }
  if (x >= 0.0f) {
    if (0.0f == x) {
      return -0x4000;
    }
    if (-y >= x) {
      return Atan_tbl(ATAN_IDX(x / -y)) - 0x4000;
    }
    return -Atan_tbl(ATAN_IDX(-y / x));
  }
  if (-y >= -x) {
    return -0x4000 - Atan_tbl(ATAN_IDX(-x / -y));
  }
  return Atan_tbl(ATAN_IDX(-y / -x)) - 0x8000;
}
