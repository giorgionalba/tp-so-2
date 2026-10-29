#ifndef PROCESS_DESCRIPTORS_H
#define PROCESS_DESCRIPTORS_H

#include <stdbool.h>
#include <stdint.h>

#include "ipc/pipeRegistry.h"
#include "process/process.h"

#define DESCRIPTORS_SUCCESS 0
#define DESCRIPTORS_ERROR -1

void processDescriptors_init(PipeRegistryADT registry);

bool processDescriptors_inherit(ProcessControlBlock *process, const ProcessControlBlock *parent, uint64_t stdinFd, uint64_t stdoutFd);

void processDescriptors_closeAll(ProcessControlBlock *process);

IoTarget processDescriptors_ioTargetOf(Pid pid, uint64_t fd);

PipeADT processDescriptors_pipeOf(Pid pid, uint64_t fd);

int64_t processDescriptors_openPipe(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn);

int processDescriptors_close(Pid pid, uint64_t fd);

#endif
