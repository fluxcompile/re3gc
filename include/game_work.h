#ifndef GAME_WORK_H
#define GAME_WORK_H

#include "types.h"
#include "om_work.h"

struct ENEMY_WORK;

/* Enemy file in memory (em_set.c). */
typedef struct EM_BIN_INFO {
  ushort Id;                               /* 0x0 */
  ushort Use;                              /* 0x2 */
} EM_BIN_INFO;

struct ROOM;
struct ROOM_CCUT;
struct IN_DOOR_WORK;
struct ITEM_LIST;
struct SCE_AOT;

/* A 0x34-byte block of the light zone table at G.pFree_work (gearbox.c, musicbox.c). */
typedef struct LZ_BLOCK {
  uchar pad0[0x34];
} LZ_BLOCK;

/* An item dropped by an enemy (Em_drop_item). */
typedef struct DROP_REC {
  uchar Flg;                               /* 0x0 */
  uchar Item_id;                           /* 0x1 */
  ushort pad2;                             /* 0x2 */
  ushort Room;                             /* 0x4, (Stage_no + 1) << 8 | Room_no */
  short Pos[3];                            /* 0x6 */
} DROP_REC;

/* The game work area G. */
typedef struct GAME_WORK {
  uchar Ot0[2][0x20];                      /* 0x0, one block per frame buffer (mojidisp.c) */
  ulong *pOt0;                             /* 0x40 */
  union {                                  /* 0x44 */
    uchar Light_buf[2][0x1000];
    ulong Ot1[2][0x400];
  };
  union {                                  /* 0x2044 */
    ulong *pOt;
    void *pLight_def;
  };
  uchar Ot2[0x40];                         /* 0x2048, 0x20 bytes per frame buffer (Cbuf_id) */
  ulong *pOt2;                             /* 0x2088 */
  LZ_BLOCK *pLz;                           /* 0x208C */
  void *pLight[2][4];                      /* 0x2090 */
  uchar Padd_data[2][0x24];                /* 0x20B0, the two pads' raw reads */
  ushort Padd;                             /* 0x20F8 */
  uchar pad20FA[0x2];
  ushort Padd_trg;                         /* 0x20FC */
  uchar pad20FE[0x2];
  ushort Padd_rep;                         /* 0x2100 */
  uchar pad2102[0x2];
  ulong Key;                               /* 0x2104 */
  ulong Key_trg;                           /* 0x2108 */
  ulong Key_old;                           /* 0x210C */
  uchar Cbuf_id;                           /* 0x2110 */
  uchar unk2111;                           /* 0x2111 */
  uchar pad2112[0x1];
  uchar unk2113;                           /* 0x2113 */
  uchar unk2114;                           /* 0x2114 */
  uchar Byte_2115;                         /* 0x2115 */
  uchar Bonus_disp;                        /* 0x2116 */
  uchar pad2117[0x1];
  ushort Time_bonus;                       /* 0x2118 */
  ushort Score;                            /* 0x211A */
  uchar pad211C[0x4];
  ulong System_flg;                        /* 0x2120 */
  ushort *p2124;                           /* 0x2124, first cut of each room (stage1.c) */
  ulong *p2128;                            /* 0x2128, cut file offsets */
  ulong *p212c;                            /* 0x212C, cut file sizes */
  uchar *p2130;                            /* 0x2130 */
  uchar pad2134[0x4];
  struct ROOM *pRoom;                      /* 0x2138, see room.h */
  void *pRoom_data;                        /* 0x213C */
  uchar *pFree_work;                       /* 0x2140, a LZ_BLOCK table in gearbox.c, musicbox.c */
  struct ENEMY_WORK *pEm;                  /* 0x2144 */
  void *Cccut;                             /* 0x2148 */
  struct ROOM_CCUT *pCcut;                 /* 0x214C */
  ulong pOld_tim;                          /* 0x2150 */
  ulong pOld_tmd;                          /* 0x2154 */
  struct IN_DOOR_WORK *pSce_aot_on;        /* 0x2158 */
  struct SCE_AOT *Sce_aot[0x20];           /* 0x215C */
  void *pAot_data;                         /* 0x21DC */
  uchar *pAot_dat2;                        /* 0x21E0, the data of the event area in use */
  ulong Vsync_21e4;                        /* 0x21E4 */
  short (*pXa_sector)[3];                  /* 0x21E8 */
  char **pXa_name;                         /* 0x21EC */
  void (*pPldamage_Em[64])();              /* 0x21F0 */
  void (*pPldie_Em[64])();                 /* 0x22F0 */
  short *pSca_hit_data[0x20];              /* 0x23F0, rectangles in em22.c; sca.c reads it as a SCA_DATA list */
  ulong Stop_flg;                          /* 0x2470 */
  ulong unk2474;                           /* 0x2474 */
  ulong Zone_num;                          /* 0x2478 */
  ulong Use_flg[4];                        /* 0x247C */
  uchar Ctpage;                            /* 0x248C, often set with Cclut as one halfword */
  uchar Cclut;                             /* 0x248D */
  uchar Next_cut_no;                       /* 0x248E */
  uchar Em_cnt;                            /* 0x248F */
  uchar Rumble_stop;                       /* 0x2490 */
  uchar Save_cursor;                       /* 0x2491 */
  uchar pad2492[0x2];
  uchar Player[0x2664 - 0x2494];           /* 0x2494, an ENEMY_WORK cut off after Free[4] (PL); Free[0] is a short poison timer */
  struct ENEMY_WORK *pEnemy[42];           /* 0x2664, [0] the player, [1] the partner */
  struct ENEMY_WORK **pEnemy_end;          /* 0x270C */
  uchar Em_default[0x1FC];                 /* 0x2710, an empty ENEMY_WORK: Set_room points unused pEnemy slots at it */
  uchar Kage_sub[5][0x1C];                 /* 0x290C, [0][0xE] bit 0 = no player shadow */
  uchar Kage_work[0x1450];                 /* 0x2998, em_sub.c's KAGE_WORK array starts here */
  void (*Em_move_tbl[0x70])(struct ENEMY_WORK *); /* 0x3DE8 */
  void (*Em_ov_mtbl[2][0x70])(struct ENEMY_WORK *); /* 0x3FA8 */
  EM_BIN_INFO Em_bin_info[2];              /* 0x4328 */
  OM_WORK Ob_model[32];                    /* 0x4330 */
  OM_WORK *pObj_work_end;                  /* 0x75B0 */
  ushort *pOm_flg[(0x75DC - 0x75B4) / 4]; /* 0x75B4 */
  ulong Room_player_flg_l;                 /* 0x75DC, sce0.c */
  uchar nSce_aot;                          /* 0x75E0 */
  char Def_aot_set;                        /* 0x75E1 */
  uchar Front_func_rtn;                    /* 0x75E2 */
  uchar Back_func_rtn;                     /* 0x75E3 */
  void (*Front_func)(void);                /* 0x75E4 */
  void (*Back_func)(void);                 /* 0x75E8 */
  ushort Wind_dir;                         /* 0x75EC */
  ushort Wind_pow;                         /* 0x75EE */
  ushort Room_player_flg;                  /* 0x75F0 */
  ushort Room_enemy_flg;                   /* 0x75F2 */
  uchar Up_event_no;                       /* 0x75F4 */
  uchar Up_eve_rtn;                        /* 0x75F5 */
  uchar Up_key_rtn;                        /* 0x75F6 */
  uchar Up_wnd_rtn;                        /* 0x75F7 */
  uchar Card_head[0x200];                  /* 0x75F8, the saved part of G runs from here to 0x7F00 */
  ulong Game_time;                         /* 0x77F8 */
  ulong Status_flg;                        /* 0x77FC */
  ulong Bonus_flg;                         /* 0x7800: BONUS_* (sys_flg.h), kept in the record too */
  short Pl_dir;                            /* 0x7804, mem_card.c save copies */
  short Pl_pos_x;                          /* 0x7806 */
  short Pl_pos_y;                          /* 0x7808 */
  short Pl_pos_z;                          /* 0x780A */
  short Pl_life;                           /* 0x780C */
  ushort Clear_cnt;                        /* 0x780E */
  uchar Save_cnt;                          /* 0x7810 */
  uchar Pl_id;                             /* 0x7811 */
  uchar Pl_poison;                         /* 0x7812 */
  uchar Save_area;                         /* 0x7813, the typewriter's area; indexes Card_room_name */
  uchar Key_idx;                           /* 0x7814 */
  uchar Ctrl_flg;                          /* 0x7815, Main.Ctrl_flg saved */
  short F_atari;                           /* 0x7816, the first scenario variable (sce1.c SCE_VAR) */
  short U_atari;                           /* 0x7818 */
  short Use_id;                            /* 0x781A */
  short Get_id;                            /* 0x781C */
  short Sce_work[8];                       /* 0x781E, script variables 4 to 11; gearbox.c puts its answer in [0] */
  short DSce_work[4];                      /* 0x782E */
  short Sce_tmp_work[8];                   /* 0x7836 */
  short Stage_no;                          /* 0x7846 */
  short Room_no;                           /* 0x7848 */
  short Cut_no;                            /* 0x784A */
  short Room_no_old;                       /* 0x784C */
  short Cut_no_old;                        /* 0x784E */
  short Select;                            /* 0x7850 */
  short Sce_random;                        /* 0x7852 */
  short Hit_room;                          /* 0x7854 */
  short Change_player;                     /* 0x7856 */
  ushort Partner_status_flg;               /* 0x7858, the partner's Status_flg (Spl_Init) */
  short Partner_life;                      /* 0x785A */
  ushort Tuiseki_type;                     /* 0x785C, Nemesis (Id 0x34-0x36) kept through doors: Type & 1 */
  short Tuiseki_life;                      /* 0x785E */
  short Scr_ofs;                           /* 0x7860 */
  short Elapsed_sec;                       /* 0x7862 */
  ushort Tuiseki_no;                       /* 0x7864, which chase by Nemesis is on (1 to 10), 0 none */
  ushort Dodge_cnt;                        /* 0x7866 */
  short Time_limit;                        /* 0x7868 */
  short Room_chk_st;                       /* 0x786A */
  short Pl_id_bak;                         /* 0x786C, the story player's Id while a Mercenaries one is played */
  uchar pad786E[0x2];
  ulong Scenario_flg[8];                   /* 0x7870 */
  ulong Room_flg[2];                       /* 0x7890 */
  ulong Enemy_flg[8];                      /* 0x7898 */
  ulong Enemy_flg2[8];                     /* 0x78B8 */
  ulong Item_flg[8];                       /* 0x78D8: one bit per scene item taken */
  ulong Item_flg2[8];                      /* 0x78F8: as Item_flg, in the stages that use it */
  ulong Item_c_flg[1];                     /* 0x7918: items CHECKed (bit Item_data_tbl[id][2]): alternate names */
  long Psp_flg[32];                        /* 0x791C */
  ulong Key_flg[1];                        /* 0x799C */
  uchar pad79A0[0x4];
  ulong Sca_flg[1];                        /* 0x79A4 */
  uchar pad79A8[0x4];
  ulong Map_flg[18];                       /* 0x79AC, st_map.c: two words per map */
  ulong Map_i_flg[1];                      /* 0x79F4: one bit per map item taken */
  ulong Map_o_flg[1];                      /* 0x79F8: one bit per map, set with its rooms' Map_flg */
  ulong File_flg[1];                       /* 0x79FC: one bit per file taken (the FILE page) */
  ulong File_cnt;                          /* 0x7A00, files taken in St_file_id_tbl order */
  uchar Item_list[2][0x140];               /* 0x7A04, pItem points at one */
  struct ITEM_LIST *pItem;                 /* 0x7C84, see st_work.h */
  long Item_list_no;                       /* 0x7C88, index into Item_list */
  ushort Bgm_tbl[(0x7D94 - 0x7C8C) / 2];   /* 0x7C8C, a debug print in sce1.c calls it Bgm_tbl */
  uchar Se_vol;                            /* 0x7D94, Snd's settings, copied in before a save */
  uchar Bgm_vol;                           /* 0x7D95 */
  uchar Mono;                              /* 0x7D96 */
  uchar pad7D97;
  ulong Tuiseki_free[12];                  /* 0x7D98, Nemesis's Free work, kept with Tuiseki_life */
  DROP_REC Drop_rec[8];                    /* 0x7DC8 */
  ulong nDrop_rec;                         /* 0x7E28 */
  ushort Room_hist[8];                     /* 0x7E2C */
  uchar pad7E3C[0x20];
  ulong Rnd_flg[8];                        /* 0x7E5C: set once a room has rolled for what varies in it */
  ulong Rnd_flg2[8];                       /* 0x7E7C: what it rolled; from 0x50 on, the chase events used up */
  ulong Cure_cnt;                          /* 0x7E9C */
  ulong Best_time[3];                      /* 0x7EA0 */
  uchar Best_grade[3];                     /* 0x7EAC */
  uchar pad7EAF[0x1];
  ulong Best_reward[3];                    /* 0x7EB0 */
  ulong Total_money;                       /* 0x7EBC */
  ulong Life_bonus_flg;                    /* 0x7EC0 */
  long Rdt_a_flg;                          /* 0x7EC4 */
  uchar pad7EC8[0x4];
  long Jill_costume;                       /* 0x7ECC */
  uchar Option_flg;                        /* 0x7ED0, see Video_bright_set */
  uchar pad7ED1[0x3B];
} GAME_WORK;

extern GAME_WORK G;

/* Game state kept over a memory card save: mem_card.c fills it, sub.c's Record_card_save puts it back. */
typedef struct CARD_SAVE {
  short Pl_dir;                            /* 0x0, PL->Cdir_y */
  short Pl_pos_x;                          /* 0x2 */
  short Pl_pos_y;                          /* 0x4 */
  short Pl_pos_z;                          /* 0x6 */
  short Pl_life;                           /* 0x8 */
  uchar Pl_id;                             /* 0xA */
  uchar Pl_poison;                         /* 0xB, the poison timer (PL_FREE.Poison_down) | 0x80 when poisoned */
  uchar Card_head[0x908];                  /* 0xC, G.Card_head on */
  uchar pad914[4];
} CARD_SAVE;

extern CARD_SAVE Card_save;

#endif
