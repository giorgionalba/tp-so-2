#include "drivers/videoDriver.h"
#include "support/VideoFake.h"

static uint64_t putCharacterCalls;

void videoFakeReset(void) {
	putCharacterCalls = 0;
}

uint64_t videoFakePutCharacterCalls(void) {
	return putCharacterCalls;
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
	return 0;
}

void vdPrintHex(uint64_t value) {
}
