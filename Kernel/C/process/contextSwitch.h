#ifndef CONTEXT_SWITCH_H
#define CONTEXT_SWITCH_H

#include <stdint.h>

#define RESCHEDULE_INTERRUPT_VECTOR 0x81

void forceContextSwitch(void);

void startContext(uint64_t rsp);

#endif
