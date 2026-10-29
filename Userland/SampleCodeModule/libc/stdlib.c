#include <stdint.h>
#include <stdlib.h>

#include "libc/characters.h"

#define DECIMAL_BASE 10

uint64_t strToUint64(const char *text) {
    while (isBlank(*text))
        text++;

    uint64_t result = 0;
    while (isDecimalDigit(*text))
        result = result * DECIMAL_BASE + (uint64_t)(*text++ - '0');

    return result;
}
