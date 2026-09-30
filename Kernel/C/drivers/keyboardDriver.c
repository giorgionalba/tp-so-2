#include <keyboardDriver.h>
#include <stdint.h>

#define REGS 18
#define ESC  '\x1b'

extern void _hlt(void);
extern uint64_t *kb_getRegs(void);



static uint64_t regBuffer[REGS]  = {0};
static int regsSnapshotSaved     = 0;

static void kb_saveRegsSnapshot(void) {
    uint64_t *snapshot = kb_getRegs();
    for (int i = 0; i < REGS; i++)
        regBuffer[i] = snapshot[i];
    regsSnapshotSaved = 1;
}

uint64_t *kb_getRegsBackup(void) {
    return regsSnapshotSaved ? regBuffer : 0;
}



static volatile uint8_t keyQueue[128];
static volatile uint64_t keyReadIndex  = 0;
static volatile uint64_t keyWriteIndex = 0;

static int shiftPressed = 0;

static const char normalMap[128] = {
    [0x01] = ESC,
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
    [0x01] = ESC,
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

void readKeyboard(void) {
    uint8_t tecla = keyboard_read();
    if (tecla == 0) return;

    if (tecla == 0x2A || tecla == 0x36) { shiftPressed = 1; return; }
    if (tecla == 0xAA || tecla == 0xB6) { shiftPressed = 0; return; }
    if (tecla == 0xE0 || tecla == 0xE1 || (tecla & 0x80)) return;

    char c = shiftPressed ? shiftedMap[tecla] : normalMap[tecla];
    if (c == 0) return;

    if (c == ESC) {
        kb_saveRegsSnapshot();
        return;
    }

    keyQueuePush(c);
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

int kb_tryRead(char *c) {
    return keyQueuePop(c);
}
