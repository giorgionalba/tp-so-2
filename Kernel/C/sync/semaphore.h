#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include <stdbool.h>
#include <stdint.h>

#include "memory/memoryManager.h"
#include "sync/blocker.h"

typedef struct SemaphoreCDT *SemaphoreADT;

SemaphoreADT createSemaphore(MemoryManagerADT memoryManager, Blocker blocker, uint64_t initialValue);

void destroySemaphore(SemaphoreADT semaphore);

bool semaphore_wait(SemaphoreADT semaphore);

void semaphore_post(SemaphoreADT semaphore);

void semaphore_forget(SemaphoreADT semaphore, int64_t process);

#endif
