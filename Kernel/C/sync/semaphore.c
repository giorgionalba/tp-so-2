#include <stddef.h>

#include "sync/semaphore.h"
#include "sync/spinlock.h"
#include "sync/waitQueue.h"

struct SemaphoreCDT {
	MemoryManagerADT memoryManager;
	Spinlock lock;
	uint64_t value;
	WaitQueueADT waiting;
};

static bool takeToken(SemaphoreADT semaphore) {
	InterruptState lockState = spinlockAcquire(&semaphore->lock);
	bool taken = semaphore->value > 0;

	if (taken)
		semaphore->value--;

	spinlockRelease(&semaphore->lock, lockState);
	return taken;
}

static bool waitWithInterruptsDisabled(SemaphoreADT semaphore) {
	return takeToken(semaphore) || waitQueue_blockUntilWoken(semaphore->waiting);
}

static void grantOrIncrement(SemaphoreADT semaphore) {
	if (!waitQueue_wakeOne(semaphore->waiting))
		semaphore->value++;
}

SemaphoreADT createSemaphore(MemoryManagerADT memoryManager, Blocker blocker, uint64_t initialValue) {
	SemaphoreADT semaphore = allocMemory(memoryManager, sizeof(struct SemaphoreCDT));
	if (semaphore == NULL)
		return NULL;

	semaphore->waiting = createWaitQueue(memoryManager, blocker);
	if (semaphore->waiting == NULL) {
		freeMemory(memoryManager, semaphore);
		return NULL;
	}

	semaphore->memoryManager = memoryManager;
	semaphore->value = initialValue;
	spinlockInit(&semaphore->lock);
	return semaphore;
}

void destroySemaphore(SemaphoreADT semaphore) {
	if (semaphore == NULL)
		return;

	destroyWaitQueue(semaphore->waiting);
	freeMemory(semaphore->memoryManager, semaphore);
}

bool semaphore_wait(SemaphoreADT semaphore) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool waited = waitWithInterruptsDisabled(semaphore);
	restoreInterruptState(previousState);
	return waited;
}

void semaphore_post(SemaphoreADT semaphore) {
	InterruptState lockState = spinlockAcquire(&semaphore->lock);
	grantOrIncrement(semaphore);
	spinlockRelease(&semaphore->lock, lockState);
}

void semaphore_forget(SemaphoreADT semaphore, int64_t process) {
	InterruptState lockState = spinlockAcquire(&semaphore->lock);
	if (waitQueue_forget(semaphore->waiting, process))
		grantOrIncrement(semaphore);
	spinlockRelease(&semaphore->lock, lockState);
}
