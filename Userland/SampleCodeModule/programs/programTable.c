#include <stddef.h>
#include <string.h>

#include "programs/cat.h"
#include "programs/filter.h"
#include "programs/loop.h"
#include "programs/mvar.h"
#include "programs/pipePrograms.h"
#include "programs/processPrograms.h"
#include "programs/programTable.h"
#include "programs/testPrograms.h"
#include "programs/utilityPrograms.h"
#include "programs/wc.h"

typedef struct {
    const char *name;
    ProcessMain main;
} Program;

static const Program programs[] = {
    {"help", helpProgram},
    {"clear", clearProgram},
    {"echo", echoProgram},
    {"mem", memProgram},
    {"ps", psProgram},
    {"kill", killProgram},
    {"nice", niceProgram},
    {"block", blockProgram},
    {"test_mm", (ProcessMain) test_mm},
    {"test_proc", (ProcessMain) test_processes},
    {"test_prio", (ProcessMain) test_prio},
    {"test_sync", (ProcessMain) test_sync},
    {"my_process_inc", (ProcessMain) my_process_inc},
    {"zero_to_max", (ProcessMain) zero_to_max},
    {"endless_loop", (ProcessMain) endless_loop},
    {"loop", loop},
    {"cat", cat},
    {"red", red},
    {"wc", wc},
    {"filter", filter},
    {"mvar", mvar},
    {"pread", preadProgram},
    {"pwrite", pwriteProgram},
};

#define PROGRAM_COUNT (sizeof(programs) / sizeof(programs[0]))

ProcessMain findProgram(const char *name) {
    for (size_t i = 0; i < PROGRAM_COUNT; i++) {
        if (strcmp(programs[i].name, name) == 0)
            return programs[i].main;
    }
    return NULL;
}
