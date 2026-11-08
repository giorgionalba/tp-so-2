#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include <stddef.h>

#include "process/process.h"

void processTable_init(void);

ProcessControlBlock *processTable_reserve(Pid pid);

ProcessControlBlock *processTable_find(Pid pid);

ProcessControlBlock *processTable_findAlive(Pid pid);

WaitNode *processTable_waitNodeOf(Pid pid);

ProcessControlBlock *processTable_at(size_t index);

void processTable_release(ProcessControlBlock *process);

#endif
