#ifndef ESP_WORK_H
#define ESP_WORK_H

#include "types.h"
#include "gte_types.h"

/* The effect work (0xD4 bytes), as far as esp.c and esp_r.c use it. */

/* One step of an animation sequence (8 bytes). */
typedef struct SSEQUENCE {
    u8 pGp;           /* 0x00: sprite group; step to jump to on 0xFF */
    u8 nSpr;          /* 0x01 */
    u8 Time;          /* 0x02: frames, or 0 (end), 0xFE (hold), 0xFF (jump) */
    u8 Twh;           /* 0x03 */
    s16 Hotx;         /* 0x04 */
    s16 Hoty;         /* 0x06 */
} SSEQUENCE;

/* One sprite of a sprite group. */
typedef struct SPRITEGp {
    u8 U;             /* 0x00 */
    u8 V;             /* 0x01 */
    s8 Ofsx;          /* 0x02 */
    s8 Ofsy;          /* 0x03 */
} SPRITEGp;

/* ESP_WORK.Be_flg, Be_flg0 */
#define ESPF_ANIM 0x1       /* the sprite animation runs */
#define ESPF_MOVE 0x2       /* moved by its speed */
#define ESPF_LIT 0x4        /* takes its color from the room's light when it starts */
#define ESPF_SPARE 0x8      /* its slot may be taken when all 96 are in use */
#define ESPF_GROUND 0x10    /* checked against floor and walls: ESP_EV_GROUND, ESP_EV_WALL */
#define ESPF_WALL_STOP 0x20 /* a wall stops it */
#define ESPF_SURFACE 0x40   /* as ESPF_GROUND, and against the blocks with Id 0x1000: ESP_EV_SURF_* */
#define ESPF_WATER 0x80     /* checked against the water: ESP_EV_WATER */
#define ESPF_3D 0x200       /* turned by Cdir (Esp_trans_3d) */
#define ESPF_LOCAL 0x400    /* its speed turns with its parent's matrix */
#define ESPF_FOLLOW 0x800   /* keeps to its parent as that moves */
#define ESPF_SEMI 0x1000    /* semi-transparent */
#define ESPF_DISP 0x2000    /* drawn */
#define ESPF_ON 0x8000      /* in use */

/* ESP_WORK.Ev_flg */
#define ESP_EV_TICK_MASK 0xFF   /* the events of one tick, cleared before the next */
#define ESP_EV_LOOP 0x1         /* the animation went back to an earlier step */
#define ESP_EV_END 0x2          /* the animation ended, and the effect with it */
#define ESP_EV_HOLD 0x4         /* the animation stopped at its last step */
#define ESP_EV_WATER 0x8        /* under the water */
#define ESP_EV_GROUND 0x10      /* on the floor (blocks with Id 0x2000) */
#define ESP_EV_WALL 0x20        /* in a wall (blocks with Id 0x2000) */
#define ESP_EV_HIT (ESP_EV_GROUND | ESP_EV_WALL)
#define ESP_EV_SURF_GROUND 0x40 /* on the floor (blocks with Id 0x1000) */
#define ESP_EV_SURF_WALL 0x80   /* in a wall (blocks with Id 0x1000) */
#define ESP_EV_ATTACK 0x100     /* can hurt; Esp_04 gives it to the first effect it makes only */
#define ESP_EV_LIT 0x200        /* colored by the room's light (ESPF_LIT); never read */

/* ESP_WORK.Type, from the effect data: each routine uses it its own way */
#define ESP_TYPE_NONE 0xFF     /* Esp_06: no hit data; Esp_07: no next effect; ESP_EFF: slot not used */

typedef struct ESP_WORK {
    u8 Routine0;      /* 0x00 */
    u8 Routine1;      /* 0x01 */
    s8 Free0;         /* 0x02 */
    s8 Free1;         /* 0x03 */
    u16 Be_flg0;      /* 0x04: initial Be_flg */
    u16 pad06;        /* 0x06: 0 in all effect data */
    u16 Pos_x;        /* 0x08 */
    u16 Pos_y;        /* 0x0A */
    s8 Add_x;         /* 0x0C */
    s8 Add_y;         /* 0x0D */
    s8 Add_z;         /* 0x0E */
    u8 Seq_base;      /* 0x0F */
    s16 Speed_x;      /* 0x10 */
    s16 Speed_y;      /* 0x12 */
    s16 Speed_z;      /* 0x14 */
    u16 Abr;          /* 0x16: blend mode bits (0x20, 0x40, 0x60), or-ed into Tpage */
    u8 Type;          /* 0x18 */
    u8 Se;            /* 0x19: sound effect on hit */
    u8 Rnd_x;         /* 0x1A */
    u8 Rnd_y;         /* 0x1B */
    u16 Mag_spd;      /* 0x1C */
    u16 Mag_acc;      /* 0x1E */
    u16 Next;         /* 0x20: effect set on hit (type << 8 | id) */
    u16 Free2;        /* 0x22: from the effect data; each routine uses it its own way */
    u16 Be_flg;       /* 0x24 */
    u16 Ev_flg;       /* 0x26 */
    u8 Eff_type;      /* 0x28: ESP_BIT type */
    u8 Eff_seq;       /* 0x29: ESP_BIT seq */
    u8 Kill_grp;      /* 0x2A */
    u8 Anm_time;      /* 0x2B */
    u16 DirY;         /* 0x2C */
    u16 Mag;          /* 0x2E */
    s16 Trans_x;      /* 0x30 */
    s16 Trans_y;      /* 0x32 */
    s16 Trans_z;      /* 0x34 */
    u8 pad36[0x2];    /* 0x36 */
    long Pos2[3];     /* 0x38 */
    u16 Clut;         /* 0x44 */
    u16 Tpage;        /* 0x46 */
    long Pos[3];      /* 0x48 */
    long Ground_y;    /* 0x54 */
    long Old_pos[3];  /* 0x58 */
    u8 pad64[0x4];    /* 0x64 */
    s16 Cdir[3];      /* 0x68 */
    u8 pad6E;         /* 0x6E */
    u8 Seq_no;        /* 0x6F */
    MATRIX m;         /* 0x70 */
    MATRIX Workm;     /* 0x90: m moved to Pos */
    u8 Col[3];        /* 0xB0: r, g, b */
    u8 Id;            /* 0xB3 */
    s16 Cnt;          /* 0xB4 */
    s16 Wait;         /* 0xB6 */
    s16 Free3;        /* 0xB8: Free3 and Free4: work of the routine (timer, direction...) */
    s16 Free4;        /* 0xBA */
    struct ENEMY_WORK *pEm; /* 0xBC */
    void *pMat;       /* 0xC0 */
    SSEQUENCE *pSeq;  /* 0xC4 */
    SPRITEGp *pSprg;  /* 0xC8 */
    u8 *pMoveseq;     /* 0xCC */
    struct ESP_WORK *pParent; /* 0xD0 */
} ESP_WORK;

/* One effect data set: the sequence and sprite tables of an effect type. */
typedef struct ESP_EFF {
    u8 *pSeq;         /* 0x00 */
    u8 *pSprt;        /* 0x04 */
    u8 Type;          /* 0x08 */
    u8 pad09[0x3];    /* 0x09 */
} ESP_EFF;

extern ESP_WORK Esp[96];
extern ESP_EFF Esp_eff[32];

#endif
