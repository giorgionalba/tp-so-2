#include "shell/commandLine.h"
#include "shell/processCommands.h"
#include "shell/shell.h"
#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_COMMAND_LEN 128

typedef enum {
    CMD_HELP,
    CMD_CLEAR,
    CMD_ECHO,
    CMD_MEM,
    CMD_PS,
    CMD_KILL,
    CMD_NICE,
    CMD_BLOCK,
    CMD_UNKNOWN
} CommandCode;

static const char *commandNames[] = {
    "help",
    "clear",
    "echo",
    "mem",
    "ps",
    "kill",
    "nice",
    "block"
};

#define COMMAND_COUNT ((int)(sizeof(commandNames) / sizeof(commandNames[0])))

static CommandCode getCommandCode(const char *command) {
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (strcmp(command, commandNames[i]) == 0)
            return (CommandCode)i;
    }
    return CMD_UNKNOWN;
}

static bool isBuiltIn(const Command *command) {
    return getCommandCode(command->name) != CMD_UNKNOWN;
}

static void runCommand(const Command *command, bool inBackground) {
    switch (getCommandCode(command->name)) {
        case CMD_HELP:    shell_printHelp();                     break;
        case CMD_CLEAR:   shell_clear();                         break;
        case CMD_ECHO:    shell_printEcho(command);              break;
        case CMD_MEM:     shell_printMemoryStatus();             break;
        case CMD_PS:      shell_printProcesses();                break;
        case CMD_KILL:    shell_killProcess(command);            break;
        case CMD_NICE:    shell_changePriority(command);         break;
        case CMD_BLOCK:   shell_toggleBlockedProcess(command);   break;

        default:
            if (!shell_launchProgram(command, inBackground))
                shell_printUnknownCommand(command->name);
            break;
    }
}

static void runPipeline(const CommandLine *line) {
    for (int i = 0; i < line->commandCount; i++) {
        if (isBuiltIn(&line->commands[i])) {
            printError("Pipes can only connect programs\n");
            return;
        }
    }
    shell_launchPipeline(line);
}

static void executeCommand(char *line) {
    if (line == NULL)
        return;

    CommandLine parsed;
    CommandLineStatus status = parseCommandLine(line, &parsed);
    if (status != COMMAND_LINE_OK) {
        shell_printCommandLineError(status);
        return;
    }

    if (parsed.commandCount == MAX_PIPELINE_COMMANDS)
        runPipeline(&parsed);
    else if (parsed.commandCount > 0)
        runCommand(&parsed.commands[0], parsed.inBackground);
}

static void shellLoop(void) {
    char buffer[MAX_COMMAND_LEN];
    
    while (1) {
        printString("$ ");
        readLine(buffer, MAX_COMMAND_LEN);
        shell_reapFinishedChildren();
        executeCommand(buffer);
    }
}

void shell_run(void) {
    shellLoop();
}
