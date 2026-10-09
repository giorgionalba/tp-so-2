#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <stdint.h>

#include "memory/memoryManager.h"
#include "process/process.h"
#include "processAbi.h"

void processManager_init(MemoryManagerADT memoryManager);

Pid processManager_create(const char *name, ProcessMain main, uint64_t argc, char *const argv[]);

int processManager_wait(Pid childPid, int64_t *exitCode);

void processManager_exitCurrent(int64_t exitCode);

int processManager_kill(Pid pid);

int processManager_block(Pid pid);

int processManager_unblock(Pid pid);

#endif
