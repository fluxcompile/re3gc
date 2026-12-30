#ifndef SUB_BGM_H
#define SUB_BGM_H

#include "types.h"

long get_sbb_mode(void);
long get_sbb_no(long no);
long update_sbb(long no);
long SndLoadStream(long no);
long SndCloseStream(void);
long get_sbb_vol(long no, long *pBase, long *pVol);
long get_sbb_vol_save(long no);
long set_sbb_vol(long no, long base, long vol);
long set_sbb_pan(long no, long pan);
long clear_sbb_flag(long no);
ulong check_sbb(long no);
long play_sbb(long no);
long stop_sbb(long no);

#endif
