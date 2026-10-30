#include <stddef.h>
#include <stdint.h>

#include "drivers/TextCursorTest.h"
#include "drivers/textCursor.h"
#include "support/CuTest.h"

#define COLUMNS 4
#define ROWS 3
#define LAST_COLUMN (COLUMNS - 1)
#define LAST_ROW (ROWS - 1)
#define MIDDLE_COLUMN 2
#define MIDDLE_ROW 1

void testANewCursorStartsAtTheOrigin(CuTest *const cuTest);
void testAdvancingMovesOneColumnToTheRight(CuTest *const cuTest);
void testANewLineGoesToTheStartOfTheNextRow(CuTest *const cuTest);
void testANewLineOnTheLastRowAsksToScrollAndStaysOnIt(CuTest *const cuTest);
void testMakingRoomInsideTheRowKeepsThePosition(CuTest *const cuTest);
void testMakingRoomOnTheLastColumnKeepsThePosition(CuTest *const cuTest);
void testMakingRoomPastTheLastColumnWrapsToTheNextRow(CuTest *const cuTest);
void testWrappingOnTheLastRowAsksToScroll(CuTest *const cuTest);
void testReturningToTheLineStartKeepsTheRow(CuTest *const cuTest);
void testMovingBackStepsOneColumnToTheLeft(CuTest *const cuTest);
void testMovingBackFromTheFirstColumnGoesToTheEndOfThePreviousRow(CuTest *const cuTest);
void testMovingBackAtTheOriginFailsAndStaysThere(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test TextCursorTests[] = {
	testANewCursorStartsAtTheOrigin,
	testAdvancingMovesOneColumnToTheRight,
	testANewLineGoesToTheStartOfTheNextRow,
	testANewLineOnTheLastRowAsksToScrollAndStaysOnIt,
	testMakingRoomInsideTheRowKeepsThePosition,
	testMakingRoomOnTheLastColumnKeepsThePosition,
	testMakingRoomPastTheLastColumnWrapsToTheNextRow,
	testWrappingOnTheLastRowAsksToScroll,
	testReturningToTheLineStartKeepsTheRow,
	testMovingBackStepsOneColumnToTheLeft,
	testMovingBackFromTheFirstColumnGoesToTheEndOfThePreviousRow,
	testMovingBackAtTheOriginFailsAndStaysThere};
static const size_t TestQuantity = sizeof(TextCursorTests) / sizeof(TextCursorTests[0]);

static TextCursor cursor;

static inline void givenANewCursor(void);
static inline void givenTheCursorAt(uint64_t column, uint64_t row);

static inline void thenTheCursorIsAt(CuTest *const cuTest, uint64_t column, uint64_t row);

CuSuite *getTextCursorTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, TextCursorTests[i]);

	return suite;
}

void testANewCursorStartsAtTheOrigin(CuTest *const cuTest) {
	givenANewCursor();

	thenTheCursorIsAt(cuTest, 0, 0);
}

void testAdvancingMovesOneColumnToTheRight(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, MIDDLE_ROW);

	textCursor_advance(&cursor);

	thenTheCursorIsAt(cuTest, MIDDLE_COLUMN + 1, MIDDLE_ROW);
}

void testANewLineGoesToTheStartOfTheNextRow(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, MIDDLE_ROW);

	LineBreak lineBreak = textCursor_newLine(&cursor);

	CuAssertIntEquals(cuTest, STAYS_ON_SCREEN, lineBreak);
	thenTheCursorIsAt(cuTest, 0, MIDDLE_ROW + 1);
}

void testANewLineOnTheLastRowAsksToScrollAndStaysOnIt(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, LAST_ROW);

	LineBreak lineBreak = textCursor_newLine(&cursor);

	CuAssertIntEquals(cuTest, SCROLLS_ONE_ROW, lineBreak);
	thenTheCursorIsAt(cuTest, 0, LAST_ROW);
}

void testMakingRoomInsideTheRowKeepsThePosition(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, MIDDLE_ROW);

	LineBreak lineBreak = textCursor_makeRoomForGlyph(&cursor);

	CuAssertIntEquals(cuTest, STAYS_ON_SCREEN, lineBreak);
	thenTheCursorIsAt(cuTest, MIDDLE_COLUMN, MIDDLE_ROW);
}

void testMakingRoomOnTheLastColumnKeepsThePosition(CuTest *const cuTest) {
	givenTheCursorAt(LAST_COLUMN, MIDDLE_ROW);

	LineBreak lineBreak = textCursor_makeRoomForGlyph(&cursor);

	CuAssertIntEquals(cuTest, STAYS_ON_SCREEN, lineBreak);
	thenTheCursorIsAt(cuTest, LAST_COLUMN, MIDDLE_ROW);
}

void testMakingRoomPastTheLastColumnWrapsToTheNextRow(CuTest *const cuTest) {
	givenTheCursorAt(COLUMNS, MIDDLE_ROW);

	LineBreak lineBreak = textCursor_makeRoomForGlyph(&cursor);

	CuAssertIntEquals(cuTest, STAYS_ON_SCREEN, lineBreak);
	thenTheCursorIsAt(cuTest, 0, MIDDLE_ROW + 1);
}

void testWrappingOnTheLastRowAsksToScroll(CuTest *const cuTest) {
	givenTheCursorAt(COLUMNS, LAST_ROW);

	LineBreak lineBreak = textCursor_makeRoomForGlyph(&cursor);

	CuAssertIntEquals(cuTest, SCROLLS_ONE_ROW, lineBreak);
	thenTheCursorIsAt(cuTest, 0, LAST_ROW);
}

void testReturningToTheLineStartKeepsTheRow(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, MIDDLE_ROW);

	textCursor_returnToLineStart(&cursor);

	thenTheCursorIsAt(cuTest, 0, MIDDLE_ROW);
}

void testMovingBackStepsOneColumnToTheLeft(CuTest *const cuTest) {
	givenTheCursorAt(MIDDLE_COLUMN, MIDDLE_ROW);

	bool moved = textCursor_moveBack(&cursor);

	CuAssertTrue(cuTest, moved);
	thenTheCursorIsAt(cuTest, MIDDLE_COLUMN - 1, MIDDLE_ROW);
}

void testMovingBackFromTheFirstColumnGoesToTheEndOfThePreviousRow(CuTest *const cuTest) {
	givenTheCursorAt(0, MIDDLE_ROW);

	bool moved = textCursor_moveBack(&cursor);

	CuAssertTrue(cuTest, moved);
	thenTheCursorIsAt(cuTest, LAST_COLUMN, MIDDLE_ROW - 1);
}

void testMovingBackAtTheOriginFailsAndStaysThere(CuTest *const cuTest) {
	givenANewCursor();

	bool moved = textCursor_moveBack(&cursor);

	CuAssertTrue(cuTest, !moved);
	thenTheCursorIsAt(cuTest, 0, 0);
}

static inline void givenANewCursor(void) {
	cursor = textCursor_create(COLUMNS, ROWS);
}

static inline void givenTheCursorAt(uint64_t column, uint64_t row) {
	givenANewCursor();
	cursor.column = column;
	cursor.row = row;
}

static inline void thenTheCursorIsAt(CuTest *const cuTest, uint64_t column, uint64_t row) {
	CuAssertTrue(cuTest, cursor.column == column);
	CuAssertTrue(cuTest, cursor.row == row);
}
