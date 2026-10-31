#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "libc/characters.h"

#define DECIMAL_BASE 10

static uint64_t digitValue(char digit) {
    return (uint64_t)(digit - '0');
}

static bool fitsAfterAppending(uint64_t number, uint64_t digit) {
    return number <= (UINT64_MAX - digit) / DECIMAL_BASE;
}

bool parseUint64(const char *text, uint64_t *value) {
    if (*text == '\0')
        return false;

    uint64_t result = 0;
    for (; *text != '\0'; text++) {
        if (!isDecimalDigit(*text))
            return false;

        uint64_t digit = digitValue(*text);
        if (!fitsAfterAppending(result, digit))
            return false;
        result = result * DECIMAL_BASE + digit;
    }

    *value = result;
    return true;
}
