#include <stdint.h>
#include "memory/memoryManager.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/syscallDispatcher.h"

static uint64_t sysMalloc(const SyscallArgs *args);
static uint64_t sysFree(const SyscallArgs *args);
static uint64_t sysMemInfo(const SyscallArgs *args);

static MemoryManagerADT managedMemory;

void registerMemorySyscalls(MemoryManagerADT memoryManager) {
	managedMemory = memoryManager;
	registerSyscall(SYS_MALLOC, sysMalloc);
	registerSyscall(SYS_FREE, sysFree);
	registerSyscall(SYS_MEM_INFO, sysMemInfo);
}

static uint64_t sysMalloc(const SyscallArgs *args) {
	size_t size = (size_t) args->first;
	return (uint64_t) allocMemory(managedMemory, size);
}

static uint64_t sysFree(const SyscallArgs *args) {
	void *allocation = (void *) args->first;
	freeMemory(managedMemory, allocation);
	return 0;
}

static uint64_t sysMemInfo(const SyscallArgs *args) {
	MemoryInfo *info = (MemoryInfo *) args->first;

	if (info == 0)
		return SYSCALL_ERROR;

	*info = getMemoryInfo(managedMemory);
	return 0;
}
