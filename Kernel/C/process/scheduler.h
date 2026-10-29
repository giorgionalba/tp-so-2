#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdbool.h>
#include <stdint.h>

#include "process/process.h"

void scheduler_init(void (*idleEntry)(void), Pid runningPid);

int scheduler_admit(Pid pid);

int scheduler_block(Pid pid);
int scheduler_unblock(Pid pid);
bool scheduler_isBlocked(Pid pid);

int scheduler_setPriority(Pid pid, uint64_t priority);

int scheduler_terminate(Pid pid);

Pid scheduler_getCurrentPid(void);

uint64_t scheduler_yield(uint64_t rsp);

uint64_t schedule(uint64_t rsp);

#endif
