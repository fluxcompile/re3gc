#ifndef SUB_H
#define SUB_H

#include "types.h"
#include "gte_types.h"

struct HIT_BOX;
struct LIGHT_DATA;
struct ROOM_CCUT;

uchar Rnd(void);
long File_load(char *name, void *dst);
void Flg_on(ulong *p, ulong x);
void Flg_off(ulong *p, ulong x);
ulong Flg_ck(ulong *p, ulong x);
void Record_save(void);
void Record_load(void);
void Vram_clr(void *p);
long File_load_prio(char *name, void *dst);
long File_load_part(char *name, void *dst, ulong ofs, long size);
void Mapping_tim(uchar *p);
void fn_8013FA70(void);
void fn_8013FA88(void);
void fn_8013FAA0(long a, long b, long c, long d);
ulong Hit_ck_point4(VECTOR *p, struct ROOM_CCUT *cp);
ulong Hit_ck_box(long *p, struct HIT_BOX *q);
void Rot_vector(short dir, SVECTOR *p, SVECTOR *q);
void Rot_add_matrix(long *pPos, short *pDir, MATRIX *pM, SVECTOR *Add_dir);
void Set_view(long *pVp, long *pVr);
void Set_light(long *pPos);
void Light_cut_set(void);
void Light_set(struct LIGHT_DATA *pD, long *pPos);
struct LIGHT_DATA *Light_data_get(long *pPos);
void fn_801404E8(uchar *p);
void Record_card_save(void);
void Snd_r000_load(void);

extern uchar St_mix_tbl[0x3F0];
extern uchar St_inspect_tbl[0x10];
extern uchar Tama_id_tbl[0x30];
extern uchar St_mix_bonus_tbl[0xC8];
extern uchar Ecg_normal_tbl[0xA0];
extern uchar Ecg_caution0_tbl[0xA0];
extern uchar Ecg_caution1_tbl[0xA0];
extern uchar Ecg_danger_tbl[0xA0];
extern uchar Ecg_poison_tbl[0xA0];

#endif
