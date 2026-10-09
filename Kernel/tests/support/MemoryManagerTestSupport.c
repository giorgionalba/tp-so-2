#include <stdint.h>
#include <stdlib.h>

#include "support/MemoryManagerTestSupport.h"

#define MISALIGNMENT 1

MemoryManagerADT createMemoryManagerOverFreshMemory(CuTest *const cuTest, size_t managedMemorySize) {
	void *memoryForMemoryManager = malloc(MEMORY_MANAGER_STATE_SIZE);
	if (memoryForMemoryManager == NULL) {
		CuFail(cuTest, "[createMemoryManagerOverFreshMemory] Memory for Memory Manager cannot be null");
	}

	void *managedMemory = malloc(managedMemorySize);
	if (managedMemory == NULL) {
		CuFail(cuTest, "[createMemoryManagerOverFreshMemory] Managed Memory cannot be null");
	}

	return createMemoryManager(memoryForMemoryManager, managedMemory, managedMemorySize);
}

MemoryManagerADT createMemoryManagerOverMisalignedMemory(CuTest *const cuTest, size_t managedMemorySize) {
	void *memoryForMemoryManager = malloc(MEMORY_MANAGER_STATE_SIZE);
	if (memoryForMemoryManager == NULL) {
		CuFail(cuTest, "[createMemoryManagerOverMisalignedMemory] Memory for Memory Manager cannot be null");
	}

	uint8_t *allocatedMemory = malloc(managedMemorySize + MISALIGNMENT);
	if (allocatedMemory == NULL) {
		CuFail(cuTest, "[createMemoryManagerOverMisalignedMemory] Managed Memory cannot be null");
	}

	return createMemoryManager(memoryForMemoryManager, allocatedMemory + MISALIGNMENT, managedMemorySize);
}
