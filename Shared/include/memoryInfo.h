#ifndef MEMORY_INFO_H
#define MEMORY_INFO_H

#include <stddef.h>

typedef struct {
	size_t total;
	size_t used;
	size_t free;
} MemoryInfo;

#endif
