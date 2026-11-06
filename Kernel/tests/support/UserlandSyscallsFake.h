#ifndef USERLAND_SYSCALLS_FAKE_H
#define USERLAND_SYSCALLS_FAKE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "memoryInfo.h"
#include "processInfo.h"

typedef enum {
	NO_PROCESS_CALL,
	KILL_CALL,
	NICE_CALL,
	BLOCK_CALL,
	UNBLOCK_CALL
} ProcessCall;

typedef struct {
	ProcessCall call;
	int64_t pid;
	uint64_t priority;
} RecordedProcessCall;

void userlandFakeReset(void);

void userlandFakeListTheProcesses(const ProcessInfo *processes, size_t count);

void userlandFakeSetTheMemoryStatus(MemoryInfo status);

void userlandFakeMakeTheMemoryStatusUnreadable(void);

void userlandFakeMakeProcessCallsFail(void);

const char *userlandFakeStdout(void);

const char *userlandFakeStderr(void);

RecordedProcessCall userlandFakeLastProcessCall(void);

bool userlandFakeScreenWasCleared(void);

#endif
