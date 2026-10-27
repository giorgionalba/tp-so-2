#ifndef LINE_INPUT_H
#define LINE_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "memory/memoryManager.h"

#define LINE_INPUT_CAPACITY 128
#define LINE_INPUT_ERROR (-1)

typedef struct {
	bool (*nextKey)(char *key);
	void (*echo)(char character);
} ConsoleIO;

typedef struct LineInputCDT *LineInputADT;

LineInputADT createLineInput(MemoryManagerADT memoryManager, ConsoleIO console);

void destroyLineInput(LineInputADT lineInput);

int64_t lineInput_read(LineInputADT lineInput, char *buffer, uint64_t count);

void lineInput_discard(LineInputADT lineInput);

#endif
