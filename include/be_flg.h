#ifndef BE_FLG_H
#define BE_FLG_H

/* Be_flg bits (ENEMY_WORK, OM_WORK) */
#define BE_ACTIVE 0x1           /* in use: moved, lit and drawn each frame; cleared, the work stops and vanishes */
#define BE_VANISHED 0x2         /* a dead zombie that has flickered away (blood off) */
#define BE_COAT 0x8             /* has a freeze, acid or spark coat, until it has faded */
#define BE_NO_DRAW 0x10         /* not drawn, no shadow, and other works' collisions skip it */
#define BE_NO_SHADOW 0x20       /* no shadow under it */
#define BE_ALWAYS_DRAW 0x40     /* drawn even when its position is outside the camera cut's area */
#define BE_LIGHT_NO 0x80        /* lit by light set Light_no, not by its place */
#define BE_PUSHABLE 0x100       /* an object the player can push */
#define BE_OM_PASS 0x200        /* an object that does not stop works with BE_NO_PUSH */
#define BE_NO_GROUND 0x400      /* its height is not set to the floor's */
#define BE_GRAB 0x800           /* set on both sides of a grab or bite: the two do not push each other apart */
#define BE_NO_OMA 0x1000        /* no collision with objects; on an object, with any work */
#define BE_NO_SCA 0x2000        /* no collision with the room's collision blocks (walls) */
#define BE_NO_OBA 0x4000        /* no collision with other works */
#define BE_NO_PUSH 0x8000       /* other works do not push it */
#define BE_SWAY 0x40000         /* the body leans further each frame, up to Sway_max (Sway_move) */
#define BE_SWAY_RETURN 0x80000  /* the lean of BE_SWAY goes back to 0, then this is cleared (Sway_return) */
#define BE_SCALE 0x100000       /* the body is stretched in y by Size_y (0x1000 = 1) */
#define BE_PARTS_SCALE 0x200000 /* skinned parts with PBE_SCALE are stretched too */
#define BE_BLOOD(n) ((n) << 22) /* which blood effect a hit on it makes, 0 to 3 */
#define BE_BLOOD_MASK 0xC00000
#define BE_LIMB 0x2000000       /* Limb_move posed the legs this frame (aiming): Limb_trans places the feet */
#define BE_HOKAN 0x4000000      /* J_hokan_set has run for it this frame */
#define BE_FRAME_MASK 0xF000000 /* the bits of one frame, cleared after drawing */
#define BE_SHOVE 0x10000000     /* the player: a zombie that grabs now is shoved away */
#define BE_DODGE_AIM 0x20000000 /* the player: aiming straight after a dodge; Nemesis answers with a punch */
#define BE_DODGE 0x80000000     /* the player: inside an attack's area, so aiming now dodges (Pl_dodge_ck) */
#define BE_OM_NO_SET 0x80000000 /* object models: the scenario keeps this slot from being set up */

/* PARTS_W.Be_flg */
#define PBE_ACTIVE 0x1     /* the part is placed and drawn */
#define PBE_KEEP_WORKM 0x2 /* Workm is not made from the parent part */
#define PBE_SCALE 0x4      /* stretched by Size_x/y/z; a skinned part needs BE_PARTS_SCALE as well */
#define PBE_DOWN 0x8       /* came off and falls to the floor (Parts_down) */
#define PBE_KEEP_M 0x10    /* the motion does not write the part's rotation to M */
#define PBE_CUT_CK 0x20    /* checked against the camera cut's area on its own, not with the body */

#endif
