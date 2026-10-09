#ifndef SHELL_H
#define SHELL_H

int readLine(char *buffer, int maxLen);
void executeCommand(const char *line);
void shellLoop(void);
void shell_run(void);

#endif
