#ifndef EM_FUNC_H
#define EM_FUNC_H

#include "types.h"

struct ENEMY_WORK;

/* Functions the enemy files call, with the definitions' types. */

/* em_sub.c */
void Add_speedXZ(struct ENEMY_WORK *pEm, long muki);
uchar Cdir_ck(struct ENEMY_WORK *pEm, struct ENEMY_WORK *pT);
void Em_dead_flg_on(struct ENEMY_WORK *pEm);
void Em_hit_y_set(struct ENEMY_WORK *pEm, ulong Top, ulong Under);
void Goto00(struct ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir);
long Goto00_ck(struct ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir);
void Goto01(struct ENEMY_WORK *pEm, short Dir, short Add_dir);
void Rot_neck_em(struct ENEMY_WORK *pPm, short Cdir_y);
void Set_base_pos(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
void Null_pos_set(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
void Spd_get(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
void Spd_get_hokan(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);

/* joint.c */
void Sway_set(struct ENEMY_WORK *pEm, short max, short spd, long flg);
ulong Joint_move(struct ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);
ulong Joint_move2(struct ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);
ulong PartsWork_link(struct ENEMY_WORK *pEm, ulong Packet_top, ulong *pKan_t_ptr);

/* em_sce.c */
void Em_Scenario(struct ENEMY_WORK *pEm, ulong Kan, ulong Seq);

/* sca.c */
ulong Sca_get_area(long X, long Z);

/* player.c */
ulong Pl_life_down(long Dm, ulong Mode);

/* SND.c */
void Snd_se_enem(ulong Id, void *pEm);

#endif
