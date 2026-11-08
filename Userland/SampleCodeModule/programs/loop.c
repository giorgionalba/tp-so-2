#include <stdbool.h>
#include <string.h>

#include "libc/formatter.h"
#include "programs/loop.h"
#include "programs/programStatus.h"
#include "syscalls/syscallWrappers.h"

#define GREETING_PERIOD_TICKS 36

static void waitActivelyFor(uint64_t ticks) {
    uint64_t start = getTicks();

    while (getTicks() - start < ticks)
        ;
}

static bool writeText(const char *text) {
    return (int64_t)writeToStdout(text, strlen(text)) >= 0;
}

static bool greet(int64_t pid) {
    char digits[DECIMAL_TEXT_CAPACITY];

    formatUnsignedDecimal(digits, DECIMAL_TEXT_CAPACITY, (uint64_t)pid);
    return writeText("Hola, soy el proceso ") && writeText(digits) && writeText("\n");
}

int64_t loop(uint64_t argc, char *argv[]) {
    int64_t pid = getPid();

    while (greet(pid))
        waitActivelyFor(GREETING_PERIOD_TICKS);

    return PROGRAM_FAILURE;
}
