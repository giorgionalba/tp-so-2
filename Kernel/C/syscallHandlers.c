#include <stdint.h>
#include <keyboardDriver.h>
#include <memoryManager.h>
#include <processSyscalls.h>
#include <syscallDispatcher.h>
#include <syscallHandlers.h>
#include <time.h>
#include <videoDriver.h>

static uint64_t sysRead(const SyscallArgs *args);
static uint64_t sysWrite(const SyscallArgs *args);
static uint64_t sysClear(const SyscallArgs *args);
static uint64_t sysTicks(const SyscallArgs *args);
static uint64_t sysSetFontColor(const SyscallArgs *args);
static uint64_t sysMalloc(const SyscallArgs *args);
static uint64_t sysFree(const SyscallArgs *args);
static uint64_t sysMemInfo(const SyscallArgs *args);

extern MemoryManagerADT kernelMemoryManager;

void initializeSyscalls(void) {
	registerSyscall(SYS_READ, sysRead);
	registerSyscall(SYS_WRITE, sysWrite);
	registerSyscall(SYS_CLEAR, sysClear);
	registerSyscall(SYS_TICKS, sysTicks);
	registerSyscall(SYS_SET_FONT_COLOR, sysSetFontColor);
	registerSyscall(SYS_MALLOC, sysMalloc);
	registerSyscall(SYS_FREE, sysFree);
	registerSyscall(SYS_MEM_INFO, sysMemInfo);
	registerProcessSyscalls();
}

static uint64_t sysRead(const SyscallArgs *args) {
	uint64_t fd = args->first;
	char *buffer = (char *) args->second;
	uint64_t count = args->third;

	if (fd != STDIN || buffer == 0)
		return SYSCALL_ERROR;

	for (uint64_t i = 0; i < count; i++) {
		buffer[i] = keyboard_getchar();

		if (buffer[i] == '\n')
			return i + 1;
	}

	return count;
}

static uint64_t sysWrite(const SyscallArgs *args) {
	uint64_t fd = args->first;
	const char *buffer = (const char *) args->second;
	uint64_t count = args->third;

	if ((fd != STDOUT && fd != STDERR) || buffer == 0)
		return SYSCALL_ERROR;

	for (uint64_t i = 0; i < count; i++)
		vdPutChar(buffer[i]);

	return count;
}

static uint64_t sysClear(const SyscallArgs *args) {
	vdClear();
	return 0;
}

static uint64_t sysTicks(const SyscallArgs *args) {
	return (uint64_t) ticks_elapsed();
}

static uint64_t sysSetFontColor(const SyscallArgs *args) {
	vdChangeFontColor((uint32_t) args->first);
	return 0;
}

static uint64_t sysMalloc(const SyscallArgs *args) {
	size_t size = (size_t) args->first;
	return (uint64_t) allocMemory(kernelMemoryManager, size);
}

static uint64_t sysFree(const SyscallArgs *args) {
	void *allocation = (void *) args->first;
	freeMemory(kernelMemoryManager,allocation);
	return 0;
}

static uint64_t sysMemInfo(const SyscallArgs *args) {
	MemoryInfo *info = (MemoryInfo *) args->first;

	if (info == 0)
			return SYSCALL_ERROR;
	*info = getMemoryInfo(kernelMemoryManager);
	return 0;
}
