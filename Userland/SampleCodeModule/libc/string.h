#ifndef STRING_H
#define STRING_H

#include <stddef.h>

void *memset(void *destination, int value, size_t length);
int strcmp(const char *first, const char *second);
size_t strlen(const char *string);

#endif // STRING_H
