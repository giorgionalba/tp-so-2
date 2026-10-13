#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ipc/pipeRegistry.h"
#include "memory/memoryManager.h"
#include "process/process.h"
#include "processAbi.h"
#include "processInfo.h"

void processManager_init(MemoryManagerADT memoryManager, PipeRegistryADT pipeRegistry);

Pid processManager_create(const char *name, ProcessMain main, uint64_t argc, char *const argv[], bool foreground, uint64_t stdinFd, uint64_t stdoutFd);

int processManager_wait(Pid childPid, int64_t *exitCode);

void processManager_exitCurrent(int64_t exitCode);

int processManager_kill(Pid pid);

int processManager_killForeground(void);

int processManager_block(Pid pid);

int processManager_unblock(Pid pid);

size_t processManager_list(ProcessInfo *buffer, size_t capacity);

bool processManager_isForeground(Pid pid);

IoTarget processManager_ioTargetOf(Pid pid, uint64_t fd);

PipeADT processManager_pipeOf(Pid pid, uint64_t fd);

int64_t processManager_openPipe(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn);

int processManager_closeDescriptor(Pid pid, uint64_t fd);

#endif
