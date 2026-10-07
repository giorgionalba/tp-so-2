#ifndef FORMATTER_H
#define FORMATTER_H

#include <stdarg.h>
#include <stddef.h>

size_t formatToBuffer(char *buffer, size_t capacity, const char *format, va_list arguments);

#endif // FORMATTER_H
