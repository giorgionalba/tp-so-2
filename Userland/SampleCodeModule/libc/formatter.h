#ifndef FORMATTER_H
#define FORMATTER_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_DECIMAL_DIGITS 20
#define DECIMAL_TEXT_CAPACITY (MAX_DECIMAL_DIGITS + 1)

size_t formatToBuffer(char *buffer, size_t capacity, const char *format, va_list arguments);

size_t formatUnsignedDecimal(char *buffer, size_t capacity, uint64_t value);

#endif
