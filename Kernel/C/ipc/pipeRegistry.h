#ifndef PIPE_REGISTRY_H
#define PIPE_REGISTRY_H

#include <stdbool.h>

#include "ipc/pipe.h"
#include "memory/memoryManager.h"
#include "sync/blocker.h"

#define MAX_PIPES 16
#define PIPE_NAME_CAPACITY 32

typedef enum {
	PIPE_READ_END,
	PIPE_WRITE_END
} PipeEnd;

typedef struct PipeRegistryCDT *PipeRegistryADT;

PipeRegistryADT createPipeRegistry(MemoryManagerADT memoryManager, Blocker blocker);

void destroyPipeRegistry(PipeRegistryADT registry);

PipeADT pipeRegistry_open(PipeRegistryADT registry, const char *name, PipeEnd end);

PipeADT pipeRegistry_createAnonymous(PipeRegistryADT registry);

bool pipeRegistry_attach(PipeRegistryADT registry, PipeADT pipe, PipeEnd end);

void pipeRegistry_close(PipeRegistryADT registry, PipeADT pipe, PipeEnd end);

#endif
