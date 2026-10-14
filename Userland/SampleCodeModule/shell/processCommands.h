#ifndef PROCESS_COMMANDS_H
#define PROCESS_COMMANDS_H

#include <stdbool.h>

#include "shell/commandLine.h"

void shell_printProcesses(void);
void shell_killProcess(const Command *command);
void shell_changePriority(const Command *command);
void shell_toggleBlockedProcess(const Command *command);
bool shell_launchProgram(const Command *command, bool inBackground);
void shell_launchPipeline(const CommandLine *line);
void shell_reapFinishedChildren(void);

#endif
