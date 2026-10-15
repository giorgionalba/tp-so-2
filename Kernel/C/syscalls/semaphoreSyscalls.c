#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process/scheduler.h"
#include "syscalls/semaphoreSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define SYSCALL_SUCCESS 0

static uint64_t sysSemOpen(const SyscallArgs *args);
static uint64_t sysSemWait(const SyscallArgs *args);
static uint64_t sysSemPost(const SyscallArgs *args);
static uint64_t sysSemClose(const SyscallArgs *args);

static SemaphoreRegistryADT registry;

void registerSemaphoreSyscalls(SemaphoreRegistryADT semaphoreRegistry) {
	registry = semaphoreRegistry;
	registerSyscall(SYS_SEM_OPEN, sysSemOpen);
	registerSyscall(SYS_SEM_WAIT, sysSemWait);
	registerSyscall(SYS_SEM_POST, sysSemPost);
	registerSyscall(SYS_SEM_CLOSE, sysSemClose);
}

static uint64_t resultOf(bool succeeded) {
	return succeeded ? SYSCALL_SUCCESS : SYSCALL_ERROR;
}

static SemaphoreADT findOpenedSemaphore(const SyscallArgs *args) {
	const char *name = (const char *) args->first;
	if (name == 0)
		return NULL;

	return semaphoreRegistry_find(registry, scheduler_getCurrentPid(), name);
}

static uint64_t sysSemOpen(const SyscallArgs *args) {
	const char *name = (const char *) args->first;
	if (name == 0)
		return SYSCALL_ERROR;

	return resultOf(semaphoreRegistry_open(registry, scheduler_getCurrentPid(), name, args->second));
}

static uint64_t sysSemWait(const SyscallArgs *args) {
	SemaphoreADT semaphore = findOpenedSemaphore(args);
	return resultOf(semaphore != NULL && semaphore_wait(semaphore));
}

static uint64_t sysSemPost(const SyscallArgs *args) {
	SemaphoreADT semaphore = findOpenedSemaphore(args);
	if (semaphore == NULL)
		return SYSCALL_ERROR;

	semaphore_post(semaphore);
	return SYSCALL_SUCCESS;
}

static uint64_t sysSemClose(const SyscallArgs *args) {
	const char *name = (const char *) args->first;
	if (name == 0)
		return SYSCALL_ERROR;

	return resultOf(semaphoreRegistry_close(registry, scheduler_getCurrentPid(), name));
}
