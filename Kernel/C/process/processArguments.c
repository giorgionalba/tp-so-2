#include <stdbool.h>
#include <stddef.h>

#include "lib/stringUtils.h"
#include "process/processArguments.h"

#define TERMINATOR_SLOT 1

static bool areAllPresent(uint64_t argc, char *const argv[]) {
	if (argc == 0)
		return true;
	if (argv == NULL)
		return false;

	for (uint64_t i = 0; i < argc; i++) {
		if (argv[i] == NULL)
			return false;
	}
	return true;
}

static size_t storedSize(const char *argument) {
	return stringLength(argument) + 1;
}

static size_t pointersSize(uint64_t argc) {
	return (argc + TERMINATOR_SLOT) * sizeof(char *);
}

static size_t stringsSize(uint64_t argc, char *const argv[]) {
	size_t size = 0;
	for (uint64_t i = 0; i < argc; i++)
		size += storedSize(argv[i]);
	return size;
}

static void fillCopy(char **copy, uint64_t argc, char *const argv[]) {
	char *nextString = (char *) (copy + argc + TERMINATOR_SLOT);

	for (uint64_t i = 0; i < argc; i++) {
		size_t size = storedSize(argv[i]);
		copyString(nextString, argv[i], size);
		copy[i] = nextString;
		nextString += size;
	}
	copy[argc] = NULL;
}

char **copyArguments(MemoryManagerADT memoryManager, uint64_t argc, char *const argv[]) {
	if (!areAllPresent(argc, argv))
		return NULL;

	char **copy = allocMemory(memoryManager, pointersSize(argc) + stringsSize(argc, argv));
	if (copy == NULL)
		return NULL;

	fillCopy(copy, argc, argv);
	return copy;
}

void releaseArguments(MemoryManagerADT memoryManager, char **arguments) {
	freeMemory(memoryManager, arguments);
}
