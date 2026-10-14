#ifndef COMMAND_LINE_H
#define COMMAND_LINE_H

#include <stdbool.h>

#define MAX_ARGUMENTS 8
#define MAX_PIPELINE_COMMANDS 2

typedef struct {
    const char *name;
    int argc;
    char *argv[MAX_ARGUMENTS];
} Command;

typedef struct {
    Command commands[MAX_PIPELINE_COMMANDS];
    int commandCount;
    bool inBackground;
} CommandLine;

typedef enum {
    COMMAND_LINE_OK,
    COMMAND_LINE_EMPTY_COMMAND,
    COMMAND_LINE_TOO_MANY_COMMANDS
} CommandLineStatus;

CommandLineStatus parseCommandLine(char *line, CommandLine *parsed);

#endif
