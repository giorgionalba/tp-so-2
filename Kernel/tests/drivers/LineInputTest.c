#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "drivers/LineInputTest.h"
#include "drivers/lineInput.h"
#include "memory/memoryManager.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define READ_CAPACITY (LINE_INPUT_CAPACITY + 1)
#define ECHO_CAPACITY (2 * LINE_INPUT_CAPACITY)
#define TYPED_CAPACITY (2 * LINE_INPUT_CAPACITY)
#define END_OF_TRANSMISSION_KEY "\x04"
#define NON_PRINTABLE_KEY "\x01"
#define ERASE_KEY "\b"
#define END_OF_FILE 0
#define ONE_CHARACTER 1
#define NOTHING 0
#define EXTRA_KEYS 5
#define SMALLEST_ALLOCATION 1

void testALineIsReadUpToTheEndOfLine(CuTest *const cuTest);
void testTypedCharactersAreEchoed(CuTest *const cuTest);
void testEraseRemovesTheLastCharacter(CuTest *const cuTest);
void testEraseIsEchoed(CuTest *const cuTest);
void testEraseOnAnEmptyLineIsNotEchoed(CuTest *const cuTest);
void testAnEmptyLineEndedByEndOfTransmissionReadsEndOfFile(CuTest *const cuTest);
void testEndOfTransmissionAfterTextReturnsTheTextWithoutEndOfLine(CuTest *const cuTest);
void testEndOfTransmissionIsNotEchoed(CuTest *const cuTest);
void testNonPrintableKeysAreIgnored(CuTest *const cuTest);
void testAFullLineIgnoresPrintablesButAcceptsTheEndOfLine(CuTest *const cuTest);
void testAShortReadLeavesTheRestForTheNextRead(CuTest *const cuTest);
void testTheRestIsReadWithoutAskingForKeys(CuTest *const cuTest);
void testTheLineAfterTheRestAsksForKeysAgain(CuTest *const cuTest);
void testDiscardDropsThePendingRest(CuTest *const cuTest);
void testReadFailsWhenNoKeyCanBeRead(CuTest *const cuTest);
void testAFailedReadDropsThePartialLine(CuTest *const cuTest);
void testReadingZeroBytesDoesNotAskForKeys(CuTest *const cuTest);
void testKeysAreAwaitedWithInterruptsDisabled(CuTest *const cuTest);
void testInterruptsAreEnabledAgainAfterReadingALine(CuTest *const cuTest);
void testCreatingFailsWithoutMemory(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test LineInputTests[] = {
	testALineIsReadUpToTheEndOfLine,
	testTypedCharactersAreEchoed,
	testEraseRemovesTheLastCharacter,
	testEraseIsEchoed,
	testEraseOnAnEmptyLineIsNotEchoed,
	testAnEmptyLineEndedByEndOfTransmissionReadsEndOfFile,
	testEndOfTransmissionAfterTextReturnsTheTextWithoutEndOfLine,
	testEndOfTransmissionIsNotEchoed,
	testNonPrintableKeysAreIgnored,
	testAFullLineIgnoresPrintablesButAcceptsTheEndOfLine,
	testAShortReadLeavesTheRestForTheNextRead,
	testTheRestIsReadWithoutAskingForKeys,
	testTheLineAfterTheRestAsksForKeysAgain,
	testDiscardDropsThePendingRest,
	testReadFailsWhenNoKeyCanBeRead,
	testAFailedReadDropsThePartialLine,
	testReadingZeroBytesDoesNotAskForKeys,
	testKeysAreAwaitedWithInterruptsDisabled,
	testInterruptsAreEnabledAgainAfterReadingALine,
	testCreatingFailsWithoutMemory};
static const size_t TestQuantity = sizeof(LineInputTests) / sizeof(LineInputTests[0]);

static char typedKeys[TYPED_CAPACITY];
static size_t typedLength;
static size_t nextKeyIndex;
static int nextKeyCalls;
static bool interruptsEnabledWhileWaiting;
static char echoed[ECHO_CAPACITY];
static size_t echoedLength;
static char readBuffer[READ_CAPACITY];
static int64_t result;
static LineInputADT lineInput;

static bool fakeNextKey(char *key) {
	nextKeyCalls++;
	interruptsEnabledWhileWaiting = cpuFakeInterruptsEnabled();
	if (nextKeyIndex == typedLength)
		return false;

	*key = typedKeys[nextKeyIndex++];
	return true;
}

static void fakeEcho(char character) {
	if (echoedLength < ECHO_CAPACITY)
		echoed[echoedLength++] = character;
}

static const ConsoleIO fakeConsole = {
	.nextKey = fakeNextKey,
	.echo = fakeEcho};

static inline void givenTheUserTypes(const char *keys);
static inline void givenALineInputWhereTheUserTypes(CuTest *const cuTest, const char *keys);
static inline void givenTheUserTypesMoreThanALineFits(CuTest *const cuTest);
static inline void whenTheLineIsRead(void);
static inline void whenItReadsUpTo(uint64_t count);
static inline void thenItRead(CuTest *const cuTest, const char *expected);
static inline void thenItEchoed(CuTest *const cuTest, const char *expected);

CuSuite *getLineInputTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, LineInputTests[i]);

	return suite;
}

void testALineIsReadUpToTheEndOfLine(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "hola\nchau\n");

	whenTheLineIsRead();

	thenItRead(cuTest, "hola\n");
}

void testTypedCharactersAreEchoed(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "hola\n");

	whenTheLineIsRead();

	thenItEchoed(cuTest, "hola\n");
}

void testEraseRemovesTheLastCharacter(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "hx" ERASE_KEY "ola\n");

	whenTheLineIsRead();

	thenItRead(cuTest, "hola\n");
}

void testEraseIsEchoed(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "hx" ERASE_KEY "ola\n");

	whenTheLineIsRead();

	thenItEchoed(cuTest, "hx" ERASE_KEY "ola\n");
}

void testEraseOnAnEmptyLineIsNotEchoed(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, ERASE_KEY "a\n");

	whenTheLineIsRead();

	thenItRead(cuTest, "a\n");
	thenItEchoed(cuTest, "a\n");
}

void testAnEmptyLineEndedByEndOfTransmissionReadsEndOfFile(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, END_OF_TRANSMISSION_KEY);

	whenTheLineIsRead();

	CuAssertTrue(cuTest, result == END_OF_FILE);
}

void testEndOfTransmissionAfterTextReturnsTheTextWithoutEndOfLine(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "ab" END_OF_TRANSMISSION_KEY);

	whenTheLineIsRead();

	thenItRead(cuTest, "ab");
}

void testEndOfTransmissionIsNotEchoed(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "ab" END_OF_TRANSMISSION_KEY);

	whenTheLineIsRead();

	thenItEchoed(cuTest, "ab");
}

void testNonPrintableKeysAreIgnored(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "a" NON_PRINTABLE_KEY "b\n");

	whenTheLineIsRead();

	thenItRead(cuTest, "ab\n");
	thenItEchoed(cuTest, "ab\n");
}

void testAFullLineIgnoresPrintablesButAcceptsTheEndOfLine(CuTest *const cuTest) {
	givenTheUserTypesMoreThanALineFits(cuTest);

	whenTheLineIsRead();

	CuAssertTrue(cuTest, result == LINE_INPUT_CAPACITY);
	CuAssertTrue(cuTest, readBuffer[LINE_INPUT_CAPACITY - 2] == 'x');
	CuAssertTrue(cuTest, readBuffer[LINE_INPUT_CAPACITY - 1] == '\n');
}

void testAShortReadLeavesTheRestForTheNextRead(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "abc\n");
	whenItReadsUpTo(ONE_CHARACTER);

	whenTheLineIsRead();

	thenItRead(cuTest, "bc\n");
}

void testTheRestIsReadWithoutAskingForKeys(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "abc\n");
	whenItReadsUpTo(ONE_CHARACTER);
	int callsBeforeTheRest = nextKeyCalls;

	whenTheLineIsRead();

	CuAssertIntEquals(cuTest, callsBeforeTheRest, nextKeyCalls);
}

void testTheLineAfterTheRestAsksForKeysAgain(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "abc\nz\n");
	whenItReadsUpTo(ONE_CHARACTER);
	whenTheLineIsRead();

	whenTheLineIsRead();

	thenItRead(cuTest, "z\n");
}

void testDiscardDropsThePendingRest(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "abc\nz\n");
	whenItReadsUpTo(ONE_CHARACTER);

	lineInput_discard(lineInput);
	whenTheLineIsRead();

	thenItRead(cuTest, "z\n");
}

void testReadFailsWhenNoKeyCanBeRead(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "");

	whenTheLineIsRead();

	CuAssertTrue(cuTest, result == LINE_INPUT_ERROR);
}

void testAFailedReadDropsThePartialLine(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "ab");
	whenTheLineIsRead();
	givenTheUserTypes("c\n");

	whenTheLineIsRead();

	thenItRead(cuTest, "c\n");
}

void testReadingZeroBytesDoesNotAskForKeys(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "a\n");

	whenItReadsUpTo(NOTHING);

	CuAssertTrue(cuTest, result == NOTHING);
	CuAssertIntEquals(cuTest, 0, nextKeyCalls);
}

void testKeysAreAwaitedWithInterruptsDisabled(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "a\n");

	whenTheLineIsRead();

	CuAssertTrue(cuTest, !interruptsEnabledWhileWaiting);
}

void testInterruptsAreEnabledAgainAfterReadingALine(CuTest *const cuTest) {
	givenALineInputWhereTheUserTypes(cuTest, "a\n");

	whenTheLineIsRead();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testCreatingFailsWithoutMemory(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	while (allocMemory(memoryManager, SMALLEST_ALLOCATION) != NULL)
		;

	CuAssertPtrEquals(cuTest, NULL, createLineInput(memoryManager, fakeConsole));
}

inline void givenTheUserTypes(const char *keys) {
	typedLength = strlen(keys);
	memcpy(typedKeys, keys, typedLength);
	nextKeyIndex = 0;
}

inline void givenALineInputWhereTheUserTypes(CuTest *const cuTest, const char *keys) {
	cpuFakeReset(true);
	givenTheUserTypes(keys);
	nextKeyCalls = 0;
	echoedLength = 0;
	result = NOTHING;
	memset(readBuffer, 0, READ_CAPACITY);
	lineInput = createLineInput(createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE), fakeConsole);
}

inline void givenTheUserTypesMoreThanALineFits(CuTest *const cuTest) {
	char keys[TYPED_CAPACITY];
	size_t printables = LINE_INPUT_CAPACITY + EXTRA_KEYS;

	memset(keys, 'x', printables);
	keys[printables] = '\n';
	keys[printables + 1] = '\0';
	givenALineInputWhereTheUserTypes(cuTest, keys);
}

inline void whenTheLineIsRead(void) {
	whenItReadsUpTo(READ_CAPACITY);
}

inline void whenItReadsUpTo(uint64_t count) {
	memset(readBuffer, 0, READ_CAPACITY);
	result = lineInput_read(lineInput, readBuffer, count);
}

inline void thenItRead(CuTest *const cuTest, const char *expected) {
	CuAssertIntEquals(cuTest, (int) strlen(expected), (int) result);
	CuAssertTrue(cuTest, memcmp(readBuffer, expected, strlen(expected)) == 0);
}

inline void thenItEchoed(CuTest *const cuTest, const char *expected) {
	CuAssertIntEquals(cuTest, (int) strlen(expected), (int) echoedLength);
	CuAssertTrue(cuTest, memcmp(echoed, expected, echoedLength) == 0);
}
