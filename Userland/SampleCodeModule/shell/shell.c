#include <stdbool.h>

#include "shell/commandLine.h"
#include "shell/processCommands.h"
#include "shell/shell.h"
#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdio.h>

#define MAX_COMMAND_LEN 128

static void runCommand(const Command *command, bool inBackground) {
    if (!shell_launchProgram(command, inBackground))
        shell_printUnknownCommand(command->name);
}

static void executeCommand(char *line) {
    CommandLine parsed;
    CommandLineStatus status = parseCommandLine(line, &parsed);
    if (status != COMMAND_LINE_OK) {
        shell_printCommandLineError(status);
        return;
    }

    if (parsed.commandCount == MAX_PIPELINE_COMMANDS)
        shell_launchPipeline(&parsed);
    else if (parsed.commandCount > 0)
        runCommand(&parsed.commands[0], parsed.inBackground);
}

void shell_run(void) {
    char buffer[MAX_COMMAND_LEN];

    while (1) {
        printString("$ ");
        readLine(buffer, MAX_COMMAND_LEN);
        shell_reapFinishedChildren();
        executeCommand(buffer);
    }
}
