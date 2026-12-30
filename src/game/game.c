#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "game_work.h"
#include "pad_key.h"
#include "sce.h"
#include "st_work.h"
#include "byteorder.h"
#include "em_work.h"
#include "be_flg.h"
#include "em_sub.h"
#include "libgte.h"
#include "main.h"
#include "misc_bgm.h"
#include "moji_sub.h"
#include "monitor.h"
#include "pad.h"
#include "psp.h"
#include "room.h"
#include "game_data.h"
#include "moji_work.h"
#include "sys_flg.h"
#include "oba.h"
#include "sub.h"
#include "pl_wep.h"
#include "sound.h"
#include "joint.h"
#include "esp.h"
#include "shi_tsk.h"
#include "mojidisp.h"
#include "status.h"
#include "om.h"
#include "sub_limb.h"
#include "moji.h"
#include "sce0.h"
#include "light.h"
#include "player.h"
#include "trans.h"
#include "door.h"
#include "rain.h"
#include "em_set.h"
#include "spl.h"
#include "sce_at.h"
#include "radar.h"
#include "em_id.h"

/* An enemy work, as far as Tuiseki_save uses it. */
typedef struct GAME_EM {
    u8 pad0[0x46];
    u16 Type;              /* 0x46 */
    u8 pad48[2];
    u8 Id;                 /* 0x4A */
    u8 pad4B[0x81];
    s16 Life;              /* 0xCC */
    u8 padCE[0xFE];
    u32 Free[12];          /* 0x1CC */
} GAME_EM;

void Game_loop(void);
void Gun_light_set(void);
void Gun_light_reset(void);
void Game_init(void);
void Set_door(void);
void Pdemo_set(void);
void Tuiseki_save(void);
void Live_select_main(void);
u32 Live_select_cut_wait(void);
void Live_select_flash(void);
void Live_select_hold(void);

/* Rumble_play data: byte offsets of two programs, then the programs (command, Time, ..., 0xFFFF). */
ushort Live_select_rumble[] = {
    0x4, 0x1C,
    2, 1, 0x60, 2, 2, 3, 0xFF, 3, 1, 2, 2, 0xFFFF,
    2, 2, 0x64, 2, 2, 3, 0xD8, 4, 0xFFFF, 0
};

CARD_SAVE Card_save;

GAME_STATE Game;

GAME_TIMER Game_timer;

char Timer_fmt_min[] = "%2d^";

char Timer_fmt_sec[] = "%d%d.";

char Timer_fmt_frac[] = "%d%d";

char Timer_zero_min[] = " 0^";

char Timer_zero_sec[] = "00.";

char Timer_zero_frac[] = "00";

uchar Live_select[8];

ulong Stop_bak;

void Game_loop(void) {
    GAME_WORK *g;
    ENEMY_WORK *em;
    ENEMY_WORK **pp;
    long n;
    ulong i;
    long dx;
    long dz;
    long px;
    long pz;
    ulong clr_hit;
    ulong clr_move;
    ulong clr_light;

    g = &G;
    Game_init();
    goto Door_in;
    do {
        if (Main.Padoff_stop_flg) {
            goto Draw;
        }
        if (G.System_flg & SYS_TIME_UP) {
            if (Game_timer.Time_cnt == 0x10) {
                if (G.Status_flg & STAT_XA_PLAY) {
                    goto Draw;
                }
                Prog_execute(1, 3);
                G.System_flg |= SYS_DIE_DEMO;
                Moji.Mess_flg = 0;
                Game_timer.Time_cnt = -30000;
            } else {
                Game_timer.Time_cnt++;
            }
            goto Draw;
        }
        switch (Game.Doordemo_flg) {
        case 1:
            if ((Moji.Mess_flg & MESSF_ACTIVE) || Fade_status(0) || (G.Status_flg & STAT_LIVE_SELECT) ||
                (G.System_flg & SYS_LIVE_HOLD)) {
                break;
            }
            G.Stop_flg |= STOP_ALL;
            if (G.pSce_aot_on) {
                G.System_flg |= SYS_DOOR_FADE;
                Fade_off(0);
            }
            G.System_flg |= SYS_ROOM_CHG;
            Bg_set_mode(1, 0);
            Stop_bak = g->Stop_flg = 0;
            Set_door();
        Door_in:
            if (G.System_flg & SYS_DEMO) {
                *(ulong *)Random = *(ulong *)(Game.Tbl + 0x714);
                G.Sce_random = *(short *)(Game.Tbl + 0x718);
                Sce.Rnd_ctr = 0;
            }
            g->pEm = (ENEMY_WORK *)g->Player;
            *(ulong *)&((ENEMY_WORK *)g->Player)->Routine_0 = 0;
            pl_bow_reset(g->pEm);
            Player_move((ENEMY_WORK *)g->Player);
            G.System_flg &= ~SYS_ROOM_CHG;
            Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 6);
            Game.Doordemo_flg = 0;
        }
        switch (Game.Status_on) {
        case 1:
            if ((Moji.Mess_flg & MESSF_ACTIVE) || Fade_status(0) || (G.Status_flg & STAT_LIVE_SELECT) ||
                (G.System_flg & SYS_LIVE_HOLD)) {
                break;
            }
            G.Stop_flg |= STOP_ALL;
            Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 6);
            Game.Status_on = 2;
        case 2:
            if (!(Fade_status(0) & 4)) {
                break;
            }
            Task_sleep(2);
            Main.Fade[0].Rtn = 0;
            Stop_bak = g->Stop_flg = 0;
            G.System_flg |= SYS_ROOM_CHG;
            if (G.Status_flg & STAT_STATUS_SCREEN) {
                Task_execute(1, Status);
                Task_sleep(1);
                G.Status_flg &= ~STAT_STATUS_SCREEN;
                Stop_bak = Game.Stop_bak;
                Game.Stop_bak = 0;
            }
            if (G.System_flg & SYS_CONFIG) {
                G.Byte_2115 = 0;
                Prog_execute(1, 4);
                Task_sleep(1);
                G.System_flg &= ~SYS_CONFIG;
            }
            if (G.System_flg & SYS_SAVE) {
                Prog_execute(1, 2);
                Stop_bak = Game.Stop_bak;
                Game.Stop_bak = 0;
                Task_sleep(1);
                G.System_flg &= ~SYS_SAVE;
                G.System_flg &= ~SYS_CARD_LOAD;
            }
            g->pEm = (ENEMY_WORK *)g->Player;
            *(ulong *)&((ENEMY_WORK *)g->Player)->Routine_0 = 0;
            Player_move((ENEMY_WORK *)g->Player);
            Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 6);
            Game.Status_on = 3;
            G.System_flg &= ~SYS_ROOM_CHG;
            g->Stop_flg = Stop_bak;
            if (G.Stop_flg & STOP_PAD) {
                g->Key &= (KEY_CONFIRM | KEY_CANCEL);
                g->Key_trg &= (KEY_CONFIRM | KEY_CANCEL);
            }
            break;
        case 3:
            if (!Fade_status(0)) {
                Game.Status_on = 0;
            }
            break;
        }
        if (G.unk2474 & 0x40000000) {
            goto Draw;
        }
        if (G.Status_flg & STAT_RADAR) {
            if (!(Game_timer.Status_flg_old & STAT_RADAR)) {
                *(uchar *)&Radar = 0;
            }
            Radar_main();
        } else if (G.Status_flg & STAT_TIMER) {
            if (G.System_flg & SYS_MERCENARIES) {
                Time_bonus_put();
            }
            if (Game_timer.Time_cnt > 29 || !(Game_timer.Status_flg_old & STAT_TIMER)) {
                Game_timer.Time_cnt = 0;
                Game_timer.Time2 = 8;
                g->Time_limit--;
                if (G.System_flg & SYS_MERCENARIES) {
                    G.Elapsed_sec++;
                }
            }
            if (g->Time_limit < 60) {
                Game_timer.Col = 4;
            } else {
                Game_timer.Col = 0;
            }
            if (Region_ck()) {
                if (g->Time_limit >= 0) {
                    Print_mode_set(0xFF, 0, 0);
                    Print14_col(111, 32, Game_timer.Col, Timer_fmt_min, g->Time_limit / 60);
                    Print14_col(146, 32, Game_timer.Col, Timer_fmt_sec, g->Time_limit % 60 / 10,
                                g->Time_limit % 60 % 10);
                    Print14_col(181, 32, Game_timer.Col, Timer_fmt_frac, 9 - Game_timer.Time_cnt / 3,
                                Game_timer.Time2);
                } else {
                    Print_mode_set(0xFF, 4, 0);
                    Print14(111, 32, Timer_zero_min);
                    Print14(146, 32, Timer_zero_sec);
                    Print14(181, 32, Timer_zero_frac);
                }
            } else if (g->Time_limit >= 0) {
                Print_mode_set(0xFF, 0, 0);
                Print14_col(122, 32, Game_timer.Col, Timer_fmt_min, g->Time_limit / 60);
                Print14_col(146, 32, Game_timer.Col, Timer_fmt_sec, g->Time_limit % 60 / 10,
                            g->Time_limit % 60 % 10);
                Print14_col(170, 32, Game_timer.Col, Timer_fmt_frac, 9 - Game_timer.Time_cnt / 3,
                            Game_timer.Time2);
            } else {
                Print_mode_set(0xFF, 4, 0);
                Print14(122, 32, Timer_zero_min);
                Print14(146, 32, Timer_zero_sec);
                Print14(170, 32, Timer_zero_frac);
            }
            if (g->Time_limit < 0) {
                if (!Game.Doordemo_flg && !Game.Status_on && !Fade_status(0) && !Task_status(1)) {
                    if (Cd.Rtn) {
                        Cd.Rtn = 3;
                    }
                    G.Status_flg &= ~STAT_TIMER;
                    G.System_flg |= SYS_TIME_UP;
                    Game_timer.Time_cnt = 0;
                    Game_timer.Time2 = 0;
                }
                goto Draw;
            }
            if (!Game.Doordemo_flg && !Game.Status_on) {
                Game_timer.Time_cnt++;
                Game_timer.Time2 -= 3;
                if (Game_timer.Time2 < 1) {
                    Game_timer.Time2 = 8;
                }
            }
        }
        Game_timer.Status_flg_old = g->Status_flg;
        if (G.System_flg & SYS_LIVE_HOLD) {
            goto Draw;
        }
        if (G.Status_flg & STAT_LIVE_SELECT) {
            Main.Vloop = 2;
            if (Live_select[1] && G.Cbuf_id) {
                goto Draw;
            }
        }
        if (g->Front_func) {
            g->Front_func();
        }
        if (!(G.Status_flg & STAT_CUT_LOCK)) {
            Cut_check(0);
        }
        g->pEm = (ENEMY_WORK *)g->Player;
        Sce_scheduler();
        if ((G.Status_flg & STAT_LIVE_SELECT) && !Task_status(1)) {
            Task_execute(1, Live_select_main);
        }
        if (!Task_status(1) && !(G.System_flg & SYS_DEMO) && g->Cut_no == g->Next_cut_no && !Main.Bg_chg_flg &&
            !((ENEMY_WORK *)g->Player)->Damage_cnt && !Game.Status_on && !Game.Doordemo_flg && !(Sce.Skip_st & 0xE) &&
            !(Moji.Mess_flg & MESSF_ACTIVE) && !(G.Stop_flg & STOP_PAD) &&
            !(G.System_flg & (SYS_PL_DEAD | SYS_MOVIE)) && !(G.Status_flg & (STAT_EVENT | STAT_STATUS_LOCK))) {
            if (G.Key_trg & KEY_STATUS) {
                G.Status_flg |= STAT_STATUS_SCREEN;
                St.St_type = 0;
            }
            if (G.Key_trg & KEY_MAP) {
                G.Status_flg |= STAT_STATUS_SCREEN;
                St.St_type = 4;
            }
            if ((G.Padd_trg & PADD_START) && !(G.Status_flg & STAT_STATUS_SCREEN)) {
                Snd_se_stad(6, 0, 0, 0);
                G.System_flg |= SYS_CONFIG;
                Game.Stop_bak = g->Stop_flg;
                G.Stop_flg |= STOP_ALL;
                Game.Status_on = 1;
                goto Draw;
            }
            if (G.Status_flg & STAT_STATUS_SCREEN) {
                G.Status_flg |= STAT_STATUS_LOCK;
                Game.Stop_bak = g->Stop_flg;
                G.Stop_flg |= STOP_ALL;
                Game.Status_on = 1;
                if (St.St_type == 4) {
                    Snd_se_stad(9, 0, 0, 0);
                } else {
                    Snd_se_stad(6, 0, 0, 0);
                }
                goto Draw;
            }
        }
        fn_8013FA70();
        g->Room_enemy_flg &= ~0xFF00;
        if (!(G.Stop_flg & STOP_ENEMY)) {
            px = ((ENEMY_WORK *)g->Player)->Pos_x;
            pz = ((ENEMY_WORK *)g->Player)->Pos_z;
            clr_hit = ~(BE_DODGE_AIM | BE_SHOVE);
            clr_move = ~0xC0000000;
            for (pp = &g->pEnemy[1]; pp != g->pEnemy_end; pp++) {
                em = *pp;
                g->pEm = em;
                em->Be_flg &= clr_hit;
                if ((em->Be_flg & BE_ACTIVE) && !(em->Type & TYPE_NO_MOVE)) {
                    dx = (em->Pos_x - px) >> 1;
                    dz = (em->Pos_z - pz) >> 1;
                    em->L_pl = SquareRoot0(dx * dx + dz * dz) * 2;
                    g->Em_move_tbl[em->Id - 0x10](em);
                }
                em->Be_flg &= clr_move;
            }
        }
        em = g->pEm = (ENEMY_WORK *)g->Player;
        if (!(G.Stop_flg & STOP_PLAYER) && !(em->Type & TYPE_NO_MOVE)) {
            em->Be_flg &= ~(BE_DODGE_AIM | BE_SHOVE);
            Player_move(em);
            em->Be_flg &= ~(BE_DODGE | 0x40000000);
        }
        Oba_move();
        Om_move();
        Sce_at();
        if (g->Back_func) {
            g->Back_func();
        }
        Esp_move();
        if ((G.Status_flg & STAT_RAIN) && !(G.Stop_flg & STOP_ESP)) {
            Rain_move();
        }
        fn_8013FA88();
        if (G.System_flg & SYS_EVENT_PROG) {
            Get_le16(G.pAot_dat2);
            Prog_execute(1, Get_le16(G.pAot_dat2) + 0xC);
            G.System_flg &= ~SYS_EVENT_PROG;
            goto Chain;
        }
        if ((G.System_flg & SYS_PL_DEAD) && !Task_status(1) && !Main.Bg_chg_flg && G.Cut_no == G.Next_cut_no) {
            Prog_execute(1, 3);
            G.System_flg &= ~SYS_PL_DEAD;
            G.System_flg |= SYS_DIE_DEMO;
        }
    Draw:
        fn_8013FA70();
        Light_zone_set();
        for (pp = &g->pEnemy[0]; pp != g->pEnemy_end; pp++) {
            em = *pp;
            g->pEm = em;
            if (em->Be_flg & BE_ACTIVE) {
                Joint_trans2(em, em->pSin_parts_ptr, em->Be_flg, &em->Pos_x);
                if (!Blood_off_ck()) {
                    MulKage((KAGE_WORK *)em->pKage_work, em->Ground, em->Cdir_y, em->Be_flg & (BE_NO_DRAW | BE_NO_SHADOW));
                } else {
                    MulKage((KAGE_WORK *)em->pKage_work, em->Ground, em->Cdir_y,
                        em->Be_flg & (BE_NO_DRAW | BE_NO_SHADOW | BE_VANISHED));
                }
                if (em->Be_flg & BE_LIMB) {
                    Limb_trans((struct LIMB_WORK *)em);
                }
            }
        }
        if (Game.Plight_flg) {
            Gun_light_set();
        }
        g->pLz = &((LZ_BLOCK *)g->pFree_work)[g->Cbuf_id];
        clr_light = ~BE_FRAME_MASK;
        n = 0;
        Sys_work.Chara = 0;
        for (pp = &g->pEnemy[0]; pp != g->pEnemy_end; pp++) {
            em = *pp;
            if (em->Be_flg & BE_ACTIVE) {
                Set_light(&em->Pos_x);
                SetColorMatrix(&COLORMATRIX);
                em->Light_mtx_no = n;
                Light_mtx_save(n);
                n++;
                g->pEm = em;
                Joint_trans_after(em, em->pSin_parts_ptr, em->Be_flg, &em->Pos_x);
                em->Be_flg &= clr_light;
            }
            Sys_work.Chara++;
        }
        if (Game.Plight_flg) {
            Gun_light_reset();
        }
        Om_trans();
        Eff_sprt_trans();
        if (!(G.System_flg & SYS_DIE_SPR)) {
            Psp_trans();
        }
        Kage_work_sort();
        Kage_work9_sort();
        Bow_lamp_draw();
        if (!Main.Padoff_stop_flg && !(G.Stop_flg & STOP_SCE)) {
            Shake_ck();
        }
        if (G.Status_flg & STAT_RAIN) {
            Rain_draw();
        }
        fn_8013FA88();
    Chain:
        if (G.System_flg & SYS_ENDING) {
            Bg_set_mode(1, Swap32(0));
            Prog_chain(9);
        }
        Task_sleep(1);
    } while (G.System_flg & SYS_GAME);
    if ((G.System_flg & SYS_MERCENARIES) && (G.System_flg & SYS_DIE_DEMO)) {
        G.System_flg &= ~SYS_DIE_DEMO;
        i = 0;
        do {
            Fade_off(i);
            i++;
        } while (i < 4);
        Fade_set(0, 0, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
        G.Byte_2115 = 2;
        Prog_execute(1, 8);
        Task_sleep(1);
        Fade_set(0, 0, 2, 2, 0xFFFFFF, 0xFFFFFF, 1);
        Record_card_save();
    }
    G.System_flg |= SYS_RESET;
    Task_exit();
}

void Gun_light_set(void) {
    uchar *pLight;
    SVECTOR v;

    pLight = (unsigned char *)Light_data_get(&PL->Pos_x);
    Mem_copy(Game.Plight_bak, pLight, 0x28);
    pLight[3] = 0;
    *(short *)&pLight[0x26] = 1;
    v.vx = 1200;
    v.vy = v.vz = 0;
    Rot_vector(PL->Cdir_y, &v, &v);
    Game.Plight_pos[0] = PL->Pos_x + v.vx;
    Game.Plight_pos[1] = PL->Pos_y - 2400;
    Game.Plight_pos[2] = PL->Pos_z + v.vz;
    Game.Plight_col[0] = 255;
    Game.Plight_col[1] = 230;
    Game.Plight_col[2] = 160;
    switch (Game.Plight_cnt) {
    case 0:
        if (pLight[0xA] < Game.Plight_col[0]) {
            pLight[0xA] = Game.Plight_col[0];
        }
        if (pLight[0xB] < Game.Plight_col[1]) {
            pLight[0xB] = Game.Plight_col[1];
        }
        if (pLight[0xC] < Game.Plight_col[2]) {
            pLight[0xC] = Game.Plight_col[2];
        }
        Game.Plight_cnt++;
        break;
    case 1:
        if (pLight[0xA] < Game.Plight_col[0] / 2) {
            pLight[0xA] = Game.Plight_col[0] / 2;
        }
        if (pLight[0xB] < Game.Plight_col[1] / 2) {
            pLight[0xB] = Game.Plight_col[1] / 2;
        }
        if (pLight[0xC] < Game.Plight_col[2] / 2) {
            pLight[0xC] = Game.Plight_col[2] / 2;
        }
        Game.Plight_cnt++;
        break;
    }
    *(short *)&pLight[0x1C] = Game.Plight_pos[0];
    *(short *)&pLight[0x1E] = Game.Plight_pos[1];
    *(short *)&pLight[0x20] = Game.Plight_pos[2];
    *(short *)&pLight[0x26] = 6000;
}

void Gun_light_reset(void) {
    void *p;

    p = Light_data_get((long *)&G.Player[0x24C8 - 0x2494]);
    Mem_copy(p, Game.Plight_bak, 0x28);
    if (Game.Plight_cnt > 1) {
        Game.Plight_flg = 0;
        Game.Plight_cnt = 0;
    }
}

void Game_init(void) {
    ENEMY_WORK *pl;
    GAME_WORK *g;
    MAIN_WORK *m;

    g = &G;
    m = &Main;
    Bg_set_mode(1, Swap32(0));
    Pad_rep_set(0, 0);
    pl = (ENEMY_WORK *)g->Player;
    g->pEnemy[0] = pl;
    if (G.System_flg & SYS_NEW_GAME) {
        if (G.System_flg & SYS_MERCENARIES) {
            pl->Life = 200;
            pl->Max_life = 200;
            pl->Pos_x = pl->Old_x = -18415;
            pl->Ground = pl->Pos_y = pl->Old_y = 0;
            pl->Pos_z = pl->Old_z = -22736;
            pl->Cdir_y = 1192;
            pl->nFloor = pl->Ground / -1800;
            g->Stage_no = 6;
            g->Room_no = 0xC;
            g->Cut_no = 2;
        } else {
            pl->Life = 200;
            pl->Max_life = 200;
            pl->Pos_x = pl->Old_x = 13262;
            pl->Ground = pl->Pos_y = pl->Old_y = 0;
            pl->Pos_z = pl->Old_z = -12537;
            pl->Cdir_y = 1824;
            pl->nFloor = pl->Ground / -1800;
            pl->Status_flg = 0;
            g->Stage_no = 0;
            g->Room_no = 0xD;
            g->Cut_no = 0xB;
            g->Change_player = g->Pl_id_bak = 0;
        }
    } else if (G.System_flg & SYS_DEMO) {
        Pdemo_set();
        G.pItem = (struct ITEM_LIST *)G.Item_list[G.Item_list_no];
    } else {
        pl->Max_life = 200;
        pl->Old_x = pl->Pos_x;
        pl->Old_y = pl->Pos_y;
        pl->Old_z = pl->Pos_z;
        pl->Ground = pl->Pos_y;
        pl->nFloor = pl->Ground / -1800;
    }
    pl->Be_flg = BE_ACTIVE;
    g->Em_default[0x80] = 0;
    Esp_init_C();
    Trans_work_init();
    St_tim_load();
    Em_move_tbl_set();
    Spl_set();
    Set_stage();
    Snd_bgm_ck();
    if (G.System_flg & SYS_DEMO) {
        *(ulong *)Random = *(ulong *)(Game.Tbl + 0x714);
        G.Sce_random = *(short *)(Game.Tbl + 0x718);
        Sce.Rnd_ctr = 0;
    }
    Set_room();
    Snd_bgm_play_ck();
    g->pEm = (ENEMY_WORK *)g->Player;
    Player_set(g->pEm);
    SetBackColor(0x80, 0x80, 0x80);
    Light_mtx_back_set(&LIGHTMATRIX, 0x80, 0x80, 0x80);
    m->Scrl_type = 0;
    Bg_set_mode(2, 0);
    m->Bg_chg_flg = 1;
    SetGeomOffset(160, 120);
    while (Main.Warning_flg) {
        Task_sleep(1);
    }
    Game_timer.Status_flg_old = 0;
    g->Vsync_21e4 = VSync(-1);
    Main.Vloop = 2;
    Game.Status_on = 0;
    G.System_flg |= SYS_GAME;
    if (G.System_flg & SYS_DEMO) {
        *(ulong *)Random = *(ulong *)(Game.Tbl + 0x714);
        G.Sce_random = *(short *)(Game.Tbl + 0x718);
        Sce.Rnd_ctr = 0;
        Game.Pdemo_rno = 1;
    }
    Task_sleep(1);
}

#define DOOR_AOT_B ((uchar *)G.pSce_aot_on)

void Set_door(void) {
    G.Zone_num = 0;
    if (G.Status_flg & STAT_TUISEKI) {
        Tuiseki_save();
    }
    PL->Be_flg = PL->Be_flg & (ushort)~(BE_NO_OBA | BE_NO_SCA | BE_LIGHT_NO | BE_NO_SHADOW | BE_NO_DRAW);
    PL->Type = PL->Type & (ushort)~(TYPE_SCE | TYPE_PLC);
    PL->Damage_cnt = 0;
    while (G.System_flg & SYS_DOOR_FADE) {
        Task_sleep(1);
    }
    Bg_set_mode(1, Swap32(0));
    Door_snd_load();
    do {
        Task_sleep(1);
    } while (G.Status_flg & STAT_DOOR_LOAD);
    Task_execute(1, Door_main);
    Task_sleep(1);
    PL->Pos_x = PL->Old_x = Get_le16(DOOR_AOT_B);
    PL->Ground = PL->Pos_y = PL->Old_y = Get_le16(DOOR_AOT_B + 2);
    PL->Pos_z = PL->Old_z = Get_le16(DOOR_AOT_B + 4);
    PL->Cdir_y = Get_le16(DOOR_AOT_B + 6);
    PL->nFloor = ((char *)G.pSce_aot_on)[0xB];
    G.Cut_no = G.Next_cut_no = DOOR_AOT_B[0xA];
    G.Room_no_old = G.Room_no + ((G.Stage_no + 1) << 8);
    G.Room_no = DOOR_AOT_B[9];
    if (G.Stage_no != DOOR_AOT_B[8] % 9) {
        G.Stage_no = DOOR_AOT_B[8] % 9;
        Set_stage();
    }
    Snd_bgm_ck();
    while (G.Status_flg & STAT_DOOR_LOAD) {
        Task_sleep(1);
    }
    Set_room();
    while (G.System_flg & SYS_DOOR_DEMO) {
        Task_sleep(1);
    }
    Snd_bgm_play_ck();
    Bg_set_mode(2, 0);
    Cut_check(1);
    Main.Bg_chg_flg = 1;
    if (G.System_flg & SYS_DEMO) {
        *(ulong *)Random = *(ulong *)(Game.Tbl + 0x714);
        G.Sce_random = *(short *)(Game.Tbl + 0x718);
        Sce.Rnd_ctr = 0;
        Game.Pdemo_rno = 1;
    }
    Task_sleep(1);
}

void Pdemo_set(void) {
    ENEMY_WORK *pl;
    uchar *src;
    MAIN_WORK *m;
    GAME_WORK *g;

    g = &G;
    m = &Main;
    src = Game.Tbl;
    pl = (ENEMY_WORK *)g->Player;
    Mem_copy(&g->Game_time, src, 0x708);
    pl->Pos_x = pl->Old_x = *(short *)&src[0x708];
    pl->Pos_y = pl->Old_y = *(short *)&src[0x70A];
    pl->Pos_z = pl->Old_z = pl->Ground = *(short *)&src[0x70C];
    pl->nFloor = *(short *)&src[0x70A] / -1800;
    pl->Cdir_y = *(short *)&src[0x70E];
    pl->Life = *(short *)&src[0x710];
    pl->Id = src[0x712];
    Game.Ctrl_flg_save = m->Ctrl_flg;
    m->Ctrl_flg = 0;
    Game.Key_idx_save = m->Key_idx;
    m->Key_idx = src[0x713];
}

void Tuiseki_save(void) {
    GAME_EM *pEm;
    GAME_EM **ppEm;
    u32 i;

    for (ppEm = (GAME_EM **)&G.pEnemy[2]; ppEm != (GAME_EM **)G.pEnemy_end; ppEm++) {
        pEm = *ppEm;
        if (pEm->Id == EM_TUISEKI || pEm->Id == EM_TUISEKI12 || pEm->Id == EM_TUISEKI2) {
            G.Tuiseki_life = pEm->Life;
            G.Tuiseki_type = pEm->Type & EM34_TYPE_NO_LAUNCHER;
            for (i = 0; i < 12; i++) {
                G.Tuiseki_free[i] = pEm->Free[i];
            }
        }
    }
}

void Live_select_main(void) {
    u32 i;

    G.System_flg |= SYS_LIVE_HOLD;
    G.Status_flg &= ~STAT_QUAKE1;
    G.Status_flg &= ~STAT_QUAKE2;
    G.Status_flg &= ~1;
    Main.Vloop = 3;
    Rumble_clear();
    Live_select_flash();
    Fade_set(2, 0, 0, 2, 0xFFFFFF, 0xFFFFFF, 1);
    Task_sleep(1);
    Live_select[0] = 1;
    Live_select_hold();
    Live_select_flash();
    Mess_set(0, MESA_SRC_ROOM | 1, (uchar *)Live_select[2], 0);
    Live_select[3] = 0x62;
    Live_select[4] = 0;
    Live_select_hold();
    Live_select_flash();
    Fade_set(2, 0, 0, 1, 0xFFFFFF, 0xFFFFFF, 1);
    Live_select[3] = 0xB3;
    Task_sleep(1);
    Live_select[0] = 0;
    Fade_set(2, 0, 0, 1, 0xFFFFFF, 0, 4);
    while (Fade_status(2)) {
        Task_sleep(1);
    }
    G.System_flg &= ~SYS_LIVE_HOLD;
    Live_select[1] = 1;
    Main.Vloop = 2;
    if (Live_select_cut_wait() == 0 && Live_select_cut_wait() == 0) {
        Live_select[4]++;
        while (G.Status_flg & STAT_LIVE_SELECT) {
            Task_sleep(1);
        }
    }
    G.System_flg |= SYS_LIVE_HOLD;
    Live_select[0] = 1;
    Rumble_play(Live_select_rumble, 0);
    Snd_se_stad(0x22E, 0, 0, 0);
    i = 8;
    while (i--) {
        Task_sleep(1);
    }
    Live_select[0] = 0;
    Main.Vloop = 2;
    Live_select[1] = 0;
    G.System_flg &= ~SYS_LIVE_HOLD;
    Task_exit();
}

u32 Live_select_cut_wait(void) {
    u32 i;

    Live_select[4]++;
    while (!Main.Bg_chg_flg) {
        Task_sleep(1);
        if (!(G.Status_flg & STAT_LIVE_SELECT)) {
            return 1;
        }
    }
    Main.Bg_chg_flg = 0;
    G.System_flg |= SYS_LIVE_HOLD;
    Live_select[0] = 1;
    Rumble_play(Live_select_rumble, 0);
    Snd_se_stad(0x22E, 0, 0, 0);
    i = 8;
    while (i--) {
        Task_sleep(1);
        if (!(G.Status_flg & STAT_LIVE_SELECT)) {
            return 1;
        }
    }
    Main.Bg_chg_flg = 1;
    G.System_flg &= ~SYS_LIVE_HOLD;
    Task_sleep(1);
    if (!(G.Status_flg & STAT_LIVE_SELECT)) {
        return 1;
    }
    Live_select[0] = 0;
    return 0;
}

void Live_select_flash(void) {
    Rumble_play(Live_select_rumble, 0);
    Snd_se_stad(0x22E, 0, 0, 0);
    Fade_set(2, 0, 0, 1, 0, 0xFFFFFF, 4);
    while (Fade_status(2)) {
        Task_sleep(1);
    }
}

void Live_select_hold(void) {
    u32 i;

    Fade_set(2, 0, 0, 2, 0xFFFFFF, 0, 3);
    while (Fade_status(2)) {
        Task_sleep(1);
    }
    Fade_set(2, 0, 2, 1, 0, 0x606060, 1);
    i = 35;
    while (i--) {
        Task_sleep(1);
    }
}
