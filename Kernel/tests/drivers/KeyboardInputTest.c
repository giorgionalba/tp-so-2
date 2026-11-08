#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "drivers/KeyboardInputTest.h"
#include "drivers/keyboardInput.h"
#include "sync/waitQueue.h"
#include "memory/memoryManager.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define READER 7
#define SECOND_READER 9
#define NO_READER (-1)
#define MAX_RECORDED_WAKES 8
#define SMALLEST_ALLOCATION 1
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
void testReadersAreWokenInTheOrderTheyStartedWaiting(CuTest *const cuTest);
void testASingleKeyOnlyWakesTheFirstWaitingReader(CuTest *const cuTest);
void testAReaderThatIsNoLongerBlockedIsSkipped(CuTest *const cuTest);
void testAReaderWokenWithoutAKeyWaitsOnlyOnce(CuTest *const cuTest);
void testReadingFailsWhenTheReaderCannotWait(CuTest *const cuTest);
void testAReaderThatCannotWaitIsNotBlocked(CuTest *const cuTest);
void testInterruptsAreEnabledAgainAfterAFailedRead(CuTest *const cuTest);
void testAKeyboardReaderStillWaitsWhenThereIsNoMemory(CuTest *const cuTest);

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
	testInitForgetsThePreviousWaitingReader,
	testReadersAreWokenInTheOrderTheyStartedWaiting,
	testASingleKeyOnlyWakesTheFirstWaitingReader,
	testAReaderThatIsNoLongerBlockedIsSkipped,
	testAReaderWokenWithoutAKeyWaitsOnlyOnce,
	testReadingFailsWhenTheReaderCannotWait,
	testAReaderThatCannotWaitIsNotBlocked,
	testInterruptsAreEnabledAgainAfterAFailedRead,
	testAKeyboardReaderStillWaitsWhenThereIsNoMemory};
static const size_t TestQuantity = sizeof(KeyboardInputTests) / sizeof(KeyboardInputTests[0]);

static int blockCalls;
static int wakeCalls;
static int wakeCallsAfterTheFirstKey;
static int64_t wokenReader;
static int64_t wokenReaders[MAX_RECORDED_WAKES];
static int64_t currentReader;
static int64_t readerThatIsNotBlocked;
static bool interruptsEnabledWhileBlocked;
static bool readSucceeded;
static char readCharacter;
static char keyToDeliver;
static BlockAction actionOnBlock;
static MemoryManagerADT waitingReadersMemory;
static int64_t readerWithoutAWaitNode;
static WaitNode readerWaitNode;
static WaitNode secondReaderWaitNode;

static int64_t fakeCurrentReader(void) {
	return currentReader;
}

static void fakeBlockCurrentReader(void) {
	blockCalls++;
	interruptsEnabledWhileBlocked = cpuFakeInterruptsEnabled();
	if (actionOnBlock != NULL)
		actionOnBlock();
}

static void fakeWakeReader(int64_t reader) {
	if (wakeCalls < MAX_RECORDED_WAKES)
		wokenReaders[wakeCalls] = reader;
	wakeCalls++;
	wokenReader = reader;
}

static bool fakeIsBlocked(int64_t reader) {
	return reader != readerThatIsNotBlocked;
}

static WaitNode *fakeWaitNodeOf(int64_t reader) {
	if (reader == readerWithoutAWaitNode)
		return NULL;
	return reader == SECOND_READER ? &secondReaderWaitNode : &readerWaitNode;
}

static const Blocker fakeBlocker = {
	.currentProcess = fakeCurrentReader,
	.blockCurrentProcess = fakeBlockCurrentReader,
	.wakeProcess = fakeWakeReader,
	.isBlocked = fakeIsBlocked,
	.waitNodeOf = fakeWaitNodeOf};

static char nextCharacter(void) {
	char character = 0;
	keyboardInput_getchar(&character);
	return character;
}

static void theSecondReaderReads(void) {
	currentReader = SECOND_READER;
	nextCharacter();
	currentReader = READER;
}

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
	keyboardInput_init(createWaitQueue(waitingReadersMemory, fakeBlocker));
	deliverTheKey();
}

static void deliverOneKeyPerBlockAfterTheSecondReaderWaits(void) {
	if (blockCalls == 1) {
		theSecondReaderReads();
		return;
	}
	deliverTheKey();
	if (blockCalls == 2)
		wakeCallsAfterTheFirstKey = wakeCalls;
}

static void deliverTwoKeysAfterTheSecondReaderWaits(void) {
	if (blockCalls == 1)
		theSecondReaderReads();
	else
		deliverTwoKeys();
}

static void theFirstReaderStopsBeingBlockedWhileTheSecondWaits(void) {
	if (blockCalls == 1) {
		readerThatIsNotBlocked = READER;
		theSecondReaderReads();
		return;
	}
	deliverTheKey();
}

static void deliverNothingTheFirstTimeThenTwoKeys(void) {
	if (blockCalls > 1)
		deliverTwoKeys();
}

static char keyNumber(int index) {
	return (char) ('a' + index % LETTERS_IN_THE_ALPHABET);
}

static inline void givenAKeyboard(CuTest *const cuTest);
static inline void givenTheReaderCannotWait(void);
static inline void givenThereIsNoMemory(void);
static inline void givenTwoReadersWaitAndTwoKeysArrive(void);
static inline void givenTwoReadersWaitAndTheKeysArriveOneByOne(void);
static inline void givenTheFirstOfTwoWaitingReadersStopsBeingBlocked(void);
static inline void givenTheReaderIsWokenOnceWithoutAKeyThenTwoKeysArrive(void);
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
	givenAKeyboard(cuTest);
	keyboardInput_push('a');

	whenTheReaderReads();

	CuAssertTrue(cuTest, readCharacter == 'a');
	CuAssertIntEquals(cuTest, 0, blockCalls);
}

void testKeysAreReadInTheOrderTheyArrived(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	keyboardInput_push('a');
	keyboardInput_push('b');
	keyboardInput_push('c');

	CuAssertTrue(cuTest, nextCharacter() == 'a');
	CuAssertTrue(cuTest, nextCharacter() == 'b');
	CuAssertTrue(cuTest, nextCharacter() == 'c');
}

void testReadingWithoutKeysBlocksTheReader(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
}

void testAKeyThatArrivesWhileBlockedWakesTheReader(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCalls);
	CuAssertTrue(cuTest, wokenReader == READER);
}

void testTheReaderReceivesTheKeyThatWokeIt(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, readCharacter == 'x');
}

void testAKeyWithoutAWaitingReaderWakesNobody(CuTest *const cuTest) {
	givenAKeyboard(cuTest);

	keyboardInput_push('a');

	CuAssertIntEquals(cuTest, 0, wakeCalls);
}

void testTheReaderIsOnlyWokenOnce(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTwoKeysArriveWhileTheReaderIsBlocked();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
	CuAssertTrue(cuTest, nextCharacter() == 'y');
	CuAssertIntEquals(cuTest, 1, blockCalls);
}

void testAReaderWokenWithoutAKeyBlocksAgain(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheReaderIsWokenOnceWithoutAKeyThenAKeyArrives('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 2, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
}

void testTheReaderBlocksWithInterruptsDisabled(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, !interruptsEnabledWhileBlocked);
}

void testInterruptsAreEnabledAgainAfterReading(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testInterruptsStayDisabledIfTheyWereDisabled(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	cpuFakeReset(false);
	keyboardInput_push('a');

	whenTheReaderReads();

	CuAssertTrue(cuTest, !cpuFakeInterruptsEnabled());
}

void testAFullBufferDropsTheNewestKeys(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	for (int i = 0; i < KEYBOARD_BUFFER_CAPACITY + EXTRA_KEYS; i++)
		keyboardInput_push(keyNumber(i));

	for (int i = 0; i < KEYBOARD_BUFFER_CAPACITY - 1; i++)
		CuAssertTrue(cuTest, nextCharacter() == keyNumber(i));
	givenAKeyArrivesWhileTheReaderIsBlocked('z');
	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testClearDropsThePendingKeys(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	keyboardInput_push('a');
	keyboardInput_push('b');
	givenAKeyArrivesWhileTheReaderIsBlocked('z');

	keyboardInput_clear();
	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testInitForgetsThePreviousKeys(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	keyboardInput_push('a');
	givenAKeyboard(cuTest);
	givenAKeyArrivesWhileTheReaderIsBlocked('z');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'z');
}

void testInitForgetsThePreviousWaitingReader(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheKeyboardIsReinitializedWhileTheReaderIsBlocked('x');

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 0, wakeCalls);
	CuAssertTrue(cuTest, readCharacter == 'x');
}

void testReadersAreWokenInTheOrderTheyStartedWaiting(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTwoReadersWaitAndTwoKeysArrive();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 2, wakeCalls);
	CuAssertTrue(cuTest, wokenReaders[0] == READER);
	CuAssertTrue(cuTest, wokenReaders[1] == SECOND_READER);
}

void testASingleKeyOnlyWakesTheFirstWaitingReader(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTwoReadersWaitAndTheKeysArriveOneByOne();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCallsAfterTheFirstKey);
	CuAssertTrue(cuTest, wokenReaders[0] == READER);
}

void testAReaderThatIsNoLongerBlockedIsSkipped(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheFirstOfTwoWaitingReadersStopsBeingBlocked();

	whenTheReaderReads();

	CuAssertTrue(cuTest, wokenReaders[0] == SECOND_READER);
}

void testAReaderWokenWithoutAKeyWaitsOnlyOnce(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheReaderIsWokenOnceWithoutAKeyThenTwoKeysArrive();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 1, wakeCalls);
}

void testReadingFailsWhenTheReaderCannotWait(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheReaderCannotWait();

	whenTheReaderReads();

	CuAssertTrue(cuTest, !readSucceeded);
}

void testAReaderThatCannotWaitIsNotBlocked(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheReaderCannotWait();

	whenTheReaderReads();

	CuAssertIntEquals(cuTest, 0, blockCalls);
}

void testInterruptsAreEnabledAgainAfterAFailedRead(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenTheReaderCannotWait();

	whenTheReaderReads();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testAKeyboardReaderStillWaitsWhenThereIsNoMemory(CuTest *const cuTest) {
	givenAKeyboard(cuTest);
	givenThereIsNoMemory();
	givenAKeyArrivesWhileTheReaderIsBlocked('k');

	whenTheReaderReads();

	CuAssertTrue(cuTest, readSucceeded);
	CuAssertIntEquals(cuTest, 1, blockCalls);
	CuAssertTrue(cuTest, readCharacter == 'k');
}

inline void givenAKeyboard(CuTest *const cuTest) {
	cpuFakeReset(true);
	blockCalls = 0;
	wakeCalls = 0;
	wakeCallsAfterTheFirstKey = 0;
	wokenReader = NO_READER;
	for (int i = 0; i < MAX_RECORDED_WAKES; i++)
		wokenReaders[i] = NO_READER;
	currentReader = READER;
	readerThatIsNotBlocked = NO_READER;
	readerWithoutAWaitNode = NO_READER;
	readerWaitNode = (WaitNode) {0};
	secondReaderWaitNode = (WaitNode) {0};
	interruptsEnabledWhileBlocked = true;
	readSucceeded = false;
	readCharacter = 0;
	actionOnBlock = NULL;
	waitingReadersMemory = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	keyboardInput_init(createWaitQueue(waitingReadersMemory, fakeBlocker));
}

inline void givenTheReaderCannotWait(void) {
	readerWithoutAWaitNode = READER;
}

inline void givenThereIsNoMemory(void) {
	while (allocMemory(waitingReadersMemory, SMALLEST_ALLOCATION) != NULL)
		;
}

inline void givenTwoReadersWaitAndTwoKeysArrive(void) {
	actionOnBlock = deliverTwoKeysAfterTheSecondReaderWaits;
}

inline void givenTwoReadersWaitAndTheKeysArriveOneByOne(void) {
	keyToDeliver = 'x';
	actionOnBlock = deliverOneKeyPerBlockAfterTheSecondReaderWaits;
}

inline void givenTheFirstOfTwoWaitingReadersStopsBeingBlocked(void) {
	keyToDeliver = 'x';
	actionOnBlock = theFirstReaderStopsBeingBlockedWhileTheSecondWaits;
}

inline void givenTheReaderIsWokenOnceWithoutAKeyThenTwoKeysArrive(void) {
	actionOnBlock = deliverNothingTheFirstTimeThenTwoKeys;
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
	readSucceeded = keyboardInput_getchar(&readCharacter);
}
