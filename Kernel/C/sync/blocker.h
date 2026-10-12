#ifndef BLOCKER_H
#define BLOCKER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	int64_t (*currentProcess)(void);
	void (*blockCurrentProcess)(void);
	void (*wakeProcess)(int64_t process);
	bool (*isBlocked)(int64_t process);
} Blocker;

#endif
