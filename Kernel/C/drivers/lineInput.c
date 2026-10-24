#include <stdbool.h>
#include <stddef.h>

#include "arch/cpu.h"
#include "drivers/lineInput.h"
#include "drivers/scancodeDecoder.h"

#define FIRST_PRINTABLE ' '
#define LAST_PRINTABLE '~'
#define END_OF_LINE '\n'
#define ERASE '\b'
#define ROOM_FOR_THE_END_OF_LINE 1

struct LineInputCDT {
	MemoryManagerADT memoryManager;
	ConsoleIO console;
	char line[LINE_INPUT_CAPACITY];
	uint64_t length;
	uint64_t delivered;
	bool complete;
};

static void startANewLine(LineInputADT lineInput) {
	lineInput->length = 0;
	lineInput->delivered = 0;
	lineInput->complete = false;
}

static bool isPrintable(char key) {
	return key >= FIRST_PRINTABLE && key <= LAST_PRINTABLE;
}

static bool hasRoomForAPrintable(const LineInputADT lineInput) {
	return lineInput->length < LINE_INPUT_CAPACITY - ROOM_FOR_THE_END_OF_LINE;
}

static void appendAndEcho(LineInputADT lineInput, char key) {
	lineInput->line[lineInput->length++] = key;
	lineInput->console.echo(key);
}

static void eraseTheLastCharacter(LineInputADT lineInput) {
	if (lineInput->length == 0)
		return;

	lineInput->length--;
	lineInput->console.echo(ERASE);
}

static void handleKey(LineInputADT lineInput, char key) {
	if (key == END_OF_LINE) {
		appendAndEcho(lineInput, key);
		lineInput->complete = true;
	} else if (key == END_OF_TRANSMISSION) {
		lineInput->complete = true;
	} else if (key == ERASE) {
		eraseTheLastCharacter(lineInput);
	} else if (isPrintable(key) && hasRoomForAPrintable(lineInput)) {
		appendAndEcho(lineInput, key);
	}
}

static bool editALine(LineInputADT lineInput) {
	startANewLine(lineInput);
	while (!lineInput->complete) {
		char key;
		if (!lineInput->console.nextKey(&key)) {
			startANewLine(lineInput);
			return false;
		}
		handleKey(lineInput, key);
	}
	return true;
}

static bool hasPendingBytes(const LineInputADT lineInput) {
	return lineInput->complete && lineInput->delivered < lineInput->length;
}

static uint64_t deliver(LineInputADT lineInput, char *buffer, uint64_t count) {
	uint64_t delivered = 0;
	while (delivered < count && lineInput->delivered < lineInput->length)
		buffer[delivered++] = lineInput->line[lineInput->delivered++];

	if (!hasPendingBytes(lineInput))
		startANewLine(lineInput);
	return delivered;
}

static int64_t readWithInterruptsDisabled(LineInputADT lineInput, char *buffer, uint64_t count) {
	if (count == 0)
		return 0;

	if (!hasPendingBytes(lineInput) && !editALine(lineInput))
		return LINE_INPUT_ERROR;

	return (int64_t) deliver(lineInput, buffer, count);
}

LineInputADT createLineInput(MemoryManagerADT memoryManager, ConsoleIO console) {
	LineInputADT lineInput = allocMemory(memoryManager, sizeof(struct LineInputCDT));
	if (lineInput == NULL)
		return NULL;

	lineInput->memoryManager = memoryManager;
	lineInput->console = console;
	startANewLine(lineInput);
	return lineInput;
}

void destroyLineInput(LineInputADT lineInput) {
	if (lineInput != NULL)
		freeMemory(lineInput->memoryManager, lineInput);
}

int64_t lineInput_read(LineInputADT lineInput, char *buffer, uint64_t count) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int64_t result = readWithInterruptsDisabled(lineInput, buffer, count);
	restoreInterruptState(previousState);
	return result;
}

void lineInput_discard(LineInputADT lineInput) {
	InterruptState previousState = saveInterruptStateAndDisable();
	startANewLine(lineInput);
	restoreInterruptState(previousState);
}
