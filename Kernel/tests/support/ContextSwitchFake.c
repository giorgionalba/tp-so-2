#include <stddef.h>

#include "process/contextSwitch.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"

static int forcedSwitches;
static bool interruptsWereEnabled;
static SwitchAction pendingAction;

void contextSwitchFakeReset(void) {
	forcedSwitches = 0;
	interruptsWereEnabled = false;
	pendingAction = NULL;
}

void contextSwitchFakeRunOnNextSwitch(SwitchAction action) {
	pendingAction = action;
}

int contextSwitchFakeForcedSwitches(void) {
	return forcedSwitches;
}

bool contextSwitchFakeInterruptsWereEnabled(void) {
	return interruptsWereEnabled;
}

void forceContextSwitch(void) {
	forcedSwitches++;
	interruptsWereEnabled = cpuFakeInterruptsEnabled();

	SwitchAction action = pendingAction;
	pendingAction = NULL;
	if (action != NULL)
		action();
}
