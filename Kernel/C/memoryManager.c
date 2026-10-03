#include "memoryManager.h"

typedef struct MemoryManagerCDT {
	char *start;
	char *nextAddress;
	char *end;
} MemoryManagerCDT;

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize) {
	MemoryManagerADT memoryManager = memoryForMemoryManager;

	memoryManager->start = managedMemory;
	memoryManager->nextAddress = managedMemory;
	memoryManager->end = (char *) managedMemory + managedMemorySize;
	return memoryManager;
}

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate) {
	if (memoryToAllocate > (size_t) (memoryManager->end - memoryManager->nextAddress))
		return NULL;

	char *allocation = memoryManager->nextAddress;

	memoryManager->nextAddress += memoryToAllocate;

	return (void *) allocation;
}

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation) {
}

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager) {
	MemoryInfo info;

	info.total = memoryManager->end - memoryManager->start;
	info.used = memoryManager->nextAddress - memoryManager->start;
	info.free = memoryManager->end - memoryManager->nextAddress;
	return info;
}
