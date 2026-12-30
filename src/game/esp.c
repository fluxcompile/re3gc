#include "types.h"
#include "debug_print.h"
#include "game_work.h"
#include "em_work.h"
#include "esp_work.h"
#include "gte_types.h"
#include "libgte.h"
#include "byteorder.h"
#include "misc_bgm.h"
#include "sce_at.h"
#include "sub.h"
#include "game_data.h"
#include "joint.h"
#include "esp_r.h"
#include "sca.h"
#include "tmd.h"
#include "gxt.h"
#include "tera_view.h"
#include "sys_flg.h"

/* The room data, as far as the effect loader reads it. */
typedef struct ESP_ROOM {
    u8 pad00[0x24];   /* 0x00 */
    u8 *pLight;       /* 0x24: ESP_LIGHT per light set */
    u8 pad28[0x24];   /* 0x28 */
    u8 *pEsp;         /* 0x4C */
    u8 *pEsp_ofs;     /* 0x50 */
    u8 *pEtm;         /* 0x54 */
} ESP_ROOM;

/* One light set of the room (0x20 bytes). */
typedef struct ESP_LIGHT {
    u32 pad00;        /* 0x00 */
    u32 Dir[3];       /* 0x04 */
    u32 Col[3];       /* 0x10 */
    u32 pad1C;        /* 0x1C */
} ESP_LIGHT;

#define G_ROOM ((ESP_ROOM *)G.pRoom)
#define ESP_DATA (WORK_TOP + 0x1800)

int Esp_init_C(void);
int Esp_init_R(void);
u8 Esp_eff_set(u8 *pData, u8 *pOfs, u8 cmn);
void Esp_etm_set(u8 *pData);
ESP_WORK *Esp_child_call(ESP_WORK *pEsp, u32 Bit, u32 Mag_dir, void *pMat, long *pPos, void *pDsv);
ESP_WORK *Esp_call(u32 Bit, u32 Mag_dir, void *pMat, SVECTOR *pSv, void *pDsv);
int Esp_kill(u32 Bit, void *pSprt);
int Esp_ctrl(u32 Id, void *pSprt, u32 Rtn, u32 Free);
void Esp_move(void);
void Esp_speed_move(ESP_WORK *pEsp);
void Esp_pos_calc(ESP_WORK *pEsp);
void Esp_ground_ck(ESP_WORK *pEsp);
void Esp_anim(ESP_WORK *pEsp);
ESP_WORK *Esp_work_get(void);

ushort Esp_rumble_tbl[46] = {
    0x8, 0x20, 0x38, 0x50, 0x2, 0x6, 0xFF, 0x0,
    0x3, 0x18, 0xC8, 0x6, 0x1, 0x3, 0x0, 0xFFFF,
    0x2, 0x6, 0xFF, 0x0, 0x3, 0x18, 0x3CC8, 0x6,
    0x1, 0x8, 0x0, 0xFFFF, 0x2, 0x6, 0xFF, 0x0,
    0x3, 0x27, 0x28E0, 0x6, 0x1, 0x6, 0x0, 0xFFFF,
    0x2, 0x5, 0x5C, 0x0, 0xFFFF, 0x0,
};

void (*Esp_tblj[])(ESP_WORK *pEsp) = {
    Esp_00, Esp_01, Esp_02, Esp_03, Esp_04, Esp_05, Esp_06, Esp_07,
    Esp_08, Esp_09, Esp_0a, Esp_0b, Esp_0c, Esp_0d, Esp_0e, Esp_0f,
    Esp_10, Esp_11, Esp_12, Esp_13, Esp_14, Esp_15, Esp_16, Esp_17,
    Esp_18, Esp_19, Esp_1a, Esp_1b, Esp_1c, Esp_1d, Esp_1e, Esp_1f,
    Esp_20, Esp_21, Esp_22, Esp_23, Esp_24, Esp_25, Esp_26, Esp_27,
    Esp_28, Esp_29, Esp_2a, Esp_2b, Esp_2c, Esp_2d, Esp_2e, Esp_2f,
    Esp_30, Esp_31, Esp_32, Esp_33, Esp_34, Esp_35, Esp_36, Esp_37,
    Esp_38, Esp_39, Esp_3a, Esp_3b, Esp_3c, Esp_3d, Esp_3e, Esp_3f
};

OM_HIT_DAT Esp_hit_barrel = {0xC1, 0x18, 1000, -2000, 12, 12, 2000, 2000, 600, 4000, 4000, 200};

OM_HIT_DAT Esp_hit_area_pl3 = {0x82, 0x1E, 3200, -200, 7, 7, 1800, 350, 80, 1800, 700, 40};

OM_HIT_DAT Esp_hit_area_em3 = {0x42, 0x1E, 200, -200, 7, 7, 1800, 350, 80, 1800, 700, 40};

OM_HIT_DAT Esp_hit_area_pl2 = {0x88, 0x1E, 3200, -200, 7, 7, 1800, 450, 0, 1800, 900, 0};

OM_HIT_DAT Esp_hit_area_em2 = {0x48, 0x1E, 3200, -200, 7, 7, 1800, 450, 0, 1800, 900, 0};

OM_HIT_DAT Esp_hit_area_pl0 = {0x84, 0x1E, 1800, -200, 7, 7, 0, 0, 0, 2940, 4410, 20};

OM_HIT_DAT Esp_hit_area_pl1 = {0x84, 0x1E, 1800, -200, 7, 7, 2940, 4410, 40, 0, 0, 0};

OM_HIT_DAT Esp_hit_rocket0 = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 80, 700, 400, 80};

OM_HIT_DAT Esp_hit_rocket1 = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 120, 700, 400, 120};

OM_HIT_DAT Esp_hit_rocket0_em = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 200, 700, 400, 200};

OM_HIT_DAT Esp_hit_rocket1_em = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 200, 700, 400, 200};

OM_HIT_DAT Esp_hit_rocket_blast0 = {0x81, 0x18, 600, -600, 5, 5, 1400, 800, 60, 1400, 800, 60};

OM_HIT_DAT Esp_hit_rocket_blast1 = {0x81, 0x18, 600, -600, 5, 5, 1400, 800, 101, 1400, 800, 101};

OM_HIT_DAT Esp_hit_poison2 = {0x88, 0x1B, 250, -250, 5, 5, 250, 250, 20, 500, 500, 10};

OM_HIT_DAT Esp_hit_poison = {0x88, 0x1B, 250, -250, 5, 5, 250, 250, 20, 500, 500, 10};

OM_HIT_DAT Esp_hit_grenade = {0x44, 0x1B, 800, -800, 5, 5, 600, 600, 20, 1200, 1200, 10};

OM_HIT_DAT Esp_hit_flame = {0x41, 0x1C, 800, -800, 5, 5, 600, 600, 20, 1200, 1200, 10};

OM_HIT_DAT Esp_hit_flame_fire = {0x41, 0x1C, 300, -300, 5, 5, 300, 300, 5, 600, 600, 2};

OM_HIT_DAT Esp_hit_acid = {0x48, 0x1C, 800, -800, 5, 5, 600, 600, 20, 1200, 1200, 10};

OM_HIT_DAT Esp_hit_freeze = {0x42, 0x1C, 300, -300, 5, 5, 300, 300, 5, 600, 600, 2};

OM_HIT_DAT Esp_hit_area_em0 = {0x44, 0x1E, 200, -200, 7, 7, 0, 0, 0, 2940, 4410, 20};

OM_HIT_DAT Esp_hit_area_em1 = {0x44, 0x1E, 200, -200, 7, 7, 2940, 4410, 40, 0, 0, 0};

OM_HIT_DAT Esp_hit_area_pl4 = {0x88, 0x1E, 3200, -200, 7, 7, 1800, 350, 80, 1800, 700, 40};

OM_HIT_DAT Esp_hit_area_em4 = {0x48, 0x1E, 200, -200, 7, 7, 1800, 350, 80, 1800, 700, 40};

OM_HIT_DAT Esp_hit_rocket2 = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 100, 700, 400, 100};

OM_HIT_DAT Esp_hit_rocket2_em = {0x81, 0x18, 600, -600, 5, 5, 700, 400, 200, 700, 400, 200};

OM_HIT_DAT Esp_hit_explosion1 = {0xC1, 0x18, 4000, -4000, 12, 12, 2000, 2000, 400, 4000, 4000, 150};

OM_HIT_DAT Esp_hit_explosion2 = {0xC1, 0x18, 1000, -2000, 12, 12, 1800, 1800, 200, 2700, 2700, 100};

OM_HIT_DAT Esp_hit_spit = {0x88, 0x1E, 250, -250, 5, 5, 250, 250, 60, 500, 500, 60};

OM_HIT_DAT Esp_hit_spit_drop = {0x88, 0x1E, 250, -250, 5, 5, 250, 250, 10, 500, 500, 10};

OM_HIT_DAT Esp_hit_fragment = {0x41, 0x1C, 1200, -1200, 5, 5, 600, 600, 150, 1200, 1200, 150};

OM_HIT_DAT Esp_hit_spit_pool = {0x88, 0x1E, 500, -500, 5, 5, 300, 300, 2, 600, 600, 2};

OM_HIT_DAT Esp_hit_rocket3 = {0x81, 0x18, 1200, -1200, 5, 5, 700, 400, 202, 700, 600, 202};

OM_HIT_DAT Esp_hit_rocket3_em = {0x41, 0x18, 1200, -1200, 2, 2, 700, 400, 202, 700, 400, 202};

OM_HIT_DAT Esp_hit_area_pl5 = {0x88, 0x1E, 3200, -200, 7, 7, 2700, 450, 0, 2700, 900, 0};

OM_HIT_DAT Esp_hit_area_em5 = {0x48, 0x1E, 3200, -200, 7, 7, 2700, 450, 0, 2700, 900, 0};

OM_HIT_DAT Esp_hit_area_pl6 = {0x88, 0x1E, 3200, -200, 7, 7, 1800, 350, 0, 1800, 700, 0};

OM_HIT_DAT Esp_hit_area_em6 = {0x48, 0x1E, 200, -200, 7, 7, 3600, 350, 0, 3600, 700, 0};

OM_HIT_DAT *pEsp_hit_tbl[] = {
    &Esp_hit_barrel, &Esp_hit_area_pl3, &Esp_hit_area_em3, &Esp_hit_area_pl2, &Esp_hit_area_em2, &Esp_hit_area_pl0,
    &Esp_hit_area_pl1, &Esp_hit_rocket0, &Esp_hit_rocket1, &Esp_hit_rocket0_em, &Esp_hit_rocket1_em, &Esp_hit_rocket_blast0,
    &Esp_hit_rocket_blast1, &Esp_hit_poison2, &Esp_hit_poison, &Esp_hit_grenade, &Esp_hit_flame, &Esp_hit_flame_fire,
    &Esp_hit_acid, &Esp_hit_freeze, &Esp_hit_area_em0, &Esp_hit_area_em1, &Esp_hit_area_pl4, &Esp_hit_area_em4,
    &Esp_hit_rocket2, &Esp_hit_rocket2_em, &Esp_hit_explosion1, &Esp_hit_explosion2, &Esp_hit_spit, &Esp_hit_spit_drop,
    &Esp_hit_fragment, &Esp_hit_spit_pool, &Esp_hit_rocket3, &Esp_hit_rocket3_em, &Esp_hit_area_pl5, &Esp_hit_area_em5,
    &Esp_hit_area_pl6, &Esp_hit_area_em6
};

ESP_EFF Esp_eff[32];

ESP_WORK Esp[96];

u32 Dbg_esp[10];

u32 Esp_light_dir[3];

u32 Esp_light_col[3];

unsigned char Dbg_esp_new[0x8];

char Esp_core_name[] = "bio19/Data/Etc/core00.esp";

int Esp_init_C(void) {
    ESP_EFF *pEff;
    u32 i;
    u32 *pOfs;

    i = 96;
    do {
        i--;
        Esp[i].Be_flg = 0;
    } while (i != 0);
    pEff = &Esp_eff[32];
    do {
        pEff--;
        pEff->Type = ESP_TYPE_NONE;
        pEff->pSeq = 0;
        pEff->pSprt = 0;
    } while (pEff > Esp_eff);
    i = File_load(Esp_core_name, ESP_DATA);
    pOfs = (u32 *)(WORK_TOP + 0x1800);
    pOfs += i >> 2;
    if (i & 3) {
        pOfs++;
    }
    pOfs--;
    Esp_eff_set(ESP_DATA, (u8 *)pOfs, 0);
    return 0;
}

int Esp_init_R(void) {
    ESP_EFF *pEff;
    u32 i;

    i = 96;
    do {
        i--;
        Esp[i].Be_flg = 0;
    } while (i != 0);
    pEff = &Esp_eff[32];
    do {
        pEff--;
        pEff->Type = ESP_TYPE_NONE;
        pEff->pSeq = 0;
        pEff->pSprt = 0;
    } while (pEff > &Esp_eff[16]);
    if (G_ROOM->pEsp == 0) {
        return 0;
    }
    if (*(u32 *)G_ROOM->pEsp != 0xFFFFFFFF) {
        Esp_eff_set(G_ROOM->pEsp, G_ROOM->pEsp_ofs, 1);
        Esp_etm_set(G_ROOM->pEtm);
    }
    return 0;
}

u8 Esp_eff_set(u8 *pData, u8 *pOfs, u8 cmn) {
    u32 i = 0;
    ESP_EFF *pEff;
    u32 type;
    u32 p;
    u32 n;
    u32 nSeq;

    DPRINTF(" Esp_eff_set() ------------------------------------- \n");
    if (cmn) {
        pEff = &Esp_eff[16];
    } else {
        pEff = Esp_eff;
    }
    do {
        type = pData[i];
        pEff->Type = type;
        if (type == ESP_TYPE_NONE) {
            return i;
        }
        p = Get_le32(pOfs - i * 4);
        p += (u32)pData;
        pEff->pSeq = (u8 *)p;
        n = Get_le32((void *)p);
        nSeq = n >> 16;
        n &= 0xFFFF;
        p += (nSeq + n * 2 + 2) * 4;
        pEff->pSprt = (u8 *)p;
        pEff++;
        i++;
    } while (i < 16);
    return i;
}

void Esp_etm_set(u8 *pData) {
    GXT_RECT *pTim;
    u8 *pOfs;
    u8 *pPix;
    u32 i;
    u32 n;

    DPRINTF(" Esp_etm_set() ------------------------------------- \n");
    pOfs = pData;
    n = Get_le32(pData);
    pOfs += 4;
    G.unk2113 = 0;
    for (i = 0; i < n; i++, pOfs += 4) {
        pTim = (GXT_RECT *)(pData + Get_le32(pOfs));
        pTim->x = Swap16(pTim->x);
        pTim->y = Swap16(pTim->y);
        pTim->w = Swap16(pTim->w);
        pTim->h = Swap16(pTim->h);
        DPRINTF("           xy:%4d,%4d wh:%4d,%4d \n", pTim->x, pTim->y, pTim->w, pTim->h);
        Dbg_ptr[0] = pOfs;
        Dbg_ptr[1] = pData;
        Dbg_num[0] = Get_le32(pOfs);
        Dbg_num[1] = (u32)pData;
        Dbg_rect[0] = *pTim;
        pPix = (u8 *)(pTim + 1);
        Dbg_ptr[2] = pPix;
        DPRINTF("                pix32:%08x     \n", *(u32 *)pPix);
        LoadImage(pTim, (long)pPix);
        if (G.unk2113 == 0) {
            G.unk2113 = pTim->h;
        }
    }
    DrawSync(0);
}

ESP_WORK *Esp_child_call(ESP_WORK *pEsp, u32 Bit, u32 Mag_dir, void *pMat, long *pPos, void *pDsv) {
    ESP_WORK *pNew;
    SVECTOR sv;

    if (pPos) {
        if (pDsv) {
            sv.vx = pPos[0];
            sv.vy = pPos[1];
            sv.vz = pPos[2];
            pNew = Esp_call(Bit, Mag_dir, pMat, &sv, pDsv);
        } else {
            sv.vx = pPos[0];
            sv.vy = pPos[1];
            sv.vz = pPos[2];
            pNew = Esp_call(Bit, Mag_dir, pMat, &sv, 0);
        }
    } else if (pDsv) {
        pNew = Esp_call(Bit, Mag_dir, pMat, 0, pDsv);
    } else {
        pNew = Esp_call(Bit, Mag_dir, pMat, 0, 0);
    }
    if (pNew != (ESP_WORK *)-1) {
        pNew->pEm = pEsp->pEm;
        pNew->Trans_y = 0;
        Esp_pos_calc(pNew);
        pNew->Old_pos[0] = pNew->Pos[0];
        pNew->Old_pos[1] = pNew->Pos[1];
        pNew->Old_pos[2] = pNew->Pos[2];
        if (pEsp->pEm) {
            pNew->Ground_y = pEsp->pEm->Pos_y;
        } else {
            pNew->Ground_y = 0;
        }
        if (pNew->Be_flg0 & ESPF_GROUND) {
            Esp_ground_ck(pNew);
        }
    }
    return pNew;
}

ESP_WORK *Esp_call(u32 Bit, u32 Mag_dir, void *pMat, SVECTOR *pSv, void *pDsv) {
    ESP_WORK *pNew;
    u32 *pData;
    u8 *pSeq;
    u32 n;
    ESP_WORK *pNew2;
    ESP_WORK *pW;
    u8 *pLt;
    u32 c;
    ESP_EFF *pEff;
    SSEQUENCE *pStep;
    long x;
    long y;
    long z;
    u32 m;
    u8 Id;
    u8 Seq;
    u8 Grp;

    DPRINTF("", Dbg_esp);
    Esp_light_dir[0] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Dir[0];
    Esp_light_dir[1] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Dir[1];
    Esp_light_dir[2] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Dir[2];
    Esp_light_col[0] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Col[0];
    Esp_light_col[1] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Col[1];
    Esp_light_col[2] = ((ESP_LIGHT *)G_ROOM->pLight)[G.Cut_no].Col[2];
    Id = Bit;
    Seq = (u8)(Bit >> 8) & 0xFF;
    Grp = (u8)(Bit >> 24) & 0xFF;
    pEff = Esp_eff;
    do {
        if (pEff->Type == Id) {
            break;
        }
        pEff++;
    } while (pEff < Esp_eff + 32);
    pSeq = pEff->pSeq;
    pData = (u32 *)pEff->pSprt;
    pNew = Esp_work_get();
    if (pNew == (ESP_WORK *)-1) {
        return (ESP_WORK *)-1;
    }
    *(ESP_WORK **)Dbg_esp_new = pNew;
    pNew->Eff_type = Bit;
    pNew->Eff_seq = (u8)(Bit >> 8) & 0xFF;
    pNew->Kill_grp = (u8)(Bit >> 16) & 0xFF;
    pNew->Anm_time = 0;
    *(u32 *)&pNew->DirY = Swap_half32(Mag_dir);
    if (pSv) {
        x = pSv->vx;
        y = pSv->vy;
        z = pSv->vz;
        pNew->Pos2[0] = x;
        pNew->Pos2[1] = y;
        pNew->Pos2[2] = z;
    }
    pNew->pEm = G.pEm;
    pNew->pMat = pMat;
    Mem_copy(&pNew->m, pMat, 0x20);
    *(u32 *)&pNew->Clut = Swap_half32(Get_le32(pSeq + 4) + (Grp & 0xF) * 0x40);
    pNew->Id = Grp & 0xF;
    pNew->pSeq = (SSEQUENCE *)(pSeq + 8);
    pNew->pSprg = (SPRITEGp *)((u16 *)pSeq + 4 + Get_le16(pSeq) * 4);
    if (pDsv) {
        x = *(long *)pDsv;
        z = ((short *)pDsv)[2];
        *(long *)pNew->Cdir = x;
        pNew->Cdir[2] = z;
    }
    pData += Get_le16((u16 *)pData + Seq);
    n = Get_le32(pData);
    pData++;
    Dbg_num[9] = n;
    m = Get_le32(pData);
    pData++;
    Dbg_num[8] = m;
    pNew->pMoveseq = (u8 *)pData;
    Dbg_esp[0] = (u32)pNew->pMoveseq;
    Dbg_esp[1] = (u32)pNew;
    Mem_copy(pNew, pData, 0x24);
    Dbg_esp[9] = (u32)pNew;
    pNew->Be_flg0 = Get_le16(&pNew->Be_flg0);
    pNew->pad06 = Get_le16(&pNew->pad06);
    pNew->Pos_x = Get_le16(&pNew->Pos_x);
    pNew->Pos_y = Get_le16(&pNew->Pos_y);
    pNew->Speed_x = Get_le16(&pNew->Speed_x);
    pNew->Speed_y = Get_le16(&pNew->Speed_y);
    pNew->Speed_z = Get_le16(&pNew->Speed_z);
    pNew->Abr = Get_le16(&pNew->Abr);
    pNew->Mag_spd = Get_le16(&pNew->Mag_spd);
    pNew->Mag_acc = Get_le16(&pNew->Mag_acc);
    pNew->Next = Get_le16(&pNew->Next);
    pNew->Free2 = Get_le16(&pNew->Free2);
    pNew->Be_flg = pNew->Be_flg0;
    pNew->Tpage |= pNew->Abr;
    pNew->Seq_no = pNew->Seq_base;
    pStep = &pNew->pSeq[pNew->Seq_no];
    pNew->Anm_time = pStep->Time;
    Esp_pos_calc(pNew);
    x = pNew->Pos[0];
    y = pNew->Pos[1];
    z = pNew->Pos[2];
    pNew->Old_pos[0] = x;
    pNew->Old_pos[1] = y;
    pNew->Old_pos[2] = z;
    if (pNew->Eff_type == 0x36 || pNew->Eff_type == 0x37 || pNew->Eff_type == 0x38) {
        pNew->Be_flg0 ^= ESPF_LIT;
    }
    if (pNew->Be_flg0 & ESPF_LIT) {
        pLt = (unsigned char *)Light_data_get(pNew->Pos);
        Set_light(pNew->Pos);
        c = (((s16 *)&COLORMATRIX)[0] + ((s16 *)&COLORMATRIX)[1] + ((s16 *)&COLORMATRIX)[2]) >> 4;
        c += pLt[0xD] / 2;
        c <<= pLt[0] - 1;
        if (c > 0xA0) {
            c = 0x90;
        }
        if (c < 0x60) {
            c = 0x60;
        }
        pNew->Col[0] = c;
        c = (((s16 *)&COLORMATRIX)[3] + ((s16 *)&COLORMATRIX)[4] + ((s16 *)&COLORMATRIX)[5]) >> 4;
        c += pLt[0xE] / 2;
        c <<= pLt[0] - 1;
        if (c > 0xA0) {
            c = 0x90;
        }
        if (c < 0x60) {
            c = 0x60;
        }
        pNew->Col[1] = c;
        c = (((s16 *)&COLORMATRIX)[6] + ((s16 *)&COLORMATRIX)[7] + ((s16 *)&COLORMATRIX)[8]) >> 4;
        c += pLt[0xF] / 2;
        c <<= pLt[0] - 1;
        if (c > 0xA0) {
            c = 0x90;
        }
        if (c < 0x60) {
            c = 0x60;
        }
        pNew->Col[2] = c;
        pNew->Ev_flg |= ESP_EV_LIT;
    } else {
        pNew->Col[0] = 0x80;
        pNew->Col[1] = 0x80;
        pNew->Col[2] = 0x80;
    }
    if (pNew->pEm) {
        pNew->Ground_y = pNew->pEm->Pos_y;
    } else {
        pNew->Ground_y = 0;
    }
    if (pNew->Be_flg0 & ESPF_GROUND) {
        Esp_ground_ck(pNew);
    }
    n--;
    while (n != 0) {
        pNew2 = Esp_work_get();
        if (pNew2 == (ESP_WORK *)-1) {
            return (ESP_WORK *)-1;
        }
        Mem_copy(&pNew2->Be_flg, &pNew->Be_flg, 0xB0);
        pNew2->pParent = pNew;
        pData += m * 9;
        m = Get_le32(pData++);
        pNew2->pMoveseq = (u8 *)pData;
        Dbg_esp[2] = (u32)pNew2->pMoveseq;
        Dbg_esp[3] = pNew2->Routine0;
        Mem_copy(pNew2, pData, 0x24);
        pW = (ESP_WORK *)pNew2->Routine0;
        Dbg_esp[9] = (u32)pW;
        pW->Be_flg0 = Get_le16(&pW->Be_flg0);
        pW->pad06 = Get_le16(&pW->pad06);
        pW->Pos_x = Get_le16(&pW->Pos_x);
        pW->Pos_y = Get_le16(&pW->Pos_y);
        pW->Speed_x = Get_le16(&pW->Speed_x);
        pW->Speed_y = Get_le16(&pW->Speed_y);
        pW->Speed_z = Get_le16(&pW->Speed_z);
        pW->Abr = Get_le16(&pW->Abr);
        pW->Mag_spd = Get_le16(&pW->Mag_spd);
        pW->Mag_acc = Get_le16(&pW->Mag_acc);
        pW->Next = Get_le16(&pW->Next);
        pW->Free2 = Get_le16(&pW->Free2);
        pNew->Be_flg = pNew->Be_flg0;
        pNew2->Tpage |= pNew2->Abr;
        pNew2->Seq_no = pNew2->Seq_base;
        pStep = &pNew2->pSeq[pNew2->Seq_no];
        pNew2->Anm_time = pStep->Time;
        n--;
    }
    return pNew;
}

int Esp_kill(u32 Bit, void *pSprt) {
  ESP_WORK *pEsp;
  u32 i;
  u16 id;
  u8 type;
  u8 grp;
  u8 mode;

  id = Bit;
  grp = (Bit >> 16) & 0xFF;
  mode = Bit >> 24;
  pEsp = Esp;
  switch (mode) {
  case 0:
    if ((id & 0xFF00) != 0xFF00) {
      if (pSprt) {
        for (i = 0; i < 96; i++, pEsp++) {
          if (*(u16 *)&pEsp->Eff_type == Swap16(id) && pEsp->pMat == pSprt) {
            pEsp->Be_flg = 0;
          }
        }
      } else {
        for (i = 0; i < 96; i++, pEsp++) {
          if (*(u16 *)&pEsp->Eff_type == Swap16(id)) {
            pEsp->Be_flg = 0;
          }
        }
      }
    } else {
      type = id;
      if (pSprt) {
        for (i = 0; i < 96; i++, pEsp++) {
          if (pEsp->Eff_type == type && pEsp->pMat == pSprt) {
            pEsp->Be_flg = 0;
          }
        }
      } else {
        for (i = 0; i < 96; i++, pEsp++) {
          if (pEsp->Eff_type == type) {
            pEsp->Be_flg = 0;
          }
        }
      }
    }
    break;
  case 1:
    for (i = 0; i < 96; i++, pEsp++) {
      if (pEsp->Kill_grp == grp) {
        pEsp->Be_flg = 0;
      }
    }
    break;
  case 2:
    for (i = 0; i < 96; i++, pEsp++) {
      pEsp->Be_flg = 0;
    }
    break;
  }
  return 0;
}

int Esp_ctrl(u32 Id, void *pSprt, u32 Rtn, u32 Free) {
    ESP_WORK *pEsp;
    u32 i;
    u16 id;
    s16 r0;
    s16 r1;
    s16 f0;
    s16 f1;

    id = Id;
    r0 = (u16)Rtn;
    r1 = Rtn >> 16;
    f0 = (u16)Free;
    f1 = Free >> 16;
    pEsp = Esp;
    if (pSprt) {
        for (i = 0; i < 96; i++, pEsp++) {
            if ((pEsp->Be_flg & ESPF_ON) && *(u16 *)&pEsp->Eff_type == Swap16(id) && pEsp->pMat == pSprt) {
                pEsp->Routine0 = r0;
                pEsp->Routine1 = r1;
                *(u8 *)&pEsp->Free0 = f0;
                *(u8 *)&pEsp->Free1 = f1;
            }
        }
    } else {
        for (i = 0; i < 96; i++, pEsp++) {
            if ((pEsp->Be_flg & ESPF_ON) && *(u16 *)&pEsp->Eff_type == Swap16(id)) {
                pEsp->Routine0 = r0;
                pEsp->Routine1 = r1;
                *(u8 *)&pEsp->Free0 = f0;
                *(u8 *)&pEsp->Free1 = f1;
            }
        }
    }
    return 0;
}

void Esp_move(void) {
    ESP_WORK *pEsp;

    for (pEsp = pEsp_ed - 1; pEsp >= pEsp_st; pEsp--) {
        if (!(G.Stop_flg & STOP_ESP) || pEsp->Eff_type == 0x15 || pEsp->Eff_type == 0x1B) {
            if (pEsp->Be_flg & ESPF_ON) {
                if (pEsp->pParent && pEsp->pParent->Be_flg == 0) {
                    pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
                } else {
                    if (pEsp->Routine0) {
                        Esp_tblj[pEsp->Routine0](pEsp);
                    }
                    pEsp->Ev_flg &= 0xFFFF & ~ESP_EV_TICK_MASK;
                    if (pEsp->Be_flg & ESPF_MOVE) {
                        Esp_speed_move(pEsp);
                        Esp_pos_calc(pEsp);
                        Esp_ground_ck(pEsp);
                    }
                    if (pEsp->Be_flg & ESPF_ANIM) {
                        Esp_anim(pEsp);
                    }
                }
            }
        }
    }
}

void Esp_speed_move(ESP_WORK *pEsp) {
    long a0, a1, a2, b0, b1, b2;

    a0 = (u16)pEsp->Speed_x;
    b0 = (u16)pEsp->Trans_x;
    a1 = (u16)pEsp->Speed_y;
    b1 = (u16)pEsp->Trans_y;
    a2 = (u16)pEsp->Speed_z;
    b2 = (u16)pEsp->Trans_z;
    a0 += b0;
    a1 += b1;
    a2 += b2;
    pEsp->Trans_x = a0;
    pEsp->Trans_y = a1;
    pEsp->Trans_z = a2;
    a0 = pEsp->Add_x;
    b0 = (u16)pEsp->Speed_x;
    a1 = pEsp->Add_y;
    b1 = (u16)pEsp->Speed_y;
    a2 = pEsp->Add_z;
    b2 = (u16)pEsp->Speed_z;
    a0 += b0;
    a1 += b1;
    a2 += b2;
    pEsp->Speed_x = a0;
    pEsp->Speed_y = a1;
    pEsp->Speed_z = a2;
}

void Esp_pos_calc(ESP_WORK *pEsp) {
  long x;
  long y;
  long z;
  long a;
  long b;
  long c;
  MATRIX *pM;
  SVECTOR sv;
  VECTOR v;
  MATRIX m;

  if (pEsp->Be_flg & ESPF_FOLLOW) {
    Mem_copy(&pEsp->m, pEsp->pMat, 0x20);
  }
  pM = &m;
  ((ulong *)pM)[0] = Swap_half32(0x1000);
  ((ulong *)pM)[1] = 0;
  ((ulong *)pM)[2] = Swap_half32(0x1000);
  ((ulong *)pM)[3] = 0;
  ((ulong *)pM)[4] = Swap_half32(0x1000);
  ((ulong *)pM)[5] = 0;
  x = pEsp->Pos[0];
  y = pEsp->Pos[1];
  z = pEsp->Pos[2];
  pEsp->Old_pos[0] = x;
  pEsp->Old_pos[1] = y;
  pEsp->Old_pos[2] = z;
  if (!(pEsp->Be_flg & ESPF_LOCAL)) {
    x = pEsp->Pos2[0];
    y = pEsp->Pos2[1];
    z = pEsp->Pos2[2];
    sv.vx = (u16)x;
    sv.vy = (u16)y;
    sv.vz = (u16)z;
    gte_SetRotMatrix(&pEsp->m);
    gte_ldv0(&sv);
    gte_rtv0();
    a = pEsp->m.t[0];
    b = pEsp->m.t[1];
    c = pEsp->m.t[2];
    gte_stlvnl(&v);
    RotMatrixY(pEsp->DirY, &m);
    gte_SetRotMatrix(&m);
    gte_ldv0((SVECTOR *)&pEsp->Trans_x);
    gte_rtv0();
    x = v.vx;
    y = v.vy;
    z = v.vz;
    x += a;
    y += b;
    z += c;
    gte_stlvnl(&v);
    a = v.vx;
    b = v.vy;
    c = v.vz;
    x += a;
    y += b;
    z += c;
    pEsp->Pos[0] = x;
    pEsp->Pos[1] = y;
    pEsp->Pos[2] = z;
  } else {
    RotMatrixY(pEsp->DirY, &m);
    gte_SetRotMatrix(&m);
    gte_ldv0((SVECTOR *)&pEsp->Trans_x);
    gte_rtv0();
    x = pEsp->Pos2[0];
    y = pEsp->Pos2[1];
    z = pEsp->Pos2[2];
    gte_stlvnl(&v);
    a = v.vx;
    b = v.vy;
    c = v.vz;
    x += a;
    y += b;
    z += c;
    sv.vx = (u16)x;
    sv.vy = (u16)y;
    sv.vz = (u16)z;
    gte_SetRotMatrix(&pEsp->m);
    gte_ldv0(&sv);
    gte_rtv0();
    x = pEsp->m.t[0];
    y = pEsp->m.t[1];
    z = pEsp->m.t[2];
    gte_stlvnl(&v);
    a = v.vx;
    b = v.vy;
    c = v.vz;
    x += a;
    y += b;
    z += c;
    pEsp->Pos[0] = x;
    pEsp->Pos[1] = y;
    pEsp->Pos[2] = z;
  }
  Mem_copy(&pEsp->Workm, &pEsp->m, 0x20);
  pEsp->Workm.t[0] = pEsp->Pos[0];
  pEsp->Workm.t[1] = pEsp->Pos[1];
  pEsp->Workm.t[2] = pEsp->Pos[2];
}

void Esp_ground_ck(ESP_WORK *pEsp) {
  long b;
  long a;
  long w;

  if (pEsp->Be_flg & ESPF_WATER) {
    w = Water_ck(pEsp->Pos[0], pEsp->Pos[2]);
    if (w < pEsp->Pos[1] && w != 0) {
      pEsp->Ev_flg |= ESP_EV_WATER;
    }
  }
  if ((pEsp->Be_flg & ESPF_SURFACE) || (pEsp->Be_flg & ESPF_GROUND)) {
    if (pEsp->Be_flg & ESPF_SURFACE) {
      a = Sca_get_ground((VECTOR *)pEsp->Pos, 2, 0x1000, 0);
      if (a < pEsp->Pos[1]) {
        if (a < pEsp->Ground_y) {
          pEsp->Ev_flg |= ESP_EV_SURF_WALL;
        } else {
          pEsp->Ev_flg |= ESP_EV_SURF_GROUND;
        }
      }
    }
    b = Sca_get_ground((VECTOR *)pEsp->Pos, 2, 0x2000, 0);
    if (b < pEsp->Pos[1]) {
      if (b < pEsp->Ground_y) {
        pEsp->Ev_flg |= ESP_EV_WALL;
        if (pEsp->Be_flg & ESPF_WALL_STOP) {
          pEsp->Speed_x -= pEsp->Add_x;
          pEsp->Trans_x -= pEsp->Speed_x;
          pEsp->Pos[0] = pEsp->Old_pos[0];
        }
      } else {
        pEsp->Ev_flg |= ESP_EV_GROUND;
        pEsp->Trans_y += b - pEsp->Pos[1];
        pEsp->Pos[1] = b;
      }
      return;
    } else {
      pEsp->Ground_y = b;
    }
  }
}

void Esp_anim(ESP_WORK *pEsp) {
    SSEQUENCE *pSeq;

    if (pEsp->Anm_time == 0) {
        pEsp->Seq_no++;
        pSeq = &pEsp->pSeq[pEsp->Seq_no];
        switch (pSeq->Time) {
        case 0:
            pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
            pEsp->Ev_flg |= ESP_EV_END;
            pEsp->Anm_time = pSeq->Time;
            break;
        case 0xFE:
            pEsp->Be_flg &= 0xFFFF & ~ESPF_ANIM;
            pEsp->Ev_flg |= ESP_EV_HOLD;
            pEsp->Seq_no--;
            break;
        case 0xFF:
            pEsp->Seq_no = pSeq->pGp;
            pSeq = pEsp->pSeq;
            pSeq += pEsp->Seq_no;
            pEsp->Ev_flg |= ESP_EV_LOOP;
            pEsp->Anm_time = pSeq->Time;
            break;
        default:
            pEsp->Anm_time = pSeq->Time;
            break;
        }
    }
    pEsp->Anm_time--;
}

ESP_WORK *Esp_work_get(void) {
    ESP_WORK *pEsp;

    pEsp = &Esp[95];
    do {
        if (pEsp->Be_flg == 0) {
            Memclr(pEsp, sizeof(ESP_WORK));
            return pEsp;
        }
    } while (--pEsp > &Esp[-1]);
    pEsp = &Esp[95];
    do {
        if (pEsp->Be_flg & ESPF_SPARE) {
            Memclr(pEsp, sizeof(ESP_WORK));
            return pEsp;
        }
    } while (--pEsp > &Esp[-1]);
    return (ESP_WORK *)-1;
}
