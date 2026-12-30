#ifndef MC_INFO_H
#define MC_INFO_H

#include "types.h"

/* Memory card file header. */
typedef struct MC_INFO {
  char Title[32];         /* 0x000 */
  char Comment[32];       /* 0x020 */
  char Text[0x100];       /* 0x040 */
  long nIcons;            /* 0x140 */
  ulong flags;            /* 0x144 */
  void *banner;           /* 0x148 */
  void *bannerTlut;       /* 0x14C */
  void *icon[8];          /* 0x150 */
  void *iconTlut;         /* 0x170 */
} MC_INFO;

#endif
