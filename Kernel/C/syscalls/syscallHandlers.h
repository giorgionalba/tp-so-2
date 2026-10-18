#ifndef SYSCALL_HANDLERS_H
#define SYSCALL_HANDLERS_H

#include "ipc/pipeRegistry.h"
#include "ipc/semaphoreRegistry.h"
#include "memory/memoryManager.h"

void initializeSyscalls(MemoryManagerADT memoryManager, PipeRegistryADT pipeRegistry, SemaphoreRegistryADT semaphoreRegistry);

#endif
