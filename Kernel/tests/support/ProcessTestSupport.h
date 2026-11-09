#ifndef PROCESS_TEST_SUPPORT
#define PROCESS_TEST_SUPPORT

#include <stdbool.h>
#include <stdint.h>

#include "process/process.h"
#include "processAbi.h"

#define TEST_SHELL_STACK_BASE 0x2000

void fakeProcessEntry(ProcessMain main, uint64_t argc, char *argv[]);
Pid createTestProcess(const char *name, ProcessMain main, uint64_t argc, char *const argv[], bool foreground,
							uint64_t stdinFd, uint64_t stdoutFd);

#endif
