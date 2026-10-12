#ifndef PIPE_REGISTRY_TEST_SUPPORT
#define PIPE_REGISTRY_TEST_SUPPORT

#include "ipc/pipeRegistry.h"
#include "support/CuTest.h"

PipeRegistryADT createPipeRegistryOverFreshMemory(CuTest *const cuTest);

#endif
