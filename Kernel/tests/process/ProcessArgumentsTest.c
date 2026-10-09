#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "memory/memoryManager.h"
#include "process/processArguments.h"
#include "process/ProcessArgumentsTest.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define ARGUMENTS_QUANTITY 3
#define ARGUMENT_CAPACITY 16
#define FIRST_ARGUMENT "test_mm"
#define SECOND_ARGUMENT "1024"
#define EMPTY_ARGUMENT ""
#define OVERWRITTEN_CHAR 'X'
#define SMALL_MANAGED_MEMORY_SIZE 256
#define HUGE_ARGUMENT_LENGTH 1024
#define HUGE_ARGUMENT_CHAR 'a'
#define NO_ARGUMENTS 0
#define ONE_ARGUMENT 1
#define TWO_ARGUMENTS 2

void testCopyHasTheSameStrings(CuTest *const cuTest);
void testCopyDoesNotShareMemoryWithTheOriginal(CuTest *const cuTest);
void testCopyEndsWithNull(CuTest *const cuTest);
void testEmptyArgumentIsCopied(CuTest *const cuTest);
void testCopyOfNoArgumentsIsOnlyTheTerminator(CuTest *const cuTest);
void testMissingArgvFails(CuTest *const cuTest);
void testMissingArgumentFailsWithoutUsingMemory(CuTest *const cuTest);
void testCopyFailsWithoutMemoryAndUsesNone(CuTest *const cuTest);
void testReleasingTheCopyFreesAllItsMemory(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessArgumentsTests[] = {
	testCopyHasTheSameStrings,
	testCopyDoesNotShareMemoryWithTheOriginal,
	testCopyEndsWithNull,
	testEmptyArgumentIsCopied,
	testCopyOfNoArgumentsIsOnlyTheTerminator,
	testMissingArgvFails,
	testMissingArgumentFailsWithoutUsingMemory,
	testCopyFailsWithoutMemoryAndUsesNone,
	testReleasingTheCopyFreesAllItsMemory};
static const size_t TestQuantity = sizeof(ProcessArgumentsTests) / sizeof(ProcessArgumentsTests[0]);

static MemoryManagerADT memoryManager;
static char originalStrings[ARGUMENTS_QUANTITY][ARGUMENT_CAPACITY];
static char *original[ARGUMENTS_QUANTITY];
static char hugeArgument[HUGE_ARGUMENT_LENGTH + 1];
static char **copy;

static inline void givenAMemoryManager(CuTest *const cuTest);
static inline void givenASmallMemoryManager(CuTest *const cuTest);
static inline void givenTwoArguments(void);
static inline void givenAnEmptyArgument(void);
static inline void givenAMissingSecondArgument(void);
static inline void givenAHugeArgument(void);

static inline void whenTheArgumentsAreCopied(uint64_t argc);
static inline void whenTheOriginalIsOverwritten(void);
static inline void whenTheCopyIsReleased(void);

static inline void thenTheCopyHasTheTwoArguments(CuTest *const cuTest);
static inline void thenNoCopyIsReturned(CuTest *const cuTest);
static inline void thenNoMemoryIsUsed(CuTest *const cuTest);

CuSuite *getProcessArgumentsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessArgumentsTests[i]);

	return suite;
}

void testCopyHasTheSameStrings(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTwoArguments();

	whenTheArgumentsAreCopied(TWO_ARGUMENTS);

	thenTheCopyHasTheTwoArguments(cuTest);
}

void testCopyDoesNotShareMemoryWithTheOriginal(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTwoArguments();

	whenTheArgumentsAreCopied(TWO_ARGUMENTS);
	whenTheOriginalIsOverwritten();

	thenTheCopyHasTheTwoArguments(cuTest);
	CuAssertTrue(cuTest, copy[0] != original[0]);
	CuAssertTrue(cuTest, copy[1] != original[1]);
}

void testCopyEndsWithNull(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTwoArguments();

	whenTheArgumentsAreCopied(TWO_ARGUMENTS);

	CuAssertPtrNotNull(cuTest, copy);
	CuAssertPtrEquals(cuTest, NULL, copy[TWO_ARGUMENTS]);
}

void testEmptyArgumentIsCopied(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAnEmptyArgument();

	whenTheArgumentsAreCopied(ONE_ARGUMENT);

	CuAssertPtrNotNull(cuTest, copy);
	CuAssertStrEquals(cuTest, EMPTY_ARGUMENT, copy[0]);
	CuAssertPtrEquals(cuTest, NULL, copy[ONE_ARGUMENT]);
}

void testCopyOfNoArgumentsIsOnlyTheTerminator(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);

	copy = copyArguments(memoryManager, NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, copy);
	CuAssertPtrEquals(cuTest, NULL, copy[0]);
}

void testMissingArgvFails(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);

	copy = copyArguments(memoryManager, ONE_ARGUMENT, NULL);

	thenNoCopyIsReturned(cuTest);
	thenNoMemoryIsUsed(cuTest);
}

void testMissingArgumentFailsWithoutUsingMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMissingSecondArgument();

	whenTheArgumentsAreCopied(TWO_ARGUMENTS);

	thenNoCopyIsReturned(cuTest);
	thenNoMemoryIsUsed(cuTest);
}

void testCopyFailsWithoutMemoryAndUsesNone(CuTest *const cuTest) {
	givenASmallMemoryManager(cuTest);
	givenAHugeArgument();

	whenTheArgumentsAreCopied(ONE_ARGUMENT);

	thenNoCopyIsReturned(cuTest);
	thenNoMemoryIsUsed(cuTest);
}

void testReleasingTheCopyFreesAllItsMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTwoArguments();
	whenTheArgumentsAreCopied(TWO_ARGUMENTS);

	whenTheCopyIsReleased();

	thenNoMemoryIsUsed(cuTest);
}

inline void givenAMemoryManager(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
}

inline void givenASmallMemoryManager(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, SMALL_MANAGED_MEMORY_SIZE);
}

inline void givenTwoArguments(void) {
	strcpy(originalStrings[0], FIRST_ARGUMENT);
	strcpy(originalStrings[1], SECOND_ARGUMENT);
	original[0] = originalStrings[0];
	original[1] = originalStrings[1];
	original[2] = NULL;
}

inline void givenAnEmptyArgument(void) {
	strcpy(originalStrings[0], EMPTY_ARGUMENT);
	original[0] = originalStrings[0];
	original[1] = NULL;
}

inline void givenAMissingSecondArgument(void) {
	givenTwoArguments();
	original[1] = NULL;
}

inline void givenAHugeArgument(void) {
	memset(hugeArgument, HUGE_ARGUMENT_CHAR, HUGE_ARGUMENT_LENGTH);
	hugeArgument[HUGE_ARGUMENT_LENGTH] = '\0';
	original[0] = hugeArgument;
	original[1] = NULL;
}

inline void whenTheArgumentsAreCopied(uint64_t argc) {
	copy = copyArguments(memoryManager, argc, original);
}

inline void whenTheOriginalIsOverwritten(void) {
	memset(originalStrings, OVERWRITTEN_CHAR, sizeof(originalStrings));
}

inline void whenTheCopyIsReleased(void) {
	releaseArguments(memoryManager, copy);
}

inline void thenTheCopyHasTheTwoArguments(CuTest *const cuTest) {
	CuAssertPtrNotNull(cuTest, copy);
	CuAssertStrEquals(cuTest, FIRST_ARGUMENT, copy[0]);
	CuAssertStrEquals(cuTest, SECOND_ARGUMENT, copy[1]);
}

inline void thenNoCopyIsReturned(CuTest *const cuTest) {
	CuAssertPtrEquals(cuTest, NULL, copy);
}

inline void thenNoMemoryIsUsed(CuTest *const cuTest) {
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}
