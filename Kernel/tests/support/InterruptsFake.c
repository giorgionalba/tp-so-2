#include <stdint.h>

#include "interrupts/exceptions.h"

static uint64_t registers[EXCEPTION_REGS_COUNT];

void _sti(void) {
}

uint64_t *exception_getRegs(void) {
	return registers;
}
