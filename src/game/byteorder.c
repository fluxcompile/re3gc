#include "types.h"
#include "byteorder.h"

ushort Swap16(ushort x) {
  return ((x >> 8) & 0xFF) | ((x << 8) & 0xFF00);
}

ulong Swap32(ulong x) {
  return (x << 24) | (((x << 8) & 0xFF0000) | ((x >> 24) | ((x >> 8) & 0xFF00)));
}

ulong Swap_half32(ulong x) {
  return (x >> 16) | (x << 16);
}

ushort Get_le16(void *p) {
  uchar *q = p;

  return (q[1] << 8) | q[0];
}

ulong Get_le32(void *p) {
  uchar *q = p;

  return q[0] | ((q[1] << 8) | ((q[3] << 24) | (q[2] << 16)));
}

ushort Load_le16(uchar *p) {
  return (p[1] << 8) | p[0];
}

ulong Load_le32(uchar *p) {
  return p[0] | ((p[1] << 8) | ((p[3] << 24) | (p[2] << 16)));
}
