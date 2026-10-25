#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include <stddef.h>

#include "process/process.h"

#define MAX_PROCESSES 64

void processTable_init(void);

ProcessControlBlock *processTable_reserve(Pid pid);

ProcessControlBlock *processTable_find(Pid pid);

ProcessControlBlock *processTable_findAlive(Pid pid);

ProcessControlBlock *processTable_at(size_t index);

void processTable_release(ProcessControlBlock *process);

#endif
