#include <stdbool.h>
#include <stdint.h>

#include "arch/cpu.h"
#include "drivers/keyboardInput.h"

static volatile char buffer[KEYBOARD_BUFFER_CAPACITY];
static volatile uint64_t readIndex;
static volatile uint64_t writeIndex;
static WaitQueueADT waitingReaders;

static bool isEmpty(void) {
	return readIndex == writeIndex;
}

static void storeKey(char character) {
	uint64_t next = (writeIndex + 1) % KEYBOARD_BUFFER_CAPACITY;
	if (next == readIndex)
		return;
	buffer[writeIndex] = character;
	writeIndex = next;
}

static char takeKey(void) {
	char character = buffer[readIndex];
	readIndex = (readIndex + 1) % KEYBOARD_BUFFER_CAPACITY;
	return character;
}

static bool waitForAKey(void) {
	while (isEmpty()) {
		if (!waitQueue_blockCurrent(waitingReaders))
			return false;
	}
	return true;
}

void keyboardInput_init(WaitQueueADT newWaitingReaders) {
	waitingReaders = newWaitingReaders;
	readIndex = 0;
	writeIndex = 0;
}

void keyboardInput_push(char character) {
	storeKey(character);
	waitQueue_wakeFirstBlocked(waitingReaders);
}

bool keyboardInput_getchar(char *character) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool keyArrived = waitForAKey();
	if (keyArrived)
		*character = takeKey();
	restoreInterruptState(previousState);
	return keyArrived;
}

void keyboardInput_clear(void) {
	InterruptState previousState = saveInterruptStateAndDisable();
	readIndex = writeIndex;
	restoreInterruptState(previousState);
}
