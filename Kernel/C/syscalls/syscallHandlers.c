#include "syscalls/ioSyscalls.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/pipeSyscalls.h"
#include "syscalls/processSyscalls.h"
#include "syscalls/semaphoreSyscalls.h"
#include "syscalls/syscallHandlers.h"
#include "syscalls/timeSyscalls.h"

void initializeSyscalls(MemoryManagerADT memoryManager, UserMemoryADT userMemory, LineInputADT keyboardLine, PipeRegistryADT pipeRegistry, SemaphoreRegistryADT semaphoreRegistry) {
	registerIoSyscalls(keyboardLine);
	registerTimeSyscalls();
	registerMemorySyscalls(memoryManager, userMemory);
	registerProcessSyscalls();
	registerPipeSyscalls(pipeRegistry);
	registerSemaphoreSyscalls(semaphoreRegistry);
}
