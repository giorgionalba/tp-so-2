#ifndef CONTEXT_SWITCH_FAKE_H
#define CONTEXT_SWITCH_FAKE_H

#include <stdbool.h>

void contextSwitchFakeReset(void);

int contextSwitchFakeForcedSwitches(void);

bool contextSwitchFakeInterruptsWereEnabled(void);

#endif
