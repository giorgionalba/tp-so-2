#include "drivers/keyboardDriver.h"
#include <stddef.h>
#include <stdint.h>
#include "drivers/keyboardInput.h"
#include "drivers/scancodeDecoder.h"

static ScancodeDecoder decoder;
static InterruptKeyHandler interruptHandler;

void keyboard_setInterruptHandler(InterruptKeyHandler handler) {
    interruptHandler = handler;
}

static void interruptDiscardingThePendingKeys(void) {
    keyboardInput_clear();
    if (interruptHandler != NULL)
        interruptHandler();
}

void readKeyboard(void) {
    char character = scancodeDecoder_feed(&decoder, keyboard_read());
    if (character == END_OF_TEXT)
        interruptDiscardingThePendingKeys();
    else if (character != NO_CHARACTER)
        keyboardInput_push(character);
}
