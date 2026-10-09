#include "syscalls/syscallDispatcher.h"

static SyscallHandler handlers[SYS_COUNT];

int registerSyscall(Syscall number, SyscallHandler handler) {
	if ((uint64_t) number >= SYS_COUNT)
		return -1;

	handlers[number] = handler;
	return 0;
}

uint64_t syscallDispatcher(uint64_t number, uint64_t first, uint64_t second, uint64_t third, uint64_t fourth, uint64_t fifth) {
	if (number >= SYS_COUNT || handlers[number] == 0)
		return SYSCALL_ERROR;

	SyscallArgs args = {first, second, third, fourth, fifth};
	return handlers[number](&args);
}
