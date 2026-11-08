#ifndef PROCESS_ELEMENT_H
#define PROCESS_ELEMENT_H

#include <stdint.h>

static inline void *processAsQueueElement(int64_t process) {
	return (void *) (intptr_t) process;
}

#endif
