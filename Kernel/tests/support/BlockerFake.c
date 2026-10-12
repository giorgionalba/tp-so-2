#include <stddef.h>

#include "support/BlockerFake.h"
#include "support/CpuFake.h"

#define NO_PROCESS (-1)

static int64_t currentProcess;
static int64_t processThatIsNotBlocked;
static int blockCalls;
static int wakeCalls;
static int64_t wokenProcesses[BLOCKER_FAKE_MAX_RECORDED_WAKES];
static bool interruptsEnabledWhileBlocked;
static BlockAction actionOnBlock;

static int64_t fakeCurrentProcess(void) {
	return currentProcess;
}

static void fakeBlockCurrentProcess(void) {
	blockCalls++;
	interruptsEnabledWhileBlocked = cpuFakeInterruptsEnabled();
	if (actionOnBlock != NULL)
		actionOnBlock();
}

static void fakeWakeProcess(int64_t process) {
	if (wakeCalls < BLOCKER_FAKE_MAX_RECORDED_WAKES)
		wokenProcesses[wakeCalls] = process;
	wakeCalls++;
}

static bool fakeIsBlocked(int64_t process) {
	return process != processThatIsNotBlocked;
}

void blockerFakeReset(int64_t process) {
	currentProcess = process;
	processThatIsNotBlocked = NO_PROCESS;
	blockCalls = 0;
	wakeCalls = 0;
	interruptsEnabledWhileBlocked = true;
	actionOnBlock = NULL;
	for (int i = 0; i < BLOCKER_FAKE_MAX_RECORDED_WAKES; i++)
		wokenProcesses[i] = NO_PROCESS;
}

Blocker blockerFake(void) {
	return (Blocker){
		.currentProcess = fakeCurrentProcess,
		.blockCurrentProcess = fakeBlockCurrentProcess,
		.wakeProcess = fakeWakeProcess,
		.isBlocked = fakeIsBlocked};
}

void blockerFakeSetCurrentProcess(int64_t process) {
	currentProcess = process;
}

void blockerFakeOnBlock(BlockAction action) {
	actionOnBlock = action;
}

void blockerFakeMarkAsNotBlocked(int64_t process) {
	processThatIsNotBlocked = process;
}

int blockerFakeBlockCalls(void) {
	return blockCalls;
}

int blockerFakeWakeCalls(void) {
	return wakeCalls;
}

int64_t blockerFakeWokenProcess(int index) {
	return wokenProcesses[index];
}

bool blockerFakeInterruptsEnabledWhileBlocked(void) {
	return interruptsEnabledWhileBlocked;
}
