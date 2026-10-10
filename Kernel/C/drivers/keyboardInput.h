#ifndef KEYBOARD_INPUT_H
#define KEYBOARD_INPUT_H

#include <stdint.h>

#define KEYBOARD_BUFFER_CAPACITY 128

typedef struct {
	int64_t (*currentReader)(void);
	void (*blockCurrentReader)(void);
	void (*wakeReader)(int64_t reader);
} KeyboardBlocker;

void keyboardInput_init(KeyboardBlocker blocker);

void keyboardInput_push(char character);

char keyboardInput_getchar(void);

void keyboardInput_clear(void);

#endif
