#include <stddef.h>

#include "support/BlockerFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"
#include "sync/WaitQueueTest.h"
#include "sync/waitQueue.h"

#define FIRST_PROCESS 3
#define SECOND_PROCESS 5
#define BLOCKS_BEFORE_BEING_WOKEN 3

void testBlockingTheCurrentProcessBlocksIt(CuTest *const cuTest);
void testAWaitingProcessIsWokenByWakeAll(CuTest *const cuTest);
void testAllTheWaitingProcessesAreWokenInArrivalOrder(CuTest *const cuTest);
void testWakeAllOnAnEmptyQueueWakesNobody(CuTest *const cuTest);
void testAProcessThatIsNoLongerBlockedIsNotWoken(CuTest *const cuTest);
void testAProcessIsWokenOnlyOncePerWakeAll(CuTest *const cuTest);
void testBlockingFailsWhenTheProcessHasNoWaitNode(CuTest *const cuTest);
void testAProcessThatCannotWaitIsNotBlocked(CuTest *const cuTest);
void testCreateWaitQueueFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testDestroyWaitQueueReturnsAllItsMemory(CuTest *const cuTest);
void testDestroyNullWaitQueueChangesNothing(CuTest *const cuTest);
void testWakeOneOnAnEmptyQueueReturnsFalse(CuTest *const cuTest);
void testWakeOneWakesASingleProcess(CuTest *const cuTest);
void testAProcessWaitsUntilItIsWoken(CuTest *const cuTest);
void testForgettingAWokenProcessThatHasNotResumedReportsIt(CuTest *const cuTest);
void testForgettingAProcessThatOnlyWaitsDoesNotReportIt(CuTest *const cuTest);
void testAResumedProcessIsNoLongerReportedAsWoken(CuTest *const cuTest);
void testForgettingAnUnknownProcessReportsNothing(CuTest *const cuTest);
void testWakeFirstBlockedOnAnEmptyQueueWakesNobody(CuTest *const cuTest);
void testWakeFirstBlockedWakesOnlyTheFirstWaitingProcess(CuTest *const cuTest);
void testWakeFirstBlockedSkipsAProcessThatIsNoLongerBlocked(CuTest *const cuTest);
void testWakeFirstBlockedWakesAProcessOnlyOnce(CuTest *const cuTest);
void testBlockingStillBlocksWhenThereIsNoMemory(CuTest *const cuTest);
void testWaitingUntilWokenStillWorksWhenThereIsNoMemory(CuTest *const cuTest);
void testDestroyingAQueueTakesOutItsWaitingProcesses(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test WaitQueueTests[] = {
	testBlockingTheCurrentProcessBlocksIt,
	testAWaitingProcessIsWokenByWakeAll,
	testAllTheWaitingProcessesAreWokenInArrivalOrder,
	testWakeAllOnAnEmptyQueueWakesNobody,
	testAProcessThatIsNoLongerBlockedIsNotWoken,
	testAProcessIsWokenOnlyOncePerWakeAll,
	testBlockingFailsWhenTheProcessHasNoWaitNode,
	testAProcessThatCannotWaitIsNotBlocked,
	testCreateWaitQueueFailsWhenMemoryIsExhausted,
	testDestroyWaitQueueReturnsAllItsMemory,
	testDestroyNullWaitQueueChangesNothing,
	testWakeOneOnAnEmptyQueueReturnsFalse,
	testWakeOneWakesASingleProcess,
	testAProcessWaitsUntilItIsWoken,
	testForgettingAWokenProcessThatHasNotResumedReportsIt,
	testForgettingAProcessThatOnlyWaitsDoesNotReportIt,
	testAResumedProcessIsNoLongerReportedAsWoken,
	testForgettingAnUnknownProcessReportsNothing,
	testWakeFirstBlockedOnAnEmptyQueueWakesNobody,
	testWakeFirstBlockedWakesOnlyTheFirstWaitingProcess,
	testWakeFirstBlockedSkipsAProcessThatIsNoLongerBlocked,
	testWakeFirstBlockedWakesAProcessOnlyOnce,
	testBlockingStillBlocksWhenThereIsNoMemory,
	testWaitingUntilWokenStillWorksWhenThereIsNoMemory,
	testDestroyingAQueueTakesOutItsWaitingProcesses};
static const size_t TestQuantity = sizeof(WaitQueueTests) / sizeof(WaitQueueTests[0]);

static WaitQueueADT waitQueue;
static MemoryManagerADT memoryManager;
static bool firstWakeResult;
static bool secondWakeResult;
static bool forgetResult;
static bool detachedWhenDestroyed;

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

static void theFirstBlockedIsWoken(void) {
	firstWakeResult = waitQueue_wakeFirstBlocked(waitQueue);
}

static void theSecondProcessWaitsAndTheFirstBlockedIsWoken(void) {
	blockerFakeOnBlock(theFirstBlockedIsWoken);
	blockerFakeSetCurrentProcess(SECOND_PROCESS);
	waitQueue_blockCurrent(waitQueue);
	blockerFakeSetCurrentProcess(FIRST_PROCESS);
}

static void theFirstStopsBeingBlockedWhileTheSecondWaitsThenTheFirstBlockedIsWoken(void) {
	blockerFakeMarkAsNotBlocked(FIRST_PROCESS);
	theSecondProcessWaitsAndTheFirstBlockedIsWoken();
}

static void theFirstBlockedIsWokenTwice(void) {
	firstWakeResult = waitQueue_wakeFirstBlocked(waitQueue);
	secondWakeResult = waitQueue_wakeFirstBlocked(waitQueue);
}

static void theWaitingProcessIsWoken(void) {
	waitQueue_wakeOne(waitQueue);
}

static void wakeOneIsCalledTwice(void) {
	firstWakeResult = waitQueue_wakeOne(waitQueue);
	secondWakeResult = waitQueue_wakeOne(waitQueue);
}

static void theProcessIsWokenOnlyAfterSomeBlocks(void) {
	if (blockerFakeBlockCalls() == BLOCKS_BEFORE_BEING_WOKEN)
		waitQueue_wakeOne(waitQueue);
}

static void theProcessIsWokenAndKilledBeforeResuming(void) {
	waitQueue_wakeOne(waitQueue);
	forgetResult = waitQueue_forget(waitQueue, FIRST_PROCESS);
}

static void theQueueIsDestroyed(void) {
	destroyWaitQueue(waitQueue);
	detachedWhenDestroyed = blockerFake().waitNodeOf(FIRST_PROCESS)->list == NULL;
}

static void theWaitingProcessIsKilled(void) {
	forgetResult = waitQueue_forget(waitQueue, FIRST_PROCESS);
}

static void givenAWaitQueue(CuTest *const cuTest) {
	blockerFakeReset(FIRST_PROCESS);
	firstWakeResult = false;
	secondWakeResult = false;
	forgetResult = false;
	detachedWhenDestroyed = false;
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	waitQueue = createWaitQueue(memoryManager, blockerFake());
}

static void givenThereIsNoMemory(void) {
	while (allocMemory(memoryManager, 1) != NULL)
		;
}

static void givenTheProcessHasNoWaitNode(void) {
	blockerFakeLeaveWithoutAWaitNode(FIRST_PROCESS);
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

void testBlockingFailsWhenTheProcessHasNoWaitNode(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenTheProcessHasNoWaitNode();

	bool blocked = waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, !blocked);
}

void testAProcessThatCannotWaitIsNotBlocked(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenTheProcessHasNoWaitNode();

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

void testWakeOneOnAnEmptyQueueReturnsFalse(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);

	bool woken = waitQueue_wakeOne(waitQueue);

	CuAssertTrue(cuTest, !woken);
	CuAssertIntEquals(cuTest, 0, blockerFakeWakeCalls());
}

void testWakeOneWakesASingleProcess(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(wakeOneIsCalledTwice);

	waitQueue_blockUntilWoken(waitQueue);

	CuAssertTrue(cuTest, firstWakeResult);
	CuAssertTrue(cuTest, !secondWakeResult);
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == FIRST_PROCESS);
}

void testAProcessWaitsUntilItIsWoken(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theProcessIsWokenOnlyAfterSomeBlocks);

	bool waited = waitQueue_blockUntilWoken(waitQueue);

	CuAssertTrue(cuTest, waited);
	CuAssertIntEquals(cuTest, BLOCKS_BEFORE_BEING_WOKEN, blockerFakeBlockCalls());
}

void testForgettingAWokenProcessThatHasNotResumedReportsIt(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theProcessIsWokenAndKilledBeforeResuming);

	waitQueue_blockUntilWoken(waitQueue);

	CuAssertTrue(cuTest, forgetResult);
}

void testForgettingAProcessThatOnlyWaitsDoesNotReportIt(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theWaitingProcessIsKilled);

	waitQueue_blockUntilWoken(waitQueue);

	CuAssertTrue(cuTest, !forgetResult);
}

void testAResumedProcessIsNoLongerReportedAsWoken(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theWaitingProcessIsWoken);
	waitQueue_blockUntilWoken(waitQueue);

	bool reported = waitQueue_forget(waitQueue, FIRST_PROCESS);

	CuAssertTrue(cuTest, !reported);
}

void testForgettingAnUnknownProcessReportsNothing(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);

	bool reported = waitQueue_forget(waitQueue, SECOND_PROCESS);

	CuAssertTrue(cuTest, !reported);
}

void testWakeFirstBlockedOnAnEmptyQueueWakesNobody(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);

	bool woken = waitQueue_wakeFirstBlocked(waitQueue);

	CuAssertTrue(cuTest, !woken);
	CuAssertIntEquals(cuTest, 0, blockerFakeWakeCalls());
}

void testWakeFirstBlockedWakesOnlyTheFirstWaitingProcess(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theSecondProcessWaitsAndTheFirstBlockedIsWoken);

	waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, firstWakeResult);
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == FIRST_PROCESS);
}

void testWakeFirstBlockedSkipsAProcessThatIsNoLongerBlocked(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theFirstStopsBeingBlockedWhileTheSecondWaitsThenTheFirstBlockedIsWoken);

	waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, firstWakeResult);
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == SECOND_PROCESS);
}

void testWakeFirstBlockedWakesAProcessOnlyOnce(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theFirstBlockedIsWokenTwice);

	waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, firstWakeResult);
	CuAssertTrue(cuTest, !secondWakeResult);
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
}

void testBlockingStillBlocksWhenThereIsNoMemory(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenThereIsNoMemory();

	bool blocked = waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, blocked);
	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
}

void testWaitingUntilWokenStillWorksWhenThereIsNoMemory(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	givenThereIsNoMemory();
	blockerFakeOnBlock(theProcessIsWokenOnlyAfterSomeBlocks);

	bool waited = waitQueue_blockUntilWoken(waitQueue);

	CuAssertTrue(cuTest, waited);
	CuAssertIntEquals(cuTest, BLOCKS_BEFORE_BEING_WOKEN, blockerFakeBlockCalls());
}

void testDestroyingAQueueTakesOutItsWaitingProcesses(CuTest *const cuTest) {
	givenAWaitQueue(cuTest);
	blockerFakeOnBlock(theQueueIsDestroyed);

	waitQueue_blockCurrent(waitQueue);

	CuAssertTrue(cuTest, detachedWhenDestroyed);
}
