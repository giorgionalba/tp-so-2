#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "shell/commandLine.h"
#include "support/CuTest.h"
#include "userland/CommandLineTest.h"

#define LINE_CAPACITY 32
#define NO_COMMANDS 0
#define ONE_COMMAND 1
#define TWO_COMMANDS 2
#define FIRST_COMMAND 0
#define SECOND_COMMAND 1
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
void testPipeSeparatesTwoCommands(CuTest *const cuTest);
void testPipeWithoutBlanksSeparatesTwoCommands(CuTest *const cuTest);
void testMarkAtTheEndRunsThePipelineInBackground(CuTest *const cuTest);
void testMissingCommandBeforeThePipeIsRejected(CuTest *const cuTest);
void testMissingCommandAfterThePipeIsRejected(CuTest *const cuTest);
void testDoublePipeIsRejected(CuTest *const cuTest);
void testLonePipeIsRejected(CuTest *const cuTest);
void testThreeCommandsAreTooMany(CuTest *const cuTest);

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
	testArgumentsBeyondTheCapacityAreDropped,
	testPipeSeparatesTwoCommands,
	testPipeWithoutBlanksSeparatesTwoCommands,
	testMarkAtTheEndRunsThePipelineInBackground,
	testMissingCommandBeforeThePipeIsRejected,
	testMissingCommandAfterThePipeIsRejected,
	testDoublePipeIsRejected,
	testLonePipeIsRejected,
	testThreeCommandsAreTooMany};
static const size_t TestQuantity = sizeof(CommandLineTests) / sizeof(CommandLineTests[0]);

static char line[LINE_CAPACITY];
static CommandLine parsed;
static CommandLineStatus status;

static inline void givenTheLine(const char *typed);

static inline void whenTheLineIsParsed(void);

static inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground);

static inline void thenThereAreNoCommands(CuTest *const cuTest);

static inline void thenTheOnlyCommandIs(CuTest *const cuTest, const char *expectedName, int expectedArgc, const char *const expectedArgv[]);

static inline void thenThereAreTwoCommands(CuTest *const cuTest);

static inline void thenTheCommandAtIs(CuTest *const cuTest, int index, const char *expectedName, int expectedArgc, const char *const expectedArgv[]);

static inline void thenItIsRejectedBecause(CuTest *const cuTest, CommandLineStatus expectedStatus);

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

void testPipeSeparatesTwoCommands(CuTest *const cuTest) {
	givenTheLine("loop 10 | filter");

	whenTheLineIsParsed();

	thenItRuns(cuTest, false);
	thenThereAreTwoCommands(cuTest);
	thenTheCommandAtIs(cuTest, FIRST_COMMAND, "loop", 1, (const char *const[]){"10"});
	thenTheCommandAtIs(cuTest, SECOND_COMMAND, "filter", NO_ARGUMENTS, NULL);
}

void testPipeWithoutBlanksSeparatesTwoCommands(CuTest *const cuTest) {
	givenTheLine("cat|wc");

	whenTheLineIsParsed();

	thenThereAreTwoCommands(cuTest);
	thenTheCommandAtIs(cuTest, FIRST_COMMAND, "cat", NO_ARGUMENTS, NULL);
	thenTheCommandAtIs(cuTest, SECOND_COMMAND, "wc", NO_ARGUMENTS, NULL);
}

void testMarkAtTheEndRunsThePipelineInBackground(CuTest *const cuTest) {
	givenTheLine("loop 10 | filter &");

	whenTheLineIsParsed();

	thenItRuns(cuTest, true);
	thenThereAreTwoCommands(cuTest);
	thenTheCommandAtIs(cuTest, FIRST_COMMAND, "loop", 1, (const char *const[]){"10"});
	thenTheCommandAtIs(cuTest, SECOND_COMMAND, "filter", NO_ARGUMENTS, NULL);
}

void testMissingCommandBeforeThePipeIsRejected(CuTest *const cuTest) {
	givenTheLine(" | wc");

	whenTheLineIsParsed();

	thenItIsRejectedBecause(cuTest, COMMAND_LINE_EMPTY_COMMAND);
}

void testMissingCommandAfterThePipeIsRejected(CuTest *const cuTest) {
	givenTheLine("cat | ");

	whenTheLineIsParsed();

	thenItIsRejectedBecause(cuTest, COMMAND_LINE_EMPTY_COMMAND);
}

void testDoublePipeIsRejected(CuTest *const cuTest) {
	givenTheLine("cat || wc");

	whenTheLineIsParsed();

	thenItIsRejectedBecause(cuTest, COMMAND_LINE_EMPTY_COMMAND);
}

void testLonePipeIsRejected(CuTest *const cuTest) {
	givenTheLine("|");

	whenTheLineIsParsed();

	thenItIsRejectedBecause(cuTest, COMMAND_LINE_EMPTY_COMMAND);
}

void testThreeCommandsAreTooMany(CuTest *const cuTest) {
	givenTheLine("cat | filter | wc");

	whenTheLineIsParsed();

	thenItIsRejectedBecause(cuTest, COMMAND_LINE_TOO_MANY_COMMANDS);
}

inline void givenTheLine(const char *typed) {
	size_t length = strlen(typed);
	for (size_t i = 0; i <= length; i++)
		line[i] = typed[i];
}

inline void whenTheLineIsParsed(void) {
	status = parseCommandLine(line, &parsed);
}

inline void thenItRuns(CuTest *const cuTest, bool expectedInBackground) {
	CuAssertTrue(cuTest, parsed.inBackground == expectedInBackground);
}

inline void thenThereAreNoCommands(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, COMMAND_LINE_OK, status);
	CuAssertIntEquals(cuTest, NO_COMMANDS, parsed.commandCount);
}

inline void thenTheOnlyCommandIs(CuTest *const cuTest, const char *expectedName, int expectedArgc, const char *const expectedArgv[]) {
	CuAssertIntEquals(cuTest, COMMAND_LINE_OK, status);
	CuAssertIntEquals(cuTest, ONE_COMMAND, parsed.commandCount);
	thenTheCommandAtIs(cuTest, FIRST_COMMAND, expectedName, expectedArgc, expectedArgv);
}

inline void thenThereAreTwoCommands(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, COMMAND_LINE_OK, status);
	CuAssertIntEquals(cuTest, TWO_COMMANDS, parsed.commandCount);
}

inline void thenTheCommandAtIs(CuTest *const cuTest, int index, const char *expectedName, int expectedArgc, const char *const expectedArgv[]) {
	const Command *command = &parsed.commands[index];

	CuAssertStrEquals(cuTest, expectedName, command->name);
	CuAssertIntEquals(cuTest, expectedArgc, command->argc);
	for (int i = 0; i < expectedArgc; i++)
		CuAssertStrEquals(cuTest, expectedArgv[i], command->argv[i]);
}

inline void thenItIsRejectedBecause(CuTest *const cuTest, CommandLineStatus expectedStatus) {
	CuAssertIntEquals(cuTest, expectedStatus, status);
}
