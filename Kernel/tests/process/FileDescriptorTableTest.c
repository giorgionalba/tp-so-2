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
	testTablesAreIndependent};
static const size_t TestQuantity = sizeof(FileDescriptorTableTests) / sizeof(FileDescriptorTableTests[0]);

static FileDescriptorTable table;

static inline void givenAnInitializedTable(void);
static inline void givenATableWithLeftovers(void);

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

inline void givenAnInitializedTable(void) {
	fileDescriptorTable_init(&table);
}

inline void givenATableWithLeftovers(void) {
	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		table.targets[fd] = IO_SCREEN;
}
