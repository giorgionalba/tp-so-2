#include <stddef.h>

#include "lib/queue.h"
#include "sync/processElement.h"
#include "sync/waitQueue.h"

struct WaitQueueCDT {
	MemoryManagerADT memoryManager;
	QueueADT waiting;
	Blocker blocker;
};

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

static void *currentProcessElement(WaitQueueADT waitQueue) {
	return processAsQueueElement(waitQueue->blocker.currentProcess());
}

static void wakeIfBlocked(WaitQueueADT waitQueue, void *element) {
	int64_t process = queueElementAsProcess(element);
	if (waitQueue->blocker.isBlocked(process))
		waitQueue->blocker.wakeProcess(process);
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
	return true;
}

bool waitQueue_wakeOne(WaitQueueADT waitQueue) {
	if (isQueueEmpty(waitQueue->waiting))
		return false;

	wakeIfBlocked(waitQueue, dequeue(waitQueue->waiting));
	return true;
}

void waitQueue_wakeAll(WaitQueueADT waitQueue) {
	while (!isQueueEmpty(waitQueue->waiting))
		wakeIfBlocked(waitQueue, dequeue(waitQueue->waiting));
}

void waitQueue_forget(WaitQueueADT waitQueue, int64_t process) {
	removeFromQueue(waitQueue->waiting, processAsQueueElement(process));
}
