#ifndef TEXT_CURSOR_H
#define TEXT_CURSOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	uint64_t columns;
	uint64_t rows;
	uint64_t column;
	uint64_t row;
} TextCursor;

typedef enum {
	STAYS_ON_SCREEN,
	SCROLLS_ONE_ROW
} LineBreak;

TextCursor textCursor_create(uint64_t columns, uint64_t rows);

LineBreak textCursor_newLine(TextCursor *cursor);

LineBreak textCursor_makeRoomForGlyph(TextCursor *cursor);

void textCursor_advance(TextCursor *cursor);

void textCursor_returnToLineStart(TextCursor *cursor);

bool textCursor_moveBack(TextCursor *cursor);

#endif
