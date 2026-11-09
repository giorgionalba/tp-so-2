#ifndef USER_MEMORY_H
#define USER_MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "memory/memoryManager.h"

typedef struct UserMemoryCDT *UserMemoryADT;

UserMemoryADT createUserMemory(MemoryManagerADT memoryManager, size_t reservedBytes);

void *userMemory_alloc(UserMemoryADT userMemory, int64_t owner, size_t size);

bool userMemory_free(UserMemoryADT userMemory, int64_t owner, void *allocation);

void userMemory_releaseAll(UserMemoryADT userMemory, int64_t owner);

MemoryInfo userMemory_getInfo(const UserMemoryADT userMemory);

#endif
