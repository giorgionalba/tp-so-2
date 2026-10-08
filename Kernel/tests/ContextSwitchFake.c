#include "ContextSwitchFake.h"
#include "CpuFake.h"
#include "contextSwitch.h"

static int forcedSwitches;
static bool interruptsWereEnabled;

void contextSwitchFakeReset(void) {
	forcedSwitches = 0;
	interruptsWereEnabled = false;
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
}
