#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "libc/formatter.h"

#define STRING_TERMINATOR '\0'
#define TERMINATOR_SIZE 1
#define CONVERSION_MARKER '%'
#define CONVERSION_LENGTH 2
#define INTEGER_CONVERSION 'd'
#define CHARACTER_CONVERSION 'c'
#define STRING_CONVERSION 's'
#define NULL_STRING_TEXT "(null)"
#define NEGATIVE_SIGN '-'
#define DECIMAL_BASE 10

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
} Output;

static bool startsConversion(const char *format);
static void appendConversion(Output *output, char specifier, va_list *arguments);
static void appendUnknownConversion(Output *output, char specifier);
static void appendInteger(Output *output, int value);
static void appendUnsignedDecimal(Output *output, uint64_t value);
static void appendString(Output *output, const char *string);
static void appendCharacter(Output *output, char character);
static bool hasRoomForCharacter(const Output *output);
static void terminate(Output *output);

size_t formatToBuffer(char *buffer, size_t capacity, const char *format, va_list arguments) {
    Output output = {buffer, capacity, 0};
    va_list pendingArguments;

    va_copy(pendingArguments, arguments);

    while (*format != STRING_TERMINATOR) {
        if (startsConversion(format)) {
            appendConversion(&output, format[1], &pendingArguments);
            format += CONVERSION_LENGTH;
        } else {
            appendCharacter(&output, *format++);
        }
    }

    va_end(pendingArguments);
    terminate(&output);

    return output.length;
}

size_t formatUnsignedDecimal(char *buffer, size_t capacity, uint64_t value) {
    Output output = {buffer, capacity, 0};

    appendUnsignedDecimal(&output, value);
    terminate(&output);

    return output.length;
}

static bool startsConversion(const char *format) {
    return format[0] == CONVERSION_MARKER && format[1] != STRING_TERMINATOR;
}

static void appendConversion(Output *output, char specifier, va_list *arguments) {
    switch (specifier) {
        case INTEGER_CONVERSION:
            appendInteger(output, va_arg(*arguments, int));
            break;
        case CHARACTER_CONVERSION:
            appendCharacter(output, (char) va_arg(*arguments, int));
            break;
        case STRING_CONVERSION:
            appendString(output, va_arg(*arguments, const char *));
            break;
        case CONVERSION_MARKER:
            appendCharacter(output, CONVERSION_MARKER);
            break;
        default:
            appendUnknownConversion(output, specifier);
    }
}

static void appendUnknownConversion(Output *output, char specifier) {
    appendCharacter(output, CONVERSION_MARKER);
    appendCharacter(output, specifier);
}

static void appendInteger(Output *output, int value) {
    int64_t widenedValue = value;

    if (widenedValue < 0) {
        appendCharacter(output, NEGATIVE_SIGN);
        widenedValue = -widenedValue;
    }

    appendUnsignedDecimal(output, (uint64_t) widenedValue);
}

static void appendUnsignedDecimal(Output *output, uint64_t value) {
    char digits[MAX_DECIMAL_DIGITS];
    size_t digitCount = 0;

    do {
        digits[digitCount++] = (char) ('0' + value % DECIMAL_BASE);
        value /= DECIMAL_BASE;
    } while (value > 0);

    while (digitCount > 0)
        appendCharacter(output, digits[--digitCount]);
}

static void appendString(Output *output, const char *string) {
    const char *text = string != NULL ? string : NULL_STRING_TEXT;

    while (*text != STRING_TERMINATOR)
        appendCharacter(output, *text++);
}

static void appendCharacter(Output *output, char character) {
    if (!hasRoomForCharacter(output))
        return;

    output->buffer[output->length++] = character;
}

static bool hasRoomForCharacter(const Output *output) {
    return output->length + TERMINATOR_SIZE < output->capacity;
}

static void terminate(Output *output) {
    if (output->capacity == 0)
        return;

    output->buffer[output->length] = STRING_TERMINATOR;
}
