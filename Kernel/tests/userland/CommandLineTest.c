#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "shell/commandLine.h"
#include "support/CuTest.h"
#include "userland/CommandLineTest.h"

#define LINE_CAPACITY 32

void testSeparatedMarkRunsInBackground(CuTest *const cuTest);
void testAttachedMarkRunsInBackground(CuTest *const cuTest);
void testMarkFollowedByBlanksRunsInBackground(CuTest *const cuTest);
void testLineWithoutMarkRunsInForeground(CuTest *const cuTest);
void testLineWithoutMarkLosesItsTrailingBlanks(CuTest *const cuTest);
void testMarkInTheMiddleIsKeptAsAnArgument(CuTest *const cuTest);
void testEmptyLineRunsInForeground(CuTest *const cuTest);
void testLoneMarkLeavesAnEmptyLine(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test CommandLineTests[] = {
	testSeparatedMarkRunsInBackground,
	testAttachedMarkRunsInBackground,
	testMarkFollowedByBlanksRunsInBackground,
	testLineWithoutMarkRunsInForeground,
	testLineWithoutMarkLosesItsTrailingBlanks,
	testMarkInTheMiddleIsKeptAsAnArgument,
	testEmptyLineRunsInForeground,
	testLoneMarkLeavesAnEmptyLine};
static const size_t TestQuantity = sizeof(CommandLineTests) / sizeof(CommandLineTests[0]);

static char line[LINE_CAPACITY];
static bool inBackground;

static inline void givenTheLine(const char *typed);

static inline void whenTheBackgroundMarkIsTaken(void);

static inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground, const char *expectedLine);

CuSuite *getCommandLineTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, CommandLineTests[i]);

	return suite;
}

void testSeparatedMarkRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop 10 &");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, true, "loop 10");
}

void testAttachedMarkRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop&");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, true, "loop");
}

void testMarkFollowedByBlanksRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop & \t ");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, true, "loop");
}

void testLineWithoutMarkRunsInForeground(CuTest *const cuTest) {
	givenTheLine("loop 10");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, false, "loop 10");
}

void testLineWithoutMarkLosesItsTrailingBlanks(CuTest *const cuTest) {
	givenTheLine("loop  ");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, false, "loop");
}

void testMarkInTheMiddleIsKeptAsAnArgument(CuTest *const cuTest) {
	givenTheLine("echo & done");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, false, "echo & done");
}

void testEmptyLineRunsInForeground(CuTest *const cuTest) {
	givenTheLine("");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, false, "");
}

void testLoneMarkLeavesAnEmptyLine(CuTest *const cuTest) {
	givenTheLine("&");

	whenTheBackgroundMarkIsTaken();

	thenItRuns(cuTest, true, "");
}

inline void givenTheLine(const char *typed) {
	size_t length = strlen(typed);
	for (size_t i = 0; i <= length; i++)
		line[i] = typed[i];
}

inline void whenTheBackgroundMarkIsTaken(void) {
	inBackground = takeBackgroundMark(line);
}

inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground, const char *expectedLine) {
	CuAssertTrue(cuTest, inBackground == expectedInBackground);
	CuAssertStrEquals(cuTest, expectedLine, line);
}
