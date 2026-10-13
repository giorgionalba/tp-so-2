#include "syscalls/ioSyscalls.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/pipeSyscalls.h"
#include "syscalls/processSyscalls.h"
#include "syscalls/syscallHandlers.h"
#include "syscalls/timeSyscalls.h"

void initializeSyscalls(MemoryManagerADT memoryManager, PipeRegistryADT pipeRegistry) {
	registerIoSyscalls();
	registerTimeSyscalls();
	registerMemorySyscalls(memoryManager);
	registerProcessSyscalls();
	registerPipeSyscalls(pipeRegistry);
}
