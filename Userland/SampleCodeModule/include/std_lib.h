#ifndef STD_LIB_H
#define STD_LIB_H

#include <stdint.h>

#include "syscallAbi.h"


uint64_t putChar(unsigned char character);
uint64_t readChar(unsigned char * character);
void     clearShell(void);
uint64_t getTicks(void);
void     setFontColor(uint32_t color);

void printString(const char *str);
void printUint64(uint64_t n);
void printHex64(uint64_t value);


uint64_t strToUint64(const char *s);


#endif // STD_LIB_H
