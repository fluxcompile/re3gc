#include "types.h"
#include "tera.h"
#include "msl_func.h"
#include "os_func.h"
#include "tera_mem.h"

/* Effect callback table: 0x100 keys, each with 0x401 sub-slots holding a chain of nodes. */

#define TERA_KEY_NUM 0x100
#define TERA_SUB_NUM 0x401

TERA_LIST Tera_list;
TERA_NODE **Tera_list_tbl[TERA_KEY_NUM];
long lbl_805D96BC;
long lbl_805D96B8;
long lbl_805D96B4;
long lbl_805D96B0;

void Tera_list_top_set(TERA_NODE *pTop) {
  Tera_list.Flg = 0;
  Tera_list.Open = 1;
  Tera_list.pTop = pTop;
  Tera_list.Key = 0xff;
  lbl_805D96B8 = -1;
  lbl_805D96B4 = -1;
  lbl_805D96B0 = 0;
  memset(Tera_list_tbl, 0, sizeof(Tera_list_tbl));
  Tera_alpha_init(0, 0x80);
}

ulong Tera_list_flg_get(void) {
  return Tera_list.Flg;
}

void Tera_list_clr(void) {
  Tera_list_top_set(NULL);
  Tera_mem_clr();
}

static inline TERA_NODE *Tera_list_alloc(void) {
  TERA_NODE *p;

  p = Tera_mem_alloc(sizeof(TERA_NODE));
  if (NULL != p) {
    p->pNext = NULL;
    p->pChild = NULL;
    p->Key = 0;
    p->pData = NULL;
    p->pFunc = NULL;
  } else {
    Tera_list.Flg |= 0x20;
  }
  return p;
}

long Tera_list_entry(ushort Key, ushort Sub, void *pData, void *pFunc, ushort Type) {
  TERA_NODE **pp;
  TERA_NODE *p;
  TERA_NODE *pTmp;

  if (Tera_list.Open != 1) {
    return 0;
  }
  if (Key >= TERA_KEY_NUM) {
    Tera_list.Flg |= 1;
    return 0;
  }
  if (Sub >= TERA_SUB_NUM) {
    Sub >>= 5;
    if (Sub >= TERA_SUB_NUM) {
      Tera_list.Flg |= 1;
      return 0;
    }
  }
  pp = Tera_list_tbl[Key];
  if (NULL == pp) {
    pp = Tera_mem_alloc(TERA_SUB_NUM * sizeof(TERA_NODE *));
    if (NULL == pp) {
      Tera_list.Flg |= 1;
      return 0;
    }
    Tera_list_tbl[Key] = pp;
    memset(pp, 0, TERA_SUB_NUM * sizeof(TERA_NODE *));
  }
  p = Tera_list_alloc();
  pTmp = pp[Sub];
  pp[Sub] = p;
  p->pChild = pTmp;
  p->pData = pData;
  p->pFunc = (void (*)(void *))pFunc;
  p->Type = Type;
  DCStoreRange(p, sizeof(TERA_NODE));
  return 1;
}

void Tera_list_draw_bg(void) {
  TERA_NODE **pp;
  TERA_NODE *p;
  long i;

  Tera_mode_reset_set(0xfe, 0);
  Tera_list.Open = 0;
  Tera_list.Type = 0x15;
  pp = Tera_list_tbl[Tera_list.Key];
  if (NULL != pp) {
    for (i = TERA_SUB_NUM - 1; i >= 0; i--) {
      if (NULL != pp[i]) {
        for (p = pp[i]; p != NULL; p = p->pChild) {
          if (NULL != p->pFunc) {
            p->pFunc(p->pData);
            Tera_list.Type = p->Type;
          }
        }
      }
    }
  }
  Tera_list_tbl[Tera_list.Key] = NULL;
  Tera_list.Type = 0x15;
}

void Tera_list_draw(void) {
  TERA_NODE **pp;
  TERA_NODE *p;
  long j;
  long i;

  Tera_mode_reset_set(0xfe, 0);
  Tera_list.Open = 0;
  Tera_list.Type = 0x15;
  for (i = TERA_KEY_NUM - 1; i >= 0; i--) {
    pp = Tera_list_tbl[i];
    if (NULL != pp) {
      for (j = TERA_SUB_NUM - 1; j >= 0; j--) {
        if (NULL != pp[j]) {
          for (p = pp[j]; p != NULL; p = p->pChild) {
            if (NULL != p->pFunc) {
              p->pFunc(p->pData);
              Tera_list.Type = p->Type;
            }
          }
        }
      }
    }
  }
  Tera_list_clr();
  lbl_805D96BC = 0;
}
