#ifndef SCE1_H
#define SCE1_H

#include "types.h"

struct SCE_TASK;

ulong Nop(struct SCE_TASK *pSce);
ulong Evt_end(struct SCE_TASK *pSce);
ulong Evt_next(struct SCE_TASK *pSce);
ulong Evt_chain(struct SCE_TASK *pSce);
ulong Evt_exec(struct SCE_TASK *pSce);
ulong Evt_skip_set(struct SCE_TASK *pSce);
ulong Evt_kill(struct SCE_TASK *pSce);
ulong Ifel_ck(struct SCE_TASK *pSce);
ulong Else_ck(struct SCE_TASK *pSce);
ulong Endif(struct SCE_TASK *pSce);
ulong Sleep(struct SCE_TASK *pSce);
ulong Sleeping(struct SCE_TASK *pSce);
ulong Wsleep(struct SCE_TASK *pSce);
ulong Wsleeping(struct SCE_TASK *pSce);
ulong For(struct SCE_TASK *pSce);
ulong For2(struct SCE_TASK *pSce);
ulong Next(struct SCE_TASK *pSce);
ulong While(struct SCE_TASK *pSce);
ulong Ewhile(struct SCE_TASK *pSce);
ulong Do(struct SCE_TASK *pSce);
ulong Edwhile(struct SCE_TASK *pSce);
ulong Switch(struct SCE_TASK *pSce);
ulong Case(struct SCE_TASK *pSce);
ulong Default(struct SCE_TASK *pSce);
ulong Eswitch(struct SCE_TASK *pSce);
ulong Goto(struct SCE_TASK *pSce);
ulong Gosub(struct SCE_TASK *pSce);
ulong Return(struct SCE_TASK *pSce);
ulong Break(struct SCE_TASK *pSce);
ulong Break_point(struct SCE_TASK *pSce);
ulong Work_copy(struct SCE_TASK *pSce);
ulong Save(struct SCE_TASK *pSce);
ulong Copy(struct SCE_TASK *pSce);
ulong Calc(struct SCE_TASK *pSce);
ulong Calc2(struct SCE_TASK *pSce);
ulong Member_set(struct SCE_TASK *pSce);
ulong Member_set2(struct SCE_TASK *pSce);
ulong Member_copy(struct SCE_TASK *pSce);
ulong Member_cmp(struct SCE_TASK *pSce);
ulong Member_calc(struct SCE_TASK *pSce);
ulong Member_calc2(struct SCE_TASK *pSce);
ulong Sce_fade_set(struct SCE_TASK *pSce);
ulong Work_set(struct SCE_TASK *pSce);
ulong Speed_set(struct SCE_TASK *pSce);
ulong Add_speed(struct SCE_TASK *pSce);
ulong Add_aspeed(struct SCE_TASK *pSce);
ulong Add_cam_speed(struct SCE_TASK *pSce);
ulong Ck(struct SCE_TASK *pSce);
ulong Set(struct SCE_TASK *pSce);
ulong Cmp(struct SCE_TASK *pSce);
ulong Sce_rnd(struct SCE_TASK *pSce);
ulong Cut_chg(struct SCE_TASK *pSce);
ulong Cut_old(struct SCE_TASK *pSce);
ulong Cut_auto(struct SCE_TASK *pSce);
ulong Cut_replace(struct SCE_TASK *pSce);
ulong Cut_be_set(struct SCE_TASK *pSce);
ulong Pos_set(struct SCE_TASK *pSce);
ulong Dir_set(struct SCE_TASK *pSce);
ulong Sce_rumble_pulse(struct SCE_TASK *pSce);
ulong Sce_rumble_set(struct SCE_TASK *pSce);
ulong Sce_rumble_ramp(struct SCE_TASK *pSce);
ulong Rbj_set(struct SCE_TASK *pSce);
ulong Message_on(struct SCE_TASK *pSce);
ulong Message_off(struct SCE_TASK *pSce);
ulong Rain_set(struct SCE_TASK *pSce);
ulong Sce_shake_on(struct SCE_TASK *pSce);
ulong Sce_line_start(struct SCE_TASK *pSce);
ulong Sce_line_main(struct SCE_TASK *pSce);
ulong Sce_line_end(struct SCE_TASK *pSce);
ulong Se_on(struct SCE_TASK *pSce);
ulong Sce_bgm_control(struct SCE_TASK *pSce);
ulong Xa_on(struct SCE_TASK *pSce);
ulong Sce_espr_kill2(struct SCE_TASK *pSce);
ulong Sce_snd_set(struct SCE_TASK *pSce);
ulong Sce_snd_ck(struct SCE_TASK *pSce);
ulong Keep_Item_ck(struct SCE_TASK *pSce);
ulong Sce_key_ck(struct SCE_TASK *pSce);
ulong Sce_trg_ck(struct SCE_TASK *pSce);
ulong Sca_id_set(struct SCE_TASK *pSce);

#endif
