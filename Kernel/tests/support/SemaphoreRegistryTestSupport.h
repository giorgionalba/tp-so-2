#ifndef SEMAPHORE_REGISTRY_TEST_SUPPORT
#define SEMAPHORE_REGISTRY_TEST_SUPPORT

#include "ipc/semaphoreRegistry.h"
#include "support/CuTest.h"

SemaphoreRegistryADT createSemaphoreRegistryOverFreshMemory(CuTest *const cuTest);

#endif
