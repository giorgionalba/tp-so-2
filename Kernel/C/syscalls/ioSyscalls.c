#include <stdint.h>
#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscalls/ioSyscalls.h"
#include "syscalls/syscallDispatcher.h"
#include "drivers/scancodeDecoder.h"

#define END_OF_FILE 0

static uint64_t sysRead(const SyscallArgs *args);
static uint64_t sysWrite(const SyscallArgs *args);
static uint64_t sysClear(const SyscallArgs *args);
static uint64_t sysSetFontColor(const SyscallArgs *args);

void registerIoSyscalls(void) {
	registerSyscall(SYS_READ, sysRead);
	registerSyscall(SYS_WRITE, sysWrite);
	registerSyscall(SYS_CLEAR, sysClear);
	registerSyscall(SYS_SET_FONT_COLOR, sysSetFontColor);
}

static IoTarget currentProcessTargetOf(uint64_t fd) {
	return processManager_ioTargetOf(scheduler_getCurrentPid(), fd);
}

static uint64_t readFromKeyboard(char *buffer, uint64_t count) {
	if (!processManager_isForeground(scheduler_getCurrentPid()))
		return END_OF_FILE;

	for (uint64_t i = 0; i < count; i++) {
		char character;
		if (!keyboardInput_getchar(&character))
			return SYSCALL_ERROR;

		if (character == END_OF_TRANSMISSION)
			return i;

		buffer[i] = character;

		if (character == '\n')
			return i + 1;
	}

	return count;
}

static uint64_t writeToScreen(const char *buffer, uint64_t count) {
	for (uint64_t i = 0; i < count; i++)
		vdPutChar(buffer[i]);

	return count;
}

static uint64_t sysRead(const SyscallArgs *args) {
	char *buffer = (char *) args->second;

	if (buffer == 0 || currentProcessTargetOf(args->first) != IO_KEYBOARD)
		return SYSCALL_ERROR;

	return readFromKeyboard(buffer, args->third);
}

static uint64_t sysWrite(const SyscallArgs *args) {
	const char *buffer = (const char *) args->second;

	if (buffer == 0 || currentProcessTargetOf(args->first) != IO_SCREEN)
		return SYSCALL_ERROR;

	return writeToScreen(buffer, args->third);
}

static uint64_t sysClear(const SyscallArgs *args) {
	vdClear();
	return 0;
}

static uint64_t sysSetFontColor(const SyscallArgs *args) {
	vdChangeFontColor((uint32_t) args->first);
	return 0;
}
