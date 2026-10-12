#include "lib/stringUtils.h"

#define STRING_TERMINATOR '\0'

size_t stringLength(const char *string) {
	size_t length = 0;
	while (string[length] != STRING_TERMINATOR)
		length++;
	return length;
}

bool stringsAreEqual(const char *first, const char *second) {
	size_t index = 0;
	while (first[index] != STRING_TERMINATOR && first[index] == second[index])
		index++;
	return first[index] == second[index];
}

void copyString(char *destination, const char *source, size_t capacity) {
	if (capacity == 0)
		return;

	size_t copied = 0;
	while (copied + 1 < capacity && source[copied] != STRING_TERMINATOR) {
		destination[copied] = source[copied];
		copied++;
	}
	destination[copied] = STRING_TERMINATOR;
}
