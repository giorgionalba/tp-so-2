#include <stddef.h>
#include <stdint.h>

#include "programs/programTable.h"
#include "syscall.h"
#include "syscalls/syscallWrappers.h"

#define INHERITED_FOREGROUND true
#define SEMAPHORE_SUCCESS 0

int64_t my_getpid() {
  return getPid();
}

int64_t my_create_process(char *name, uint64_t argc, char *argv[]) {
  ProcessMain main = findProgram(name);

  if (main == NULL)
    return -1;

  return createProcess(name, main, argc, argv, INHERITED_FOREGROUND);
}

int64_t my_nice(uint64_t pid, uint64_t newPrio) {
  return setProcessPriority(pid, newPrio);
}

int64_t my_kill(uint64_t pid) {
  return killProcess(pid);
}

int64_t my_block(uint64_t pid) {
  return blockProcess(pid);
}

int64_t my_unblock(uint64_t pid) {
  return unblockProcess(pid);
}

int64_t my_sem_open(char *sem_id, uint64_t initialValue) {
  return openSemaphore(sem_id, initialValue) == SEMAPHORE_SUCCESS;
}

int64_t my_sem_wait(char *sem_id) {
  return waitSemaphore(sem_id);
}

int64_t my_sem_post(char *sem_id) {
  return postSemaphore(sem_id);
}

int64_t my_sem_close(char *sem_id) {
  return closeSemaphore(sem_id);
}

int64_t my_yield() {
  yieldCpu();
  return 0;
}

int64_t my_wait(int64_t pid) {
  return waitForProcess(pid, NULL);
}
