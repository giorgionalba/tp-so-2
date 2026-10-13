#include "process/processTable.h"
#include "support/DescriptorTestSupport.h"

void attachPipeToDescriptor(PipeRegistryADT registry, Pid pid, uint64_t fd, PipeADT pipe, PipeEnd end) {
	pipeRegistry_attach(registry, pipe, end);
	fileDescriptorTable_setPipe(&processTable_find(pid)->fileDescriptors, fd, pipe, end);
}

bool pipeWasReleased(PipeRegistryADT registry, PipeADT pipe) {
	if (!pipeRegistry_attach(registry, pipe, PIPE_READ_END))
		return true;

	pipeRegistry_close(registry, pipe, PIPE_READ_END);
	return false;
}
