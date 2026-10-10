#include <stdint.h>

#include "drivers/keyboardInput.h"
#include "support/KeyboardFake.h"

#define FAKE_READER 0
#define CHARACTER_WHEN_NOTHING_WAS_TYPED '\n'

static int64_t fakeCurrentReader(void) {
	return FAKE_READER;
}

static void fakeBlockCurrentReader(void) {
	keyboardInput_push(CHARACTER_WHEN_NOTHING_WAS_TYPED);
}

static void fakeWakeReader(int64_t reader) {
}

void keyboardFakeReset(const char *typedInput) {
	keyboardInput_init((KeyboardBlocker){
		.currentReader = fakeCurrentReader,
		.blockCurrentReader = fakeBlockCurrentReader,
		.wakeReader = fakeWakeReader});

	for (; *typedInput != '\0'; typedInput++)
		keyboardInput_push(*typedInput);
}
