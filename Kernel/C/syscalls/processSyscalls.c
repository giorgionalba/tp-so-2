#include "process/contextSwitch.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscalls/processSyscalls.h"
#include "syscalls/syscallDispatcher.h"

static uint64_t sysGetPid(const SyscallArgs *args);
static uint64_t sysCreateProcess(const SyscallArgs *args);
static uint64_t sysExit(const SyscallArgs *args);
static uint64_t sysKill(const SyscallArgs *args);
static uint64_t sysNice(const SyscallArgs *args);
static uint64_t sysBlock(const SyscallArgs *args);
static uint64_t sysUnblock(const SyscallArgs *args);
static uint64_t sysYield(const SyscallArgs *args);
static uint64_t sysWait(const SyscallArgs *args);
static uint64_t sysProcessList(const SyscallArgs *args);

void registerProcessSyscalls(void) {
	registerSyscall(SYS_GETPID, sysGetPid);
	registerSyscall(SYS_CREATE_PROCESS, sysCreateProcess);
	registerSyscall(SYS_EXIT, sysExit);
	registerSyscall(SYS_KILL, sysKill);
	registerSyscall(SYS_NICE, sysNice);
	registerSyscall(SYS_BLOCK, sysBlock);
	registerSyscall(SYS_UNBLOCK, sysUnblock);
	registerSyscall(SYS_YIELD, sysYield);
	registerSyscall(SYS_WAIT, sysWait);
	registerSyscall(SYS_PROCESS_LIST, sysProcessList);
}

static uint64_t sysGetPid(const SyscallArgs *args) {
	return (uint64_t) scheduler_getCurrentPid();
}

static uint64_t sysCreateProcess(const SyscallArgs *args) {
	const char *name = (const char *) args->first;
	ProcessMain main = (ProcessMain) args->second;
	uint64_t argc = args->third;
	char *const *argv = (char *const *) args->fourth;
	bool foreground = args->fifth;

	return (uint64_t) processManager_create(name, main, argc, argv, foreground, STDIN, STDOUT);
}

static uint64_t sysExit(const SyscallArgs *args) {
	processManager_exitCurrent((int64_t) args->first);
	return 0;
}

static uint64_t sysKill(const SyscallArgs *args) {
	return (uint64_t) processManager_kill((Pid) args->first);
}

static uint64_t sysNice(const SyscallArgs *args) {
	if (args->second > PRIORITY_HIGHEST)
		return SYSCALL_ERROR;

	return (uint64_t) scheduler_setPriority((Pid) args->first, (uint8_t) args->second);
}

static uint64_t sysBlock(const SyscallArgs *args) {
	return (uint64_t) processManager_block((Pid) args->first);
}

static uint64_t sysUnblock(const SyscallArgs *args) {
	return (uint64_t) processManager_unblock((Pid) args->first);
}

static uint64_t sysYield(const SyscallArgs *args) {
	forceContextSwitch();
	return 0;
}

static uint64_t sysWait(const SyscallArgs *args) {
	int64_t *exitCode = (int64_t *) args->second;

	return (uint64_t) processManager_wait((Pid) args->first, exitCode);
}

static uint64_t sysProcessList(const SyscallArgs *args) {
	ProcessInfo *buffer = (ProcessInfo *) args->first;

	if (buffer == NULL)
		return SYSCALL_ERROR;

	return (uint64_t) processManager_list(buffer, (size_t) args->second);
}
