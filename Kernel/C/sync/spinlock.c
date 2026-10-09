#include "sync/spinlock.h"

void spinlockInit(Spinlock *lock) {
	*lock = SPINLOCK_FREE;
}

InterruptState spinlockAcquire(Spinlock *lock) {
	InterruptState previousState = saveInterruptStateAndDisable();

	while (atomicExchange(lock, SPINLOCK_TAKEN) == SPINLOCK_TAKEN)
		;

	return previousState;
}

void spinlockRelease(Spinlock *lock, InterruptState state) {
	*lock = SPINLOCK_FREE;
	restoreInterruptState(state);
}
