#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#include "process.h"

#define MAX_PROCESSES 64

// Reinicia el scheduler y registra lo que se esta ejecutando ahora (main/shell) como proceso 0.
// Su rsp se completa en el primer schedule. idleEntry es lo que corre cuando nadie esta READY.
void scheduler_init(void (*idleEntry)(void));

// Agrega un proceso READY cuyo stack ya esta armado en rsp. Uso interno del kernel.
// Devuelve 0 si pudo, -1 si no hay lugar o la prioridad no es valida.
int scheduler_addProcess(Pid pid, uint8_t priority, uint64_t rsp);

// Bloquea / desbloquea un proceso. Si se bloquea al actual, sigue corriendo hasta el proximo tick.
// Devuelven 0 si pudieron, -1 si no existe un proceso con ese pid.
int scheduler_block(Pid pid);
int scheduler_unblock(Pid pid);

int scheduler_terminate(Pid pid);

Pid scheduler_getCurrentPid(void);

uint64_t scheduler_yield(uint64_t rsp);

// Guarda rsp en el proceso actual. Si todavia le quedan ticks de su quantum (priority + 1)
// devuelve el mismo rsp; si no, elige el siguiente con Round Robin y devuelve su rsp.
// Si nadie esta READY devuelve el rsp del idle. Antes de scheduler_init devuelve el mismo rsp.
uint64_t schedule(uint64_t rsp);

#endif
