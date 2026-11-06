#ifndef PIPE_PROGRAMS_H
#define PIPE_PROGRAMS_H

#include <stdint.h>

int64_t preadProgram(uint64_t argc, char *argv[]);
int64_t pwriteProgram(uint64_t argc, char *argv[]);

#endif
