#include "types.h"
#include "main_work.h"
#include "os_types.h"
#include "os_func.h"
#include "moji.h"
#include "debug_print.h"
#include "game_work.h"
#include "libgte.h"
#include "game_data.h"
#include "screens.h"
#include "stage.h"
#include "misc_bgm.h"
#include "mojidisp.h"
#include "gearbox.h"
#include "select.h"
#include "trans.h"
#include "mem_card.h"
#include "diedemo.h"

/* Task control. Each task runs in an OS thread of its own; the monitor thread suspends, cancels
   and resumes them when a task sleeps, exits or is replaced. */

void OSCancelThread(struct OSThread *thread);
long OSDisableScheduler(void);
long OSEnableScheduler(void);

typedef struct MON_TASK {
  ushort Status;          /* 0x00 */
  short Sleep_ctr;        /* 0x02 */
  void (*pFunc)(void);    /* 0x04 */
  long Created;           /* 0x08 */
  OSThread *pThread;      /* 0x0C */
  void *pStack;           /* 0x10 */
  ulong Stack_size;       /* 0x14 */
} MON_TASK;

typedef struct MON_TASK_WORK {
  long unk0;              /* 0x00 */
  MON_TASK Task[3];       /* 0x04 */
  MON_TASK *pCtcb;        /* 0x4C */
} MON_TASK_WORK;

typedef struct PROG_BIN {
  char *pName;
  void (*pFunc)(void);
  void (*pInit)(void);
} PROG_BIN;

void Task_sleep(ulong n);
void Task_exit(void);
void Task_execute(ulong Level, void (*pFunc)(void));
void Task_kill(ulong Level);
void Task_chain(void (*pFunc)(void));

PROG_BIN Prog_bin_tbl[] = {
  { "bio19/prog/bin/title.bin", Title, Title_work_clr },
  { "bio19/prog/bin/warning.bin", Warning, Prog_init_non },
  { "bio19/prog/bin/mem_card.bin", Mem_card, Mem_card_init },
  { "bio19/prog/bin/diedemo.bin", Die_demo, Die_demo_init },
  { "bio19/prog/bin/option.bin", Config_main, Prog_init_non },
  { "bio19/prog/bin/opening.bin", Opening_main, Prog_init_non },
  { "bio19/prog/bin/select.bin", Sel_main, Prog_init_non },
  { "bio19/prog/bin/jill_sel.bin", Jill_sel, Prog_init_non },
  { "bio19/prog/bin/result.bin", Result_main, Prog_init_non },
  { "bio19/prog/bin/ending.bin", Ending, Prog_init_non },
  { "bio19/prog/bin/epilog.bin", Epilog, Prog_init_non },
  { "bio19/prog/bin/staff_r.bin", Staff_roll, Prog_init_non },
  { "bio19/prog/bin/pc_sys.bin", Computer_main, Prog_init_non },
  { "bio19/prog/bin/ltsout.bin", Ltsout_main, Prog_init_non },
  { "bio19/prog/bin/r214_ol.bin", R214_ol_main, Prog_init_non },
  { "bio19/prog/bin/musicbox.bin", Musicbox, Prog_init_non },
  { "bio19/prog/bin/gearbox.bin", Gearbox, Prog_init_non },
  { "bio19/prog/bin/stage1.bin", Stage1_set, Prog_init_non },
  { "bio19/prog/bin/stage2.bin", Stage2_set, Prog_init_non },
  { "bio19/prog/bin/stage3.bin", Stage3_set, Prog_init_non },
  { "bio19/prog/bin/stage4.bin", Stage4_set, Prog_init_non },
  { "bio19/prog/bin/stage5.bin", Stage5_set, Prog_init_non },
  { "bio19/prog/bin/stage6.bin", Stage6_set, Prog_init_non },
  { "bio19/prog/bin/stage7.bin", Stage7_set, Prog_init_non },
};

uchar Mon_stack[0x4000];
MON_TASK Main_task;       /* the main thread, seen as a task */
OSThread Task_thread[3];
MON_TASK_WORK Task_work;
OSThread Mon_thread;

OSThread *Cancel_thread;  /* thread for the monitor to cancel */
OSThread *Suspend_thread; /* thread for the monitor to suspend */
OSThread *Next_thread;    /* thread for the monitor to resume */
OSThread *Main_thread;
ulong Mon_flg;            /* bit 0: Init_scheduler has run */

/* Top of task 0's stack; each next task's stack top is 0x8000 lower. */
#define TASK_STACK ((uchar *)((ulong)((uchar *)WORK_TOP + 0x4000) + 0x16000))

/* Hands over from task pFrom to thread pTo through the monitor thread. */
#define TASK_SWITCH(pFrom, pTo)          \
  {                                      \
    OSThread *pNext = pTo;               \
    Next_thread = pNext;                 \
    switch ((pFrom)->Status) {           \
    case 0x10:                           \
      (pFrom)->Status = 0;               \
      (pFrom)->Created = 0;              \
    case 2:                              \
      Cancel_thread = (pFrom)->pThread;  \
      Suspend_thread = 0;                \
      break;                             \
    default:                             \
      Suspend_thread = (pFrom)->pThread; \
      Cancel_thread = 0;                 \
      break;                             \
    }                                    \
    OSResumeThread(&Mon_thread);         \
  }

/* A task that shows two lines of text per page for three seconds each (three pages, in the
   current language), with Main+0x25B set while it runs. */
void Entrance_mess(void) {
  long Base;
  ulong i;
  uchar *pMes0;
  uchar *pMes1;
  ulong Start;
  ulong Now;
  ulong Wait;
  ulong End;

  Main.Warning_flg = 1;
  switch (G.Byte_2115) {
    case 0:
      Base = 0x28;
      break;
    case 1:
      Base = 0x30;
      break;
    case 2:
      Base = 0x38;
      break;
    case 3:
      Base = 0x40;
      break;
  }
  Wait = 180;
  End = 6;
  i = 0;
  pMes0 = mess_u_data + mess_u_ofs[Base + i];
  pMes1 = mess_u_data + mess_u_ofs[Base + i + 1];
  Start = VSync(-1);
  while (1) {
    Now = VSync(-1);
    if (Now - Start > Wait) {
      i += 2;
      if (i == End) {
        break;
      }
      pMes0 = mess_u_data + mess_u_ofs[Base + i];
      pMes1 = mess_u_data + mess_u_ofs[Base + i + 1];
      Mess_print(34, 185, pMes0, 0x100);
      Mess_print(34, 201, pMes1, 0x100);
      Task_sleep(1);
      Start = VSync(-1);
    }
    Mess_print(34, 185, pMes0, 0x100);
    Mess_print(34, 201, pMes1, 0x100);
    Task_sleep(1);
  }
  Main.Warning_flg = 0;
  Task_exit();
}

void Monitor_thread(void) {
  while (1) {
    if (Cancel_thread != 0) {
      OSCancelThread(Cancel_thread);
    } else {
      OSSuspendThread(Suspend_thread);
    }
    if (Next_thread != 0) {
      OSResumeThread(Next_thread);
    }
    OSSuspendThread(&Mon_thread);
  }
}

void Init_scheduler(void) {
  long i = 0;

  Mon_flg |= 1;
  Main_thread = OSGetCurrentThread();
  do {
    Task_work.Task[i].Status = 0;
    Task_work.Task[i].Sleep_ctr = 0;
    Task_work.Task[i].pFunc = 0;
    Task_work.Task[i].Created = 0;
    Task_work.Task[i].pThread = &Task_thread[i];
    i++;
  } while (i < 3);
  Main_task.Status = 0;
  Main_task.Sleep_ctr = 0;
  Main_task.pThread = Main_thread;
  Main_task.Created = 0;
  Task_work.Task[0].pStack = TASK_STACK;
  Task_work.Task[0].Stack_size = 0x8000;
  Task_work.Task[1].pStack = TASK_STACK - 0x8000;
  Task_work.Task[1].Stack_size = 0x8000;
  Task_work.Task[2].pStack = (uchar *)((ulong)(TASK_STACK - 0x8000) - 0x8000);
  Task_work.Task[2].Stack_size = 0x6000;
  OSCreateThread(&Mon_thread, Monitor_thread, 0, Mon_stack + 0x4000, 0x4000, 12, 1);
}

void Exit_scheduler(void) {
  long i;
  long Level;

  i = 0;
  if (Mon_flg & 1) {
    do {
      Task_kill(i);
      i++;
    } while (i < 3);
    Level = OSDisableInterrupts();
    OSDisableScheduler();
    OSCancelThread(&Mon_thread);
    OSEnableScheduler();
    OSRestoreInterrupts(Level);
  }
  Mon_flg = 0;
}

void Scheduler(void) {
  MON_TASK *pTask;

  pTask = Task_work.Task;
  do {
    Task_work.pCtcb = pTask;
    switch (pTask->Status) {
      case 2:
        pTask->Created = OSCreateThread(pTask->pThread, pTask->pFunc, 0, pTask->pStack, pTask->Stack_size, 24, 1);
        goto run;
      case 1:
        if (--pTask->Sleep_ctr > 0) {
          break;
        }
      case 4:
      run:
        pTask->Status = 0x7F;
        if (pTask->Created == 1) {
          TASK_SWITCH(&Main_task, pTask->pThread);
        }
        if (pTask->Status == 4 && OSIsThreadTerminated(pTask->pThread) == 1) {
          pTask->Created = 0;
          pTask->Status = 0;
        }
        break;
    }
    pTask++;
  } while (pTask < &Task_work.Task[3]);
  Task_work.pCtcb = &Main_task;
}

long Prog_execute(long Level, long No) {
  long Ret = 1;

  DEBUG_PRINT("%d %d\n", Level, No);
  Prog_bin_tbl[No].pInit();
  Task_execute(Level, Prog_bin_tbl[No].pFunc);
  return Ret;
}

void Prog_chain(long No) {
  DEBUG_PRINT("%d\n", No);
  Prog_bin_tbl[No].pInit();
  Task_chain(Prog_bin_tbl[No].pFunc);
}

void Task_execute(ulong Level, void (*pFunc)(void)) {
  long Level_int;

  DEBUG_PRINT("%d %x\n", Level, pFunc);
  Task_work.Task[Level].pFunc = pFunc;
  Task_work.Task[Level].Status = 2;
  if (Task_work.Task[Level].Created == 1) {
    Level_int = OSDisableInterrupts();
    OSDisableScheduler();
    OSCancelThread(Task_work.Task[Level].pThread);
    OSEnableScheduler();
    OSRestoreInterrupts(Level_int);
  }
}

void Task_sleep(ulong n) {
  MON_TASK *pTask = Task_work.pCtcb;

  pTask->Sleep_ctr = n;
  pTask->Status = 1;
  if (pTask->Created == 1) {
    TASK_SWITCH(pTask, Main_thread);
  }
}

void Task_exit(void) {
  MON_TASK *pTask = Task_work.pCtcb;

  if (pTask->Created == 1) {
    pTask->Status = 0x10;
    TASK_SWITCH(pTask, Main_thread);
  } else {
    pTask->Status = 0;
  }
}

void Task_kill(ulong Level) {
  MON_TASK *pTask = &Task_work.Task[Level];

  if (pTask->Created == 1) {
    if (pTask->Status != 0 || pTask->Status != 0x10) {
      pTask->Status = 0x10;
      Next_thread = 0;
      switch (pTask->Status) {
        case 0x10:
          pTask->Status = 0;
          pTask->Created = 0;
        case 2:
          Cancel_thread = pTask->pThread;
          Suspend_thread = 0;
          break;
        default:
          Suspend_thread = pTask->pThread;
          Cancel_thread = 0;
          break;
      }
      OSResumeThread(&Mon_thread);
    }
  }
}

void Task_chain(void (*pFunc)(void)) {
  MON_TASK *pTask;
  long i;

  pTask = Task_work.pCtcb;
  if (pTask == &Main_task) {
    pTask = Task_work.Task;
    for (i = 0; i < 3; i++) {
      pTask = &Task_work.Task[i];
      if (pTask->Created == 0) {
        break;
      }
    }
  }
  pTask->Status = 2;
  pTask->pFunc = pFunc;
  if (pTask->Created == 1) {
    TASK_SWITCH(pTask, Main_thread);
  }
}

void Task_suspend(ulong Level) {
  Task_work.Task[Level].Status |= 0x40;
}

void Task_signal(ulong Level) {
  Task_work.Task[Level].Status &= ~0x40;
}

ulong Task_status(ulong Level) {
  return Task_work.Task[Level].Status;
}
