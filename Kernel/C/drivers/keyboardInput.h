#ifndef KEYBOARD_INPUT_H
#define KEYBOARD_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "sync/waitQueue.h"

#define KEYBOARD_BUFFER_CAPACITY 128

void keyboardInput_init(WaitQueueADT waitingReaders);

void keyboardInput_push(char character);

bool keyboardInput_getchar(char *character);

void keyboardInput_clear(void);

#endif
