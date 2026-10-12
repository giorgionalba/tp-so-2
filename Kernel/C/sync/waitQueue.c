#include <stddef.h>

#include "lib/queue.h"
#include "sync/waitQueue.h"

struct WaitQueueCDT {
	MemoryManagerADT memoryManager;
	QueueADT waiting;
	Blocker blocker;
};

static void *asQueueElement(int64_t process) {
	return (void *) (intptr_t) process;
}

static int64_t asProcess(void *element) {
	return (int64_t) (intptr_t) element;
}

WaitQueueADT createWaitQueue(MemoryManagerADT memoryManager, Blocker blocker) {
	WaitQueueADT waitQueue = allocMemory(memoryManager, sizeof(struct WaitQueueCDT));
	if (waitQueue == NULL)
		return NULL;

	waitQueue->waiting = createQueue(memoryManager);
	if (waitQueue->waiting == NULL) {
		freeMemory(memoryManager, waitQueue);
		return NULL;
	}

	waitQueue->memoryManager = memoryManager;
	waitQueue->blocker = blocker;
	return waitQueue;
}

void destroyWaitQueue(WaitQueueADT waitQueue) {
	if (waitQueue == NULL)
		return;

	destroyQueue(waitQueue->waiting);
	freeMemory(waitQueue->memoryManager, waitQueue);
}

bool waitQueue_blockCurrent(WaitQueueADT waitQueue) {
	void *process = asQueueElement(waitQueue->blocker.currentProcess());
	if (!enqueue(waitQueue->waiting, process))
		return false;

	waitQueue->blocker.blockCurrentProcess();
	removeFromQueue(waitQueue->waiting, process);
	return true;
}

void waitQueue_wakeAll(WaitQueueADT waitQueue) {
	while (!isQueueEmpty(waitQueue->waiting)) {
		int64_t process = asProcess(dequeue(waitQueue->waiting));
		if (waitQueue->blocker.isBlocked(process))
			waitQueue->blocker.wakeProcess(process);
	}
}
