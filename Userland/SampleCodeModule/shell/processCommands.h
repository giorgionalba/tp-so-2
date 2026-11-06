#ifndef PROCESS_COMMANDS_H
#define PROCESS_COMMANDS_H

#include <stdbool.h>

#include "shell/commandLine.h"

bool shell_launchProgram(const Command *command, bool inBackground);
void shell_launchPipeline(const CommandLine *line);
void shell_reapFinishedChildren(void);

#endif
