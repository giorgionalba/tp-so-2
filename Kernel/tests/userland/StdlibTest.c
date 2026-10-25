#include <stddef.h>
#include <stdint.h>

#include "libc/stdlib.h"
#include "support/CuTest.h"
#include "userland/StdlibTest.h"

#define DECIMAL_TEXT "4096"
#define DECIMAL_VALUE 4096
#define TEXT_WITH_LEADING_BLANKS " \t 17"
#define VALUE_AFTER_THE_BLANKS 17
#define TEXT_WITH_TRAILING_LETTERS "12ab"
#define VALUE_BEFORE_THE_LETTERS 12
#define TEXT_WITH_INNER_BLANK "3 4"
#define VALUE_BEFORE_THE_BLANK 3
#define TEXT_WITHOUT_DIGITS "abc"
#define EMPTY_TEXT ""
#define NEGATIVE_TEXT "-5"
#define LARGEST_UINT64_TEXT "18446744073709551615"
#define NO_VALUE 0

void testStrToUint64ParsesADecimalNumber(CuTest *const cuTest);
void testStrToUint64SkipsLeadingSpacesAndTabs(CuTest *const cuTest);
void testStrToUint64StopsAtTheFirstNonDigit(CuTest *const cuTest);
void testStrToUint64StopsAtABlankAfterTheDigits(CuTest *const cuTest);
void testStrToUint64OfATextWithoutDigitsIsZero(CuTest *const cuTest);
void testStrToUint64OfAnEmptyTextIsZero(CuTest *const cuTest);
void testStrToUint64DoesNotAcceptASign(CuTest *const cuTest);
void testStrToUint64ParsesTheLargestUint64(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test StdlibTests[] = {
	testStrToUint64ParsesADecimalNumber,
	testStrToUint64SkipsLeadingSpacesAndTabs,
	testStrToUint64StopsAtTheFirstNonDigit,
	testStrToUint64StopsAtABlankAfterTheDigits,
	testStrToUint64OfATextWithoutDigitsIsZero,
	testStrToUint64OfAnEmptyTextIsZero,
	testStrToUint64DoesNotAcceptASign,
	testStrToUint64ParsesTheLargestUint64};
static const size_t TestQuantity = sizeof(StdlibTests) / sizeof(StdlibTests[0]);

static inline void givenTheText(const char *text);

static inline void whenItIsParsed(void);

static inline void thenTheValueIs(CuTest *const cuTest, uint64_t expected);

static const char *text;
static uint64_t parsed;

CuSuite *getStdlibTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, StdlibTests[i]);

	return suite;
}

void testStrToUint64ParsesADecimalNumber(CuTest *const cuTest) {
	givenTheText(DECIMAL_TEXT);

	whenItIsParsed();

	thenTheValueIs(cuTest, DECIMAL_VALUE);
}

void testStrToUint64SkipsLeadingSpacesAndTabs(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_LEADING_BLANKS);

	whenItIsParsed();

	thenTheValueIs(cuTest, VALUE_AFTER_THE_BLANKS);
}

void testStrToUint64StopsAtTheFirstNonDigit(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_TRAILING_LETTERS);

	whenItIsParsed();

	thenTheValueIs(cuTest, VALUE_BEFORE_THE_LETTERS);
}

void testStrToUint64StopsAtABlankAfterTheDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_INNER_BLANK);

	whenItIsParsed();

	thenTheValueIs(cuTest, VALUE_BEFORE_THE_BLANK);
}

void testStrToUint64OfATextWithoutDigitsIsZero(CuTest *const cuTest) {
	givenTheText(TEXT_WITHOUT_DIGITS);

	whenItIsParsed();

	thenTheValueIs(cuTest, NO_VALUE);
}

void testStrToUint64OfAnEmptyTextIsZero(CuTest *const cuTest) {
	givenTheText(EMPTY_TEXT);

	whenItIsParsed();

	thenTheValueIs(cuTest, NO_VALUE);
}

void testStrToUint64DoesNotAcceptASign(CuTest *const cuTest) {
	givenTheText(NEGATIVE_TEXT);

	whenItIsParsed();

	thenTheValueIs(cuTest, NO_VALUE);
}

void testStrToUint64ParsesTheLargestUint64(CuTest *const cuTest) {
	givenTheText(LARGEST_UINT64_TEXT);

	whenItIsParsed();

	thenTheValueIs(cuTest, UINT64_MAX);
}

inline void givenTheText(const char *newText) {
	text = newText;
}

inline void whenItIsParsed(void) {
	parsed = strToUint64(text);
}

inline void thenTheValueIs(CuTest *const cuTest, uint64_t expected) {
	CuAssertTrue(cuTest, parsed == expected);
}
