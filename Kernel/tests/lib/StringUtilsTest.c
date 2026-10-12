#include <stddef.h>
#include <string.h>

#include "lib/stringUtils.h"
#include "lib/StringUtilsTest.h"
#include "support/CuTest.h"

#define DESTINATION_CAPACITY 16
#define UNTOUCHED_CHAR '#'
#define SHORT_STRING "shell"
#define SHORT_STRING_LENGTH 5
#define LONG_STRING "endless_loop_process"
#define TRUNCATED_LONG_STRING "endless_loop_pr"
#define EMPTY_STRING ""
#define SAME_LENGTH_AS_SHORT_STRING "shall"
#define PREFIX_OF_SHORT_STRING "she"
#define ONLY_THE_TERMINATOR 1

void testLengthOfAnEmptyStringIsZero(CuTest *const cuTest);
void testLengthCountsTheCharactersBeforeTheTerminator(CuTest *const cuTest);
void testCopyOfAStringThatFits(CuTest *const cuTest);
void testCopyOfALongStringIsTruncatedAndTerminated(CuTest *const cuTest);
void testCopyWithRoomOnlyForTheTerminatorGivesAnEmptyString(CuTest *const cuTest);
void testCopyWithNoCapacityWritesNothing(CuTest *const cuTest);
void testEqualStringsAreEqual(CuTest *const cuTest);
void testTwoEmptyStringsAreEqual(CuTest *const cuTest);
void testStringsThatDifferInACharacterAreNotEqual(CuTest *const cuTest);
void testAStringIsNotEqualToItsPrefix(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test StringUtilsTests[] = {
	testLengthOfAnEmptyStringIsZero,
	testLengthCountsTheCharactersBeforeTheTerminator,
	testCopyOfAStringThatFits,
	testCopyOfALongStringIsTruncatedAndTerminated,
	testCopyWithRoomOnlyForTheTerminatorGivesAnEmptyString,
	testCopyWithNoCapacityWritesNothing,
	testEqualStringsAreEqual,
	testTwoEmptyStringsAreEqual,
	testStringsThatDifferInACharacterAreNotEqual,
	testAStringIsNotEqualToItsPrefix};
static const size_t TestQuantity = sizeof(StringUtilsTests) / sizeof(StringUtilsTests[0]);

static char destination[DESTINATION_CAPACITY];

static inline void givenAnUntouchedDestination(void);

static inline void whenCopiedWithCapacity(const char *source, size_t capacity);

static inline void thenTheDestinationIs(CuTest *const cuTest, const char *expected);

CuSuite *getStringUtilsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, StringUtilsTests[i]);

	return suite;
}

void testLengthOfAnEmptyStringIsZero(CuTest *const cuTest) {
	CuAssertTrue(cuTest, stringLength(EMPTY_STRING) == 0);
}

void testLengthCountsTheCharactersBeforeTheTerminator(CuTest *const cuTest) {
	CuAssertTrue(cuTest, stringLength(SHORT_STRING) == SHORT_STRING_LENGTH);
}

void testCopyOfAStringThatFits(CuTest *const cuTest) {
	givenAnUntouchedDestination();

	whenCopiedWithCapacity(SHORT_STRING, DESTINATION_CAPACITY);

	thenTheDestinationIs(cuTest, SHORT_STRING);
}

void testCopyOfALongStringIsTruncatedAndTerminated(CuTest *const cuTest) {
	givenAnUntouchedDestination();

	whenCopiedWithCapacity(LONG_STRING, DESTINATION_CAPACITY);

	thenTheDestinationIs(cuTest, TRUNCATED_LONG_STRING);
}

void testCopyWithRoomOnlyForTheTerminatorGivesAnEmptyString(CuTest *const cuTest) {
	givenAnUntouchedDestination();

	whenCopiedWithCapacity(SHORT_STRING, ONLY_THE_TERMINATOR);

	thenTheDestinationIs(cuTest, EMPTY_STRING);
}

void testCopyWithNoCapacityWritesNothing(CuTest *const cuTest) {
	givenAnUntouchedDestination();

	whenCopiedWithCapacity(SHORT_STRING, 0);

	for (size_t i = 0; i < DESTINATION_CAPACITY; i++)
		CuAssertIntEquals(cuTest, UNTOUCHED_CHAR, destination[i]);
}

inline void givenAnUntouchedDestination(void) {
	memset(destination, UNTOUCHED_CHAR, DESTINATION_CAPACITY);
}

inline void whenCopiedWithCapacity(const char *source, size_t capacity) {
	copyString(destination, source, capacity);
}

inline void thenTheDestinationIs(CuTest *const cuTest, const char *expected) {
	CuAssertStrEquals(cuTest, expected, destination);
}

void testEqualStringsAreEqual(CuTest *const cuTest) {
	CuAssertTrue(cuTest, stringsAreEqual(SHORT_STRING, SHORT_STRING));
}

void testTwoEmptyStringsAreEqual(CuTest *const cuTest) {
	CuAssertTrue(cuTest, stringsAreEqual(EMPTY_STRING, EMPTY_STRING));
}

void testStringsThatDifferInACharacterAreNotEqual(CuTest *const cuTest) {
	CuAssertTrue(cuTest, !stringsAreEqual(SHORT_STRING, SAME_LENGTH_AS_SHORT_STRING));
}

void testAStringIsNotEqualToItsPrefix(CuTest *const cuTest) {
	CuAssertTrue(cuTest, !stringsAreEqual(SHORT_STRING, PREFIX_OF_SHORT_STRING));
	CuAssertTrue(cuTest, !stringsAreEqual(PREFIX_OF_SHORT_STRING, SHORT_STRING));
}
