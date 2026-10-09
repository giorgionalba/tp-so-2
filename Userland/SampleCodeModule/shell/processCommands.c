#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "programs/programTable.h"
#include "shell/processCommands.h"
#include "syscalls/syscallWrappers.h"

#define MAX_LISTED_PROCESSES 64
#define MAX_ARGUMENTS 8
#define BACKGROUND_MARK "&"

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

static void printProcess(const ProcessInfo *process) {
    printUint64((uint64_t)process->pid);
    printString("  ");
    if (process->parentPid < 0)
        printString("-");
    else
        printUint64((uint64_t)process->parentPid);
    printString("  ");
    printUint64(process->priority);
    printString("  ");
    printString(stateNames[process->state]);
    printString("  ");
    printString(process->foreground ? "fg" : "bg");
    printString("  0x");
    printHex64(process->stackPointer);
    printString("  0x");
    printHex64(process->basePointer);
    printString("  ");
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

    printString("PID  PPID  PRIO  STATE  FG  SP  BP  NAME\n");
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
