#include <stdio.h>

#include "programs/wc.h"
#include "syscalls/syscallWrappers.h"

#define WC_BUFFER_SIZE 128
#define WC_SUCCESS 0

static uint64_t countLines(const char *text, size_t length) {
    uint64_t lines = 0;

    for (size_t i = 0; i < length; i++) {
        if (text[i] == '\n')
            lines++;
    }
    return lines;
}

int64_t wc(uint64_t argc, char *argv[]) {
    char buffer[WC_BUFFER_SIZE];
    int64_t length;
    uint64_t lines = 0;

    while ((length = readFromStdin(buffer, WC_BUFFER_SIZE)) > 0)
        lines += countLines(buffer, (size_t)length);

    printUint64(lines);
    printString("\n");
    return WC_SUCCESS;
}
