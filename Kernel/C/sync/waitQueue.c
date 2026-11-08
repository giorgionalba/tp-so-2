#include <stddef.h>

#include "sync/waitList.h"
#include "sync/waitQueue.h"

struct WaitQueueCDT {
	MemoryManagerADT memoryManager;
	WaitList waiting;
	WaitList woken;
	Blocker blocker;
};

WaitQueueADT createWaitQueue(MemoryManagerADT memoryManager, Blocker blocker) {
	WaitQueueADT waitQueue = allocMemory(memoryManager, sizeof(struct WaitQueueCDT));
	if (waitQueue == NULL)
		return NULL;

	waitList_init(&waitQueue->waiting);
	waitList_init(&waitQueue->woken);
	waitQueue->memoryManager = memoryManager;
	waitQueue->blocker = blocker;
	return waitQueue;
}

static void detachAll(WaitList *list) {
	while (waitList_takeFirst(list) != NULL)
		;
}

void destroyWaitQueue(WaitQueueADT waitQueue) {
	if (waitQueue == NULL)
		return;

	detachAll(&waitQueue->waiting);
	detachAll(&waitQueue->woken);
	freeMemory(waitQueue->memoryManager, waitQueue);
}

static WaitNode *enqueueTheCurrentProcess(WaitQueueADT waitQueue) {
	int64_t process = waitQueue->blocker.currentProcess();
	WaitNode *node = waitQueue->blocker.waitNodeOf(process);
	if (node == NULL)
		return NULL;

	node->process = process;
	waitList_append(&waitQueue->waiting, node);
	return node;
}

static bool wakeIfBlocked(WaitQueueADT waitQueue, const WaitNode *node) {
	if (!waitQueue->blocker.isBlocked(node->process))
		return false;

	waitQueue->blocker.wakeProcess(node->process);
	return true;
}

bool waitQueue_blockCurrent(WaitQueueADT waitQueue) {
	WaitNode *node = enqueueTheCurrentProcess(waitQueue);
	if (node == NULL)
		return false;

	waitQueue->blocker.blockCurrentProcess();
	waitList_detach(node);
	return true;
}

bool waitQueue_blockUntilWoken(WaitQueueADT waitQueue) {
	WaitNode *node = enqueueTheCurrentProcess(waitQueue);
	if (node == NULL)
		return false;

	while (waitList_holds(&waitQueue->waiting, node))
		waitQueue->blocker.blockCurrentProcess();

	waitList_detach(node);
	return true;
}

bool waitQueue_wakeOne(WaitQueueADT waitQueue) {
	WaitNode *node = waitList_takeFirst(&waitQueue->waiting);
	if (node == NULL)
		return false;

	waitList_append(&waitQueue->woken, node);
	wakeIfBlocked(waitQueue, node);
	return true;
}

bool waitQueue_wakeFirstBlocked(WaitQueueADT waitQueue) {
	WaitNode *node;
	while ((node = waitList_takeFirst(&waitQueue->waiting)) != NULL) {
		if (wakeIfBlocked(waitQueue, node))
			return true;
	}
	return false;
}

void waitQueue_wakeAll(WaitQueueADT waitQueue) {
	WaitNode *node;
	while ((node = waitList_takeFirst(&waitQueue->waiting)) != NULL)
		wakeIfBlocked(waitQueue, node);
}

bool waitQueue_forget(WaitQueueADT waitQueue, int64_t process) {
	WaitNode *node = waitQueue->blocker.waitNodeOf(process);
	if (node == NULL)
		return false;

	bool wasWoken = waitList_holds(&waitQueue->woken, node);
	if (wasWoken || waitList_holds(&waitQueue->waiting, node))
		waitList_detach(node);
	return wasWoken;
}
