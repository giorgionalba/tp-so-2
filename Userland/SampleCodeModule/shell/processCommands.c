#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "programs/programTable.h"
#include "shell/processCommands.h"
#include "syscalls/syscallWrappers.h"

#define MAX_LISTED_PROCESSES 64
#define MAX_ARGUMENTS 8
#define BACKGROUND_MARK "&"
#define NO_PARENT_MARK "-"
#define HEX_PREFIX "0x"
#define HEX64_DIGITS 16
#define DECIMAL_BASE 10
#define PID_WIDTH 5
#define PPID_WIDTH 6
#define PRIORITY_WIDTH 6
#define STATE_WIDTH 9
#define FOREGROUND_WIDTH 4
#define ADDRESS_WIDTH 20

static const char *const stateNames[] = {"FREE", "NEW", "READY", "RUNNING", "BLOCKED", "ZOMBIE"};

static ProcessInfo listing[MAX_LISTED_PROCESSES];

static int splitArguments(char *line, char *argv[], int capacity) {
    int count = 0;

    while (count < capacity) {
        while (*line == ' ' || *line == '\t')
            line++;
        if (*line == '\0')
            break;

        argv[count++] = line;
        while (*line != '\0' && *line != ' ' && *line != '\t')
            line++;
        if (*line != '\0')
            *line++ = '\0';
    }
    return count;
}

static size_t decimalDigits(uint64_t number) {
    size_t digits = 1;

    while (number >= DECIMAL_BASE) {
        number /= DECIMAL_BASE;
        digits++;
    }
    return digits;
}

static void printPadding(size_t usedWidth, size_t columnWidth) {
    for (size_t i = usedWidth; i < columnWidth; i++)
        putChar(' ');
}

static void printTextColumn(const char *text, size_t columnWidth) {
    printString(text);
    printPadding(strlen(text), columnWidth);
}

static void printNumberColumn(uint64_t number, size_t columnWidth) {
    printUint64(number);
    printPadding(decimalDigits(number), columnWidth);
}

static void printAddressColumn(uint64_t address, size_t columnWidth) {
    printString(HEX_PREFIX);
    printHex64(address);
    printPadding(strlen(HEX_PREFIX) + HEX64_DIGITS, columnWidth);
}

static void printProcessHeader(void) {
    printTextColumn("PID", PID_WIDTH);
    printTextColumn("PPID", PPID_WIDTH);
    printTextColumn("PRIO", PRIORITY_WIDTH);
    printTextColumn("STATE", STATE_WIDTH);
    printTextColumn("FG", FOREGROUND_WIDTH);
    printTextColumn("SP", ADDRESS_WIDTH);
    printTextColumn("BP", ADDRESS_WIDTH);
    printString("NAME\n");
}

static void printProcess(const ProcessInfo *process) {
    printNumberColumn((uint64_t)process->pid, PID_WIDTH);
    if (process->parentPid < 0)
        printTextColumn(NO_PARENT_MARK, PPID_WIDTH);
    else
        printNumberColumn((uint64_t)process->parentPid, PPID_WIDTH);
    printNumberColumn(process->priority, PRIORITY_WIDTH);
    printTextColumn(stateNames[process->state], STATE_WIDTH);
    printTextColumn(process->foreground ? "fg" : "bg", FOREGROUND_WIDTH);
    printAddressColumn(process->stackPointer, ADDRESS_WIDTH);
    printAddressColumn(process->basePointer, ADDRESS_WIDTH);
    printString(process->name);
    printString("\n");
}

static void reapFinishedChildren(void) {
    uint64_t shellPid = (uint64_t)getPid();
    uint64_t listed = listProcesses(listing, MAX_LISTED_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].state == ZOMBIE && (uint64_t)listing[i].parentPid == shellPid)
            waitForProcess(listing[i].pid, NULL);
    }
}

static bool isBlocked(int64_t pid) {
    uint64_t listed = listProcesses(listing, MAX_LISTED_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].pid == pid)
            return listing[i].state == BLOCKED;
    }
    return false;
}

void shell_printProcesses(void) {
    uint64_t listed = listProcesses(listing, MAX_LISTED_PROCESSES);

    printProcessHeader();
    for (uint64_t i = 0; i < listed; i++)
        printProcess(&listing[i]);
}

void shell_killProcess(char *args) {
    char *argv[1];

    if (splitArguments(args, argv, 1) != 1)
        printString("kill: usage: kill <pid>\n");
    else if (killProcess(strToUint64(argv[0])) < 0)
        printString("kill: could not kill that process\n");
}

void shell_changePriority(char *args) {
    char *argv[2];

    if (splitArguments(args, argv, 2) != 2)
        printString("nice: usage: nice <pid> <priority>\n");
    else if (setProcessPriority(strToUint64(argv[0]), strToUint64(argv[1])) < 0)
        printString("nice: could not change the priority\n");
}

void shell_toggleBlockedProcess(char *args) {
    char *argv[1];

    if (splitArguments(args, argv, 1) != 1) {
        printString("block: usage: block <pid>\n");
        return;
    }

    int64_t pid = strToUint64(argv[0]);
    int64_t result = isBlocked(pid) ? unblockProcess(pid) : blockProcess(pid);
    if (result < 0)
        printString("block: could not change that process\n");
}

bool shell_launchProgram(const char *command, char *args) {
    ProcessMain main = findProgram(command);
    if (main == NULL)
        return false;

    char *argv[MAX_ARGUMENTS];
    int argc = splitArguments(args, argv, MAX_ARGUMENTS);
    bool inBackground = argc > 0 && strcmp(argv[argc - 1], BACKGROUND_MARK) == 0;
    if (inBackground)
        argc--;

    reapFinishedChildren();
    int64_t pid = createProcess(command, main, (uint64_t)argc, argv);
    if (pid < 0)
        printString("could not create the process\n");
    else if (inBackground)
        printString("process running in background\n");
    else
        waitForProcess(pid, NULL);
    return true;
}
