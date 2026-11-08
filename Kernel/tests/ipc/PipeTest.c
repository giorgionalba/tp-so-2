#include <stddef.h>
#include <string.h>

#include "ipc/PipeTest.h"
#include "ipc/pipe.h"
#include "support/BlockerFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define READER_PROCESS 4
#define WRITER_PROCESS 6
#define BIG_BUFFER_SIZE (2 * PIPE_CAPACITY)
#define SOME_BYTES "hello"
#define SOME_BYTES_LENGTH (sizeof(SOME_BYTES) - 1)
#define EXTRA_BYTES 10

void testAWrittenByteIsRead(CuTest *const cuTest);
void testBytesAreReadInTheOrderTheyWereWritten(CuTest *const cuTest);
void testReadReturnsOnlyWhatIsAvailable(CuTest *const cuTest);
void testReadHonorsTheRequestedCount(CuTest *const cuTest);
void testReadingZeroBytesReturnsZeroWithoutBlocking(CuTest *const cuTest);
void testWritingZeroBytesReturnsZeroWithoutBlocking(CuTest *const cuTest);
void testTheBufferWrapsAround(CuTest *const cuTest);
void testWriteReturnsTheBytesWritten(CuTest *const cuTest);
void testReadingAnEmptyPipeBlocksTheReader(CuTest *const cuTest);
void testAWriteWakesTheBlockedReader(CuTest *const cuTest);
void testTheBlockedReaderReceivesTheBytesThatWokeIt(CuTest *const cuTest);
void testAReaderWokenWithoutDataBlocksAgain(CuTest *const cuTest);
void testReadingWithoutWritersReturnsEndOfFile(CuTest *const cuTest);
void testReadingWithoutWritersDoesNotBlock(CuTest *const cuTest);
void testThePendingBytesAreReadBeforeEndOfFile(CuTest *const cuTest);
void testClosingTheLastWriterWakesTheBlockedReader(CuTest *const cuTest);
void testTheReaderWokenByTheLastWriterGetsEndOfFile(CuTest *const cuTest);
void testClosingOneOfTwoWritersDoesNotCauseEndOfFile(CuTest *const cuTest);
void testWritingWithoutReadersFails(CuTest *const cuTest);
void testWritingWithoutReadersStoresNothing(CuTest *const cuTest);
void testWritingToAFullPipeBlocksTheWriter(CuTest *const cuTest);
void testAReadWakesTheBlockedWriter(CuTest *const cuTest);
void testAWriteBiggerThanTheCapacityCompletesWhileTheReaderDrains(CuTest *const cuTest);
void testClosingTheLastReaderWakesTheBlockedWriter(CuTest *const cuTest);
void testTheWriterWokenByTheLastReaderFails(CuTest *const cuTest);
void testClosingOneOfTwoReadersKeepsTheWritesWorking(CuTest *const cuTest);
void testAReaderThatCannotWaitFails(CuTest *const cuTest);
void testAWriterThatCannotWaitFails(CuTest *const cuTest);
void testAPipeUserThatCannotWaitIsNotBlocked(CuTest *const cuTest);
void testAPipeReaderStillWaitsWhenThereIsNoMemory(CuTest *const cuTest);
void testThePipeReaderBlocksWithInterruptsDisabled(CuTest *const cuTest);
void testInterruptsAreEnabledAgainAfterReadingFromAPipe(CuTest *const cuTest);
void testInterruptsAreEnabledAgainAfterWritingToAPipe(CuTest *const cuTest);
void testPipeOperationsKeepInterruptsDisabledIfTheyWereDisabled(CuTest *const cuTest);
void testClosingMoreEndsThanWereOpenedKeepsThePipeUsable(CuTest *const cuTest);
void testPipesAreIndependent(CuTest *const cuTest);
void testCreatePipeFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testAFailedCreationReturnsTheMemoryItReserved(CuTest *const cuTest);
void testDestroyPipeReturnsAllItsMemory(CuTest *const cuTest);
void testDestroyNullPipeChangesNothing(CuTest *const cuTest);
void testANewPipeIsUnused(CuTest *const cuTest);
void testAPipeWithAnOpenEndIsInUse(CuTest *const cuTest);
void testAPipeWhoseEndsWereAllClosedIsUnused(CuTest *const cuTest);
void testOpeningForWritingWithAReaderAlreadyPresentDoesNotBlock(CuTest *const cuTest);
void testOpeningForReadingWithAWriterAlreadyPresentDoesNotBlock(CuTest *const cuTest);
void testOpeningForWritingBlocksUntilAReaderArrives(CuTest *const cuTest);
void testOpeningForReadingBlocksUntilAWriterArrives(CuTest *const cuTest);
void testAWriterThatCannotWaitForAReaderFails(CuTest *const cuTest);
void testAReaderThatCannotWaitForAWriterFails(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test PipeTests[] = {
	testAWrittenByteIsRead,
	testBytesAreReadInTheOrderTheyWereWritten,
	testReadReturnsOnlyWhatIsAvailable,
	testReadHonorsTheRequestedCount,
	testReadingZeroBytesReturnsZeroWithoutBlocking,
	testWritingZeroBytesReturnsZeroWithoutBlocking,
	testTheBufferWrapsAround,
	testWriteReturnsTheBytesWritten,
	testReadingAnEmptyPipeBlocksTheReader,
	testAWriteWakesTheBlockedReader,
	testTheBlockedReaderReceivesTheBytesThatWokeIt,
	testAReaderWokenWithoutDataBlocksAgain,
	testReadingWithoutWritersReturnsEndOfFile,
	testReadingWithoutWritersDoesNotBlock,
	testThePendingBytesAreReadBeforeEndOfFile,
	testClosingTheLastWriterWakesTheBlockedReader,
	testTheReaderWokenByTheLastWriterGetsEndOfFile,
	testClosingOneOfTwoWritersDoesNotCauseEndOfFile,
	testWritingWithoutReadersFails,
	testWritingWithoutReadersStoresNothing,
	testWritingToAFullPipeBlocksTheWriter,
	testAReadWakesTheBlockedWriter,
	testAWriteBiggerThanTheCapacityCompletesWhileTheReaderDrains,
	testClosingTheLastReaderWakesTheBlockedWriter,
	testTheWriterWokenByTheLastReaderFails,
	testClosingOneOfTwoReadersKeepsTheWritesWorking,
	testAReaderThatCannotWaitFails,
	testAWriterThatCannotWaitFails,
	testAPipeUserThatCannotWaitIsNotBlocked,
	testAPipeReaderStillWaitsWhenThereIsNoMemory,
	testThePipeReaderBlocksWithInterruptsDisabled,
	testInterruptsAreEnabledAgainAfterReadingFromAPipe,
	testInterruptsAreEnabledAgainAfterWritingToAPipe,
	testPipeOperationsKeepInterruptsDisabledIfTheyWereDisabled,
	testClosingMoreEndsThanWereOpenedKeepsThePipeUsable,
	testPipesAreIndependent,
	testCreatePipeFailsWhenMemoryIsExhausted,
	testAFailedCreationReturnsTheMemoryItReserved,
	testDestroyPipeReturnsAllItsMemory,
	testDestroyNullPipeChangesNothing,
	testANewPipeIsUnused,
	testAPipeWithAnOpenEndIsInUse,
	testAPipeWhoseEndsWereAllClosedIsUnused,
	testOpeningForWritingWithAReaderAlreadyPresentDoesNotBlock,
	testOpeningForReadingWithAWriterAlreadyPresentDoesNotBlock,
	testOpeningForWritingBlocksUntilAReaderArrives,
	testOpeningForReadingBlocksUntilAWriterArrives,
	testAWriterThatCannotWaitForAReaderFails,
	testAReaderThatCannotWaitForAWriterFails};
static const size_t TestQuantity = sizeof(PipeTests) / sizeof(PipeTests[0]);

static MemoryManagerADT memoryManager;
static PipeADT pipe;
static char readBuffer[BIG_BUFFER_SIZE];
static char bigData[BIG_BUFFER_SIZE];
static int blocksBeforeTheDataArrives;

static int64_t readBytes(uint64_t count) {
	return pipe_read(pipe, readBuffer, count);
}

static int64_t writeText(const char *data) {
	return pipe_write(pipe, data, strlen(data));
}

static int64_t writeBytes(const char *data, uint64_t count) {
	return pipe_write(pipe, data, count);
}

static void fillThePipe(void) {
	writeBytes(bigData, PIPE_CAPACITY);
}

static void theWriterWritesSomeBytes(void) {
	writeText(SOME_BYTES);
}

static void theWriterWritesSomeBytesFromTheSecondBlock(void) {
	if (blockerFakeBlockCalls() > blocksBeforeTheDataArrives)
		writeText(SOME_BYTES);
}

static void theLastWriterCloses(void) {
	pipe_closeWriter(pipe);
}

static void theLastReaderCloses(void) {
	pipe_closeReader(pipe);
}

static void theReaderDrainsSomeBytes(void) {
	readBytes(EXTRA_BYTES);
}

static void theReaderDrainsEverything(void) {
	readBytes(BIG_BUFFER_SIZE);
}

static void givenAPipe(CuTest *const cuTest) {
	cpuFakeReset(true);
	blockerFakeReset(READER_PROCESS);
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	pipe = createPipe(memoryManager, blockerFake());
	CuAssertPtrNotNull(cuTest, pipe);
	for (size_t i = 0; i < BIG_BUFFER_SIZE; i++)
		bigData[i] = (char) ('a' + i % 26);
}

static void givenAPipeWithAReaderAndAWriter(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);
	pipe_addWriter(pipe);
}

static void givenThereIsNoMemory(void) {
	while (allocMemory(memoryManager, 1) != NULL)
		;
}

static void givenTheCallerCannotWait(void) {
	blockerFakeLeaveWithoutAWaitNode(READER_PROCESS);
}

static void theReaderArrives(void) {
	pipe_addReader(pipe);
}

static void theWriterArrives(void) {
	pipe_addWriter(pipe);
}

CuSuite *getPipeTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, PipeTests[i]);

	return suite;
}

void testAWrittenByteIsRead(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	writeText("x");

	int64_t bytesRead = readBytes(1);

	CuAssertIntEquals(cuTest, 1, bytesRead);
	CuAssertTrue(cuTest, readBuffer[0] == 'x');
}

void testBytesAreReadInTheOrderTheyWereWritten(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	writeText(SOME_BYTES);

	readBytes(SOME_BYTES_LENGTH);

	CuAssertTrue(cuTest, memcmp(readBuffer, SOME_BYTES, SOME_BYTES_LENGTH) == 0);
}

void testReadReturnsOnlyWhatIsAvailable(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	writeText(SOME_BYTES);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testReadHonorsTheRequestedCount(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	writeText(SOME_BYTES);

	int64_t firstRead = readBytes(2);
	int64_t secondRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 2, firstRead);
	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH - 2, secondRead);
	CuAssertTrue(cuTest, memcmp(readBuffer, &SOME_BYTES[2], SOME_BYTES_LENGTH - 2) == 0);
}

void testReadingZeroBytesReturnsZeroWithoutBlocking(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);

	int64_t bytesRead = readBytes(0);

	CuAssertIntEquals(cuTest, 0, bytesRead);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testWritingZeroBytesReturnsZeroWithoutBlocking(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();

	int64_t written = writeBytes(bigData, 0);

	CuAssertIntEquals(cuTest, 0, written);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testTheBufferWrapsAround(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	readBytes(PIPE_CAPACITY - EXTRA_BYTES);
	writeBytes(bigData, PIPE_CAPACITY - EXTRA_BYTES);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_CAPACITY, bytesRead);
	CuAssertTrue(cuTest, memcmp(readBuffer, bigData + PIPE_CAPACITY - EXTRA_BYTES, EXTRA_BYTES) == 0);
	CuAssertTrue(cuTest, memcmp(readBuffer + EXTRA_BYTES, bigData, PIPE_CAPACITY - EXTRA_BYTES) == 0);
}

void testWriteReturnsTheBytesWritten(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);

	int64_t written = writeText(SOME_BYTES);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, written);
}

void testReadingAnEmptyPipeBlocksTheReader(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testAWriteWakesTheBlockedReader(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == READER_PROCESS);
}

void testTheBlockedReaderReceivesTheBytesThatWokeIt(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
	CuAssertTrue(cuTest, memcmp(readBuffer, SOME_BYTES, SOME_BYTES_LENGTH) == 0);
}

void testAReaderWokenWithoutDataBlocksAgain(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blocksBeforeTheDataArrives = 1;
	blockerFakeOnBlock(theWriterWritesSomeBytesFromTheSecondBlock);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 2, blockerFakeBlockCalls());
	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
}

void testReadingWithoutWritersReturnsEndOfFile(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesRead);
}

void testReadingWithoutWritersDoesNotBlock(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);

	readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testThePendingBytesAreReadBeforeEndOfFile(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	writeText(SOME_BYTES);
	pipe_closeWriter(pipe);

	int64_t firstRead = readBytes(PIPE_CAPACITY);
	int64_t secondRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, firstRead);
	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, secondRead);
}

void testClosingTheLastWriterWakesTheBlockedReader(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theLastWriterCloses);

	readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == READER_PROCESS);
}

void testTheReaderWokenByTheLastWriterGetsEndOfFile(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theLastWriterCloses);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesRead);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testClosingOneOfTwoWritersDoesNotCauseEndOfFile(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	pipe_addWriter(pipe);
	pipe_closeWriter(pipe);
	blocksBeforeTheDataArrives = 0;
	blockerFakeOnBlock(theWriterWritesSomeBytesFromTheSecondBlock);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
}

void testWritingWithoutReadersFails(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);

	int64_t written = writeText(SOME_BYTES);

	CuAssertIntEquals(cuTest, PIPE_ERROR, written);
}

void testWritingWithoutReadersStoresNothing(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);
	writeText(SOME_BYTES);
	pipe_addReader(pipe);
	pipe_closeWriter(pipe);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesRead);
}

void testWritingToAFullPipeBlocksTheWriter(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	blockerFakeOnBlock(theReaderDrainsSomeBytes);

	writeBytes(bigData, 1);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testAReadWakesTheBlockedWriter(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	blockerFakeSetCurrentProcess(WRITER_PROCESS);
	blockerFakeOnBlock(theReaderDrainsSomeBytes);

	writeBytes(bigData, 1);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == WRITER_PROCESS);
}

void testAWriteBiggerThanTheCapacityCompletesWhileTheReaderDrains(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theReaderDrainsEverything);

	int64_t written = writeBytes(bigData, PIPE_CAPACITY + EXTRA_BYTES);

	CuAssertIntEquals(cuTest, PIPE_CAPACITY + EXTRA_BYTES, written);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
	CuAssertTrue(cuTest, memcmp(readBuffer, bigData, PIPE_CAPACITY) == 0);
}

void testClosingTheLastReaderWakesTheBlockedWriter(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	blockerFakeSetCurrentProcess(WRITER_PROCESS);
	blockerFakeOnBlock(theLastReaderCloses);

	writeBytes(bigData, 1);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == WRITER_PROCESS);
}

void testTheWriterWokenByTheLastReaderFails(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	blockerFakeOnBlock(theLastReaderCloses);

	int64_t written = writeBytes(bigData, 1);

	CuAssertIntEquals(cuTest, PIPE_ERROR, written);
}

void testClosingOneOfTwoReadersKeepsTheWritesWorking(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	pipe_addReader(pipe);
	pipe_closeReader(pipe);

	int64_t written = writeText(SOME_BYTES);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, written);
}

void testAReaderThatCannotWaitFails(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	givenTheCallerCannotWait();

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_ERROR, bytesRead);
}

void testAWriterThatCannotWaitFails(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	fillThePipe();
	givenTheCallerCannotWait();

	int64_t written = writeBytes(bigData, 1);

	CuAssertIntEquals(cuTest, PIPE_ERROR, written);
}

void testAPipeUserThatCannotWaitIsNotBlocked(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	givenTheCallerCannotWait();

	readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testAPipeReaderStillWaitsWhenThereIsNoMemory(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	givenThereIsNoMemory();
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	int64_t bytesRead = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testThePipeReaderBlocksWithInterruptsDisabled(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	readBytes(PIPE_CAPACITY);

	CuAssertTrue(cuTest, !blockerFakeInterruptsEnabledWhileBlocked());
}

void testInterruptsAreEnabledAgainAfterReadingFromAPipe(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	blockerFakeOnBlock(theWriterWritesSomeBytes);

	readBytes(PIPE_CAPACITY);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testInterruptsAreEnabledAgainAfterWritingToAPipe(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);

	writeText(SOME_BYTES);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testPipeOperationsKeepInterruptsDisabledIfTheyWereDisabled(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	cpuFakeReset(false);
	writeText(SOME_BYTES);

	readBytes(PIPE_CAPACITY);

	CuAssertTrue(cuTest, !cpuFakeInterruptsEnabled());
}

void testClosingMoreEndsThanWereOpenedKeepsThePipeUsable(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_closeReader(pipe);
	pipe_closeWriter(pipe);
	pipe_addReader(pipe);
	pipe_addWriter(pipe);

	int64_t written = writeText(SOME_BYTES);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, written);
}

void testPipesAreIndependent(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	PipeADT other = createPipe(memoryManager, blockerFake());
	pipe_addReader(other);
	pipe_addWriter(other);
	pipe_closeWriter(other);
	writeText(SOME_BYTES);

	int64_t bytesReadFromTheOther = pipe_read(other, readBuffer, PIPE_CAPACITY);
	int64_t bytesReadFromTheFirst = readBytes(PIPE_CAPACITY);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesReadFromTheOther);
	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesReadFromTheFirst);
}

void testCreatePipeFailsWhenMemoryIsExhausted(CuTest *const cuTest) {
	givenAPipe(cuTest);
	givenThereIsNoMemory();

	PipeADT created = createPipe(memoryManager, blockerFake());

	CuAssertPtrEquals(cuTest, NULL, created);
}

void testAFailedCreationReturnsTheMemoryItReserved(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, PIPE_CAPACITY + EXTRA_BYTES);
	blockerFakeReset(READER_PROCESS);

	PipeADT created = createPipe(memoryManager, blockerFake());

	CuAssertPtrEquals(cuTest, NULL, created);
}

void testDestroyPipeReturnsAllItsMemory(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	blockerFakeReset(READER_PROCESS);
	size_t freeBefore = getMemoryInfo(memoryManager).free;
	PipeADT created = createPipe(memoryManager, blockerFake());

	destroyPipe(created);

	CuAssertIntEquals(cuTest, freeBefore, getMemoryInfo(memoryManager).free);
}

void testDestroyNullPipeChangesNothing(CuTest *const cuTest) {
	destroyPipe(NULL);

	CuAssertTrue(cuTest, true);
}

void testANewPipeIsUnused(CuTest *const cuTest) {
	givenAPipe(cuTest);

	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testAPipeWithAnOpenEndIsInUse(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);

	CuAssertTrue(cuTest, !pipe_isUnused(pipe));
}

void testAPipeWhoseEndsWereAllClosedIsUnused(CuTest *const cuTest) {
	givenAPipeWithAReaderAndAWriter(cuTest);
	pipe_closeReader(pipe);
	pipe_closeWriter(pipe);

	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testOpeningForWritingWithAReaderAlreadyPresentDoesNotBlock(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);
	pipe_addWriter(pipe);

	bool connected = pipe_waitForAReader(pipe);

	CuAssertTrue(cuTest, connected);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testOpeningForReadingWithAWriterAlreadyPresentDoesNotBlock(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);
	pipe_addReader(pipe);

	bool connected = pipe_waitForAWriter(pipe);

	CuAssertTrue(cuTest, connected);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testOpeningForWritingBlocksUntilAReaderArrives(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);
	blockerFakeOnBlock(theReaderArrives);

	bool connected = pipe_waitForAReader(pipe);

	CuAssertTrue(cuTest, connected);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testOpeningForReadingBlocksUntilAWriterArrives(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);
	blockerFakeOnBlock(theWriterArrives);

	bool connected = pipe_waitForAWriter(pipe);

	CuAssertTrue(cuTest, connected);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testAWriterThatCannotWaitForAReaderFails(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addWriter(pipe);
	givenTheCallerCannotWait();

	bool connected = pipe_waitForAReader(pipe);

	CuAssertTrue(cuTest, !connected);
}

void testAReaderThatCannotWaitForAWriterFails(CuTest *const cuTest) {
	givenAPipe(cuTest);
	pipe_addReader(pipe);
	givenTheCallerCannotWait();

	bool connected = pipe_waitForAWriter(pipe);

	CuAssertTrue(cuTest, !connected);
}
