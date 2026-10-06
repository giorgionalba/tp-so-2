#ifndef STD_LIB_H
#define STD_LIB_H

#include <stddef.h>
#include <stdint.h>

#include "memoryInfo.h"
#include "syscallAbi.h"


uint64_t putChar(unsigned char character);
uint64_t writeToStdout(const char *buffer, size_t length);
uint64_t readChar(unsigned char * character);
void     clearShell(void);
uint64_t getTicks(void);
void     setFontColor(uint32_t color);
void    *malloc(size_t size);
void     free(void *allocation);
uint64_t getMemoryInfo(MemoryInfo *info);

void printString(const char *str);
void printUint64(uint64_t n);
void printHex64(uint64_t value);


uint64_t strToUint64(const char *s);


#endif // STD_LIB_H
