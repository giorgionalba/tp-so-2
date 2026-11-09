#include "support/MemoryManagerTestSupport.h"
#include "support/UserMemoryTestSupport.h"

#define USER_MEMORY_SIZE 0x8000

UserMemoryADT createUserMemoryOverFreshMemory(CuTest *const cuTest) {
	return createUserMemory(createMemoryManagerOverFreshMemory(cuTest, USER_MEMORY_SIZE), NO_RESERVED_MEMORY);
}
