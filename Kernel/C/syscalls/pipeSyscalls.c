#include <stdbool.h>
#include <stdint.h>

#include "process/processDescriptors.h"
#include "process/scheduler.h"
#include "syscalls/pipeSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define SYSCALL_SUCCESS 0

static uint64_t sysPipe(const SyscallArgs *args);
static uint64_t sysPipeOpen(const SyscallArgs *args);
static uint64_t sysClose(const SyscallArgs *args);

static PipeRegistryADT registry;

void registerPipeSyscalls(PipeRegistryADT pipeRegistry) {
	registry = pipeRegistry;
	registerSyscall(SYS_PIPE, sysPipe);
	registerSyscall(SYS_PIPE_OPEN, sysPipeOpen);
	registerSyscall(SYS_CLOSE, sysClose);
}

static bool isAValidMode(uint64_t mode) {
	return mode == PIPE_MODE_READ || mode == PIPE_MODE_WRITE;
}

static PipeEnd pipeEndOf(uint64_t mode) {
	return mode == PIPE_MODE_READ ? PIPE_READ_END : PIPE_WRITE_END;
}

static uint64_t sysPipe(const SyscallArgs *args) {
	int64_t *descriptors = (int64_t *) args->first;
	if (descriptors == 0)
		return SYSCALL_ERROR;

	Pid pid = scheduler_getCurrentPid();
	PipeADT pipe = pipeRegistry_createAnonymous(registry);
	int64_t readDescriptor = processDescriptors_openPipe(pid, pipe, PIPE_READ_END, true);
	if (readDescriptor < 0) {
		pipeRegistry_releaseIfUnused(registry, pipe);
		return SYSCALL_ERROR;
	}

	int64_t writeDescriptor = processDescriptors_openPipe(pid, pipe, PIPE_WRITE_END, true);
	if (writeDescriptor < 0) {
		processDescriptors_close(pid, (uint64_t) readDescriptor);
		return SYSCALL_ERROR;
	}

	descriptors[0] = readDescriptor;
	descriptors[1] = writeDescriptor;
	return SYSCALL_SUCCESS;
}

static bool waitForTheOtherEnd(PipeADT pipe, uint64_t mode) {
	return mode == PIPE_MODE_READ ? pipe_waitForAWriter(pipe) : pipe_waitForAReader(pipe);
}

static uint64_t sysPipeOpen(const SyscallArgs *args) {
	const char *name = (const char *) args->first;
	if (name == 0 || !isAValidMode(args->second))
		return SYSCALL_ERROR;

	PipeADT pipe = pipeRegistry_lookup(registry, name);
	int64_t descriptor = processDescriptors_openPipe(scheduler_getCurrentPid(), pipe, pipeEndOf(args->second), false);
	if (descriptor < 0) {
		pipeRegistry_releaseIfUnused(registry, pipe);
		return SYSCALL_ERROR;
	}

	if (!waitForTheOtherEnd(pipe, args->second)) {
		processDescriptors_close(scheduler_getCurrentPid(), (uint64_t) descriptor);
		return SYSCALL_ERROR;
	}
	return (uint64_t) descriptor;
}

static uint64_t sysClose(const SyscallArgs *args) {
	return processDescriptors_close(scheduler_getCurrentPid(), args->first) == 0 ? SYSCALL_SUCCESS : SYSCALL_ERROR;
}
