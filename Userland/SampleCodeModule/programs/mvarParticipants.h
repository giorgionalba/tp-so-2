#ifndef MVAR_PARTICIPANTS_H
#define MVAR_PARTICIPANTS_H

#include <stddef.h>
#include <stdint.h>

#define MAX_WRITERS 26
#define MAX_READERS 6
#define READER_INDEX_BASE '0'
#define PARTICIPANT_ARGUMENT_COUNT 1
#define MVAR_ERROR -1

int64_t mvarWriter(uint64_t argc, char *argv[]);
int64_t mvarReader(uint64_t argc, char *argv[]);
const char *mvarReaderName(size_t index);

#endif
