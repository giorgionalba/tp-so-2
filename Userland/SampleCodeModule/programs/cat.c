#include "programs/cat.h"
#include "syscalls/syscallWrappers.h"

#define CAT_BUFFER_SIZE 128
#define CAT_SUCCESS 0
#define CAT_FAILURE (-1)

int64_t cat(uint64_t argc, char *argv[]) {
    char buffer[CAT_BUFFER_SIZE];
    int64_t length;

    while ((length = readFromStdin(buffer, CAT_BUFFER_SIZE)) > 0) {
        if ((int64_t)writeToStdout(buffer, (size_t)length) < 0)
            return CAT_FAILURE;
    }
    return CAT_SUCCESS;
}

static int64_t writeToStdoutInRed(const char *buffer, size_t length) {
    setFontColor(RED_FONT_COLOR);
    int64_t written = (int64_t)writeToStdout(buffer, length);
    setFontColor(DEFAULT_FONT_COLOR);
    return written;
}

int64_t red(uint64_t argc, char *argv[]) {
    char buffer[CAT_BUFFER_SIZE];
    int64_t length;

    while ((length = readFromStdin(buffer, CAT_BUFFER_SIZE)) > 0) {
        if (writeToStdoutInRed(buffer, (size_t)length) < 0)
            return CAT_FAILURE;
    }
    return CAT_SUCCESS;
}
