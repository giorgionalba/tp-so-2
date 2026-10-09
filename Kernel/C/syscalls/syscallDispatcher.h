#ifndef SYSCALL_DISPATCHER_H
#define SYSCALL_DISPATCHER_H

#include <stdint.h>

#include "syscallAbi.h"

#define SYSCALL_ERROR ((uint64_t) -1)

// Argumentos de una syscall tal como llegan desde user space (rsi, rdx, rcx, r8, r9).
typedef struct {
	uint64_t first;
	uint64_t second;
	uint64_t third;
	uint64_t fourth;
	uint64_t fifth;
} SyscallArgs;

typedef uint64_t (*SyscallHandler)(const SyscallArgs *args);

// Asocia un handler a un numero de syscall. Pasar NULL la desregistra.
// Devuelve 0 si pudo, -1 si el numero no es una syscall valida.
int registerSyscall(Syscall number, SyscallHandler handler);

// Punto de entrada desde _syscallHandler (interrupts.asm). Devuelve SYSCALL_ERROR
// si el numero es invalido o no tiene handler registrado.
uint64_t syscallDispatcher(uint64_t number, uint64_t first, uint64_t second, uint64_t third, uint64_t fourth, uint64_t fifth);

#endif
