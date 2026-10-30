#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include "libc/formatter.h"
#include "support/CuTest.h"
#include "userland/FormatterTest.h"

#define OUTPUT_CAPACITY 64
#define SHORT_CAPACITY 4
#define UNTOUCHED_VALUE '-'
#define PLAIN_TEXT "test_mm ERROR\n"
#define PLAIN_TEXT_LENGTH 14
#define PROCESS_ID 3
#define PROCESS_PRIORITY 2
#define LARGEST_UNSIGNED UINT64_MAX
#define LARGEST_UNSIGNED_TEXT "18446744073709551615"
#define LARGEST_UNSIGNED_LENGTH 20

void testPlainTextIsCopied(CuTest *const cuTest);
void testFormatsAPositiveInteger(CuTest *const cuTest);
void testFormatsANegativeInteger(CuTest *const cuTest);
void testFormatsZero(CuTest *const cuTest);
void testFormatsTheMinimumInteger(CuTest *const cuTest);
void testFormatsACharacter(CuTest *const cuTest);
void testFormatsAString(CuTest *const cuTest);
void testFormatsANullString(CuTest *const cuTest);
void testFormatsAPercentSign(CuTest *const cuTest);
void testUnknownSpecifierIsCopied(CuTest *const cuTest);
void testTrailingPercentIsCopied(CuTest *const cuTest);
void testFormatsSeveralConversions(CuTest *const cuTest);
void testOutputIsTruncatedToTheCapacity(CuTest *const cuTest);
void testZeroCapacityWritesNothing(CuTest *const cuTest);
void testFormatsTheLargestUnsignedDecimal(CuTest *const cuTest);
void testFormatsAnUnsignedZero(CuTest *const cuTest);
void testUnsignedDecimalIsTruncatedToTheCapacity(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test FormatterTests[] = {
	testPlainTextIsCopied,
	testFormatsAPositiveInteger,
	testFormatsANegativeInteger,
	testFormatsZero,
	testFormatsTheMinimumInteger,
	testFormatsACharacter,
	testFormatsAString,
	testFormatsANullString,
	testFormatsAPercentSign,
	testUnknownSpecifierIsCopied,
	testTrailingPercentIsCopied,
	testFormatsSeveralConversions,
	testOutputIsTruncatedToTheCapacity,
	testZeroCapacityWritesNothing,
	testFormatsTheLargestUnsignedDecimal,
	testFormatsAnUnsignedZero,
	testUnsignedDecimalIsTruncatedToTheCapacity};
static const size_t TestQuantity = sizeof(FormatterTests) / sizeof(FormatterTests[0]);

static inline void givenAnUntouchedOutput(void);

static void whenFormatting(size_t capacity, const char *format, ...);
static inline void whenFormattingAnUnsignedDecimal(size_t capacity, uint64_t value);

static inline void thenTheOutputIs(CuTest *const cuTest, const char *expected);
static inline void thenTheLengthIs(CuTest *const cuTest, size_t expected);
static inline void thenTheOutputIsUntouched(CuTest *const cuTest);

static char output[OUTPUT_CAPACITY];
static size_t length;

CuSuite *getFormatterTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, FormatterTests[i]);

	return suite;
}

void testPlainTextIsCopied(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, PLAIN_TEXT);

	thenTheOutputIs(cuTest, PLAIN_TEXT);
	thenTheLengthIs(cuTest, PLAIN_TEXT_LENGTH);
}

void testFormatsAPositiveInteger(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%d", 42);

	thenTheOutputIs(cuTest, "42");
}

void testFormatsANegativeInteger(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%d", -42);

	thenTheOutputIs(cuTest, "-42");
}

void testFormatsZero(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%d", 0);

	thenTheOutputIs(cuTest, "0");
}

void testFormatsTheMinimumInteger(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%d", INT_MIN);

	thenTheOutputIs(cuTest, "-2147483648");
}

void testFormatsACharacter(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "[%c]", 'k');

	thenTheOutputIs(cuTest, "[k]");
}

void testFormatsAString(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "<%s>", "shell");

	thenTheOutputIs(cuTest, "<shell>");
}

void testFormatsANullString(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%s", (char *) NULL);

	thenTheOutputIs(cuTest, "(null)");
}

void testFormatsAPercentSign(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "100%%");

	thenTheOutputIs(cuTest, "100%");
}

void testUnknownSpecifierIsCopied(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "%x");

	thenTheOutputIs(cuTest, "%x");
}

void testTrailingPercentIsCopied(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "50%");

	thenTheOutputIs(cuTest, "50%");
}

void testFormatsSeveralConversions(CuTest *const cuTest) {
	whenFormatting(OUTPUT_CAPACITY, "  PROCESS %d NEW PRIORITY: %d\n", PROCESS_ID, PROCESS_PRIORITY);

	thenTheOutputIs(cuTest, "  PROCESS 3 NEW PRIORITY: 2\n");
}

void testOutputIsTruncatedToTheCapacity(CuTest *const cuTest) {
	whenFormatting(SHORT_CAPACITY, "%s", "kernel");

	thenTheOutputIs(cuTest, "ker");
	thenTheLengthIs(cuTest, SHORT_CAPACITY - 1);
}

void testZeroCapacityWritesNothing(CuTest *const cuTest) {
	givenAnUntouchedOutput();

	whenFormatting(0, "%s", "kernel");

	thenTheOutputIsUntouched(cuTest);
	thenTheLengthIs(cuTest, 0);
}

void testFormatsTheLargestUnsignedDecimal(CuTest *const cuTest) {
	whenFormattingAnUnsignedDecimal(DECIMAL_TEXT_CAPACITY, LARGEST_UNSIGNED);

	thenTheOutputIs(cuTest, LARGEST_UNSIGNED_TEXT);
	thenTheLengthIs(cuTest, LARGEST_UNSIGNED_LENGTH);
}

void testFormatsAnUnsignedZero(CuTest *const cuTest) {
	whenFormattingAnUnsignedDecimal(OUTPUT_CAPACITY, 0);

	thenTheOutputIs(cuTest, "0");
	thenTheLengthIs(cuTest, 1);
}

void testUnsignedDecimalIsTruncatedToTheCapacity(CuTest *const cuTest) {
	whenFormattingAnUnsignedDecimal(SHORT_CAPACITY, LARGEST_UNSIGNED);

	thenTheOutputIs(cuTest, "184");
	thenTheLengthIs(cuTest, SHORT_CAPACITY - 1);
}

inline void givenAnUntouchedOutput(void) {
	for (size_t i = 0; i < OUTPUT_CAPACITY; i++)
		output[i] = UNTOUCHED_VALUE;
}

void whenFormatting(size_t capacity, const char *format, ...) {
	va_list arguments;

	va_start(arguments, format);
	length = formatToBuffer(output, capacity, format, arguments);
	va_end(arguments);
}

inline void whenFormattingAnUnsignedDecimal(size_t capacity, uint64_t value) {
	length = formatUnsignedDecimal(output, capacity, value);
}

inline void thenTheOutputIs(CuTest *const cuTest, const char *expected) {
	CuAssertStrEquals(cuTest, expected, output);
}

inline void thenTheLengthIs(CuTest *const cuTest, size_t expected) {
	CuAssertTrue(cuTest, length == expected);
}

inline void thenTheOutputIsUntouched(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, UNTOUCHED_VALUE, output[0]);
}
