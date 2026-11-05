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

static ProcessInfo listing[MAX_PROCESSES];

void shell_reapFinishedChildren(void) {
    uint64_t shellPid = (uint64_t)getPid();
    uint64_t listed = listProcesses(listing, MAX_PROCESSES);

    for (uint64_t i = 0; i < listed; i++) {
        if (listing[i].state == ZOMBIE && (uint64_t)listing[i].parentPid == shellPid)
            waitForProcess(listing[i].pid, NULL);
    }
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
