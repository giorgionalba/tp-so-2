#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define END_OF_LINE '\n'
#define BACKSPACE '\b'
#define STRING_TERMINATOR '\0'
#define TERMINATOR_SIZE 1
#define FIRST_PRINTABLE_CHARACTER ' '
#define LAST_PRINTABLE_CHARACTER '~'

static bool isPrintable(unsigned char character) {
    return character >= FIRST_PRINTABLE_CHARACTER && character <= LAST_PRINTABLE_CHARACTER;
}

static void eraseLastCharacter(char *buffer, int *length) {
    if (*length == 0)
        return;

    buffer[--(*length)] = STRING_TERMINATOR;
    putChar(BACKSPACE);
}

static void appendCharacter(char *buffer, int *length, int maxLen, unsigned char character) {
    if (!isPrintable(character) || *length >= maxLen - TERMINATOR_SIZE)
        return;

    buffer[(*length)++] = (char)character;
    putChar(character);
}

int readLine(char *buffer, int maxLen) {
    int length = 0;
    unsigned char character = 0;

    while (true) {
        if (readChar(&character) <= 0)
            continue;

        if (character == END_OF_LINE) {
            buffer[length] = STRING_TERMINATOR;
            putChar(END_OF_LINE);
            return length;
        }

        if (character == BACKSPACE)
            eraseLastCharacter(buffer, &length);
        else
            appendCharacter(buffer, &length, maxLen, character);
    }
}

void shell_printHelp(void) {
    printString("Commands available:\n"
                "help        - Display this help.\n"
                "clear       - Clear screen.\n"
                "echo        - Print a message.\n"
                "mem         - Print the memory status.\n"
                "ps          - List the processes.\n"
                "kill        - Kill a process: kill <pid>.\n"
                "nice        - Change a process priority: nice <pid> <priority>.\n"
                "block       - Block or unblock a process: block <pid>.\n"
                "loop        - Print its pid with a greeting every few seconds.\n"
                "test_mm     - Run the memory manager test: test_mm <max bytes>.\n"
                "test_proc   - Run the processes test: test_proc <max processes>.\n"
                "test_prio   - Run the priorities test: test_prio <max value>.\n"
                "&           - Run a program in background: <program> &.\n"
                "|           - Connect the output of a program to the input of another: <p1> | <p2>.\n");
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

void shell_clear(void) {
    clearShell();
}

void shell_printEcho(const Command *command) {
    for (int i = 0; i < command->argc; i++) {
        if (i > 0)
            putChar(' ');
        printString(command->argv[i]);
    }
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
        printError("mem: could not read the memory status\n");
        return;
    }

    printMemoryLine("Total: ", info.total);
    printMemoryLine("Used:  ", info.used);
    printMemoryLine("Free:  ", info.free);
}
