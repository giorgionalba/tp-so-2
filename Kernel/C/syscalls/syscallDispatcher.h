#ifndef SYSCALL_DISPATCHER_H
#define SYSCALL_DISPATCHER_H

#include <stdint.h>

#include "syscallAbi.h"

#define SYSCALL_SUCCESS 0
#define SYSCALL_ERROR ((uint64_t) -1)

typedef struct {
	uint64_t first;
	uint64_t second;
	uint64_t third;
} SyscallArgs;

typedef uint64_t (*SyscallHandler)(const SyscallArgs *args);

int registerSyscall(Syscall number, SyscallHandler handler);

uint64_t syscallDispatcher(uint64_t number, uint64_t first, uint64_t second, uint64_t third);

#endif
