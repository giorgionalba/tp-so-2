#include <stddef.h>

#include "lib/queue.h"
#include "sync/processElement.h"
#include "sync/waitQueue.h"

struct WaitQueueCDT {
	MemoryManagerADT memoryManager;
	QueueADT waiting;
	QueueADT woken;
	Blocker blocker;
};

WaitQueueADT createWaitQueue(MemoryManagerADT memoryManager, Blocker blocker) {
	WaitQueueADT waitQueue = allocMemory(memoryManager, sizeof(struct WaitQueueCDT));
	if (waitQueue == NULL)
		return NULL;

	waitQueue->waiting = createQueue(memoryManager);
	waitQueue->woken = createQueue(memoryManager);
	if (waitQueue->waiting == NULL || waitQueue->woken == NULL) {
		destroyQueue(waitQueue->waiting);
		destroyQueue(waitQueue->woken);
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
	destroyQueue(waitQueue->woken);
	freeMemory(waitQueue->memoryManager, waitQueue);
}

static void *currentProcessElement(WaitQueueADT waitQueue) {
	return processAsQueueElement(waitQueue->blocker.currentProcess());
}

static bool wakeIfBlocked(WaitQueueADT waitQueue, void *element) {
	int64_t process = queueElementAsProcess(element);
	if (!waitQueue->blocker.isBlocked(process))
		return false;

	waitQueue->blocker.wakeProcess(process);
	return true;
}

bool waitQueue_blockCurrent(WaitQueueADT waitQueue) {
	void *process = currentProcessElement(waitQueue);
	if (!enqueue(waitQueue->waiting, process))
		return false;

	waitQueue->blocker.blockCurrentProcess();
	removeFromQueue(waitQueue->waiting, process);
	return true;
}

bool waitQueue_blockUntilWoken(WaitQueueADT waitQueue) {
	void *process = currentProcessElement(waitQueue);
	if (!enqueue(waitQueue->waiting, process))
		return false;

	while (isInQueue(waitQueue->waiting, process))
		waitQueue->blocker.blockCurrentProcess();

	removeFromQueue(waitQueue->woken, process);
	return true;
}

bool waitQueue_wakeOne(WaitQueueADT waitQueue) {
	void *process;
	if (!moveFirstToQueue(waitQueue->waiting, waitQueue->woken, &process))
		return false;

	wakeIfBlocked(waitQueue, process);
	return true;
}

bool waitQueue_wakeFirstBlocked(WaitQueueADT waitQueue) {
	while (!isQueueEmpty(waitQueue->waiting)) {
		if (wakeIfBlocked(waitQueue, dequeue(waitQueue->waiting)))
			return true;
	}
	return false;
}

void waitQueue_wakeAll(WaitQueueADT waitQueue) {
	while (!isQueueEmpty(waitQueue->waiting))
		wakeIfBlocked(waitQueue, dequeue(waitQueue->waiting));
}

bool waitQueue_forget(WaitQueueADT waitQueue, int64_t process) {
	void *element = processAsQueueElement(process);

	removeFromQueue(waitQueue->waiting, element);
	return removeFromQueue(waitQueue->woken, element);
}
