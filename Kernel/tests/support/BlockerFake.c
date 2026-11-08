#include <stddef.h>

#include "support/BlockerFake.h"
#include "support/CpuFake.h"

#define NO_PROCESS (-1)
#define MAX_FAKE_WAIT_NODES 16

static int64_t currentProcess;
static int64_t processThatIsNotBlocked;
static int blockCalls;
static int wakeCalls;
static int64_t wokenProcesses[BLOCKER_FAKE_MAX_RECORDED_WAKES];
static bool interruptsEnabledWhileBlocked;
static BlockAction actionOnBlock;
static int64_t processWithoutAWaitNode;
static int64_t waitNodeOwners[MAX_FAKE_WAIT_NODES];
static WaitNode waitNodes[MAX_FAKE_WAIT_NODES];
static size_t assignedWaitNodes;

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

static WaitNode *assignAWaitNodeTo(int64_t process) {
	if (assignedWaitNodes == MAX_FAKE_WAIT_NODES)
		return NULL;

	waitNodeOwners[assignedWaitNodes] = process;
	return &waitNodes[assignedWaitNodes++];
}

static WaitNode *fakeWaitNodeOf(int64_t process) {
	if (process == processWithoutAWaitNode)
		return NULL;

	for (size_t i = 0; i < assignedWaitNodes; i++) {
		if (waitNodeOwners[i] == process)
			return &waitNodes[i];
	}
	return assignAWaitNodeTo(process);
}

void blockerFakeReset(int64_t process) {
	currentProcess = process;
	processThatIsNotBlocked = NO_PROCESS;
	blockCalls = 0;
	wakeCalls = 0;
	interruptsEnabledWhileBlocked = true;
	actionOnBlock = NULL;
	processWithoutAWaitNode = NO_PROCESS;
	assignedWaitNodes = 0;
	for (int i = 0; i < BLOCKER_FAKE_MAX_RECORDED_WAKES; i++)
		wokenProcesses[i] = NO_PROCESS;
	for (size_t i = 0; i < MAX_FAKE_WAIT_NODES; i++)
		waitNodes[i] = (WaitNode) {0};
}

Blocker blockerFake(void) {
	return (Blocker){
		.currentProcess = fakeCurrentProcess,
		.blockCurrentProcess = fakeBlockCurrentProcess,
		.wakeProcess = fakeWakeProcess,
		.isBlocked = fakeIsBlocked,
		.waitNodeOf = fakeWaitNodeOf};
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

void blockerFakeLeaveWithoutAWaitNode(int64_t process) {
	processWithoutAWaitNode = process;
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
