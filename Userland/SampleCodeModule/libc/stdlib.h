#ifndef STDLIB_H
#define STDLIB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void *malloc(size_t size);
void  free(void *allocation);

bool parseUint64(const char *text, uint64_t *value);

#endif
