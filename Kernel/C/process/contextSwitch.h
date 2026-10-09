#ifndef CONTEXT_SWITCH_H
#define CONTEXT_SWITCH_H

#define RESCHEDULE_INTERRUPT_VECTOR 0x81

void forceContextSwitch(void);

#endif
