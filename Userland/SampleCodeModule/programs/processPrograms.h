#ifndef PROCESS_PROGRAMS_H
#define PROCESS_PROGRAMS_H

#include <stdint.h>

int64_t psProgram(uint64_t argc, char *argv[]);
int64_t killProgram(uint64_t argc, char *argv[]);
int64_t niceProgram(uint64_t argc, char *argv[]);
int64_t blockProgram(uint64_t argc, char *argv[]);

#endif
