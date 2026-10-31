#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "libc/stdlib.h"
#include "support/CuTest.h"
#include "userland/StdlibTest.h"

#define DECIMAL_TEXT "4096"
#define DECIMAL_VALUE 4096
#define ZERO_TEXT "0"
#define ZERO_VALUE 0
#define LARGEST_UINT64_TEXT "18446744073709551615"
#define LARGER_THAN_UINT64_TEXT "18446744073709551616"
#define MUCH_LARGER_THAN_UINT64_TEXT "99999999999999999999"
#define EMPTY_TEXT ""
#define TEXT_WITHOUT_DIGITS "abc"
#define TEXT_WITH_TRAILING_LETTERS "12ab"
#define TEXT_WITH_LEADING_LETTERS "ab12"
#define TEXT_WITH_LEADING_BLANK " 17"
#define TEXT_WITH_INNER_BLANK "3 4"
#define NEGATIVE_TEXT "-5"
#define POSITIVE_TEXT "+5"
#define UNTOUCHED_VALUE 777

void testParseUint64AcceptsADecimalNumber(CuTest *const cuTest);
void testParseUint64AcceptsZero(CuTest *const cuTest);
void testParseUint64AcceptsTheLargestUint64(CuTest *const cuTest);
void testParseUint64RejectsANumberLargerThanUint64(CuTest *const cuTest);
void testParseUint64RejectsANumberMuchLargerThanUint64(CuTest *const cuTest);
void testParseUint64RejectsAnEmptyText(CuTest *const cuTest);
void testParseUint64RejectsATextWithoutDigits(CuTest *const cuTest);
void testParseUint64RejectsLettersAfterTheDigits(CuTest *const cuTest);
void testParseUint64RejectsLettersBeforeTheDigits(CuTest *const cuTest);
void testParseUint64RejectsABlankBeforeTheDigits(CuTest *const cuTest);
void testParseUint64RejectsABlankBetweenTheDigits(CuTest *const cuTest);
void testParseUint64RejectsANegativeSign(CuTest *const cuTest);
void testParseUint64RejectsAPositiveSign(CuTest *const cuTest);
void testParseUint64DoesNotChangeTheValueWhenItRejects(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test StdlibTests[] = {
	testParseUint64AcceptsADecimalNumber,
	testParseUint64AcceptsZero,
	testParseUint64AcceptsTheLargestUint64,
	testParseUint64RejectsANumberLargerThanUint64,
	testParseUint64RejectsANumberMuchLargerThanUint64,
	testParseUint64RejectsAnEmptyText,
	testParseUint64RejectsATextWithoutDigits,
	testParseUint64RejectsLettersAfterTheDigits,
	testParseUint64RejectsLettersBeforeTheDigits,
	testParseUint64RejectsABlankBeforeTheDigits,
	testParseUint64RejectsABlankBetweenTheDigits,
	testParseUint64RejectsANegativeSign,
	testParseUint64RejectsAPositiveSign,
	testParseUint64DoesNotChangeTheValueWhenItRejects};
static const size_t TestQuantity = sizeof(StdlibTests) / sizeof(StdlibTests[0]);

static inline void givenTheText(const char *text);

static inline void whenItIsParsed(void);

static inline void thenItIsAccepted(CuTest *const cuTest, uint64_t expected);
static inline void thenItIsRejected(CuTest *const cuTest);
static inline void thenTheValueWasNotChanged(CuTest *const cuTest);

static const char *text;
static uint64_t parsed;
static bool accepted;

CuSuite *getStdlibTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, StdlibTests[i]);

	return suite;
}

void testParseUint64AcceptsADecimalNumber(CuTest *const cuTest) {
	givenTheText(DECIMAL_TEXT);

	whenItIsParsed();

	thenItIsAccepted(cuTest, DECIMAL_VALUE);
}

void testParseUint64AcceptsZero(CuTest *const cuTest) {
	givenTheText(ZERO_TEXT);

	whenItIsParsed();

	thenItIsAccepted(cuTest, ZERO_VALUE);
}

void testParseUint64AcceptsTheLargestUint64(CuTest *const cuTest) {
	givenTheText(LARGEST_UINT64_TEXT);

	whenItIsParsed();

	thenItIsAccepted(cuTest, UINT64_MAX);
}

void testParseUint64RejectsANumberLargerThanUint64(CuTest *const cuTest) {
	givenTheText(LARGER_THAN_UINT64_TEXT);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsANumberMuchLargerThanUint64(CuTest *const cuTest) {
	givenTheText(MUCH_LARGER_THAN_UINT64_TEXT);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsAnEmptyText(CuTest *const cuTest) {
	givenTheText(EMPTY_TEXT);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsATextWithoutDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITHOUT_DIGITS);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsLettersAfterTheDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_TRAILING_LETTERS);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsLettersBeforeTheDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_LEADING_LETTERS);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsABlankBeforeTheDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_LEADING_BLANK);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsABlankBetweenTheDigits(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_INNER_BLANK);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsANegativeSign(CuTest *const cuTest) {
	givenTheText(NEGATIVE_TEXT);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64RejectsAPositiveSign(CuTest *const cuTest) {
	givenTheText(POSITIVE_TEXT);

	whenItIsParsed();

	thenItIsRejected(cuTest);
}

void testParseUint64DoesNotChangeTheValueWhenItRejects(CuTest *const cuTest) {
	givenTheText(TEXT_WITH_TRAILING_LETTERS);

	whenItIsParsed();

	thenTheValueWasNotChanged(cuTest);
}

inline void givenTheText(const char *newText) {
	text = newText;
	parsed = UNTOUCHED_VALUE;
}

inline void whenItIsParsed(void) {
	accepted = parseUint64(text, &parsed);
}

inline void thenItIsAccepted(CuTest *const cuTest, uint64_t expected) {
	CuAssertTrue(cuTest, accepted);
	CuAssertTrue(cuTest, parsed == expected);
}

inline void thenItIsRejected(CuTest *const cuTest) {
	CuAssertTrue(cuTest, !accepted);
}

inline void thenTheValueWasNotChanged(CuTest *const cuTest) {
	CuAssertTrue(cuTest, parsed == UNTOUCHED_VALUE);
}
