#ifndef USER_MEMORY_TEST_SUPPORT
#define USER_MEMORY_TEST_SUPPORT

#include "memory/userMemory.h"
#include "support/CuTest.h"

UserMemoryADT createUserMemoryOverFreshMemory(CuTest *const cuTest);

#endif
