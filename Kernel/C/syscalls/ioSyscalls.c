#include <stdint.h>
#include "drivers/videoDriver.h"
#include "process/processDescriptors.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscalls/ioSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define END_OF_FILE 0
#define SYSCALL_SUCCESS 0

static uint64_t sysRead(const SyscallArgs *args);
static uint64_t sysWrite(const SyscallArgs *args);
static uint64_t sysClear(const SyscallArgs *args);
static uint64_t sysSetFontColor(const SyscallArgs *args);

static LineInputADT keyboardLine;

void registerIoSyscalls(LineInputADT lineInput) {
	keyboardLine = lineInput;
	registerSyscall(SYS_READ, sysRead);
	registerSyscall(SYS_WRITE, sysWrite);
	registerSyscall(SYS_CLEAR, sysClear);
	registerSyscall(SYS_SET_FONT_COLOR, sysSetFontColor);
}

static IoTarget currentProcessTargetOf(uint64_t fd) {
	return processDescriptors_ioTargetOf(scheduler_getCurrentPid(), fd);
}

static uint64_t writeToScreen(const char *buffer, uint64_t count) {
	uint32_t color = processManager_fontColorOf(scheduler_getCurrentPid());
	for (uint64_t i = 0; i < count; i++)
		vdPutCharInColor(buffer[i], color);

	return count;
}

static PipeADT currentProcessPipeOf(uint64_t fd) {
	return processDescriptors_pipeOf(scheduler_getCurrentPid(), fd);
}

static uint64_t asSyscallResult(int64_t result) {
	return result < 0 ? SYSCALL_ERROR : (uint64_t) result;
}

static uint64_t readFromKeyboard(char *buffer, uint64_t count) {
	if (!processManager_isForeground(scheduler_getCurrentPid()))
		return END_OF_FILE;

	return asSyscallResult(lineInput_read(keyboardLine, buffer, count));
}

static uint64_t sysRead(const SyscallArgs *args) {
	char *buffer = (char *) args->second;
	if (buffer == 0)
		return SYSCALL_ERROR;

	switch (currentProcessTargetOf(args->first)) {
		case IO_KEYBOARD:
			return readFromKeyboard(buffer, args->third);
		case IO_PIPE_READ_END:
			return asSyscallResult(pipe_read(currentProcessPipeOf(args->first), buffer, args->third));
		default:
			return SYSCALL_ERROR;
	}
}

static uint64_t sysWrite(const SyscallArgs *args) {
	const char *buffer = (const char *) args->second;
	if (buffer == 0)
		return SYSCALL_ERROR;

	switch (currentProcessTargetOf(args->first)) {
		case IO_SCREEN:
			return writeToScreen(buffer, args->third);
		case IO_PIPE_WRITE_END:
			return asSyscallResult(pipe_write(currentProcessPipeOf(args->first), buffer, args->third));
		default:
			return SYSCALL_ERROR;
	}
}

static uint64_t sysClear(const SyscallArgs *args) {
	vdClear();
	return 0;
}

static uint64_t sysSetFontColor(const SyscallArgs *args) {
	return processManager_setFontColor(scheduler_getCurrentPid(), (uint32_t) args->first) == 0 ? SYSCALL_SUCCESS : SYSCALL_ERROR;
}
