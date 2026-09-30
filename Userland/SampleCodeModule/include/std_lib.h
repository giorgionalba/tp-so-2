#ifndef STD_LIB_H
#define STD_LIB_H

#include <stdint.h>

typedef enum {
    SYS_READ        = 0,
    SYS_WRITE       = 1,
    SYS_CLEAR       = 2,
    SYS_TICKS         = 5,
    SYS_GET_FONT_SIZE = 8,
    SYS_SET_FONT_SIZE = 9,
    SYS_SET_FONT_COLOR = 14

} Syscall;

typedef enum {
    STDIN  = 0,
    STDOUT = 1,
    STDERR = 2
} FileDescriptor;

uint64_t putChar(unsigned char character);
uint64_t readChar(unsigned char * character);
void     clearShell(void);
uint64_t getTicks(void);
uint64_t getFontSize(void);
void     setFontSize(uint64_t size);
void     setFontColor(uint32_t color);

void printString(const char *str);
void printUint64(uint64_t n);
void printHex64(uint64_t value);


uint64_t strToUint64(const char *s);


#endif // STD_LIB_H
