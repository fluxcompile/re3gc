#ifndef SCE2_H
#define SCE2_H

#include "types.h"

struct SCE_TASK;

ulong Om_sca_off(struct SCE_TASK *pSce);
ulong Om_sca_reverse(struct SCE_TASK *pSce);
ulong Light_pos_set2(struct SCE_TASK *pSce);
ulong Light_kido_set2(struct SCE_TASK *pSce);
ulong Light_color_set2(struct SCE_TASK *pSce);
ulong Sce_item_space_ck(struct SCE_TASK *pSce);
ulong Dir_ck(struct SCE_TASK *pSce);
ulong Sce_pl_dead_on(struct SCE_TASK *pSce);
ulong Door_aot_set(struct SCE_TASK *pSce);
ulong Door_aot_set_4p(struct SCE_TASK *pSce);
ulong Aot_set(struct SCE_TASK *pSce);
ulong Aot_set_4p(struct SCE_TASK *pSce);
ulong Aot_reset(struct SCE_TASK *pSce);
ulong Aot_on(struct SCE_TASK *pSce);
ulong Sce_espr_on(struct SCE_TASK *pSce);
ulong Sce_espr_on2(struct SCE_TASK *pSce);
ulong Sce_espr3d_on(struct SCE_TASK *pSce);
ulong Sce_espr3d_on2(struct SCE_TASK *pSce);
ulong Sce_espr_kill(struct SCE_TASK *pSce);
ulong Sce_espr_kill_id(struct SCE_TASK *pSce);
ulong Sce_espr_kill_mat(struct SCE_TASK *pSce);
ulong Sce_espr_control(struct SCE_TASK *pSce);
ulong Obj_model_set(struct SCE_TASK *pSce);
ulong Mizu_div_set(struct SCE_TASK *pSce);
ulong Sce_em_set(struct SCE_TASK *pSce);
ulong Plc_motion(struct SCE_TASK *pSce);
ulong Plc_mot_num(struct SCE_TASK *pSce);
ulong Plc_dest(struct SCE_TASK *pSce);
ulong Plc_gun(struct SCE_TASK *pSce);
ulong Plc_gun_eff(struct SCE_TASK *pSce);
ulong Plc_neck(struct SCE_TASK *pSce);
ulong Plc_ret(struct SCE_TASK *pSce);
ulong Plc_stop(struct SCE_TASK *pSce);
ulong Plc_flg(struct SCE_TASK *pSce);
ulong Plc_rot(struct SCE_TASK *pSce);
ulong Plc_cnt(struct SCE_TASK *pSce);
ulong Splc_ret(struct SCE_TASK *pSce);
ulong Splc_sce(struct SCE_TASK *pSce);
ulong Plc_sce(struct SCE_TASK *pSce);
ulong Item_aot_set(struct SCE_TASK *pSce);
ulong Item_aot_set_4p(struct SCE_TASK *pSce);
ulong Kage_set(struct SCE_TASK *pSce);
ulong Super_set(struct SCE_TASK *pSce);
ulong Weapon_chg(struct SCE_TASK *pSce);
ulong Sce_weapon_set(struct SCE_TASK *pSce);
ulong Spl_weapon_chg(struct SCE_TASK *pSce);
ulong Sce_status_on(struct SCE_TASK *pSce);
ulong Flr_set(struct SCE_TASK *pSce);
ulong Sce_Item_lost(struct SCE_TASK *pSce);
ulong Sce_spl_set(struct SCE_TASK *pSce);
ulong Sce_espr_on3(struct SCE_TASK *pSce);
ulong Sce_parts_bomb(struct SCE_TASK *pSce);
ulong Sce_parts_down(struct SCE_TASK *pSce);
ulong Sce_item_timer_set(struct SCE_TASK *pSce);
ulong Sce_rdt40_flg_set(struct SCE_TASK *pSce);
ulong Sce_main_254_set(struct SCE_TASK *pSce);
ulong Parts_set(struct SCE_TASK *pSce);
ulong Em_reset(struct SCE_TASK *pSce);
ulong Sce_room_hist_set(struct SCE_TASK *pSce);
ulong Sce_pl_free_ck(struct SCE_TASK *pSce);
ulong Sce_plw_set(struct SCE_TASK *pSce);
ulong Sce_status_set(struct SCE_TASK *pSce);
ulong Sce_flg_clr(struct SCE_TASK *pSce);

#endif
