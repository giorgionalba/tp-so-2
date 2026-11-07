#ifndef PROCESS_INFO_H
#define PROCESS_INFO_H

#include <stdbool.h>
#include <stdint.h>

#define PROCESS_NAME_CAPACITY 32
#define MAX_PROCESSES 64

typedef enum {
	FREE,
	NEW,
	READY,
	RUNNING,
	BLOCKED,
	ZOMBIE
} ProcessState;

typedef struct {
	int64_t pid;
	int64_t parentPid;
	char name[PROCESS_NAME_CAPACITY];
	ProcessState state;
	uint8_t priority;
	uint64_t stackPointer;
	uint64_t basePointer;
	bool foreground;
	bool blockedByUser;
} ProcessInfo;

#endif
