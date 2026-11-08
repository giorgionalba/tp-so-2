#ifndef PROCESS_H
#define PROCESS_H

#include <stdbool.h>
#include <stdint.h>

#include "process/fileDescriptorTable.h"
#include "processInfo.h"
#include "sync/waitList.h"

typedef int64_t Pid;

#define INVALID_PID ((Pid) -1)
#define SHELL_PID 0

#define PRIORITY_LOWEST 0
#define PRIORITY_HIGHEST 2
#define PRIORITY_DEFAULT PRIORITY_LOWEST

typedef struct {
	Pid pid;
	Pid parentPid;
	char name[PROCESS_NAME_CAPACITY];
	ProcessState state;
	uint8_t priority;
	uint64_t rsp;		
	void *stack;
	uint64_t argc;
	char **argv;
	int64_t exitCode;
	Pid waitingFor;
	bool foreground;
	bool blockedByUser;
	FileDescriptorTable fileDescriptors;
	WaitNode waitNode;
} ProcessControlBlock;

static inline bool process_isAlive(const ProcessControlBlock *process) {
	return process->state == READY || process->state == RUNNING || process->state == BLOCKED;
}

#endif
