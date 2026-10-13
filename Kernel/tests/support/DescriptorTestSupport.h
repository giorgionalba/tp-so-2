#ifndef DESCRIPTOR_TEST_SUPPORT
#define DESCRIPTOR_TEST_SUPPORT

#include <stdbool.h>
#include <stdint.h>

#include "ipc/pipeRegistry.h"
#include "process/process.h"

void attachPipeToDescriptor(PipeRegistryADT registry, Pid pid, uint64_t fd, PipeADT pipe, PipeEnd end);

bool pipeWasReleased(PipeRegistryADT registry, PipeADT pipe);

#endif
