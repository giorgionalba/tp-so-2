#include <stdbool.h>
#include <stddef.h>

#include "contextSwitch.h"
#include "cpu.h"
#include "processArguments.h"
#include "processContext.h"
#include "processManager.h"
#include "scheduler.h"
#include "stringUtils.h"

#define PROCESS_STACK_SIZE 0x4000
#define PROCESS_NAME_CAPACITY 32
#define FIRST_CREATED_PID 1
#define NO_EXIT_CODE 0

typedef struct {
	Pid pid;
	Pid parentPid;
	char name[PROCESS_NAME_CAPACITY];
	void *stack;
	uint64_t argc;
	char **argv;
	int64_t exitCode;
	bool inUse;
} ProcessControlBlock;

static MemoryManagerADT memoryManager;
static ProcessControlBlock processes[MAX_PROCESSES];
static Pid nextPid;

static void startProcess(ProcessMain main, uint64_t argc, char **argv) {
	processManager_exitCurrent(main(argc, argv));
}

static ProcessControlBlock *findFreeBlock(void) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		if (!processes[i].inUse)
			return &processes[i];
	}
	return NULL;
}

static ProcessControlBlock *findBlock(Pid pid) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		if (processes[i].inUse && processes[i].pid == pid)
			return &processes[i];
	}
	return NULL;
}

static bool reserveResources(ProcessControlBlock *block, uint64_t argc, char *const argv[]) {
	block->stack = allocMemory(memoryManager, PROCESS_STACK_SIZE);
	if (block->stack == NULL)
		return false;

	block->argv = copyArguments(memoryManager, argc, argv);
	if (block->argv == NULL) {
		freeMemory(memoryManager, block->stack);
		return false;
	}

	block->argc = argc;
	return true;
}

static void releaseResources(ProcessControlBlock *block) {
	releaseArguments(memoryManager, block->argv);
	freeMemory(memoryManager, block->stack);
}

static uint64_t buildStartContext(ProcessControlBlock *block, ProcessMain main) {
	EntryCall call = {
		.entryPoint = (uint64_t) startProcess,
		.firstArgument = (uint64_t) main,
		.secondArgument = block->argc,
		.thirdArgument = (uint64_t) block->argv,
	};
	return buildInitialContext(block->stack, PROCESS_STACK_SIZE, &call);
}

static void registerBlock(ProcessControlBlock *block, const char *name) {
	block->pid = nextPid++;
	block->parentPid = scheduler_getCurrentPid();
	copyString(block->name, name, PROCESS_NAME_CAPACITY);
	block->exitCode = NO_EXIT_CODE;
	block->inUse = true;
}

static Pid createWithInterruptsDisabled(const char *name, ProcessMain main, uint64_t argc, char *const argv[]) {
	ProcessControlBlock *block = findFreeBlock();
	if (block == NULL || !reserveResources(block, argc, argv))
		return INVALID_PID;

	if (scheduler_addProcess(nextPid, PRIORITY_DEFAULT, buildStartContext(block, main)) != 0) {
		releaseResources(block);
		return INVALID_PID;
	}

	registerBlock(block, name);
	return block->pid;
}

void processManager_init(MemoryManagerADT manager) {
	memoryManager = manager;
	nextPid = FIRST_CREATED_PID;
	for (size_t i = 0; i < MAX_PROCESSES; i++)
		processes[i].inUse = false;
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
	ProcessControlBlock *block = findBlock(pid);
	if (block != NULL)
		block->exitCode = exitCode;
	scheduler_terminate(pid);

	forceContextSwitch();
}
