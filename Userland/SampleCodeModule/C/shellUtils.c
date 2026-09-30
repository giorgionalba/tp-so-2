#include <shellUtils.h>
#include <std_lib.h>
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
                "echo        - Print a message.\n");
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
