#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "programs/cat.h"
#include "support/CuTest.h"
#include "syscalls/syscallWrappers.h"
#include "userland/RedTest.h"

#define STDIN_CAPACITY 256
#define STDOUT_CAPACITY 256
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

static char stdinText[STDIN_CAPACITY];
static size_t stdinLength;
static size_t stdinPosition;
static size_t bytesPerRead;

static char stdoutText[STDOUT_CAPACITY];
static size_t stdoutLength;
static bool writesFail;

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

int64_t readFromStdin(char *buffer, size_t length) {
	size_t available = stdinLength - stdinPosition;
	size_t count = available < length ? available : length;

	if (bytesPerRead != 0 && count > bytesPerRead)
		count = bytesPerRead;
	memcpy(buffer, stdinText + stdinPosition, count);
	stdinPosition += count;
	return (int64_t) count;
}

uint64_t writeToStdout(const char *buffer, size_t length) {
	if (writesFail)
		return (uint64_t) -1;

	memcpy(stdoutText + stdoutLength, buffer, length);
	stdoutLength += length;
	return length;
}

void setFontColor(uint32_t color) {
	colors[colorChanges] = color;
	stdoutLengthWhenColorChanged[colorChanges] = stdoutLength;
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
	memset(stdinText, 0, sizeof(stdinText));
	memset(stdoutText, 0, sizeof(stdoutText));
	stdinLength = strlen(text);
	memcpy(stdinText, text, stdinLength);
	stdinPosition = 0;
	bytesPerRead = 0;
	stdoutLength = 0;
	writesFail = false;
	colorChanges = NO_COLOR_CHANGES;
}

inline void givenTheInputIsReadInChunksOfThreeBytes(void) {
	bytesPerRead = BYTES_PER_READ;
}

inline void givenTheScreenRejectsWrites(void) {
	writesFail = true;
}

inline void whenRedRuns(void) {
	status = red(0, NULL);
}

inline void thenTheScreenShows(CuTest *const cuTest, const char *expected) {
	CuAssertStrEquals(cuTest, expected, stdoutText);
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
