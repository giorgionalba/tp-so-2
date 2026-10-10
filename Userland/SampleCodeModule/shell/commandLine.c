#include <stddef.h>
#include <string.h>

#include "shell/commandLine.h"

#define BACKGROUND_MARK '&'

static bool isBlank(char character) {
    return character == ' ' || character == '\t';
}

static size_t trimTrailingBlanks(char *line) {
    size_t length = strlen(line);
    while (length > 0 && isBlank(line[length - 1]))
        length--;
    line[length] = '\0';
    return length;
}

bool takeBackgroundMark(char *line) {
    size_t length = trimTrailingBlanks(line);
    bool inBackground = length > 0 && line[length - 1] == BACKGROUND_MARK;
    if (inBackground) {
        line[length - 1] = '\0';
        trimTrailingBlanks(line);
    }
    return inBackground;
}
