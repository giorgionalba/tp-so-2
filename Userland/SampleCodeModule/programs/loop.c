#include <stdio.h>

#include "programs/loop.h"
#include "syscalls/syscallWrappers.h"

#define GREETING_PERIOD_TICKS 36

static void waitActivelyFor(uint64_t ticks) {
    uint64_t start = getTicks();

    while (getTicks() - start < ticks)
        ;
}

static void greet(int64_t pid) {
    printString("Hola, soy el proceso ");
    printUint64((uint64_t)pid);
    printString("\n");
}

int64_t loop(uint64_t argc, char *argv[]) {
    int64_t pid = getPid();

    while (1) {
        greet(pid);
        waitActivelyFor(GREETING_PERIOD_TICKS);
    }
}
