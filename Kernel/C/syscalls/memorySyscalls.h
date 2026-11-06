#ifndef MEMORY_SYSCALLS_H
#define MEMORY_SYSCALLS_H

#include "memory/memoryManager.h"
#include "memory/userMemory.h"

void registerMemorySyscalls(MemoryManagerADT memoryManager, UserMemoryADT userMemory);

#endif
