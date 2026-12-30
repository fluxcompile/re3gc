/* RE3 start-up: initialize the systems, then run the game modes until one asks to exit. */

#include "types.h"
#include "system.h"
#include "debug_print.h"
#include "main.h"
#include "pad.h"
#include "os_func.h"
#include "sys_dvd.h"
#include "sys_main.h"

static char rcsid[] = "$Id: m_main.c,v 1.1.1.1 2002/10/30 12:34:57 kawachi Exp $";
ulong Sys_heap[6];

void Sys_reset_code_ck(void);
void Sys_os_init(void);
void Sys_heap_create(ulong size);
void Sys_rand_init(long Seed);
void Sys_trig_tbl_init(void);
void Sys_task_init(void);
void F_Init(long a);
void F_CacheInit(long a, long b);
void Sys_os_exit(void);
long Sys_menu_main(long a);
void Satoh_main(long a);
long Shiba_main(long a);
void exit(int status);

void main(void) {
  long i;

  Sys_reset_code_ck();
  Sys_os_init();
  Pad_lib_init();
  Sys_heap_create(0xE00000);
  Sys_hsd_init();
  Sys_rand_init(OSGetTick());
  Sys_work_init();
  Sys_trig_tbl_init();
  Sys_task_init();
  F_Init(0);
  F_CacheInit(0, 0);
  Dump_work_init(8);
  Aram_cache_init(200);
  Dvd_queue_init(16);
  Sys_conf_init(&Sys_conf);
  DPRINTF("\n[%s v%d.%02d] Start.\n", 0, 0, 0);
  DPRINTF("DateTime: \"%s\"\n", 0);
  Sys_work.Sys_mode = 2;
  Sys_work.Exit_code = 0;
  for (i = 0; i < 8; i++) {
    Sys_work.Test_work[i] = 0;
  }
  while (Sys_work.Sys_mode != 3) {
    switch (Sys_work.Sys_mode) {
    default:
      Sys_work.Sys_mode = 1;
      break;
    case 0:
      Sys_menu_main(0);
      break;
    case 1:
      switch (Sys_work.Sub_mode) {
      case 1:
        Shiba_main(0);
        break;
      case 0:
        Satoh_main(0);
        break;
      case 2:
        Spr_test_main(0);
        break;
      }
      switch (Sys_work.Exit_code) {
      case 1:
        Sys_work.Sys_mode = 0;
        break;
      }
      break;
    case 2:
      Bio3_main();
      break;
    }
  }
  DPRINTF("[%s v%d.%02d] Exit.\n\n", 0, 0, 0);
  Sys_os_exit();
  exit(0);
}
