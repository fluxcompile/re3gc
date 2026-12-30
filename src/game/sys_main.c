/* The main mode loop, and a viewer for the BG files (bss/R?????.adt). */

#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "pad.h"
#include "sys.h"
#include "system.h"
#include "tera.h"
#include "shi_han.h"
#include "lzsh5.h"
#include "gearbox.h"

long Bss_view_main(void);
void Bss_view_init(void);
void Spr_test_init(void);

/* Stage, room and cut number of the BG to load. */
ulong Bss_view_no[3] = {0, 0, 0};
/* Set until the first frame of the viewer, which clears the numbers. */
long Bss_view_first = 1;

long Bss_view_load;    /* A was pressed: load the BG */
long Bss_view_disp;    /* show the debug text */
long Bss_view_started;
ulong Bss_view_ok;     /* the last load worked */
ulong Bss_view_cur;    /* the number the cursor is on */
long Spr_test_flg;     /* low bits: the mode (0, 1: BG viewer, 2: exit, others: game) */

long Spr_test_start(long *pMode) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Spr_test_init();
    Sys_work.Routine++;
    break;
  case 1:
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(0);
    Pad_status_read();
    *pMode = (*pMode & ~0xFF) | 1;
    Sys_work.Routine++;
    Sys_task_run(5, 0x1E);
    Sys_task_run(0, 5);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_task_run(5, 0x1E);
      Sys_task_run(0, 5);
      Sys_work.Frame_rest--;
    }
    break;
  case 2:
    Sys_work.Routine++;
    break;
  case 3:
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    *pMode &= ~0x200;
    Sys_work.Main_sel = 0;
    Sys_work.Routine = 0;
    break;
  }
  return Sys_work.Exit_code;
}

long Spr_test_main(long mode) {
  Spr_test_flg &= 0xFF;
  Spr_test_flg |= 0x200;
  Sys_work.Main_sel = 0;
  Sys_work.Routine = 0;
  func_153248();
  do {
    switch (Spr_test_flg & 0x3FF) {
    default:
      Spr_test_start(&Spr_test_flg);
      break;
    case 0:
      Bss_view_main();
      break;
    case 1:
      Bss_view_main();
      break;
    case 2:
      Sys_work.Exit_code = 1;
      Sys_work.Routine = -1;
      break;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code != 1);
  Sys_work.Exit_code = Spr_test_flg;
  func_15324C();
  return Sys_work.Exit_code;
}

void Spr_test_init(void) {
  Tera_ent_init();
}

void Bss_view_move(long Flush) {
  char Name[] = "Bio19/data_a/bss/R?????.adt";
  char *Label[3] = {"STAGE NO: ", "ROOM  NO: ", "CUT   NO: "};
  long i;
  void *pBuf;

  Bss_view_load = 0;
  Bss_view_disp = 1;
  Pad_status_read();
  if (Flush) {
    Pad_queue_flush(0);
  }
  if ((Pad_status_all.Button & PAD_TRIGGER_Z) && (Pad_status_all.Down & PAD_BUTTON_START)) {
    Sys_work.Routine = -1;
    return;
  }
  if (Bss_view_first == 1) {
    Bss_view_first = 0;
    Bss_view_no[2] = 0;
    Bss_view_no[1] = 0;
    Bss_view_no[0] = 0;
    Bss_view_ok = 0;
  }
  if (Pad_status_all.Trg == PAD_BUTTON_UP && Bss_view_cur != 0) {
    Bss_view_cur--;
  }
  if (Pad_status_all.Trg == PAD_BUTTON_DOWN && Bss_view_cur < 2) {
    Bss_view_cur++;
  }
  if (Pad_status_all.Trg == PAD_BUTTON_LEFT && Bss_view_no[Bss_view_cur] != 0) {
    Bss_view_no[Bss_view_cur]--;
  }
  if (Pad_status_all.Trg == PAD_BUTTON_RIGHT) {
    Bss_view_no[Bss_view_cur]++;
  }
  if (Pad_status_all.Trg == PAD_BUTTON_A) {
    Bss_view_load = 1;
  }
  if (Pad_status_all.Button == PAD_BUTTON_B) {
    Bss_view_disp = 0;
  }
  Name[18] = ascii_tbl[0][Bss_view_no[0] % 5 + 1];
  Name[19] = ascii_tbl[0][Bss_view_no[1] >> 4];
  Name[20] = ascii_tbl[0][Bss_view_no[1] & 0xF];
  Name[21] = ascii_tbl[0][Bss_view_no[2] >> 4];
  Name[22] = ascii_tbl[0][Bss_view_no[2] & 0xF];
  if (Bss_view_load == 1) {
    pBuf = Sys_heap_alloc(&Sys_heap, 0xA2800);
    Bss_view_load = 0;
    if (Adt_load(Name, pBuf, 0) == 0) {
      Bss_view_ok = 0;
    } else {
      Bss_view_ok = 1;
      if (Tera_tex_load(0xBB, pBuf, 1, 0) == 0) {
        Bss_view_ok = 0;
      } else {
        Bss_view_ok = 1;
      }
    }
    Sys_heap_free(&Sys_heap, pBuf);
  }
  if (Bss_view_disp == 1) {
    Dbg_print_pos_set(16, 16);
    Dbg_printf("\n\n\n");
    Dbg_printf("   BG DISP\n");
    Dbg_printf("   fileName:%s\n", Name);
    if (Bss_view_ok == 0) {
      Dbg_printf("   failed. decode_lzsh!! \n");
    } else {
      Dbg_printf("   ok. decode_lzsh!! \n");
    }
    for (i = 0; i < 3; i++) {
      Dbg_printf("   ");
      if (i == Bss_view_cur) {
        Dbg_printf("> ");
      } else {
        Dbg_printf("  ");
      }
      Dbg_printf("%s", Label[i]);
      Dbg_printf("%c", ascii_tbl[0][(i == 0 ? Bss_view_no[i] + 1 : Bss_view_no[i]) >> 4]);
      Dbg_printf("%c", ascii_tbl[0][(i == 0 ? Bss_view_no[i] + 1 : Bss_view_no[i]) & 0xF]);
      Dbg_printf("\n");
    }
  }
  Tera_quad_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 640, 480, 0, 1.0f, 0xFF, 0xFF, 0xFF, 0xFF, 0xBB);
  Tera_draw();
  Sys_task_run(0, 5);
  Sys_task_run(5, 0xF);
}

long Bss_view_main(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    Bss_view_init();
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    if (Bss_view_started == 0) {
      Bss_view_started = 1;
    }
    Sys_work.Frame_rest = 0;
    Dbg_frame_wait(0);
    Sys_reset_ck(0);
    Bss_view_move(0);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Bss_view_move(0);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    Tera_exit();
    Gxt_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

void Bss_view_init(void) {
  Dbg_print_pos_set(32, 32);
  Tera_init();
}
