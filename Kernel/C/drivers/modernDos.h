#ifndef MODERN_DOS_H
#define MODERN_DOS_H

typedef struct {
    int width;
    int height;
    int nChars;
} bmp_font_inf;

extern bmp_font_inf modernDos_inf;
extern const unsigned char modernDos_bmp[][15];

#endif
