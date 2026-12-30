/* Debug heap: block allocator with free/alloc lists. */

#include "debug_print.h"
#include "heap.h"
#include "msl_func.h"

void Sys_heap_init(Heap *h, HeapBlk *b, ulong size) {
  memset(b, 0, size);
  h->head.used = 1;
  h->head.prev = b;
  h->head.next = b;
  h->head.size = 0;
  b->used = 0;
  b->prev = &h->head;
  b->next = &h->head;
  b->size = size;
  h->head.pad[0] = size;
  h->cur = b;
}

void Sys_heap_free(Heap *h, void *p) {
  HeapBlk *b;
  HeapBlk *prev;
  HeapBlk *next;
  HeapBlk *nn;

  b = (HeapBlk *)p - 1;
  prev = b->prev;
  next = b->next;
  nn = next->next;
  b->used = 0;
  h->cur = b;
  if (prev->used == 0) {
    h->cur = prev;
    prev->next = b->next;
    prev->size += b->size;
    next->prev = prev;
    b = prev;
  }
  if (next->used == 0) {
    b->next = next->next;
    b->size += next->size;
    nn->prev = b;
  }
}

void *Sys_heap_alloc(Heap *h, ulong size) {
  HeapBlk *nb;
  HeapBlk *b;
  ulong rem;
  HeapBlk *n2;
  void *ret;
  HeapBlk *start;

  size = (size + 0x1F) & ~0x1F;
  b = h->cur;
  start = b;
  do {
    if (b->used == 0) {
      rem = b->size - 0x20;
      if (rem >= size) {
        rem = rem - size;
        if (rem >= 0x60) {
          nb = (HeapBlk *)((char *)b + size + 0x20);
          nb->used = 0;
          nb->prev = b;
          nb->next = b->next;
          nb->size = rem;
          n2 = b->next;
          n2->prev = nb;
          b->size = size + 0x20;
          b->next = nb;
        }
        b->used = 1;
        h->cur = b->next;
        ret = b + 1;
        goto end;
      }
    }
    b = b->next;
  } while (b != start);
  ret = 0;
end:
  return ret;
}

void *Sys_heap_alloc_end(Heap *h, ulong size) {
  HeapBlk *b;
  HeapBlk *best;
  ulong max;
  HeapBlk *n2;

  max = 0;
  size = (size + 0x1F) & ~0x1F;
  b = &h->head;
  best = 0;
  do {
    if (b->used == 0 && max < b->size) {
      max = b->size;
      best = b;
    }
    b = b->next;
  } while (b != &h->head);
  if (best == 0 || max < size + 0x40) {
    return 0;
  }
  b = (HeapBlk *)((char *)best + max - size - 0x20);
  b->used = 1;
  b->prev = best;
  b->next = best->next;
  b->size = size + 0x20;
  n2 = best->next;
  n2->prev = b;
  best->size = max - size - 0x20;
  best->next = b;
  return b + 1;
}

static inline ulong Heap_max_free(Heap *h) {
  HeapBlk *b;
  ulong max;

  max = 0;
  b = &h->head;
  do {
    if (b->used == 0 && max < b->size - 0x40) {
      max = b->size - 0x40;
    }
    b = b->next;
  } while (b != &h->head);
  return max;
}

/* Walks the block list, then measures the largest free block twice; the results only went to debug prints. */
void Sys_heap_report(Heap *h) {
  HeapBlk *b;

  b = &h->head;
  do {
    b = b->next;
  } while (b != &h->head);
  Heap_max_free(h);
  Heap_max_free(h);
}

long Sys_heap_free_num(Heap *h) {
  HeapBlk *b;
  long nfree;
  long nalloc;

  nfree = 0;
  nalloc = 0;
  b = &h->head;
  do {
    switch (b->used) {
    case 0:
      nfree++;
      break;
    case 1:
      nalloc++;
      break;
    default:
      *(long *)1 = 0;
      break;
    }
    if (b != &h->head && b->next != &h->head && (char *)b + b->size != (char *)b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
  return nfree;
}

long Sys_heap_used_num(Heap *h) {
  HeapBlk *b;
  long nalloc;
  long nfree;

  nfree = 0;
  nalloc = 0;
  b = &h->head;
  do {
    switch (b->used) {
    case 0:
      nfree++;
      break;
    case 1:
      nalloc++;
      break;
    default:
      *(long *)1 = 0;
      break;
    }
    if (b != &h->head && b->next != &h->head && (char *)b + b->size != (char *)b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
  return nalloc;
}
