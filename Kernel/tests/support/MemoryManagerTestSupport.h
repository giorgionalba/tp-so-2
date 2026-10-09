#ifndef MEMORY_MANAGER_TEST_SUPPORT
#define MEMORY_MANAGER_TEST_SUPPORT

#include <stddef.h>

#include "memory/memoryManager.h"
#include "support/CuTest.h"

#define MANAGED_MEMORY_SIZE 20480

MemoryManagerADT createMemoryManagerOverFreshMemory(CuTest *const cuTest, size_t managedMemorySize);

MemoryManagerADT createMemoryManagerOverMisalignedMemory(CuTest *const cuTest, size_t managedMemorySize);

#endif
