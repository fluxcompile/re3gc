#include "types.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "debug_print.h"
#include "shi_han.h"

/* LZSS + Huffman file decoder: reads a file from the disc in 0x8000-byte blocks and unpacks it
   (Adt_unpack). The format is close to LHA -lh5- (LZSS with static Huffman codes per block) with a
   16 KB window. A file starts with the bitwise NOT of its unpacked size (skipped here), then blocks:
   a 16-bit count of codes (0 ends the file), the three code tables (Adt_table_read), and the codes.
   A code below 0x100 is a literal byte; 0x100-0x1FF copies Code - 0xFD (3-258) bytes from a distance
   coded as a bit count (Adt_huff_dist) and that many bits less one. */

static char rcsid_lzsh5[] = "$Id: lzsh5.c,v 1.1.1.1 2002/10/30 12:34:57 kawachi Exp $";

long Dvd_part_read(char *name, void *buf, long ofs, long len, long cb);

/* One code of a table, and one node of its decode tree (L/R: next node, or a symbol when below HUFF.n).
   Freq, Parent and HUFF.pFreq are the encoder's tree-building fields: the decoder only clears them. */
typedef struct HUFF_CODE {
  ulong Code;               /* 0x0 */
  long Len;                 /* 0x4 */
} HUFF_CODE;

typedef struct HUFF_NODE {
  long Freq;                /* 0x0 */
  long Parent;              /* 0x4 */
  long L;                   /* 0x8 */
  long R;                   /* 0xC */
} HUFF_NODE;

typedef struct HUFF {
  long unk0;                /* 0x00 */
  long n;                   /* 0x04 */
  ulong *pFreq;             /* 0x08 */
  HUFF_CODE *pCode;         /* 0x0C */
  HUFF_NODE *pNode;         /* 0x10 */
} HUFF;

ulong Adt_block_size;
long Adt_dst_pos;
char *pAdt_dst;
long Adt_buf_pos;
long Adt_buf_size;
long Adt_file_pos;
long Adt_file_size;
long Adt_huff_buf_pos;
long Adt_read_size;
long Adt_mem_flg;
char *pAdt_src;
long Adt_src_pos;
long D_lzsh5_94EC;
long Adt_bit_cnt;
long D_lzsh5_94E4;
ulong Adt_bit_buf;
long D_lzsh5_94DC;
long D_lzsh5_94D8;

DVDFileInfo Adt_fi __attribute__((aligned(32)));
uchar Adt_buf[0x8000] __attribute__((aligned(32)));
uchar Adt_huff_buf[0x8000];
ushort Adt_len_cnt[18];
HUFF Adt_huff_len;
HUFF Adt_huff_sym;
HUFF Adt_huff_dist;
uchar Adt_window[0x4000];
long D_lzsh5_89A0 = 8;
long D_lzsh5_89A4 = 0x4000;

/* Builds the decode tree from a code table. */
ulong Adt_tree_make(HUFF *p) {
  ulong node;
  ulong next;
  ulong i;
  ulong j;

  node = p->n;
  next = p->n + 1;
  p->pNode[node].L = -1;
  p->pNode[node].R = -1;
  p->pNode[next].L = -1;
  p->pNode[next].R = -1;
  for (i = 0; i < p->n; i++) {
    node = p->n;
    for (j = 0; j < p->pCode[i].Len; j++) {
      if (p->pCode[i].Code & (1 << (p->pCode[i].Len - j - 1))) {
        if (j + 1 == p->pCode[i].Len) {
          p->pNode[node].R = i;
          break;
        }
        if (p->pNode[node].R != -1) {
          node = p->pNode[node].R;
        } else {
          p->pNode[node].R = next;
          p->pNode[next].L = -1;
          p->pNode[next].R = -1;
          node = next;
          next++;
        }
      } else {
        if (j + 1 == p->pCode[i].Len) {
          p->pNode[node].L = i;
          break;
        }
        if (p->pNode[node].L != -1) {
          node = p->pNode[node].L;
        } else {
          p->pNode[node].L = next;
          p->pNode[next].L = -1;
          p->pNode[next].R = -1;
          node = next;
          next++;
        }
      }
    }
  }
  return p->n;
}

/* Reads one bit, refilling the DVD buffer when it runs out. */
ulong Get_bit(void) {
  if (--Adt_bit_cnt >= 0) {
    return (Adt_bit_buf >> Adt_bit_cnt) & 1;
  }
  Adt_bit_cnt = 7;
  if (Adt_mem_flg) {
    Adt_bit_buf = pAdt_src[Adt_src_pos++];
  } else {
    if (Adt_buf_pos >= Adt_buf_size) {
      if ((Adt_buf_size =
               Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, Adt_file_pos, 0)) < 0) {
        DPRINTF("%s(%d)!!!! lzsh5: file read error! !!!! - getbit -\n");
        return 0;
      }
      Adt_buf_pos = 0;
      Adt_file_pos += Adt_buf_size;
      if (Adt_file_size < Adt_file_pos + Adt_read_size) {
        Adt_read_size = Adt_file_size - Adt_file_pos;
      }
    }
    Adt_bit_buf = Adt_buf[Adt_buf_pos++];
  }
  return (Adt_bit_buf >> 7) & 1;
}

/* Reads n bits, most significant first. */
ulong Get_bits(long n) {
  ulong v = 0;

  if (Adt_mem_flg) {
    while (n > Adt_bit_cnt) {
      n -= Adt_bit_cnt;
      v |= (Adt_bit_buf & ((1 << Adt_bit_cnt) - 1)) << n;
      Adt_bit_buf = pAdt_src[Adt_src_pos++];
      Adt_bit_cnt = 8;
    }
    Adt_bit_cnt -= n;
    return v | (((1 << n) - 1) & (Adt_bit_buf >> Adt_bit_cnt));
  }
  while (n > Adt_bit_cnt) {
    n -= Adt_bit_cnt;
    v |= (Adt_bit_buf & ((1 << Adt_bit_cnt) - 1)) << n;
    if (Adt_buf_pos >= Adt_buf_size) {
      if ((Adt_buf_size =
               Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, Adt_file_pos, 0)) < 0) {
        DPRINTF("%s(%d)!!!! lzsh5: file read error! !!!! - getbit -\n");
        DVDClose(&Adt_fi);
        return 0;
      }
      Adt_buf_pos = 0;
      Adt_file_pos += Adt_buf_size;
      if (Adt_file_size < Adt_file_pos + Adt_read_size) {
        Adt_read_size = Adt_file_size - Adt_file_pos;
      }
    }
    Adt_bit_buf = Adt_buf[Adt_buf_pos++];
    Adt_bit_cnt = 8;
  }
  Adt_bit_cnt -= n;
  return v | (((1 << n) - 1) & (Adt_bit_buf >> Adt_bit_cnt));
}

/* Reads a gamma-coded number: n zero bits, a one, then n bits. */
long Get_gamma(void) {
  long i;
  long n;
  long v;
  long b;

  n = 0;
  v = 1;
  while (!Get_bit()) {
    n++;
  }
  for (i = 0; i < n; i++) {
    b = Get_bit();
    v = (v << 1) + b;
  }
  return v;
}

/* Walks the decode tree down to a symbol. */
long Get_symbol(HUFF *p, long node) {
  do {
    if (Get_bit()) {
      node = p->pNode[node].R;
    } else {
      node = p->pNode[node].L;
    }
  } while (node >= p->n);
  return node;
}

/* Reserves the tree, code and count tables of p in the work buffer. */
void Huff_alloc(HUFF *p) {
  p->pNode = (HUFF_NODE *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * 2 * sizeof(HUFF_NODE);
  p->pCode = (HUFF_CODE *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * sizeof(HUFF_CODE);
  p->pFreq = (ulong *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * 4;
}

void Huff_init(HUFF *p) {
  ulong i;

  for (i = 0; i < p->n; i++) {
    p->pFreq[i] = 0;
    p->pCode[i].Len = 0;
    p->pCode[i].Code = 0;
    p->pNode[i].Freq = 0;
    p->pNode[i].L = -1;
    p->pNode[i].R = -1;
    p->pNode[i].Parent = -1;
  }
  for (; i < p->n * 2; i++) {
    p->pNode[i].Freq = 0;
    p->pNode[i].L = -1;
    p->pNode[i].R = -1;
    p->pNode[i].Parent = -1;
  }
}

/* Assigns the codes from the code lengths. */
void Make_code(HUFF *p) {
  long Start[18];
  long i;
  long j;

  for (i = 0; i < 18; i++) {
    Start[i] = 0;
  }
  Start[1] = 0;
  for (i = 1; i <= 16; i++) {
    Start[i + 1] = (Start[i] + Adt_len_cnt[i]) << 1;
  }
  for (i = 0; i < 18; i++) {
    for (j = 0; j < p->n; j++) {
      if (i == p->pCode[j].Len) {
        p->pCode[j].Code = Start[i]++;
      }
    }
  }
}

void Adt_table_read(void) {
  ushort Len[0x200];
  long Root;
  long Zero;
  long Cnt;
  long i;
  long Prev;
  long j;
  long Flag;

  Prev = 0;
  for (i = 0; i < Adt_huff_len.n; i++) {
    if (Get_bit()) {
      Adt_huff_len.pCode[i].Len = Prev ^ Get_gamma();
    } else {
      Adt_huff_len.pCode[i].Len = Prev;
    }
    Prev = Adt_huff_len.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_len.n; i++) {
    if (Adt_huff_len.pCode[i].Len > 16) {
      DPRINTF("HUFMAN DECODE FAILED0 %d %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_len.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_len);
  Root = Adt_tree_make(&Adt_huff_len);
  for (i = 0; i < Adt_huff_sym.n; i++) {
    Len[i] = 0;
  }
  Flag = Get_bit();
  i = 0;
  while (i < Adt_huff_sym.n) {
    if (Flag) {
      Cnt = Get_gamma();
      for (j = 0; j < Cnt; j++) {
        Len[i + j] = Get_symbol(&Adt_huff_len, Root);
      }
      i += Cnt;
      Flag = 0;
    } else {
      Zero = Get_gamma();
      for (j = 0; j < Zero; j++) {
        Len[i + j] = 0;
      }
      i += Zero;
      Flag = 1;
    }
  }
  Prev = 0;
  for (i = 0; i < Adt_huff_sym.n; i++) {
    Adt_huff_sym.pCode[i].Len = Prev ^ Len[i];
    Prev = Adt_huff_sym.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_sym.n; i++) {
    if (Adt_huff_sym.pCode[i].Len > 16) {
      DPRINTF("HUFMAN DECODE FAILED1 %d %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_sym.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_sym);
  Prev = 0;
  for (i = 0; i < Adt_huff_dist.n; i++) {
    if (Get_bit()) {
      Adt_huff_dist.pCode[i].Len = Prev ^ Get_gamma();
    } else {
      Adt_huff_dist.pCode[i].Len = Prev;
    }
    Prev = Adt_huff_dist.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_dist.n; i++) {
    if (Adt_huff_dist.pCode[i].Len > 16) {
      DPRINTF("HUFMAN DECODE FAILED2 %d %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_dist.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_dist);
}

void Adt_unpack(void) {
  long Len;
  long Byte;
  ulong i;
  long Root_sym;
  long Root_dist;
  long Sym;
  long Win_pos;
  long Pos;

  Adt_huff_len.unk0 = 8;
  Adt_huff_len.n = 0x10;
  Huff_alloc(&Adt_huff_len);
  Adt_huff_sym.unk0 = 8;
  Adt_huff_sym.n = 0x200;
  Huff_alloc(&Adt_huff_sym);
  Adt_huff_dist.unk0 = 8;
  Adt_huff_dist.n = 0x10;
  Huff_alloc(&Adt_huff_dist);
  Huff_init(&Adt_huff_len);
  Huff_init(&Adt_huff_sym);
  Huff_init(&Adt_huff_dist);
  DPRINTF("--- decode - start ---\n");
  for (Pos = 0; Pos < sizeof(Adt_window); Pos++) {
    Adt_window[Pos] = 0;
  }
  DPRINTF("decode start\n");
  Len = 0;
  Win_pos = 0;
  for (;;) {
    Adt_block_size = Get_bits(8);
    Adt_block_size |= Get_bits(8) << 8;
    if (Adt_block_size == 0) {
      break;
    }
    Adt_table_read();
    Root_sym = Adt_tree_make(&Adt_huff_sym);
    Root_dist = Adt_tree_make(&Adt_huff_dist);
    for (i = 0; i < Adt_block_size; i++) {
      Sym = Get_symbol(&Adt_huff_sym, Root_sym);
      if (Sym < 0x100) {
        pAdt_dst[Adt_dst_pos++] = Sym;
        Adt_window[Win_pos++] = Sym;
        Win_pos &= 0x3fff;
      } else {
        Len = Sym - 0xfd;
        Sym = Get_symbol(&Adt_huff_dist, Root_dist);
        Pos = Sym;
        if (Pos != 0) {
          Pos = (1 << (Pos - 1)) + Get_bits(Pos - 1);
        }
        Pos = (Win_pos - Pos - 1) & 0x3fff;
        while (--Len >= 0) {
          Byte = Adt_window[Pos++];
          pAdt_dst[Adt_dst_pos++] = Byte;
          Adt_window[Win_pos++] = Byte;
          Win_pos &= 0x3fff;
          Pos &= 0x3fff;
        }
      }
    }
  }
  DPRINTF("--- decode - finish ---\n");
}

long Adt_load(char *pName, void *pBuf, ulong Mode) {
  DPRINTF("--- decode_lzsh - %s %d --- \n", pName, Mode);
  Adt_mem_flg = 0;
  D_lzsh5_94D8 = 0;
  D_lzsh5_94DC = 0;
  Adt_bit_buf = 0;
  D_lzsh5_94E4 = 0;
  Adt_bit_cnt = 0;
  D_lzsh5_89A0 = 8;
  D_lzsh5_94EC = 0;
  D_lzsh5_89A4 = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pBuf;
  Adt_file_pos = 0;
  memset(Adt_buf, 0, 0x8000);
  memset(Adt_huff_buf, 0, 0x8000);
  if (!DVDOpen(pName, &Adt_fi)) {
    DPRINTF("FILE NOT FOUND!!!!!!!!!!!!!!!!!!!!!!\n");
    return 0;
  }
  Adt_file_size = (&Adt_fi)->length;
  if (Adt_file_size > 0x8000) {
    Adt_read_size = 0x8000;
  } else {
    Adt_read_size = Adt_file_size - 4;
  }
  Adt_read_size = (Adt_read_size + 0x1f) & ~0x1f;
  DPRINTF("FILE SIZE %d READ SIZE %d\n", Adt_file_size, Adt_read_size);
  DPRINTF("--- first chunk read ---\n");
  if ((Adt_buf_size = Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, 4, 0)) < 0) {
    DPRINTF("read failed.\n");
    DVDClose(&Adt_fi);
  } else {
    Adt_file_pos += Adt_buf_size + 4;
    if (Adt_file_size < Adt_file_pos + Adt_read_size) {
      Adt_read_size = Adt_file_size - Adt_file_pos;
    }
    Adt_unpack();
    DVDClose(&Adt_fi);
    DPRINTF("--- decode_lzsh - finish ---\n");
    return Adt_dst_pos;
  }
  return 0;
}

/* Unused: only its strings are left. */
long Adt_load_ofs(char *pName, void *pBuf, ulong Ofs, ulong Mode) {
  DPRINTF("--- decode_lzsh_offset - %s %x %d %d ---\n", pName, Ofs, Mode);
  Adt_mem_flg = 0;
  D_lzsh5_94D8 = 0;
  D_lzsh5_94DC = 0;
  Adt_bit_buf = 0;
  D_lzsh5_94E4 = 0;
  Adt_bit_cnt = 0;
  D_lzsh5_89A0 = 8;
  D_lzsh5_94EC = 0;
  D_lzsh5_89A4 = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pBuf;
  Ofs += 4;
  Adt_read_size = Dvd_part_read(pName, Adt_buf, Ofs, 0x7fff, 0);
  Adt_buf_size = Adt_read_size;
  Adt_unpack();
  DPRINTF("--- decode_lzsh_offset - finish ---\n");
  return Adt_dst_pos;
}

long Adt_unpack_mem(void *pSrc, void *pDst) {
  Adt_mem_flg = 1;
  Adt_src_pos = 0;
  D_lzsh5_94D8 = 0;
  D_lzsh5_94DC = 0;
  Adt_bit_buf = 0;
  D_lzsh5_94E4 = 0;
  Adt_bit_cnt = 0;
  D_lzsh5_89A0 = 8;
  D_lzsh5_94EC = 0;
  D_lzsh5_89A4 = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pDst;
  pAdt_src = pSrc;
  Adt_src_pos += 4;
  Adt_unpack();
  return Adt_dst_pos;
}
