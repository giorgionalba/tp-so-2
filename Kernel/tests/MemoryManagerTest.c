#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "CuTest.h"
#include "memoryManager.h"
#include "MemoryManagerTest.h"

#define MANAGED_MEMORY_SIZE 20480
#define ALLOCATION_SIZE 1024
#define WRITTEN_VALUE 'a'
#define MANY_ALLOCATIONS_QUANTITY 8
#define MAX_ALLOCATIONS_UNTIL_EXHAUSTED 64
#define ALMOST_ALL_THE_MEMORY (MANAGED_MEMORY_SIZE - 64)

void testAllocMemory(CuTest *const cuTest);
void testTwoAllocations(CuTest *const cuTest);
void testWriteMemory(CuTest *const cuTest);
void testMemoryInfoWithoutAllocations(CuTest *const cuTest);
void testMemoryInfoAfterAnAllocation(CuTest *const cuTest);
void testAllocationLargerThanTheManagedMemory(CuTest *const cuTest);
void testZeroSizeAllocationReturnsNothing(CuTest *const cuTest);
void testFreedMemoryCanBeAllocatedAgain(CuTest *const cuTest);
void testFreeingAnAllocationRestoresAllTheMemory(CuTest *const cuTest);
void testFreeingInReverseOrderRestoresAllTheMemory(CuTest *const cuTest);
void testFreeingInterleavedRestoresAllTheMemory(CuTest *const cuTest);
void testExhaustedMemoryReturnsNothing(CuTest *const cuTest);
void testFreeingNullChangesNothing(CuTest *const cuTest);
void testDoubleFreeDoesNotCorruptTheAccounting(CuTest *const cuTest);
void testManyAllocationsDoNotOverlap(CuTest *const cuTest);
void testCoalescingAllowsALargeAllocation(CuTest *const cuTest);

static const Test MemoryManagerTests[] = {
	testAllocMemory,
	testTwoAllocations,
	testWriteMemory,
	testMemoryInfoWithoutAllocations,
	testMemoryInfoAfterAnAllocation,
	testAllocationLargerThanTheManagedMemory,
	testZeroSizeAllocationReturnsNothing,
	testFreedMemoryCanBeAllocatedAgain,
	testFreeingAnAllocationRestoresAllTheMemory,
	testFreeingInReverseOrderRestoresAllTheMemory,
	testFreeingInterleavedRestoresAllTheMemory,
	testExhaustedMemoryReturnsNothing,
	testFreeingNullChangesNothing,
	testDoubleFreeDoesNotCorruptTheAccounting,
	testManyAllocationsDoNotOverlap,
	testCoalescingAllowsALargeAllocation};
static const size_t TestQuantity = sizeof(MemoryManagerTests) / sizeof(MemoryManagerTests[0]);

static inline void givenAMemoryManager(CuTest *const cuTest);
static inline void givenAMemoryAmount(void);
static inline void givenAnAllocation(void);
static inline void givenMoreMemoryThanManaged(void);
static inline void givenNoMemoryToAllocate(void);
static inline void givenAlmostAllTheMemory(void);
static inline void givenManyAllocations(void);
static inline void givenAllTheAllocationsFreedInOrder(void);
static inline void givenTheMemoryExhausted(void);

static inline void whenMemoryIsAllocated(void);
static inline void whenMemoryIsWritten(void);
static inline void whenMemoryInfoIsRequested(void);
static inline void whenTheAllocationIsFreed(void);
static inline void whenTheAllocationIsFreedTwice(void);
static inline void whenNullIsFreed(void);
static inline void whenTheAllocationsAreFreedInReverseOrder(void);
static inline void whenTheAllocationsAreFreedInterleaved(void);
static inline void whenEveryAllocationIsFilledWithItsIndex(void);

static inline void thenSomeMemoryIsReturned(CuTest *const cuTest);
static inline void thenTheTwoAdressesAreDifferent(CuTest *const cuTest);
static inline void thenBothDoNotOverlap(CuTest *const cuTest);
static inline void thenMemorySuccessfullyWritten(CuTest *const cuTest);
static inline void thenAllTheMemoryIsFree(CuTest *const cuTest);
static inline void thenTheAllocationIsAccountedAsUsed(CuTest *const cuTest);
static inline void thenNoMemoryIsReturned(CuTest *const cuTest);
static inline void thenEveryAllocationKeepsItsContent(CuTest *const cuTest);

static MemoryManagerADT memoryManager;

static size_t memoryToAllocate;

static void *allocatedMemory = NULL;
static void *anAllocation = NULL;
static void *manyAllocations[MANY_ALLOCATIONS_QUANTITY];

static MemoryInfo memoryInfo;

CuSuite *getMemoryManagerTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, MemoryManagerTests[i]);

	return suite;
}

void testAllocMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();

	whenMemoryIsAllocated();

	thenSomeMemoryIsReturned(cuTest);
}

void testTwoAllocations(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenMemoryIsAllocated();

	thenSomeMemoryIsReturned(cuTest);
	thenTheTwoAdressesAreDifferent(cuTest);
	thenBothDoNotOverlap(cuTest);
}

void testWriteMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenMemoryIsWritten();

	thenMemorySuccessfullyWritten(cuTest);
}

void testMemoryInfoWithoutAllocations(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);

	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsFree(cuTest);
}

void testMemoryInfoAfterAnAllocation(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenMemoryInfoIsRequested();

	thenTheAllocationIsAccountedAsUsed(cuTest);
}

void testAllocationLargerThanTheManagedMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenMoreMemoryThanManaged();

	whenMemoryIsAllocated();

	thenNoMemoryIsReturned(cuTest);
}

void testZeroSizeAllocationReturnsNothing(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenNoMemoryToAllocate();

	whenMemoryIsAllocated();

	thenNoMemoryIsReturned(cuTest);
}

void testFreedMemoryCanBeAllocatedAgain(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenTheAllocationIsFreed();
	whenMemoryIsAllocated();

	thenSomeMemoryIsReturned(cuTest);
}

void testFreeingAnAllocationRestoresAllTheMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenTheAllocationIsFreed();
	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsFree(cuTest);
}

void testFreeingInReverseOrderRestoresAllTheMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenManyAllocations();

	whenTheAllocationsAreFreedInReverseOrder();
	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsFree(cuTest);
}

void testFreeingInterleavedRestoresAllTheMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenManyAllocations();

	whenTheAllocationsAreFreedInterleaved();
	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsFree(cuTest);
}

void testExhaustedMemoryReturnsNothing(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenTheMemoryExhausted();

	whenMemoryIsAllocated();

	thenNoMemoryIsReturned(cuTest);
}

void testFreeingNullChangesNothing(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenNullIsFreed();
	whenMemoryInfoIsRequested();

	thenTheAllocationIsAccountedAsUsed(cuTest);
}

void testDoubleFreeDoesNotCorruptTheAccounting(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenAnAllocation();

	whenTheAllocationIsFreedTwice();
	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsFree(cuTest);
}

void testManyAllocationsDoNotOverlap(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenManyAllocations();

	whenEveryAllocationIsFilledWithItsIndex();

	thenEveryAllocationKeepsItsContent(cuTest);
}

void testCoalescingAllowsALargeAllocation(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAMemoryAmount();
	givenManyAllocations();
	givenAllTheAllocationsFreedInOrder();
	givenAlmostAllTheMemory();

	whenMemoryIsAllocated();

	thenSomeMemoryIsReturned(cuTest);
}

inline void givenAMemoryManager(CuTest *const cuTest) {
	void *memoryForMemoryManager = malloc(MEMORY_MANAGER_STATE_SIZE);
	if (memoryForMemoryManager == NULL) {
		CuFail(cuTest, "[givenAMemoryManager] Memory for Memory Manager cannot be null");
	}

	void *managedMemory = malloc(MANAGED_MEMORY_SIZE);
	if (managedMemory == NULL) {
		CuFail(cuTest, "[givenAMemoryManager] Managed Memory cannot be null");
	}

	memoryManager = createMemoryManager(memoryForMemoryManager, managedMemory, MANAGED_MEMORY_SIZE);
}

inline void givenAMemoryAmount(void) {
	memoryToAllocate = ALLOCATION_SIZE;
}

inline void givenMoreMemoryThanManaged(void) {
	memoryToAllocate = MANAGED_MEMORY_SIZE + 1;
}

inline void givenNoMemoryToAllocate(void) {
	memoryToAllocate = 0;
}

inline void givenAlmostAllTheMemory(void) {
	memoryToAllocate = ALMOST_ALL_THE_MEMORY;
}

inline void givenAnAllocation(void) {
	anAllocation = allocMemory(memoryManager, memoryToAllocate);
}

inline void givenManyAllocations(void) {
	for (size_t i = 0; i < MANY_ALLOCATIONS_QUANTITY; i++)
		manyAllocations[i] = allocMemory(memoryManager, memoryToAllocate);
}

inline void givenAllTheAllocationsFreedInOrder(void) {
	for (size_t i = 0; i < MANY_ALLOCATIONS_QUANTITY; i++)
		freeMemory(memoryManager, manyAllocations[i]);
}

inline void givenTheMemoryExhausted(void) {
	for (size_t i = 0; i < MAX_ALLOCATIONS_UNTIL_EXHAUSTED; i++)
		allocMemory(memoryManager, memoryToAllocate);
}

inline void whenMemoryIsAllocated(void) {
	allocatedMemory = allocMemory(memoryManager, memoryToAllocate);
}

inline void whenTheAllocationIsFreed(void) {
	freeMemory(memoryManager, anAllocation);
}

inline void whenTheAllocationIsFreedTwice(void) {
	freeMemory(memoryManager, anAllocation);
	freeMemory(memoryManager, anAllocation);
}

inline void whenNullIsFreed(void) {
	freeMemory(memoryManager, NULL);
}

inline void whenTheAllocationsAreFreedInReverseOrder(void) {
	for (size_t i = MANY_ALLOCATIONS_QUANTITY; i > 0; i--)
		freeMemory(memoryManager, manyAllocations[i - 1]);
}

inline void whenTheAllocationsAreFreedInterleaved(void) {
	for (size_t i = 0; i < MANY_ALLOCATIONS_QUANTITY; i += 2)
		freeMemory(memoryManager, manyAllocations[i]);
	for (size_t i = 1; i < MANY_ALLOCATIONS_QUANTITY; i += 2)
		freeMemory(memoryManager, manyAllocations[i]);
}

inline void whenEveryAllocationIsFilledWithItsIndex(void) {
	for (size_t i = 0; i < MANY_ALLOCATIONS_QUANTITY; i++)
		memset(manyAllocations[i], (int) i, memoryToAllocate);
}

inline void whenMemoryIsWritten(void) {
	*((char *) anAllocation) = WRITTEN_VALUE;
}

inline void whenMemoryInfoIsRequested(void) {
	memoryInfo = getMemoryInfo(memoryManager);
}

inline void thenSomeMemoryIsReturned(CuTest *const cuTest) {
	CuAssertPtrNotNull(cuTest, allocatedMemory);
}

inline void thenTheTwoAdressesAreDifferent(CuTest *const cuTest) {
	CuAssertTrue(cuTest, anAllocation != allocatedMemory);
}

inline void thenBothDoNotOverlap(CuTest *const cuTest) {
	int distance = (char *) anAllocation - (char *) allocatedMemory;
	distance = abs(distance);

	CuAssertTrue(cuTest, distance >= ALLOCATION_SIZE);
}

inline void thenMemorySuccessfullyWritten(CuTest *const cuTest) {
	uint8_t writtenValue = WRITTEN_VALUE;
	uint8_t readValue = *((uint8_t *) anAllocation);

	CuAssertIntEquals(cuTest, writtenValue, readValue);
}

inline void thenAllTheMemoryIsFree(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.total == MANAGED_MEMORY_SIZE);
	CuAssertTrue(cuTest, memoryInfo.used == 0);
	CuAssertTrue(cuTest, memoryInfo.free == MANAGED_MEMORY_SIZE);
}

inline void thenTheAllocationIsAccountedAsUsed(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.total == MANAGED_MEMORY_SIZE);
	CuAssertTrue(cuTest, memoryInfo.used >= ALLOCATION_SIZE);
	CuAssertTrue(cuTest, memoryInfo.used + memoryInfo.free == memoryInfo.total);
}

inline void thenNoMemoryIsReturned(CuTest *const cuTest) {
	CuAssertPtrEquals(cuTest, NULL, allocatedMemory);
}

inline void thenEveryAllocationKeepsItsContent(CuTest *const cuTest) {
	for (size_t i = 0; i < MANY_ALLOCATIONS_QUANTITY; i++) {
		CuAssertPtrNotNull(cuTest, manyAllocations[i]);
		for (size_t j = 0; j < memoryToAllocate; j++)
			CuAssertIntEquals(cuTest, (int) i, ((uint8_t *) manyAllocations[i])[j]);
	}
}
