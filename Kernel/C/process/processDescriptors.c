#include <stddef.h>

#include "arch/cpu.h"
#include "process/processDescriptors.h"
#include "process/processTable.h"

static PipeRegistryADT pipeRegistry;

static PipeEnd pipeEndOf(const FileDescriptorTable *descriptors, uint64_t fd) {
	return fileDescriptorTable_targetOf(descriptors, fd) == IO_PIPE_READ_END ? PIPE_READ_END : PIPE_WRITE_END;
}

static void closeDescriptor(FileDescriptorTable *descriptors, uint64_t fd) {
	PipeADT pipe = fileDescriptorTable_pipeOf(descriptors, fd);
	PipeEnd end = pipeEndOf(descriptors, fd);

	fileDescriptorTable_close(descriptors, fd);
	if (pipe != NULL)
		pipeRegistry_close(pipeRegistry, pipe, end);
}

static bool attachTheInheritedPipes(FileDescriptorTable *descriptors) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++) {
		PipeADT pipe = fileDescriptorTable_pipeOf(descriptors, fd);
		if (pipe != NULL && !pipeRegistry_attach(pipeRegistry, pipe, pipeEndOf(descriptors, fd))) {
			for (uint64_t attached = 0; attached < fd; attached++)
				closeDescriptor(descriptors, attached);
			return false;
		}
	}
	return true;
}

static IoTarget ioTargetWithInterruptsDisabled(Pid pid, uint64_t fd) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? IO_CLOSED : fileDescriptorTable_targetOf(&process->fileDescriptors, fd);
}

static PipeADT pipeWithInterruptsDisabled(Pid pid, uint64_t fd) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? NULL : fileDescriptorTable_pipeOf(&process->fileDescriptors, fd);
}

static int64_t openPipeWithInterruptsDisabled(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn) {
	ProcessControlBlock *process = processTable_findAlive(pid);
	if (process == NULL)
		return DESCRIPTORS_ERROR;

	int64_t fd = fileDescriptorTable_firstFree(&process->fileDescriptors);
	if (fd == NO_FREE_DESCRIPTOR || !pipeRegistry_attach(pipeRegistry, pipe, end))
		return DESCRIPTORS_ERROR;

	fileDescriptorTable_setPipe(&process->fileDescriptors, (uint64_t) fd, pipe, end);
	if (closeOnSpawn)
		fileDescriptorTable_markCloseOnSpawn(&process->fileDescriptors, (uint64_t) fd);
	return fd;
}

static int closeWithInterruptsDisabled(Pid pid, uint64_t fd) {
	ProcessControlBlock *process = processTable_findAlive(pid);
	if (process == NULL || fileDescriptorTable_targetOf(&process->fileDescriptors, fd) == IO_CLOSED)
		return DESCRIPTORS_ERROR;

	closeDescriptor(&process->fileDescriptors, fd);
	return DESCRIPTORS_SUCCESS;
}

void processDescriptors_init(PipeRegistryADT registry) {
	pipeRegistry = registry;
}

bool processDescriptors_inherit(ProcessControlBlock *process, const ProcessControlBlock *parent, uint64_t stdinFd, uint64_t stdoutFd) {
	if (!fileDescriptorTable_inherit(&process->fileDescriptors, &parent->fileDescriptors, stdinFd, stdoutFd))
		return false;

	return attachTheInheritedPipes(&process->fileDescriptors);
}

void processDescriptors_closeAll(ProcessControlBlock *process) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		closeDescriptor(&process->fileDescriptors, fd);
}

IoTarget processDescriptors_ioTargetOf(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	IoTarget target = ioTargetWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return target;
}

PipeADT processDescriptors_pipeOf(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	PipeADT pipe = pipeWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return pipe;
}

int64_t processDescriptors_openPipe(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int64_t result = openPipeWithInterruptsDisabled(pid, pipe, end, closeOnSpawn);
	restoreInterruptState(previousState);
	return result;
}

int processDescriptors_close(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = closeWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return result;
}
