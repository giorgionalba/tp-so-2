#include <stdint.h>
#include "syscalls/syscallWrappers.h"

extern uint64_t int80(uint64_t rdi, ...);

uint64_t putChar(unsigned char character) {
    unsigned char buffer[] = {character};
    return int80(SYS_WRITE, STDOUT, (uint64_t)buffer, 1, 0, 0);
}

uint64_t writeToStdout(const char *buffer, size_t length) {
    return int80(SYS_WRITE, STDOUT, (uint64_t)buffer, length, 0, 0);
}

uint64_t readChar(unsigned char * character) {
    return int80(SYS_READ, STDIN, (uint64_t)character, 1, 0, 0);
}

void clearShell(void) {
    int80(SYS_CLEAR, 0, 0, 0, 0, 0);
}

uint64_t getTicks(void) {
    return int80(SYS_TICKS, 0, 0, 0, 0, 0);
}

void setFontColor(uint32_t color) {
    int80(SYS_SET_FONT_COLOR, color, 0, 0, 0, 0);
}

void *malloc(size_t size) {
    return (void *)int80(SYS_MALLOC, size, 0, 0, 0, 0);
}

void free(void *allocation) {
    int80(SYS_FREE, (uint64_t)allocation, 0, 0, 0, 0);
}

uint64_t getMemoryInfo(MemoryInfo *info) {
    return int80(SYS_MEM_INFO, (uint64_t)info, 0, 0, 0, 0);
}

void printString(const char *str) {
    while (*str)
        putChar((unsigned char)*str++);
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

uint64_t strToUint64(const char *s) {
    while (*s == ' ' || *s == '\t') s++;
    uint64_t result = 0;
    while (*s >= '0' && *s <= '9')
        result = result * 10 + (unsigned char)(*s++ - '0');
    return result;
}

