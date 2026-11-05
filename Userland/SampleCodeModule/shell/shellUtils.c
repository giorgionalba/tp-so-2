#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdint.h>
#include <stdio.h>

#define END_OF_LINE '\n'
#define END_OF_FILE 0

static int dropTheEndOfLine(char *buffer, int64_t length) {
    if (length > 0 && buffer[length - 1] == END_OF_LINE)
        length--;
    buffer[length] = '\0';
    return (int)length;
}

int readLine(char *buffer, int maxLen) {
    int64_t length = readFromStdin(buffer, (size_t)(maxLen - 1));
    if (length == END_OF_FILE)
        putChar(END_OF_LINE);
    return dropTheEndOfLine(buffer, length < 0 ? END_OF_FILE : length);
}

void shell_printUnknownCommand(const char *name) {
    printError("Unknown command: ");
    printError(name);
    printError("\n");
}

void shell_printCommandLineError(CommandLineStatus status) {
    if (status == COMMAND_LINE_TOO_MANY_COMMANDS)
        printError("Syntax error: only two commands can be connected with |\n");
    else
        printError("Syntax error: missing command next to |\n");
}
