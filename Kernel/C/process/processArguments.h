#ifndef PROCESS_ARGUMENTS_H
#define PROCESS_ARGUMENTS_H

#include <stdint.h>

#include "memory/memoryManager.h"

char **copyArguments(MemoryManagerADT memoryManager, uint64_t argc, char *const argv[]);

void releaseArguments(MemoryManagerADT memoryManager, char **arguments);

#endif
