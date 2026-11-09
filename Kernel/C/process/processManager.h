#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ipc/pipeRegistry.h"
#include "ipc/semaphoreRegistry.h"
#include "memory/memoryManager.h"
#include "memory/userMemory.h"
#include "process/process.h"
#include "processAbi.h"
#include "processInfo.h"

void processManager_init(MemoryManagerADT memoryManager, UserMemoryADT userMemory, PipeRegistryADT pipeRegistry, SemaphoreRegistryADT semaphoreRegistry);

bool processManager_prepareShell(void (*entry)(void), uint64_t *context);

uint64_t processManager_shellInitialStackPointer(void);

Pid processManager_create(const ProcessRequest *request);

int processManager_wait(Pid childPid, int64_t *exitCode);

void processManager_exitCurrent(int64_t exitCode);

int processManager_kill(Pid pid);

int processManager_killForeground(void);

int processManager_block(Pid pid);

int processManager_unblock(Pid pid);

size_t processManager_list(ProcessInfo *buffer, size_t capacity);

bool processManager_isForeground(Pid pid);

int processManager_setFontColor(Pid pid, uint32_t color);

uint32_t processManager_fontColorOf(Pid pid);

#endif
