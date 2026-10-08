#ifndef PROCESS_ABI_H
#define PROCESS_ABI_H

#include <stdint.h>

typedef int64_t (*ProcessMain)(uint64_t argc, char *argv[]);

#endif
