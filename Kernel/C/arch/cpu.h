#ifndef CPU_H
#define CPU_H

#include <stdint.h>

typedef uint64_t InterruptState;

int atomicExchange(volatile int *target, int value);

InterruptState saveInterruptStateAndDisable(void);

void disableInterrupts(void);

void restoreInterruptState(InterruptState state);

#endif
