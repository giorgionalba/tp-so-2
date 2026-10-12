#include <stddef.h>
#include <stdint.h>

#include "process/FileDescriptorTableTest.h"
#include "process/fileDescriptorTable.h"
#include "support/CuTest.h"

#define FIRST_NON_STANDARD_DESCRIPTOR (STDERR + 1)
#define DESCRIPTOR_FAR_OUTSIDE_THE_TABLE 1000

void testStdinStartsOnTheKeyboard(CuTest *const cuTest);
void testStdoutStartsOnTheScreen(CuTest *const cuTest);
void testStderrStartsOnTheScreen(CuTest *const cuTest);
void testNonStandardDescriptorsStartClosed(CuTest *const cuTest);
void testADescriptorRightAfterTheTableIsClosed(CuTest *const cuTest);
void testADescriptorFarOutsideTheTableIsClosed(CuTest *const cuTest);
void testInitRestoresTheStandardDescriptors(CuTest *const cuTest);
void testInitClosesWhatWasLeftInTheOtherDescriptors(CuTest *const cuTest);
void testTablesAreIndependent(CuTest *const cuTest);
void testADescriptorSetToTheReadEndPointsToTheReadEnd(CuTest *const cuTest);
void testADescriptorSetToTheWriteEndPointsToTheWriteEnd(CuTest *const cuTest);
void testADescriptorSetToAPipeKeepsThePipe(CuTest *const cuTest);
void testSettingAPipeLeavesTheOtherDescriptorsUntouched(CuTest *const cuTest);
void testSettingAPipeReplacesThePreviousOne(CuTest *const cuTest);
void testSettingAPipeOutsideTheTableFails(CuTest *const cuTest);
void testTheKeyboardDescriptorHasNoPipe(CuTest *const cuTest);
void testAClosedDescriptorHasNoPipe(CuTest *const cuTest);
void testADescriptorOutsideTheTableHasNoPipe(CuTest *const cuTest);
void testAClosedPipeDescriptorIsClosed(CuTest *const cuTest);
void testAClosedPipeDescriptorHasNoPipe(CuTest *const cuTest);
void testClosingADescriptorLeavesTheOtherDescriptorsUntouched(CuTest *const cuTest);
void testClosingADescriptorOutsideTheTableChangesNothing(CuTest *const cuTest);
void testInitForgetsThePipesThatWereLeft(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test FileDescriptorTableTests[] = {
	testStdinStartsOnTheKeyboard,
	testStdoutStartsOnTheScreen,
	testStderrStartsOnTheScreen,
	testNonStandardDescriptorsStartClosed,
	testADescriptorRightAfterTheTableIsClosed,
	testADescriptorFarOutsideTheTableIsClosed,
	testInitRestoresTheStandardDescriptors,
	testInitClosesWhatWasLeftInTheOtherDescriptors,
	testTablesAreIndependent,
	testADescriptorSetToTheReadEndPointsToTheReadEnd,
	testADescriptorSetToTheWriteEndPointsToTheWriteEnd,
	testADescriptorSetToAPipeKeepsThePipe,
	testSettingAPipeLeavesTheOtherDescriptorsUntouched,
	testSettingAPipeReplacesThePreviousOne,
	testSettingAPipeOutsideTheTableFails,
	testTheKeyboardDescriptorHasNoPipe,
	testAClosedDescriptorHasNoPipe,
	testADescriptorOutsideTheTableHasNoPipe,
	testAClosedPipeDescriptorIsClosed,
	testAClosedPipeDescriptorHasNoPipe,
	testClosingADescriptorLeavesTheOtherDescriptorsUntouched,
	testClosingADescriptorOutsideTheTableChangesNothing,
	testInitForgetsThePipesThatWereLeft};
static const size_t TestQuantity = sizeof(FileDescriptorTableTests) / sizeof(FileDescriptorTableTests[0]);

static FileDescriptorTable table;
static char somePipeStorage;
static char anotherPipeStorage;
static const PipeADT SomePipe = (PipeADT) &somePipeStorage;
static const PipeADT AnotherPipe = (PipeADT) &anotherPipeStorage;

static inline void givenAnInitializedTable(void);
static inline void givenATableWithLeftovers(void);
static inline void givenADescriptorSetToAPipe(uint64_t fd, PipeADT pipe, PipeEnd end);

CuSuite *getFileDescriptorTableTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, FileDescriptorTableTests[i]);

	return suite;
}

void testStdinStartsOnTheKeyboard(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_KEYBOARD);
}

void testStdoutStartsOnTheScreen(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDOUT) == IO_SCREEN);
}

void testStderrStartsOnTheScreen(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDERR) == IO_SCREEN);
}

void testNonStandardDescriptorsStartClosed(CuTest *const cuTest) {
	givenAnInitializedTable();

	for (uint64_t fd = FIRST_NON_STANDARD_DESCRIPTOR; fd < MAX_FILE_DESCRIPTORS; fd++)
		CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, fd) == IO_CLOSED);
}

void testADescriptorRightAfterTheTableIsClosed(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, MAX_FILE_DESCRIPTORS) == IO_CLOSED);
}

void testADescriptorFarOutsideTheTableIsClosed(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, DESCRIPTOR_FAR_OUTSIDE_THE_TABLE) == IO_CLOSED);
}

void testInitRestoresTheStandardDescriptors(CuTest *const cuTest) {
	givenATableWithLeftovers();

	fileDescriptorTable_init(&table);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_KEYBOARD);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDOUT) == IO_SCREEN);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDERR) == IO_SCREEN);
}

void testInitClosesWhatWasLeftInTheOtherDescriptors(CuTest *const cuTest) {
	givenATableWithLeftovers();

	fileDescriptorTable_init(&table);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, FIRST_NON_STANDARD_DESCRIPTOR) == IO_CLOSED);
}

void testTablesAreIndependent(CuTest *const cuTest) {
	FileDescriptorTable other;
	givenAnInitializedTable();
	fileDescriptorTable_init(&other);

	other.targets[STDIN] = IO_CLOSED;

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_KEYBOARD);
}

void testADescriptorSetToTheReadEndPointsToTheReadEnd(CuTest *const cuTest) {
	givenAnInitializedTable();

	bool wasSet = fileDescriptorTable_setPipe(&table, STDIN, SomePipe, PIPE_READ_END);

	CuAssertTrue(cuTest, wasSet);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_PIPE_READ_END);
}

void testADescriptorSetToTheWriteEndPointsToTheWriteEnd(CuTest *const cuTest) {
	givenAnInitializedTable();

	bool wasSet = fileDescriptorTable_setPipe(&table, STDOUT, SomePipe, PIPE_WRITE_END);

	CuAssertTrue(cuTest, wasSet);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDOUT) == IO_PIPE_WRITE_END);
}

void testADescriptorSetToAPipeKeepsThePipe(CuTest *const cuTest) {
	givenAnInitializedTable();

	fileDescriptorTable_setPipe(&table, FIRST_NON_STANDARD_DESCRIPTOR, SomePipe, PIPE_READ_END);

	CuAssertPtrEquals(cuTest, SomePipe, fileDescriptorTable_pipeOf(&table, FIRST_NON_STANDARD_DESCRIPTOR));
}

void testSettingAPipeLeavesTheOtherDescriptorsUntouched(CuTest *const cuTest) {
	givenAnInitializedTable();

	fileDescriptorTable_setPipe(&table, STDOUT, SomePipe, PIPE_WRITE_END);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_KEYBOARD);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDERR) == IO_SCREEN);
	CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, STDERR));
}

void testSettingAPipeReplacesThePreviousOne(CuTest *const cuTest) {
	givenAnInitializedTable();
	givenADescriptorSetToAPipe(STDIN, SomePipe, PIPE_READ_END);

	fileDescriptorTable_setPipe(&table, STDIN, AnotherPipe, PIPE_WRITE_END);

	CuAssertPtrEquals(cuTest, AnotherPipe, fileDescriptorTable_pipeOf(&table, STDIN));
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_PIPE_WRITE_END);
}

void testSettingAPipeOutsideTheTableFails(CuTest *const cuTest) {
	givenAnInitializedTable();

	bool wasSet = fileDescriptorTable_setPipe(&table, MAX_FILE_DESCRIPTORS, SomePipe, PIPE_READ_END);

	CuAssertTrue(cuTest, !wasSet);
}

void testTheKeyboardDescriptorHasNoPipe(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, STDIN));
}

void testAClosedDescriptorHasNoPipe(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, FIRST_NON_STANDARD_DESCRIPTOR));
}

void testADescriptorOutsideTheTableHasNoPipe(CuTest *const cuTest) {
	givenAnInitializedTable();

	CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, DESCRIPTOR_FAR_OUTSIDE_THE_TABLE));
}

void testAClosedPipeDescriptorIsClosed(CuTest *const cuTest) {
	givenAnInitializedTable();
	givenADescriptorSetToAPipe(STDIN, SomePipe, PIPE_READ_END);

	fileDescriptorTable_close(&table, STDIN);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_CLOSED);
}

void testAClosedPipeDescriptorHasNoPipe(CuTest *const cuTest) {
	givenAnInitializedTable();
	givenADescriptorSetToAPipe(STDIN, SomePipe, PIPE_READ_END);

	fileDescriptorTable_close(&table, STDIN);

	CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, STDIN));
}

void testClosingADescriptorLeavesTheOtherDescriptorsUntouched(CuTest *const cuTest) {
	givenAnInitializedTable();
	givenADescriptorSetToAPipe(STDOUT, SomePipe, PIPE_WRITE_END);

	fileDescriptorTable_close(&table, STDIN);

	CuAssertPtrEquals(cuTest, SomePipe, fileDescriptorTable_pipeOf(&table, STDOUT));
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDOUT) == IO_PIPE_WRITE_END);
}

void testClosingADescriptorOutsideTheTableChangesNothing(CuTest *const cuTest) {
	givenAnInitializedTable();

	fileDescriptorTable_close(&table, MAX_FILE_DESCRIPTORS);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDIN) == IO_KEYBOARD);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDOUT) == IO_SCREEN);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&table, STDERR) == IO_SCREEN);
}

void testInitForgetsThePipesThatWereLeft(CuTest *const cuTest) {
	givenATableWithLeftovers();

	fileDescriptorTable_init(&table);

	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		CuAssertPtrEquals(cuTest, NULL, fileDescriptorTable_pipeOf(&table, fd));
}

inline void givenAnInitializedTable(void) {
	fileDescriptorTable_init(&table);
}

inline void givenATableWithLeftovers(void) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++) {
		table.targets[fd] = IO_SCREEN;
		table.pipes[fd] = SomePipe;
	}
}

inline void givenADescriptorSetToAPipe(uint64_t fd, PipeADT pipe, PipeEnd end) {
	fileDescriptorTable_setPipe(&table, fd, pipe, end);
}
