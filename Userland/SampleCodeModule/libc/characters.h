#ifndef CHARACTERS_H
#define CHARACTERS_H

#include <stdbool.h>

static inline bool isBlank(char character) {
    return character == ' ' || character == '\t';
}

static inline bool isDecimalDigit(char character) {
    return character >= '0' && character <= '9';
}

#endif
