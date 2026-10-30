#include "drivers/textCursor.h"

#define FIRST_COLUMN 0
#define FIRST_ROW 0

static bool isAtTheOrigin(const TextCursor *cursor) {
	return cursor->column == FIRST_COLUMN && cursor->row == FIRST_ROW;
}

static bool isPastTheLastColumn(const TextCursor *cursor) {
	return cursor->column >= cursor->columns;
}

static bool hasARowBelow(const TextCursor *cursor) {
	return cursor->row + 1 < cursor->rows;
}

TextCursor textCursor_create(uint64_t columns, uint64_t rows) {
	return (TextCursor) {
		.columns = columns,
		.rows = rows,
		.column = FIRST_COLUMN,
		.row = FIRST_ROW,
	};
}

LineBreak textCursor_newLine(TextCursor *cursor) {
	cursor->column = FIRST_COLUMN;
	if (!hasARowBelow(cursor))
		return SCROLLS_ONE_ROW;

	cursor->row++;
	return STAYS_ON_SCREEN;
}

LineBreak textCursor_makeRoomForGlyph(TextCursor *cursor) {
	return isPastTheLastColumn(cursor) ? textCursor_newLine(cursor) : STAYS_ON_SCREEN;
}

void textCursor_advance(TextCursor *cursor) {
	cursor->column++;
}

void textCursor_returnToLineStart(TextCursor *cursor) {
	cursor->column = FIRST_COLUMN;
}

bool textCursor_moveBack(TextCursor *cursor) {
	if (isAtTheOrigin(cursor))
		return false;

	if (cursor->column > FIRST_COLUMN) {
		cursor->column--;
	} else {
		cursor->row--;
		cursor->column = cursor->columns - 1;
	}
	return true;
}
