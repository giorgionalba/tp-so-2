#ifndef KEYBOARD_FAKE_H
#define KEYBOARD_FAKE_H

#include <stdint.h>

void keyboardFakeReset(const char *typedInput);

void keyboardFakeExhaustTheMemoryForWaitingReaders(void);

char keyboardFakeNextCharacter(void);

void keyboardFakeSetNextScancode(uint8_t scancode);

#endif
