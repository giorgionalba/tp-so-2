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

void parseCommandLine(char *line, CommandLine *parsed);

#endif
