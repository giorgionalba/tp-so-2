#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdint.h>

#define EXCEPTION_ZERO_DIVISION  0
#define EXCEPTION_INVALID_OPCODE 1
#define EXCEPTION_REGS_COUNT     18
#define EXCEPTION_EXIT_CODE      -2

void      exceptionDispatcher(uint64_t exceptionId);
uint64_t *exception_getRegisters(void);

#endif
