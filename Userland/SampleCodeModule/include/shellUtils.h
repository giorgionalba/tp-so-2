#ifndef SHELL_UTILS_H
#define SHELL_UTILS_H

#include <stdint.h>

int shell_strcmp(const char *a, const char *b);
int readLine(char *buffer, int maxLen);
void shell_printHelp(void);
void shell_printUnknownCommand(const char *line);
void shell_printTime(void);
void shell_clear(void);
void shell_printEcho(const char *args);
void shell_printRegisters(void);
void shell_testDivByZero(void);
void shell_testInvalidOp(void);
void shell_fontsize(const char *args);
void crack(void);
void cmd_sethash(const char *arg);
void cmd_gethash(void);
void cmd_crack(void);

#endif
