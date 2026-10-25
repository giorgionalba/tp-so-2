#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "libc/formatter.h"
#include "syscalls/syscallWrappers.h"

#define PRINTF_BUFFER_SIZE 256
#define DECIMAL_BASE 10
#define MAX_DECIMAL_DIGITS 20
#define HEX_DIGITS "0123456789ABCDEF"
#define HEX_DIGITS_IN_UINT64 16
#define BITS_PER_HEX_DIGIT 4
#define HEX_DIGIT_MASK 0xF

int printf(const char *format, ...) {
    char buffer[PRINTF_BUFFER_SIZE];
    va_list arguments;

    va_start(arguments, format);
    size_t length = formatToBuffer(buffer, PRINTF_BUFFER_SIZE, format, arguments);
    va_end(arguments);

    writeToStdout(buffer, length);

    return (int)length;
}

void printString(const char *text) {
    while (*text)
        putChar((unsigned char)*text++);
}

void printError(const char *text) {
    writeToStderr(text, strlen(text));
}

void printUint64(uint64_t number) {
    char digits[MAX_DECIMAL_DIGITS];
    int digitCount = 0;

    do {
        digits[digitCount++] = (char)('0' + number % DECIMAL_BASE);
        number /= DECIMAL_BASE;
    } while (number > 0);

    while (digitCount > 0)
        putChar((unsigned char)digits[--digitCount]);
}

void printHex64(uint64_t value) {
    for (int digit = HEX_DIGITS_IN_UINT64 - 1; digit >= 0; digit--)
        putChar(HEX_DIGITS[(value >> (digit * BITS_PER_HEX_DIGIT)) & HEX_DIGIT_MASK]);
}
