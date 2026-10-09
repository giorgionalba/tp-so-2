#include "syscalls/ioSyscalls.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/processSyscalls.h"
#include "syscalls/syscallHandlers.h"
#include "syscalls/timeSyscalls.h"

void initializeSyscalls(MemoryManagerADT memoryManager) {
	registerIoSyscalls();
	registerTimeSyscalls();
	registerMemorySyscalls(memoryManager);
	registerProcessSyscalls();
}
