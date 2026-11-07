#ifndef PROCESS_ABI_H
#define PROCESS_ABI_H

#include <stdbool.h>
#include <stdint.h>

typedef int64_t (*ProcessMain)(uint64_t argc, char *argv[]);
typedef void (*ProcessEntry)(ProcessMain main, uint64_t argc, char *argv[]);

typedef struct {
	const char *name;
	ProcessEntry entry;
	ProcessMain main;
	uint64_t argc;
	char *const *argv;
	bool foreground;
	uint64_t stdinFd;
	uint64_t stdoutFd;
} ProcessRequest;

#endif
