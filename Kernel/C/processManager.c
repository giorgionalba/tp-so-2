#include <stdbool.h>
#include <stddef.h>

#include "contextSwitch.h"
#include "cpu.h"
#include "processArguments.h"
#include "processContext.h"
#include "processManager.h"
#include "processTable.h"
#include "scheduler.h"
#include "stringUtils.h"

#define PROCESS_STACK_SIZE 0x4000
#define SHELL_NAME "shell"
#define FIRST_CREATED_PID (SHELL_PID + 1)

static MemoryManagerADT memoryManager;
static Pid nextPid;

static void startProcess(ProcessMain main, uint64_t argc, char **argv) {
	processManager_exitCurrent(main(argc, argv));
}

static void describe(ProcessControlBlock *process, const char *name, Pid parentPid) {
	copyString(process->name, name, PROCESS_NAME_CAPACITY);
	process->parentPid = parentPid;
	process->priority = PRIORITY_DEFAULT;
}

static bool reserveResources(ProcessControlBlock *process, uint64_t argc, char *const argv[]) {
	process->stack = allocMemory(memoryManager, PROCESS_STACK_SIZE);
	if (process->stack == NULL)
		return false;

	process->argv = copyArguments(memoryManager, argc, argv);
	if (process->argv == NULL) {
		freeMemory(memoryManager, process->stack);
		return false;
	}

	process->argc = argc;
	return true;
}

static void releaseResources(ProcessControlBlock *process) {
	releaseArguments(memoryManager, process->argv);
	freeMemory(memoryManager, process->stack);
}

static uint64_t buildStartContext(ProcessControlBlock *process, ProcessMain main) {
	EntryCall call = {
		.entryPoint = (uint64_t) startProcess,
		.firstArgument = (uint64_t) main,
		.secondArgument = process->argc,
		.thirdArgument = (uint64_t) process->argv,
	};
	return buildInitialContext(process->stack, PROCESS_STACK_SIZE, &call);
}

static Pid createWithInterruptsDisabled(const char *name, ProcessMain main, uint64_t argc, char *const argv[]) {
	ProcessControlBlock *process = processTable_reserve(nextPid);
	if (process == NULL)
		return INVALID_PID;

	describe(process, name, scheduler_getCurrentPid());
	if (!reserveResources(process, argc, argv)) {
		processTable_release(process);
		return INVALID_PID;
	}

	process->rsp = buildStartContext(process, main);
	if (scheduler_admit(process->pid) != 0) {
		releaseResources(process);
		processTable_release(process);
		return INVALID_PID;
	}

	return nextPid++;
}

void processManager_init(MemoryManagerADT manager) {
	memoryManager = manager;
	nextPid = FIRST_CREATED_PID;
	processTable_init();
	describe(processTable_reserve(SHELL_PID), SHELL_NAME, INVALID_PID);
}

Pid processManager_create(const char *name, ProcessMain main, uint64_t argc, char *const argv[]) {
	if (name == NULL || main == NULL)
		return INVALID_PID;

	InterruptState previousState = saveInterruptStateAndDisable();
	Pid pid = createWithInterruptsDisabled(name, main, argc, argv);
	restoreInterruptState(previousState);
	return pid;
}

void processManager_exitCurrent(int64_t exitCode) {
	saveInterruptStateAndDisable();

	Pid pid = scheduler_getCurrentPid();
	ProcessControlBlock *process = processTable_find(pid);
	if (process != NULL)
		process->exitCode = exitCode;
	scheduler_terminate(pid);

	forceContextSwitch();
}
