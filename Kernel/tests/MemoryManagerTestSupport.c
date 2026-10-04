#include <stdlib.h>

#include "MemoryManagerTestSupport.h"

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
