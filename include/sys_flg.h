#ifndef SYS_FLG_H
#define SYS_FLG_H

/* G.System_flg bits */
#define SYS_TGS 0x10             /* started from the SELECT A SCENE title (titletgs.dat); the room scripts test it */
#define SYS_RESTART 0x20         /* RESTART in the load menu: a new game that keeps the records */
#define SYS_DIE_DEMO 0x40        /* the death scene was started */
#define SYS_MERCENARIES 0x80     /* the mini-game: title shows GAME START / RESULT / OPTION / EXIT */
#define SYS_EASY 0x100           /* EASY MODE in the difficulty menu (HARD MODE clears it) */
#define SYS_TIME_UP 0x200        /* the countdown ran out: the player dies */
#define SYS_LIVE_HOLD 0x400      /* the game is drawn but held still: a live selection opens or closes */
#define SYS_EM_KILL 0x800        /* an enemy's kill move ended the player: diedemo plays its death */
#define SYS_NEW_GAME 0x1000      /* a new game, not a loaded one */
#define SYS_EVENT_PROG 0x2000    /* start the event program the area names (G.pAot_dat2) */
#define SYS_ENDING 0x4000        /* the game was finished: the ending, then its save */
#define SYS_MOVIE_DRAW 0x8000    /* the movie has the screen */
#define SYS_MOVIE 0x10000        /* a movie is playing */
#define SYS_PL_DEAD 0x20000      /* the player died: start the death scene */
#define SYS_CARD_LOAD 0x40000    /* the memory card screen is for loading, not saving */
#define SYS_SAVE 0x80000         /* open the save screen (typewriter) */
#define SYS_CONFIG 0x100000      /* open the option screen (START) */
#define SYS_RESET 0x200000       /* go back to the title */
#define SYS_DOOR_DEMO 0x400000   /* the door scene; the game's "DOOR_DEMO %x" print shows this bit */
#define SYS_DOOR_FADE 0x800000   /* the screen fades before the door scene */
#define SYS_ROOM_CHG 0x1000000   /* the room is loading, or a full-screen menu is up */
#define SYS_GAME 0x8000000       /* in a room; cleared to leave the game loop */
#define SYS_DEMO 0x10000000      /* the attract demo: the pad data comes from its file */
#define SYS_LOGO 0x20000000      /* show the Capcom logo: at boot, not after a reset */
#define SYS_DIE_SPR 0x80000000   /* the death scene: the room's sprites are not drawn */
#define SYS_MERCENARIES_NO 0x18  /* SYS_MERCENARIES as a Flg_ck number */
#define SYS_EASY_NO 0x17         /* SYS_EASY as a Flg_ck number */

/* G.Status_flg bits */
#define STAT_QUAKE2 0x2             /* the screen shakes (Shake_set(2)) */
#define STAT_QUAKE1 0x4             /* the screen shakes (Shake_set(1)); wins over STAT_QUAKE2 */
#define STAT_EVENT 0x8              /* a scripted event runs: the status screen and the map cannot be opened */
#define STAT_PUSHING 0x10           /* the player pushes an object: walking forward turns into the push */
#define STAT_XA_PLAY 0x20           /* a voice line is playing */
#define STAT_PL_BUSY 0x40           /* the player aims or is held: a cut change waits until it clears */
#define STAT_CUT_LOCK 0x80          /* the camera stays on its cut when the player walks into another */
#define STAT_STATUS_LOCK 0x100      /* the status screen and the map cannot be opened */
#define STAT_STATUS_SCREEN 0x200    /* open the status screen (Y and Z, item pick-ups, the item box) */
#define STAT_DOOR_LOAD 0x800        /* the door's sounds are being loaded */
#define STAT_RAIN 0x1000            /* it rains (Rain_set) */
#define STAT_DROP_ITEM 0x2000       /* Nemesis has an item: he drops it when he dies */
#define STAT_BG_SCROLL 0x4000       /* the background is two screens high (room 303, cut 12) */
#define STAT_NO_HEAD_BOMB 0x8000    /* Nemesis is in the room: zombies' and dogs' heads do not blow off */
#define STAT_CUT_CHANGED 0x400000   /* the camera cut changed this frame */
#define STAT_ACTION_TRG 0x800000    /* the action button was pressed this frame: areas that need it are checked */
#define STAT_RADAR 0x2000000        /* the radar receiver's panel is shown, in place of the timer */
#define STAT_TIMER 0x4000000        /* the countdown runs: Time_limit is drawn and counted down, below 0 time is up */
#define STAT_CARLOS 0x8000000       /* the player was changed to Carlos (cleared for Jill); never read */
#define STAT_LIVE_SELECT 0x10000000 /* a live selection (a timed choice) is on screen */
#define STAT_EM_MOT_BUF 0x20000000  /* the next event model puts its motion in Free_work_buf, not in room memory */
#define STAT_TUISEKI 0x40000000     /* Nemesis follows the player: Set_door saves his life, Type, Free (Tuiseki_save) */
#define STAT_SUB_PLAYER 0x80000000  /* the partner (G.pEnemy[1], the spl work) is active and fights beside the player */
#define STAT_KEEP 0xffff0000        /* the bits that last from room to room */
#define STAT_TIMER_NO 5             /* STAT_TIMER as a Flg_ck number */
#define STAT_QUAKE1_NO 0x1D         /* STAT_QUAKE1 as a Flg_off number */
#define STAT_QUAKE2_NO 0x1E         /* STAT_QUAKE2 as a Flg_off number */

/* G.Stop_flg bits: what is held still */
#define STOP_PAD 0x1000000     /* the pad: only confirm and cancel get through */
#define STOP_SCE 0x2000000     /* the event scripts */
#define STOP_OM 0x8000000      /* the room's objects */
#define STOP_ESP 0x10000000    /* the effects */
#define STOP_ENEMY 0x20000000
#define STOP_PARTNER 0x40000000
#define STOP_PLAYER 0x80000000
#define STOP_MOVE 0xfc000000   /* all but the pad and the scripts */
#define STOP_ALL 0xff000000    /* everything: doors, messages, the status screen */

/* G.Bonus_flg bits (Flg_ck numbers). Jill_sel gives the costumes in this order, and each opens one fitting room;
   the Boutique (room 10F) sets up the rooms for 2, 3, 4, 5, then 1. */
#define BONUS_COSTUME1 0
#define BONUS_COSTUME2 1
#define BONUS_COSTUME3 2
#define BONUS_COSTUME4 3
#define BONUS_COSTUME5 4
#define BONUS_EXTRA_GAME 5       /* "YOU CAN PLAY THE EXTRA GAME" was shown: a loaded game offers THE MERCENARIES */
#define BONUS_ROCKET_LAUNCHER 6  /* bought in the results shop: in the item box with infinite ammo */
#define BONUS_GATLING_GUN 7      /* bought in the results shop: in the item box with infinite ammo */
#define BONUS_ASSAULT_RIFLE 8    /* bought in the results shop: in the item box with infinite ammo */
#define BONUS_INF_AMMO 9         /* bought in the results shop: weapons got or made have infinite ammo */
#define BONUS_BOUTIQUE_KEY 10    /* Jill_sel gave the Boutique Key: it is in the item box */
#define BONUS_EASY 0x1F          /* the game was started in EASY MODE (the save list says EASY) */
#define BONUS_BIT(n) (0x80000000 >> (n)) /* mask of a BONUS_* number */
#define BONUS_COSTUMES 0xF8000000        /* all five costumes */
#define BONUS_SHOP 0x03C00000            /* all four things the results shop sells */

/* G.Room_player_flg bits: what the player did this frame, for the enemies */
#define ROOM_PL_SHOT 0x1
#define ROOM_PL_WALK 0x2         /* a footstep */
#define ROOM_PL_RUN 0x4          /* a running footstep */
#define ROOM_PL_AIM 0x8          /* a weapon was raised */
#define ROOM_PL_AIM_GUN 0x10     /* set with ROOM_PL_AIM, for the knife too */

/* G.Room_enemy_flg bits: what the enemies of the room tell each other and the partner */
#define ROOM_EM10_HANARE 0x1      /* a zombie was just shaken off: the next grab is shorter */
#define ROOM_EM30_SEG_SHOCK 0x1   /* the worm took the shock in a body segment; the head clears it */
#define ROOM_EM34_AIM 0x1         /* Nemesis brings his launcher up to aim */
#define ROOM_EM34_SHOT 0x2        /* Nemesis fires a rocket */
#define ROOM_EM34_TARGET_SUB 0x4  /* Nemesis is after the partner; never read */

/* G.Scenario_flg bits (Flg_ck numbers) */
#define SCE_CHASE_20F 2  /* Nemesis chased the player from 20F (SND.c "20f chaser event") */
#define SCE_CHASE_211 0xD /* Nemesis chased the player from 211, when that came before 20F */

/* PL->Id: 0-7 Jill (costumes), 8 Carlos, 9 and 10 Mercenaries only */
#define PL_JILL 0
#define PL_JILL_HUJ 2
#define PL_JILL_STA 3
#define PL_JILL_WSU 4
#define PL_JILL_MPO 5
#define PL_JILL_REJ 6
#define PL_CARLOS 8
#define PL_MIKHAIL 9
#define PL_NICHOLAI 10

#endif
