#ifndef SYSCALL_HANDLERS_H
#define SYSCALL_HANDLERS_H

#include "ipc/pipeRegistry.h"
#include "memory/memoryManager.h"

void initializeSyscalls(MemoryManagerADT memoryManager, PipeRegistryADT pipeRegistry);

#endif
