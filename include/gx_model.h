#ifndef GX_MODEL_H
#define GX_MODEL_H

#include "types.h"

struct ENEMY_WORK;
struct GXM_DRAW;
struct GXM_TMD;
struct OM_WORK;

long Gxm_strip_draw(void *p0, struct GXM_TMD *t, long a, long b, long c);
void Gxm_char_draw_req(struct ENEMY_WORK *p, long a, long b, long c);
void Gxm_om_draw_req(struct OM_WORK *pw, long a, long b, long c);
void Gxm_char_draw_call(struct GXM_DRAW *d);
void Gxm_om_draw_call(struct GXM_DRAW *d);
void Gxm_prepass_draw(struct GXM_DRAW **pp);
long Gxm_mtx_set(float (*a)[4], float (*b)[4]);
long Gxm_file_draw(long a, long b, float (*m)[4]);
long Gxm_sel_draw(long a, long b, float (*m)[4]);
void Gxm_skin_draw(void *pEm0, void *p0, long a, long b, float (*m)[4], long c);

#endif
