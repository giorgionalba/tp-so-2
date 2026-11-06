#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "programs/utilityPrograms.h"
#include "support/CuTest.h"
#include "support/UserlandSyscallsFake.h"
#include "userland/UtilityProgramsTest.h"

#define PROGRAM_SUCCESS 0
#define PROGRAM_FAILURE (-1)
#define NO_ARGUMENTS 0
#define TWO_ARGUMENTS 2

void testHelpListsEveryCommand(CuTest *const cuTest);
void testHelpListsTheProvidedTestsInTheirOwnSection(CuTest *const cuTest);
void testHelpListsTheSpecialCharactersAfterTheProvidedTests(CuTest *const cuTest);
void testClearClearsTheScreen(CuTest *const cuTest);
void testEchoPrintsItsArgumentsSeparatedBySpaces(CuTest *const cuTest);
void testEchoWithoutArgumentsPrintsAnEmptyLine(CuTest *const cuTest);
void testMemPrintsTheTotalUsedAndFreeMemory(CuTest *const cuTest);
void testMemFailsWhenTheStatusCannotBeRead(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test UtilityProgramsTests[] = {
	testHelpListsEveryCommand,
	testHelpListsTheProvidedTestsInTheirOwnSection,
	testHelpListsTheSpecialCharactersAfterTheProvidedTests,
	testClearClearsTheScreen,
	testEchoPrintsItsArgumentsSeparatedBySpaces,
	testEchoWithoutArgumentsPrintsAnEmptyLine,
	testMemPrintsTheTotalUsedAndFreeMemory,
	testMemFailsWhenTheStatusCannotBeRead};
static const size_t TestQuantity = sizeof(UtilityProgramsTests) / sizeof(UtilityProgramsTests[0]);

static const char *const commandNames[] = {
	"help", "clear", "echo", "mem", "ps", "kill", "nice", "block", "loop", "cat", "red", "wc", "filter", "mvar",
	"pread", "pwrite"};
static const size_t CommandQuantity = sizeof(commandNames) / sizeof(commandNames[0]);

static int64_t status;

static inline void whenHelpRuns(void);

static inline const char *positionInTheOutputOf(const char *text);

CuSuite *getUtilityProgramsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, UtilityProgramsTests[i]);

	return suite;
}

void testHelpListsEveryCommand(CuTest *const cuTest) {
	whenHelpRuns();

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	for (size_t i = 0; i < CommandQuantity; i++)
		CuAssertPtrNotNull(cuTest, positionInTheOutputOf(commandNames[i]));
}

void testHelpListsTheProvidedTestsInTheirOwnSection(CuTest *const cuTest) {
	whenHelpRuns();

	const char *section = positionInTheOutputOf("Provided tests:\n");
	CuAssertPtrNotNull(cuTest, section);
	CuAssertTrue(cuTest, positionInTheOutputOf("test_mm") > section);
	CuAssertTrue(cuTest, positionInTheOutputOf("test_sync") > section);
}

void testHelpListsTheSpecialCharactersAfterTheProvidedTests(CuTest *const cuTest) {
	whenHelpRuns();

	const char *section = positionInTheOutputOf("Special characters:\n");
	CuAssertPtrNotNull(cuTest, section);
	CuAssertTrue(cuTest, section > positionInTheOutputOf("test_sync"));
	CuAssertTrue(cuTest, positionInTheOutputOf("&         -") > section);
	CuAssertTrue(cuTest, positionInTheOutputOf("|         -") > section);
}

void testClearClearsTheScreen(CuTest *const cuTest) {
	userlandFakeReset();

	status = clearProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertTrue(cuTest, userlandFakeScreenWasCleared());
}

void testEchoPrintsItsArgumentsSeparatedBySpaces(CuTest *const cuTest) {
	userlandFakeReset();
	char first[] = "hola";
	char second[] = "mundo";
	char *arguments[] = {first, second};

	status = echoProgram(TWO_ARGUMENTS, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertStrEquals(cuTest, "hola mundo\n", userlandFakeStdout());
}

void testEchoWithoutArgumentsPrintsAnEmptyLine(CuTest *const cuTest) {
	userlandFakeReset();

	status = echoProgram(NO_ARGUMENTS, NULL);

	CuAssertStrEquals(cuTest, "\n", userlandFakeStdout());
}

void testMemPrintsTheTotalUsedAndFreeMemory(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeSetTheMemoryStatus((MemoryInfo) {.total = 100, .used = 40, .free = 60});

	status = memProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertStrEquals(cuTest, "Total: 100 bytes\nUsed:  40 bytes\nFree:  60 bytes\n", userlandFakeStdout());
}

void testMemFailsWhenTheStatusCannotBeRead(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeMakeTheMemoryStatusUnreadable();

	status = memProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "", userlandFakeStdout());
	CuAssertStrEquals(cuTest, "mem: could not read the memory status\n", userlandFakeStderr());
}

inline void whenHelpRuns(void) {
	userlandFakeReset();
	status = helpProgram(NO_ARGUMENTS, NULL);
}

inline const char *positionInTheOutputOf(const char *text) {
	return strstr(userlandFakeStdout(), text);
}
