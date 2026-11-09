#include <stdbool.h>
#include <stdint.h>

#include "programs/mvarParticipants.h"
#include "syscalls/syscallWrappers.h"
#include "tests/test_util.h"

#define EMPTY_SLOT_SEMAPHORE "mvar_empty"
#define FULL_SLOT_SEMAPHORE "mvar_full"
#define EMPTY_SLOT_INITIAL_VALUE 1
#define FULL_SLOT_INITIAL_VALUE 0
#define SEMAPHORE_OPENED 0
#define MIN_WRITER_WAIT_ITERATIONS 100000000
#define MAX_WRITER_WAIT_ITERATIONS 101000000
#define MIN_READER_WAIT_ITERATIONS 0
#define MAX_READER_WAIT_ITERATIONS 20000000

typedef struct {
    const char *processName;
    uint32_t color;
} Reader;

static const Reader readers[MAX_READERS] = {
    {"mvar_reader_red", 0xFF3333},
    {"mvar_reader_green", 0x33FF33},
    {"mvar_reader_blue", 0x5577FF},
    {"mvar_reader_yellow", 0xFFFF33},
    {"mvar_reader_cyan", 0x33FFFF},
    {"mvar_reader_magenta", 0xFF33FF},
};

static char slot;

static bool openSlotSemaphores(void) {
    return openSemaphore(EMPTY_SLOT_SEMAPHORE, EMPTY_SLOT_INITIAL_VALUE) == SEMAPHORE_OPENED
        && openSemaphore(FULL_SLOT_SEMAPHORE, FULL_SLOT_INITIAL_VALUE) == SEMAPHORE_OPENED;
}

static void waitForARandomTime(uint32_t minIterations, uint32_t maxIterations) {
    bussy_wait(minIterations + GetUniform(maxIterations - minIterations));
}

static bool isAValidReaderIndex(char digit) {
    return digit >= READER_INDEX_BASE && digit - READER_INDEX_BASE < MAX_READERS;
}

static void printInColor(char value, uint32_t color) {
    setFontColor(color);
    putChar((unsigned char)value);
    setFontColor(DEFAULT_FONT_COLOR);
}

int64_t mvarWriter(uint64_t argc, char *argv[]) {
    if (argc != PARTICIPANT_ARGUMENT_COUNT || !openSlotSemaphores())
        return MVAR_ERROR;

    char value = argv[0][0];
    while (1) {
        waitForARandomTime(MIN_WRITER_WAIT_ITERATIONS, MAX_WRITER_WAIT_ITERATIONS);
        waitSemaphore(EMPTY_SLOT_SEMAPHORE);
        slot = value;
        postSemaphore(FULL_SLOT_SEMAPHORE);
    }
}

int64_t mvarReader(uint64_t argc, char *argv[]) {
    if (argc != PARTICIPANT_ARGUMENT_COUNT || !isAValidReaderIndex(argv[0][0]) || !openSlotSemaphores())
        return MVAR_ERROR;

    uint32_t color = readers[argv[0][0] - READER_INDEX_BASE].color;
    while (1) {
        waitForARandomTime(MIN_READER_WAIT_ITERATIONS, MAX_READER_WAIT_ITERATIONS);
        waitSemaphore(FULL_SLOT_SEMAPHORE);
        char value = slot;
        postSemaphore(EMPTY_SLOT_SEMAPHORE);
        printInColor(value, color);
    }
}

const char *mvarReaderName(size_t index) {
    return readers[index].processName;
}
