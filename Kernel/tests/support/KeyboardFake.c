#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "drivers/keyboardDriver.h"
#include "drivers/keyboardInput.h"
#include "sync/waitQueue.h"
#include "memory/memoryManager.h"
#include "support/KeyboardFake.h"

#define FAKE_READER 0
#define CHARACTER_WHEN_NOTHING_WAS_TYPED '\n'
#define WAITING_READERS_MEMORY_SIZE 4096

static void *memoryForMemoryManager;
static void *managedMemory;
static uint8_t nextScancode;
static WaitNode readerWaitNode;
static bool readerHasAWaitNode;

static int64_t fakeCurrentReader(void) {
	return FAKE_READER;
}

static void fakeBlockCurrentReader(void) {
	keyboardInput_push(CHARACTER_WHEN_NOTHING_WAS_TYPED);
}

static void fakeWakeReader(int64_t reader) {
}

static bool fakeIsBlocked(int64_t reader) {
	return true;
}

static WaitNode *fakeWaitNodeOf(int64_t reader) {
	return readerHasAWaitNode ? &readerWaitNode : NULL;
}

static Blocker keyboardFakeBlocker(void) {
	return (Blocker){
		.currentProcess = fakeCurrentReader,
		.blockCurrentProcess = fakeBlockCurrentReader,
		.wakeProcess = fakeWakeReader,
		.isBlocked = fakeIsBlocked,
		.waitNodeOf = fakeWaitNodeOf};
}

static WaitQueueADT createWaitingReadersOverFreshMemory(void) {
	free(memoryForMemoryManager);
	free(managedMemory);
	memoryForMemoryManager = malloc(MEMORY_MANAGER_STATE_SIZE);
	managedMemory = malloc(WAITING_READERS_MEMORY_SIZE);
	MemoryManagerADT waitingReadersMemory = createMemoryManager(memoryForMemoryManager, managedMemory, WAITING_READERS_MEMORY_SIZE);
	return createWaitQueue(waitingReadersMemory, keyboardFakeBlocker());
}

void keyboardFakeReset(const char *typedInput) {
	readerWaitNode = (WaitNode) {0};
	readerHasAWaitNode = true;
	keyboardInput_init(createWaitingReadersOverFreshMemory());

	for (; *typedInput != '\0'; typedInput++)
		keyboardInput_push(*typedInput);
}

void keyboardFakeLeaveTheReaderWithoutAWaitNode(void) {
	readerHasAWaitNode = false;
}

char keyboardFakeNextCharacter(void) {
	char character = 0;
	keyboardInput_getchar(&character);
	return character;
}

void keyboardFakeSetNextScancode(uint8_t scancode) {
	nextScancode = scancode;
}

uint8_t keyboard_read(void) {
	return nextScancode;
}
