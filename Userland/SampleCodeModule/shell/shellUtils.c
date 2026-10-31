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

void shell_printHelp(void) {
    printString("Commands available:\n"
                "help      - Display this help.\n"
                "clear     - Clear the screen.\n"
                "echo      - Print a message: echo <text>.\n"
                "mem       - Print the memory status.\n"
                "ps        - List the processes.\n"
                "kill      - Kill a process: kill <pid>.\n"
                "nice      - Change a priority: nice <pid> <priority 0-2>.\n"
                "block     - Block or unblock a process: block <pid>.\n"
                "loop      - Print its pid with a greeting every few seconds.\n"
                "cat       - Print the input as it is received.\n"
                "red       - Print the input in red.\n"
                "wc        - Count the lines of the input.\n"
                "filter    - Print the input without its vowels.\n"
                "mvar      - Run the MVar problem: mvar <writers> <readers>.\n"
                "Provided tests:\n"
                "test_mm   - Memory manager test: test_mm <max bytes>.\n"
                "test_proc - Processes test: test_proc <max processes>.\n"
                "test_prio - Priorities test: test_prio <max value>.\n"
                "test_sync - Sync test: test_sync <increments> <use sem 1|0>.\n"
                "&         - Run in background: <program> &.\n"
                "|         - Connect two programs: <p1> | <p2>.\n");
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
