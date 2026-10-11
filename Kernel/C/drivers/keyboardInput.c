#include <stdbool.h>
#include <stdint.h>

#include "arch/cpu.h"
#include "drivers/keyboardInput.h"

static volatile char buffer[KEYBOARD_BUFFER_CAPACITY];
static volatile uint64_t readIndex;
static volatile uint64_t writeIndex;
static QueueADT waitingReaders;
static KeyboardBlocker blocker;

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

static void *asQueueElement(int64_t reader) {
	return (void *) (intptr_t) reader;
}

static int64_t asReader(void *element) {
	return (int64_t) (intptr_t) element;
}

static void wakeTheFirstBlockedReader(void) {
	while (!isQueueEmpty(waitingReaders)) {
		int64_t reader = asReader(dequeue(waitingReaders));
		if (blocker.isBlocked(reader)) {
			blocker.wakeReader(reader);
			return;
		}
	}
}

static bool blockUntilAKeyArrives(void) {
	void *reader = asQueueElement(blocker.currentReader());
	if (!enqueue(waitingReaders, reader))
		return false;
	blocker.blockCurrentReader();
	removeFromQueue(waitingReaders, reader);
	return true;
}

static bool waitForAKey(void) {
	while (isEmpty()) {
		if (!blockUntilAKeyArrives())
			return false;
	}
	return true;
}

void keyboardInput_init(KeyboardBlocker newBlocker, QueueADT newWaitingReaders) {
	blocker = newBlocker;
	waitingReaders = newWaitingReaders;
	readIndex = 0;
	writeIndex = 0;
}

void keyboardInput_push(char character) {
	storeKey(character);
	wakeTheFirstBlockedReader();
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
