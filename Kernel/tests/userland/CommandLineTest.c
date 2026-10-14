#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "shell/commandLine.h"
#include "support/CuTest.h"
#include "userland/CommandLineTest.h"

#define LINE_CAPACITY 32
#define NO_COMMANDS 0
#define ONE_COMMAND 1
#define NO_ARGUMENTS 0

void testSeparatedMarkRunsInBackground(CuTest *const cuTest);
void testAttachedMarkRunsInBackground(CuTest *const cuTest);
void testMarkFollowedByBlanksRunsInBackground(CuTest *const cuTest);
void testMarkAttachedToTheLastArgumentRunsInBackground(CuTest *const cuTest);
void testLineWithoutMarkRunsInForeground(CuTest *const cuTest);
void testTrailingBlanksDoNotAddArguments(CuTest *const cuTest);
void testMarkInTheMiddleIsKeptAsAnArgument(CuTest *const cuTest);
void testEmptyLineHasNoCommands(CuTest *const cuTest);
void testLineOfBlanksHasNoCommands(CuTest *const cuTest);
void testLoneMarkHasNoCommands(CuTest *const cuTest);
void testFirstWordIsTheCommandName(CuTest *const cuTest);
void testLeadingBlanksAreSkipped(CuTest *const cuTest);
void testBlanksBetweenArgumentsAreCollapsed(CuTest *const cuTest);
void testArgumentsBeyondTheCapacityAreDropped(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test CommandLineTests[] = {
	testSeparatedMarkRunsInBackground,
	testAttachedMarkRunsInBackground,
	testMarkFollowedByBlanksRunsInBackground,
	testMarkAttachedToTheLastArgumentRunsInBackground,
	testLineWithoutMarkRunsInForeground,
	testTrailingBlanksDoNotAddArguments,
	testMarkInTheMiddleIsKeptAsAnArgument,
	testEmptyLineHasNoCommands,
	testLineOfBlanksHasNoCommands,
	testLoneMarkHasNoCommands,
	testFirstWordIsTheCommandName,
	testLeadingBlanksAreSkipped,
	testBlanksBetweenArgumentsAreCollapsed,
	testArgumentsBeyondTheCapacityAreDropped};
static const size_t TestQuantity = sizeof(CommandLineTests) / sizeof(CommandLineTests[0]);

static char line[LINE_CAPACITY];
static CommandLine parsed;

static inline void givenTheLine(const char *typed);

static inline void whenTheLineIsParsed(void);

static inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground);

static inline void thenThereAreNoCommands(CuTest *const cuTest);

static inline void thenTheOnlyCommandIs(CuTest *const cuTest, const char *expectedName, int expectedArgc, const char *const expectedArgv[]);

CuSuite *getCommandLineTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, CommandLineTests[i]);

	return suite;
}

void testSeparatedMarkRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop 10 &");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenTheOnlyCommandIs(cuTest, "loop", 1, (const char *const[]){"10"});
}

void testAttachedMarkRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop&");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenTheOnlyCommandIs(cuTest, "loop", NO_ARGUMENTS, NULL);
}

void testMarkFollowedByBlanksRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop & \t ");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenTheOnlyCommandIs(cuTest, "loop", NO_ARGUMENTS, NULL);
}

void testMarkAttachedToTheLastArgumentRunsInBackground(CuTest *const cuTest) {
	givenTheLine("loop 10&");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenTheOnlyCommandIs(cuTest, "loop", 1, (const char *const[]){"10"});
}

void testLineWithoutMarkRunsInForeground(CuTest *const cuTest) {
	givenTheLine("loop 10");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenTheOnlyCommandIs(cuTest, "loop", 1, (const char *const[]){"10"});
}

void testTrailingBlanksDoNotAddArguments(CuTest *const cuTest) {
	givenTheLine("loop  ");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenTheOnlyCommandIs(cuTest, "loop", NO_ARGUMENTS, NULL);
}

void testMarkInTheMiddleIsKeptAsAnArgument(CuTest *const cuTest) {
	givenTheLine("echo & done");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenTheOnlyCommandIs(cuTest, "echo", 2, (const char *const[]){"&", "done"});
}

void testEmptyLineHasNoCommands(CuTest *const cuTest) {
	givenTheLine("");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenThereAreNoCommands(cuTest);
}

void testLineOfBlanksHasNoCommands(CuTest *const cuTest) {
	givenTheLine("  \t  ");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenThereAreNoCommands(cuTest);
}

void testLoneMarkHasNoCommands(CuTest *const cuTest) {
	givenTheLine("&");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenThereAreNoCommands(cuTest);
}

void testFirstWordIsTheCommandName(CuTest *const cuTest) {
	givenTheLine("nice 3 2");

	whenTheLineIsParsed();

	thenTheOnlyCommandIs(cuTest, "nice", 2, (const char *const[]){"3", "2"});
}

void testLeadingBlanksAreSkipped(CuTest *const cuTest) {
	givenTheLine(" \t ps");

	whenTheLineIsParsed();

	thenTheOnlyCommandIs(cuTest, "ps", NO_ARGUMENTS, NULL);
}

void testBlanksBetweenArgumentsAreCollapsed(CuTest *const cuTest) {
	givenTheLine("nice  3\t\t2");

	whenTheLineIsParsed();

	thenTheOnlyCommandIs(cuTest, "nice", 2, (const char *const[]){"3", "2"});
}

void testArgumentsBeyondTheCapacityAreDropped(CuTest *const cuTest) {
	givenTheLine("echo 1 2 3 4 5 6 7 8 9");

	whenTheLineIsParsed();

	thenTheOnlyCommandIs(cuTest, "echo", MAX_ARGUMENTS, (const char *const[]){"1", "2", "3", "4", "5", "6", "7", "8"});
}

inline void givenTheLine(const char *typed) {
	size_t length = strlen(typed);
	for (size_t i = 0; i <= length; i++)
		line[i] = typed[i];
}

inline void whenTheLineIsParsed(void) {
	parseCommandLine(line, &parsed);
}

inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground) {
	CuAssertTrue(cuTest, parsed.inBackground == expectedInBackground);
}

inline void thenThereAreNoCommands(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, NO_COMMANDS, parsed.commandCount);
}

inline void thenTheOnlyCommandIs(CuTest *const cuTest, const char *expectedName, int expectedArgc, const char *const expectedArgv[]) {
	const Command *command = &parsed.commands[0];

	CuAssertIntEquals(cuTest, ONE_COMMAND, parsed.commandCount);
	CuAssertStrEquals(cuTest, expectedName, command->name);
	CuAssertIntEquals(cuTest, expectedArgc, command->argc);
	for (int i = 0; i < expectedArgc; i++)
		CuAssertStrEquals(cuTest, expectedArgv[i], command->argv[i]);
}
