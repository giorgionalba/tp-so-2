#ifndef SHELL_UTILS_H
#define SHELL_UTILS_H

#include <stdint.h>

int shell_strcmp(const char *a, const char *b);
int readLine(char *buffer, int maxLen);
void shell_printHelp(void);
void shell_printUnknownCommand(const char *line);
void shell_clear(void);
void shell_printEcho(const char *args);
void shell_printMemoryStatus(void);
void shell_runTestMm(const char *args);

#endif
