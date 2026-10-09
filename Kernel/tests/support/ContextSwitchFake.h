#ifndef CONTEXT_SWITCH_FAKE_H
#define CONTEXT_SWITCH_FAKE_H

#include <stdbool.h>

typedef void (*SwitchAction)(void);

void contextSwitchFakeReset(void);

void contextSwitchFakeRunOnNextSwitch(SwitchAction action);

int contextSwitchFakeForcedSwitches(void);

bool contextSwitchFakeInterruptsWereEnabled(void);

#endif
