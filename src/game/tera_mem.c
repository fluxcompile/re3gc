#include "types.h"

/* Block allocator over a fixed .bss heap. */

#define TERA_HEAP_SIZE 0x7D000

/* Block header, 0x10 bytes. */
typedef struct TERA_MEM {
  long Stat;                      /* 0x00, 0 free, 1 used, 2 end */
  struct TERA_MEM *pPrev;         /* 0x04 */
  struct TERA_MEM *pNext;         /* 0x08 */
  void *pData;                    /* 0x0C */
} TERA_MEM;

TERA_MEM *pTera_mem_top;
TERA_MEM *pTera_mem_now;
uchar Tera_mem_buf[0x7D040];

void Tera_mem_clr(void) {
  TERA_MEM *p;

  p = pTera_mem_top;
  if (NULL != p) {
    p->Stat = 0;
    p->pPrev = NULL;
    p->pNext = NULL;
    p->pData = NULL;
  }
  pTera_mem_now = p;
}

void Tera_mem_init(void) {
  TERA_MEM *p;
  ulong a;

  pTera_mem_top = (TERA_MEM *)Tera_mem_buf;
  a = (ulong)pTera_mem_top;
  if (a & 3) {
    a &= ~3;
    a += 4;
  }
  pTera_mem_top = (TERA_MEM *)a;
  p = pTera_mem_top;
  if (NULL != p) {
    p->Stat = 0;
    p->pPrev = NULL;
    p->pNext = NULL;
    p->pData = NULL;
  }
  pTera_mem_now = p;
}

static inline TERA_MEM *Tera_mem_free_search(TERA_MEM *p) {
  long Stat;

  if (p == 0) {
    return p;
  }
  while ((Stat = p->Stat) != 0) {
    switch (Stat) {
    case 1:
      p = p->pNext;
      break;
    case 2:
      return 0;
    }
  }
  return p;
}

static inline TERA_MEM *Tera_mem_top(void) {
  return pTera_mem_top;
}

static inline ulong Tera_mem_align32(ulong a) {
  if (a & 0x1f) {
    a &= ~0x1f;
    a += 0x20;
  }
  return a;
}

static inline ulong Tera_mem_align4(ulong a) {
  if (a & 3) {
    a &= ~3;
    a += 4;
  }
  return a;
}

void *Tera_mem_alloc(ulong size) {
  void *pRet;
  long unk20;
  long unk1C;
  ulong rest;
  ulong need;
  TERA_MEM *p;
  TERA_MEM *base;
  TERA_MEM *pNew;
  TERA_MEM *pPrev;
  TERA_MEM *pNext;

  pRet = NULL;
  unk20 = 0;
  unk1C = 0;
  rest = 0;
  need = 0;
  base = Tera_mem_top();
  p = pTera_mem_now;
  need = size + 0x30;
  while ((p = Tera_mem_free_search(p)) != 0) {
    if (p->pNext == 0) {
      rest = TERA_HEAP_SIZE - ((ulong)p - (ulong)base);
      if (need + 0x10 < rest) {
        p->Stat = 1;
        p->pData = (void *)Tera_mem_align32((ulong)p + 0x10);
        pRet = p->pData;
        pPrev = p;
        pNext = NULL;
        pNew = (TERA_MEM *)Tera_mem_align4((ulong)p->pData + size);
        pNew->Stat = 0;
        pNew->pData = NULL;
        pNew->pPrev = pPrev;
        pNew->pNext = pNext;
        if (NULL != pPrev) {
          pPrev->pNext = pNew;
        }
        if (NULL != pNext) {
          pNext->pPrev = pNew;
        }
        pTera_mem_now = pNew;
        break;
      }
    } else {
      rest = (ulong)p->pNext - (ulong)p;
      if (need <= rest) {
        p->Stat = 1;
        p->pData = (void *)Tera_mem_align32((ulong)p + 0x10);
        pRet = p->pData;
        pTera_mem_now = pRet;
        if (rest - need > 0x30) {
          pNew = (TERA_MEM *)Tera_mem_align4((ulong)p->pData + size);
          pPrev = p;
          pNext = p->pNext;
          pNew->Stat = 0;
          pNew->pData = NULL;
          pNew->pPrev = pPrev;
          pNew->pNext = pNext;
          if (NULL != pPrev) {
            pPrev->pNext = pNew;
          }
          if (NULL != pNext) {
            pNext->pPrev = pNew;
          }
          pTera_mem_now = pNew;
        }
        break;
      }
    }
    p = p->pNext;
  }
  return pRet;
}

static inline void Tera_mem_unlink(TERA_MEM *p) {
  TERA_MEM *pPrev;
  TERA_MEM *pNext;

  if (NULL != p) {
    pPrev = p->pPrev;
    pNext = p->pNext;
    if (NULL != pPrev) {
      pPrev->pNext = pNext;
    }
    if (NULL != pNext) {
      pNext->pPrev = pPrev;
    }
  }
}

static inline TERA_MEM *Tera_mem_merge_next(TERA_MEM *p) {
  TERA_MEM *pNext;

  if (NULL == p) {
    return NULL;
  }
  if (p->Stat != 0) {
    return NULL;
  }
  pNext = p->pNext;
  if (NULL == pNext) {
    return NULL;
  }
  if (pNext->Stat != 0) {
    return NULL;
  }
  Tera_mem_unlink(pNext);
  return p;
}

static inline TERA_MEM *Tera_mem_merge_prev(TERA_MEM *p) {
  TERA_MEM *pPrev;

  if (NULL == p) {
    return NULL;
  }
  if (p->Stat != 0) {
    return NULL;
  }
  pPrev = p->pPrev;
  if (NULL == pPrev) {
    return NULL;
  }
  if (pPrev->Stat != 0) {
    return NULL;
  }
  Tera_mem_unlink(p);
  return pPrev;
}

ulong Tera_mem_free(void *ptr) {
  TERA_MEM *top;
  TERA_MEM *p;
  TERA_MEM *q;
  TERA_MEM *r;
  long found;

  found = 0;
  if (NULL == ptr) {
    return found;
  }
  top = pTera_mem_top;
  p = top;
  do {
    if (NULL == p) {
      return found;
    }
    switch (p->Stat) {
    case 0:
      p = p->pNext;
      break;
    case 2:
      return found;
    case 1:
      if (ptr == p->pData) {
        found = 1;
      } else {
        p = p->pNext;
      }
      break;
    }
  } while (found != 1);
  p->Stat = 0;
  p->pData = NULL;
  pTera_mem_now = p;
  q = p;
  r = p;
  do {
    q = Tera_mem_merge_next(q);
  } while (q != 0);
  while ((r = Tera_mem_merge_prev(r)) != NULL) {
    pTera_mem_now = r;
  }
  return found;
}
