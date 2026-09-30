#ifndef STD_LIB_H
#define STD_LIB_H

#include <stdint.h>

typedef enum {
    SYS_READ        = 0,
    SYS_WRITE       = 1,
    SYS_CLEAR       = 2,
    SYS_TIME        = 3,
    SYS_REGISTERS   = 4,
    SYS_TICKS         = 5,
    SYS_SCREEN_INFO   = 6,
    SYS_DRAW_RECT     = 7,
    SYS_GET_FONT_SIZE = 8,
    SYS_SET_FONT_SIZE = 9,
    SYS_SET_HASH = 10,
    SYS_GET_HASH = 11,
    SYS_PEEK_KEY = 12,
    SYS_SOUND    = 13,
    SYS_SET_FONT_COLOR = 14

} Syscall;

#define REGS 18

typedef enum {
    STDIN  = 0,
    STDOUT = 1,
    STDERR = 2
} FileDescriptor;

typedef struct {
    uint8_t  seconds;
    uint8_t  minutes;
    uint8_t  hours;
    uint8_t  day;
    uint8_t  month;
    uint16_t year;
} TimeStruct;

typedef struct {
    uint64_t width;
    uint64_t height;
} ScreenInfo;

uint64_t putChar(unsigned char character);
uint64_t readChar(unsigned char * character);
int      peekChar(unsigned char *c);
uint64_t getTime(TimeStruct *ts);
void     clearShell(void);
int      getRegisters(uint64_t *buffer);
uint64_t getTicks(void);
void     getScreenInfo(ScreenInfo *si);
void     drawRect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint32_t color);
uint64_t getFontSize(void);
void     setFontSize(uint64_t size);
void     setFontColor(uint32_t color);

void printString(const char *str);
void printUint2(uint8_t n);
void printUint64(uint64_t n);
void printHex64(uint64_t value);
int  scanf(const char *format, ...);


void setHash(uint64_t hash);
uint64_t getHash(void);
void playSound(uint32_t freq);
uint64_t rdtsc(void);
uint64_t strToUint64(const char *s);
uint64_t strToHex64(const char *s);


#endif // STD_LIB_H
