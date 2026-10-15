#include "support/BlockerFake.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"

#define SEMAPHORE_REGISTRY_MEMORY_SIZE 0x8000

SemaphoreRegistryADT createSemaphoreRegistryOverFreshMemory(CuTest *const cuTest) {
	return createSemaphoreRegistry(createMemoryManagerOverFreshMemory(cuTest, SEMAPHORE_REGISTRY_MEMORY_SIZE), blockerFake());
}
