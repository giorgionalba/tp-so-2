#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdint.h>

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
                "ps          - List the processes.\n"
                "kill        - Kill a process: kill <pid>.\n"
                "nice        - Change a process priority: nice <pid> <priority>.\n"
                "block       - Block or unblock a process: block <pid>.\n"
                "loop        - Print its pid with a greeting every few seconds.\n"
                "test_mm     - Run the memory manager test: test_mm <max bytes>.\n"
                "test_proc   - Run the processes test: test_proc <max processes>.\n"
                "test_prio   - Run the priorities test: test_prio <max value>.\n"
                "mvar        - Run the MVar problem in background: mvar <writers> <readers>.\n"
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
