#ifndef PROCESS_ABI_H
#define PROCESS_ABI_H

#include <stdbool.h>
#include <stdint.h>

#define OWN_JOB (-1)

typedef int64_t (*ProcessMain)(uint64_t argc, char *argv[]);

typedef struct {
	const char *name;
	ProcessMain main;
	uint64_t argc;
	char *const *argv;
	bool foreground;
	uint64_t stdinFd;
	uint64_t stdoutFd;
	int64_t sharesJobWith;
} ProcessRequest;

#endif
