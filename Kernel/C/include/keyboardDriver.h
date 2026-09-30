#ifndef KEYBOARD_DRIVER_H
#define KEYBOARD_DRIVER_H

#include <stdint.h>

#define REGS 18

uint8_t    keyboard_read(void);
void       readKeyboard(void);
char       keyboard_getchar(void);
uint64_t  *kb_getRegsBackup(void);
void       kb_cleanBuffer(void);
int        kb_tryRead(char *c);

#endif
