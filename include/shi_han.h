#ifndef SHI_HAN_H
#define SHI_HAN_H

#include "types.h"
#include "gte_types.h"
#include "gx_types.h"
#include "os_types.h"

struct SHI_CAMERA;
struct SHI_TBL;
struct SHI_WORK;

/* An entry of a debug menu's table (Shi_tbl_init). */
typedef struct SHI_TBL_ENT {
  short Work[2];           /* 0x00: a countdown, a selection, a count */
  long Val;                /* 0x04: the item's value */
  float unk8;              /* 0x08 */
  void *pData;             /* 0x0C: a task or a list of names */
} SHI_TBL_ENT;

long Dbg_frame_wait(long wait);
void *Dbg_work_get(char type, ulong idx);
long Dvd_err_loop(void);
void Vec_print(Vec *v);
void Vec_clr(Vec *v);
void Mtx_copy(void *a, void *b);
void Matrix_copy(MATRIX *src, MATRIX *dst);
void Matrix_to_mtx(MATRIX *m, Mtx dst);
void Mtx_axis_get(Mtx m, uchar axis, Vec *v);
void Mtx_trans_clr(Mtx m);
void Mtx_trans_vec_set(Vec *v, Mtx m);
void Mtx_trans_set(float x, float y, float z, Mtx m);
void Mtx_trans_copy(Mtx src, Mtx dst);
void Svec_set(SVECTOR *v, short x, short y, short z);
long Vec_normalize(Vec *dst, Vec *v, uchar axis);
long Shi_tbl_init(struct SHI_TBL *p, long n);
long Shi_tbl_free(struct SHI_TBL *p);
void Shi_menu_work_init(struct SHI_WORK *p, void (*a)(struct SHI_WORK *p), short w, short h);
long Shi_menu_ud_sel(long *p, long step, long max);
long Shi_menu_lr_clamp(long *p, long step, long max);
long Shi_menu_lr_sel(long *p, long step, long max);
long Shi_menu_ud_sel_dpad(long *p, long step, long max);
long Shi_menu_lr_sel_dpad(long *p, long step, long max);
long Shi_menu_trg_flg_on(ulong *p, ulong mask, ulong bits);
long Shi_menu_trg_flg_off(ulong *p, ulong mask, ulong bits);
long Shi_menu_print(struct SHI_WORK *p);
void Video_rmode_dbg_set(GXRenderModeObj *rmode);
GXRenderModeObj *Video_rmode_get(long which);
long Dir_select(char *out, char *ext, long flags);
void func_153248(void);
void func_15324C(void);
long Usb_load(void *pStat, void *pBuf, void *pSize);
long Usb_save(void *pStat, long a, long b, long c);
void Dir_exit(void);
void Camera_init(struct SHI_CAMERA *cam, ushort a);
void Camera_param_set(struct SHI_CAMERA *cam, float *a, float *b, float *c, float f1, float f2);
Mtx *Camera_view_mtx_get(struct SHI_CAMERA *cam);
Mtx *Camera_mtx_get(char axis);
void Camera_rot_move(struct SHI_CAMERA *cam);
void Camera_pos_move(struct SHI_CAMERA *cam);
void Camera_persp_view_set(struct SHI_CAMERA *cam, long a);
void Camera_persp_set(struct SHI_CAMERA *cam);
void Camera_ortho_view_set(struct SHI_CAMERA *cam, long a);
void Camera_ortho_set(struct SHI_CAMERA *cam);
void Rot_to_axis(float *dst, float *src);
void Axis_to_mtx(float *q, Mtx m);
float Camera_depth_get(long z, long id);
void Pos_to_screen(VECTOR *pos, long *pXy, long *pZ);
void Shi_init(void);
void Shi_exit(void);
void *Light_mtx_get(ulong i);
void *Light_col_mtx_get(ulong i);
void Dvd_log_add(DVDFileInfo *fi, char *file, long line);
long Dvd_read(DVDFileInfo *fi, void *addr, long len, long offset, void *cb);
long Dvd_status_ck(void);

extern struct SHI_CAMERA *pCam_now;

#endif
