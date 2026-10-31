#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "programs/programTable.h"
#include "shell/processCommands.h"
#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"

#define PIPE_ENDS 2
#define PIPE_READ_INDEX 0
#define PIPE_WRITE_INDEX 1
#define WRITER_INDEX 0
#define READER_INDEX 1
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

static ProcessInfo listing[MAX_PROCESSES];

static bool hasArguments(const Command *command, int required) {
    return command->argc >= required;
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

void shell_reapFinishedChildren(void) {
    uint64_t shellPid = (uint64_t)getPid();
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].state == ZOMBIE && (uint64_t)listing[i].parentPid == shellPid)
            waitForProcess(listing[i].pid, NULL);
    }
}

static bool isBlocked(int64_t pid) {
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].pid == pid)
            return listing[i].state == BLOCKED;
    }
    return false;
}

void shell_printProcesses(void) {
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    printProcessHeader();
    for (uint64_t i = 0; i < listed; i++)
        printProcess(&listing[i]);
}

static void printInvalidArgument(const Command *command, int index, const char *expected) {
    printError(command->name);
    printError(": ");
    printError(command->argv[index]);
    printError(": invalid ");
    printError(expected);
    printError("\n");
}

static bool parseArgument(const Command *command, int index, const char *expected, uint64_t *value) {
    if (parseUint64(command->argv[index], value))
        return true;

    printInvalidArgument(command, index, expected);
    return false;
}

void shell_killProcess(const Command *command) {
    uint64_t pid;

    if (!hasArguments(command, KILL_ARGUMENTS)) {
        printError("kill: usage: kill <pid>\n");
        return;
    }
    if (!parseArgument(command, PID_ARGUMENT, PID_DESCRIPTION, &pid))
        return;

    if (killProcess((int64_t)pid) < 0)
        printError("kill: could not kill that process\n");
}

void shell_changePriority(const Command *command) {
    uint64_t pid;
    uint64_t priority;

    if (!hasArguments(command, NICE_ARGUMENTS)) {
        printError("nice: usage: nice <pid> <priority>\n");
        return;
    }
    if (!parseArgument(command, PID_ARGUMENT, PID_DESCRIPTION, &pid)
        || !parseArgument(command, PRIORITY_ARGUMENT, PRIORITY_DESCRIPTION, &priority))
        return;

    if (setProcessPriority((int64_t)pid, priority) < 0)
        printError("nice: could not change the priority\n");
}

void shell_toggleBlockedProcess(const Command *command) {
    uint64_t pid;

    if (!hasArguments(command, BLOCK_ARGUMENTS)) {
        printError("block: usage: block <pid>\n");
        return;
    }
    if (!parseArgument(command, PID_ARGUMENT, PID_DESCRIPTION, &pid))
        return;

    int64_t result = isBlocked((int64_t)pid) ? unblockProcess((int64_t)pid) : blockProcess((int64_t)pid);
    if (result < 0)
        printError("block: could not change that process\n");
}

static int64_t spawn(const Command *command, bool foreground, uint64_t stdinFd, uint64_t stdoutFd, int64_t sharesJobWith) {
    ProcessRequest request = {
        .name = command->name,
        .main = findProgram(command->name),
        .argc = (uint64_t)command->argc,
        .argv = command->argv,
        .foreground = foreground,
        .stdinFd = stdinFd,
        .stdoutFd = stdoutFd,
        .sharesJobWith = sharesJobWith,
    };
    return createProcessFrom(&request);
}

bool shell_launchProgram(const Command *command, bool inBackground) {
    if (findProgram(command->name) == NULL)
        return false;

    int64_t pid = spawn(command, !inBackground, STDIN, STDOUT, OWN_JOB);
    if (pid < 0)
        printError("could not create the process\n");
    else if (inBackground)
        printString("process running in background\n");
    else {
        waitForProcess(pid, NULL);
        setFontColor(DEFAULT_FONT_COLOR);
    }
    return true;
}

static const Command *findUnknownProgram(const CommandLine *line) {
    for (int i = 0; i < line->commandCount; i++) {
        if (findProgram(line->commands[i].name) == NULL)
            return &line->commands[i];
    }
    return NULL;
}

static void discardProcess(int64_t pid) {
    killProcess(pid);
    waitForProcess(pid, NULL);
}

static bool startPipeline(const CommandLine *line, const int64_t descriptors[PIPE_ENDS], int64_t pids[MAX_PIPELINE_COMMANDS]) {
    bool foreground = !line->inBackground;

    pids[READER_INDEX] = spawn(&line->commands[READER_INDEX], foreground, (uint64_t)descriptors[PIPE_READ_INDEX], STDOUT, OWN_JOB);
    if (pids[READER_INDEX] < 0)
        return false;

    pids[WRITER_INDEX] = spawn(&line->commands[WRITER_INDEX], foreground, STDIN, (uint64_t)descriptors[PIPE_WRITE_INDEX], pids[READER_INDEX]);
    if (pids[WRITER_INDEX] >= 0)
        return true;

    discardProcess(pids[READER_INDEX]);
    return false;
}

static void closePipe(const int64_t descriptors[PIPE_ENDS]) {
    closeDescriptor(descriptors[PIPE_READ_INDEX]);
    closeDescriptor(descriptors[PIPE_WRITE_INDEX]);
}

static void waitForPipeline(const int64_t pids[MAX_PIPELINE_COMMANDS]) {
    waitForProcess(pids[WRITER_INDEX], NULL);
    waitForProcess(pids[READER_INDEX], NULL);
    setFontColor(DEFAULT_FONT_COLOR);
}

void shell_launchPipeline(const CommandLine *line) {
    const Command *unknown = findUnknownProgram(line);
    if (unknown != NULL) {
        shell_printUnknownCommand(unknown->name);
        return;
    }

    int64_t descriptors[PIPE_ENDS];
    if (createAnonymousPipe(descriptors) < 0) {
        printError("could not create the pipe\n");
        return;
    }

    int64_t pids[MAX_PIPELINE_COMMANDS];
    bool started = startPipeline(line, descriptors, pids);
    closePipe(descriptors);

    if (!started)
        printError("could not create the pipeline\n");
    else if (line->inBackground)
        printString("pipeline running in background\n");
    else
        waitForPipeline(pids);
}
