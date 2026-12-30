#ifndef ROOT_CK_H
#define ROOT_CK_H

#include "types.h"
#include "gte_types.h"

struct ENEMY_WORK;
struct ROOT_EM;
struct ROOT_PARTS;

uchar Guide_check(short target_x, short target_z, uchar Flg);
uchar Rnd_area(void);
uchar Root_ck(struct ENEMY_WORK *pEm, VECTOR *Dest, uchar Dest_area, uchar Mode);
void Sa_dat_set(struct ROOT_EM *pEm, ulong *pData);
void Sa_parts_allmv(struct ROOT_EM *pEm, struct ROOT_PARTS *pParts);
void Sa_parts_vtx_morph(struct ROOT_EM *pEm, struct ROOT_PARTS *pParts);

extern uchar Subpl_walk[20][2];
extern uchar Subpl_back[20][2];
extern uchar Subpl_dir[20][2];
extern uchar Subpl_ato[20][2];
extern uchar Subpl_run[20][2];

#endif
