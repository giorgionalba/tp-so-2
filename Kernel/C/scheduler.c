#include <stddef.h>

#include "processContext.h"
#include "scheduler.h"

#define SHELL_PID 0
#define IDLE_PID INVALID_PID

#define IDLE_STACK_QWORDS 512	// 4 KiB
#define STACK_ALIGNMENT 16

static Process processes[MAX_PROCESSES];
static uint64_t processCount = 0;
static uint64_t currentIndex = 0;			// indice del ultimo proceso de la tabla que tuvo la CPU
static Process *current = NULL;				// NULL = scheduler sin iniciar
static uint8_t ticksLeft = 0;				// ticks extra que le quedan al actual antes de ceder la CPU

static Process idle;						// fuera de la tabla: no participa del round robin
static uint64_t idleStack[IDLE_STACK_QWORDS] __attribute__((aligned(STACK_ALIGNMENT)));

static void fillProcess(Process *process, Pid pid, ProcessState state, uint8_t priority, uint64_t rsp) {
	process->pid = pid;
	process->state = state;
	process->priority = priority;
	process->rsp = rsp;
}

static uint64_t buildIdleContext(void (*idleEntry)(void)) {
	EntryCall idleCall = {.entryPoint = (uint64_t) idleEntry};
	return buildInitialContext(idleStack, sizeof(idleStack), &idleCall);
}

static Process *findProcess(Pid pid) {
	for (uint64_t i = 0; i < processCount; i++) {
		if (processes[i].pid == pid)
			return &processes[i];
	}
	return NULL;
}

void scheduler_init(void (*idleEntry)(void)) {
	fillProcess(&idle, IDLE_PID, READY, PRIORITY_LOWEST, buildIdleContext(idleEntry));

	fillProcess(&processes[0], SHELL_PID, RUNNING, PRIORITY_DEFAULT, 0);
	processCount = 1;
	currentIndex = 0;
	current = &processes[0];
	ticksLeft = current->priority;
}

int scheduler_addProcess(Pid pid, uint8_t priority, uint64_t rsp) {
	if (processCount >= MAX_PROCESSES || priority > PRIORITY_HIGHEST)
		return -1;

	fillProcess(&processes[processCount], pid, READY, priority, rsp);
	processCount++;
	return 0;
}

int scheduler_block(Pid pid) {
	Process *process = findProcess(pid);
	if (process == NULL || process->state == ZOMBIE)
		return -1;

	process->state = BLOCKED;
	return 0;
}

int scheduler_unblock(Pid pid) {
	Process *process = findProcess(pid);
	if (process == NULL)
		return -1;

	if (process->state == BLOCKED)
		process->state = READY;
	return 0;
}

int scheduler_terminate(Pid pid) {
	Process *process = findProcess(pid);
	if (process == NULL)
		return -1;

	process->state = ZOMBIE;
	return 0;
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
	for (uint64_t offset = 1; offset <= processCount; offset++) {
		uint64_t candidate = (currentIndex + offset) % processCount;
		if (processes[candidate].state == READY) {
			currentIndex = candidate;
			current = &processes[candidate];
			break;
		}
	}

	current->state = RUNNING;
	ticksLeft = current->priority;
	return current->rsp;
}
