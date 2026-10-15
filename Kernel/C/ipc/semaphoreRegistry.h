#ifndef SEMAPHORE_REGISTRY_H
#define SEMAPHORE_REGISTRY_H

#include <stdbool.h>
#include <stdint.h>

#include "memory/memoryManager.h"
#include "sync/blocker.h"
#include "sync/semaphore.h"

#define MAX_SEMAPHORES 16
#define SEMAPHORE_NAME_CAPACITY 32

typedef struct SemaphoreRegistryCDT *SemaphoreRegistryADT;

SemaphoreRegistryADT createSemaphoreRegistry(MemoryManagerADT memoryManager, Blocker blocker);

void destroySemaphoreRegistry(SemaphoreRegistryADT registry);

bool semaphoreRegistry_open(SemaphoreRegistryADT registry, int64_t process, const char *name, uint64_t initialValue);

SemaphoreADT semaphoreRegistry_find(SemaphoreRegistryADT registry, int64_t process, const char *name);

bool semaphoreRegistry_close(SemaphoreRegistryADT registry, int64_t process, const char *name);

void semaphoreRegistry_releaseAll(SemaphoreRegistryADT registry, int64_t process);

#endif
