#include "types.h"
#include "main_work.h"
#include "debug_print.h"
#include "system.h"
#include "em_work.h"
#include "byteorder.h"
#include "main.h"
#include "monitor.h"
#include "sub.h"
#include "sys_frame.h"
#include "sys_line.h"
#include "sys_pad.h"
#include "game_data.h"
#include "d_put.h"
#include "sys.h"

/* The warning screen ("warning.bin"): the warning picture, then the Nintendo license text for two seconds. */

void Warning(void) {
  long i;

  DPRINTF("--- Warning ---\n");
  Sys_work.Flg |= SYSF_NO_RESET;
  DPRINTF("bg adr : %x\n", BG_ADR);
  File_load("bio19/data_u/etc2/WarnU.tim", BG_ADR + 0x9ec);
  Bg_set_mode(2, 0);
  Main.Scrl_type = 1;
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 30);
  while (Fade_status(0)) {
    Task_sleep(1);
  }
  Main.Warning_flg = 1;
  while (Main.Warning_flg != 2) {
    Task_sleep(60);
  }
  DPRINTF("neru---\n");
  Fade_set(0, 1, 2, 2, 0, 0xFFFFFF, 50);
  while (!(Fade_status(0) & 4)) {
    Task_sleep(1);
  }
  Bg_set_mode(1, Swap32(0));
  Fade_set(0, 1, 0, 2, 0xFFFFFF, 0, 50);
  while (Fade_status(0)) {
    Task_sleep(1);
  }
  i = 120;
  while (i--) {
    Sys_frame_wait(1);
    Sys_work.Frame_rest = 0;
    D_put_text_select(0);
    D_put_text_rgba_set(-1);
    D_put_text_pos_set(16, 224);
    D_put_text_flg_on(0x13);
    D_put_text_size_set(32, 32);
    D_put_text_print("Licensed by Nintendo");
    D_put_text_flg_and(~0x13);
    Pad_status_read();
    Sys_task_run(0, 5);
    Sys_task_run(5, 30);
    Sys_render(0);
  }
  Fade_set(0, 1, 0, 2, 0, 0xFFFFFF, 30);
  while (Fade_status(0)) {
    Task_sleep(1);
  }
  Sys_work.Flg &= ~SYSF_NO_RESET;
  Main.Warning_flg = 0;
  Bg_set_mode(1, Swap32(0));
  Task_exit();
}

/* Hooks the EMD's extra part data to the parts: header +0 is a mask of parts, +4 holds the data
 * offset (low half) and the number of masks (high half); each set bit takes the next 8-byte
 * entry. */
void Parts_sa_set(ENEMY_WORK *pEm, uchar *pDat) {
  PARTS_W *pParts;
  ulong Bit;
  ulong n;
  uchar *p;
  long i;

  pParts = pEm->pSin_parts_ptr;
  pEm->pSkin_pos = (ulong *)(pDat + (ushort)Get_le32(pDat + 4));
  Bit = Get_le32(pDat);
  n = Get_le32(pDat + 4) >> 16;
  p = pDat + 8;
  i = 0;
  do {
    do {
      if (Bit & 1) {
        *(uchar **)pParts[i].padA8 = p;
        pParts[i].Be_flg2 |= BE2_SKIN;
        p += 8;
      }
      Bit >>= 1;
      i++;
    } while (Bit);
  } while (--n);
  Bit = Bit;
  pParts = pParts;
  i = i;
}
