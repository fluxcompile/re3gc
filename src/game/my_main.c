#include "heap.h"
#include "hsd_func.h"
#include "os_func.h"
#include "msl_func.h"
#include "pad.h"
#include "sys.h"
#include "system.h"

/* Debug test-process menu ("SatohMain"). The main loop runs the process picked in the menu;
 * only the menu itself (mode 0) is left. */

static char Rcsid[] = "$Id: my_main.c,v 1.1.1.1 2002/10/30 12:34:58 kawachi Exp $";

long Shi_frame_wait(long wait);
void Menu_cursor(long *p, long min, long max);
long Satoh_test_menu(long *pMode);

long Satoh_mode;

void Satoh_main(long mode) {
  "=== SatohMain = start ===\n";
  Satoh_mode = mode;
  Sys_work.Routine = 0;
  for (;;) {
    switch (Satoh_mode & 0xff) {
    case 0:
      Satoh_test_menu(&Satoh_mode);
      break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
      break;
    }
    if (Pad_status_all.Down & PAD_TRIGGER_L) {
      Sys_heap_report(&Sys_heap);
    }
    Pad_status_all.Down & PAD_TRIGGER_R;
  }
}

long Satoh_test_menu(long *pMode) {
  long sel;
  char *Name[5] = { "BGM", "SE", "MOVIE(HVQM)", "LZSH", "TEST" };
  char buf[256];

  switch (Sys_work.Routine) {
  case 0:
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
    break;
  case 1:
    Pad_status_read();
    Shi_frame_wait(2);
    sel = (*pMode & 0xff00) >> 8;
    Menu_cursor(&sel, 0, 4);
    Dbg_print_pos_set(32, 16);
    Dbg_printf("Test Process menu\n");
    Dbg_print_pos_set(48, 32);
    sprintf(buf, "TEST MODE : %s\n", Name[sel]);
    *pMode = (*pMode & 0xff) | (sel << 8);
    Dbg_printf(buf);
    "mode : %x\n";
    if (Pad_status_all.Down & PAD_BUTTON_A) {
      Sys_work.Routine = -1;
    }
    Sys_task_run(0, 5);
    Sys_task_run(5, 15);
    Sys_render(0);
    break;
  case -1:
    Sys_work.Routine = 0;
    *pMode = ((*pMode & 0xff00) >> 8) + 1;
    "next phase : %d\n";
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    break;
  }
  return 1;
}

long Shi_frame_wait(long wait) {
  long r;
  ulong t;

  wait = wait;
  if (Sys_conf.Debug) {
    HSD_PerfSetTotalTime();
  }
  if (wait) {
    do {
      t = VIGetRetraceCount();
    } while (t - Sys_vcount_get(1) < wait);
    r = HSD_PadGetRawQueueCount();
  } else {
    do {
      r = HSD_PadGetRawQueueCount();
    } while (r == 0);
  }
  Sys_vcount_get(0);
  if (Sys_conf.Debug) {
    HSD_PerfInitStat();
  }
  if (Sys_conf.Debug) {
    HSD_PerfSetStartTime();
  }
  return r;
}

/* Left/right steps *p through min..max, wrapping around. */
void Menu_cursor(long *p, long min, long max) {
  if ((Pad_status_all.Trg & PAD_BUTTON_LEFT) || (Pad_status_all.Trg & PAD_STICK_LEFT)) {
    (*p)--;
    if (*p < min) {
      *p = max;
    }
  } else if ((Pad_status_all.Trg & PAD_BUTTON_RIGHT) || (Pad_status_all.Trg & PAD_STICK_RIGHT)) {
    (*p)++;
    if (*p > max) {
      *p = min;
    }
  }
}

/* The movie volume checker, unused: only its strings are left. */
void Satoh_movie_test(void) {
  Dbg_printf("/bio19/data/zmovie/opn.str");
  Dbg_printf("/bio19/data/zmovie/ins01.str");
  Dbg_printf("/bio19/data/zmovie/ins02.str");
  Dbg_printf("/bio19/data/zmovie/ins03.str");
  Dbg_printf("/bio19/data/zmovie/ins04.str");
  Dbg_printf("/bio19/data/zmovie/ins05.str");
  Dbg_printf("/bio19/data/zmovie/ins06.str");
  Dbg_printf("/bio19/data/zmovie/ins07.str");
  Dbg_printf("/bio19/data/zmovie/ins08.str");
  Dbg_printf("/bio19/data/zmovie/ins09.str");
  Dbg_printf("/bio19/data/zmovie/enda.str");
  Dbg_printf("/bio19/data/zmovie/endb.str");
  Dbg_printf("/bio19/data/zmovie/roop.str");
  Dbg_printf("\n  biohazard3 for gamecube movie volume checker\n\n");
  Dbg_printf("  select : %s\n");
  Dbg_printf("  volume : %d\n");
  Dbg_printf("stream test2\n");
}
