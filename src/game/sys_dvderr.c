#include "debug_print.h"
#include "heap.h"
#include "hsd_func.h"
#include "sys.h"
#include "sys_dvd.h"
#include "system.h"

/* System code: DVD error state and its messages (English and Japanese, six lines each). */

typedef struct DUMP_ENT {
  long pad0;              /* 0x00 */
  long unk4;              /* 0x04 */
  long unk8;              /* 0x08 */
  long unkC;              /* 0x0C */
  uchar pad10[0x10];      /* 0x10 */
} DUMP_ENT;

typedef struct DUMP_SET {
  long pad0;              /* 0x0 */
  long Num;               /* 0x4 */
  DUMP_ENT *pEnt;         /* 0x8 */
  long unkC;              /* 0xC */
} DUMP_SET;

typedef struct DUMP_GROUP {
  long unk0;              /* 0x00 */
  DUMP_SET *pSet;         /* 0x04 */
  uchar Name[0x80];       /* 0x08 */
} DUMP_GROUP;

typedef struct DUMP_WORK {
  long Num;               /* 0x0 */
  long unk4;              /* 0x4 */
  DUMP_GROUP *pGroup;     /* 0x8 */
  long padC;              /* 0xC */
} DUMP_WORK;

char *Dvd_err_mess_eng[8][6] = {
  {
    "The Disc Cover is open.\n",
    "\n",
    "If you wish to continue the game,\n",
    "please close the Disc Cover.\n",
    "\n",
    "\n",
  },
  {
    "Please insert the RESIDENT EVIL3 Game Disc.\n",
    "\n",
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "This is not the RESIDENT EVIL3 Game Disc.\n",
    "Please insert the RESIDENT EVIL3 Game Disc.\n",
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "The Game Disc could not be read.\n",
    "\n",
    "Please read the\n",
    "Nintendo GameCube Instruction\n",
    "Booklet for more information.\n",
    "\n",
  },
  {
    "An error has occurred.\n",
    "\n",
    "Turn the POWER off and refer to the\n",
    "Nintendo GameCube Instruction\n",
    "Booklet for further instructions.\n",
    "\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Do you want to display the game\n",
    "in progressive mode?\n",
    "[Yes] No \n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Do you want to display the game\n",
    "in progressive mode?\n",
    " Yes [No]\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Game will now be displayed\n",
    "in progressive mode.\n",
    "\n",
  },
};

char *Dvd_err_mess_jpn[8][6] = {
  {
    "\x83" "f\x83" "B\x83X\x83N\x83J\x83o\x81[\x82\xAA\x8AJ\x82\xA2\x82\xC4\x82\xA2\x82\xDC\x82\xB7\x81" "B\n", /* ディスクカバーが開いています。 */
    "\x83Q\x81[\x83\x80\x82\xF0\x91\xB1\x82\xAF\x82\xE9\x8F\xEA\x8D\x87\x82\xCD\x81" "A\n", /* ゲームを続ける場合は、 */
    "\x83" "f\x83" "B\x83X\x83N\x83J\x83o\x81[\x82\xF0\x95\xC2\x82\xDF\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* ディスクカバーを閉めてください。 */
    "\n",
    "\n",
    "\n",
  },
  {
    "\x82" "a\x82h\x82n\x82g\x82`\x82y\x82`\x82q\x82" "c\x82R\x82\xCC\x83" "f\x83" "B\x83X\x83N\x82\xF0\n", /* ＢＩＯＨＡＺＡＲＤ３のディスクを */
    "\x83Z\x83" "b\x83g\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* セットしてください。 */
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "\x82\xB1\x82\xCC\x83" "f\x83" "B\x83X\x83N\x82\xCD\x82" "a\x82h\x82n\x82g\x82`\x82y\x82`\x82q\x82" "c\x82R\x82\xCC\n", /* このディスクはＢＩＯＨＡＺＡＲＤ３の */
    "\x83" "f\x83" "B\x83X\x83N\x82\xC5\x82\xCD\x82\xA0\x82\xE8\x82\xDC\x82\xB9\x82\xF1\x81" "B\n", /* ディスクではありません。 */
    "\x82" "a\x82h\x82n\x82g\x82`\x82y\x82`\x82q\x82" "c\x82R\x82\xCC\x83" "f\x83" "B\x83X\x83N\x82\xF0\n", /* ＢＩＯＨＡＺＡＲＤ３のディスクを */
    "\x83Z\x83" "b\x83g\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* セットしてください。 */
    "\n",
    "\n",
  },
  {
    "\x83" "f\x83" "B\x83X\x83N\x82\xF0\x93\xC7\x82\xDD\x8D\x9E\x82\xDF\x82\xDC\x82\xB9\x82\xF1\x82\xC5\x82\xB5\x82\xBD\x81" "B\n", /* ディスクを読み込めませんでした。 */
    "\n",
    "\x82\xAD\x82\xED\x82\xB5\x82\xAD\x82\xCD\x81" "A\x96{\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xF0\x82\xA8\x93\xC7\x82\xDD\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* くわしくは、本体の取扱説明書をお読みください。 */
    "\n",
    "\n",
    "\n",
  },
  {
    "\x83G\x83\x89\x81[\x82\xAA\x94\xAD\x90\xB6\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81" "B\n", /* エラーが発生しました。 */
    "\n",
    "\x96{\x91\xCC\x82\xCC\x83p\x83\x8F\x81[\x83{\x83^\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x93" "d\x8C\xB9\x82\xF0OFF\x82\xC9\x82\xB5\x81" "A\n", /* 本体のパワーボタンを押して電源をOFFにし、 */
    "\x96{\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xCC\x8Ew\x8E\xA6\x82\xC9\x8F]\x82\xC1\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* 本体の取扱説明書の指示に従ってください。 */
    "\n",
    "\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83v\x83\x8D\x83O\x83\x8C\x83" "b\x83V\x83u\x83\x82\x81[\x83h\x82\xC9\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81H\n", /* プログレッシブモードにしますか？ */
    "\x81m\x82\xCD\x82\xA2\x81n\x81@\x82\xA2\x82\xA2\x82\xA6\x81@\n", /* ［はい］　いいえ　 */
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83v\x83\x8D\x83O\x83\x8C\x83" "b\x83V\x83u\x83\x82\x81[\x83h\x82\xC9\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81H\n", /* プログレッシブモードにしますか？ */
    "\x81@\x82\xCD\x82\xA2\x81@\x81m\x82\xA2\x82\xA2\x82\xA6\x81n\n", /* 　はい　［いいえ］ */
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83v\x83\x8D\x83O\x83\x8C\x83" "b\x83V\x83u\x83\x82\x81[\x83h\x82\xC9\x82\xAB\x82\xE8\x82\xA9\x82\xA6\x82\xDC\x82\xB5\x82\xBD\x81" "B\n", /* プログレッシブモードにきりかえました。 */
    "\x82`\x83{\x83^\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B\n", /* Ａボタンを押してください。 */
  },
};

#pragma cplusplus on
extern "C" {
long Dump_num;
long Dump_unk4;
DUMP_GROUP *pDump_group;
}
#pragma cplusplus off

void Dump_work_init(long Num) {
  long i;

  if (Num == 0) {
    Dump_num = 0;
    Dump_unk4 = 0;
    pDump_group = 0;
  } else {
    Dump_num = Num;
    Dump_unk4 = 0;
    pDump_group = Sys_heap_alloc(&Sys_heap, Dump_num * sizeof(DUMP_GROUP));
    for (i = 0; i < Dump_num; i++) {
      pDump_group[i].unk0 = 0;
      pDump_group[i].pSet = 0;
      pDump_group[i].Name[0] = 0;
    }
  }
}

void Dump_work_report(long a) {
  long i;
  long j;
  DUMP_SET *pSet;
  DUMP_ENT *pEnt;

  if (a != 0) {
    for (i = 0; i < Dump_num; i++) {
      pSet = pDump_group[i].pSet;
      if (pSet != 0) {
        DEBUG_PRINT("group %d: %d %s\n", i, pDump_group[i].unk0, pDump_group[i].Name);
        DEBUG_PRINT("set %08x: %d %08x %d\n", pSet, pSet->Num, pSet->pEnt, pSet->unkC);
        for (j = 0; j < pSet->Num; j++) {
          pEnt = &pSet->pEnt[j];
          DEBUG_PRINT("entry %d %08x: %d %d %d\n", j, pEnt, pEnt->unk4, pEnt->unk8, pEnt->unkC);
        }
      }
    }
  }
}

long Dvd_err_ck(long Stat) {
  Sys_work.Flg &= ~SYSF_DVD_ERR;
  switch (Stat) {
  case DVD_STATE_COVER_OPEN:
    Sys_work.Dvd_err = 0;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case DVD_STATE_NO_DISK:
    Sys_work.Dvd_err = 1;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case DVD_STATE_WRONG_DISK:
    Sys_work.Dvd_err = 2;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case DVD_STATE_RETRY:
    Sys_work.Dvd_err = 3;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case DVD_STATE_FATAL_ERROR:
    Sys_work.Dvd_err = 4;
    Sys_work.Flg |= SYSF_DVD_FATAL | SYSF_DVD_ERR;
  }
  return Sys_work.Flg & SYSF_DVD_ERR;
}

void Dvd_err_draw(void) {
  Sys_task_run(10, 30);
}

void Dvd_err_start(void) {
  HSD_VISetBlack(0);
}

void Dvd_err_disp(long Err, long a) {
}

void Dvd_err_end(void) {
}
