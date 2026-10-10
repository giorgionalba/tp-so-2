#include <stdbool.h>

#include "arch/cpu.h"
#include "drivers/keyboardInput.h"

#define NO_READER ((int64_t) -1)

static volatile char buffer[KEYBOARD_BUFFER_CAPACITY];
static volatile uint64_t readIndex;
static volatile uint64_t writeIndex;
static volatile int64_t waitingReader = NO_READER;
static KeyboardBlocker blocker;

static bool isEmpty(void) {
	return readIndex == writeIndex;
}

static void enqueue(char character) {
	uint64_t next = (writeIndex + 1) % KEYBOARD_BUFFER_CAPACITY;
	if (next == readIndex)
		return;
	buffer[writeIndex] = character;
	writeIndex = next;
}

static char dequeue(void) {
	char character = buffer[readIndex];
	readIndex = (readIndex + 1) % KEYBOARD_BUFFER_CAPACITY;
	return character;
}

static void wakeTheWaitingReader(void) {
	if (waitingReader == NO_READER)
		return;
	int64_t reader = waitingReader;
	waitingReader = NO_READER;
	blocker.wakeReader(reader);
}

static void blockUntilAKeyArrives(void) {
	waitingReader = blocker.currentReader();
	blocker.blockCurrentReader();
}

void keyboardInput_init(KeyboardBlocker newBlocker) {
	blocker = newBlocker;
	readIndex = 0;
	writeIndex = 0;
	waitingReader = NO_READER;
}

void keyboardInput_push(char character) {
	enqueue(character);
	wakeTheWaitingReader();
}

char keyboardInput_getchar(void) {
	InterruptState previousState = saveInterruptStateAndDisable();
	while (isEmpty())
		blockUntilAKeyArrives();
	char character = dequeue();
	restoreInterruptState(previousState);
	return character;
}

void keyboardInput_clear(void) {
	InterruptState previousState = saveInterruptStateAndDisable();
	readIndex = writeIndex;
	restoreInterruptState(previousState);
}
