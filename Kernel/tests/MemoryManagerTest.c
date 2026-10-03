#include <stdint.h>
#include <stdlib.h>

#include "CuTest.h"
#include "memoryManager.h"
#include "MemoryManagerTest.h"

#define MANAGED_MEMORY_SIZE 20480
#define ALLOCATION_SIZE 1024
#define WRITTEN_VALUE 'a'

void testAllocMemory(CuTest *const cuTest);
void testTwoAllocations(CuTest *const cuTest);
void testWriteMemory(CuTest *const cuTest);
void testMemoryInfoWithoutAllocations(CuTest *const cuTest);
void testMemoryInfoAfterAnAllocation(CuTest *const cuTest);
void testAllocationLargerThanTheManagedMemory(CuTest *const cuTest);

static const size_t TestQuantity = 6;
static const Test MemoryManagerTests[] = {
	testAllocMemory,
	testTwoAllocations,
	testWriteMemory,
	testMemoryInfoWithoutAllocations,
	testMemoryInfoAfterAnAllocation,
	testAllocationLargerThanTheManagedMemory};

static inline void givenAMemoryManager(CuTest *const cuTest);
static inline void givenAMemoryAmount(void);
static inline void givenAnAllocation(void);
static inline void givenMoreMemoryThanManaged(void);

static inline void whenMemoryIsAllocated(void);
static inline void whenMemoryIsWritten(void);
static inline void whenMemoryInfoIsRequested(void);

static inline void thenSomeMemoryIsReturned(CuTest *const cuTest);
static inline void thenTheTwoAdressesAreDifferent(CuTest *const cuTest);
static inline void thenBothDoNotOverlap(CuTest *const cuTest);
static inline void thenMemorySuccessfullyWritten(CuTest *const cuTest);
static inline void thenAllTheMemoryIsFree(CuTest *const cuTest);
static inline void thenTheAllocationIsAccountedAsUsed(CuTest *const cuTest);
static inline void thenNoMemoryIsReturned(CuTest *const cuTest);

static MemoryManagerADT memoryManager;

static size_t memoryToAllocate;

static void *allocatedMemory = NULL;
static void *anAllocation = NULL;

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

inline void givenAnAllocation(void) {
	anAllocation = allocMemory(memoryManager, memoryToAllocate);
}

inline void whenMemoryIsAllocated(void) {
	allocatedMemory = allocMemory(memoryManager, memoryToAllocate);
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
