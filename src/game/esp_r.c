#include "types.h"
#include "debug_print.h"
#include "game_work.h"
#include "snd_work.h"
#include "om_work.h"
#include "em_work.h"

#include "esp_work.h"
#include "sce_at.h"
#include "sub.h"
#include "game_data.h"
#include "sca.h"
#include "sys_flg.h"
#include "esp.h"
#include "em_sub.h"
#include "pl_wep.h"
#include "joint.h"
#include "main.h"
#include "pad.h"
#include "gearbox.h"
#include "SND.h"
#include "angle.h"
#include "item_id.h"

/* ESP_WORK.Type */
#define ESP_ROCKET_NEMESIS 0   /* Esp_17: fired by Nemesis */
#define ESP_ROCKET_RECOIL 1    /* Esp_17: fired by an EM34_TYPE_RECOIL Nemesis */
#define ESP_ROCKET_HELI 2
#define ESP_ROCKET_50D 3       /* Esp_17: fired by room 50D's script */
#define ESP_ROCKET_50D_SHOW 4  /* Esp_17: fired by room 50D's script, hits nobody */
#define ESP_FLAME_TRAIL 0      /* Esp_1e: a fire that the flame round leaves on its way */
#define ESP_EXPLODE_ROUND 0    /* Esp_34: explodes to all sides */
#define ESP_EXPLODE_FRONT 1    /* Esp_34: explodes only to the front */

void Esp_00(ESP_WORK *pEsp);
void Esp_01(ESP_WORK *pEsp);
void Esp_02(ESP_WORK *pEsp);
void Esp_03(ESP_WORK *pEsp);
void Esp_04(ESP_WORK *pEsp);
void Esp_05(ESP_WORK *pEsp);
void Esp_06(ESP_WORK *pEsp);
void Esp_07(ESP_WORK *pEsp);
void Esp_08(ESP_WORK *pEsp);
void Esp_09(ESP_WORK *pEsp);
void Esp_0a(ESP_WORK *pEsp);
void Esp_0b(ESP_WORK *pEsp);
void Esp_0c(ESP_WORK *pEsp);
void Esp_0d(ESP_WORK *pEsp);
void Esp_0e(ESP_WORK *pEsp);
void Esp_0f(ESP_WORK *pEsp);
void Esp_seq_rnd(ESP_WORK *pEsp, u8 type);
void Esp_speed_rnd(ESP_WORK *pEsp, u8 rx, u8 ry);
void Esp_hit_next(ESP_WORK *pEsp, u8 type, u8 id);
void Esp_04_prerun(ESP_WORK *pEsp, u32 n);
void Esp_10(ESP_WORK *pEsp);
void Esp_11(ESP_WORK *pEsp);
void Esp_12(ESP_WORK *pEsp);
void Esp_13(ESP_WORK *pEsp);
void Esp_14(ESP_WORK *pEsp);
void Esp_15(ESP_WORK *pEsp);
void Esp_16(ESP_WORK *pEsp);
void Esp_17(ESP_WORK *pEsp);
void Esp_18(ESP_WORK *pEsp);
void Esp_19(ESP_WORK *pEsp);
void Esp_1a(ESP_WORK *pEsp);
void Esp_1b(ESP_WORK *pEsp);
void Esp_1c(ESP_WORK *pEsp);
void Esp_1d(ESP_WORK *pEsp);
void Esp_1e(ESP_WORK *pEsp);
void Esp_1f(ESP_WORK *pEsp);
void Esp_20(ESP_WORK *pEsp);
void Esp_21(ESP_WORK *pEsp);
void Esp_22(ESP_WORK *pEsp);
void Esp_23(ESP_WORK *pEsp);
void Esp_24(ESP_WORK *pEsp);
void Esp_25(ESP_WORK *pEsp);
void Esp_26(ESP_WORK *pEsp);
void Esp_27(ESP_WORK *pEsp);
void Esp_28(ESP_WORK *pEsp);
void Esp_29(ESP_WORK *pEsp);
void Esp_2a(ESP_WORK *pEsp);
void Esp_2b(ESP_WORK *pEsp);
void Esp_2c(ESP_WORK *pEsp);
void Esp_2d(ESP_WORK *pEsp);
void Esp_2e(ESP_WORK *pEsp);
void Esp_2f(ESP_WORK *pEsp);
void Esp_30(ESP_WORK *pEsp);
void Esp_31(ESP_WORK *pEsp);
void Esp_32(ESP_WORK *pEsp);
void Esp_33(ESP_WORK *pEsp);
void Esp_34(ESP_WORK *pEsp);
void Esp_35(ESP_WORK *pEsp);
void Esp_36(ESP_WORK *pEsp);
void Esp_37(ESP_WORK *pEsp);
void Esp_38(ESP_WORK *pEsp);
void Esp_39(ESP_WORK *pEsp);
void Esp_3a(ESP_WORK *pEsp);
void Esp_3b(ESP_WORK *pEsp);
void Esp_3c(ESP_WORK *pEsp);
void Esp_3d(ESP_WORK *pEsp);
void Esp_3e(ESP_WORK *pEsp);
void Esp_3f(ESP_WORK *pEsp);

/* PL_HIT boxes for Pl_dodge_ck: x, z offset, x, z half size. */
short Esp_17_size0[] = {3000, -1000, 1600, 1000};

short Esp_17_size1[] = {3000, 1000, 1600, 1000};

short Esp_29_size0[] = {3000, -1000, 1600, 1000};

short Esp_29_size1[] = {3000, 1000, 1600, 1000};

ESP_WORK *pEsp_st = (ESP_WORK *)Esp;

ESP_WORK *pEsp_ed = (ESP_WORK *)Esp_eff;

/* Plays the hit sound and sets the follow-up effect. */
#define ESP_HIT(pEsp)                                                                                               \
  if ((pEsp)->Se) {                                                                                                 \
    Snd_se_stad((((pEsp)->Se >> 6 & 3) << 8 | 0x10000) | ((pEsp)->Se & 0x3F), (struct SND_POS *)(pEsp)->Pos, 0, 0); \
  }                                                                                                                 \
  Esp_hit_next((pEsp), ((pEsp)->Next >> 8) & 0xFF, (pEsp)->Next & 0xFF)

typedef struct ESP34_ENT {
    s16 y;    /* 0x0 */
    s16 type; /* 0x2: 0 skip, 0xFF end */
    s16 id;   /* 0x4 */
    s16 dir;  /* 0x6 */
    s16 ax;   /* 0x8 */
    s16 ay;   /* 0xA */
    s16 sx;   /* 0xC */
    s16 sy;   /* 0xE */
} ESP34_ENT;

/* One entry list per Type, each ended by type 0xFF. */
static ESP34_ENT Esp_34_tbl0[35] = {
    {500, 0x8, 0, 0, 0, 0, 0, 0},
    {500, 0x8, 0, 0x2, 0, 0, 0, 0},
    {500, 0x8, 0, 0x4, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1300, 0x8, 0, 0x1, -3, -1, 60, -8},
    {-1300, 0x8, 0, 0x3, -3, -1, 60, -8},
    {-1300, 0x8, 0, 0x5, -3, -1, 60, -8},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-2500, 0x8, 0, 0, -3, -1, 50, -10},
    {-2500, 0x8, 0, 0x2, -3, -1, 50, -10},
    {-2500, 0x8, 0, 0x4, -3, -1, 50, -10},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-3700, 0x8, 0, 0, 0, -1, 0, -12},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1300, 0x9, 0x1, 0, -2, -1, 60, -7},
    {-1300, 0x9, 0x1, 0x2, -2, -1, 60, -7},
    {-1300, 0x9, 0x1, 0x4, -2, -1, 60, -7},
    {0, 0x9, 0x2, 0x1, 0, -2, 0, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-2500, 0x9, 0x1, 0x1, -2, -2, 50, -9},
    {-2500, 0x9, 0x1, 0x3, -2, -2, 50, -9},
    {-2500, 0x9, 0x1, 0x5, -2, -2, 50, -9},
    {300, 0x9, 0x2, 0x2, 0, -2, 0, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-3700, 0x9, 0x1, 0x5, 0, -2, 0, -12},
    {300, 0x9, 0x2, 0, 0, 0, 30, 0},
    {300, 0x9, 0x2, 0x2, 0, 0, 30, 0},
    {300, 0x9, 0x2, 0x4, 0, 0, 30, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0xFF, 0, 0, 0, 0, 0, 0},
};

static ESP34_ENT Esp_34_tbl1[29] = {
    {500, 0x8, 0, 0, 0, 0, 0, 0},
    {500, 0x8, 0, 0, -2, -1, 80, -1},
    {500, 0x8, 0, 0x1, -3, -1, 50, -1},
    {500, 0x8, 0, 0x5, -3, -1, 50, -1},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {500, 0x8, 0, 0, -3, -1, 60, -1},
    {-1300, 0x8, 0, 0, -2, -1, 70, -1},
    {-1300, 0x8, 0, 0x1, -3, -1, 50, -8},
    {-1300, 0x8, 0, 0x5, -3, -1, 50, -8},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-2500, 0x8, 0, 0, -3, -1, 60, -10},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-3700, 0x8, 0, 0, 0, -1, 0, -12},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1300, 0x9, 0x1, 0, -2, -1, 60, -7},
    {0, 0x9, 0x2, 0x1, 0, -2, 0, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-2500, 0x9, 0x1, 0x1, -2, -2, 50, -9},
    {-2500, 0x9, 0x1, 0x5, -2, -2, 50, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-3700, 0x9, 0x1, 0x5, 0, -2, 0, -12},
    {300, 0x9, 0x2, 0, 0, 0, 30, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0xFF, 0, 0, 0, 0, 0, 0},
};

static ESP34_ENT Esp_34_tbl2[35] = {
    {250, 0x8, 0, 0, 0, 0, 0, 0},
    {250, 0x8, 0, 0x2, 0, 0, 0, 0},
    {250, 0x8, 0, 0x4, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-650, 0x8, 0, 0x1, -3, -1, 60, -8},
    {-650, 0x8, 0, 0x3, -3, -1, 60, -8},
    {-650, 0x8, 0, 0x5, -3, -1, 60, -8},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1250, 0x8, 0, 0, -3, -1, 50, -10},
    {-1250, 0x8, 0, 0x2, -3, -1, 50, -10},
    {-1250, 0x8, 0, 0x4, -3, -1, 50, -10},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1800, 0x8, 0, 0, 0, -1, 0, -12},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-650, 0x9, 0x1, 0, -1, -1, 30, -3},
    {-650, 0x9, 0x1, 0x2, -1, -1, 30, -3},
    {-650, 0x9, 0x1, 0x4, -1, -1, 30, -3},
    {0, 0x9, 0x2, 0x1, 0, -2, 0, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1250, 0x9, 0x1, 0x1, -1, -1, 30, -4},
    {-1250, 0x9, 0x1, 0x3, -1, -1, 30, -4},
    {-1250, 0x9, 0x1, 0x5, -1, -1, 30, -4},
    {300, 0x9, 0x2, 0x2, 0, -2, 0, -9},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {-1800, 0x9, 0x1, 0x5, 0, -2, 0, -12},
    {150, 0x9, 0x2, 0, 0, 0, 20, 0},
    {150, 0x9, 0x2, 0x2, 0, 0, 20, 0},
    {150, 0x9, 0x2, 0x4, 0, 0, 20, 0},
    {0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0xFF, 0, 0, 0, 0, 0, 0},
};

void Esp_00(ESP_WORK *pEsp) {
}

void Esp_01(ESP_WORK *pEsp) {
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        ESP_HIT(pEsp);
    }
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        ESP_HIT(pEsp);
    }
}

void Esp_02(ESP_WORK *pEsp) {
    Esp_seq_rnd(pEsp, pEsp->Type);
    pEsp->Routine0 = 0;
}

void Esp_03(ESP_WORK *pEsp) {
    switch (*(u8 *)&pEsp->Free0) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        pEsp->Free0++;
        break;
    case 1:
        pEsp->Mag += (s16)(((s16)pEsp->Mag_spd * (s16)pEsp->Mag) >> 12);
        pEsp->Mag_spd -= pEsp->Mag_acc;
        break;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        ESP_HIT(pEsp);
    }
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        pEsp->Be_flg = 0;
    }
}

void Esp_04(ESP_WORK *pEsp) {
    s16 vec[3];
    u32 sub;
    ESP_WORK *pNew;

    sub = 0;
    if (*(u8 *)&pEsp->Free1 == 0) {
        Esp_04_prerun(pEsp, (u8)pEsp->Mag_spd);
        pEsp->Free1 = 1;
    }
    if (pEsp->Routine1 == 2) {
        if (pEsp->Next) {
            pEsp->Next--;
        } else {
            pEsp->Wait++;
            sub = (pEsp->Mag * (pEsp->Wait * pEsp->Free2)) >> 12;
            if (pEsp->Mag - sub <= 0x300) {
                pEsp->Be_flg = 0;
                return;
            }
        }
    }
    if (pEsp->Cnt == 0) {
        if (pEsp->Mag_acc && Rnd_tbl[Rnd()] % pEsp->Mag_acc) {
            return;
        }
        switch (pEsp->Routine1) {
        case 3:
            pNew = Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                               (pEsp->Mag + (Rnd_tbl[Rnd()] << 2) - sub) << 16 | (u16)(pEsp->DirY + ((s8)Rnd() << pEsp->Free2)),
                               pEsp->pMat, pEsp->Pos2, 0);
            break;
        default:
            vec[0] = pEsp->Cdir[0];
            vec[1] = pEsp->Cdir[1];
            vec[2] = pEsp->Cdir[2];
            pNew = Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                               (pEsp->Mag + (Rnd_tbl[Rnd()] << 2) - sub) << 16 |
                                   (u16)(pEsp->DirY + ((Rnd_tbl[Rnd()] - 0x80) >> pEsp->Rnd_y)),
                               pEsp->pMat, pEsp->Pos2, vec);
            break;
        }
        if (pEsp->Routine1 == 5) {
            Snd_se_stad((pEsp->Free2 + (Rnd() & 1)) | 0x10200, (SND_POS *)pEsp->Pos, 0, 0);
        }
        if (pEsp->Routine1 == 6) {
            Snd_se_stad(pEsp->Free2 | 0x10200, (SND_POS *)pEsp->Pos, 0, 0);
        }
        if (pEsp->Routine1 == 1) {
            pEsp->Free2--;
            if (pEsp->Free2 == 0) {
                pEsp->Be_flg = 0;
                return;
            }
        }
        if (pEsp->Routine1 == 4 && pNew != (ESP_WORK *)-1) {
            pNew->Speed_x += Rnd_tbl[Rnd()] % pEsp->Free2;
            pNew->Speed_y += Rnd_tbl[Rnd()] % pEsp->Free2;
        }
        if (pNew != (ESP_WORK *)-1) {
            pNew->pEm = pEsp->pEm;
        }
        if (!(pEsp->Ev_flg & ESP_EV_ATTACK) && pNew != (ESP_WORK *)-1) {
            pNew->Ev_flg |= ESP_EV_ATTACK;
            pEsp->Ev_flg |= ESP_EV_ATTACK;
        }
        pEsp->Cnt = pEsp->Rnd_x;
    } else {
        pEsp->Cnt--;
    }
}

void Esp_05(ESP_WORK *pEsp) {
    long pos[3];

    if (pEsp->Routine1 == 1 && pEsp->Cnt == 0) {
        pEsp->Cnt = pEsp->Mag;
        pEsp->Mag = pEsp->Next;
    }
    if (pEsp->Mag_spd) {
        pEsp->Mag_spd--;
    } else {
        switch (pEsp->Routine1) {
        case 0:
            pEsp->Mag -= (pEsp->Mag_acc * pEsp->Mag) >> 12;
            if (pEsp->Mag <= pEsp->Next) {
                pEsp->Be_flg = 0;
            }
            break;
        case 1:
            pEsp->Mag += (pEsp->Mag_acc * pEsp->Mag) >> 12;
            if (pEsp->Mag >= pEsp->Cnt) {
                pEsp->Routine0 = 0;
                pEsp->Mag = pEsp->Cnt;
            }
            break;
        case 2:
            break;
        }
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Be_flg = 0;
    }
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        pos[0] = pEsp->Pos[0];
        pos[1] = pEsp->Pos[1];
        pos[2] = pEsp->Pos[2];
        Esp_child_call(pEsp, 0x1503, (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX, pos, 0);
        pEsp->Be_flg = 0;
        return;
    }
}

void Esp_06(ESP_WORK *pEsp) {
    OM_ESP_SET set;
    u32 ret0;
    u32 ret1;

    ret0 = 0;
    ret1 = 0;
    if (pEsp->Type != ESP_TYPE_NONE) {
        if (pEsp->Free3 == 0) {
            set.pPos = pEsp->Pos;
            set.Ofs_x = pEsp->Mag_spd;
            set.Ofs_y = pEsp->Mag_acc;
            set.Ofs_z = pEsp->Next;
            set.Dir = pEsp->DirY;
            ret0 = Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[pEsp->Type]);
            if (ret0 & 0x80000000) {
                pEsp->Free3 = 30;
                if (pEsp->Rnd_x != 0xFF) {
                    Flg_on(G.Room_flg, pEsp->Rnd_x);
                }
            }
        } else {
            pEsp->Free3--;
        }
    }
    if (pEsp->Se != 0xFF) {
        set.pPos = pEsp->Pos;
        set.Ofs_x = pEsp->Mag_spd;
        set.Ofs_y = pEsp->Mag_acc;
        set.Ofs_z = pEsp->Next;
        set.Dir = pEsp->DirY;
        ret1 = Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[pEsp->Se]);
        if (ret1 & 0x20000000) {
            if (pEsp->Rnd_y != 0xFF) {
                Flg_on(G.Room_flg, pEsp->Rnd_y);
            }
        }
    }
}

void Esp_07(ESP_WORK *pEsp) {
    u8 id;
    u16 mag;

    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Next = 0;
    }
    if (pEsp->Next == 0) {
        if (pEsp->Type != ESP_TYPE_NONE) {
            if (pEsp->Rnd_x != 0xFF) {
                id = pEsp->Rnd_x;
            } else {
                id = pEsp->Id;
            }
            if (pEsp->Mag_spd != 0xFFFF) {
                mag = pEsp->Mag_spd;
            } else {
                mag = pEsp->Mag;
            }
            Esp_child_call(pEsp, pEsp->Type | (((id & 0xF) << 24) | (pEsp->Se << 8)),
                        (mag << 16) | (u16)(pEsp->DirY + pEsp->Mag_acc), &IDMATRIX, pEsp->Pos, 0);
        }
        switch (pEsp->Routine1) {
        case 0:
            pEsp->Routine0 = 0;
            break;
        case 1:
            pEsp->Be_flg = 0;
            break;
        }
    } else {
        pEsp->Next--;
    }
}

void Esp_08(ESP_WORK *pEsp) {
}

void Esp_09(ESP_WORK *pEsp) {
}

void Esp_0a(ESP_WORK *pEsp) {
}

void Esp_0b(ESP_WORK *pEsp) {
}

void Esp_0c(ESP_WORK *pEsp) {
}

void Esp_0d(ESP_WORK *pEsp) {
}

void Esp_0e(ESP_WORK *pEsp) {
}

void Esp_0f(ESP_WORK *pEsp) {
}

void Esp_seq_rnd(ESP_WORK *pEsp, u8 type) {
    SSEQUENCE *pSeq;

    if (type) {
        pEsp->Seq_no = pEsp->Seq_base + Rnd_tbl[Rnd()] % type;
        pSeq = &pEsp->pSeq[pEsp->Seq_no];
        pEsp->Anm_time = pSeq->Time;
    }
}

void Esp_speed_rnd(ESP_WORK *pEsp, u8 rx, u8 ry) {
    pEsp->Add_x = (pEsp->Add_x * pEsp->Mag) >> 12;
    pEsp->Add_z = (pEsp->Add_z * pEsp->Mag) >> 12;
    if (rx) {
        pEsp->Speed_x = (pEsp->Mag * (pEsp->Speed_x + (s8)Rnd() % rx)) >> 12;
    }
    if (ry) {
        pEsp->Speed_y = (pEsp->Mag * (pEsp->Speed_y + (s8)Rnd() % ry)) >> 12;
    }
    pEsp->Speed_z = (pEsp->Speed_z * pEsp->Mag) >> 12;
}

void Esp_hit_next(ESP_WORK *pEsp, u8 type, u8 id) {
    switch (pEsp->Routine1) {
    case 2:
        Esp_child_call(pEsp, type | (((pEsp->Id & 0xF) << 24) | (id << 8)), (pEsp->Mag << 16) | (u16)pEsp->DirY,
                    &IDMATRIX, pEsp->Pos, 0);
    case 0:
        pEsp->Be_flg = 0;
        pEsp->Routine0 = 0;
        break;
    case 3:
        pEsp->Be_flg &= 0xFFFF & ~ESPF_MOVE;
        pEsp->Be_flg &= 0xFFFF & ~ESPF_GROUND;
        pEsp->Be_flg |= ESPF_ANIM;
        pEsp->Routine0 = 0;
        break;
    }
}

void Esp_04_prerun(ESP_WORK *pEsp, u32 n) {
    static ESP_WORK *pEsp_st = (ESP_WORK *)Esp;
    static ESP_WORK *pEsp_ed = (ESP_WORK *)Esp_eff;
    ESP_WORK *pNew;
    u32 i;

    for (i = 0; i < n; i++) {
        if (pEsp->Cnt == 0) {
            pEsp->Cnt = pEsp->Rnd_x;
            pNew = Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                               (pEsp->Mag + (Rnd_tbl[Rnd()] << 2)) << 16 |
                                   (u16)(pEsp->DirY + ((Rnd_tbl[Rnd()] - 0x80) >> pEsp->Rnd_y)),
                               pEsp->pMat, pEsp->Pos2, 0);
        } else {
            pEsp->Cnt--;
        }
        if (pNew != (ESP_WORK *)-1) {
            pNew->Wait = 1;
        }
        for (pNew = pEsp_ed - 1; pNew >= pEsp_st; pNew--) {
            if (pNew->Wait && pNew->Eff_type == pEsp->Type && pNew->Eff_seq == pEsp->Se) {
                Esp_tblj[pNew->Routine0](pNew);
                Esp_speed_move(pNew);
                Esp_pos_calc(pNew);
                Esp_anim(pNew);
            }
        }
    }
    for (pNew = pEsp_ed - 1; pNew >= pEsp_st; pNew--) {
        if (pNew->Eff_type == pEsp->Type && pNew->Eff_seq == pEsp->Se) {
            pNew->Wait = 0;
        }
    }
    pEsp->Cnt = 0;
}

#pragma dont_inline on
void Esp_10(ESP_WORK *pEsp) {
    long pos[3];
    u8 flg;
    u8 se;
    u8 *pS;

    switch (pEsp->Routine1) {
    case 0:
        Esp_seq_rnd(pEsp, 3);
        pEsp->Speed_x += Rnd_tbl[Rnd()] & 0xF;
        pEsp->Speed_y += Rnd_tbl[Rnd()] & 0xF;
        pEsp->Routine1++;
        break;
    case 1:
        if (pEsp->Ev_flg & ESP_EV_WATER) {
            pos[0] = pEsp->Pos[0];
            pos[1] = pEsp->Pos[1];
            pos[2] = pEsp->Pos[2];
            Esp_child_call(pEsp, 0xF1C, (u16)pEsp->DirY | 0x8000000, &IDMATRIX, pos, 0);
            pEsp->Be_flg = 0;
            break;
        }
        flg = 0;
        if (pEsp->Ev_flg & ESP_EV_GROUND) {
            if (pEsp->Cnt >= 1) {
                pEsp->Be_flg = 0;
                break;
            }
            pEsp->Speed_x = pEsp->Speed_x * 60 / 100;
            pEsp->Speed_y = pEsp->Speed_y * -40 / 100;
            pEsp->Speed_z = Rnd_tbl[Rnd()] % 4 * 3;
            pEsp->Cnt++;
            flg = 1;
        }
        if (pEsp->Ev_flg & ESP_EV_WALL) {
            if (pEsp->Wait >= 2) {
                pEsp->Be_flg = 0;
                break;
            }
            pEsp->Speed_x *= -1;
            pEsp->Speed_z = Rnd_tbl[Rnd()] % 4 * 3;
            pEsp->Wait++;
            flg = 1;
        }
        if (flg) {
            pS = (uchar *)PL->pSin_parts_ptr + 0x2F0;
            if (pEsp->pMat == pS + 0x40) {
                switch (pEsp->Eff_seq) {
                case 2:
                    se = 13;
                    break;
                default:
                    se = 2;
                    break;
                }
                Snd_se_stad(se | 0x10100, (SND_POS *)pEsp->Pos, 0, 0);
            } else {
                Snd_se_stad(0x10314, (SND_POS *)pEsp->Pos, 0, 0);
            }
        }
        break;
    }
}
#pragma dont_inline reset

void Esp_11(ESP_WORK *pEsp) {
    switch (pEsp->Routine1) {
    case 0:
        pEsp->Pos_x += pEsp->Type * (s8)Rnd_tbl[Rnd()];
        pEsp->Pos_y += pEsp->Se * (s8)Rnd_tbl[Rnd()];
        pEsp->Routine1++;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Be_flg = 0;
    }
}

void Esp_12(ESP_WORK *pEsp) {
    long pos[3];
    OM_ESP_SET set;
    u8 ret;

    ret = 0;
    if (pEsp->Routine1 == 0) {
        if (pEsp->Rnd_x) {
            pEsp->Speed_x = (pEsp->Mag * (pEsp->Speed_x + (s8)Rnd() % pEsp->Rnd_x)) >> 12;
        }
        if (pEsp->Rnd_y) {
            pEsp->Speed_y = (pEsp->Mag * (pEsp->Speed_y + (s8)Rnd() % pEsp->Rnd_y)) >> 12;
        }
        pEsp->Speed_z = (pEsp->Speed_z * pEsp->Mag) >> 12;
        pEsp->Routine1++;
    }
    if (pEsp->Free4 % 2 == 0) {
        set.pPos = pEsp->Pos;
        set.Ofs_x = 0;
        set.Ofs_y = 0;
        set.Ofs_z = 0;
        set.Dir = pEsp->DirY;
        ret |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[30]);
        if (ret) {
            pEsp->Be_flg = 0;
        }
    }
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        pos[0] = pEsp->Pos[0];
        pos[1] = pEsp->Pos[1];
        pos[2] = pEsp->Pos[2];
        Esp_child_call(pEsp, 0x1503, (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX, pos, 0);
        pEsp->Be_flg = 0;
        return;
    }
    if (pEsp->Free4 % 2 == 0) {
        Esp_child_call(pEsp, 0x3003603, (u16)pEsp->DirY | (((pEsp->Mag >> 1) - (pEsp->Mag >> 2) + (s8)Rnd() * 8) << 16),
                    &IDMATRIX, pEsp->Pos, 0);
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        if (pEsp->Free2 == 0) {
            pos[0] = pEsp->Pos[0];
            pos[1] = pEsp->Pos[1] + 400;
            pos[2] = pEsp->Pos[2];
            Esp_child_call(pEsp, 0x205, (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX, pos, 0);
        }
        pEsp->Be_flg = 0;
    }
    pEsp->Free4++;
}

void Esp_13(ESP_WORK *pEsp) {
}

void Esp_14(ESP_WORK *pEsp) {
}

void Esp_15(ESP_WORK *pEsp) {
    s16 vec[3];
    VECTOR pos;
    VECTOR mid;
    OM_ESP_SET set;
    u32 ret;
    ESP_WORK *pNew;
    long y;

    ret = 0;
    if (pEsp->DirY) {
        pEsp->Free4 = pEsp->DirY;
        pEsp->DirY = 0;
    }
    ret |= pEsp->Ev_flg & ESP_EV_HIT;
    ret |= Weapon_at_ck(&pEsp->Workm, *(void **)Aim_dat_tbl, pEsp->Routine1 + 6);
    ret |= Weapon_at_ck_obj(&pEsp->Workm, *(void **)Aim_dat_tbl, pEsp->Routine1 + 6);
    pEsp->Cnt++;
    if (pEsp->Cnt >= 15) {
        ret |= 1;
    }
    pos.vx = (s8)Rnd_tbl[Rnd()] >> 1;
    pos.vy = 0;
    pos.vz = (s8)Rnd_tbl[Rnd()] >> 1;
    Esp_child_call(pEsp, 0xC03, 0x10000000, &pEsp->Workm, (long *)&pos, 0);
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        ret |= 1;
        pos.vx = pEsp->Pos[0];
        pos.vy = pEsp->Pos[1];
        pos.vz = pEsp->Pos[2];
        set.pPos = (long *)&pos;
        set.Ofs_x = 0;
        set.Ofs_y = 0;
        set.Ofs_z = 0;
        set.Dir = pEsp->Free4;
        Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[15]);
        Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[15]);
        y = Water_ck(pEsp->Pos[0], pEsp->Pos[2]);
        if (y != 1) {
            Esp_child_call(pEsp, 0x71C, (u16)pEsp->Free4 | 0xC000000, &IDMATRIX, (long *)&pos, 0);
            Esp_child_call(pEsp, 0x91C, (u16)pEsp->Free4 | 0x15000000, &IDMATRIX, (long *)&pos, 0);
            vec[0] = ANG_90;
            vec[1] = 0;
            vec[2] = 0;
            Esp_child_call(pEsp, 0x20E, (u16)pEsp->Free4 | 0x20000000, &IDMATRIX, (long *)&pos, vec);
            vec[0] = ANG_90;
            vec[1] = 0;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x30E, (u16)pEsp->Free4 | 0x28000000, &IDMATRIX, (long *)&pos, vec);
            mid.vx = (pEsp->Pos[0] + pEsp->Old_pos[0]) / 2;
            mid.vy = (pEsp->Pos[1] + pEsp->Old_pos[1]) / 2;
            mid.vz = (pEsp->Pos[2] + pEsp->Old_pos[2]) / 2;
            switch (pEsp->Routine1) {
            case 0:
                Esp_child_call(pEsp, 0x3000A03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
                break;
            case 1:
                Esp_child_call(pEsp, 0x3000A03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
                break;
            case 2:
                Esp_child_call(pEsp, 0x2000A03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
                break;
            case 3:
                Esp_child_call(pEsp, 0xA03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
                break;
            }
            Snd_se_stad(0x1022A, (SND_POS *)pEsp->Pos, 0, 0);
            pEsp->Be_flg = 0;
            return;
        }
        Esp_child_call(pEsp, 0x91C, (u16)pEsp->Free4 | 0x15000000, &IDMATRIX, (long *)&pos, 0);
        vec[0] = ANG_90;
        vec[1] = 0;
        vec[2] = 0;
        Esp_child_call(pEsp, 0x20E, (u16)pEsp->Free4 | 0x20000000, &IDMATRIX, (long *)&pos, vec);
        vec[0] = ANG_90;
        vec[1] = 0;
        vec[2] = ANG_90;
        Esp_child_call(pEsp, 0x30E, (u16)pEsp->Free4 | 0x28000000, &IDMATRIX, (long *)&pos, vec);
    }
    mid.vx = (pEsp->Pos[0] + pEsp->Old_pos[0]) / 2;
    mid.vy = (pEsp->Pos[1] + pEsp->Old_pos[1]) / 2;
    mid.vz = (pEsp->Pos[2] + pEsp->Old_pos[2]) / 2;
    if (ret) {
        switch (pEsp->Routine1) {
        case 0:
            Snd_se_stad(0x1010E, (SND_POS *)pEsp->Pos, 0, 0);
            Esp_child_call(pEsp, 0x203, (u16)pEsp->Free4 | 0x9000000, &IDMATRIX, (long *)&mid, 0);
            set.pPos = pEsp->Pos;
            set.Ofs_x = 0;
            set.Ofs_y = 0;
            set.Ofs_z = 0;
            set.Dir = pEsp->Free4;
            Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[15]);
            Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[15]);
            break;
        case 1:
            Snd_se_stad(0x1010F, (SND_POS *)pEsp->Pos, 0, 0);
            Esp_child_call(pEsp, 0x3000903, (u16)pEsp->Free4 | 0x28000000, &IDMATRIX, (long *)&mid, 0);
            Esp_child_call(pEsp, 0x3000A03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
            pos.vx = pEsp->Pos[0];
            pos.vy = pEsp->Pos[1];
            pos.vz = pEsp->Pos[2];
            Esp_child_call(pEsp, 0x1000803, (u16)pEsp->Free4 | 0x30000000, &IDMATRIX, (long *)&pos, 0);
            if (pEsp->Ev_flg & ESP_EV_WALL) {
                Esp_child_call(pEsp, 0x3000D03, (u16)(pEsp->Free4 - 250) | 0x30000000, &IDMATRIX, pEsp->Old_pos, 0);
                Esp_child_call(pEsp, 0x3000D03, (u16)(pEsp->Free4 + 250) | 0x30000000, &IDMATRIX, pEsp->Old_pos, 0);
            } else {
                Esp_child_call(pEsp, 0x3000D03, (u16)pEsp->Free4 | 0x32000000, &IDMATRIX, pEsp->Old_pos, 0);
                Esp_child_call(pEsp, 0x3000D03, (u16)(pEsp->Free4 - 350) | 0x30000000, &IDMATRIX, pEsp->Old_pos, 0);
                Esp_child_call(pEsp, 0x3000D03, (u16)(pEsp->Free4 + 350) | 0x30000000, &IDMATRIX, pEsp->Old_pos, 0);
            }
            set.pPos = pEsp->Pos;
            set.Ofs_x = 0;
            set.Ofs_y = 0;
            set.Ofs_z = 0;
            set.Dir = pEsp->Free4;
            Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[16]);
            Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[16]);
            break;
        case 2:
            Snd_se_stad(0x10110, (SND_POS *)pEsp->Pos, 0, 0);
            Esp_child_call(pEsp, 0x2000903, (u16)pEsp->Free4 | 0x28000000, &IDMATRIX, (long *)&mid, 0);
            Esp_child_call(pEsp, 0x2000A03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
            pos.vx = pEsp->Pos[0];
            pos.vy = pEsp->Pos[1] - 100;
            pos.vz = pEsp->Pos[2];
            pNew = Esp_child_call(pEsp, 0x3000E00, (u16)pEsp->Free4 | 0x24000000, &IDMATRIX, (long *)&pos, 0);
            if (pNew != (ESP_WORK *)-1) {
                if (pEsp->Ev_flg & ESP_EV_HIT) {
                    pNew->Wait = 1;
                } else {
                    pNew->Wait = 0;
                }
            }
            pos.vx = pEsp->Pos[0];
            pos.vy = pEsp->Pos[1] + 300;
            pos.vz = pEsp->Pos[2];
            Esp_child_call(pEsp, 0x3001000, (u16)pEsp->Free4 | 0x24000000, &IDMATRIX, (long *)&pos, 0);
            break;
        case 3:
            Snd_se_stad(0x10111, (SND_POS *)pEsp->Pos, 0, 0);
            Esp_child_call(pEsp, 0x2203, (u16)pEsp->Free4 | 0x34000000, &IDMATRIX, (long *)&mid, 0);
            Esp_child_call(pEsp, 0xA03, (u16)pEsp->Free4 | 0x38000000, &IDMATRIX, (long *)&mid, 0);
            pNew = Esp_child_call(pEsp, 0x2003, (u16)pEsp->Free4 | 0x10000000, &IDMATRIX, pEsp->Old_pos, 0);
            if (pNew != (ESP_WORK *)-1) {
                if (pEsp->Ev_flg & ESP_EV_WALL) {
                    pNew->Wait = 1;
                } else {
                    pNew->Wait = 0;
                }
            }
            Esp_child_call(pEsp, 0xB03, (u16)pEsp->Free4 | 0x28000000, &IDMATRIX, pEsp->Old_pos, 0);
            break;
        }
        pEsp->Be_flg = 0;
    }
}

void Esp_16(ESP_WORK *pEsp) {
    long pos2[3];
    long pos[4];
    s16 vec[3];
    u32 flg;
    ESP_WORK *pNew;

    flg = 0;
    switch (*(u8 *)&pEsp->Free0) {
    case 0:
        if (pEsp->DirY) {
            pEsp->Free4 = pEsp->DirY;
            pEsp->DirY = 0;
        }
        switch (pEsp->Routine1) {
        case 0:
            vec[0] = 0;
            vec[1] = 0;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x18000000, &pEsp->Workm, 0, vec);
            vec[0] = 0;
            vec[1] = ANG_90;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x18000000, &pEsp->Workm, 0, vec);
        }
        (*(u8 *)&pEsp->Free0)++;
    case 1:
        if (pEsp->Pos[0] >= 31000) {
            flg |= 1;
        }
        if (pEsp->Pos[0] <= -31000) {
            flg |= 1;
        }
        if (pEsp->Pos[2] >= 31000) {
            flg |= 1;
        }
        if (pEsp->Pos[2] <= -31000) {
            flg |= 1;
        }
        if (pEsp->Free3 != 0) {
            if (pEsp->Free3 == 10) {
                pEsp->Be_flg = ESPF_ON;
                Esp_kill(0xD02, &pEsp->Workm);
            }
            pEsp->Free3--;
            if (pEsp->Free3 == 1) {
                pEsp->Be_flg = 0;
            }
            return;
        }
        if (pEsp->Trans_y >= 30000) {
            pNew = Esp_call(ESP_BIT((u8)(pEsp->Id & 0xF), 0, pEsp->Eff_seq, pEsp->Eff_type), ESP_MAG_DIR(pEsp->Mag, pEsp->DirY), &pEsp->Workm, 0, 0);
            Esp_speed_move(pNew);
            Esp_pos_calc(pNew);
            pEsp->Free3 = 10;
        }
        if (pEsp->Ev_flg & ESP_EV_HIT) {
            flg |= 1;
        }
        pos[0] = (pEsp->Pos[0] + pEsp->Old_pos[0]) / 2;
        pos[1] = (pEsp->Pos[1] + pEsp->Old_pos[1]) / 2;
        pos[2] = (pEsp->Pos[2] + pEsp->Old_pos[2]) / 2;
        flg |= Weapon_at_ck(&pEsp->Workm, *(void **)Aim_dat_tbl, ITEM_ROCKET_LAUNCHER);
        flg |= Weapon_at_ck_obj(&pEsp->Workm, *(void **)Aim_dat_tbl, ITEM_ROCKET_LAUNCHER);
        pos2[0] = (s8)Rnd_tbl[Rnd()] >> 1;
        pos2[1] = 500;
        pos2[2] = (s8)Rnd_tbl[Rnd()] >> 1;
        Esp_child_call(pEsp, 0xC03, 0x18000000, &pEsp->Workm, pos2, 0);
        if (flg) {
            Esp_kill(0xD02, &pEsp->Workm);
            Snd_se_stad(0x1010A, (SND_POS *)pEsp->Pos, 0, 0);
            Esp_child_call(pEsp, 0x203, (u16)pEsp->Free4 | 0xD000000, &IDMATRIX, pos, 0);
            pEsp->Be_flg = 0;
        }
        break;
    }
}

void Esp_17(ESP_WORK *pEsp) {
    GAME_WORK *pG;
    s16 vec[3];
    long pos[4];
    VECTOR mid;
    OM_ESP_SET set;
    PL_HIT hit;
    u32 flg;
    u32 rum;
    u8 se;
    u8 *pTbl;
    u8 *pTbl2;
    ESP_WORK *pNew;
    int n;
    u8 i;

    pG = &G;
    flg = 0;
    rum = 0;
    switch (*(u8 *)&pEsp->Free0) {
    case 0:
        if (pEsp->DirY) {
            pEsp->Free4 = pEsp->DirY;
            pEsp->DirY = 0;
        }
        switch (pEsp->Type) {
        case ESP_ROCKET_NEMESIS:
        case ESP_ROCKET_RECOIL:
            vec[0] = 0;
            vec[1] = 0;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x20000000, &pEsp->Workm, 0, vec);
            vec[0] = 0;
            vec[1] = ANG_90;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x20000000, &pEsp->Workm, 0, vec);
            break;
        case ESP_ROCKET_HELI:
            vec[0] = 0;
            vec[1] = 0;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x18000000, &pEsp->Workm, 0, vec);
            vec[0] = 0;
            vec[1] = ANG_90;
            vec[2] = ANG_90;
            Esp_child_call(pEsp, 0x3000D02, 0x18000000, &pEsp->Workm, 0, vec);
            pos[0] = 0;
            pos[1] = -500;
            pos[2] = 0;
            vec[0] = 0;
            vec[1] = 0;
            vec[2] = 0;
            Esp_child_call(pEsp, 0x805, 0x8000000, &pEsp->Workm, pos, vec);
            vec[0] = 0;
            vec[1] = ANG_90;
            vec[2] = 0;
            Esp_child_call(pEsp, 0x805, 0x8000000, &pEsp->Workm, pos, vec);
            break;
        }
        (*(u8 *)&pEsp->Free0)++;
    case 1:
        if (pEsp->Pos[0] >= 31000) {
            flg |= 1;
        }
        if (pEsp->Pos[0] <= -31000) {
            flg |= 1;
        }
        if (pEsp->Pos[2] >= 31000) {
            flg |= 1;
        }
        if (pEsp->Pos[2] <= -31000) {
            flg |= 1;
        }
        if (pEsp->Free3 != 0) {
            if (pEsp->Free3 == 10) {
                pEsp->Be_flg = ESPF_ON;
                Esp_kill(0xD02, &pEsp->Workm);
                Esp_kill(0x805, &pEsp->Workm);
            }
            pEsp->Free3--;
            if (pEsp->Free3 == 1) {
                pEsp->Be_flg = 0;
            }
            return;
        }
        if (pEsp->Trans_y >= 30000) {
            pNew = Esp_call(ESP_BIT((u8)(pEsp->Id & 0xF), 0, pEsp->Eff_seq, pEsp->Eff_type), ESP_MAG_DIR(pEsp->Mag, pEsp->DirY), &pEsp->Workm, 0, 0);
            Esp_speed_move(pNew);
            Esp_pos_calc(pNew);
            pEsp->Free3 = 10;
        }
        set.pPos = pEsp->Pos;
        set.Ofs_x = 0;
        set.Ofs_y = 0;
        set.Ofs_z = 0;
        set.Dir = pEsp->Free4;
        switch (pEsp->Type) {
        case ESP_ROCKET_NEMESIS:
            pTbl = ((u8 **)pEsp_hit_tbl)[7];
            pTbl2 = ((u8 **)pEsp_hit_tbl)[9];
            break;
        case ESP_ROCKET_RECOIL:
            pTbl = ((u8 **)pEsp_hit_tbl)[8];
            pTbl2 = ((u8 **)pEsp_hit_tbl)[10];
            break;
        case ESP_ROCKET_HELI:
            pTbl = ((u8 **)pEsp_hit_tbl)[24];
            pTbl2 = ((u8 **)pEsp_hit_tbl)[25];
            break;
        case ESP_ROCKET_50D:
            pTbl = ((u8 **)pEsp_hit_tbl)[32];
            pTbl2 = ((u8 **)pEsp_hit_tbl)[33];
            break;
        }
        switch (pEsp->Type) {
        case ESP_ROCKET_NEMESIS:
        case ESP_ROCKET_RECOIL:
        case ESP_ROCKET_HELI:
        case ESP_ROCKET_50D:
            rum = flg |= Blast_at_ck(&set, (OM_HIT_DAT *)pTbl);
            flg |= Blast_at_ck_obj(&set, (OM_HIT_DAT *)pTbl);
            flg |= Blast_at_ck_em((ENEMY_WORK *)pEsp->pEm, &set, (OM_HIT_DAT *)pTbl2);
            break;
        }
        if (flg) {
            if (flg & 0x80000000) {
                n = Cdir_ck_dir(pEsp->Free4, PL->Cdir_y);
                if (n) {
                    PL->Cdir_y = pEsp->Free4;
                } else {
                    PL->Cdir_y = pEsp->Free4 + ANG_180;
                }
                if (PL->Routine_0 == RT_DAMAGE) {
                    PL->Routine_1 = (pTbl[1] - 0x18) * 2 + 8 + n;
                }
            }
            if (flg & 0x40000000) {
                n = Cdir_ck_dir(pEsp->Free4, G.pEnemy[1]->Cdir_y);
                if (n) {
                    G.pEnemy[1]->Cdir_y = pEsp->Free4;
                } else {
                    G.pEnemy[1]->Cdir_y = pEsp->Free4 + ANG_180;
                }
                if (G.pEnemy[1]->Routine_0 == RT_DAMAGE) {
                    G.pEnemy[1]->Routine_1 = (pTbl2[1] - 0x18) * 2 + 8 + n;
                }
            }
        }
        if (pEsp->Ev_flg & ESP_EV_HIT) {
            flg |= 1;
            pEsp->Wait = 1;
        }
        switch (pEsp->Type) {
        case ESP_ROCKET_NEMESIS:
        case ESP_ROCKET_RECOIL:
        case ESP_ROCKET_HELI:
            hit.pPos = pEsp->Pos;
            hit.pSize = Esp_17_size0;
            hit.Dir = pEsp->Free4;
            hit.Flg = 0x42;
            Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, PL);
            hit.pPos = pEsp->Pos;
            hit.pSize = Esp_17_size1;
            hit.Dir = pEsp->Free4;
            hit.Flg = 0x41;
            Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, PL);
            if (G.Status_flg & STAT_SUB_PLAYER) {
                hit.pPos = pEsp->Pos;
                hit.pSize = Esp_17_size0;
                hit.Dir = pEsp->Free4;
                hit.Flg = 0x42;
                Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, G.pEnemy[1]);
                hit.pPos = pEsp->Pos;
                hit.pSize = Esp_17_size1;
                hit.Dir = pEsp->Free4;
                hit.Flg = 0x41;
                Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, G.pEnemy[1]);
            }
            break;
        }
        mid.vx = (pEsp->Pos[0] + pEsp->Old_pos[0]) / 2;
        mid.vy = (pEsp->Pos[1] + pEsp->Old_pos[1]) / 2;
        mid.vz = (pEsp->Pos[2] + pEsp->Old_pos[2]) / 2;
        switch (pEsp->Type) {
        case ESP_ROCKET_NEMESIS:
            pos[0] = (s8)Rnd_tbl[Rnd()] >> 1;
            pos[1] = 500;
            pos[2] = (s8)Rnd_tbl[Rnd()] >> 1;
            Esp_child_call(pEsp, 0xC03, 0x18000000, &pEsp->Workm, pos, 0);
            if (flg) {
                se = 8;
                if (*((u8 *)pEsp->pEm + 0x12F) == Cd.pSed[3]) {
                    se += 0x10;
                }
                Esp_kill(0xD02, &pEsp->Workm);
                Snd_se_stad(se | 0x10300, (SND_POS *)pEsp->Pos, 0, 0);
                Esp_child_call(pEsp, 0x203, (u16)pEsp->Free4 | 0xD000000, &IDMATRIX, (long *)&mid, 0);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 0);
                }
                (*(u8 *)&pEsp->Free0)++;
                pEsp->Be_flg = ESPF_ON;
            }
            break;
        case ESP_ROCKET_RECOIL:
            pos[0] = (s8)Rnd_tbl[Rnd()] >> 1;
            pos[1] = 500;
            pos[2] = (s8)Rnd_tbl[Rnd()] >> 1;
            Esp_child_call(pEsp, 0xC03, 0x1C000000, &pEsp->Workm, pos, 0);
            if (flg) {
                se = 8;
                if (*((u8 *)pEsp->pEm + 0x12F) == Cd.pSed[3]) {
                    se += 0x10;
                }
                Esp_kill(0xD02, &pEsp->Workm);
                Snd_se_stad(se | 0x10300, (SND_POS *)pEsp->Pos, 0, 0);
                Esp_child_call(pEsp, 0x203, (u16)pEsp->Free4 | 0xD000000, &IDMATRIX, (long *)&mid, 0);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 1);
                }
                (*(u8 *)&pEsp->Free0)++;
                pEsp->Be_flg = ESPF_ON;
                Fade_set(0, 0, 0, 1, 0xFFFFFF, 0, 8);
                if (pEsp->Wait) {
                    G.Status_flg |= STAT_QUAKE2;
                }
            }
            break;
        case ESP_ROCKET_HELI:
            pos[0] = (s8)Rnd_tbl[Rnd()] >> 1;
            pos[1] = 500;
            pos[2] = (s8)Rnd_tbl[Rnd()] >> 1;
            Esp_child_call(pEsp, 0xC03, 0x13000000, &pEsp->Workm, pos, 0);
            if (flg) {
                se = 0xE;
                if (*((u8 *)pEsp->pEm + 0x12F) == Cd.pSed[3]) {
                    se += 0x10;
                }
                Esp_kill(0xD02, &pEsp->Workm);
                Esp_kill(0x805, &pEsp->Workm);
                Snd_se_stad(se | 0x10200, (SND_POS *)pEsp->Pos, 0, 0);
                Esp_child_call(pEsp, 0x203, (u16)pEsp->Free4 | 0xD000000, &IDMATRIX, (long *)&mid, 0);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 0);
                }
                (*(u8 *)&pEsp->Free0)++;
                pEsp->Be_flg = ESPF_ON;
            }
            break;
        case ESP_ROCKET_50D:
        case ESP_ROCKET_50D_SHOW:
            pos[0] = (s8)Rnd_tbl[Rnd()];
            pos[1] = 500;
            pos[2] = (s8)Rnd_tbl[Rnd()];
            Esp_child_call(pEsp, 0x3D, ((s8)Rnd() + 0x1200) * 2 << 16, &pEsp->Workm, pos, 0);
            if (flg) {
                Esp_child_call(pEsp, 0x10C, (u16)pEsp->Free4 | 0x10000000, &IDMATRIX, (long *)&mid, 0);
                pEsp->Be_flg = 0;
            }
            break;
        }
        break;
    case 2:
        if (pEsp->Cnt == 2) {
            set.pPos = pEsp->Pos;
            set.Ofs_x = 0;
            set.Ofs_y = 0;
            set.Ofs_z = 0;
            set.Dir = pEsp->Free4;
            switch (pEsp->Type) {
            case ESP_ROCKET_NEMESIS:
                rum |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[11]);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 0);
                }
                pEsp->Be_flg = 0;
                break;
            case ESP_ROCKET_RECOIL:
                rum |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[12]);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 1);
                }
                break;
            case ESP_ROCKET_HELI:
                rum |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[11]);
                if (rum & 0x80000000) {
                    Rumble_play(Esp_rumble_tbl, 0);
                }
                pEsp->Be_flg = 0;
                break;
            }
        }
        if (pEsp->Type == ESP_ROCKET_RECOIL) {
            if (pEsp->Cnt == 1) {
                Esp_child_call(pEsp, 0x3000903, (u16)(pEsp->Free4 - ANG_180) | 0x30000000, &IDMATRIX, pEsp->Old_pos, 0);
                Esp_child_call(pEsp, 0x3000A03, (u16)(pEsp->Free4 - ANG_180) | 0x40000000, &IDMATRIX, pEsp->Old_pos, 0);
            }
            if (pEsp->Cnt == 2) {
                Esp_child_call(pEsp, 0x3000B03, (u16)(pEsp->Free4 - ANG_180) | 0x40000000, &IDMATRIX, pEsp->Old_pos, 0);
            }
            if (pEsp->Cnt > 1 && pEsp->Cnt < 6) {
                s16 dofs[3] = {-1824, -0x800, 1824};
                s16 spd[3] = {-20, 20, -20};

                for (i = 0; i < 3; i++) {
                    pNew = Esp_child_call(pEsp, 0x3001F03,
                                       (0x3000 - pEsp->Cnt * 2000) << 16 |
                                           (u16)(pEsp->Free4 + (s8)Rnd_tbl[Rnd()] + dofs[i]),
                                       &IDMATRIX, pEsp->Old_pos, 0);
                    if (pNew != (ESP_WORK *)-1) {
                        pNew->Speed_y = spd[i];
                    }
                }
            }
            if (pEsp->Wait) {
                switch (pEsp->Cnt) {
                case 2:
                    break;
                case 8:
                    G.Status_flg &= ~STAT_QUAKE2;
                    G.Status_flg |= STAT_QUAKE1;
                    break;
                case 15:
                    G.Status_flg &= ~STAT_QUAKE1;
                    break;
                }
            }
            if (pEsp->Cnt >= 16) {
                pEsp->Be_flg = 0;
            }
        }
        pEsp->Cnt++;
        break;
    }
}

void Esp_18(ESP_WORK *pEsp) {
    long pos[3];
    s16 vec[3];

    switch (pEsp->Routine1) {
    case 0:
        pEsp->Routine1++;
    case 1:
        pos[0] = pEsp->Pos2[0];
        pos[1] = pEsp->Pos2[1] - 100;
        pos[2] = pEsp->Pos2[2];
        vec[0] = 0;
        vec[1] = 0;
        vec[2] = 0;
        Esp_child_call(pEsp, 0x805, ((pEsp->Mag >> 1) << 16) | (u16)pEsp->DirY, pEsp->pMat, pos, vec);
        vec[0] = 0;
        vec[1] = ANG_90;
        vec[2] = 0;
        Esp_child_call(pEsp, 0x805, ((pEsp->Mag >> 1) << 16) | (u16)pEsp->DirY, pEsp->pMat, pos, vec);
        pEsp->Routine1++;
        break;
    default:
        pos[0] = (s8)Rnd_tbl[Rnd()] >> 1;
        pos[1] = -150;
        pos[2] = (s8)Rnd_tbl[Rnd()] >> 1;
        Esp_child_call(pEsp, 0xC03, ((pEsp->Mag >> 1) << 16) | (u16)pEsp->DirY, pEsp->pMat, pos, 0);
        break;
    }
}

void Esp_19(ESP_WORK *pEsp) {
    long pos[3];

    switch (pEsp->Routine1) {
    case 0:
        Esp_child_call(pEsp, 0x3000903, (u16)pEsp->DirY | (((pEsp->Mag * 0x4000) >> 12) << 16), &IDMATRIX,
                    pEsp->Pos, 0);
        Esp_child_call(pEsp, 0x3000A03, (u16)pEsp->DirY | (((pEsp->Mag * 0x5000) >> 12) << 16), &IDMATRIX,
                    pEsp->Pos, 0);
        pEsp->Routine1++;
        break;
    case 2:
        pos[0] = pEsp->Pos[0];
        pos[1] = pEsp->Pos[1];
        pos[2] = pEsp->Pos[2];
        Esp_child_call(pEsp, 0x1000803, (u16)pEsp->DirY | (((pEsp->Mag * 0x4400) >> 12) << 16), &IDMATRIX,
                    pos, 0);
        pEsp->Be_flg = 0;
        break;
    case 1:
    default:
        pEsp->Routine1++;
        break;
    }
}

void Esp_1a(ESP_WORK *pEsp) {
    if (pEsp->Routine1 == 1) {
        pEsp->Pos_x += pEsp->Free0 * 16;
        pEsp->Pos_y += pEsp->Free1 * 16;
    }
}

#pragma dont_inline on
void Esp_1b(ESP_WORK *pEsp) {
    OM_ESP_SET set;
    u8 ret;

    ret = 0;
    switch (*(u8 *)&pEsp->Free0) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        (*(u8 *)&pEsp->Free0)++;
        break;
    case 1:
        pEsp->Mag += (s16)(((s16)pEsp->Mag_spd * (s16)pEsp->Mag) >> 12);
        pEsp->Mag_spd -= pEsp->Mag_acc;
        break;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Be_flg &= 0xFFFF & ~ESPF_MOVE;
        pEsp->Be_flg &= 0xFFFF & ~ESPF_GROUND;
        pEsp->Be_flg |= ESPF_ANIM;
        pEsp->Routine0 = 0;
    }
    if (pEsp->Free4) {
        pEsp->Free3++;
        if (pEsp->Free3 > 20) {
            pEsp->Free4 = 0;
        }
        if (pEsp->Free3 > 15) {
            set.pPos = pEsp->Pos;
            set.Ofs_x = 0;
            set.Ofs_y = 0;
            set.Ofs_z = 0;
            set.Dir = pEsp->DirY;
            ret |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[19]);
            ret |= Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[19]);
            if (ret) {
                pEsp->Be_flg = 0;
            }
        }
    }
}
#pragma dont_inline reset

void Esp_1c(ESP_WORK *pEsp) {
    s16 ofs[3] = {-200, 0, 200};
    s16 spd[3] = {-2, 0, -2};
    ESP_WORK *pNew;
    u8 i;

    pEsp->Cnt++;
    if (pEsp->Cnt & 1) {
        for (i = 0; i < 3; i++) {
            pNew = Esp_child_call(pEsp, 0x2103,
                               (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] + ofs[i]) |
                                   ((0x2800 - pEsp->Cnt * 1000) << 16),
                               &IDMATRIX, pEsp->Old_pos, 0);
            if (pNew != (ESP_WORK *)-1) {
                pNew->Speed_x -= pEsp->Cnt * 10;
                pNew->Speed_y = spd[i];
                if (pEsp->Free4 == 0) {
                    pNew->Free4 = 1;
                }
            }
        }
        if (pEsp->Wait) {
            pEsp->Be_flg = 0;
        }
    }
    if (pEsp->Cnt >= 5) {
        pEsp->Be_flg = 0;
    }
}

#pragma dont_inline on
void Esp_1d(ESP_WORK *pEsp) {
    long pos[3];
    ESP_WORK *pNew;

    switch (pEsp->Routine1) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, 0);
        pEsp->Routine1++;
        break;
    case 1:
        pEsp->Mag += (s16)(((s16)pEsp->Mag_spd * (s16)pEsp->Mag) >> 12);
        pEsp->Mag_spd -= pEsp->Mag_acc;
        break;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Be_flg &= 0xFFFF & ~ESPF_MOVE;
        pEsp->Be_flg &= 0xFFFF & ~ESPF_GROUND;
    }
    if ((pEsp->Ev_flg & ESP_EV_WALL) && pEsp->Cnt < 8) {
        pos[0] = pEsp->Old_pos[0];
        pos[1] = pEsp->Old_pos[1];
        pos[2] = pEsp->Old_pos[2];
        pNew = Esp_child_call(pEsp, 0x505, (u16)pEsp->DirY | ((pEsp->Mag - (s8)Rnd() * 16) << 16), &IDMATRIX,
                           pos, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Free4 = 1;
            if (!(pEsp->Ev_flg & ESP_EV_SURF_WALL)) {
                pNew->Free4 |= 0x80;
            }
        }
        pEsp->Cnt = 8;
    } else {
        switch (pEsp->Cnt) {
        case 1:
        case 7:
            pos[0] = pEsp->Old_pos[0];
            pos[1] = pEsp->Old_pos[1];
            pos[2] = pEsp->Old_pos[2];
            pNew = Esp_child_call(pEsp, 0x405, (u16)pEsp->DirY | ((pEsp->Mag - (s8)Rnd() * 16) << 16),
                               &IDMATRIX, pos, 0);
            if (pNew != (ESP_WORK *)-1) {
                pNew->Speed_x = (Rnd_tbl[Rnd()] & 0x1F) + 80;
                if (pEsp->Cnt == 7) {
                    pNew->Free4 = 1;
                }
            }
        }
        pEsp->Cnt++;
    }
}
#pragma dont_inline reset

void Esp_1e(ESP_WORK *pEsp) {
    long pos[3];
    OM_ESP_SET set;
    u8 ret;

    ret = 0;
    switch (pEsp->Routine1) {
    case 0:
        if (pEsp->Type == ESP_FLAME_TRAIL) {
            pEsp->Cnt = (Rnd_tbl[Rnd()] & 0xF) + 16;
            pEsp->Wait = (pEsp->Mag * ((Rnd_tbl[Rnd()] & 0xF) + 16)) >> 11;
        } else {
            pEsp->Cnt = (Rnd_tbl[Rnd()] & 0xF) + 24;
            pEsp->Wait = (pEsp->Mag * ((Rnd_tbl[Rnd()] & 0xF) + 24)) >> 11;
            if (!(pEsp->Free4 & 0x80)) {
                pEsp->Be_flg &= 0xFFFF & ~ESPF_MOVE;
            }
        }
        pEsp->Free3 = 0;
        pEsp->Routine1++;
    case 1:
        pEsp->Pos_y -= pEsp->Cnt;
        pEsp->Mag -= pEsp->Wait;
        if (pEsp->Type == ESP_FLAME_TRAIL) {
            if (pEsp->Free4) {
                pEsp->Free3++;
                if (pEsp->Free3 > 20) {
                    pEsp->Free4 = 0;
                }
                if (pEsp->Free3 > 15) {
                    set.pPos = pEsp->Pos;
                    set.Ofs_x = 0;
                    set.Ofs_y = 0;
                    set.Ofs_z = 0;
                    set.Dir = pEsp->DirY;
                    ret |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[17]);
                    ret |= Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[17]);
                    if (ret) {
                        pEsp->Pos_y += pEsp->Cnt * 32;
                        pEsp->Mag += pEsp->Wait * 32;
                        pEsp->Free4 = 0;
                    }
                }
            }
        } else if (pEsp->Mag <= 0x2000) {
            pEsp->Be_flg |= ESPF_MOVE;
        }
        if (pEsp->Pos_y <= 1280 || pEsp->Mag <= 0x300) {
            pEsp->Be_flg = 0;
        }
        break;
    }
    if (pEsp->Ev_flg & ESP_EV_WATER) {
        pos[0] = pEsp->Pos[0];
        pos[1] = pEsp->Pos[1];
        pos[2] = pEsp->Pos[2];
        Esp_child_call(pEsp, 0x1503, ((pEsp->Mag >> 2) << 16) | (u16)pEsp->DirY, pEsp->pMat, pos, 0);
        pEsp->Be_flg = 0;
        return;
    }
    if (pEsp->Speed_x < 0 || (pEsp->Ev_flg & ESP_EV_WALL)) {
        if (pEsp->Add_x == 0) {
            pEsp->Speed_y = 0;
            pEsp->Add_y = 0;
        }
        pEsp->Speed_x = 0;
        pEsp->Add_x = 0;
    }
    if (pEsp->Ev_flg & ESP_EV_GROUND) {
        pEsp->Speed_y = 0;
        if (!(pEsp->Ev_flg & ESP_EV_SURF_GROUND)) {
            pos[0] = pEsp->Pos[0];
            pos[1] = pEsp->Pos[1];
            pos[2] = pEsp->Pos[2];
            Esp_child_call(pEsp, 0x1503, ((pEsp->Mag >> 2) << 16) | (u16)pEsp->DirY, pEsp->pMat, pos, 0);
            pEsp->Be_flg = 0;
        }
    }
}

void Esp_1f(ESP_WORK *pEsp) {
    OM_ESP_SET set;
    long pos[4];
    ESP_WORK *pNew;
    u32 i;

    for (i = 0; i < 2; i++) {
        pNew = Esp_child_call(pEsp, 0x3000F00, (pEsp->Mag << 16) | (u16)(pEsp->DirY + (s8)Rnd() * 4), pEsp->pMat,
                           pEsp->Pos2, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_x = (Rnd_tbl[Rnd()] & 0x3F) + 130;
            pNew->Speed_y = (Rnd_tbl[Rnd()] & 0x7F) - 100;
        }
    }
    set.pPos = pEsp->Pos;
    set.Ofs_x = 0;
    set.Ofs_y = 0;
    set.Ofs_z = 0;
    set.Dir = pEsp->DirY;
    Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[18]);
    Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[18]);
    pEsp->Cnt++;
    if (pEsp->Cnt > 2) {
        if (pEsp->Wait) {
            pos[0] = pEsp->Pos[0];
            pos[1] = pEsp->Pos[1];
            pos[2] = pEsp->Pos[2];
            Esp_child_call(pEsp, 0x2000E03, (u16)pEsp->DirY | 0x20000000, &IDMATRIX, pos, 0);
        }
        pEsp->Be_flg = 0;
    }
}

void Esp_20(ESP_WORK *pEsp) {
    long pos[3];

    switch (pEsp->Routine1) {
    case 0:
        Esp_child_call(pEsp, 0x108, (u16)pEsp->DirY | 0x10000000, pEsp->pMat, pEsp->Pos2, 0);
        pEsp->Routine1++;
        break;
    case 1:
        Esp_child_call(pEsp, 0x9, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 7 + ANG_180) | 0x9000000, pEsp->pMat,
                    pEsp->Pos2, 0);
        Esp_child_call(pEsp, 0x9, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 7 + ANG_180) | 0xB000000, pEsp->pMat,
                    pEsp->Pos2, 0);
        Esp_child_call(pEsp, 0x109, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 4 + ANG_180) | 0xA000000,
                    pEsp->pMat, pEsp->Pos2, 0);
        Esp_child_call(pEsp, 0x209, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 2 + ANG_180) | 0x7000000,
                    pEsp->pMat, pEsp->Pos2, 0);
        Esp_child_call(pEsp, 0x309, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 6 + ANG_180) | 0x8000000,
                    pEsp->pMat, pEsp->Pos2, 0);
        Esp_child_call(pEsp, 0x9, (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()] * 7) | 0xB000000, pEsp->pMat,
                    pEsp->Pos2, 0);
        pos[0] = pEsp->Pos2[0];
        pos[1] = pEsp->Pos2[1] + 200;
        pos[2] = pEsp->Pos2[2];
        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0x300, 0x10000000, pEsp->pMat, pos, 0);
        pEsp->Routine1++;
        break;
    case 2:
        pEsp->Cnt++;
        if (pEsp->Cnt > 8) {
            pEsp->Routine1++;
        }
        break;
    case 3:
        pos[0] = pEsp->Pos2[0];
        pos[1] = pEsp->Pos2[1] + 200;
        pos[2] = pEsp->Pos2[2];
        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0x200, 0x10000000, pEsp->pMat, pos, 0);
        pEsp->Be_flg = 0;
        break;
    }
}

void Esp_21(ESP_WORK *pEsp) {
    ESP_WORK *pNew;
    s16 mag;
    SSEQUENCE *pSeq;

    switch (pEsp->Routine1) {
    case 0:
        pEsp->Cnt = (Rnd_tbl[Rnd()] & 1) + 2;
        pEsp->Wait = 0;
        pEsp->Free3 = 0;
        pEsp->Routine1++;
    case 1:
        if (pEsp->Free3 >= pEsp->Wait) {
            mag = pEsp->Mag * 2 - ((pEsp->Wait - 1) << 8);
            if (mag < 0) {
                mag = 1;
            }
            pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0x800, (mag << 16) | (u16)pEsp->DirY,
                               &IDMATRIX, pEsp->Pos, 0);
            if (pNew != (ESP_WORK *)-1) {
                pNew->Speed_x = pEsp->Speed_x / 3;
                pNew->Speed_y = pEsp->Speed_y / 3;
                pNew->Speed_z = pEsp->Speed_z / 3;
            }
            pEsp->Wait++;
            pEsp->Free3 = 0;
        }
        pEsp->Free3++;
        if (pEsp->Cnt < pEsp->Wait) {
            pEsp->Routine1++;
        }
        break;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Seq_no = pEsp->Type;
        pSeq = &pEsp->pSeq[pEsp->Seq_no];
        pEsp->Anm_time = pSeq->Time;
        pEsp->Be_flg &= 0xFFFF & ~ESPF_MOVE;
        pEsp->Be_flg &= 0xFFFF & ~ESPF_GROUND;
        pEsp->Be_flg |= ESPF_ANIM;
        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0x900, ((pEsp->Mag << 1) << 16) | (u16)pEsp->DirY,
                    &IDMATRIX, pEsp->Pos, 0);
        pEsp->Routine0 = 0;
    }
}

void Esp_22(ESP_WORK *pEsp) {
    s16 tbl[4][8] = {
        {15, 1, 11, 10, 2, -200, 4, 0},
        {25, 1, 11, 10, 2, -200, 5, 0},
        {5, 0, 0, 0, 0, 0, 0, 0},
        {6, 1, 10, 40, 3, -100, 10, 0},
    };
    u8 r;
    ESP_WORK *pNew;

    r = pEsp->Routine1;
    if (pEsp->Cnt % 2 == 0 && tbl[r][1]) {
        pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | (tbl[r][2] << 8),
                           (pEsp->Mag << 16) | (u16)(Rnd_tbl[Rnd()] << 4), pEsp->pMat, pEsp->Pos2, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_x = tbl[r][3] + pEsp->Cnt * tbl[r][4] + (Rnd_tbl[Rnd()] & 0xF);
            pNew->Speed_y = tbl[r][5] + pEsp->Cnt * tbl[r][6] + (Rnd_tbl[Rnd()] & 0x1F);
        }
    }
    pEsp->Cnt++;
    if (pEsp->Cnt > tbl[r][0]) {
        pEsp->Routine1++;
        if (r != 0) {
            pEsp->Cnt = 0;
        }
    }
    if (pEsp->Routine1 == 4) {
        pEsp->Be_flg = 0;
    }
}

void Esp_23(ESP_WORK *pEsp) {
    ESP_WORK *pNew;
    u32 i;

    for (i = 0; i < 3; i++) {
        pNew = Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                           (pEsp->Mag << 16) | (u16)(Rnd_tbl[Rnd()] << 4), pEsp->pMat, pEsp->Pos2, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_x = (Rnd_tbl[Rnd()] & 0x3F) + 30;
            pNew->Speed_y = (Rnd_tbl[Rnd()] & 0x7F) - 140;
        }
    }
    pEsp->Cnt++;
    if (pEsp->Cnt > 2) {
        pEsp->Be_flg = 0;
    }
}

void Esp_24(ESP_WORK *pEsp) {
    s16 tbl[3][4] = {{2, 0, 50, -50}, {4, 0xE00, 60, -80}, {2, 0xA00, 70, -100}};
    u32 r;
    ESP_WORK *pNew;
    u32 i;

    r = pEsp->Routine1;
    pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0xC00,
                       (pEsp->Mag << 16) | (u16)(pEsp->DirY + tbl[r][0] * (s8)Rnd_tbl[Rnd()] + tbl[r][1]),
                       pEsp->pMat, pEsp->Pos2, 0);
    if (pNew != (ESP_WORK *)-1) {
        pNew->Speed_x = tbl[r][2];
        pNew->Speed_y = tbl[r][3] + (Rnd_tbl[Rnd()] & 0xF);
        if (pNew->Type) {
            pNew->Be_flg &= 0xFFFF & ~ESPF_FOLLOW;
            pNew->Routine0 = 0;
        }
        for (i = 0; i < pEsp->Se; i++) {
            Esp_speed_move(pNew);
        }
    }
    pEsp->Routine1++;
    if (pEsp->Routine1 == 3) {
        pEsp->Be_flg = 0;
    }
}

void Esp_25(ESP_WORK *pEsp) {
    ESP_WORK *pNew;

    switch (pEsp->Routine1) {
    case 0:
        pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0xC00,
                           (pEsp->Mag << 16) | (u16)(pEsp->DirY + ANG_180 + (s8)Rnd_tbl[Rnd()] * 2),
                           pEsp->pMat, pEsp->Pos2, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_x = (Rnd_tbl[Rnd()] & 0x3F) + 50;
            pNew->Speed_y = (Rnd_tbl[Rnd()] & 0x1F) - 30;
            if (pNew->Type) {
                pNew->Be_flg &= 0xFFFF & ~ESPF_FOLLOW;
                pNew->Routine0 = 0;
            }
        }
        pEsp->Routine1++;
    case 1:
        pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0xC00, (pEsp->Mag << 16) | (u16)(pEsp->DirY + ANG_180),
                           pEsp->pMat, pEsp->Pos2, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_x = 180;
            pNew->Add_y = 0;
            if (pNew->Type) {
                pNew->Be_flg &= 0xFFFF & ~ESPF_FOLLOW;
                pNew->Routine0 = 0;
            }
        }
        pEsp->Be_flg = 0;
    }
}

void Esp_26(ESP_WORK *pEsp) {
    if (pEsp->Free4 < 20) {
        pEsp->Free3 += 0x50;
        pEsp->Pos_y += pEsp->Free3;
        pEsp->Free4++;
    }
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0x100 | 0x39, pEsp->Mag << 16, &IDMATRIX, pEsp->Pos, 0);
        pEsp->Be_flg = 0;
    }
}

#pragma dont_inline on
void Esp_27(ESP_WORK *pEsp) {
    switch (pEsp->Routine1) {
    case 0:
        pEsp->Speed_x = 0;
        pEsp->Add_y = 1;
        pEsp->Cnt = 1;
        pEsp->DirY = Rnd_tbl[Rnd()] << 4;
        pEsp->Routine1++;
        Esp_seq_rnd(pEsp, pEsp->Type);
        if (pEsp->Mag_spd == 0) {
            pEsp->Mag_spd = 5;
        }
        if (pEsp->Mag_acc == 0) {
            pEsp->Mag_acc = 100;
        }
        break;
    case 1:
        if (pEsp->Cnt) {
            pEsp->Speed_x += pEsp->Mag_spd;
            if (pEsp->Speed_x > pEsp->Mag_acc + Rnd_tbl[Rnd()] % (pEsp->Mag_acc / 2)) {
                pEsp->Cnt = 0;
            }
        } else {
            pEsp->Speed_x -= pEsp->Mag_spd;
            if (pEsp->Speed_x < 0) {
                pEsp->Cnt = 1;
                pEsp->DirY += Rnd_tbl[Rnd()] * 2 + ANG_180;
                pEsp->Pos2[0] = pEsp->Pos[0];
                pEsp->Pos2[1] = pEsp->Pos[1];
                pEsp->Pos2[2] = pEsp->Pos[2];
                pEsp->Trans_x = 0;
                pEsp->Trans_y = 0;
                pEsp->Trans_z = 0;
            }
        }
        if (pEsp->Ev_flg & ESP_EV_HIT) {
            pEsp->Be_flg = 0;
        }
        break;
    }
}
#pragma dont_inline reset

void Esp_28(ESP_WORK *pEsp) {
    u8 id[5] = {4, 5, 0, 0, 7};
    s16 vec[4];

    if (pEsp->Ev_flg & ESP_EV_HIT) {
        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0xD00, (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX,
                    pEsp->Pos, 0);
        vec[0] = ANG_90;
        vec[1] = 0;
        vec[2] = 0;
        Esp_child_call(pEsp, ((id[pEsp->Id] & 0xF) << 24) | 0xA00 | 5, (pEsp->Mag << 16) | (u16)pEsp->DirY,
                    &IDMATRIX, pEsp->Pos, vec);
        pEsp->Be_flg = 0;
    }
}

#pragma dont_inline on
void Esp_29(ESP_WORK *pEsp) {
    OM_ESP_SET set;
    VECTOR pos;
    PL_HIT hit;
    s16 vec[3];
    u32 ret;
    s16 dir;
    int n;
    long ground;
    ESP_WORK *pNew;

    ret = 0;
    switch (pEsp->Routine1) {
    case 0:
        switch (pEsp->Free2) {
        case 2:
            pEsp->Free3 = pEsp->DirY;
            pEsp->DirY = 0;
            pEsp->Ev_flg |= ESP_EV_ATTACK;
            break;
        case 4:
            pEsp->Free2 = 3;
            pEsp->Ev_flg |= ESP_EV_ATTACK;
            break;
        }
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        pEsp->Routine1++;
    }
    switch (pEsp->Free2) {
    case 2:
        dir = pEsp->Free3;
        break;
    default:
        dir = pEsp->DirY;
        break;
    }
    if (pEsp->Cnt > 2 && (pEsp->Ev_flg & ESP_EV_ATTACK)) {
        set.pPos = pEsp->Pos;
        set.Ofs_x = 0;
        set.Ofs_y = 0;
        set.Ofs_z = 0;
        set.Dir = dir;
        ret |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[pEsp->Type]);
        if (ret && pEsp->Free2 == 1) {
            PL->Status_flg |= ACT_POISON;
        }
    } else {
        pEsp->Cnt++;
    }
    if (ret) {
        if (ret & 0x80000000) {
            n = Cdir_ck_dir(dir, PL->Cdir_y);
            if (PL->Routine_0 == RT_DAMAGE) {
                PL->Routine_1 = (((u8 **)pEsp_hit_tbl)[pEsp->Type][1] - 0x18) * 2 + 8 + n;
            }
        }
        if (ret & 0x40000000) {
            n = Cdir_ck_dir(dir, G.pEnemy[1]->Cdir_y);
            if (G.pEnemy[1]->Routine_0 == RT_DAMAGE) {
                G.pEnemy[1]->Routine_1 = (((u8 **)pEsp_hit_tbl)[pEsp->Type][1] - 0x18) * 2 + 8 + n;
            }
        }
    }
    switch (pEsp->Free2) {
    case 2:
        if (pEsp->Cnt > 2) {
            ground = Sca_get_ground((VECTOR *)pEsp->Pos, 2, 0x2000, 4);
            if (ground < pEsp->Pos[1]) {
                if (ground < pEsp->Ground_y) {
                    pEsp->Ev_flg |= ESP_EV_WALL;
                } else {
                    pEsp->Ev_flg |= ESP_EV_GROUND;
                }
            } else {
                pEsp->Ground_y = ground;
            }
        }
        pos.vx = (s8)Rnd_tbl[Rnd()] >> 1;
        pos.vy = 0;
        pos.vz = (s8)Rnd_tbl[Rnd()] >> 1;
        Esp_child_call(pEsp, (((pEsp->Id & 0xF) << 24) | 0x500) | pEsp->Eff_type, (pEsp->Mag + (s8)Rnd()) << 16,
                    &pEsp->Workm, (long *)&pos, 0);
        hit.pPos = pEsp->Pos;
        hit.pSize = Esp_29_size0;
        hit.Dir = dir;
        hit.Flg = 0x42;
        Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, PL);
        hit.pPos = pEsp->Pos;
        hit.pSize = Esp_29_size1;
        hit.Dir = dir;
        hit.Flg = 0x41;
        Pl_dodge_ck((long *)pEsp->Pos, (long *)((u8 *)pEsp->pEm + 0x34), &hit, PL);
        break;
    default:
        if (pEsp->Ev_flg & ESP_EV_HOLD) {
            pEsp->Free4 = 1;
        }
        if (pEsp->Free4 == 0) {
            pEsp->Mag += (s16)(((s16)pEsp->Mag_spd * (s16)pEsp->Mag) >> 12);
            pEsp->Mag_spd -= pEsp->Mag_acc;
        }
        break;
    }
    if ((pEsp->Ev_flg & ESP_EV_HIT) || ret) {
        switch (pEsp->Free2) {
        case 2:
            Esp_child_call(pEsp, (((pEsp->Id & 0xF) << 24) | 0x600) | pEsp->Eff_type, (pEsp->Mag << 16) | (u16)dir,
                        &IDMATRIX, pEsp->Pos, 0);
        case 3:
            Esp_child_call(pEsp, (((pEsp->Id & 0xF) << 24) | 0x1100) | pEsp->Eff_type, (pEsp->Mag << 16) | (u16)dir,
                        &IDMATRIX, pEsp->Pos, 0);
            if (pEsp->Ev_flg & ESP_EV_GROUND) {
                vec[0] = ANG_90;
                vec[1] = 0;
                vec[2] = 0;
                if ((pEsp->Ev_flg & ESP_EV_ATTACK) && (Rnd() & 3) == 0) {
                    pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24 | (Rnd() & 1) << 8) | 0x3E,
                                       (u16)dir | ((pEsp->Mag >> 2) + (s8)Rnd() * 4) << 16, &IDMATRIX, pEsp->Pos,
                                       vec);
                } else {
                    pNew = Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24 | ((Rnd() & 1) + 2) << 8) | 0x3E,
                                       (u16)dir | ((pEsp->Mag >> 2) + (s8)Rnd() * 4) << 16, &IDMATRIX, pEsp->Pos,
                                       vec);
                }
            }
        default:
            Esp_child_call(pEsp, (u8)pEsp->Next << 8 | (pEsp->Next >> 8 & 0xFF), (pEsp->Mag << 16) | (u16)dir,
                        &IDMATRIX, pEsp->Pos, 0);
            pEsp->Be_flg = 0;
        }
    }
}
#pragma dont_inline reset

void Esp_2a(ESP_WORK *pEsp) {
    OM_ESP_SET set;
    long pos[4];
    u32 ret;
    long dx;
    long dz;

    ret = 0;
    pEsp->Mag += pEsp->Mag_spd;
    if (pEsp->Eff_seq <= 1) {
        if (pEsp->Cnt % 3 == 0) {
            dx = (s8)Rnd() << (pEsp->Cnt / (100 - pEsp->Eff_seq * 30) + 1);
            dz = (s8)Rnd() << (pEsp->Cnt / (100 - pEsp->Eff_seq * 30) + 1);
            pos[0] = pEsp->Pos[0] + dx;
            pos[1] = pEsp->Pos[1];
            pos[2] = pEsp->Pos[2] + dz;
            Esp_child_call(pEsp, ((Rnd() & 1) << 8) | 0x2D, ((s8)Rnd() * 2 + 0xC00) << 16, &IDMATRIX, pos, 0);
        }
        if (pEsp->Cnt > 3 && pEsp->Wait == 0) {
            set.pPos = pEsp->Pos;
            set.Ofs_x = 0;
            set.Ofs_y = 0;
            set.Ofs_z = 0;
            set.Dir = pEsp->DirY;
            ret |= Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[pEsp->Type]);
            if (ret & 0x80000000) {
                pEsp->Wait = 1;
                Esp_child_call(pEsp, 0x1503, (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX, pEsp->Pos, 0);
            }
        }
    }
    pEsp->Cnt++;
}

void Esp_2b(ESP_WORK *pEsp) {
    if (pEsp->Cnt > 2) {
        pEsp->Be_flg &= 0xFFFF & ~ESPF_FOLLOW;
        pEsp->Routine0 = 0;
    }
    pEsp->Cnt++;
}

void Esp_2c(ESP_WORK *pEsp) {
}

void Esp_2d(ESP_WORK *pEsp) {
}

void Esp_2e(ESP_WORK *pEsp) {
}

void Esp_2f(ESP_WORK *pEsp) {
}

void Esp_30(ESP_WORK *pEsp) {
}

void Esp_31(ESP_WORK *pEsp) {
}

void Esp_32(ESP_WORK *pEsp) {
    switch (pEsp->Routine1) {
    case 0:
        Esp_child_call(pEsp, (((pEsp->Id + 1) & 0xF) << 24) | 0x900 | 5, (pEsp->Mag << 16) | (u16)pEsp->DirY,
                    pEsp->pMat, pEsp->Pos2, 0);
        pEsp->Wait = Rnd_tbl[Rnd()] % 50 + 40;
        pEsp->Cnt = 0;
        pEsp->Routine1++;
        break;
    case 1:
        pEsp->Cnt++;
        if (pEsp->Cnt > pEsp->Wait) {
            pEsp->Routine1 = 0;
        }
        break;
    }
}

void Esp_33(ESP_WORK *pEsp) {
    if (pEsp->Ev_flg & ESP_EV_HIT) {
        pEsp->Be_flg = 0;
    }
    pEsp->Mag -= 0x50;
    if (pEsp->Mag < 0x100) {
        pEsp->Be_flg = 0;
    }
    if ((pEsp->Cnt & 1) && pEsp->Cnt > 1 && pEsp->Cnt < 25) {
        Esp_child_call(pEsp, 0x1000003, ((pEsp->Mag * 2) << 16) | (u16)((s8)Rnd() << 4), &IDMATRIX, pEsp->Pos, 0);
    }
    pEsp->Cnt++;
}

void Esp_34(ESP_WORK *pEsp) {
    long pos[3];
    OM_ESP_SET set;
    ESP_WORK *pNew;
    ESP34_ENT *pE;

    switch (pEsp->Type) {
    case ESP_EXPLODE_ROUND:
        pE = &Esp_34_tbl0[pEsp->Cnt];
        break;
    case ESP_EXPLODE_FRONT:
        pE = &Esp_34_tbl1[pEsp->Cnt];
        break;
    case 2:
        pE = &Esp_34_tbl2[pEsp->Cnt];
        break;
    }
    if (pEsp->Routine1 <= 10 && pEsp->Se != 0xFF) {
        set.pPos = pEsp->Pos;
        set.Ofs_x = 0;
        set.Ofs_y = 0;
        set.Ofs_z = 0;
        set.Dir = 0;
        Blast_at_ck(&set, ((void **)pEsp_hit_tbl)[pEsp->Se]);
        Blast_at_ck_obj(&set, ((void **)pEsp_hit_tbl)[pEsp->Se]);
    }
    if (pEsp->Routine1 == 0) {
        pos[0] = 0;
        pos[1] = 500;
        pos[2] = 0;
        Esp_child_call(pEsp, 0xB0C, pEsp->Mag << 16, &pEsp->Workm, pos, 0);
    }
    if (pE->type != 0xFF) {
        do {
            if (pE->type != 0) {
                pos[0] = 0;
                pos[1] = (pE->y * pEsp->Mag) >> 12;
                pos[2] = 0;
                pNew = Esp_child_call(pEsp, (((pE->id & 0xF) << 24) | (pE->type << 8)) | 0xC,
                                   ((pEsp->Mag * 4 + (s8)Rnd() * 32) << 16) | (u16)(pEsp->DirY + (s8)Rnd() * 2 + pE->dir * 682), &pEsp->Workm, pos, 0);
                if (pNew != (ESP_WORK *)-1) {
                    pNew->Add_x = (pE->ax * pEsp->Mag) >> 12;
                    pNew->Add_y = (pE->ay * pEsp->Mag) >> 12;
                    pNew->Speed_x = (pE->sx * pEsp->Mag) >> 12;
                    pNew->Speed_y = (pE->sy * pEsp->Mag) >> 12;
                }
            }
            pEsp->Cnt++;
            pE++;
        } while (pE->type != 0);
        pEsp->Cnt++;
    }
    if (pEsp->Rnd_x) {
        switch (pEsp->Routine1) {
        case 1:
            Fade_set(0, 0, 0, 1, 0xFFFFFF, 0, 8);
            G.Status_flg |= STAT_QUAKE2;
            Rumble_play(Esp_rumble_tbl, 2);
            Snd_se_stad(0x10213, (SND_POS *)pEsp->Pos, 0, 0);
            break;
        case 8:
            G.Status_flg &= ~STAT_QUAKE2;
            G.Status_flg |= STAT_QUAKE1;
            break;
        case 15:
            G.Status_flg &= ~STAT_QUAKE1;
            break;
        }
    }
    pEsp->Routine1++;
    if (pEsp->Routine1 == 16) {
        pEsp->Be_flg = 0;
    }
    DPRINTF("sub3 pEsp->Dt8_1 %d\n");
}

unsigned long Esp_35_mag[] = {
    0x00000400, 0x00000800, 0x00001000, 0x00000000
};

#pragma dont_inline on
void Esp_35(ESP_WORK *pEsp) {
    u32 mag;

    switch (pEsp->Routine1) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        pEsp->Routine1++;
        pEsp->Wait = pEsp->Mag;
        mag = (u16)pEsp->Wait;
        mag *= ((u32 *)Esp_35_mag)[pEsp->Cnt];
        pEsp->Mag = mag >> 12;
        pEsp->Cnt++;
        break;
    case 1:
        mag = (u16)pEsp->Wait;
        mag *= ((u32 *)Esp_35_mag)[pEsp->Cnt];
        pEsp->Mag = mag >> 12;
        pEsp->Cnt++;
        if (pEsp->Cnt >= 3) {
            pEsp->Routine1++;
        }
        break;
    case 2:
        pEsp->Mag -= (u16)((u32)(pEsp->Wait << 4) >> 12);
        break;
    }
}
#pragma dont_inline reset

void Esp_36(ESP_WORK *pEsp) {
}

#pragma dont_inline on
void Esp_37(ESP_WORK *pEsp) {
    s16 vec[3];
    u8 flg;
    ESP_WORK *pNew;

    switch (pEsp->Routine1) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        pEsp->Routine1++;
        break;
    case 1:
        pEsp->Mag += pEsp->Mag_spd;
        pEsp->Mag_spd -= pEsp->Mag_acc;
        flg = 0;
        switch (pEsp->Free2) {
        case 0:
        case 1:
            if (pEsp->Ev_flg & ESP_EV_WATER) {
                flg = 2;
            }
            if (pEsp->Ev_flg & ESP_EV_HIT) {
                flg = 2;
            }
            break;
        case 2:
            if (pEsp->Pos[1] >= 0) {
                flg = 2;
            }
            break;
        case 3:
            if (pEsp->Pos[1] >= -1440) {
                flg = 2;
            }
            break;
        }
        if (pEsp->Cnt == 0 && Sca_ck_line((VECTOR *)pEsp->Pos, (VECTOR *)pEsp->Old_pos, 0x2000, 5)) {
            flg = 1;
            pEsp->Cnt = 1;
            if ((u8 *)Sca_work.pHit_work == G.Player) {
                Rumble_play(Esp_rumble_tbl, 3);
            }
        }
        if (flg) {
            if (Rnd_tbl[Rnd()] % 2 == 0) {
                pNew = Esp_child_call(pEsp,
                                   ((pEsp->Next >> 8) & 0xFF) | (((pEsp->Id & 0xF) << 24) | ((pEsp->Next & 0xFF) << 8)),
                                   (pEsp->Mag << 16) | (u16)(pEsp->DirY + Rnd_tbl[Rnd()] % 6 * 682),
                                   &IDMATRIX, pEsp->Pos, 0);
                if (pNew != (ESP_WORK *)-1) {
                    pNew->Wait = pEsp->Wait;
                }
            }
            if (flg == 2) {
                if (Rnd_tbl[Rnd()] % 2 == 0) {
                    switch (pEsp->Free2) {
                    case 0:
                        vec[0] = ANG_90;
                        vec[1] = 0;
                        vec[2] = 0;
                        Esp_child_call(pEsp, ((pEsp->Id & 0xF) << 24) | 0xE, ((pEsp->Mag + 0x500) << 16) | (u16)pEsp->DirY,
                                    &IDMATRIX, pEsp->Pos, vec);
                        break;
                    }
                }
                pEsp->Be_flg = 0;
                pEsp->Routine0 = 0;
            } else if (Rnd_tbl[Rnd()] % 4 == 0) {
                pEsp->Be_flg = 0;
                pEsp->Routine0 = 0;
            }
        }
        break;
    }
}
#pragma dont_inline reset

void Esp_38(ESP_WORK *pEsp) {
    long pos[3];
    ESP_WORK *pNew;

    if (!(pEsp->Cnt & 1)) {
        pos[0] = (s8)Rnd();
        pos[1] = (s8)Rnd();
        pos[2] = (s8)Rnd();
        pNew = Esp_child_call(pEsp, 0x81C, ((pEsp->Mag + pEsp->Cnt * 0x300 + Rnd()) << 16) | (u16)pEsp->DirY,
                           &pEsp->Workm, pos, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_y = pEsp->Cnt * 30 - 300;
        }
    } else {
        pos[0] = (s8)Rnd();
        pos[1] = (s8)Rnd() - pEsp->Cnt * 300 - 50;
        pos[2] = (s8)Rnd();
        pNew = Esp_child_call(pEsp, 0x81C, ((pEsp->Mag + 0x1300 - pEsp->Cnt * 256 + Rnd()) << 16) | (u16)pEsp->DirY,
                           &pEsp->Workm, pos, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Speed_y = -30;
        }
    }
    if (pEsp->Cnt < 8) {
        pEsp->Cnt++;
    } else {
        pEsp->Be_flg = 0;
    }
}

void Esp_39(ESP_WORK *pEsp) {
}

void Esp_3a(ESP_WORK *pEsp) {
}

void Esp_3b(ESP_WORK *pEsp) {
    ESP_WORK *pNew;

    if (pEsp->Cnt < 5) {
        pNew = Esp_child_call(pEsp, 0x3001F03,
                           (u16)(pEsp->DirY + (s8)Rnd_tbl[Rnd()]) |
                               (((pEsp->Mag * (0x3000 - pEsp->Cnt * 2000)) >> 12) << 16),
                           &IDMATRIX, pEsp->Pos, 0);
        if (pNew != (ESP_WORK *)-1) {
            pNew->Add_y = (pNew->Add_y * pNew->Mag) >> 12;
            pNew->Speed_y = (pNew->Speed_y * pNew->Mag) >> 12;
            if (pEsp->Type) {
                pNew->Be_flg0 &= ~ESPF_GROUND;
            }
            if (pEsp->Type) {
                pNew->Be_flg &= ~ESPF_GROUND;
            }
        }
    } else {
        pEsp->Be_flg = 0;
    }
    pEsp->Cnt++;
}

#pragma dont_inline on
void Esp_3c(ESP_WORK *pEsp) {
    s16 vec[3];
    u8 flg;

    flg = 0;
    switch (*(u8 *)&pEsp->Free0) {
    case 0:
        Esp_seq_rnd(pEsp, pEsp->Type);
        Esp_speed_rnd(pEsp, pEsp->Rnd_x, pEsp->Rnd_y);
        pEsp->Free0++;
        break;
    case 1:
        pEsp->Mag += (s16)(((s16)pEsp->Mag_spd * (s16)pEsp->Mag) >> 12);
        pEsp->Mag_spd -= pEsp->Mag_acc;
        switch (pEsp->Free2) {
        case 0:
            if (pEsp->Pos[1] >= 0) {
                flg = 1;
            }
            break;
        case 3:
            if (pEsp->Pos[1] >= -1440) {
                flg = 1;
            }
            break;
        }
        if (flg) {
            switch (pEsp->Free2) {
            case 0:
                vec[0] = ANG_90;
                vec[1] = 0;
                vec[2] = 0;
                Esp_child_call(pEsp, 0x10E, (u16)pEsp->DirY | ((pEsp->Mag - (pEsp->Mag >> 2)) << 16), &IDMATRIX,
                            pEsp->Pos, vec);
                break;
            }
            pEsp->Be_flg = 0;
            pEsp->Routine0 = 0;
        }
        break;
    }
}
#pragma dont_inline reset

void Esp_3d(ESP_WORK *pEsp) {
}

void Esp_3e(ESP_WORK *pEsp) {
    s16 dir[6][3] = {{0, 2, 4}, {0xFF, 0xFF, 0xFF}, {1, 3, 5}, {0xFF, 0xFF, 0xFF}, {0, 2, 4}, {0xFF, 0xFF, 0xFF}};
    ESP_WORK *pNew;
    u8 i;
    u8 j;
    u8 cnt;

    cnt = pEsp->Cnt;
    if (dir[cnt][0] != 0xFF) {
        for (i = 0; i < 3; i++) {
            pNew = Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                               (pEsp->Mag << 16) | (u16)(pEsp->DirY + dir[cnt][i] * 682 + Rnd_tbl[Rnd()]),
                               pEsp->pMat, pEsp->Pos2, 0);
            if (pEsp->Rnd_x && pNew != (ESP_WORK *)-1) {
                for (j = 0; j < 6; j++) {
                    Esp_speed_move(pNew);
                }
            }
        }
    }
    pEsp->Cnt++;
    if (pEsp->Cnt == 5) {
        pEsp->Be_flg = 0;
    }
}

void Esp_3f(ESP_WORK *pEsp) {
    long y;
    u8 hit;
    long floor_y;
    long pos[3];

    hit = 0;
    y = Water_ck(pEsp->Pos[0], pEsp->Pos[2]);
    if (y >= pEsp->Pos[1] && y != 0) {
        hit = 1;
    }
    floor_y = *(s16 *)(*(u8 **)((u8 *)G.pRoom + 0x20) + 0xC);
    if (floor_y >= pEsp->Pos[1]) {
        y = floor_y;
        hit = 1;
    }
    if (hit) {
        pos[0] = pEsp->Pos[0];
        pos[1] = y;
        pos[2] = pEsp->Pos[2];
        Esp_child_call(pEsp, pEsp->Type | (((pEsp->Id & 0xF) << 24) | (pEsp->Se << 8)),
                    (pEsp->Mag << 16) | (u16)pEsp->DirY, &IDMATRIX, pos, 0);
        pEsp->Be_flg = 0;
    }
}
