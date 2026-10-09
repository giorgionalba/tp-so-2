#include <string.h>

void *memset(void *destination, int value, size_t length) {
    unsigned char *bytes = destination;

    for (size_t i = 0; i < length; i++)
        bytes[i] = (unsigned char)value;

    return destination;
}

int strcmp(const char *first, const char *second) {
    while (*first && *first == *second) {
        first++;
        second++;
    }
    return (unsigned char)*first - (unsigned char)*second;
}

size_t strlen(const char *string) {
    size_t length = 0;

    while (string[length] != '\0')
        length++;

    return length;
}
