#ifndef TEST_PROGRAMS_H
#define TEST_PROGRAMS_H

#include <stdint.h>

uint64_t test_mm(uint64_t argc, char *argv[]);
int64_t test_processes(uint64_t argc, char *argv[]);
uint64_t test_prio(uint64_t argc, char *argv[]);
uint64_t test_sync(uint64_t argc, char *argv[]);
uint64_t my_process_inc(uint64_t argc, char *argv[]);
void zero_to_max(void);
void endless_loop(void);

#endif
