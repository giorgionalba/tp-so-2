#include <stddef.h>

#include "support/BlockerFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"
#include "sync/WaitQueueTest.h"
#include "sync/waitQueue.h"

#define FIRST_PROCESS 3
#define SECOND_PROCESS 5

void testBlockingTheCurrentProcessBlocksIt(CuTest *const cuTest);
void testAWaitingProcessIsWokenByWakeAll(CuTest *const cuTest);
void testAllTheWaitingProcessesAreWokenInArrivalOrder(CuTest *const cuTest);
void testWakeAllOnAnEmptyQueueWakesNobody(CuTest *const cuTest);
void testAProcessThatIsNoLongerBlockedIsNotWoken(CuTest *const cuTest);
void testAProcessIsWokenOnlyOncePerWakeAll(CuTest *const cuTest);
void testBlockingFailsWhenThereIsNoMemoryToWait(CuTest *const cuTest);
void testAProcessThatCannotWaitIsNotBlocked(CuTest *const cuTest);
void testCreateWaitQueueFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testDestroyWaitQueueReturnsAllItsMemory(CuTest *const cuTest);
void testDestroyNullWaitQueueChangesNothing(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test WaitQueueTests[] = {
	testBlockingTheCurrentProcessBlocksIt,
	testAWaitingProcessIsWokenByWakeAll,
	testAllTheWaitingProcessesAreWokenInArrivalOrder,
	testWakeAllOnAnEmptyQueueWakesNobody,
	testAProcessThatIsNoLongerBlockedIsNotWoken,
	testAProcessIsWokenOnlyOncePerWakeAll,
	testBlockingFailsWhenThereIsNoMemoryToWait,
	testAProcessThatCannotWaitIsNotBlocked,
	testCreateWaitQueueFailsWhenMemoryIsExhausted,
	testDestroyWaitQueueReturnsAllItsMemory,
	testDestroyNullWaitQueueChangesNothing};
static const size_t TestQuantity = sizeof(WaitQueueTests) / sizeof(WaitQueueTests[0]);

static WaitQueueADT waitQueue;
static MemoryManagerADT memoryManager;

static void everyoneIsWoken(void) {
	waitQueue_wakeAll(waitQueue);
}

static void theSecondProcessWaitsAndAllAreWoken(void) {
	blockerFakeOnBlock(everyoneIsWoken);
	blockerFakeSetCurrentProcess(SECOND_PROCESS);
	waitQueue_blockCurrent(waitQueue);
	blockerFakeSetCurrentProcess(FIRST_PROCESS);
}

static void theFirstProcessStopsBeingBlockedThenAllAreWoken(void) {
	blockerFakeMarkAsNotBlocked(FIRST_PROCESS);
	waitQueue_wakeAll(waitQueue);
}

static void givenAWaitQueue(CuTest *const cuTest) {
	blockerFakeReset(FIRST_PROCESS);
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	waitQueue = createWaitQueue(memoryManager, blockerFake());
}

static void givenThereIsNoMemory(void) {
	while (allocMemory(memoryManager, 1) != NULL)
		;
}

CuSuite *getWaitQueueTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, WaitQueueTests[i]);

	return suite;
}

void testBlockingTheCurrentProcessBlocksIt(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);

	bool blocked = waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, blocked);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testAWaitingProcessIsWokenByWakeAll(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(everyoneIsWoken);

	waitQueue_blockCurrent(waitQueue);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == FIRST_PROCESS);
}

void testAllTheWaitingProcessesAreWokenInArrivalOrder(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theSecondProcessWaitsAndAllAreWoken);

	waitQueue_blockCurrent(waitQueue);

	CuAssertIntEquals(cuTest, 2, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == FIRST_PROCESS);
	CuAssertTrue(cuTest, blockerFakeWokenProcess(1) == SECOND_PROCESS);
}

void testWakeAllOnAnEmptyQueueWakesNobody(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);

	waitQueue_wakeAll(waitQueue);

	CuAssertIntEquals(cuTest, 0, blockerFakeWakeCalls());
}

void testAProcessThatIsNoLongerBlockedIsNotWoken(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theFirstProcessStopsBeingBlockedThenAllAreWoken);

	waitQueue_blockCurrent(waitQueue);

	CuAssertIntEquals(cuTest, 0, blockerFakeWakeCalls());
}

void testAProcessIsWokenOnlyOncePerWakeAll(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(everyoneIsWoken);
	waitQueue_blockCurrent(waitQueue);

	waitQueue_wakeAll(waitQueue);

	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
}

void testBlockingFailsWhenThereIsNoMemoryToWait(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenThereIsNoMemory();

	bool blocked = waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, !blocked);
}

void testAProcessThatCannotWaitIsNotBlocked(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenThereIsNoMemory();

	waitQueue_blockCurrent(waitQueue);

	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testCreateWaitQueueFailsWhenMemoryIsExhausted(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenThereIsNoMemory();

	WaitQueueADT created = createWaitQueue(memoryManager, blockerFake());

	CuAssertPtrEquals(cuTest, NULL, created);
}

void testDestroyWaitQueueReturnsAllItsMemory(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	blockerFakeReset(FIRST_PROCESS);
	size_t freeBefore = getMemoryInfo(memoryManager).free;
	WaitQueueADT created = createWaitQueue(memoryManager, blockerFake());

	destroyWaitQueue(created);

	CuAssertIntEquals(cuTest, freeBefore, getMemoryInfo(memoryManager).free);
}

void testDestroyNullWaitQueueChangesNothing(CuTest *const cuTest) {
	destroyWaitQueue(NULL);

	CuAssertTrue(cuTest, true);
}
