#include <stdbool.h>
#include <stddef.h>

#include "process/processContext.h"
#include "process/processTable.h"
#include "process/scheduler.h"

#define IDLE_PID INVALID_PID

#define IDLE_STACK_QWORDS 512	// 4 KiB
#define STACK_ALIGNMENT 16

static size_t currentIndex = 0;				// indice del ultimo proceso de la tabla que tuvo la CPU
static ProcessControlBlock *current = NULL;	// NULL = scheduler sin iniciar
static uint8_t ticksLeft = 0;				// ticks extra que le quedan al actual antes de ceder la CPU

static ProcessControlBlock idle;			// fuera de la tabla: no participa del round robin
static uint64_t idleStack[IDLE_STACK_QWORDS] __attribute__((aligned(STACK_ALIGNMENT)));

static uint64_t buildIdleContext(void (*idleEntry)(void)) {
	EntryCall idleCall = {.entryPoint = (uint64_t) idleEntry};
	return buildInitialContext(idleStack, sizeof(idleStack), &idleCall);
}

static void initIdle(void (*idleEntry)(void)) {
	idle = (ProcessControlBlock) {
		.pid = IDLE_PID,
		.state = READY,
		.priority = PRIORITY_LOWEST,
		.rsp = buildIdleContext(idleEntry),
	};
}

static size_t indexOf(const ProcessControlBlock *process) {
	size_t index = 0;
	while (processTable_at(index) != process)
		index++;
	return index;
}

void scheduler_init(void (*idleEntry)(void), Pid runningPid) {
	initIdle(idleEntry);

	current = processTable_find(runningPid);
	if (current == NULL)
		return;

	current->state = RUNNING;
	currentIndex = indexOf(current);
	ticksLeft = current->priority;
}

int scheduler_admit(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	if (process == NULL || process->state != NEW || process->priority > PRIORITY_HIGHEST)
		return -1;

	process->state = READY;
	return 0;
}

static bool isAdmittedAndNotTerminated(const ProcessControlBlock *process) {
	return process != NULL && process->state != NEW && process->state != ZOMBIE;
}

int scheduler_block(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	if (!isAdmittedAndNotTerminated(process))
		return -1;

	process->state = BLOCKED;
	return 0;
}

int scheduler_setPriority(Pid pid, uint64_t priority) {
	ProcessControlBlock *process = processTable_find(pid);
	if (!isAdmittedAndNotTerminated(process) || priority > PRIORITY_HIGHEST)
		return -1;

	process->priority = (uint8_t) priority;
	return 0;
}

int scheduler_unblock(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	if (process == NULL)
		return -1;

	if (process->state == BLOCKED)
		process->state = READY;
	return 0;
}

bool scheduler_isBlocked(Pid pid) {
	const ProcessControlBlock *process = processTable_find(pid);
	return process != NULL && process->state == BLOCKED;
}

int scheduler_terminate(Pid pid) {
	ProcessControlBlock *process = processTable_find(pid);
	if (process == NULL)
		return -1;

	process->state = ZOMBIE;
	return 0;
}

static bool isRunnable(const ProcessControlBlock *process) {
	return process->state == READY && !process->blockedByUser;
}

Pid scheduler_getCurrentPid(void) {
	return current == NULL ? INVALID_PID : current->pid;
}

uint64_t scheduler_yield(uint64_t rsp) {
	ticksLeft = 0;
	return schedule(rsp);
}

uint64_t schedule(uint64_t rsp) {
	if (current == NULL)
		return rsp;

	current->rsp = rsp;
	if (current->state == RUNNING && ticksLeft > 0) {
		ticksLeft--;
		return rsp;
	}

	if (current->state == RUNNING)
		current->state = READY;

	// Recorre en circulo desde el siguiente; en la ultima vuelta llega al ultimo que corrio.
	// Si nadie esta READY, corre el idle.
	current = &idle;
	for (size_t offset = 1; offset <= MAX_PROCESSES; offset++) {
		size_t candidate = (currentIndex + offset) % MAX_PROCESSES;
		ProcessControlBlock *process = processTable_at(candidate);
		if (isRunnable(process)) {
			currentIndex = candidate;
			current = process;
			break;
		}
	}

	current->state = RUNNING;
	ticksLeft = current->priority;
	return current->rsp;
}
