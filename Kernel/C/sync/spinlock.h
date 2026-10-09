#ifndef SPINLOCK_H
#define SPINLOCK_H

#include "arch/cpu.h"

#define SPINLOCK_FREE 0
#define SPINLOCK_TAKEN 1

typedef volatile int Spinlock;

void spinlockInit(Spinlock *lock);

InterruptState spinlockAcquire(Spinlock *lock);

void spinlockRelease(Spinlock *lock, InterruptState state);

#endif
