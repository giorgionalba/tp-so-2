#include <stdbool.h>
#include <stddef.h>

#include "arch/cpu.h"
#include "lib/stringUtils.h"
#include "process/contextSwitch.h"
#include "process/processArguments.h"
#include "process/processContext.h"
#include "process/processManager.h"
#include "process/processTable.h"
#include "process/scheduler.h"

#define PROCESS_STACK_SIZE 0x4000
#define SHELL_NAME "shell"
#define FIRST_CREATED_PID (SHELL_PID + 1)
#define WAIT_SUCCESS 0
#define WAIT_ERROR -1
#define CONTROL_SUCCESS 0
#define CONTROL_ERROR -1
#define KILLED_EXIT_CODE -1

static MemoryManagerADT memoryManager;
static PipeRegistryADT pipeRegistry;
static SemaphoreRegistryADT semaphoreRegistry;
static Pid nextPid;
static Pid foregroundJob;

static void startProcess(ProcessMain main, uint64_t argc, char **argv) {
	processManager_exitCurrent(main(argc, argv));
}

static void describe(ProcessControlBlock *process, const char *name, Pid parentPid) {
	copyString(process->name, name, PROCESS_NAME_CAPACITY);
	process->parentPid = parentPid;
	process->priority = PRIORITY_DEFAULT;
	process->waitingFor = INVALID_PID;
}

static PipeEnd pipeEndOf(const FileDescriptorTable *descriptors, uint64_t fd) {
	return fileDescriptorTable_targetOf(descriptors, fd) == IO_PIPE_READ_END ? PIPE_READ_END : PIPE_WRITE_END;
}

static void closeDescriptor(FileDescriptorTable *descriptors, uint64_t fd) {
	PipeADT pipe = fileDescriptorTable_pipeOf(descriptors, fd);
	PipeEnd end = pipeEndOf(descriptors, fd);

	fileDescriptorTable_close(descriptors, fd);
	if (pipe != NULL)
		pipeRegistry_close(pipeRegistry, pipe, end);
}

static bool attachTheInheritedPipes(FileDescriptorTable *descriptors) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++) {
		PipeADT pipe = fileDescriptorTable_pipeOf(descriptors, fd);
		if (pipe != NULL && !pipeRegistry_attach(pipeRegistry, pipe, pipeEndOf(descriptors, fd))) {
			for (uint64_t attached = 0; attached < fd; attached++)
				closeDescriptor(descriptors, attached);
			return false;
		}
	}
	return true;
}

static bool inheritDescriptors(ProcessControlBlock *process, const ProcessControlBlock *parent, uint64_t stdinFd, uint64_t stdoutFd) {
	if (!fileDescriptorTable_inherit(&process->fileDescriptors, &parent->fileDescriptors, stdinFd, stdoutFd))
		return false;

	return attachTheInheritedPipes(&process->fileDescriptors);
}

static void closeDescriptors(ProcessControlBlock *process) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		closeDescriptor(&process->fileDescriptors, fd);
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

static bool isAlive(const ProcessControlBlock *process) {
	return process->state == READY || process->state == RUNNING || process->state == BLOCKED;
}

static ProcessControlBlock *findAlive(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	return process != NULL && isAlive(process) ? process : NULL;
}

static bool isInTheForeground(const ProcessControlBlock *process) {
	return isAlive(process) && process->jobId == foregroundJob;
}

static bool isForegroundChild(const ProcessControlBlock *process) {
	return process->pid != SHELL_PID && isInTheForeground(process);
}

static bool isMemberOf(const ProcessControlBlock *process, Pid jobId) {
	return isAlive(process) && process->jobId == jobId && process->parentPid == SHELL_PID;
}

static bool wantsOwnJob(const ProcessRequest *request) {
	return request->sharesJobWith == OWN_JOB;
}

static bool canShareTheJobOf(Pid partnerPid, Pid creatorPid) {
	const ProcessControlBlock *partner = findAlive(partnerPid);
	return partner != NULL && partner->parentPid == creatorPid;
}

static bool isAValidJobRequest(const ProcessRequest *request, Pid creatorPid) {
	return wantsOwnJob(request) || canShareTheJobOf(request->sharesJobWith, creatorPid);
}

static void startOwnJob(ProcessControlBlock *process, const ProcessControlBlock *creator, bool foreground) {
	bool takesTheForeground = foreground && isInTheForeground(creator);

	process->jobId = takesTheForeground && creator->pid != SHELL_PID ? creator->jobId : process->pid;
	if (takesTheForeground && creator->pid == SHELL_PID)
		foregroundJob = process->jobId;
}

static void assignJob(ProcessControlBlock *process, const ProcessRequest *request) {
	if (wantsOwnJob(request))
		startOwnJob(process, processTable_find(process->parentPid), request->foreground);
	else
		process->jobId = processTable_find(request->sharesJobWith)->jobId;
}

static bool hasAnotherMember(Pid jobId, const ProcessControlBlock *leaving) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (process != leaving && isMemberOf(process, jobId))
			return true;
	}
	return false;
}

static void sendTheJobToTheBackground(Pid jobId) {
	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		ProcessControlBlock *process = processTable_at(i);
		if (process->state != FREE && process->jobId == jobId)
			process->jobId = process->pid;
	}
}

static void giveTheForegroundBackIfTheJobEnded(const ProcessControlBlock *leaving) {
	if (!isMemberOf(leaving, foregroundJob) || hasAnotherMember(foregroundJob, leaving))
		return;

	sendTheJobToTheBackground(foregroundJob);
	foregroundJob = SHELL_PID;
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

static bool prepareToRun(ProcessControlBlock *process, const ProcessRequest *request) {
	if (!reserveResources(process, request->argc, request->argv)) {
		processTable_release(process);
		return false;
	}

	if (!inheritDescriptors(process, processTable_find(process->parentPid), request->stdinFd, request->stdoutFd)) {
		releaseProcess(process);
		return false;
	}

	process->rsp = buildStartContext(process, request->main);
	if (scheduler_admit(process->pid) != 0) {
		closeDescriptors(process);
		releaseProcess(process);
		return false;
	}
	return true;
}

static Pid createWithInterruptsDisabled(const ProcessRequest *request) {
	releaseOrphanZombies();
	Pid creatorPid = scheduler_getCurrentPid();
	if (!isAValidJobRequest(request, creatorPid))
		return INVALID_PID;

	ProcessControlBlock *process = processTable_reserve(nextPid);
	if (process == NULL)
		return INVALID_PID;

	describe(process, request->name, creatorPid);
	if (!prepareToRun(process, request))
		return INVALID_PID;

	assignJob(process, request);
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

static void finish(ProcessControlBlock *process, int64_t exitCode) {
	process->exitCode = exitCode;
	closeDescriptors(process);
	semaphoreRegistry_releaseAll(semaphoreRegistry, process->pid);
	giveTheForegroundBackIfTheJobEnded(process);
	orphanChildrenOf(process->pid);
	wakeParentWaitingFor(process);
}

static void terminate(ProcessControlBlock *process, int64_t exitCode) {
	finish(process, exitCode);
	scheduler_terminate(process->pid);
}

void processManager_init(MemoryManagerADT manager, PipeRegistryADT pipes, SemaphoreRegistryADT semaphores) {
	memoryManager = manager;
	pipeRegistry = pipes;
	semaphoreRegistry = semaphores;
	nextPid = FIRST_CREATED_PID;
	foregroundJob = SHELL_PID;
	processTable_init();
	ProcessControlBlock *shell = processTable_reserve(SHELL_PID);
	describe(shell, SHELL_NAME, INVALID_PID);
	fileDescriptorTable_init(&shell->fileDescriptors);
	shell->jobId = SHELL_PID;
}

Pid processManager_create(const ProcessRequest *request) {
	if (request == NULL || request->name == NULL || request->main == NULL)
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

static ProcessControlBlock *findControllable(Pid pid) {
	ProcessControlBlock *process = findAlive(pid);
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

static int blockWithInterruptsDisabled(Pid pid) {
	if (findControllable(pid) == NULL)
		return CONTROL_ERROR;

	scheduler_block(pid);
	if (pid == scheduler_getCurrentPid())
		forceContextSwitch();
	return CONTROL_SUCCESS;
}

static int unblockWithInterruptsDisabled(Pid pid) {
	if (findControllable(pid) == NULL)
		return CONTROL_ERROR;

	scheduler_unblock(pid);
	return CONTROL_SUCCESS;
}

static int runWithInterruptsDisabled(int (*operation)(Pid), Pid pid) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = operation(pid);
	restoreInterruptState(previousState);
	return result;
}

int processManager_kill(Pid pid) {
	return runWithInterruptsDisabled(killWithInterruptsDisabled, pid);
}

static size_t collectTheForeground(Pid foreground[]) {
	size_t count = 0;

	for (size_t i = 0; i < MAX_PROCESSES; i++) {
		const ProcessControlBlock *process = processTable_at(i);
		if (isForegroundChild(process))
			foreground[count++] = process->pid;
	}
	return count;
}

static int killTheForegroundWithInterruptsDisabled(void) {
	Pid foreground[MAX_PROCESSES];
	size_t count = collectTheForeground(foreground);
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

static bool isForegroundWithInterruptsDisabled(Pid pid) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process != NULL && isInTheForeground(process);
}

bool processManager_isForeground(Pid pid) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool foreground = isForegroundWithInterruptsDisabled(pid);
	restoreInterruptState(previousState);
	return foreground;
}

static IoTarget ioTargetWithInterruptsDisabled(Pid pid, uint64_t fd) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? IO_CLOSED : fileDescriptorTable_targetOf(&process->fileDescriptors, fd);
}

IoTarget processManager_ioTargetOf(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	IoTarget target = ioTargetWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return target;
}

static PipeADT pipeWithInterruptsDisabled(Pid pid, uint64_t fd) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process == NULL ? NULL : fileDescriptorTable_pipeOf(&process->fileDescriptors, fd);
}

PipeADT processManager_pipeOf(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	PipeADT pipe = pipeWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return pipe;
}

static int64_t openPipeWithInterruptsDisabled(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn) {
	ProcessControlBlock *process = findAlive(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	int64_t fd = fileDescriptorTable_firstFree(&process->fileDescriptors);
	if (fd == NO_FREE_DESCRIPTOR || !pipeRegistry_attach(pipeRegistry, pipe, end))
		return CONTROL_ERROR;

	fileDescriptorTable_setPipe(&process->fileDescriptors, (uint64_t) fd, pipe, end);
	if (closeOnSpawn)
		fileDescriptorTable_markCloseOnSpawn(&process->fileDescriptors, (uint64_t) fd);
	return fd;
}

int64_t processManager_openPipe(Pid pid, PipeADT pipe, PipeEnd end, bool closeOnSpawn) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int64_t result = openPipeWithInterruptsDisabled(pid, pipe, end, closeOnSpawn);
	restoreInterruptState(previousState);
	return result;
}

static int closeDescriptorWithInterruptsDisabled(Pid pid, uint64_t fd) {
	ProcessControlBlock *process = findAlive(pid);
	if (process == NULL)
		return CONTROL_ERROR;

	if (fileDescriptorTable_targetOf(&process->fileDescriptors, fd) == IO_CLOSED)
		return CONTROL_ERROR;

	closeDescriptor(&process->fileDescriptors, fd);
	return CONTROL_SUCCESS;
}

int processManager_closeDescriptor(Pid pid, uint64_t fd) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int result = closeDescriptorWithInterruptsDisabled(pid, fd);
	restoreInterruptState(previousState);
	return result;
}

static uint64_t basePointerOf(const ProcessControlBlock *process) {
	return process->stack == NULL ? 0 : (uint64_t) process->stack + PROCESS_STACK_SIZE;
}

static ProcessInfo describeForListing(const ProcessControlBlock *process) {
	ProcessInfo info = {
		.pid = process->pid,
		.parentPid = process->parentPid,
		.state = process->state,
		.priority = process->priority,
		.stackPointer = process->rsp,
		.basePointer = basePointerOf(process),
		.foreground = isInTheForeground(process),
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

size_t processManager_list(ProcessInfo *buffer, size_t capacity) {
	InterruptState previousState = saveInterruptStateAndDisable();
	size_t listed = listWithInterruptsDisabled(buffer, capacity);
	restoreInterruptState(previousState);
	return listed;
}
