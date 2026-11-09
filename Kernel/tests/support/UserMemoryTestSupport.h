#ifndef USER_MEMORY_TEST_SUPPORT
#define USER_MEMORY_TEST_SUPPORT

#include "memory/userMemory.h"
#include "support/CuTest.h"

#define NO_RESERVED_MEMORY 0

UserMemoryADT createUserMemoryOverFreshMemory(CuTest *const cuTest);

#endif
