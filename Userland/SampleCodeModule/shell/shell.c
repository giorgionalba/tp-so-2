#include "shell/commandLine.h"
#include "shell/processCommands.h"
#include "shell/shell.h"
#include "shell/shellUtils.h"
#include "syscalls/syscallWrappers.h"
#include <stdbool.h>
#include <stdint.h>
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

void executeCommand(char *line) {
    if (line == NULL || line[0] == '\0')
        return;

    bool inBackground = takeBackgroundMark(line);
    char command[MAX_COMMAND_LEN];
    int i = 0, j = 0;

    while (line[i] == ' ' || line[i] == '\t') i++;

  
    while (line[i] != '\0' && line[i] != ' ' && line[i] != '\t' && j < MAX_COMMAND_LEN - 1)
        command[j++] = line[i++];
    command[j] = '\0';

    if (j == 0) return;

    while (line[i] == ' ' || line[i] == '\t') i++;
    char *args = &line[i];

    switch (getCommandCode(command)) {
        case CMD_HELP:    shell_printHelp();                     break;
        case CMD_CLEAR:   shell_clear();                         break;
        case CMD_ECHO:    shell_printEcho(args);                 break;
        case CMD_MEM:     shell_printMemoryStatus();             break;
        case CMD_PS:      shell_printProcesses();                break;
        case CMD_KILL:    shell_killProcess(args);               break;
        case CMD_NICE:    shell_changePriority(args);            break;
        case CMD_BLOCK:   shell_toggleBlockedProcess(args);      break;

        default:
            if (!shell_launchProgram(command, args, inBackground))
                shell_printUnknownCommand(line);
            break;
    }
}

void shellLoop(void) {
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
