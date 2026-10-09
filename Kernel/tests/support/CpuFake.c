#include "arch/cpu.h"
#include "support/CpuFake.h"

static bool interruptsEnabled;
static int busyAttemptsLeft;
static int exchangeAttempts;

void cpuFakeReset(bool enabled) {
	interruptsEnabled = enabled;
	busyAttemptsLeft = 0;
	exchangeAttempts = 0;
}

bool cpuFakeInterruptsEnabled(void) {
	return interruptsEnabled;
}

void cpuFakeKeepLockBusyFor(int attempts) {
	busyAttemptsLeft = attempts;
}

int cpuFakeExchangeAttempts(void) {
	return exchangeAttempts;
}

int atomicExchange(volatile int *target, int value) {
	exchangeAttempts++;

	if (busyAttemptsLeft > 0) {
		busyAttemptsLeft--;
		return value;
	}

	int previous = *target;
	*target = value;
	return previous;
}

InterruptState saveInterruptStateAndDisable(void) {
	InterruptState saved = interruptsEnabled;
	interruptsEnabled = false;
	return saved;
}

void disableInterrupts(void) {
	interruptsEnabled = false;
}

void restoreInterruptState(InterruptState state) {
	interruptsEnabled = state;
}
