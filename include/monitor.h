#ifndef MONITOR_H
#define MONITOR_H

#include "types.h"

void Init_scheduler(void);
long Prog_execute(long Level, long No);
void Scheduler(void);
void Task_exit(void);
void Task_signal(ulong Level);
void Task_sleep(ulong n);
void Task_suspend(ulong Level);
void Entrance_mess(void);
void Exit_scheduler(void);
void Prog_chain(long No);
void Task_execute(ulong Level, void (*pFunc)(void));
void Task_kill(ulong Level);
void Task_chain(void (*pFunc)(void));
ulong Task_status(ulong Level);

#endif
