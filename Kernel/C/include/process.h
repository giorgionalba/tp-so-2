#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>

typedef int64_t Pid;

#define INVALID_PID ((Pid) -1)
#define SHELL_PID 0

#define PROCESS_NAME_CAPACITY 32

// Un proceso de prioridad p corre p + 1 ticks seguidos antes de ceder la CPU.
#define PRIORITY_LOWEST 0
#define PRIORITY_HIGHEST 2
#define PRIORITY_DEFAULT PRIORITY_LOWEST

typedef enum {
	FREE,
	NEW,
	READY,		// puede correr, espera su turno
	RUNNING,	// es el que tiene la CPU ahora
	BLOCKED,	// no puede correr hasta que lo desbloqueen
	ZOMBIE
} ProcessState;

typedef struct {
	Pid pid;
	Pid parentPid;
	char name[PROCESS_NAME_CAPACITY];
	ProcessState state;
	uint8_t priority;
	uint64_t rsp;		// donde quedo su stack despues de pushState; lo lee y escribe schedule
	void *stack;
	uint64_t argc;
	char **argv;
	int64_t exitCode;
	Pid waitingFor;
} ProcessControlBlock;

#endif
