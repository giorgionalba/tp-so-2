#include "support/BlockerFake.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/PipeRegistryTestSupport.h"

#define PIPE_REGISTRY_MEMORY_SIZE 0x10000

PipeRegistryADT createPipeRegistryOverFreshMemory(CuTest *const cuTest) {
	return createPipeRegistry(createMemoryManagerOverFreshMemory(cuTest, PIPE_REGISTRY_MEMORY_SIZE), blockerFake());
}
