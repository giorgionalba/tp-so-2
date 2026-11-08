#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "libc/stdio.h"
#include "libc/stdlib.h"
#include "programs/processPrograms.h"
#include "programs/programStatus.h"
#include "syscalls/syscallWrappers.h"

#define KILL_ARGUMENTS 1
#define NICE_ARGUMENTS 2
#define BLOCK_ARGUMENTS 1
#define PID_ARGUMENT 0
#define PRIORITY_ARGUMENT 1
#define PID_DESCRIPTION "pid"
#define PRIORITY_DESCRIPTION "priority"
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
static const char *const blockedByUserName = "BLOCKED";
static const char *const waitingName = "WAITING";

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

static bool isAlive(const ProcessInfo *process) {
    return process->state == READY || process->state == RUNNING || process->state == BLOCKED;
}

static const char *displayedState(const ProcessInfo *process) {
    if (isAlive(process) && process->blockedByUser)
        return blockedByUserName;
    if (process->state == BLOCKED)
        return waitingName;
    return stateNames[process->state];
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
    printTextColumn(displayedState(process), STATE_WIDTH);
    printTextColumn(process->foreground ? "fg" : "bg", FOREGROUND_WIDTH);
    printAddressColumn(process->stackPointer, ADDRESS_WIDTH);
    printAddressColumn(process->basePointer, ADDRESS_WIDTH);
    printString(process->name);
    printString("\n");
}

static bool isBlockedByUser(int64_t pid) {
    ProcessInfo listing[MAX_PROCESSES];
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].pid == pid)
            return listing[i].blockedByUser;
    }
    return false;
}

static bool hasArguments(uint64_t argc, uint64_t required, const char *usage) {
    if (argc >= required)
        return true;

    printError(usage);
    return false;
}

static bool parseArgument(const char *program, const char *argument, const char *expected, uint64_t *value) {
    if (parseUint64(argument, value))
        return true;

    printError(program);
    printError(": ");
    printError(argument);
    printError(": invalid ");
    printError(expected);
    printError("\n");
    return false;
}

static int64_t reportFailure(const char *message) {
    printError(message);
    return PROGRAM_FAILURE;
}

int64_t psProgram(uint64_t argc, char *argv[]) {
    ProcessInfo listing[MAX_PROCESSES];
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    printProcessHeader();
    for (uint64_t i = 0; i < listed; i++)
        printProcess(&listing[i]);
    return PROGRAM_SUCCESS;
}

int64_t killProgram(uint64_t argc, char *argv[]) {
    uint64_t pid;

    if (!hasArguments(argc, KILL_ARGUMENTS, "kill: usage: kill <pid>\n")
        || !parseArgument("kill", argv[PID_ARGUMENT], PID_DESCRIPTION, &pid))
        return PROGRAM_FAILURE;

    if (killProcess((int64_t)pid) < 0)
        return reportFailure("kill: could not kill that process\n");
    return PROGRAM_SUCCESS;
}

int64_t niceProgram(uint64_t argc, char *argv[]) {
    uint64_t pid;
    uint64_t priority;

    if (!hasArguments(argc, NICE_ARGUMENTS, "nice: usage: nice <pid> <priority>\n")
        || !parseArgument("nice", argv[PID_ARGUMENT], PID_DESCRIPTION, &pid)
        || !parseArgument("nice", argv[PRIORITY_ARGUMENT], PRIORITY_DESCRIPTION, &priority))
        return PROGRAM_FAILURE;

    if (setProcessPriority((int64_t)pid, priority) < 0)
        return reportFailure("nice: could not change the priority\n");
    return PROGRAM_SUCCESS;
}

int64_t blockProgram(uint64_t argc, char *argv[]) {
    uint64_t pid;

    if (!hasArguments(argc, BLOCK_ARGUMENTS, "block: usage: block <pid>\n")
        || !parseArgument("block", argv[PID_ARGUMENT], PID_DESCRIPTION, &pid))
        return PROGRAM_FAILURE;

    int64_t result = isBlockedByUser((int64_t)pid) ? unblockProcess((int64_t)pid) : blockProcess((int64_t)pid);
    if (result < 0)
        return reportFailure("block: could not change that process\n");
    return PROGRAM_SUCCESS;
}
