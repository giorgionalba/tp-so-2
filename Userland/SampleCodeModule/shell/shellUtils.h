#ifndef SHELL_UTILS_H
#define SHELL_UTILS_H

#include <stdint.h>

#include "shell/commandLine.h"

int readLine(char *buffer, int maxLen);
void shell_printUnknownCommand(const char *name);
void shell_printCommandLineError(CommandLineStatus status);

#endif
