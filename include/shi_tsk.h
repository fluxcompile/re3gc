#ifndef SHI_TSK_H
#define SHI_TSK_H

#include "types.h"
#include "gx_types.h"

struct D_EM_WORK;
struct GC_MISC_CARD;
struct GC_MISC_TASK;
struct GC_MISC_V3;

void Camera_pos_set(long a, long *pV0, long *pV1);
struct GC_MISC_TASK *Camera_ortho_task_set(void);
struct GC_MISC_TASK *Camera_persp_task_set(long arg);
void Camera_fov_set(long a, ushort b);
void Tim_test_task_set(void);
long Floor_draw_task(long *p, ulong flag);
char *Em_name_get(ulong i);
void *Dbg_menu_get(void);
long Dbg_menu_task(long *p, ulong flag);
void Light_amb_set(uchar r, uchar g, uchar b, uchar a);
GXColor *Light_amb_get(void);
void Light_mtx_save(ulong No);
void Light_mtx_set(long No, void *a, void *b);
void Light_data_set(long No, long Flg);
void Light_data_set_raw(long No, long Flg);
void Light_amb_load(ulong No, long Set);
void Light_gx_load(void *m, struct GC_MISC_V3 *pV0, struct GC_MISC_V3 *pV1, struct GC_MISC_V3 *pV2);
void Key_trans_dbg(void);
long Test_em_trans(ulong Arg, long After);
void Test_em_add(struct D_EM_WORK *pEm);
void Test_em_del(struct D_EM_WORK *pEm);
long Test_em_set(ulong Arg, uchar Id);
void Light_disp(ulong Flg, float x, float y, float z);
void Em_axis_disp(struct D_EM_WORK *pEm, long a);
ulong Room_id_get(long a);
long Card_test_task(struct GC_MISC_CARD *p, ulong flag);
ulong Tmd_swap(ulong pTmd);

#endif
