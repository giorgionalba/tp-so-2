#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "libc/formatter.h"
#include "syscalls/syscallWrappers.h"

#define PRINTF_BUFFER_SIZE 256

int printf(const char *format, ...) {
    char buffer[PRINTF_BUFFER_SIZE];
    va_list arguments;

    va_start(arguments, format);
    size_t length = formatToBuffer(buffer, PRINTF_BUFFER_SIZE, format, arguments);
    va_end(arguments);

    writeToStdout(buffer, length);

    return (int)length;
}
