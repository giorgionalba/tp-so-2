#ifndef MEMORY_MANAGER_H
#define MEMORY_MANAGER_H

#include <stddef.h>

#define MEMORY_MANAGER_STATE_SIZE 4096

typedef struct MemoryManagerCDT *MemoryManagerADT;

typedef struct {
	size_t total;
	size_t used;
	size_t free;
} MemoryInfo;

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize);

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate);

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation);

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager);

#endif
