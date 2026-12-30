#ifndef OM_H
#define OM_H

#include "types.h"

struct ENEMY_WORK;
struct OM_ATD;
struct OM_CC_PARTS;
struct OM_CC_WORK;
struct OM_HIT;
struct OM_WORK;

void Om_init(struct OM_WORK *pOm, ulong pTmd);
void Tex_chg_init(ulong Col_wk_no, struct OM_CC_PARTS *pCcp);
void Col_chg_init(ulong Col_wk_no, struct OM_CC_PARTS *pCcp);
void Om_move(void);
void Om_trans(void);
void Em_drop_item(struct ENEMY_WORK *pEm, ulong Arg);
long Om_ck_oba(struct ENEMY_WORK *pEm, ulong W, ulong Mask, struct OM_ATD *pAt);
ulong Oba_box_ofs(struct OM_ATD *pAt, ulong Unused, struct OM_HIT *pHit);

extern struct OM_CC_WORK Cc_work;

#endif
