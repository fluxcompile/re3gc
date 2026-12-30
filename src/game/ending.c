#include "types.h"
#include "game_work.h"
#include "sys_flg.h"
#include "moji_work.h"
#include "snd_work.h"
#include "game_data.h"
#include "libgte.h"
#include "sub.h"
#include "main.h"
#include "monitor.h"
#include "snd_sub.h"
#include "mojidisp.h"
#include "SND.h"
#include "movie.h"

/* Ending (ending.bin): plays the ending movies on task 1, then moves on to the next stage. */

void Ending_init(void);
void Ending_main(void);
void Ending_exit(void);
void Ending_ex(void);
void Ending_next_set(void);

void Ending(void) {
  Print_mode_set(1, 0, 1);
  Ending_init();
  if (G.System_flg & SYS_MERCENARIES) {
    Ending_ex();
  } else {
    Ending_main();
  }
  G.System_flg |= SYS_RESET;
  Task_exit();
}

void Ending_init(void) {
  G.Status_flg &= STAT_KEEP;
}

void Ending_main(void) {
  G.Game_time = G.Game_time + VSync(-1) - G.Vsync_21e4;
  Ending_exit();
  Prog_execute(1, 0xb);
  Task_sleep(1);
  Moji.Mess_flg = 0;
  G.Byte_2115 = 3;
  Prog_execute(1, 8);
  Task_sleep(1);
  if (!Flg_ck(&G.Bonus_flg, BONUS_EXTRA_GAME)) {
    G.Byte_2115 = 4;
    Prog_execute(1, 8);
    Task_sleep(1);
  }
  if (!Flg_ck(&G.Bonus_flg, BONUS_COSTUME2) || !Flg_ck(&G.Bonus_flg, BONUS_COSTUME3) ||
      !Flg_ck(&G.Bonus_flg, BONUS_COSTUME4) || !Flg_ck(&G.Bonus_flg, BONUS_COSTUME5) ||
      !Flg_ck(&G.Bonus_flg, BONUS_COSTUME1)) {
    if (G.Save_cnt != 0) {
      if (!(G.System_flg & SYS_EASY) || !Flg_ck(&G.Bonus_flg, BONUS_BOUTIQUE_KEY)) {
        Prog_execute(1, 7);
        Task_sleep(1);
      }
    }
  }
  if (!(G.System_flg & SYS_EASY) && G.Clear_cnt < 8) {
    G.Byte_2115 = 5;
    Prog_execute(1, 8);
    Task_sleep(1);
  }
  Fade_set(0, 0, 2, 2, -1, -1, 1);
  Ending_next_set();
  Fade_set(0, 0, 2, 2, 0xffffff, 0xffffff, 1);
  Snd_r000_load();
  Snd_bank_load(0, 1, (ulong *)(WORK_TOP + 0x1200), Snd_vb_buf);
  G.System_flg |= SYS_ENDING;
  Prog_execute(1, 2);
  Task_sleep(1);
  G.System_flg &= ~SYS_ENDING;
  G.System_flg &= ~SYS_CARD_LOAD;
  SndAllPop();
}

void Ending_exit(void) {
  if (!Flg_ck(G.Scenario_flg, 0x58)) {
    SndAllPop();
    Esp_kill2(10);
    while (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
    }
  } else {
    Task_sleep(0x14);
    SndAllPop();
    Esp_kill2(11);
    while (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
    }
  }
}

void Ending_ex(void) {
  G.Byte_2115 = 1;
  Prog_execute(1, 8);
  Task_sleep(1);
  Record_card_save();
}

void Ending_next_set(void) {
  GAME_WORK *g;

  g = &G;
  g->Save_cnt = 0xff;
  g->Save_area = 0x1c;
  g->Next_cut_no = g->Cut_no;
  fn_801404E8(Free_work_buf + 0xa4100);
  G.Clear_cnt++;
}
