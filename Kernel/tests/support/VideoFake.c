#include "drivers/videoDriver.h"
#include "support/CpuFake.h"
#include "support/VideoFake.h"

static uint64_t putCharacterCalls;
static uint64_t printCalls;
static bool printedWithInterruptsEnabled;
static uint32_t lastCharacterColor;
static uint32_t firstPrintColor;
static uint32_t lastPrintColor;

static void recordPrint(uint32_t color) {
	if (printCalls == 0)
		firstPrintColor = color;
	lastPrintColor = color;
	printCalls++;
	printedWithInterruptsEnabled = printedWithInterruptsEnabled || cpuFakeInterruptsEnabled();
}

void videoFakeReset(void) {
	putCharacterCalls = 0;
	printCalls = 0;
	printedWithInterruptsEnabled = false;
	lastCharacterColor = 0;
	firstPrintColor = 0;
	lastPrintColor = 0;
}

uint64_t videoFakePutCharacterCalls(void) {
	return putCharacterCalls;
}

uint64_t videoFakePrintCalls(void) {
	return printCalls;
}

bool videoFakePrintedWithInterruptsEnabled(void) {
	return printedWithInterruptsEnabled;
}

uint32_t videoFakeLastCharacterColor(void) {
	return lastCharacterColor;
}

uint32_t videoFakeFirstPrintColor(void) {
	return firstPrintColor;
}

uint32_t videoFakeLastPrintColor(void) {
	return lastPrintColor;
}

int vdPutChar(unsigned char c, uint32_t color) {
	putCharacterCalls++;
	lastCharacterColor = color;
	return 0;
}

void vdClear(void) {
}

int vdPrint(const char *str, uint32_t color) {
	recordPrint(color);
	return 0;
}

void vdPrintHex(uint64_t value, uint32_t color) {
	recordPrint(color);
}
