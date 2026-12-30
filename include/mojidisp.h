#ifndef MOJIDISP_H
#define MOJIDISP_H

#include "types.h"

/* Mess_set attributes */
#define MESA_PROP 0x100      /* proportional text (Mess_set always sets it) */
#define MESA_NO_FAST 0x200   /* holding A or B does not speed the text up */
#define MESA_SRC 0x3000      /* mask of the MESA_SRC_* values: where the text comes from */
#define MESA_SRC_SYS 0       /* the system messages (mess_u_data) */
#define MESA_SRC_SUB 0x1000  /* the status screen's messages (mess_sub_data) */
#define MESA_SRC_ROOM 0x2000 /* the room's messages */
#define MESA_SRC_PTR 0x3000  /* the text passed in, shown at Pos_xy */

void Moji_init(void);
void Moji_mode_init(void);
void Moji_trans_main(void);
void Print_mode_set(uchar Mode, uchar Hi, ushort Lo);
void Print8(ushort X, ushort Y, char *fmt, ...);
void Print14_col(ushort X, ushort Y, uchar Col, char *fmt, ...);
long Mess_set(ulong Pos_xy, ushort Attr, uchar *pMess, ulong Stop_data);

extern uchar mess_u_data[0x7A8];
extern ushort mess_u_ofs[0x48];

#endif
