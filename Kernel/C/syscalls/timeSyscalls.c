#include <stdint.h>
#include "drivers/time.h"
#include "syscalls/syscallDispatcher.h"
#include "syscalls/timeSyscalls.h"

static uint64_t sysTicks(const SyscallArgs *args);

void registerTimeSyscalls(void) {
	registerSyscall(SYS_TICKS, sysTicks);
}

static uint64_t sysTicks(const SyscallArgs *args) {
	return (uint64_t) ticks_elapsed();
}
