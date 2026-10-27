#include <stdbool.h>

#include "programs/filter.h"
#include "syscalls/syscallWrappers.h"

#define FILTER_BUFFER_SIZE 128
#define FILTER_SUCCESS 0
#define FILTER_FAILURE (-1)

static const char vowels[] = "aeiouAEIOU";

static bool isVowel(char character) {
    for (const char *vowel = vowels; *vowel != '\0'; vowel++) {
        if (*vowel == character)
            return true;
    }
    return false;
}

static size_t removeVowels(char *text, size_t length) {
    size_t kept = 0;

    for (size_t i = 0; i < length; i++) {
        if (!isVowel(text[i]))
            text[kept++] = text[i];
    }
    return kept;
}

int64_t filter(uint64_t argc, char *argv[]) {
    char buffer[FILTER_BUFFER_SIZE];
    int64_t length;

    while ((length = readFromStdin(buffer, FILTER_BUFFER_SIZE)) > 0) {
        size_t kept = removeVowels(buffer, (size_t)length);
        if ((int64_t)writeToStdout(buffer, kept) < 0)
            return FILTER_FAILURE;
    }
    return FILTER_SUCCESS;
}
