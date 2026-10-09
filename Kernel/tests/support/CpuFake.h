#ifndef CPU_FAKE_H
#define CPU_FAKE_H

#include <stdbool.h>

void cpuFakeReset(bool interruptsEnabled);

bool cpuFakeInterruptsEnabled(void);

void cpuFakeKeepLockBusyFor(int exchangeAttempts);

int cpuFakeExchangeAttempts(void);

#endif
