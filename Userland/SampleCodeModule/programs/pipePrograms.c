#include <stdbool.h>

#include "libc/stdio.h"
#include "programs/pipePrograms.h"
#include "programs/programStatus.h"
#include "syscalls/syscallWrappers.h"

#define PIPE_PROGRAM_BUFFER_SIZE 128
#define NAME_ARGUMENT 0
#define NAME_ARGUMENTS 1

static int64_t reportFailure(const char *message) {
    printError(message);
    return PROGRAM_FAILURE;
}

static bool hasTheName(uint64_t argc, const char *usage) {
    if (argc >= NAME_ARGUMENTS)
        return true;

    printError(usage);
    return false;
}

int64_t preadProgram(uint64_t argc, char *argv[]) {
    if (!hasTheName(argc, "pread: usage: pread <name>\n"))
        return PROGRAM_FAILURE;

    int64_t descriptor = openPipe(argv[NAME_ARGUMENT], PIPE_MODE_READ);
    if (descriptor < 0)
        return reportFailure("pread: could not open the pipe\n");

    char buffer[PIPE_PROGRAM_BUFFER_SIZE];
    int64_t length;
    while ((length = readFromDescriptor(descriptor, buffer, PIPE_PROGRAM_BUFFER_SIZE)) > 0)
        writeToStdout(buffer, (size_t) length);

    closeDescriptor(descriptor);
    return PROGRAM_SUCCESS;
}

int64_t pwriteProgram(uint64_t argc, char *argv[]) {
    if (!hasTheName(argc, "pwrite: usage: pwrite <name>\n"))
        return PROGRAM_FAILURE;

    int64_t descriptor = openPipe(argv[NAME_ARGUMENT], PIPE_MODE_WRITE);
    if (descriptor < 0)
        return reportFailure("pwrite: could not open the pipe\n");

    char buffer[PIPE_PROGRAM_BUFFER_SIZE];
    int64_t length;
    while ((length = readFromStdin(buffer, PIPE_PROGRAM_BUFFER_SIZE)) > 0)
        writeToDescriptor(descriptor, buffer, (size_t) length);

    closeDescriptor(descriptor);
    return PROGRAM_SUCCESS;
}
