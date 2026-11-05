#include <stdint.h>
#include "memory/memoryManager.h"
#include "process/scheduler.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/syscallDispatcher.h"

static uint64_t sysMalloc(const SyscallArgs *args);
static uint64_t sysFree(const SyscallArgs *args);
static uint64_t sysMemInfo(const SyscallArgs *args);

static MemoryManagerADT managedMemory;
static UserMemoryADT processesMemory;

void registerMemorySyscalls(MemoryManagerADT memoryManager, UserMemoryADT userMemory) {
	managedMemory = memoryManager;
	processesMemory = userMemory;
	registerSyscall(SYS_MALLOC, sysMalloc);
	registerSyscall(SYS_FREE, sysFree);
	registerSyscall(SYS_MEM_INFO, sysMemInfo);
}

static uint64_t sysMalloc(const SyscallArgs *args) {
	size_t size = (size_t) args->first;
	return (uint64_t) userMemory_alloc(processesMemory, scheduler_getCurrentPid(), size);
}

static uint64_t sysFree(const SyscallArgs *args) {
	void *allocation = (void *) args->first;
	userMemory_free(processesMemory, scheduler_getCurrentPid(), allocation);
	return 0;
}

static uint64_t sysMemInfo(const SyscallArgs *args) {
	MemoryInfo *info = (MemoryInfo *) args->first;

	if (info == 0)
		return SYSCALL_ERROR;

	*info = getMemoryInfo(managedMemory);
	return 0;
}
