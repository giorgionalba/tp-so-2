#include <shell.h>
#include <shellUtils.h>
#include <std_lib.h>
#include <pacman.h>
#include <stdint.h>

#define MAX_COMMAND_LEN 128
#define NULL ((void *)0)

typedef enum {
    CMD_HELP        = 0,
    CMD_CLEAR       = 1,
    CMD_INFOREG     = 2,
    CMD_TIME        = 3,
    CMD_ECHO        = 4,
    CMD_TESTDIV     = 5,
    CMD_TESTOP      = 6,
    CMD_FONTSIZE    = 7,
    CMD_SETHASH     = 8,
    CMD_GETHASH     = 9,
    CMD_CRACK       = 10,
    CMD_PACMAN      = 11,
    CMD_UNKNOWN     = 12
} CommandCode;

static const char *commandNames[] = {
    "help",
    "clear",
    "inforeg",
    "time",
    "echo",
    "testdiv",
    "testop",
    "fontsize",
    "sethash",
    "gethash",
    "crack",
    "pacman"
};

#define COMMAND_COUNT ((int)(sizeof(commandNames) / sizeof(commandNames[0])))

static CommandCode getCommandCode(const char *command) {
    for (int i = 0; i < COMMAND_COUNT; i++) {
        if (shell_strcmp(command, commandNames[i]) == 0)
            return (CommandCode)i;
    }
    return CMD_UNKNOWN;
}

void executeCommand(const char *line) {
    if (line == NULL || line[0] == '\0')
        return;

    char command[MAX_COMMAND_LEN];
    int i = 0, j = 0;

    while (line[i] == ' ' || line[i] == '\t') i++;

  
    while (line[i] != '\0' && line[i] != ' ' && line[i] != '\t' && j < MAX_COMMAND_LEN - 1)
        command[j++] = line[i++];
    command[j] = '\0';

    if (j == 0) return;

    while (line[i] == ' ' || line[i] == '\t') i++;
    const char *args = &line[i];

    switch (getCommandCode(command)) {
        case CMD_HELP:    shell_printHelp();                     break;
        case CMD_CLEAR:   shell_clear();                         break;
        case CMD_INFOREG: shell_printRegisters();                break;
        case CMD_TIME:    shell_printTime();                     break;
        case CMD_ECHO:    shell_printEcho(args);                 break;
        case CMD_TESTDIV: shell_testDivByZero();                 break;
        case CMD_TESTOP:        shell_testInvalidOp();           break;
        case CMD_FONTSIZE:      shell_fontsize(args);            break;
        case CMD_SETHASH:       cmd_sethash(args);               break;
        case CMD_GETHASH:       cmd_gethash();                   break;
        case CMD_CRACK:         cmd_crack();                     break;
        case CMD_PACMAN:        pacman();                        break;

        default:                shell_printUnknownCommand(line); break;
    }
}

void shellLoop(void) {
    char buffer[MAX_COMMAND_LEN];
    
    while (1) {
        printString("$ ");
        readLine(buffer, MAX_COMMAND_LEN);
        executeCommand(buffer);
    }
}

void shell_run(void) {
    shellLoop();
}
