#ifndef KEYBOARD_FAKE_H
#define KEYBOARD_FAKE_H

void keyboardFakeReset(const char *typedInput);

void keyboardFakeExhaustTheMemoryForWaitingReaders(void);

char keyboardFakeNextCharacter(void);

#endif
