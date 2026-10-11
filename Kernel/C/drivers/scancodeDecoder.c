#include "drivers/scancodeDecoder.h"

#define LEFT_SHIFT_PRESSED 0x2A
#define RIGHT_SHIFT_PRESSED 0x36
#define LEFT_SHIFT_RELEASED 0xAA
#define RIGHT_SHIFT_RELEASED 0xB6
#define EXTENDED_PREFIX 0xE0
#define PAUSE_PREFIX 0xE1
#define RELEASE_BIT 0x80
#define CTRL_PRESSED 0x1D
#define CTRL_RELEASED 0x9D
#define SCANCODE_D 0x20
#define SCANCODE_C 0x2E

static const char normalMap[128] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
    [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
    [0x0C] = '-', [0x0D] = '=', [0x0E] = '\b', [0x10] = 'q', [0x11] = 'w',
    [0x12] = 'e', [0x13] = 'r', [0x14] = 't', [0x15] = 'y', [0x16] = 'u',
    [0x17] = 'i', [0x18] = 'o', [0x19] = 'p', [0x1A] = '[', [0x1B] = ']',
    [0x1C] = '\n', [0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f',
    [0x22] = 'g', [0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l',
    [0x27] = ';', [0x28] = '\'', [0x29] = '`', [0x2B] = '\\', [0x2C] = 'z',
    [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b', [0x31] = 'n',
    [0x32] = 'm', [0x33] = ',', [0x34] = '.', [0x35] = '/', [0x39] = ' '
};

static const char shiftedMap[128] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
    [0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
    [0x0C] = '_', [0x0D] = '+', [0x0E] = '\b', [0x10] = 'Q', [0x11] = 'W',
    [0x12] = 'E', [0x13] = 'R', [0x14] = 'T', [0x15] = 'Y', [0x16] = 'U',
    [0x17] = 'I', [0x18] = 'O', [0x19] = 'P', [0x1A] = '{', [0x1B] = '}',
    [0x1C] = '\n', [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F',
    [0x22] = 'G', [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
    [0x27] = ':', [0x28] = '"', [0x29] = '~', [0x2B] = '|', [0x2C] = 'Z',
    [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B', [0x31] = 'N',
    [0x32] = 'M', [0x33] = '<', [0x34] = '>', [0x35] = '?', [0x39] = ' '
};

char scancodeDecoder_feed(ScancodeDecoder *decoder, uint8_t scancode) {
	if (scancode == LEFT_SHIFT_PRESSED || scancode == RIGHT_SHIFT_PRESSED) {
		decoder->shiftPressed = true;
		return NO_CHARACTER;
	}
	if (scancode == LEFT_SHIFT_RELEASED || scancode == RIGHT_SHIFT_RELEASED) {
		decoder->shiftPressed = false;
		return NO_CHARACTER;
	}
	if (scancode == CTRL_PRESSED) {
		decoder->ctrlPressed = true;
		return NO_CHARACTER;
	}
	if (scancode == CTRL_RELEASED) {
		decoder->ctrlPressed = false;
		return NO_CHARACTER;
	}
	if (decoder->ctrlPressed && scancode == SCANCODE_D)
		return END_OF_TRANSMISSION;
	if (decoder->ctrlPressed && scancode == SCANCODE_C)
		return END_OF_TEXT;
	if (scancode == EXTENDED_PREFIX || scancode == PAUSE_PREFIX || (scancode & RELEASE_BIT))
		return NO_CHARACTER;

	return decoder->shiftPressed ? shiftedMap[scancode] : normalMap[scancode];
}
