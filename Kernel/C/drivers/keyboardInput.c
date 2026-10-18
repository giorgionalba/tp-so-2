#include <stdbool.h>
#include <stdint.h>

#include "arch/cpu.h"
#include "drivers/keyboardInput.h"
#include "sync/processElement.h"

static volatile char buffer[KEYBOARD_BUFFER_CAPACITY];
static volatile uint64_t readIndex;
static volatile uint64_t writeIndex;
static QueueADT waitingReaders;
static Blocker blocker;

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

static void wakeTheFirstBlockedReader(void) {
	while (!isQueueEmpty(waitingReaders)) {
		int64_t reader = queueElementAsProcess(dequeue(waitingReaders));
		if (blocker.isBlocked(reader)) {
			blocker.wakeProcess(reader);
			return;
		}
	}
}

static bool blockUntilAKeyArrives(void) {
	void *reader = processAsQueueElement(blocker.currentProcess());
	if (!enqueue(waitingReaders, reader))
		return false;
	blocker.blockCurrentProcess();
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

void keyboardInput_init(Blocker newBlocker, QueueADT newWaitingReaders) {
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
