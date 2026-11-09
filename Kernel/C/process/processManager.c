#include <stdbool.h>
#include <stddef.h>

#include "arch/cpu.h"
#include "lib/stringUtils.h"
#include "process/contextSwitch.h"
#include "process/jobControl.h"
#include "process/processArguments.h"
#include "process/processContext.h"
#include "process/processDescriptors.h"
#include "process/processManager.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "syscallAbi.h"

#define PROCESS_STACK_SIZE 0x4000
#define SHELL_NAME "sh"
#define NO_ARGUMENTS 0
#define FIRST_CREATED_PID (SHELL_PID + 1)
#define WAIT_SUCCESS 0
#define WAIT_ERROR -1
#define CONTROL_SUCCESS 0
#define CONTROL_ERROR -1
#define KILLED_EXIT_CODE -1

static MemoryManagerADT memoryManager;
static UserMemoryADT userMemory;
static SemaphoreRegistryADT semaphoreRegistry;
static Pid nextPid;

static void describe(ProcessControlBlock *process, const char *name, Pid parentPid) {
	copyString(process->name, name, PROCESS_NAME_CAPACITY);
	process->parentPid = parentPid;
	process->priority = PRIORITY_DEFAULT;
	process->waitingFor = INVALID_PID;
	process->fontColor = DEFAULT_FONT_COLOR;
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

	process->stackBase = (uint64_t) process->stack + PROCESS_STACK_SIZE;
	process->argc = argc;
	return true;
}

static void releaseProcess(ProcessControlBlock *process) {
	releaseArguments(memoryManager, process->argv);
	freeMemory(memoryManager, process->stack);
	processTable_release(process);
}

static bool isOrphanZombie(const ProcessControlBlock *process, Pid runningPid) {
	return process->state == ZOMBIE && process->parentPid == INVALID_PID && process->pid != runningPid;
}

static void releaseOrphanZombies(void) {
	Pid runningPid = scheduler_getCurrentPid();
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		ProcessControlBlock *process = processTable_at(i);
		if (isOrphanZombie(process, runningPid))
			releaseProcess(process);
	}
}

static uint64_t buildStartContext(ProcessControlBlock *process, const ProcessRequest *request) {
	EntryCall call = {
		.entryPoint = (uint64_t) request->entry,
		.firstArgument = (uint64_t) request->main,
		.secondArgument = process->argc,
		.thirdArgument = (uint64_t) process->argv,
	};
	return buildInitialContext(process->stack, PROCESS_STACK_SIZE, &call);
}

static bool prepareToRun(ProcessControlBlock *process, const ProcessRequest *request) {
	if (!reserveResources(process, request->argc, request->argv)) {
		processTable_release(process);
		return false;
	}

	if (!processDescriptors_inherit(process, processTable_find(process->parentPid), request->stdinFd, request->stdoutFd)) {
		releaseProcess(process);
		return false;
	}

	process->rsp = buildStartContext(process, request);
	if (scheduler_admit(process->pid) != 0) {
		processDescriptors_closeAll(process);
		releaseProcess(process);
		return false;
	}
	return true;
}

static Pid createWithInterruptsDisabled(const ProcessRequest *request) {
	releaseOrphanZombies();
	Pid creatorPid = scheduler_getCurrentPid();

	ProcessControlBlock *process = processTable_reserve(nextPid);
	if (process == NULL)
		return INVALID_PID;

	describe(process, request->name, creatorPid);
	if (!prepareToRun(process, request))
		return INVALID_PID;

	jobControl_assign(process, request);
	return nextPid++;
}

static void sleepUntilChildExits(Pid parentPid, Pid childPid) {
	processTable_find(parentPid)->waitingFor = childPid;
	scheduler_block(parentPid);
	forceContextSwitch();
}

static int waitWithInterruptsDisabled(Pid childPid, int64_t *exitCode) {
	Pid parentPid = scheduler_getCurrentPid();
	ProcessControlBlock *child = processTable_find(childPid);
	if (child == NULL || child->parentPid != parentPid)
		return WAIT_ERROR;

	while (child->state != ZOMBIE)
		sleepUntilChildExits(parentPid, childPid);

	if (exitCode != NULL)
		*exitCode = child->exitCode;
	releaseProcess(child);
	return WAIT_SUCCESS;
}

static void orphanChildrenOf(Pid parentPid) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		ProcessControlBlock *process = processTable_at(i);
		if (process->state != FREE && process->parentPid == parentPid)
			process->parentPid = INVALID_PID;
	}
}

static void wakeParentWaitingFor(const ProcessControlBlock *child) {
	ProcessControlBlock *parent = processTable_find(child->parentPid);
	if (parent == NULL || parent->waitingFor != child->pid)
		return;

	parent->waitingFor = INVALID_PID;
	scheduler_unblock(parent->pid);
}

static void finish(ProcessControlBlock *process, int64_t exitCode) {
	process->exitCode = exitCode;
	processDescriptors_closeAll(process);
	semaphoreRegistry_releaseAll(semaphoreRegistry, process->pid);
	userMemory_releaseAll(userMemory, process->pid);
	jobControl_leave(process);
	orphanChildrenOf(process->pid);
	wakeParentWaitingFor(process);
}

static void terminate(ProcessControlBlock *process, int64_t exitCode) {
	finish(process, exitCode);
	scheduler_terminate(process->pid);
}

static ProcessControlBlock *findControllable(Pid pid) {
	ProcessControlBlock *process = processTable_findAlive(pid);
	return process != NULL && process->pid != SHELL_PID ? process : NULL;
}

static int killWithInterruptsDisabled(Pid pid) {
	ProcessControlBlock *process = findControllable(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	if (pid == scheduler_getCurrentPid()) {
		processManager_exitCurrent(KILLED_EXIT_CODE);
	} else {
		terminate(process, KILLED_EXIT_CODE);
		releaseOrphanZombies();
	}
	return CONTROL_SUCCESS;
}

static int killTheForegroundWithInterruptsDisabled(void) {
	Pid foreground[MAX_PROCESSES];
	size_t count = jobControl_collectTheForeground(foreground);
	Pid runningPid = scheduler_getCurrentPid();
	bool runningIsInTheForeground = false;

	for (size_t i = 0; i < count; i++) {
		if (foreground[i] == runningPid)
			runningIsInTheForeground = true;
		else
			killWithInterruptsDisabled(foreground[i]);
	}

	if (runningIsInTheForeground)
		killWithInterruptsDisabled(runningPid);
	return count > 0 ? CONTROL_SUCCESS : CONTROL_ERROR;
}

static int blockWithInterruptsDisabled(Pid pid) {
	ProcessControlBlock *process = findControllable(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	process->blockedByUser = true;
	if (pid == scheduler_getCurrentPid())
		forceContextSwitch();
	return CONTROL_SUCCESS;
}

static int unblockWithInterruptsDisabled(Pid pid) {
	ProcessControlBlock *process = findControllable(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	process->blockedByUser = false;
	return CONTROL_SUCCESS;
}

static int runWithInterruptsDisabled(int (*operation)(Pid), Pid pid) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = operation(pid);
	restoreInterruptState(previousState);
	return result;
}

static ProcessInfo describeForListing(const ProcessControlBlock *process) {
	ProcessInfo info = {
		.pid = process->pid,
		.parentPid = process->parentPid,
		.state = process->state,
		.priority = process->priority,
		.stackPointer = process->rsp,
		.basePointer = process->stackBase,
		.foreground = jobControl_isInTheForeground(process),
		.blockedByUser = process->blockedByUser,
	};
	copyString(info.name, process->name, PROCESS_NAME_CAPACITY);
	return info;
}

static size_t listWithInterruptsDisabled(ProcessInfo *buffer, size_t capacity) {
	size_t listed = 0;
	for (size_t i = 0; i < MAX_PROCESSES && listed < capacity; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (process->state != FREE)
			buffer[listed++] = describeForListing(process);
	}
	return listed;
}

static bool isForegroundWithInterruptsDisabled(Pid pid) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process != NULL && jobControl_isInTheForeground(process);
}

static int setFontColorWithInterruptsDisabled(Pid pid, uint32_t color) {
	ProcessControlBlock *process = processTable_findAlive(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	process->fontColor = color;
	return CONTROL_SUCCESS;
}

static uint32_t fontColorWithInterruptsDisabled(Pid pid) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? DEFAULT_FONT_COLOR : process->fontColor;
}

void processManager_init(MemoryManagerADT manager, UserMemoryADT processesMemory, PipeRegistryADT pipes, SemaphoreRegistryADT semaphores) {
	memoryManager = manager;
	userMemory = processesMemory;
	processDescriptors_init(pipes);
	semaphoreRegistry = semaphores;
	nextPid = FIRST_CREATED_PID;
	processTable_init();
	ProcessControlBlock *shell = processTable_reserve(SHELL_PID);
	describe(shell, SHELL_NAME, INVALID_PID);
	fileDescriptorTable_init(&shell->fileDescriptors);
	jobControl_init(shell);
}

bool processManager_prepareShell(void (*entry)(void), uint64_t *context) {
	ProcessControlBlock *shell = processTable_find(SHELL_PID);
	if (!reserveResources(shell, NO_ARGUMENTS, NULL))
		return false;

	EntryCall call = {.entryPoint = (uint64_t) entry};
	shell->rsp = buildInitialContext(shell->stack, PROCESS_STACK_SIZE, &call);
	*context = shell->rsp;
	return true;
}

uint64_t processManager_shellInitialStackPointer(void) {
	return initialStackPointer(processTable_find(SHELL_PID)->stack, PROCESS_STACK_SIZE);
}

Pid processManager_create(const ProcessRequest *request) {
	if (request == NULL || request->name == NULL || request->entry == NULL || request->main == NULL)
		return INVALID_PID;

	InterruptState previousState = saveInterruptStateAndDisable();
	Pid pid = createWithInterruptsDisabled(request);
	restoreInterruptState(previousState);
	return pid;
}

int processManager_wait(Pid childPid, int64_t *exitCode) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = waitWithInterruptsDisabled(childPid, exitCode);
	restoreInterruptState(previousState);
	return result;
}

void processManager_exitCurrent(int64_t exitCode) {
	disableInterrupts();

	ProcessControlBlock *process = processTable_find(scheduler_getCurrentPid());
	if (process != NULL)
		terminate(process, exitCode);
	releaseOrphanZombies();

	forceContextSwitch();
}

int processManager_kill(Pid pid) {
	return runWithInterruptsDisabled(killWithInterruptsDisabled, pid);
}

int processManager_killForeground(void) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = killTheForegroundWithInterruptsDisabled();
	restoreInterruptState(previousState);
	return result;
}

int processManager_block(Pid pid) {
	return runWithInterruptsDisabled(blockWithInterruptsDisabled, pid);
}

int processManager_unblock(Pid pid) {
	return runWithInterruptsDisabled(unblockWithInterruptsDisabled, pid);
}

size_t processManager_list(ProcessInfo *buffer, size_t capacity) {
	InterruptState previousState = saveInterruptStateAndDisable();
	size_t listed = listWithInterruptsDisabled(buffer, capacity);
	restoreInterruptState(previousState);
	return listed;
}

bool processManager_isForeground(Pid pid) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool foreground = isForegroundWithInterruptsDisabled(pid);
	restoreInterruptState(previousState);
	return foreground;
}

int processManager_setFontColor(Pid pid, uint32_t color) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = setFontColorWithInterruptsDisabled(pid, color);
	restoreInterruptState(previousState);
	return result;
}

uint32_t processManager_fontColorOf(Pid pid) {
	InterruptState previousState = saveInterruptStateAndDisable();
	uint32_t color = fontColorWithInterruptsDisabled(pid);
	restoreInterruptState(previousState);
	return color;
}
