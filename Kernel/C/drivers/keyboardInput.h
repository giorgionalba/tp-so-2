#ifndef KEYBOARD_INPUT_H
#define KEYBOARD_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "lib/queue.h"

#define KEYBOARD_BUFFER_CAPACITY 128

typedef struct {
	int64_t (*currentReader)(void);
	void (*blockCurrentReader)(void);
	void (*wakeReader)(int64_t reader);
	bool (*isBlocked)(int64_t reader);
} KeyboardBlocker;

void keyboardInput_init(KeyboardBlocker blocker, QueueADT waitingReaders);

void keyboardInput_push(char character);

bool keyboardInput_getchar(char *character);

void keyboardInput_clear(void);

#endif
