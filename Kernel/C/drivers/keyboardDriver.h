#ifndef KEYBOARD_DRIVER_H
#define KEYBOARD_DRIVER_H

#include <stdint.h>

typedef void (*InterruptKeyHandler)(void);

uint8_t    keyboard_read(void);
void       readKeyboard(void);
void       keyboard_setInterruptHandler(InterruptKeyHandler handler);

#endif
