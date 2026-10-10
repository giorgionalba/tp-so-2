#include "drivers/keyboardDriver.h"
#include "support/KeyboardFake.h"

#define CHARACTER_WHEN_NOTHING_WAS_TYPED '\n'

static const char *pendingInput;
static int reads;

void keyboardFakeReset(const char *typedInput) {
	pendingInput = typedInput;
	reads = 0;
}

int keyboardFakeReads(void) {
	return reads;
}

char keyboard_getchar(void) {
	reads++;
	if (*pendingInput == '\0')
		return CHARACTER_WHEN_NOTHING_WAS_TYPED;
	return *pendingInput++;
}

void kb_cleanBuffer(void) {
}
