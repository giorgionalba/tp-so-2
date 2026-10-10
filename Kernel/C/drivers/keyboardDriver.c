#include "drivers/keyboardDriver.h"
#include <stddef.h>
#include <stdint.h>
#include "drivers/scancodeDecoder.h"

extern void _hlt(void);



static volatile uint8_t keyQueue[128];
static volatile uint64_t keyReadIndex  = 0;
static volatile uint64_t keyWriteIndex = 0;

static ScancodeDecoder decoder;
static InterruptKeyHandler interruptHandler;

static void keyQueuePush(char character) {
    uint64_t next = (keyWriteIndex + 1) % sizeof(keyQueue);
    if (next == keyReadIndex)
        return;
    keyQueue[keyWriteIndex] = (uint8_t)character;
    keyWriteIndex = next;
}

static int keyQueuePop(char *character) {
    if (keyReadIndex == keyWriteIndex)
        return 0;
    *character = (char)keyQueue[keyReadIndex];
    keyReadIndex = (keyReadIndex + 1) % sizeof(keyQueue);
    return 1;
}

void keyboard_setInterruptHandler(InterruptKeyHandler handler) {
    interruptHandler = handler;
}

static void notifyInterruptKey(void) {
    if (interruptHandler != NULL)
        interruptHandler();
}

void readKeyboard(void) {
    char character = scancodeDecoder_feed(&decoder, keyboard_read());
    if (character == END_OF_TEXT)
        notifyInterruptKey();
    else if (character != NO_CHARACTER)
        keyQueuePush(character);
}

char keyboard_getchar(void) {
    char character;
    while (!keyQueuePop(&character))
        _hlt();
    return character;
}

void kb_cleanBuffer(void) {
    char c;
    while (keyQueuePop(&c)) {}
}
