#ifndef PROCESS_COMMANDS_H
#define PROCESS_COMMANDS_H

#include <stdbool.h>

void shell_printProcesses(void);
void shell_killProcess(char *args);
void shell_changePriority(char *args);
void shell_toggleBlockedProcess(char *args);
bool shell_launchProgram(const char *command, char *args, bool inBackground);
void shell_reapFinishedChildren(void);

#endif
