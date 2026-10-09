#include <stdbool.h>
#include <stddef.h>

#include "arch/cpu.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "sync/spinlock.h"
#include "sync/SpinlockTest.h"

#define BUSY_ATTEMPTS 3

void testNewLockIsFree(CuTest *const cuTest);
void testAcquireTakesTheLock(CuTest *const cuTest);
void testReleaseFreesTheLock(CuTest *const cuTest);
void testAcquireDisablesInterrupts(CuTest *const cuTest);
void testReleaseRestoresEnabledInterrupts(CuTest *const cuTest);
void testReleaseKeepsDisabledInterruptsDisabled(CuTest *const cuTest);
void testAcquireRetriesWhileTheLockIsBusy(CuTest *const cuTest);
void testLockCanBeAcquiredAgainAfterRelease(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const size_t TestQuantity = 8;
static const Test SpinlockTests[] = {
	testNewLockIsFree,
	testAcquireTakesTheLock,
	testReleaseFreesTheLock,
	testAcquireDisablesInterrupts,
	testReleaseRestoresEnabledInterrupts,
	testReleaseKeepsDisabledInterruptsDisabled,
	testAcquireRetriesWhileTheLockIsBusy,
	testLockCanBeAcquiredAgainAfterRelease};

static inline void givenAFreeLock(Spinlock *lock, bool interruptsEnabled);

static inline InterruptState whenTheLockIsAcquired(Spinlock *lock);
static inline void whenTheLockIsReleased(Spinlock *lock, InterruptState state);

static inline void thenTheLockIsTaken(CuTest *const cuTest, Spinlock *lock);
static inline void thenTheLockIsFree(CuTest *const cuTest, Spinlock *lock);
static inline void thenInterruptsAreEnabled(CuTest *const cuTest, bool expected);

CuSuite *getSpinlockTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, SpinlockTests[i]);

	return suite;
}

void testNewLockIsFree(CuTest *const cuTest) {
	Spinlock lock = SPINLOCK_TAKEN;

	spinlockInit(&lock);

	thenTheLockIsFree(cuTest, &lock);
}

void testAcquireTakesTheLock(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);

	whenTheLockIsAcquired(&lock);

	thenTheLockIsTaken(cuTest, &lock);
}

void testReleaseFreesTheLock(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);
	InterruptState state = whenTheLockIsAcquired(&lock);

	whenTheLockIsReleased(&lock, state);

	thenTheLockIsFree(cuTest, &lock);
}

void testAcquireDisablesInterrupts(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);

	whenTheLockIsAcquired(&lock);

	thenInterruptsAreEnabled(cuTest, false);
}

void testReleaseRestoresEnabledInterrupts(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);
	InterruptState state = whenTheLockIsAcquired(&lock);

	whenTheLockIsReleased(&lock, state);

	thenInterruptsAreEnabled(cuTest, true);
}

void testReleaseKeepsDisabledInterruptsDisabled(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, false);
	InterruptState state = whenTheLockIsAcquired(&lock);

	whenTheLockIsReleased(&lock, state);

	thenInterruptsAreEnabled(cuTest, false);
}

void testAcquireRetriesWhileTheLockIsBusy(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);
	cpuFakeKeepLockBusyFor(BUSY_ATTEMPTS);

	whenTheLockIsAcquired(&lock);

	CuAssertIntEquals(cuTest, BUSY_ATTEMPTS + 1, cpuFakeExchangeAttempts());
	thenTheLockIsTaken(cuTest, &lock);
}

void testLockCanBeAcquiredAgainAfterRelease(CuTest *const cuTest) {
	Spinlock lock;
	givenAFreeLock(&lock, true);
	InterruptState state = whenTheLockIsAcquired(&lock);
	whenTheLockIsReleased(&lock, state);

	whenTheLockIsAcquired(&lock);

	thenTheLockIsTaken(cuTest, &lock);
}

inline void givenAFreeLock(Spinlock *lock, bool interruptsEnabled) {
	cpuFakeReset(interruptsEnabled);
	spinlockInit(lock);
}

inline InterruptState whenTheLockIsAcquired(Spinlock *lock) {
	return spinlockAcquire(lock);
}

inline void whenTheLockIsReleased(Spinlock *lock, InterruptState state) {
	spinlockRelease(lock, state);
}

inline void thenTheLockIsTaken(CuTest *const cuTest, Spinlock *lock) {
	CuAssertIntEquals(cuTest, SPINLOCK_TAKEN, *lock);
}

inline void thenTheLockIsFree(CuTest *const cuTest, Spinlock *lock) {
	CuAssertIntEquals(cuTest, SPINLOCK_FREE, *lock);
}

inline void thenInterruptsAreEnabled(CuTest *const cuTest, bool expected) {
	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled() == expected);
}
