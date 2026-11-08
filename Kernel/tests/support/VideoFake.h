#ifndef VIDEO_FAKE_H
#define VIDEO_FAKE_H

#include <stdbool.h>
#include <stdint.h>

void videoFakeReset(void);

uint64_t videoFakePutCharacterCalls(void);

uint64_t videoFakePrintCalls(void);

bool videoFakePrintedWithInterruptsEnabled(void);

#endif
