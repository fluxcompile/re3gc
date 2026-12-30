#include "types.h"
#include "snd_work.h"
#include "main_work.h"
#include "system.h"
#include "byteorder.h"
#include "debug_print.h"
#include "game_work.h"
#include "em_work.h"
#include "room.h"
#include "sce.h"
#include "game_data.h"
#include "moji_work.h"
#include "pad.h"
#include "sys_flg.h"
#include "heap.h"
#include "sub.h"
#include "tera.h"
#include "sound.h"
#include "misc_bgm.h"
#include "shi_han.h"
#include "monitor.h"
#include "snd_sub.h"
#include "d_put.h"
#include "msl_func.h"
#include "mojidisp.h"
#include "tmd.h"
#include "gxt.h"
#include "SND.h"
#include "sys.h"
#include "sub_bgm.h"
#include "os_func.h"
#include "moji.h"
#include "movie.h"
#include "sce0.h"
#include "trans.h"
#include "rain.h"
#include "psp.h"
#include "hsd_func.h"
#include "movie_sub_HVQM.h"
#include "xa.h"
#include "lzsh5.h"
#include "libgte.h"
#include "gearbox.h"

/* One of the two draw buffers in the main work. */

#define INIT_BUF (Free_work_buf + 0xBE100)
#define BG_BUF (WORK_TOP - 0x60000)
#define BG_BUF2 ((uchar *)((ulong)(WORK_TOP - 0x70000 + 0x4000) + 0x49EC))
#define SLD_NAME ((uchar *)"Bio19/Data_a/Bss/R???.sld")

void Game_state_clr(void);
void Init_main(void);
void Curtain_draw(void);
void Fade_draw(void);
VCUT *Ccut_serach(ulong Cut);
void Cut_change(ulong Cut);
void Fade_off(ulong No);

void Live_select_nega(void);
void Init_system(void);
void Front_draw(void);
void Main_Soft_reset(void);
void Pause_draw(void);
void Bg_set_mode(ulong Mode, ulong Rgb);
void Fade_set(ulong No, ulong Hrate, ulong Mode, ulong Abr, ulong Rgb0, ulong Rgb1, ulong Time);

void Fade_rect_set(ulong No, short *pRect);
long Fade_status(ulong No);
void Door_fade(void);
ulong Cut_check(ulong Flg);
void fn_800C1190(void);
void Camera_fov_set(long, ushort);
struct GC_MISC_TASK *Camera_ortho_task_set(void);
struct GC_MISC_TASK *Camera_persp_task_set(long);
void Camera_pos_set(long, long *, long *);
extern char Bg_draw_task[];
extern char Dbg_menu_init_task[];
extern char Efb_draw_task[];
extern char Floor_draw_task[];
extern char Model_draw_late_task[];
extern char Model_draw_task[];
ulong Random[2] = {0xD2706CA4, 0};

uchar *Bg_tex_buf;
long lbl_805D92D4;
uchar *Load_buf; /* files on their way to a texture or sound memory */
long R3030c0_tex_flg;
long Trans_sleep_counter;

MAIN_WORK Main;
GAME_WORK G;
uchar Free_work_buf[0x3B2D0];
MATRIX Gxm_bomb_mtx;
/* Sce_jmp_tbl is copied here before the scripts run. */
ulong (*Sce_jmp_work[0x100])(SCE_TASK *pSce);
uchar Bgm_main_buf[0x28C00];
uchar Bgm_sub_buf[0x5800];
uchar lbl_802F1080[0x134960];
uchar lbl_802890B0[0x67FD0];

void Bio3_main(void);
void Swap_Cbuff(void);
void Bg_draw(void);

char Dbg_disp_name[10][12] = {
    "NO_DISP", "COMMON", "COMMON2", "SAKATA", "AKIZUKI",
    "KARATSUMA", "OKAMOTO", "MOTOZUKA", "YAMANOUCHI", "SHIMAMORI",
};
static char rcsid[] = "$Id: main.c,v 1.3 2002/11/01 07:42:38 kawachi Exp $";
MATRIX GsIDMATRIX = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};

void Bio3_main(void) {
  GAME_WORK *pG;
  ulong i;
  MAIN_WORK *pMain;

  DPRINTF("---------------Trans_sleep_counter %d\n", Trans_sleep_counter);
  Load_buf = Sys_heap_alloc(&Sys_heap, 0xA2800);
  Bg_tex_buf = Sys_heap_alloc(&Sys_heap, 0x96000);
  Snd_vb_buf = Load_buf;
  Init_system();
  pMain = &Main;
  pG = &G;
  Sys_work.Routine = Sys_work.Main_sel = 0;
  Sys_work.Exit_code = 0;
  Disp_work.Ofs_x = 7;
  Disp_work.Ofs_y = -2;
  Gxt_init(0);
  D_put_init(0x40, 0);
  Tera_init();
  Tera_prepass_set(-2);
  Sys_work.Frame_wait = 2;
  Sys_debug_init(0);
  Sys_vi_start();
  Sys_reset_func_set((void (*)(long))Main_Soft_reset);
  VIWaitForRetrace();
  DPRINTF("[ BIO3 Main ] Start.\n");
  while (1) {
    Sys_render(1);
    if (Sys_work.Shake_flg) {
      Disp_work.Ofs_x = 7;
      Disp_work.Ofs_y = -2;
      D_put_cam_ofs_all(Disp_work.Ofs_x - 2, Disp_work.Ofs_y - 2, Disp_work.Ofs_x,
                        Disp_work.Ofs_y);
      Sys_work.Shake_flg = 0;
    }
    Sys_work.Frame_rest = 0;
    Sys_frame_wait(pMain->Vloop);
    Sys_soft_reset_ck();
    Dvd_err_loop();
    if (Trans_sleep_counter) {
      Trans_sleep_counter--;
      if (Trans_sleep_counter < 0) {
        Trans_sleep_counter = 0;
      }
    }
    Tera_prepass_set(-1);
    pG->pOt0 = (ulong *)pG->Ot0[pG->Cbuf_id];
    pG->pOt = pG->Ot1[pG->Cbuf_id];
    pG->pOt2 = (ulong *)(pG->Ot2 + pG->Cbuf_id * 0x20);
    pMain->pDb = &pMain->Db[pG->Cbuf_id];
    if (pG->Zone_num) {
      i = 0;
      do {
        i++;
      } while (i < pG->Zone_num);
    }
    Moji_mode_init();
    if (pG->Padd_data[0][0]) {
      pG->Padd_data[0][2] = pG->Padd_data[0][3] = 0xFF;
      pG->Padd_data[1][2] = pG->Padd_data[1][3] = 0xFF;
    }
    if (pG->Padd_data[1][0]) {
      pG->Padd_data[1][2] = pG->Padd_data[1][3] = 0xFF;
    }
    Pad_set();
    if (G.System_flg & SYS_RESET) {
      DPRINTF("pad out\n");
      Main_Soft_reset();
      Trans_sleep_counter = 2;
      continue;
    }
    if ((G.System_flg & SYS_GAME) && Main.Bg_chg_flg == 0 && Game.Doordemo_flg == 0 &&
        Game.Status_on == 0 && Cd.Rtn == 0 && Cd.Cd_rtn_no == 0 &&
        !(G.Stop_flg & STOP_PAD) &&
        !(G.System_flg & (SYS_DIE_DEMO | SYS_TIME_UP | SYS_ENDING | SYS_MOVIE | SYS_SAVE | SYS_CONFIG |
                          SYS_DOOR_DEMO | SYS_DEMO)) &&
        !(G.Status_flg & (STAT_EVENT | STAT_STATUS_SCREEN | STAT_CUT_CHANGED)) &&
        Main.Padoff_stop_flg == 0 && Pad_status[0].Err < 0) {
      Main.Padoff_stop_flg = 0x10;
      Snd_bgm_pause(0);
      Snd_bgm_pause(1);
      Snd_bgm_pause(2);
      SndAllKeyOffSE();
      Rumble_clear();
    }
    if (Main.Padoff_stop_flg == 0x10) {
      Main.Padoff_stop_flg = 1;
    } else if (Main.Padoff_stop_flg) {
      Pause_draw();
      if (Pad_status[0].Err >= 0) {
        Main.Padoff_stop_flg = 0;
        DPRINTF("pause flag : %x\n", Snd.Pause_flg);
        Snd_bgm_restart(0);
        Snd_bgm_restart(1);
        Snd_bgm_restart(2);
      }
    }
    Scheduler();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    pMain->Status_flg_old = pG->Status_flg;
    pG->Status_flg &= ~(STAT_CUT_CHANGED | STAT_ACTION_TRG);
    if (G.System_flg & SYS_DOOR_FADE) {
      Door_fade();
      continue;
    }
    Snd_se_call();
    Cd_system_control();
    Front_draw();
    Swap_Cbuff();
    Rnd();
  }
}

void Swap_Cbuff(void) {
  MAIN_WORK *pMain;
  GAME_WORK *pG;
  long Mode;

  pMain = &Main;
  pG = &G;
  if (Live_select[0]) {
    Live_select_nega();
  }
  if (pMain->pDb->Disp_y == 0) {
    Mode = 0;
  } else {
    Mode = 1;
  }
  pG->unk2111 = Mode;
  if (!(G.Status_flg & STAT_PL_BUSY) && pG->Cut_no != pG->Next_cut_no) {
    pMain->Bg_chg_flg = 1;
  }
  if (G.System_flg & SYS_MOVIE) {
    Movie_main();
  }
  if (pMain->Bg_mode == 2) {
    if (pMain->Bg_chg_flg) {
      Bg_draw();
      G.Status_flg |= STAT_CUT_CHANGED;
    } else {
      GXT_RECT Rect = {0, 0, 320, 240};

      Sys_work.Draw_flg |= 0x200;
    }
  }
  pMain->Bg_mode == 1;
  pMain->Bg_chg_flg = 0;
  pG->Cbuf_id ^= 1;
}

void Live_select_nega(void) {
  Main.Vloop = 4;
  if (!(G.Status_flg & STAT_CUT_CHANGED)) {
    D_put_spr_start(2, 0, 0);
    D_put_spr_flg_on(0x87);
    D_put_spr_pos_set(0, 0);
    D_put_spr_size_set(640, 480);
    D_put_spr_rgb_set(0, 0, 0);
    D_put_spr_end();
  }
}

void Init_system(void) {
  MAIN_WORK *pMain;
  GAME_WORK *pG;

  pMain = &Main;
  pG = &G;
  Drive_path[0] = 0x43;
  Snd_sys_init();
  InitGeom();
  Init_scheduler();
  Main.Vloop = 1;
  lbl_805D92D4 = 0;
  pMain->Db[0].Dfe = pMain->Db[1].Dfe = 1;
  pMain->Db[0].Dtd = pMain->Db[1].Dtd = 0;
  pMain->Rect[0] = 0;
  pMain->Rect[1] = 0;
  pMain->Rect[2] = 0x140;
  pMain->Rect[3] = 0xF0;
  Game.No = 0;
  Game_state_clr();
  Moji_init();
  Trans_work_clr();
  pG->unk2114 = 0;
  if (!OSGetSoundMode()) {
    Snd.Mono = 1;
  } else {
    Snd.Mono = 0;
  }
  Task_execute(0, Init_main);
  fn_8013FAA0(0, 0, 0x400, 0x200);
  lbl_805D92D4 = 0;
}

void Game_state_clr(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  GAME_WORK *pG;
  ulong i;
  ulong j;
  MAIN_PRIM *pP;

  pG = &G;
  if (G.System_flg & SYS_MERCENARIES) {
    Record_save();
  }
  Memclr(&pG->Stop_flg, (uchar *)pG + 0x7F00 - (uchar *)&pG->Stop_flg);
  if (G.System_flg & SYS_MERCENARIES) {
    Record_load();
  }
  i = 0;
  do {
    j = 0;
    do {
      pP = &Main.Db[i].Curtain[j];
      memset(pP, 0, 0x10);
      pP->code |= 2;
      setXY0(pP, 0, j * 216);
      setWH(pP, 320, 24);
    } while (++j < 2);
    SetDrawTPage(&Main.Db[i].Curtain_tp, 0, 0, GetTPage(0, 2, 0, 0));
  } while (++i < 2);
  G.System_flg &= SYS_MERCENARIES | 0x8;
  G.unk2474 &= 0;
  *(ulong *)pG->Padd_data[0] = Swap_half32(0xFFFF0000);
  *(ulong *)pG->Padd_data[1] = Swap_half32(0xFFFF0000);
  pG->Cut_no_old = -1;
  pG->Room_no_old = -1;
  Moji.Mess_flg = 0;
  Main.Padoff_stop_flg = 0;
  Random[0] = 0xD2706CA4;
  i = 0;
  do {
    Fade_off(i);
  } while (++i < 4);
  i = 0;
  do {
    pP = &Main.Db[i].Bg;
    SetTile((TILE *)pP);
    SetSemiTrans(pP, 1);
    setRGB0(pP, 0, 0, 0);
    setXY0(pP, 0, 0);
    setWH(pP, 320, 240);
    SetDrawTPage(&Main.Db[i].Bg_tp, 0, 0, 0);
  } while (++i < 2);
}

void Init_main(void) {
  ulong *pTask;
  MAIN_WORK *pMain;
  long i;
  char *pName;
  GAME_WORK *pG;
  char Name[0x100];

  pMain = &Main;
  pG = &G;
  fn_800C1190();
  Dbg_work_get(0x72, 0);
  Camera_ortho_task_set();
  Camera_persp_task_set(1);
  pTask = Sys_task_add(10, Bg_draw_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
  }
  pTask = Sys_task_add(0xF, Model_draw_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
  }
  pTask = Sys_task_add(0x14, Efb_draw_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
  }
  pTask = Sys_task_add(0x19, Model_draw_late_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
  }
  pTask = Sys_task_add(0x1A, Floor_draw_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
  }
  Sys_work.pFloor_task = (struct SHIBA_TASK *)pTask;
  pTask = Sys_task_add(5, Dbg_menu_init_task, 0x38);
  if (pTask) {
    pTask[0] = 0;
    pTask[1] = 0;
    Sys_task_call(pTask);
  }
  pName = "bio19/Data_u/Etc2/core00u.tim";
  if (File_load(pName, INIT_BUF) < 0) {
    DPRINTF("stage TEX_TIM read failed.\n");
  }
  *(ushort *)&G.Ctpage = Swap16(0x1E);
  Tim_page_load(INIT_BUF);
  sprintf(Name, "bio19/Data_u/Etc2/Fontst0u.tim");
  if (File_load(Name, INIT_BUF) < 0) {
    DPRINTF("core font read failed.\n");
  }
  *(ushort *)&G.Ctpage = Swap16(0x1C);
  if (Tera_tex_load(0x19, INIT_BUF, 1, G.Cclut << 6) == 0) {
    DPRINTF("core font k_SprTimFileLoad failed\n");
  }
  Mapping_tim(INIT_BUF);
  *(ushort *)&G.Ctpage = Swap16(0x1D);
  if (Tera_tex_load(0x1A, INIT_BUF, 1, G.Cclut << 6) == 0) {
    DPRINTF("core font k_SprTimFileLoad failed\n");
  }
  Mapping_tim(INIT_BUF);
  for (i = 0; i < 2; i++) {
    memset(&pMain->Db[i].Bg_tag, 0, 0x10);
    *(ulong *)pMain->Db[i].Bg_rgb = Swap32(Swap32(0x440000));
    pMain->Db[i].Bg_xy = 0;
    pMain->Db[i].Bg_wh = Swap_half32(0x1E00280);
  }
  pMain->Bg_mode = 1;
  pMain->Ctrl_flg = CTRL_AIM_MANUAL;
  Bg_set_mode(1, Swap32(0));
  Snd_common_load();
  Snd_common_load_wait();
  Prog_execute(1, 1);
  DPRINTF("warning_flag : %d\n", Main.Warning_flg);
  while (Main.Warning_flg == 0) {
    Task_sleep(1);
  }
  G.System_flg |= SYS_LOGO;
  Prog_chain(0);
}

void Front_draw(void) {
  Fade_draw();
  Curtain_draw();
  Moji_trans_main();
}

void Curtain_draw(void) {
  MAIN_WORK *pMain;
  MAIN_DB *pDb;
  long A;

  pMain = &Main;
  pDb = Main.pDb;
  if (G.Status_flg & STAT_EVENT) {
    if (pMain->Curtain_kido <= 0xEF) {
      pMain->Curtain_kido += 0x10;
    } else {
      pMain->Curtain_kido = 0xFF;
    }
  } else if (pMain->Curtain_kido >= 0x10) {
    pMain->Curtain_kido -= 0x10;
  } else {
    pMain->Curtain_kido = 0;
  }
  pDb->Curtain[0].r0 = pDb->Curtain[0].g0 = pDb->Curtain[0].b0 = pDb->Curtain[1].r0 = pDb->Curtain[1].g0 =
      pDb->Curtain[1].b0 = pMain->Curtain_kido;
  if (!(G.System_flg & SYS_ROOM_CHG) && pMain->Curtain_kido) {
    *(ulong *)pDb->Curtain[0].tag = *(ulong *)pDb->Curtain[1].tag = 2;
    Tera_abr_conv(pDb->Curtain[0].code, *(ulong *)pDb->Curtain[0].tag, &pDb->Curtain[0].r0, &pDb->Curtain[0].g0,
                &pDb->Curtain[0].b0, &A);
    Tera_fill_set(3, 4, pDb->Curtain[0].w + pDb->Curtain[0].x0 * 2, pDb->Curtain[0].h + pDb->Curtain[0].y0 * 2,
                  10.0f, pDb->Curtain[0].w * 2, pDb->Curtain[0].h * 2, 0, 1.0f,
                  pDb->Curtain[0].r0, pDb->Curtain[0].g0, pDb->Curtain[0].b0, A);
    Tera_abr_conv(pDb->Curtain[1].code, *(ulong *)pDb->Curtain[1].tag, &pDb->Curtain[1].r0, &pDb->Curtain[1].g0,
                &pDb->Curtain[1].b0, &A);
    Tera_fill_set(3, 4, pDb->Curtain[1].w + pDb->Curtain[1].x0 * 2, pDb->Curtain[1].h + pDb->Curtain[1].y0 * 2,
                  10.0f, pDb->Curtain[1].w * 2, pDb->Curtain[1].h * 2, 0, 1.0f,
                  pDb->Curtain[1].r0, pDb->Curtain[1].g0, pDb->Curtain[1].b0, A);
  }
}

void Bg_draw(void) {
  GAME_WORK *pG;
  long Size;
  long i;
  ushort Tex_id;
  long Ofs;
  uchar Save[2];

  pG = &G;
  Tex_id = *(ushort *)&pG->Ctpage;
  Sys_work.Draw_flg |= 0x1000;
  Pad_rumble_off();
  Save[0] = Rumble_motor.Cnt;
  Save[1] = Rumble_motor.Time;
  Rumble_motor.Cnt = Rumble_motor.Time = 0;
  if (Main.Bg_chg_flg != 2) {
    pG->Cut_no_old = pG->Cut_no;
    pG->Cut_no = pG->Next_cut_no;
    pG->Cccut = Ccut_serach(pG->Cut_no);
    if (!(G.System_flg & SYS_DIE_SPR)) {
      Psp_set();
    }
    Ofs = pG->p2128[pG->p2124[pG->Room_no] + pG->Cut_no];
    Size = pG->p212c[pG->p2124[pG->Room_no] + pG->Cut_no];
    SLD_NAME[0x12] = ascii_tbl[0][pG->Stage_no + 1];
    SLD_NAME[0x13] = ascii_tbl[0][pG->Room_no / 16];
    SLD_NAME[0x14] = ascii_tbl[0][pG->Room_no % 16];
    if (Size > 0 && Size != 8) {
      DPRINTF("        Psp_Tim read    fileName [%s]\n", SLD_NAME);
      File_load_part((char *)SLD_NAME, BG_BUF2, Ofs + 8, Size - 8);
    }
    if (Size != 8) {
      DPRINTF("        Psp_Tim set   fileName [%s]\n", SLD_NAME);
      Melt(BG_BUF2, Load_buf + 0x10000);
      *(ushort *)&G.Ctpage = Swap16(0x15);
      Tim_page_load(Load_buf + 0x10000);
      *(ushort *)&pG->Ctpage = Tex_id;
    }
  }
  {
    char Name[] = "Bio19/data_a/bss/R?????.adt";

    Name[0x12] = ascii_tbl[0][pG->Stage_no % 5 + 1];
    Name[0x13] = ascii_tbl[0][pG->Room_no / 16];
    Name[0x14] = ascii_tbl[0][pG->Room_no % 16];
    Name[0x15] = ascii_tbl[0][pG->Cut_no / 16];
    Name[0x16] = ascii_tbl[0][pG->Cut_no % 16];
    if (Adt_load(Name, Load_buf, 0) == 0) {
      DPRINTF("failed. decode_lzsh!\n");
    }
  }
  if (Tera_tex_load(0xBB, Load_buf, 0x61, 0) == 0) {
    DPRINTF("failed.\n");
  } else {
    DPRINTF("bg set ok\n");
  }
  if (pG->Stage_no == 2 && pG->Room_no == 3 && pG->Cut_no == 12) {
    if (Tera_tex_load(0xBC, "Bio19/data/etc/r3030c0.tim", 0, 0) == 0) {
      DPRINTF("failed.\n");
    } else {
      R3030c0_tex_flg = 1;
    }
  } else if (R3030c0_tex_flg == 1) {
    Tera_tex_clr(0xBC);
    R3030c0_tex_flg = 0;
  }
  SetGeomScreen(pG->pRoom->pRcut[pG->Cut_no].ViewR >> 7);
  Camera_fov_set(0, pG->pRoom->pRcut[pG->Cut_no].ViewR);
  Set_view(pG->pRoom->pRcut[pG->Cut_no].View_p, pG->pRoom->pRcut[pG->Cut_no].View_r);
  Camera_pos_set(0, pG->pRoom->pRcut[pG->Cut_no].View_p, pG->pRoom->pRcut[pG->Cut_no].View_r);
  Sce.Camera = pG->pRoom->pRcut[pG->Cut_no];
  if (G.Status_flg & STAT_RAIN) {
    Rain_spawn();
  }
  Light_cut_set();
  i = 1;
  do {
  } while (++i < 20);
  Rumble_motor.Cnt = Save[0];
  Rumble_motor.Time = Save[1];
}

void Main_Soft_reset(void) {
  DPRINTF("---------------------------------------------------Main_Soft_reset\n");
  SndAllKeyOffSE();
  Rumble_clear();
  Sce_work_clr_set();
  Trans_sleep_counter = 8;
  HSD_PadReset();
  Pad_rumble_off();
  Main.Vloop = 1;
  Live_select[0] = 0;
  if (Hvqm_is_open() == 1) {
    G.System_flg &= ~SYS_MOVIE_DRAW;
    G.System_flg &= ~SYS_MOVIE;
    Hvqm_stop();
    Hvqm_close();
  }
  SndLoadThreadWait();
  if (get_sbb_mode() == 1) {
    SndCloseStream();
  }
  SndAllPop();
  Task_kill(0);
  Task_kill(1);
  Task_kill(2);
  DPRINTF("scheduler main\n");
  Scheduler();
  Snd_sys_init2();
  Game_state_clr();
  VIWaitForRetrace();
  *(long *)&G.Padd = -1;
  Prog_execute(0, 0);
}

void Pause_draw(void) {
  Print_mode_set(0xFF, 0, 0x100);
  if (Main.Padoff_stop_flg == 1) {
    Print14(135, 107, "Paused");
  } else {
    Print14(135, 107, "Paused");
  }
  Tera_tile_set(3, 0, (TILE *)&Main.pDb->Bg, 10.0f);
  Tera_tpage_set(3, 0, &Main.pDb->Bg_tp);
}

void Bg_set_mode(ulong Mode, ulong Rgb) {
  MAIN_WORK *pMain;
  ulong *p;

  pMain = &Main;
  pMain->Bg_mode = Mode;
  if (Mode == 1) {
    *(ulong *)pMain->Db[0].Bg_rgb = *(ulong *)pMain->Db[1].Bg_rgb = Swap32(Rgb);
  }
  if (Mode == 2) {
    if (!(BG_BUF + 0x9EC)) {
      DPRINTF("BG_ADR NULL!!!!!!!!!!!!!!!!!!!!\n");
    }
    p = (ulong *)(BG_BUF + 0x9EC);
    if (*p - 0x10000000) {
      DPRINTF("not tim data!\n");
    } else if (Tera_tex_load(0xBB, BG_BUF + 0x9EC, 1, 0) == 0) {
      DPRINTF("failed.\n");
    }
  }
}

void Fade_set(ulong No, ulong Hrate, ulong Mode, ulong Abr, ulong Rgb0, ulong Rgb1, ulong Time) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  MAIN_FADE *pF;
  ushort Tpage;

  DPRINTF("Fade_set! : %d %d %d st %x ed %x time :%d\n", No, Hrate, Mode, Rgb0, Rgb1, Time);
  pF = &Main.Fade[No];
  (void)&Rgb0;
  (void)&Rgb1;
  pF->Rgb0[0] = Rgb0;
  pF->Rgb0[1] = (Rgb0 >> 8) & 0xFF;
  pF->Rgb0[2] = (Rgb0 >> 16) & 0xFF;
  pF->Rgb1[0] = Rgb1;
  pF->Rgb1[1] = (Rgb1 >> 8) & 0xFF;
  pF->Rgb1[2] = (Rgb1 >> 16) & 0xFF;
  Tpage = GetTPage(0, Abr, 0, 0);
  SetDrawTPage(&pF->Tpage[0], 1, 0, Tpage);
  SetDrawTPage(&pF->Tpage[1], 1, 0, Tpage);
  pF->Hrate = Hrate;
  pF->Rtn = Mode | 1;
  pF->Time = Time;
  pF->Timer = 0;
  pF->Rect[0] = 0;
  pF->Rect[1] = 0;
  pF->Rect[2] = 0x140;
  pF->Rect[3] = 0xF0;
}

void Fade_rect_set(ulong No, short *pRect) {
  MAIN_FADE *pF;

  pF = &Main.Fade[No];
  pF->Rect[0] = pRect[0];
  pF->Rect[1] = pRect[1];
  pF->Rect[2] = pRect[2];
  pF->Rect[3] = pRect[3];
}

void Fade_draw(void) {
  long Tera_tile_set(short a, short b, void *p, float f);
  MAIN_FADE *pF;
  ulong *p;
  long d;
  uchar r;
  uchar g;
  uchar b;
  long Key;
  MAIN_FADE *pEnd;
  ulong *pOt;

  pF = Main.Fade;
  pEnd = &Main.Fade[4];
  do {
    if (pF->Rtn & 1) {
      p = pF->T[G.Cbuf_id];
      if (pF->Time == pF->Timer) {
        if (!(pF->Rtn & 2)) {
          pF->Rtn = 0;
        } else {
          pF->Rtn |= 4;
        }
        r = pF->Rgb1[0];
        g = pF->Rgb1[1];
        b = pF->Rgb1[2];
      } else {
        pF->Timer++;
        r = pF->Rgb0[0];
        d = pF->Rgb1[0] - r;
        r += d * pF->Timer / pF->Time;
        g = pF->Rgb0[1];
        d = pF->Rgb1[1] - g;
        g += d * pF->Timer / pF->Time;
        b = pF->Rgb0[2];
        d = pF->Rgb1[2] - b;
        b += d * pF->Timer / pF->Time;
      }
      p[1] = Swap32(r | (b << 16 | 0x62000000 | g << 8));
      p[0] = 3;
      ((short *)p)[4] = pF->Rect[0];
      ((short *)p)[5] = pF->Rect[1];
      ((short *)p)[6] = pF->Rect[2];
      ((short *)p)[7] = pF->Rect[3];
      if (pF == &Main.Fade[3]) {
        pOt = G.pOt2 + pF->Hrate;
        Key = 7;
      } else {
        pOt = G.pOt0 + pF->Hrate;
        Key = 0;
      }
      ((uchar *)p)[4] >>= 1;
      ((uchar *)p)[5] >>= 1;
      ((uchar *)p)[6] >>= 1;
      Tera_tile_set(Key + 3, (long)pF->Hrate, p, 10.0f);
      Tera_tpage_set(Key + 3, pF->Hrate, &pF->Tpage[G.Cbuf_id]);
    }
    pF++;
  } while (pF < pEnd);
}

void Fade_off(ulong No) {
  Main.Fade[No].Rtn = 0;
}

long Fade_status(ulong No) {
  return Main.Fade[No].Rtn;
}

void Door_fade(void) {
  long SetDrawTPage(DR_TPAGE *p, long dfe, long dtd, ushort tpage);
  long GetTPage(long tp, long abr, long x, long y);
  GAME_WORK *pG;
  MAIN_FADE *pF;
  ulong *p;

  pG = &G;
  pF = &Main.Fade[0];
  p = pF->T[pG->Cbuf_id];
  switch (pF->Rtn) {
  case 0:
    p[0] = 3;
    p[1] = Swap32(0x62202020);
    p[2] = 0;
    p[3] = Swap_half32(0xF00140);
    SetDrawTPage(&pF->Tpage[pG->Cbuf_id], 1, 0, GetTPage(0, 2, 0, 0));
    pF->Time = 8;
    pF->Rtn = 1;
  case 1:
    if (--pF->Time == 0) {
      G.System_flg &= ~SYS_DOOR_FADE;
      pF->Rtn = 0;
    }
  }
}

ulong Cut_check(ulong Flg) {
  GAME_WORK *pG;
  VCUT *p;

  pG = &G;
  for (p = pG->pCcut + 1; p->Fcut == pG->Next_cut_no; p++) {
    if (p->Be_flg) {
      if (p->nFloor == -0x80 || p->nFloor == ((ENEMY_WORK *)pG->Player)->nFloor) {
        if (Hit_ck_point4((VECTOR *)&((ENEMY_WORK *)pG->Player)->Pos_x, p)) {
          Cut_change(p->Tcut);
          return 1;
        }
      }
    }
  }
  if (Flg) {
    Cut_change(pG->Next_cut_no);
    return 1;
  }
  return 0;
}

void Cut_change(ulong Cut) {
  G.Next_cut_no = Cut;
  G.pCcut = Ccut_serach(Cut);
}

VCUT *Ccut_serach(ulong Cut) {
  VCUT *p;

  for (p = G.pRoom->pVcut; p->Fcut != Cut; p++) {
  }
  return p;
}

void fn_800C1190(void) {
}
