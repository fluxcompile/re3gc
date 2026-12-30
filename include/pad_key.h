#ifndef PAD_KEY_H
#define PAD_KEY_H

/* G.Padd / Padd_trg / Padd_rep: pad buttons */
#define PADD_AIM_BOTH 0x1 /* KEY_AIM's and KEY_AIM_OBJ's buttons down together (R and L in type A) */
#define PADD_R_FULL 0x2   /* R pressed all the way in (BUTTON CONFIG type C only) */
#define PADD_L 0x4
#define PADD_R 0x8
#define PADD_Z 0x10
#define PADD_A 0x20
#define PADD_B 0x40
#define PADD_X 0x80
#define PADD_Y 0x100
#define PADD_START 0x800
#define PADD_UP 0x1000
#define PADD_RIGHT 0x2000
#define PADD_DOWN 0x4000
#define PADD_LEFT 0x8000

/* G.Key / Key_trg / Key_old: actions (BUTTON CONFIG A / B / C) */
#define KEY_FORWARD 0x1       /* up / up / R */
#define KEY_TURN_RIGHT 0x2    /* right */
#define KEY_BACK 0x4          /* down */
#define KEY_TURN_LEFT 0x8     /* left */
#define KEY_AIM_UP 0x10       /* up; the menus' up */
#define KEY_AIM_DOWN 0x20     /* down; the menus' down */
#define KEY_FIRE 0x40         /* A */
#define KEY_ACTION 0x80       /* A */
#define KEY_AIM 0x100         /* R / R / L */
#define KEY_RUN 0x200         /* B / B / R all the way in */
#define KEY_AIM_OBJ 0x400     /* L / Z / Z: aim, first at the nearest object in sight */
#define KEY_NEXT_TARGET 0x800 /* R+L / L / L+Z: with AIM AUTO, aim at the next enemy */
#define KEY_CONFIRM 0x1000    /* A */
#define KEY_CANCEL 0x2000     /* B */
#define KEY_MAP 0x4000        /* Z / X / Y */
#define KEY_STATUS 0x8000     /* Y / Y / X */

#endif
