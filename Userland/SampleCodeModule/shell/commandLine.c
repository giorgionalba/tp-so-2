#include <stddef.h>
#include <string.h>

#include "shell/commandLine.h"

#define BACKGROUND_MARK '&'
#define MAX_WORDS (MAX_ARGUMENTS + 1)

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

static bool takeBackgroundMark(char *line) {
    size_t length = trimTrailingBlanks(line);
    bool inBackground = length > 0 && line[length - 1] == BACKGROUND_MARK;
    if (inBackground) {
        line[length - 1] = '\0';
        trimTrailingBlanks(line);
    }
    return inBackground;
}

static char *skipBlanks(char *text) {
    while (isBlank(*text))
        text++;
    return text;
}

static char *skipWord(char *text) {
    while (*text != '\0' && !isBlank(*text))
        text++;
    return text;
}

static int splitWords(char *line, char *words[], int capacity) {
    int count = 0;

    line = skipBlanks(line);
    while (count < capacity && *line != '\0') {
        words[count++] = line;
        line = skipWord(line);
        if (*line != '\0')
            *line++ = '\0';
        line = skipBlanks(line);
    }
    return count;
}

static void fillCommand(Command *command, char *words[], int wordCount) {
    command->name = words[0];
    command->argc = wordCount - 1;
    for (int i = 0; i < command->argc; i++)
        command->argv[i] = words[i + 1];
}

void parseCommandLine(char *line, CommandLine *parsed) {
    char *words[MAX_WORDS];

    parsed->inBackground = takeBackgroundMark(line);
    int wordCount = splitWords(line, words, MAX_WORDS);
    parsed->commandCount = 0;
    if (wordCount == 0)
        return;

    fillCommand(&parsed->commands[0], words, wordCount);
    parsed->commandCount = 1;
}
