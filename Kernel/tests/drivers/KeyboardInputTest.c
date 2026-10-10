#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "drivers/KeyboardInputTest.h"
#include "drivers/keyboardInput.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"

#define READER 7
#define EXTRA_KEYS 10
#define LETTERS_IN_THE_ALPHABET 26

void testAQueuedKeyIsReadWithoutBlocking(CuTest *const cuTest);
void testKeysAreReadInTheOrderTheyArrived(CuTest *const cuTest);
void testReadingWithoutKeysBlocksTheReader(CuTest *const cuTest);
void testAKeyThatArrivesWhileBlockedWakesTheReader(CuTest *const cuTest);
void testTheReaderReceivesTheKeyThatWokeIt(CuTest *const cuTest);
void testAKeyWithoutAWaitingReaderWakesNobody(CuTest *const cuTest);
void testTheReaderIsOnlyWokenOnce(CuTest *const cuTest);
void testAReaderWokenWithoutAKeyBlocksAgain(CuTest *const cuTest);
void testTheReaderBlocksWithInterruptsDisabled(CuTest *const cuTest);
void testInterruptsAreEnabledAgainAfterReading(CuTest *const cuTest);
void testInterruptsStayDisabledIfTheyWereDisabled(CuTest *const cuTest);
void testAFullBufferDropsTheNewestKeys(CuTest *const cuTest);
void testClearDropsThePendingKeys(CuTest *const cuTest);
void testInitForgetsThePreviousKeys(CuTest *const cuTest);
void testInitForgetsThePreviousWaitingReader(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);
typedef void (*BlockAction)(void);

static const Test KeyboardInputTests[] = {
	testAQueuedKeyIsReadWithoutBlocking,
	testKeysAreReadInTheOrderTheyArrived,
	testReadingWithoutKeysBlocksTheReader,
	testAKeyThatArrivesWhileBlockedWakesTheReader,
	testTheReaderReceivesTheKeyThatWokeIt,
	testAKeyWithoutAWaitingReaderWakesNobody,
	testTheReaderIsOnlyWokenOnce,
	testAReaderWokenWithoutAKeyBlocksAgain,
	testTheReaderBlocksWithInterruptsDisabled,
	testInterruptsAreEnabledAgainAfterReading,
	testInterruptsStayDisabledIfTheyWereDisabled,
	testAFullBufferDropsTheNewestKeys,
	testClearDropsThePendingKeys,
	testInitForgetsThePreviousKeys,
	testInitForgetsThePreviousWaitingReader};
static const size_t TestQuantity = sizeof(KeyboardInputTests) / sizeof(KeyboardInputTests[0]);

static int blockCalls;
static int wakeCalls;
static int64_t wokenReader;
static bool interruptsEnabledWhileBlocked;
static char readCharacter;
static char keyToDeliver;
static BlockAction actionOnBlock;

static int64_t fakeCurrentReader(void) {
	return READER;
}

static void fakeBlockCurrentReader(void) {
	blockCalls++;
	interruptsEnabledWhileBlocked = cpuFakeInterruptsEnabled();
	if (actionOnBlock != NULL)
		actionOnBlock();
}

static void fakeWakeReader(int64_t reader) {
	wakeCalls++;
	wokenReader = reader;
}

static const KeyboardBlocker fakeBlocker = {
	.currentReader = fakeCurrentReader,
	.blockCurrentReader = fakeBlockCurrentReader,
	.wakeReader = fakeWakeReader};

static void deliverTheKey(void) {
	keyboardInput_push(keyToDeliver);
}

static void deliverTwoKeys(void) {
	keyboardInput_push('x');
	keyboardInput_push('y');
}

static void deliverNothingTheFirstTimeThenTheKey(void) {
	if (blockCalls > 1)
		deliverTheKey();
}

static void reinitializeThenDeliverTheKey(void) {
	keyboardInput_init(fakeBlocker);
	deliverTheKey();
}

static char keyNumber(int index) {
	return (char) ('a' + index % LETTERS_IN_THE_ALPHABET);
}

static inline void givenAKeyboard(void);
static inline void givenAKeyArrivesWhileTheReaderIsBlocked(char key);
static inline void givenTwoKeysArriveWhileTheReaderIsBlocked(void);
static inline void givenTheReaderIsWokenOnceWithoutAKeyThenAKeyArrives(char key);
static inline void givenTheKeyboardIsReinitializedWhileTheReaderIsBlocked(char key);

static inline void whenTheReaderReads(void);

CuSuite *getKeyboardInputTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, KeyboardInputTests[i]);

	return suite;
}

void testAQueuedKeyIsReadWithoutBlocking(CuTest *const cuTest) {
	givenAKeyboard();
	keyboardInput_push('a');

	whenTheReaderReads();

	CuAssertTrue(cuTest, readCharacter == 'a');
	CuAssertIntEquals(cuTest, 0, blockCalls);
}

void testKeysAreReadInTheOrderTheyArrived(CuTest *const cuTest) {
	givenAKeyboard();
	keyboardInput_push('a');
	keyboardInput_push('b');
	keyboardInput_push('c');

	CuAssertTrue(cuTest, keyboardInput_getchar() == 'a');
	CuAssertTrue(cuTest, keyboardInput_getchar() == 'b');
	CuAssertTrue(cuTest, keyboardInput_getchar() == 'c');
}

void testReadingWithoutKeysBlocksTheReader(CuTest *const cuTest) {
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
}

void testAKeyThatArrivesWhileBlockedWakesTheReader(CuTest *const cuTest) {
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCalls);
	CuAssertTrue(cuTest, wokenReader == READER);
}

void testTheReaderReceivesTheKeyThatWokeIt(CuTest *const cuTest) {
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, readCharacter == 'x');
}

void testAKeyWithoutAWaitingReaderWakesNobody(CuTest *const cuTest) {
	givenAKeyboard();

	keyboardInput_push('a');

	CuAssertIntEquals(cuTest, 0, wakeCalls);
}

void testTheReaderIsOnlyWokenOnce(CuTest *const cuTest) {
	givenAKeyboard();
	givenTwoKeysArriveWhileTheReaderIsBlocked();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
	CuAssertTrue(cuTest, keyboardInput_getchar() == 'y');
	CuAssertIntEquals(cuTest, 1, blockCalls);
}

void testAReaderWokenWithoutAKeyBlocksAgain(CuTest *const cuTest) {
	givenAKeyboard();
	givenTheReaderIsWokenOnceWithoutAKeyThenAKeyArrives('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 2, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
}

void testTheReaderBlocksWithInterruptsDisabled(CuTest *const cuTest) {
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, !interruptsEnabledWhileBlocked);
}

void testInterruptsAreEnabledAgainAfterReading(CuTest *const cuTest) {
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testInterruptsStayDisabledIfTheyWereDisabled(CuTest *const cuTest) {
	givenAKeyboard();
	cpuFakeReset(false);
	keyboardInput_push('a');

	whenTheReaderReads();

	CuAssertTrue(cuTest, !cpuFakeInterruptsEnabled());
}

void testAFullBufferDropsTheNewestKeys(CuTest *const cuTest) {
	givenAKeyboard();
	for (int i = 0; i < KEYBOARD_BUFFER_CAPACITY + EXTRA_KEYS; i++)
		keyboardInput_push(keyNumber(i));

	for (int i = 0; i < KEYBOARD_BUFFER_CAPACITY - 1; i++)
		CuAssertTrue(cuTest, keyboardInput_getchar() == keyNumber(i));
	givenAKeyArrivesWhileTheReaderIsBlocked('z');
	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testClearDropsThePendingKeys(CuTest *const cuTest) {
	givenAKeyboard();
	keyboardInput_push('a');
	keyboardInput_push('b');
	givenAKeyArrivesWhileTheReaderIsBlocked('z');

	keyboardInput_clear();
	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testInitForgetsThePreviousKeys(CuTest *const cuTest) {
	givenAKeyboard();
	keyboardInput_push('a');
	givenAKeyboard();
	givenAKeyArrivesWhileTheReaderIsBlocked('z');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testInitForgetsThePreviousWaitingReader(CuTest *const cuTest) {
	givenAKeyboard();
	givenTheKeyboardIsReinitializedWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 0, wakeCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
}

inline void givenAKeyboard(void) {
	cpuFakeReset(true);
	blockCalls = 0;
	wakeCalls = 0;
	wokenReader = -1;
	interruptsEnabledWhileBlocked = true;
	readCharacter = 0;
	actionOnBlock = NULL;
	keyboardInput_init(fakeBlocker);
}

inline void givenAKeyArrivesWhileTheReaderIsBlocked(char key) {
	keyToDeliver = key;
	actionOnBlock = deliverTheKey;
}

inline void givenTwoKeysArriveWhileTheReaderIsBlocked(void) {
	actionOnBlock = deliverTwoKeys;
}

inline void givenTheReaderIsWokenOnceWithoutAKeyThenAKeyArrives(char key) {
	keyToDeliver = key;
	actionOnBlock = deliverNothingTheFirstTimeThenTheKey;
}

inline void givenTheKeyboardIsReinitializedWhileTheReaderIsBlocked(char key) {
	keyToDeliver = key;
	actionOnBlock = reinitializeThenDeliverTheKey;
}

inline void whenTheReaderReads(void) {
	readCharacter = keyboardInput_getchar();
}
