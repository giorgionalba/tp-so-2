#ifndef SYSCALL_HANDLERS_H
#define SYSCALL_HANDLERS_H

#include "drivers/lineInput.h"
#include "ipc/pipeRegistry.h"
#include "ipc/semaphoreRegistry.h"
#include "memory/memoryManager.h"
#include "memory/userMemory.h"

void initializeSyscalls(MemoryManagerADT memoryManager, UserMemoryADT userMemory, LineInputADT keyboardLine, PipeRegistryADT pipeRegistry, SemaphoreRegistryADT semaphoreRegistry);

#endif
