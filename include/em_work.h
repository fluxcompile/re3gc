#ifndef EM_WORK_H
#define EM_WORK_H

#include "types.h"

#include "gte_types.h"

/* ENEMY_WORK.Routine_0 */
#define RT_INIT 0
#define RT_MOVE 1
#define RT_DAMAGE 2
#define RT_DIE 3
#define RT_SCE 4
#define RT_EM_DAMAGE 5
#define RT_EM_DIE 6
#define RT_DEAD 7
#define EM27_RT_EGG 5    /* em27: in its egg until the player is near, then it hatches */
#define EM32_RT_APPEAR 5 /* em32: fading in or dropping in */

/* The player's Routine_1 at RT_MOVE (Pl_mv) */
#define PL_MV_IDLE 0
#define PL_MV_WALK 1
#define PL_MV_RUN 2
#define PL_MV_BACK 3       /* walks backward */
#define PL_MV_TURN 4
#define PL_MV_WEAPON 5     /* weapon raised: aims, fires, reloads (pl_mv05.c) */
#define PL_MV_QUICK_TURN 6 /* turns right round */
#define PL_MV_DODGE 7
#define PL_MV_PICKUP 8     /* bends down for an item */
#define PL_MV_PUSH 9
#define PL_MV_STAIRS_WALK 10
#define PL_MV_UPDOWN 11    /* climbs a step; going down (Routine_2 2), PL_MV_JUMP_DOWN follows */
#define PL_MV_JUMP_DOWN 12
#define PL_MV_SHOVE 13     /* shoves off the zombie that grabs (BE_SHOVE) */
#define PL_MV_STAIRS_BACK 14
#define PL_MV_STAIRS_RUN 15

/* The partner's Routine_1 at RT_MOVE (Aida_mv_type00); 7 and 10 are empty, nothing starts 6, 8 or 9 */
#define AIDA_MV_IDLE 0
#define AIDA_MV_WALK 1
#define AIDA_MV_RUN 2
#define AIDA_MV_MAKE_WAY 3         /* backs off, turning, when the player comes at it */
#define AIDA_MV_FACE_PLAYER 4
#define AIDA_MV_SHOOT 5
#define AIDA_MV_ALIGN 11           /* at its place: turns the way the player faces, or the opposite way */
#define AIDA_MV_BACK_STEP 12       /* walks backward to a place behind it */
#define AIDA_MV_FACE_DEST 13       /* turns to its place, then walks */
#define AIDA_MV_BACK_OFF 14        /* steps back when the player keeps touching it */
#define AIDA_MV_AVOID 15           /* runs round or away from the nearest enemy */
#define AIDA_MV_DODGE 16
#define AIDA_MV_STAIRS_WALK 17
#define AIDA_MV_STAIRS_RUN 18
#define AIDA_MV_STAIRS_MAKE_WAY 19

/* ENEMY_WORK.Status_flg bits of the player and the partner */
#define ACT_DAMAGE_SKIP 0x2  /* the next damage area (Sce_Damage) does nothing and clears this; never set */
#define ACT_SCE_MOVED 0x80   /* the room script moved it this tick: Foot_set_pl leaves its place alone */
#define ACT_VIRUS 0x100      /* the player is infected: the status screen's condition reads "Virus" */
#define ACT_POISON 0x200     /* poisoned: the player's condition reads "Poison" */
#define ACT_MAG_LOADED 0x400 /* the player's weapon has a magazine in: cleared when a reload drops it */
#define ACT_LAST_HIT 0x800   /* survived a deadly hit, at life 0: the next one kills */

/* ENEMY_WORK.Status_flg bits of the enemies */
#define ACT_BURNING 0x1        /* has caught fire; only once */
#define ACT_COATED 0x2         /* has an icy, acid or spark coat: gets no second one */
#define ACT_ACID 0x4           /* hunters and Drain Deimos: no second acid effect; never set */
#define ACT_HALF_BLAST 0x100   /* a blast does half its damage (Blast_at_ck) */
#define ACT_KNOCKED_DOWN 0x800 /* Nemesis has been knocked down; never read */
#define ACT_SEE_PL 0x2000      /* no wall between this enemy's neck and the player's (Root_ck) */

/* ENEMY_WORK.Sca_info and OM_ATD.Sca_info bits: what the last collision pass (Oba_move) met */
#define SCAF_HIT_OBA 0x10     /* stopped or pushed back by another character or an object */
#define SCAF_HIT_WALL 0x20    /* stopped or pushed back by a collision block of the room */
#define SCAF_HIT 0x30         /* SCAF_HIT_OBA or SCAF_HIT_WALL */
#define SCAF_STAIRS 0x40
#define SCAF_GROUND 0x80      /* in a slope, stairs or level block: Oba_set_ground sets its height */
#define SCAF_UNDO 0x100       /* too deep in a block or an object: put back where it was */
#define SCAF_CLIMB_UP 0x200   /* the player starts to climb a step */
#define SCAF_JUMP_DOWN 0x400  /* the player starts to jump down from a step */
#define SCAF_CLIMB 0x600      /* SCAF_CLIMB_UP or SCAF_JUMP_DOWN */
#define SCAF_PUSH_OK 0x2000   /* pushable object, pushed by the player and not held by a wall; never read */
#define SCAF_CHECKED 0x4000   /* its own check is done in this pass: the others use its new position */
#define SCAF_DAMAGE 0x8000    /* DAMAGE_LOCK is on, for Sca_hit_slope */

/* ENEMY_WORK.Damage_flg: how the last hit landed */
#define DMGF_ZONE_LOW 0x1    /* hit low on the body */
#define DMGF_ZONE_MID 0x2    /* hit in the middle of the body */
#define DMGF_ZONE_HIGH 0x3   /* hit high on the body */
#define DMGF_ZONE_MASK 0x3
#define DMGF_RANGE_MID 0x4   /* fired from past the weapon's near range (neither bit: from within it) */
#define DMGF_RANGE_FAR 0x8   /* fired from past the weapon's middle range */
#define DMGF_RANGE_MASK 0xC
#define DMGF_FROM_BEHIND 0x10 /* the shooter stood behind the target (Behind_ck) */
#define DMGF_FIRE 0x100      /* flame: the target burns */
#define DMGF_FREEZE 0x200    /* freeze: an icy coat */
#define DMGF_BOMB 0x400      /* grenade blast */
#define DMGF_ACID 0x800      /* acid: a dark coat */
#define DMGF_KIND_MASK 0x1F00
#define DMGF_NO_SPREAD 0x4000 /* set by the target: shots over or under its hit box miss */
#define DMGF_NO_HIGH 0x8000   /* set by the target: only shots over its hit box miss */

/* ENEMY_WORK.Sce_flg: how the script's moves play (Plc_flg sets it) */
#define SCEF_PIN_FOOT0 0x1    /* pin foot 0 each frame */
#define SCEF_PIN_FOOT1 0x2    /* pin foot 1 each frame */
#define SCEF_LOOP 0x4         /* repeat the move */
#define SCEF_DOUBLE_SPEED 0x8 /* step the motion a second time */
#define SCEF_HALF_SPEED 0x10
#define SCEF_NO_SPEED 0x20    /* do not add the motion's speed */
#define SCEF_NO_BLEND 0x40
#define SCEF_REVERSE 0x80     /* play the motion backward */
#define SCEF_NO_SE 0x100
#define SCEF_ODD_FRAME 0x800  /* half speed: the frame that skips the move */

/* ENEMY_WORK.Type, the bits every work shares; the low byte is the enemy's own kind, or the player's weapon */
#define TYPE_PLC 0x100        /* the script's Plc_motion or Plc_dest moves it (Em_Scenario), not its own scene routines */
#define TYPE_TARGET_SUB 0x200 /* zombies: go for the partner, not the player */
#define TYPE_PARTNER 0x400    /* the partner, fighting beside the player */
#define TYPE_SEE_PL 0x800     /* always counts as seeing the player (ACT_SEE_PL), walls or not */
#define TYPE_DIRECT 0x1000    /* no route is looked for (Root_ck) */
#define TYPE_NO_TARGET 0x2000 /* aimed at only when nothing else is in reach */
#define TYPE_SCE 0x4000       /* in a scene: not aimed at, not hit */
#define TYPE_NO_MOVE 0x8000   /* its move is not called */
#define TYPE_KIND_MASK 0xFF   /* what kind of its enemy it is (EMnn_TYPE_*) */
#define PL_TYPE_WEAPON_MASK 0xFF /* the player: the weapon in hand (ITEM_*), 0 none */

/* ENEMY_WORK.Damage_cnt: while it is not 0, hits and grabs pass the work by */
#define DAMAGE_TIMER_MASK 0x7F /* ticks left, counted down in its move */
#define DAMAGE_LOCK 0x80       /* hits pass by until this is cleared */

/* ENEMY_WORK.Neck_flg: how Rot_neck turns the head, by default toward pEnemy_neck */
#define NECK_OFF 0x1        /* the head is left to the motion */
#define NECK_NO_YAW 0x2     /* no turn left or right */
#define NECK_LOOK_POINT 0x4 /* turns toward Neck_point_x/y/z; if y is -0x8000, toward enemy number x */
#define NECK_SET_DIR 0x8    /* turns to the angles in Neck_point_y/z */
#define NECK_NO_PITCH 0x10  /* no turn up or down */
#define NECK_NOD 0x20       /* nods Neck_point_x times */
#define NECK_SHAKE 0x40     /* shakes the head, Neck_point_x swings */
#define NECK_SCE 0x80       /* a script moves the head (Plc_neck), at its own speed */
#define NECK_FORWARD (NECK_NO_YAW | NECK_NO_PITCH)

/* PARTS_W.Be_flg2: how a part is drawn */
#define BE2_DRAW 0x1         /* the part is drawn */
#define BE2_RIGID 0x2        /* drawn as one rigid model with its own matrix */
#define BE2_COLOR_CH 0x4     /* colors changed to COLOR_CH_FREE's */
#define BE2_SKIN 0x10        /* drawn skinned, its vertices blended between the joints */
#define BE2_BOMB 0x20        /* blown off: Parts_bomb moves it, then it is hidden */
#define BE2_COAT_LIT 0x40    /* the freeze/acid coat pass, shaded by ENEMY_WORK.Coat_x/y/z */
#define BE2_COAT_FLAT 0x80   /* the freeze/acid coat pass, in Coat_type's flat color */
#define BE2_SEMI_TRANS 0x100 /* drawn semi-transparent */
#define BE2_NO_PART_LIGHT 0x200 /* BE2_PART_LIGHT does not apply */
#define BE2_FLOOR_CLIP 0x400 /* vertices below the floor (y > 0) are drawn on it */
#define BE2_PART_LIGHT 0x1000 /* lit from the part's own position instead of the work's */

/* Routine_0..3 and Move_no..Mplay_flg are written as one word, in file (little-endian) order. */
#define ROUTINE(r0, r1, r2, r3) ((r0) + ((r1) << 8) + ((r2) << 16) + ((r3) << 24))
#define SET_ROUTINE_W(pEm, v) (*(ulong *)&(pEm)->Routine_0 = Swap32(v))
#define SET_ROUTINE(pEm, r0, r1, r2, r3) SET_ROUTINE_W(pEm, ROUTINE(r0, r1, r2, r3))
#define SET_ROUTINE_2_3_W(pEm, v) (*(ushort *)&(pEm)->Routine_2 = Swap16(v))
#define SET_ROUTINE_2_3(pEm, r2, r3) (*(ushort *)&(pEm)->Routine_2 = Swap16((r2) | (r3) << 8))
#define SET_MOTION_W(pEm, v) (*(ulong *)&(pEm)->Move_no = Swap32(v))
#define SET_MOTION(pEm, no, cnt, hokan, mplay) SET_MOTION_W(pEm, ROUTINE(no, cnt, hokan, mplay))

/* The player's work in G (needs game_work.h). */
#define PL ((ENEMY_WORK *)G.Player)

/* Shadow primitive (0x28 bytes). */
typedef struct KAGE_PRIM {
  ulong Tag;             /* 0x00 */
  ulong Code;            /* 0x04: color word (r, g, b, code) */
  uchar pad8[0x20];      /* 0x08 */
} KAGE_PRIM;

/* Shadow work (ENEMY_WORK.pKage_work). */
typedef struct KAGE_WORK {
  short Off_x;           /* 0x00 */
  short Off_z;           /* 0x02 */
  short Half_x;          /* 0x04 */
  short Half_z;          /* 0x06 */
  short Pos_x;           /* 0x08 */
  short Pos_y;           /* 0x0A */
  short Pos_z;           /* 0x0C */
  uchar Use;             /* 0x0E */
  uchar padF;            /* 0x0F */
  short Dir_y;           /* 0x10 */
  uchar pad12[2];        /* 0x12 */
  VECTOR *pPos;          /* 0x14 */
  KAGE_PRIM Prim[2];     /* 0x18 */
} KAGE_WORK;

/* The shapes a part can be morphed into (from the .emd file; Sa_parts_allmv, Sa_parts_vtx_morph). */
typedef struct SA_ENT {
  short Rate;            /* 0x0: how much of the shape is mixed in, 0x1000 = all; 0 in the file */
  ushort Data_no;        /* 0x2: the set of child part positions that goes with it, little-endian */
} SA_ENT;

typedef struct SA_HEAD {
  ulong Ofs;             /* 0x0: the unmorphed vertices, from pSa_dat; those of each shape follow */
  ulong Size;            /* 0x4: bytes of vertices per shape */
  SA_ENT Ent[1];         /* 0x8: [0] is the number of shapes as a ulong, [1] on are the shapes */
} SA_HEAD;

/* One model part (0xBC bytes). */
typedef struct PARTS_W {
  ulong Be_flg;          /* 0x00: PBE_* */
  ulong Attribute;       /* 0x04 */
  ulong pTmd;            /* 0x08 */
  uchar pad0C[8];        /* 0x0C */
  short M[3][3];         /* 0x14 */
  short pad26;           /* 0x26 */
  long Pos_x;            /* 0x28 */
  long Pos_y;            /* 0x2C */
  long Pos_z;            /* 0x30 */
  short Old_x;           /* 0x34 */
  short Old_y;           /* 0x36 */
  short Old_z;           /* 0x38 */
  uchar pad3A[6];        /* 0x3A */
  MATRIX Workm;          /* 0x40 */
  short Cdir_x;          /* 0x60 */
  short Cdir_y;          /* 0x62 */
  short Cdir_z;          /* 0x64 */
  short pad66;           /* 0x66 */
  ulong Poly_rgb;        /* 0x68 */
  MATRIX *pSuper;        /* 0x6C */
  uchar pad70[4];        /* 0x70 */
  uchar Free[0x10];      /* 0x74: per-part work (NECK_FREE, BOMB_FREE, ...) */
  uchar Parts_no;        /* 0x84 */
  char Timer1;           /* 0x85 */
  char Timer2;           /* 0x86 */
  uchar pad87;           /* 0x87 */
  short Rot_x;           /* 0x88: target rotation */
  short Rot_y;           /* 0x8A */
  short Rot_z;           /* 0x8C */
  short Old_z2;          /* 0x8E */
  short Old_x2;          /* 0x90 */
  short Old_y2;          /* 0x92 */
  short Timer0;          /* 0x94 */
  short Timer3;          /* 0x96 */
  SA_HEAD *pSa_dat_head; /* 0x98: this part's entry in ENEMY_WORK.pSa_dat (Sa_dat_set) */
  short Size_x;          /* 0x9C: scale, 0x1000 = 1 */
  short Size_y;          /* 0x9E */
  short Size_z;          /* 0xA0 */
  short Be_flg2;         /* 0xA2: BE2_* */
  ulong *pOya_parts;     /* 0xA4 */
  uchar padA8[4];        /* 0xA8 */
  short Hokan_x;         /* 0xAC: part 0's position between two keys (J_hokan_set): the first key */
  short Hokan_y;         /* 0xAE */
  short Hokan_z;         /* 0xB0 */
  short Hokan_add_z;     /* 0xB2: the way from the first key to the next */
  short Hokan_add_x;     /* 0xB4 */
  short Hokan_add_y;     /* 0xB6 */
  uchar padB8[4];        /* 0xB8 */
} PARTS_W;

/* How much of shape n (from 0) is mixed into the part. */
#define SA_RATE(pP, n) ((*(SA_HEAD **)&(pP)->pSa_dat_head)->Ent[(n) + 1].Rate)

/* Partial animation state (Joint_move_p). */
typedef struct JOINT_P {
  uchar Move_no;         /* 0x00 */
  uchar Move_cnt;        /* 0x01 */
  uchar Hokan_flg;       /* 0x02 */
  uchar P0_parts_no;     /* 0x03 */
  ulong On_parts_flg;    /* 0x04 */
  MATRIX P0_m;           /* 0x08 */
  SVECTOR P0_sv;         /* 0x28 */
} JOINT_P;

/* Index into G.pEnemy of the enemy work a worm part stands for (the short at PARTS_W 0x82; em30.c, em33.c). */
#define PART_EM_NO(pP) (*(short *)&(pP)->Free[0xE])
#define PART_EM(pP) (G.pEnemy[PART_EM_NO(pP)])
/* The sum of Cdir_z down a worm's body (the short at PARTS_W 0x74; Em30_body_place, Em33_body_place). */
#define PART_ROT(pP) (*(short *)(pP)->Free)

/* PARTS_W.Free of the neck part. */
typedef struct NECK_FREE {
  short N_rot_y;         /* 0x74 */
  short N_rot_z;         /* 0x76 */
  short Add_dir_y;       /* 0x78 */
  short Add_dir_z;       /* 0x7A */
  short L_rot_y;         /* 0x7C */
  short L_rot_z;         /* 0x7E */
  uchar Sce_add_dir_y;   /* 0x80: Add_dir_y while a script moves the head (NECK_SCE) */
  uchar Sce_add_dir_z;   /* 0x81 */
} NECK_FREE;

#define NECK_FP(pP) ((NECK_FREE *)(pP)->Free)

/* PARTS_W.Free of a part blown off (PBE_KEEP_WORKM). */
typedef struct BOMB_FREE {
  short V0_x;            /* 0x74 */
  short V0_y;            /* 0x76 */
  short V0_z;            /* 0x78 */
  short G;               /* 0x7A */
  ushort Cnt0;           /* 0x7C */
  short Offset_y;        /* 0x7E */
  short Gxz;             /* 0x80 */
} BOMB_FREE;

#define BOMB_FP(pP) ((BOMB_FREE *)(pP)->Free)

/* PARTS_W.Free of a part whose color is changed (BE2_COLOR_CH). */
typedef struct COLOR_CH_FREE {
  ulong Color1;          /* 0x74 */
  ulong Color2;          /* 0x78 */
} COLOR_CH_FREE;

#define COLOR_CH_FP(pP) ((COLOR_CH_FREE *)(pP)->Free)

/* PARTS_W.Free of a Nemesis tentacle part (Em36_tentacle_move, Em38_tentacle_move). */
typedef struct MORPH_FREE {
  uchar Morph_no;        /* 0x74: which of its 7 shapes it is changing into */
  uchar pad75;           /* 0x75 */
  short unk76;           /* 0x76 */
  short unk78;           /* 0x78 */
} MORPH_FREE;

#define MORPH_FP(pP) ((MORPH_FREE *)(pP)->Free)

/* PARTS_W.Free of a part flying off (PBE_DOWN); uses Old_x/y/z too. */
typedef struct FLY_FREE {
  uchar pad74[0x11];     /* 0x74 */
  uchar Timer1;          /* 0x85 */
  uchar pad86[8];        /* 0x86 */
  short Old_z2;          /* 0x8E */
  short Old_x2;          /* 0x90 */
  short Old_y2;          /* 0x92 */
  short pad94;           /* 0x94 */
  short Timer3;          /* 0x96 */
} FLY_FREE;

#define FLY_FP(pP) ((FLY_FREE *)(pP)->Free)

typedef struct ENEMY_WORK {
  ulong Be_flg;          /* 0x000 */
  uchar Routine_0;       /* 0x004 */
  uchar Routine_1;       /* 0x005 */
  uchar Routine_2;       /* 0x006 */
  uchar Routine_3;       /* 0x007 */
  uchar Parts_num;       /* 0x008 */
  char nFloor;           /* 0x009 */
  short Water;           /* 0x00A */
  uchar pad00C;          /* 0x00C */
  uchar Light_no;        /* 0x00D: light set, with BE_LIGHT_NO */
  uchar Light_mtx_no;    /* 0x00E: slot of the light matrix saved for it this frame (Light_mtx_save) */
  uchar pad00F[5];
  ulong pTmd;            /* 0x014: model data, past its header */
  uchar pad018[8];       /* 0x018 */
  short M[3][3];         /* 0x020 */
  short pad032;          /* 0x032 */
  long Pos_x;            /* 0x034 */
  long Pos_y;            /* 0x038 */
  long Pos_z;            /* 0x03C */
  short Old_x;           /* 0x040 */
  short Old_y;           /* 0x042 */
  short Old_z;           /* 0x044 */
  ushort Type;           /* 0x046: TYPE_* */
  uchar Tpage;           /* 0x048 */
  uchar Clut;            /* 0x049 */
  uchar Id;              /* 0x04A */
  uchar Model_type;      /* 0x04B */
  MATRIX Workm;          /* 0x04C */
  short Cdir_x;          /* 0x06C */
  short Cdir_y;          /* 0x06E */
  short Cdir_z;          /* 0x070 */
  uchar pad072[2];       /* 0x072 */
  ulong Poly_rgb;        /* 0x074 */
  MATRIX *pSuper;        /* 0x078: parent matrix (Super_set) */
  void *pLight;          /* 0x07C: light of the zone at Pos (Light_zone_set); G.pLight_def in select.c */
  uchar At_no;           /* 0x080 */
  uchar At_flg;          /* 0x081: OM_ATD At_flg */
  uchar At_type;         /* 0x082: OM_ATD At_type (0 player, 1 partner, 2 enemy) */
  uchar At_em_no;        /* 0x083 */
  struct ENEMY_WORK *At_pEm; /* 0x084 */
  long At_pos_x;         /* 0x088: the collision block's position (OM_ATD Pos_x/y/z, Old_x/y/z) */
  long At_pos_y;         /* 0x08C */
  long At_pos_z;         /* 0x090 */
  short At_old_x;        /* 0x094 */
  short At_old_y;        /* 0x096 */
  short At_old_z;        /* 0x098 */
  ushort At_w;           /* 0x09A */
  ushort At_d;           /* 0x09C */
  ushort At_h;           /* 0x09E */
  ushort At_old_w;       /* 0x0A0: At_w/At_d at the last move (OM_ATD Old_w/Old_d) */
  ushort At_old_d;       /* 0x0A2 */
  short Ofs_x;           /* 0x0A4 */
  short Ofs_y;           /* 0x0A6 */
  short Ofs_z;           /* 0x0A8 */
  uchar pad0AA[4];       /* 0x0AA */
  ushort Sca_info;       /* 0x0AE: SCAF_* */
  uchar pad0B0[9];       /* 0x0B0 */
  char Slope;            /* 0x0B9: direction of the slope block under it (0-7), | 8 when off one */
  ushort At_em_flg;      /* 0x0BA */
  void *pSca_hit_data;   /* 0x0BC */
  short Spd_x;           /* 0x0C0 */
  short Spd_y;           /* 0x0C2 */
  short Spd_z;           /* 0x0C4 */
  uchar In_screen;       /* 0x0C6: only ever cleared */
  uchar Dodge_flg;       /* 0x0C7: the PL_HIT Flg of the attack that opened the dodge window (Pl_dodge_ck) */
  uchar Move_no;         /* 0x0C8 */
  uchar Move_cnt;        /* 0x0C9 */
  uchar Hokan_flg;       /* 0x0CA */
  uchar Mplay_flg;       /* 0x0CB */
  short Life;            /* 0x0CC */
  short Max_life;        /* 0x0CE */
  short Size_y;          /* 0x0D0 */
  ushort Status_flg;     /* 0x0D2 */
  short Dest_x;          /* 0x0D4 */
  short Dest_z;          /* 0x0D6 */
  short Timer0;          /* 0x0D8 */
  short Timer1;          /* 0x0DA */
  short Base_pos_x;      /* 0x0DC */
  short Base_pos_y;      /* 0x0DE */
  short Base_pos_z;      /* 0x0E0 */
  char Timer2;           /* 0x0E2 */
  char Timer3;           /* 0x0E3 */
  ulong *pNow_seq;       /* 0x0E4 */
  ulong *pKan_t_ptr;     /* 0x0E8 */
  ulong *pSeq_t_ptr;     /* 0x0EC */
  ulong *pSub0_kan_t_ptr; /* 0x0F0 */
  ulong *pSub0_seq_t_ptr; /* 0x0F4 */
  ulong *pSub1_kan_t_ptr; /* 0x0F8 */
  ulong *pSub1_seq_t_ptr; /* 0x0FC */
  ulong *pRoom_kan_t_ptr; /* 0x100 */
  ulong *pRoom_seq_t_ptr; /* 0x104 */
  PARTS_W *pSin_parts_ptr; /* 0x108 */
  ulong *pLink_kan_t_ptr; /* 0x10C: the pKan_t_ptr the parts are linked from (PartsWork_link) */
  struct ENEMY_WORK *pEnemy_ptr; /* 0x110 */
  struct ENEMY_WORK *pEnemy_neck; /* 0x114: the work the neck turns to */
  ulong *pSa_dat;        /* 0x118: vertex morph data, EMD header +4 (Sa_dat_set) */
  ulong *pSkin_pos;      /* 0x11C: joint positions the skinned parts are drawn from (Parts_sa_set; EMD header +0) */
  uchar Neck_flg;        /* 0x120: NECK_* */
  uchar Neck_no;         /* 0x121 */
  short Ground;          /* 0x122 */
  short Spd_base_x;      /* 0x124 */
  short Spd_base_y;      /* 0x126 */
  short Spd_base_z;      /* 0x128 */
  short Parts0_pos_y;    /* 0x12A */
  uchar Damage_no;       /* 0x12C */
  uchar Damage_cnt;      /* 0x12D: DAMAGE_* */
  uchar Root_ck_cnt;     /* 0x12E */
  uchar Se_type;         /* 0x12F: compared with the sound bank number (SND.c) */
  short Dir_spl;         /* 0x130 */
  ushort Damage_flg;     /* 0x132 */
  short Hit_bot;         /* 0x134: shot hit box, y offsets from pHit_m (Em_hit_y_set) */
  short Hit_top;         /* 0x136 */
  uchar Hit_rate0;       /* 0x138: /256 of the box height, damage zone bounds from Hit_bot */
  uchar Hit_rate1;       /* 0x139 */
  short Hit_r;           /* 0x13A: added to the shot's width and depth */
  MATRIX *pHit_m;        /* 0x13C */
  ulong unk140;          /* 0x140 */
  ushort Sce_flg;        /* 0x144: SCEF_* */
  uchar Sce_set_flg;     /* 0x146: scenario flag set when a move ends */
  uchar Em_set_flg;      /* 0x147 */
  short Sce_free0;       /* 0x148 */
  short Sce_free1;       /* 0x14A */
  short Sce_free2;       /* 0x14C */
  short Sce_free3;       /* 0x14E */
  short Sce_kan_sel;     /* 0x150: 0x80 | animation set (Plc_mot_num) */
  short Sce_mot;         /* 0x152 */
  ulong L_pl;            /* 0x154 */
  ulong L_spl;           /* 0x158 */
  long *pFace_pos;       /* 0x15C: the position the player turns toward after a dodge */
  ulong *pKage_work;     /* 0x160 */
  short Neck_point_x;    /* 0x164 */
  short Neck_point_y;    /* 0x166 */
  short Neck_point_z;    /* 0x168 */
  uchar Spray_no;        /* 0x16A: spray after a hit (blood, puff): step or ticks left, 0 none */
  uchar Spray_cnt;       /* 0x16B */
  long *pDodge_pos;      /* 0x16C: the attack's position (Pl_dodge_ck pPos): the dodge goes away from it */
  long *pDodge_em_pos;   /* 0x170: the attacker's Pos_x (Pl_dodge_ck pOld) */
  uchar *pTex;           /* 0x174 */
  short Coat_x;          /* 0x178: freeze/acid coat drawn over the body (BE_COAT): its light vector, faded to 0 */
  short Coat_y;          /* 0x17A */
  short Coat_z;          /* 0x17C */
  short Coat_type;       /* 0x17E: overlay texture (>> 8 & 0xF) and brightness (& 0xFF) */
  ulong *pWep_limb_seq_t_ptr; /* 0x180: weapon move (pl_mv05), legs; EMD header +0x24, PLW +8 */
  ulong *pWep_limb_kan_t_ptr; /* 0x184 */
  ulong *pWep_seq_t_ptr; /* 0x188: weapon move, body */
  ulong *pWep_kan_t_ptr; /* 0x18C */
  ulong *pStairs_limb_seq_t_ptr; /* 0x190: stairs moves, legs; from the room's RBJ (Rbj_load) */
  ulong *pStairs_limb_kan_t_ptr; /* 0x194 */
  ulong *pStairs_seq_t_ptr; /* 0x198: stairs moves, body */
  ulong *pStairs_kan_t_ptr; /* 0x19C */
  uchar Limb_no;         /* 0x1A0: the legs' motion while aiming (sub_limb.c), a second motion word as Move_no..Mplay_flg */
  uchar Limb_cnt;        /* 0x1A1 */
  uchar Limb_hokan_flg;  /* 0x1A2 */
  uchar Limb_mplay_flg;  /* 0x1A3 */
  SVECTOR Foot[2];       /* 0x1A4: the legs' position (sub_limb.c); a count or flag in some enemies */
  ulong *pLimb_len;      /* 0x1B4: leg bone lengths (Limb_len_conv, Limb_leg_solve); EMD header +0x20 */
  short Foot_ofs;        /* 0x1B8: set by Limb_foot_set while aiming on a slope */
  short Sway_max;        /* 0x1BA */
  short Sway_x;          /* 0x1BC */
  short Sway_z;          /* 0x1BE */
  uchar unk1C0;          /* 0x1C0 */
  uchar Sway_flg;        /* 0x1C1 */
  short Sway_spd;        /* 0x1C2 */
  ulong Tmp_routine;     /* 0x1C4: the routine word, saved raw */
  ushort Climb_step_flg; /* 0x1C8: copied to Step_se_flg when a climb up ends */
  ushort Step_se_flg;    /* 0x1CA: footsteps play sound 0x2D instead of the floor's */
  uchar Free[0x30];      /* 0x1CC: per-enemy work */
} ENEMY_WORK;

/* The collision block at ENEMY_WORK+0x80 (At_no..Ofs_z). */
typedef struct EM_ATD {
  uchar No;              /* 0x00 */
  uchar At_flg;          /* 0x01: as OM_ATD */
  uchar At_type;         /* 0x02 */
  uchar At_em_no;        /* 0x03 */
  struct ENEMY_WORK *pEm; /* 0x04 */
  long Pos_x;            /* 0x08 */
  long Pos_y;            /* 0x0C */
  long Pos_z;            /* 0x10 */
  uchar pad14[0x6];
  ushort At_w;           /* 0x1A */
  ushort At_d;           /* 0x1C */
  ushort At_h;           /* 0x1E */
  uchar pad20[0x4];
  short Ofs_x;           /* 0x24 */
  short Ofs_y;           /* 0x26 */
  short Ofs_z;           /* 0x28 */
  uchar pad2A[0x6];
  MATRIX *pM;            /* 0x30 */
} EM_ATD;

/* ENEMY_WORK.Status_flg bits only the zombies have */
#define EM10_ACT_NO_DOWN 0x400  /* never knocked down; dies where others would crawl on */
#define EM10_ACT_NO_VOMIT 0x800 /* does not vomit at a player standing higher or lower */

/* ENEMY_WORK.Type of a zombie: how it starts (Em10_Init); bit 0 stays set while it crawls */
#define EM10_TYPE_KIND_MASK 0xF
#define EM10_TYPE_CRAWL 1            /* lies on its front until the player is near */
#define EM10_TYPE_LIE_FACE_UP 2      /* gets up when its scene ends */
#define EM10_TYPE_CRAWL_MOVING 3
#define EM10_TYPE_LIE_FACE_DOWN 4    /* gets up when its scene ends */
#define EM10_TYPE_CORPSE_FACE_UP 5
#define EM10_TYPE_WALK 6
#define EM10_TYPE_CORPSE_FACE_DOWN 7
#define EM10_TYPE_EAT 8
#define EM10_TYPE_CRAWL_IN_PLACE 9
#define EM10_TYPE_ROOM_EVENT 10      /* waits for the script (EM10_MV_ROOM_EVENT) */
#define EM10_TYPE_STAY 0x10          /* standing, it takes no notice of the player */
#define EM10_TYPE_NO_CRAWL 0x20      /* dies where others would crawl on */
#define EM10_TYPE_SEEK 0x40          /* standing, it soon sets off after the player, seen or not */
#define EM10_TYPE_BURNING 0x80       /* starts on fire */

/* ENEMY_WORK.Type of Nemesis, first form (em34.c) */
#define EM34_TYPE_NO_LAUNCHER 1 /* without the rocket launcher; kept through doors (G.Tuiseki_type) */
#define EM34_TYPE_RECOIL 2      /* fires another shell (ESP_ROCKET_RECOIL), which pushes him back */
#define EM34_TYPE_BURNT 3       /* burnt: torn textures, bleeds; has no launcher */
#define EM34_TYPE_AIM 6         /* starts aiming (move 0x13); cleared at once */

/* ENEMY_WORK.Type of Nemesis's tentacle (em37.c) */
#define EM37_TYPE_MUTATE 1 /* the mutating Nemesis's tentacle: other motions */
#define EM37_TYPE_LOOSE 2  /* does not hang on Nemesis */

/* ENEMY_WORK.Type of a small spider (em26.c) */
#define EM26_TYPE_SPARE 0 /* hidden, until a spider makes it one of its young */
#define EM26_TYPE_WATER 1 /* in the water: added to EM26_TYPE_WALK or EM26_TYPE_FALL */
#define EM26_TYPE_WALK 2
#define EM26_TYPE_SWIM (EM26_TYPE_WALK | EM26_TYPE_WATER)
#define EM26_TYPE_FALL 4
#define EM26_TYPE_FALL_WATER (EM26_TYPE_FALL | EM26_TYPE_WATER)

/* ENEMY_WORK.Type of a DD's young (em27.c) */
#define EM27_TYPE_SPARE 0   /* hidden, until a DD lays it as an egg */
#define EM27_TYPE_EGG 1     /* starts in its egg */

/* ENEMY_WORK.Type of the big worms (em30.c, em33.c): the head, and a work for each body piece that can be hit */
#define EM30_TYPE_SEG 1
#define EM33_TYPE_HEAD 2 /* never read */

/* Routine_1 of a zombie at RT_MOVE */
#define EM10_MV_IDLE 0
#define EM10_MV_WALK 1
#define EM10_MV_CHASE 2
#define EM10_MV_GRAB 3
#define EM10_MV_SHOVED 4      /* grabs the player, who shoves it off (BE_SHOVE) */
#define EM10_MV_DOWN 5        /* falls, lies and gets up */
#define EM10_MV_KILL 6        /* the player is dead: kneels down to eat */
#define EM10_MV_LIE 7         /* lies until its scene ends, then gets up */
#define EM10_MV_EAT 8
#define EM10_MV_PUSHED 9      /* pushed by the player, or by another zombie that is thrown back */
#define EM10_MV_FAST_CHASE 11
#define EM10_MV_TURN 12       /* turns round to the player */
#define EM10_MV_VOMIT 14
#define EM10_MV_ROOM_EVENT 15 /* plays the room's motion Sce_free0, e.g. climbing out of the ground */

/* Routine_1 of a crawling zombie (EM10_TYPE_CRAWL) at RT_MOVE */
#define EM10_CRAWL_MOVE 0
#define EM10_CRAWL_GRAB 1
#define EM10_CRAWL_WAIT 2     /* lies still until the player is near */
#define EM10_CRAWL_IN_PLACE 3 /* crawls in place until its scene ends */

/* EM10_FREE.Etc_flg */
#define EM10_ETC_CUT_IN_HALF 0x1      /* the legs walk on alone */
#define EM10_ETC_DOWN 0x2             /* knocked down, until it is up again */
#define EM10_ETC_FACE_UP 0x4          /* fell on its back */
#define EM10_ETC_PUSHED 0x8           /* pushed (EM10_MV_PUSHED) */
#define EM10_ETC_GET_UP 0x10
#define EM10_ETC_NO_ARM_RIGHT 0x20    /* never set */
#define EM10_ETC_NO_ARM_LEFT 0x40     /* never set */
#define EM10_ETC_HEAD_OFF 0x80        /* throw the head off */
#define EM10_ETC_HEAD_ROLL 0x100      /* the head flies and rolls */
#define EM10_ETC_LYING 0x200          /* on the ground: the head does not turn to the player */
#define EM10_ETC_ROAM 0x400           /* head for Rnd_area; never set */
#define EM10_ETC_DRAIN_DEATH 0x2000   /* always die face down; never set */
#define EM10_ETC_FAST 0x4000          /* chases with the fast walk (mv0d); one zombie in 8 */
#define EM10_ETC_NO_FOOT_PARTS 0x8000 /* em16.c: the model's legs have two parts, not three */

/* ENEMY_WORK.Free of the zombies (em10.c, em16.c). Offsets are from the start of ENEMY_WORK. */
typedef struct EM10_FREE {
  uchar Walk_no;         /* 0x1CC */
  uchar Kahan_r0;        /* 0x1CD */
  ushort Etc_flg;        /* 0x1CE: EM10_ETC_* */
  uchar K_move_no;       /* 0x1D0 */
  uchar K_move_cnt;      /* 0x1D1 */
  uchar K_hokan_flg;     /* 0x1D2 */
  uchar K_timer0;        /* 0x1D3 */
  short K_dir_y;         /* 0x1D4 */
  uchar Dm_r0;           /* 0x1D6 */
  char Dm_cnt;           /* 0x1D7 */
  ulong *pK_kage;        /* 0x1D8 */
  ulong Old_r;           /* 0x1DC */
  ulong Next_r;          /* 0x1E0 */
  uchar Hanare_cnt;      /* 0x1E4 */
  uchar Die_r0;          /* 0x1E5 */
  short Ground;          /* 0x1E6 */
  uchar Mot_dm;          /* 0x1E8 */
  uchar Rnd_area;        /* 0x1E9 */
  ushort A_timer;        /* 0x1EA */
  uchar W_timer;         /* 0x1EC */
  uchar Dam_s;           /* 0x1ED */
  uchar Fire_c;          /* 0x1EE */
  uchar Ude_down;        /* 0x1EF */
  uchar Ude_down_r0;     /* 0x1F0 */
  uchar Ude_flg;         /* 0x1F1 */
  uchar Atk_wait;        /* 0x1F2 */
  uchar Chase_no;        /* 0x1F3: the motion of the chase (mv02), 3-5 */
  short U_pos_x;         /* 0x1F4 */
  short U_pos_y;         /* 0x1F6 */
  short U_pos_z;         /* 0x1F8 */
  uchar unk1FA;          /* 0x1FA */
  uchar Poison_wait;     /* 0x1FB: count-down; no poison spray (mv10) while set */
} EM10_FREE;

#define EM10_FP(pEm) ((EM10_FREE *)(pEm)->Free)

/* ENEMY_WORK.Free of the player. */
typedef struct PL_FREE {
  short Poison_down;     /* 0x1CC: ticks until poison takes 1 life, from 30 (Pl_move) */
} PL_FREE;

#define PL_FP(pEm) ((PL_FREE *)(pEm)->Free)

/* Flips left while a corpse blinks out (Blood_off_ck). */
#define EM10_BLINK_CNT(pEm) ((pEm)->Foot[0].vx)

/* ENEMY_WORK.Free of the graveyard worm (em30.c). Offsets are from the start of ENEMY_WORK. */
typedef struct EM30_FREE {
  uchar pad1CC;
  uchar Sa_step;    /* 0x1CD */
  uchar Mv_alt;     /* 0x1CE */
  uchar Shrink;     /* 0x1CF */
  short Spd;        /* 0x1D0 */
  short Spd_lim;    /* 0x1D2 */
  short Spd_add;    /* 0x1D4 */
  char Shocked;     /* 0x1D6 */
  char Underground; /* 0x1D7 */
  short Hit_cnt;    /* 0x1D8 */
  char At_no_save;  /* 0x1DA */
  char Escape_no2;  /* 0x1DB: 1 or 9 act like Escape_no; always 0 after Init */
  char Burst_flg;   /* 0x1DC: Em30_dust_burst goes with the next Em30_dust_set */
  char Near_cnt;    /* 0x1DD: moves in a row that ended near the player; past 10 it goes to an escape point */
  char Pl_type;     /* 0x1DE: the player's Type at its death */
  uchar Shock_cnt;  /* 0x1DF: countdown of the sparks (Em30_shock_spark) */
  short Swell;      /* 0x1E0 */
  short unk1E2;     /* 0x1E2 */
  char Dust_parts_no; /* 0x1E4: the part going through the ground, 8 before the first */
  char Escape_no;   /* 0x1E5: escape point it heads for: 0 none, 1 west, 9 east */
  short Touch_cnt;  /* 0x1E6: ticks at the player's side; past 60 it dives */
  uchar pad1E8[0x1EC - 0x1E8];
  short Se_timer;   /* 0x1EC */
  short Esp_timer;  /* 0x1EE */
  short Under_cnt;  /* 0x1F0: ticks underground; from 500 on it leaves for an escape point (mv08) */
  short Old_life;   /* 0x1F2 */
  short Fade_cnt;   /* 0x1F4 */
  short Start_life; /* 0x1F6 */
  uchar pad1F8[2];
  ushort Old_l_pl;  /* 0x1FA */
  uchar Lunge_cnt;  /* 0x1FC */
  uchar Old_l_band; /* 0x1FD */
} EM30_FREE;

#define EM30_FP(pEm) ((EM30_FREE *)(pEm)->Free)

/* ENEMY_WORK.Free of the alley worm (em33.c). Offsets are from the start of ENEMY_WORK. */
typedef struct EM33_FREE {
  uchar pad1CC;
  uchar Sa_step;    /* 0x1CD */
  uchar Mv_alt;     /* 0x1CE */
  uchar Shrink;     /* 0x1CF */
  short Spd;        /* 0x1D0 */
  short Spd_lim;    /* 0x1D2 */
  short Spd_add;    /* 0x1D4 */
  char Shocked;     /* 0x1D6 */
  char Underground; /* 0x1D7 */
  short Hit_cnt;    /* 0x1D8 */
  char At_no_save;  /* 0x1DA */
  char Dying;       /* 0x1DB: its life has run out; it backs into the hole to die */
  char Hole_no;     /* 0x1DC: hole by the player: 0 west, 1 east, 2 north, 3 south, 4 none (Em33_hole_pick) */
  char Leave_flg;   /* 0x1DD: mv01: 0 comes out (to mv09), 1 goes in (to mv07); the game only sets 0 */
  char unk1DE;      /* 0x1DE */
  uchar Out_hole;   /* 0x1DF: hole it is out of, 4 underground (Em33_hole_disp_tbl) */
  short Swell;      /* 0x1E0 */
  short unk1E2;     /* 0x1E2 */
  char Old_hole_no; /* 0x1E4: Hole_no at the last pick; it comes out when two picks agree */
  char Break_in;    /* 0x1E5: Em33_hole_dust adds the dust of the wall it broke through */
  uchar pad1E6[0x1EC - 0x1E6];
  short Se_timer;   /* 0x1EC */
  short Esp_timer;  /* 0x1EE: ticks to the next foot effect (mv03) */
  short Dust_cnt;   /* 0x1F0: ticks of Em33_hole_dust left */
  short Old_life;   /* 0x1F2 */
  short Fade_cnt;   /* 0x1F4 */
  short Start_life; /* 0x1F6 */
} EM33_FREE;

#define EM33_FP(pEm) ((EM33_FREE *)(pEm)->Free)

/* The first two Free words of a worm segment work (EM30_TYPE_SEG; em30.c, em33.c). */
typedef struct EM30_SEG_FREE {
  long Parts_no;    /* 0x1CC: index into the head work's pSin_parts_ptr */
  long Head_em_no;  /* 0x1D0: index into G.pEnemy of the head work */
} EM30_SEG_FREE;

#define EM30_SEG_FP(pEm) ((EM30_SEG_FREE *)(pEm)->Free)

/* A hit box for the player check (Pl_dodge_ck). */
typedef struct PL_HIT {
  long *pPos;            /* 0x00 */
  short *pSize;          /* 0x04: x, z offset, x, z half size */
  short Dir;             /* 0x08 */
  uchar Flg;             /* 0x0A */
} PL_HIT;

/* The hit data Blast_at_ck_obj/Blast_at_ck_em test the objects/enemies against. */
typedef struct OM_HIT_DAT {
  uchar Flg;             /* 0x00 */
  uchar No;              /* 0x01 */
  short Top;             /* 0x02 */
  short Bot;             /* 0x04 */
  uchar Dmg2;            /* 0x06 */
  uchar Dmg;             /* 0x07 */
  short W2;              /* 0x08 */
  short D2;              /* 0x0A */
  short Life2;           /* 0x0C */
  short W;               /* 0x0E */
  short D;               /* 0x10 */
  short Life;            /* 0x12 */
} OM_HIT_DAT;

#endif
