#include <stdint.h>
#include "std_lib.h"

extern uint64_t int80(uint64_t rdi, ...);

uint64_t putChar(unsigned char character) {
    unsigned char buffer[] = {character};
    return int80(SYS_WRITE, STDOUT, (uint64_t)buffer, 1, 0, 0);
}

uint64_t readChar(unsigned char * character) {
    return int80(SYS_READ, STDIN, (uint64_t)character, 1, 0, 0);
}

int peekChar(unsigned char *c) {
    return (int)int80(SYS_PEEK_KEY, (uint64_t)c, 0, 0, 0, 0);
}

uint64_t getTime(TimeStruct *ts) {
    return int80(SYS_TIME, (uint64_t)ts, 0, 0, 0, 0);
}

void clearShell(void) {
    int80(SYS_CLEAR, 0, 0, 0, 0, 0);
}

int getRegisters(uint64_t *buffer) {
    return (int)int80(SYS_REGISTERS, (uint64_t)buffer, 0, 0, 0, 0);
}

uint64_t getTicks(void) {
    return int80(SYS_TICKS, 0, 0, 0, 0, 0);
}

void getScreenInfo(ScreenInfo *si) {
    int80(SYS_SCREEN_INFO, (uint64_t)si, 0, 0, 0, 0);
}

void drawRect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint32_t color) {
    int80(SYS_DRAW_RECT, x, y, w, h, (uint64_t)color);
}

uint64_t getFontSize(void) {
    return int80(SYS_GET_FONT_SIZE, 0, 0, 0, 0, 0);
}

void setFontSize(uint64_t size) {
    int80(SYS_SET_FONT_SIZE, size, 0, 0, 0, 0);
}

void setFontColor(uint32_t color) {
    int80(SYS_SET_FONT_COLOR, color, 0, 0, 0, 0);
}

void printString(const char *str) {
    while (*str)
        putChar((unsigned char)*str++);
}

void printUint2(uint8_t n) {
    putChar('0' + n / 10);
    putChar('0' + n % 10);
}

void printUint64(uint64_t n) {
    if (n == 0) { putChar('0'); return; }
    char buf[20];
    int len = 0;
    while (n > 0) {
        buf[len++] = '0' + (char)(n % 10);
        n /= 10;
    }
    for (int i = len - 1; i >= 0; i--)
        putChar((unsigned char)buf[i]);
}

void printHex64(uint64_t value) {
    const char digits[] = "0123456789ABCDEF";
    for (int i = 15; i >= 0; i--)
        putChar(digits[(value >> (i * 4)) & 0xF]);
}

void setHash(uint64_t hash) {
    int80(SYS_SET_HASH, hash, 0, 0, 0, 0);
}

uint64_t getHash(void) {
    return int80(SYS_GET_HASH, 0, 0, 0, 0, 0);
}

void playSound(uint32_t freq) {
    int80(SYS_SOUND, (uint64_t)freq, 0, 0, 0, 0);
}

uint64_t strToUint64(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    uint64_t result = 0;
    while (*s >= '0' && *s <= '9')
        result = result * 10 + (unsigned char)(*s++ - '0');
    return result;
}

uint64_t strToHex64(const char *s) {
    while (*s == ' ' || *s == '\t') s++;

    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s += 2;

    uint64_t result = 0;

    while (1) {
        char c = *s;
        uint64_t value;

        if (c >= '0' && c <= '9')
            value = c - '0';
        else if (c >= 'a' && c <= 'f')
            value = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            value = c - 'A' + 10;
        else
            break;

        result = (result << 4) | value;
        s++;
    }

    return result;
}


