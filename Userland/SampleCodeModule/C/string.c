#include <string.h>

void *memset(void *destination, int value, size_t length)
{
    unsigned char* bytes = destination;

    for (size_t i = 0; i < length; i++)
        bytes[i] = (unsigned char) value;
    
    return destination;
}
