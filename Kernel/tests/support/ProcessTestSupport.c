#include "process/processManager.h"
#include "support/ProcessTestSupport.h"

void fakeProcessEntry(ProcessMain main, uint64_t argc, char *argv[]) {
}

Pid createTestProcess(const char *name, ProcessMain main, uint64_t argc, char *const argv[], bool foreground,
							uint64_t stdinFd, uint64_t stdoutFd) {
	ProcessRequest request = {
		.name = name,
		.entry = fakeProcessEntry,
		.main = main,
		.argc = argc,
		.argv = argv,
		.foreground = foreground,
		.stdinFd = stdinFd,
		.stdoutFd = stdoutFd,
	};
	return processManager_create(&request);
}
