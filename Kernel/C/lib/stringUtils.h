#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <stdbool.h>
#include <stddef.h>

size_t stringLength(const char *string);

bool stringsAreEqual(const char *first, const char *second);

void copyString(char *destination, const char *source, size_t capacity);

#endif
