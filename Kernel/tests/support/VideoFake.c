#include "drivers/videoDriver.h"
#include "support/CpuFake.h"
#include "support/VideoFake.h"

static uint64_t putCharacterCalls;
static uint64_t printCalls;
static bool printedWithInterruptsEnabled;

static void recordPrint(void) {
	printCalls++;
	printedWithInterruptsEnabled = printedWithInterruptsEnabled || cpuFakeInterruptsEnabled();
}

void videoFakeReset(void) {
	putCharacterCalls = 0;
	printCalls = 0;
	printedWithInterruptsEnabled = false;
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

int vdPutChar(unsigned char c) {
	putCharacterCalls++;
	return 0;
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
