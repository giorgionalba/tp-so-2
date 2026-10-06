#include <stddef.h>

#include "scheduler.h"

#define SHELL_PID 0
#define IDLE_PID -1				// el idle no esta en la tabla de procesos
#define DEFAULT_PRIORITY PRIORITY_LOWEST

#define IDLE_STACK_QWORDS 512	// 4 KiB
#define KERNEL_CODE_SELECTOR 0x08
#define RFLAGS_INTERRUPTS_ON 0x202	// IF=1; el bit 1 vale 1 siempre
#define PUSHSTATE_REGISTERS 15

static Process processes[MAX_PROCESSES];
static uint64_t processCount = 0;
static uint64_t currentIndex = 0;			// indice del ultimo proceso de la tabla que tuvo la CPU
static Process *current = NULL;				// NULL = scheduler sin iniciar
static uint8_t ticksLeft = 0;				// ticks extra que le quedan al actual antes de ceder la CPU

static Process idle;						// fuera de la tabla: no participa del round robin
static uint64_t idleStack[IDLE_STACK_QWORDS] __attribute__((aligned(16)));

static void fillProcess(Process *process, Pid pid, ProcessState state, uint8_t priority, uint64_t rsp) {
	process->pid = pid;
	process->state = state;
	process->priority = priority;
	process->rsp = rsp;
}

// Arma el stack como si el proceso hubiera sido interrumpido justo antes de empezar:
// lo que lee iretq y, debajo, los 15 registros de pushState. Devuelve el rsp a guardar en el PCB.
static uint64_t buildInitialStack(uint64_t *stack, uint64_t stackQwords, void (*entryPoint)(void)) {
	uint64_t *sp = stack + stackQwords;
	uint64_t processRsp = (uint64_t) (sp - 1);	// al entrar a una funcion rsp = 8 (mod 16)

	*--sp = 0;						// SS
	*--sp = processRsp;				// RSP
	*--sp = RFLAGS_INTERRUPTS_ON;	// RFLAGS
	*--sp = KERNEL_CODE_SELECTOR;	// CS
	*--sp = (uint64_t) entryPoint;	// RIP
	for (int i = 0; i < PUSHSTATE_REGISTERS; i++)
		*--sp = 0;					// rax..r15

	return (uint64_t) sp;
}

static Process *findProcess(Pid pid) {
	for (uint64_t i = 0; i < processCount; i++) {
		if (processes[i].pid == pid)
			return &processes[i];
	}
	return NULL;
}

void scheduler_init(void (*idleEntry)(void)) {
	fillProcess(&idle, IDLE_PID, READY, PRIORITY_LOWEST, buildInitialStack(idleStack, IDLE_STACK_QWORDS, idleEntry));

	fillProcess(&processes[0], SHELL_PID, RUNNING, DEFAULT_PRIORITY, 0);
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
	if (process == NULL)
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
