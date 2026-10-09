
#ifndef INTERRUPS_H_
#define INTERRUPS_H_

#include "interrupts/idtLoader.h"

void _irq00Handler(void);
void _irq01Handler(void);
void _rescheduleHandler(void);

void _exception00Handler(void);
void _exception06Handler(void);
void _syscallHandler(void);

void _cli(void);

void _sti(void);

void _hlt(void);

void picMasterMask(uint8_t mask);

void picSlaveMask(uint8_t mask);

void haltcpu(void);

#endif
