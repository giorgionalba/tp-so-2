#ifndef WAIT_QUEUE_H
#define WAIT_QUEUE_H

#include <stdbool.h>
#include <stdint.h>

#include "memory/memoryManager.h"
#include "sync/blocker.h"

typedef struct WaitQueueCDT *WaitQueueADT;

WaitQueueADT createWaitQueue(MemoryManagerADT memoryManager, Blocker blocker);

void destroyWaitQueue(WaitQueueADT waitQueue);

bool waitQueue_blockCurrent(WaitQueueADT waitQueue);

bool waitQueue_blockUntilWoken(WaitQueueADT waitQueue);

bool waitQueue_wakeOne(WaitQueueADT waitQueue);

bool waitQueue_wakeFirstBlocked(WaitQueueADT waitQueue);

void waitQueue_wakeAll(WaitQueueADT waitQueue);

bool waitQueue_forget(WaitQueueADT waitQueue, int64_t process);

#endif
