#include <stddef.h>
#include <string.h>

#include "support/CuTest.h"
#include "userland/StringTest.h"

#define BUFFER_SIZE 16
#define FILLED_LENGTH 10
#define FILL_VALUE 'x'
#define UNTOUCHED_VALUE '-'

void testMemsetFillsTheGivenLength(CuTest *const cuTest);
void testMemsetDoesNotWriteBeyondTheLength(CuTest *const cuTest);
void testMemsetOfZeroLengthWritesNothing(CuTest *const cuTest);
void testMemsetReturnsTheDestination(CuTest *const cuTest);
void testStrcmpOfEqualStringsIsZero(CuTest *const cuTest);
void testStrcmpOfASmallerStringIsNegative(CuTest *const cuTest);
void testStrcmpOfABiggerStringIsPositive(CuTest *const cuTest);
void testStrcmpOfAPrefixIsNegative(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test StringTests[] = {
	testMemsetFillsTheGivenLength,
	testMemsetDoesNotWriteBeyondTheLength,
	testMemsetOfZeroLengthWritesNothing,
	testMemsetReturnsTheDestination,
	testStrcmpOfEqualStringsIsZero,
	testStrcmpOfASmallerStringIsNegative,
	testStrcmpOfABiggerStringIsPositive,
	testStrcmpOfAPrefixIsNegative};
static const size_t TestQuantity = sizeof(StringTests) / sizeof(StringTests[0]);

static inline void givenAnUntouchedBuffer(void);

static inline void whenMemsetFills(size_t length);

static inline void thenTheBufferHolds(CuTest *const cuTest, char value, size_t from, size_t to);
static inline void thenTheDestinationIsReturned(CuTest *const cuTest);

static char buffer[BUFFER_SIZE];
static void *returned;

CuSuite *getStringTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, StringTests[i]);

	return suite;
}

void testMemsetFillsTheGivenLength(CuTest *const cuTest) {
	givenAnUntouchedBuffer();

	whenMemsetFills(FILLED_LENGTH);

	thenTheBufferHolds(cuTest, FILL_VALUE, 0, FILLED_LENGTH);
}

void testMemsetDoesNotWriteBeyondTheLength(CuTest *const cuTest) {
	givenAnUntouchedBuffer();

	whenMemsetFills(FILLED_LENGTH);

	thenTheBufferHolds(cuTest, UNTOUCHED_VALUE, FILLED_LENGTH, BUFFER_SIZE);
}

void testMemsetOfZeroLengthWritesNothing(CuTest *const cuTest) {
	givenAnUntouchedBuffer();

	whenMemsetFills(0);

	thenTheBufferHolds(cuTest, UNTOUCHED_VALUE, 0, BUFFER_SIZE);
}

void testMemsetReturnsTheDestination(CuTest *const cuTest) {
	givenAnUntouchedBuffer();

	whenMemsetFills(FILLED_LENGTH);

	thenTheDestinationIsReturned(cuTest);
}

inline void givenAnUntouchedBuffer(void) {
	for (size_t i = 0; i < BUFFER_SIZE; i++)
		buffer[i] = UNTOUCHED_VALUE;
}

inline void whenMemsetFills(size_t filledLength) {
	returned = memset(buffer, FILL_VALUE, filledLength);
}

inline void thenTheBufferHolds(CuTest *const cuTest, char value, size_t from, size_t to) {
	for (size_t i = from; i < to; i++)
		CuAssertIntEquals(cuTest, value, buffer[i]);
}

inline void thenTheDestinationIsReturned(CuTest *const cuTest) {
	CuAssertPtrEquals(cuTest, buffer, returned);
}

void testStrcmpOfEqualStringsIsZero(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, 0, strcmp("shell", "shell"));
}

void testStrcmpOfASmallerStringIsNegative(CuTest *const cuTest) {
	CuAssertTrue(cuTest, strcmp("block", "kill") < 0);
}

void testStrcmpOfABiggerStringIsPositive(CuTest *const cuTest) {
	CuAssertTrue(cuTest, strcmp("nice", "kill") > 0);
}

void testStrcmpOfAPrefixIsNegative(CuTest *const cuTest) {
	CuAssertTrue(cuTest, strcmp("test", "test_mm") < 0);
}
