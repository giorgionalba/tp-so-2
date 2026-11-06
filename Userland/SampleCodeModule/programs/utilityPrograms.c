#include <stdint.h>

#include "libc/stdio.h"
#include "programs/programStatus.h"
#include "programs/utilityPrograms.h"
#include "syscalls/syscallWrappers.h"

#define WORD_SEPARATOR ' '
#define END_OF_LINE '\n'

static const char helpText[] =
    "Commands available:\n"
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
    "pread     - Read from a named pipe: pread <name>.\n"
    "pwrite    - Write to a named pipe: pwrite <name>.\n"
    "Provided tests:\n"
    "test_mm   - Memory manager test: test_mm <max bytes>.\n"
    "test_proc - Processes test: test_proc <max processes>.\n"
    "test_prio - Priorities test: test_prio <max value>.\n"
    "test_sync - Sync test: test_sync <increments> <use sem 1|0>.\n"
    "Special characters:\n"
    "&         - Run in background: <program> &.\n"
    "|         - Connect two programs: <p1> | <p2>.\n";

static void printMemoryLine(const char *label, uint64_t bytes) {
    printString(label);
    printUint64(bytes);
    printString(" bytes\n");
}

int64_t helpProgram(uint64_t argc, char *argv[]) {
    printString(helpText);
    return PROGRAM_SUCCESS;
}

int64_t clearProgram(uint64_t argc, char *argv[]) {
    clearShell();
    return PROGRAM_SUCCESS;
}

int64_t echoProgram(uint64_t argc, char *argv[]) {
    for (uint64_t i = 0; i < argc; i++) {
        if (i > 0)
            putChar(WORD_SEPARATOR);
        printString(argv[i]);
    }
    putChar(END_OF_LINE);
    return PROGRAM_SUCCESS;
}

int64_t memProgram(uint64_t argc, char *argv[]) {
    MemoryInfo info;

    if (getMemoryStatus(&info) != 0) {
        printError("mem: could not read the memory status\n");
        return PROGRAM_FAILURE;
    }

    printMemoryLine("Total: ", info.total);
    printMemoryLine("Used:  ", info.used);
    printMemoryLine("Free:  ", info.free);
    return PROGRAM_SUCCESS;
}
