#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#include "process/process.h"

void scheduler_init(void (*idleEntry)(void), Pid runningPid);

int scheduler_admit(Pid pid);

// Bloquea / desbloquea un proceso. Si se bloquea al actual, sigue corriendo hasta el proximo tick.
// Devuelven 0 si pudieron, -1 si no existe un proceso con ese pid.
int scheduler_block(Pid pid);
int scheduler_unblock(Pid pid);

int scheduler_setPriority(Pid pid, uint8_t priority);

int scheduler_terminate(Pid pid);

Pid scheduler_getCurrentPid(void);

uint64_t scheduler_yield(uint64_t rsp);

// Guarda rsp en el proceso actual. Si todavia le quedan ticks de su quantum (priority + 1)
// devuelve el mismo rsp; si no, elige el siguiente con Round Robin y devuelve su rsp.
// Si nadie esta READY devuelve el rsp del idle. Antes de scheduler_init devuelve el mismo rsp.
uint64_t schedule(uint64_t rsp);

#endif
