#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "programs/mvar.h"
#include "programs/mvarParticipants.h"
#include "syscalls/syscallWrappers.h"
#include "tests/test_util.h"

#define ARGUMENT_COUNT 2
#define WRITERS_ARGUMENT 0
#define READERS_ARGUMENT 1
#define PARTICIPANT_ARGUMENT_COUNT 1
#define FIRST_WRITER_LETTER 'A'
#define WRITER_NAME "mvar_writer_X"
#define RUN_IN_FOREGROUND false
#define MVAR_SUCCESS 0
#define MVAR_ERROR -1
#define STRINGIFY_VALUE(value) #value
#define STRINGIFY(value) STRINGIFY_VALUE(value)
#define USAGE_MESSAGE "mvar: usage: mvar <writers 1-" STRINGIFY(MAX_WRITERS) "> <readers 1-" STRINGIFY(MAX_READERS) ">\n"
#define CREATION_ERROR_MESSAGE "mvar: could not create the processes\n"

typedef int64_t (*Spawner)(size_t index);

static bool isBetweenOneAnd(int64_t value, int64_t maximum) {
    return value > 0 && value <= maximum;
}

static int64_t spawnWriter(size_t index) {
    char letter = (char)(FIRST_WRITER_LETTER + index);
    char identity[] = {letter, '\0'};
    char *argv[] = {identity};
    char name[] = WRITER_NAME;

    name[strlen(name) - 1] = letter;
    return createProcess(name, mvarWriter, PARTICIPANT_ARGUMENT_COUNT, argv, RUN_IN_FOREGROUND);
}

static int64_t spawnReader(size_t index) {
    char identity[] = {(char)(READER_INDEX_BASE + index), '\0'};
    char *argv[] = {identity};

    return createProcess(mvarReaderName(index), mvarReader, PARTICIPANT_ARGUMENT_COUNT, argv, RUN_IN_FOREGROUND);
}

static bool spawnMany(Spawner spawn, int64_t count) {
    for (int64_t index = 0; index < count; index++) {
        if (spawn((size_t)index) < 0)
            return false;
    }
    return true;
}

int64_t mvar(uint64_t argc, char *argv[]) {
    if (argc != ARGUMENT_COUNT) {
        printError(USAGE_MESSAGE);
        return MVAR_ERROR;
    }

    int64_t writers = satoi(argv[WRITERS_ARGUMENT]);
    int64_t readers = satoi(argv[READERS_ARGUMENT]);
    if (!isBetweenOneAnd(writers, MAX_WRITERS) || !isBetweenOneAnd(readers, MAX_READERS)) {
        printError(USAGE_MESSAGE);
        return MVAR_ERROR;
    }

    if (!spawnMany(spawnWriter, writers) || !spawnMany(spawnReader, readers)) {
        printError(CREATION_ERROR_MESSAGE);
        return MVAR_ERROR;
    }
    return MVAR_SUCCESS;
}
