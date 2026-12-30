#ifndef BYTEORDER_H
#define BYTEORDER_H

#include "types.h"

/* Packs a PlayStation color word: red in the low byte. */
#define RGB24(r, g, b) ((b) << 16 | (g) << 8 | (r))

ushort Swap16(ushort x);
ulong Swap32(ulong x);
ulong Swap_half32(ulong x);
ushort Get_le16(void *p);
ulong Get_le32(void *p);
ushort Load_le16(uchar *p);
ulong Load_le32(uchar *p);

#endif
