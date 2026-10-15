#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>

#include "memory/memoryManager.h"

typedef struct QueueCDT *QueueADT;

QueueADT createQueue(MemoryManagerADT memoryManager);

void destroyQueue(QueueADT queue);

bool enqueue(QueueADT queue, void *element);

void *dequeue(QueueADT queue);

bool removeFromQueue(QueueADT queue, void *element);

bool isInQueue(QueueADT queue, void *element);

bool isQueueEmpty(QueueADT queue);

#endif
