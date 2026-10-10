#ifndef SCANCODE_DECODER_H
#define SCANCODE_DECODER_H

#include <stdbool.h>
#include <stdint.h>

#define NO_CHARACTER 0
#define END_OF_TRANSMISSION 0x04
#define END_OF_TEXT 0x03

typedef struct {
	bool shiftPressed;
	bool ctrlPressed;
} ScancodeDecoder;

char scancodeDecoder_feed(ScancodeDecoder *decoder, uint8_t scancode);

#endif
