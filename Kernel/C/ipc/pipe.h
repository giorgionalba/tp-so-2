#ifndef PIPE_H
#define PIPE_H

#include <stdbool.h>
#include <stdint.h>

#include "memory/memoryManager.h"
#include "sync/blocker.h"

#define PIPE_CAPACITY 512
#define PIPE_END_OF_FILE 0
#define PIPE_ERROR (-1)

typedef struct PipeCDT *PipeADT;

PipeADT createPipe(MemoryManagerADT memoryManager, Blocker blocker);

void destroyPipe(PipeADT pipe);

void pipe_addReader(PipeADT pipe);

void pipe_addWriter(PipeADT pipe);

bool pipe_waitForAReader(PipeADT pipe);

bool pipe_waitForAWriter(PipeADT pipe);

void pipe_closeReader(PipeADT pipe);

void pipe_closeWriter(PipeADT pipe);

bool pipe_isUnused(PipeADT pipe);

int64_t pipe_read(PipeADT pipe, char *buffer, uint64_t count);

int64_t pipe_write(PipeADT pipe, const char *buffer, uint64_t count);

#endif
