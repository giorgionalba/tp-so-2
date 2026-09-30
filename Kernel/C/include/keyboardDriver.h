#ifndef KEYBOARD_DRIVER_H
#define KEYBOARD_DRIVER_H

#include <stdint.h>

uint8_t    keyboard_read(void);
void       readKeyboard(void);
char       keyboard_getchar(void);
void       kb_cleanBuffer(void);
int        kb_tryRead(char *c);

#endif
