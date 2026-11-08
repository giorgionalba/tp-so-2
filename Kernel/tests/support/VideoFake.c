#include "drivers/videoDriver.h"
#include "support/CpuFake.h"
#include "support/VideoFake.h"

static uint64_t putCharacterCalls;
static uint64_t printCalls;
static bool printedWithInterruptsEnabled;
static uint32_t lastCharacterColor;

static void recordPrint(void) {
	printCalls++;
	printedWithInterruptsEnabled = printedWithInterruptsEnabled || cpuFakeInterruptsEnabled();
}

void videoFakeReset(void) {
	putCharacterCalls = 0;
	printCalls = 0;
	printedWithInterruptsEnabled = false;
	lastCharacterColor = 0;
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

int vdPutChar(unsigned char c) {
	putCharacterCalls++;
	return 0;
}

int vdPutCharInColor(unsigned char c, uint32_t color) {
	lastCharacterColor = color;
	return vdPutChar(c);
}

void vdClear(void) {
}

void vdChangeFontColor(uint32_t color) {
}

int vdPrint(const char *str) {
	recordPrint();
	return 0;
}

void vdPrintHex(uint64_t value) {
	recordPrint();
}
