#ifndef STDLIB_H
#define STDLIB_H

#include <stddef.h>
#include <stdint.h>

void *malloc(size_t size);
void  free(void *allocation);

uint64_t strToUint64(const char *text);

#endif // STDLIB_H
