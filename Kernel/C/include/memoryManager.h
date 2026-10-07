#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <stddef.h>

#include "memoryInfo.h"

#define MEMORY_MANAGER_STATE_SIZE 4096
#define MEMORY_ALIGNMENT 16

typedef struct MemoryManagerCDT *MemoryManagerADT;

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize);

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate);

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation);

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager);

#endif
