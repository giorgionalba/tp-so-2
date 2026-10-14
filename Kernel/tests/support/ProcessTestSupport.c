#include "process/processManager.h"
#include "support/ProcessTestSupport.h"

Pid createProcessWithOwnJob(const char *name, ProcessMain main, uint64_t argc, char *const argv[], bool foreground,
							uint64_t stdinFd, uint64_t stdoutFd) {
	ProcessRequest request = {
		.name = name,
		.main = main,
		.argc = argc,
		.argv = argv,
		.foreground = foreground,
		.stdinFd = stdinFd,
		.stdoutFd = stdoutFd,
		.sharesJobWith = OWN_JOB,
	};
	return processManager_create(&request);
}
