#ifndef VIDEO_DRIVER_H
#define VIDEO_DRIVER_H

#include <stdint.h>

void     vdPutPixel(uint32_t color, uint64_t x, uint64_t y);
void     vdClear(void);
int      vdPutChar(unsigned char c);
int      vdPutCharInColor(unsigned char c, uint32_t color);
int      vdPrint(const char *str);
void     vdDelete(void);
void     vdChangeFontColor(uint32_t color);
void     vdPrintHex(uint64_t value);

#endif
