#ifndef STDIO_H
#define STDIO_H

#include <stddef.h>
#include <stdint.h>

int printf(const char *format, ...);

void printString(const char *text);
void printError(const char *text);
void printUint64(uint64_t number);
void printHex64(uint64_t value);

#endif // STDIO_H
