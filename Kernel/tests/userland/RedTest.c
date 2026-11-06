#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "programs/cat.h"
#include "support/CuTest.h"
#include "support/UserlandSyscallsFake.h"
#include "syscalls/syscallWrappers.h"
#include "userland/RedTest.h"

#define MAX_COLOR_CHANGES 4
#define NO_COLOR_CHANGES 0
#define ONE_COLOR_CHANGE 1
#define FIRST_COLOR_CHANGE 0
#define RED_SUCCESS 0
#define RED_FAILURE (-1)
#define BYTES_PER_READ 3

void testRedPrintsTheTextItReads(CuTest *const cuTest);
void testRedPaintsRedBeforeWritingTheFirstByte(CuTest *const cuTest);
void testRedPaintsRedEvenWithoutInput(CuTest *const cuTest);
void testRedPaintsRedOnlyOnceWhenReadingInSeveralChunks(CuTest *const cuTest);
void testRedFailsWhenItCannotWrite(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test RedTests[] = {
	testRedPrintsTheTextItReads,
	testRedPaintsRedBeforeWritingTheFirstByte,
	testRedPaintsRedEvenWithoutInput,
	testRedPaintsRedOnlyOnceWhenReadingInSeveralChunks,
	testRedFailsWhenItCannotWrite};
static const size_t TestQuantity = sizeof(RedTests) / sizeof(RedTests[0]);

static uint32_t colors[MAX_COLOR_CHANGES];
static size_t stdoutLengthWhenColorChanged[MAX_COLOR_CHANGES];
static size_t colorChanges;

static int64_t status;

static inline void givenTheInput(const char *text);

static inline void givenTheInputIsReadInChunksOfThreeBytes(void);

static inline void givenTheScreenRejectsWrites(void);

static inline void whenRedRuns(void);

static inline void thenTheScreenShows(CuTest *const cuTest, const char *expected);

static inline void thenTheColorChangedOnlyTo(CuTest *const cuTest, uint32_t expectedColor);

static inline void thenTheColorWasSetBeforeAnyOutput(CuTest *const cuTest);

static inline void thenRedFinishedWith(CuTest *const cuTest, int64_t expectedStatus);

void setFontColor(uint32_t color) {
	colors[colorChanges] = color;
	stdoutLengthWhenColorChanged[colorChanges] = strlen(userlandFakeStdout());
	colorChanges++;
}

CuSuite *getRedTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, RedTests[i]);

	return suite;
}

void testRedPrintsTheTextItReads(CuTest *const cuTest) {
	givenTheInput("hola mundo\n");

	whenRedRuns();

	thenRedFinishedWith(cuTest, RED_SUCCESS);
	thenTheScreenShows(cuTest, "hola mundo\n");
}

void testRedPaintsRedBeforeWritingTheFirstByte(CuTest *const cuTest) {
	givenTheInput("hola\n");

	whenRedRuns();

	thenTheColorChangedOnlyTo(cuTest, RED_FONT_COLOR);
	thenTheColorWasSetBeforeAnyOutput(cuTest);
}

void testRedPaintsRedEvenWithoutInput(CuTest *const cuTest) {
	givenTheInput("");

	whenRedRuns();

	thenRedFinishedWith(cuTest, RED_SUCCESS);
	thenTheColorChangedOnlyTo(cuTest, RED_FONT_COLOR);
	thenTheScreenShows(cuTest, "");
}

void testRedPaintsRedOnlyOnceWhenReadingInSeveralChunks(CuTest *const cuTest) {
	givenTheInput("linea uno\nlinea dos\n");
	givenTheInputIsReadInChunksOfThreeBytes();

	whenRedRuns();

	thenTheColorChangedOnlyTo(cuTest, RED_FONT_COLOR);
	thenTheScreenShows(cuTest, "linea uno\nlinea dos\n");
}

void testRedFailsWhenItCannotWrite(CuTest *const cuTest) {
	givenTheInput("hola\n");
	givenTheScreenRejectsWrites();

	whenRedRuns();

	thenRedFinishedWith(cuTest, RED_FAILURE);
}

inline void givenTheInput(const char *text) {
	userlandFakeReset();
	userlandFakeSetTheStdin(text);
	colorChanges = NO_COLOR_CHANGES;
}

inline void givenTheInputIsReadInChunksOfThreeBytes(void) {
	userlandFakeSetTheStdinChunkSize(BYTES_PER_READ);
}

inline void givenTheScreenRejectsWrites(void) {
	userlandFakeMakeStdoutFail();
}

inline void whenRedRuns(void) {
	status = red(0, NULL);
}

inline void thenTheScreenShows(CuTest *const cuTest, const char *expected) {
	CuAssertStrEquals(cuTest, expected, userlandFakeStdout());
}

inline void thenTheColorChangedOnlyTo(CuTest *const cuTest, uint32_t expectedColor) {
	CuAssertIntEquals(cuTest, ONE_COLOR_CHANGE, (int) colorChanges);
	CuAssertTrue(cuTest, colors[FIRST_COLOR_CHANGE] == expectedColor);
}

inline void thenTheColorWasSetBeforeAnyOutput(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, 0, (int) stdoutLengthWhenColorChanged[FIRST_COLOR_CHANGE]);
}

inline void thenRedFinishedWith(CuTest *const cuTest, int64_t expectedStatus) {
	CuAssertIntEquals(cuTest, (int) expectedStatus, (int) status);
}
