#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <stddef.h>

size_t stringLength(const char *string);

void copyString(char *destination, const char *source, size_t capacity);

#endif
