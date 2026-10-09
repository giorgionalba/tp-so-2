#include "shell/shellUtils.h"
#include "shell/testRunners.h"
#include "syscalls/syscallWrappers.h"
#include <stdint.h>

int shell_strcmp(const char *a, const char *b) {
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }
    return *a - *b;
}

int readLine(char *buffer, int maxLen) {
    int i = 0;
    unsigned char c = 0;

    while (1) {
        if (readChar(&c) <= 0)
            continue;

        if (c == '\n') {
            buffer[i] = '\0';
            putChar('\n');
            return i;
        }

        if (c == '\b') {
            if (i > 0) {
                i--;
                buffer[i] = '\0';
                putChar('\b');
            }
            continue;
        }

        if (c >= 32 && c <= 126 && i < maxLen - 1) {
            buffer[i++] = (char)c;
            putChar(c);
        }
    }
}

void shell_printHelp(void) {
    printString("Commands available:\n"
                "help        - Display this help.\n"
                "clear       - Clear screen.\n"
                "echo        - Print a message.\n"
                "mem         - Print the memory status.\n"
                "test_mm     - Run the memory manager test: test_mm <max bytes>.\n");
}

void shell_printUnknownCommand(const char *line) {
    printString("Unknown command: ");
    printString(line);
    printString("\n");
}

void shell_clear(void) {
    clearShell();
}

void shell_printEcho(const char *args) {
    printString(args);
    putChar('\n');
}

static void printMemoryLine(const char *label, uint64_t bytes) {
    printString(label);
    printUint64(bytes);
    printString(" bytes\n");
}

void shell_printMemoryStatus(void) {
    MemoryInfo info;

    if (getMemoryInfo(&info) != 0) {
        printString("mem: could not read the memory status\n");
        return;
    }

    printMemoryLine("Total: ", info.total);
    printMemoryLine("Used:  ", info.used);
    printMemoryLine("Free:  ", info.free);
}

void shell_runTestMm(const char *args) {
    char *argv[] = {(char *)args};

    if (test_mm(1, argv) != 0)
        printString("test_mm: usage: test_mm <max bytes>\n");
}
