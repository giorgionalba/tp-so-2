#include <stddef.h>

#include "support/BlockerFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"
#include "sync/SemaphoreTest.h"
#include "sync/semaphore.h"

#define FIRST_PROCESS 3
#define SECOND_PROCESS 5
#define NO_TOKENS 0
#define ONE_TOKEN 1

void testWaitTakesAnAvailableToken(CuTest *const cuTest);
void testWaitBlocksUntilThereIsAPost(CuTest *const cuTest);
void testPostWithoutWaitersLeavesATokenForTheNextWait(CuTest *const cuTest);
void testPostToAWaiterLeavesNoTokenForTheNextWait(CuTest *const cuTest);
void testTheTokenOfAKilledWokenProcessIsNotLost(CuTest *const cuTest);
void testTheTokenOfAKilledWokenProcessGoesToTheNextWaiter(CuTest *const cuTest);
void testKillingAProcessThatOnlyWaitsCreatesNoToken(CuTest *const cuTest);
void testWaitStillBlocksUntilAPostWhenThereIsNoMemory(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test SemaphoreTests[] = {
	testWaitTakesAnAvailableToken,
	testWaitBlocksUntilThereIsAPost,
	testPostWithoutWaitersLeavesATokenForTheNextWait,
	testPostToAWaiterLeavesNoTokenForTheNextWait,
	testTheTokenOfAKilledWokenProcessIsNotLost,
	testTheTokenOfAKilledWokenProcessGoesToTheNextWaiter,
	testKillingAProcessThatOnlyWaitsCreatesNoToken,
	testWaitStillBlocksUntilAPostWhenThereIsNoMemory};
static const size_t TestQuantity = sizeof(SemaphoreTests) / sizeof(SemaphoreTests[0]);

static SemaphoreADT semaphore;
static MemoryManagerADT memoryManager;
static bool secondProcessHadToBlock;

static void aPostArrives(void) {
	semaphore_post(semaphore);
}

static void theFirstProcessIsWokenAndKilledBeforeResuming(void) {
	semaphore_post(semaphore);
	semaphore_forget(semaphore, FIRST_PROCESS);
}

static void theWaitingFirstProcessIsKilled(void) {
	semaphore_forget(semaphore, FIRST_PROCESS);
}

static void theSecondProcessIsServedByAPost(void) {
	secondProcessHadToBlock = true;
	semaphore_post(semaphore);
}

static void onlyOnceTheFirstProcessIsWokenAndKilledBeforeResuming(void) {
	theFirstProcessIsWokenAndKilledBeforeResuming();
	blockerFakeOnBlock(theSecondProcessIsServedByAPost);
}

static void theSecondProcessWaitsAndTheFirstIsKilledAfterBeingWoken(void) {
	blockerFakeOnBlock(onlyOnceTheFirstProcessIsWokenAndKilledBeforeResuming);
	blockerFakeSetCurrentProcess(SECOND_PROCESS);
	semaphore_wait(semaphore);
	blockerFakeSetCurrentProcess(FIRST_PROCESS);
}

static void givenASemaphoreWith(CuTest *const cuTest, uint64_t initialValue) {
	cpuFakeReset(true);
	blockerFakeReset(FIRST_PROCESS);
	secondProcessHadToBlock = false;
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	semaphore = createSemaphore(memoryManager, blockerFake(), initialValue);
}

static void givenThereIsNoMemory(void) {
	while (allocMemory(memoryManager, 1) != NULL)
		;
}

static void whenTheFirstProcessWaits(BlockAction actionWhileBlocked) {
	blockerFakeOnBlock(actionWhileBlocked);
	semaphore_wait(semaphore);
}

static void whenTheSecondProcessWaits(void) {
	blockerFakeSetCurrentProcess(SECOND_PROCESS);
	blockerFakeOnBlock(theSecondProcessIsServedByAPost);
	semaphore_wait(semaphore);
}

CuSuite *getSemaphoreTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, SemaphoreTests[i]);

	return suite;
}

void testWaitTakesAnAvailableToken(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, ONE_TOKEN);

	bool waited = semaphore_wait(semaphore);

	CuAssertTrue(cuTest, waited);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testWaitBlocksUntilThereIsAPost(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);

	whenTheFirstProcessWaits(aPostArrives);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == FIRST_PROCESS);
}

void testPostWithoutWaitersLeavesATokenForTheNextWait(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);
	semaphore_post(semaphore);

	whenTheSecondProcessWaits();

	CuAssertTrue(cuTest, !secondProcessHadToBlock);
}

void testPostToAWaiterLeavesNoTokenForTheNextWait(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);
	whenTheFirstProcessWaits(aPostArrives);

	whenTheSecondProcessWaits();

	CuAssertTrue(cuTest, secondProcessHadToBlock);
}

void testTheTokenOfAKilledWokenProcessIsNotLost(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);
	whenTheFirstProcessWaits(theFirstProcessIsWokenAndKilledBeforeResuming);

	whenTheSecondProcessWaits();

	CuAssertTrue(cuTest, !secondProcessHadToBlock);
}

void testTheTokenOfAKilledWokenProcessGoesToTheNextWaiter(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);

	whenTheFirstProcessWaits(theSecondProcessWaitsAndTheFirstIsKilledAfterBeingWoken);

	CuAssertTrue(cuTest, !secondProcessHadToBlock);
	CuAssertTrue(cuTest, blockerFakeWokenProcess(1) == SECOND_PROCESS);
}

void testKillingAProcessThatOnlyWaitsCreatesNoToken(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);
	whenTheFirstProcessWaits(theWaitingFirstProcessIsKilled);

	whenTheSecondProcessWaits();

	CuAssertTrue(cuTest, secondProcessHadToBlock);
}

void testWaitStillBlocksUntilAPostWhenThereIsNoMemory(CuTest *const cuTest) {
	givenASemaphoreWith(cuTest, NO_TOKENS);
	givenThereIsNoMemory();

	whenTheFirstProcessWaits(aPostArrives);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
}
