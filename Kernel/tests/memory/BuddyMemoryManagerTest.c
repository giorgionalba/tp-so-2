#include <stdint.h>

#include "memory/BuddyMemoryManagerTest.h"
#include "memory/memoryManager.h"
#include "memory/MemoryManagerTest.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define SMALL_ALLOCATION_SIZE 100
#define TINY_ALLOCATION_SIZE 1
#define SLIGHTLY_LARGER_TINY_ALLOCATION_SIZE 2
#define REQUEST_NEEDING_A_BIGGER_BLOCK 64
#define LARGER_THAN_THE_LARGEST_BLOCK 16384
#define TOO_SMALL_MANAGED_MEMORY_SIZE 8
#define MAX_TINY_BLOCKS 512
#define BUDDIES_QUANTITY 2
#define OUTSIDE_MEMORY_SIZE 256

void testUsedMemoryIsAPowerOfTwo(CuTest *const cuTest);
void testSizesRoundedToTheSameBlockUseTheSameMemory(CuTest *const cuTest);
void testFreeingTwoBuddiesMergesThemIntoABiggerBlock(CuTest *const cuTest);
void testRegionThatIsNotAPowerOfTwoIsFullyUsable(CuTest *const cuTest);
void testAllocationLargerThanTheLargestBlockReturnsNothing(CuTest *const cuTest);
void testRegionSmallerThanTheMinimumBlockCannotBeManaged(CuTest *const cuTest);
void testFreeingAPointerOutsideTheRegionChangesNothing(CuTest *const cuTest);

static const Test BuddyMemoryManagerTests[] = {
	testUsedMemoryIsAPowerOfTwo,
	testSizesRoundedToTheSameBlockUseTheSameMemory,
	testFreeingTwoBuddiesMergesThemIntoABiggerBlock,
	testRegionThatIsNotAPowerOfTwoIsFullyUsable,
	testAllocationLargerThanTheLargestBlockReturnsNothing,
	testRegionSmallerThanTheMinimumBlockCannotBeManaged,
	testFreeingAPointerOutsideTheRegionChangesNothing};
static const size_t TestQuantity = sizeof(BuddyMemoryManagerTests) / sizeof(BuddyMemoryManagerTests[0]);

static inline void givenAMemoryManager(CuTest *const cuTest);
static inline void givenAnAllocationOf(size_t size);
static inline void givenTheUsedMemoryRemembered(void);
static inline void givenTheMemoryFilledWithTinyBlocks(void);
static inline void givenTheFirstTwoTinyBlocksFreed(void);

static inline void whenMemoryIsAllocated(size_t size);
static inline void whenMemoryInfoIsRequested(void);
static inline void whenAMemoryManagerIsCreatedOverATooSmallRegion(CuTest *const cuTest);
static inline void whenAPointerOutsideTheRegionIsFreed(void);

static inline void thenTheUsedMemoryIsAPowerOfTwo(CuTest *const cuTest);
static inline void thenTheUsedMemoryIsTwiceTheRemembered(CuTest *const cuTest);
static inline void thenTheUsedMemoryIsTheRemembered(CuTest *const cuTest);
static inline void thenSomeMemoryIsReturned(CuTest *const cuTest);
static inline void thenNoMemoryIsReturned(CuTest *const cuTest);
static inline void thenAllTheMemoryIsUsed(CuTest *const cuTest);
static inline void thenNoMemoryManagerIsReturned(CuTest *const cuTest);

static MemoryManagerADT memoryManager;
static MemoryManagerADT createdMemoryManager;

static void *allocatedMemory = NULL;
static void *tinyBlocks[MAX_TINY_BLOCKS];
static size_t tinyBlocksQuantity;

static size_t rememberedUsedMemory;
static MemoryInfo memoryInfo;

static char outsideMemory[OUTSIDE_MEMORY_SIZE];

CuSuite *getBuddyMemoryManagerTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, BuddyMemoryManagerTests[i]);

	return suite;
}

void testUsedMemoryIsAPowerOfTwo(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAnAllocationOf(SMALL_ALLOCATION_SIZE);

	whenMemoryInfoIsRequested();

	thenTheUsedMemoryIsAPowerOfTwo(cuTest);
}

void testSizesRoundedToTheSameBlockUseTheSameMemory(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAnAllocationOf(TINY_ALLOCATION_SIZE);
	givenTheUsedMemoryRemembered();

	whenMemoryIsAllocated(SLIGHTLY_LARGER_TINY_ALLOCATION_SIZE);
	whenMemoryInfoIsRequested();

	thenTheUsedMemoryIsTwiceTheRemembered(cuTest);
}

void testFreeingTwoBuddiesMergesThemIntoABiggerBlock(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTheMemoryFilledWithTinyBlocks();
	givenTheFirstTwoTinyBlocksFreed();

	whenMemoryIsAllocated(REQUEST_NEEDING_A_BIGGER_BLOCK);

	thenSomeMemoryIsReturned(cuTest);
}

void testRegionThatIsNotAPowerOfTwoIsFullyUsable(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenTheMemoryFilledWithTinyBlocks();

	whenMemoryInfoIsRequested();

	thenAllTheMemoryIsUsed(cuTest);
}

void testAllocationLargerThanTheLargestBlockReturnsNothing(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);

	whenMemoryIsAllocated(LARGER_THAN_THE_LARGEST_BLOCK);

	thenNoMemoryIsReturned(cuTest);
}

void testRegionSmallerThanTheMinimumBlockCannotBeManaged(CuTest *const cuTest) {
	whenAMemoryManagerIsCreatedOverATooSmallRegion(cuTest);

	thenNoMemoryManagerIsReturned(cuTest);
}

void testFreeingAPointerOutsideTheRegionChangesNothing(CuTest *const cuTest) {
	givenAMemoryManager(cuTest);
	givenAnAllocationOf(SMALL_ALLOCATION_SIZE);
	givenTheUsedMemoryRemembered();

	whenAPointerOutsideTheRegionIsFreed();
	whenMemoryInfoIsRequested();

	thenTheUsedMemoryIsTheRemembered(cuTest);
}

inline void givenAMemoryManager(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
}

inline void givenAnAllocationOf(size_t size) {
	allocMemory(memoryManager, size);
}

inline void givenTheUsedMemoryRemembered(void) {
	rememberedUsedMemory = getMemoryInfo(memoryManager).used;
}

inline void givenTheMemoryFilledWithTinyBlocks(void) {
	tinyBlocksQuantity = 0;
	void *block = allocMemory(memoryManager, TINY_ALLOCATION_SIZE);
	while (block != NULL && tinyBlocksQuantity < MAX_TINY_BLOCKS) {
		tinyBlocks[tinyBlocksQuantity++] = block;
		block = allocMemory(memoryManager, TINY_ALLOCATION_SIZE);
	}
}

inline void givenTheFirstTwoTinyBlocksFreed(void) {
	for (size_t i = 0; i < BUDDIES_QUANTITY; i++)
		freeMemory(memoryManager, tinyBlocks[i]);
}

inline void whenMemoryIsAllocated(size_t size) {
	allocatedMemory = allocMemory(memoryManager, size);
}

inline void whenMemoryInfoIsRequested(void) {
	memoryInfo = getMemoryInfo(memoryManager);
}

inline void whenAMemoryManagerIsCreatedOverATooSmallRegion(CuTest *const cuTest) {
	createdMemoryManager = createMemoryManagerOverFreshMemory(cuTest, TOO_SMALL_MANAGED_MEMORY_SIZE);
}

inline void whenAPointerOutsideTheRegionIsFreed(void) {
	freeMemory(memoryManager, outsideMemory);
}

inline void thenTheUsedMemoryIsAPowerOfTwo(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.used != 0);
	CuAssertTrue(cuTest, (memoryInfo.used & (memoryInfo.used - 1)) == 0);
}

inline void thenTheUsedMemoryIsTwiceTheRemembered(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.used == 2 * rememberedUsedMemory);
}

inline void thenTheUsedMemoryIsTheRemembered(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.used == rememberedUsedMemory);
}

inline void thenSomeMemoryIsReturned(CuTest *const cuTest) {
	CuAssertPtrNotNull(cuTest, allocatedMemory);
}

inline void thenNoMemoryIsReturned(CuTest *const cuTest) {
	CuAssertPtrEquals(cuTest, NULL, allocatedMemory);
}

inline void thenAllTheMemoryIsUsed(CuTest *const cuTest) {
	CuAssertTrue(cuTest, memoryInfo.total == MANAGED_MEMORY_SIZE);
	CuAssertTrue(cuTest, memoryInfo.used == memoryInfo.total);
	CuAssertTrue(cuTest, memoryInfo.free == 0);
}

inline void thenNoMemoryManagerIsReturned(CuTest *const cuTest) {
	CuAssertPtrEquals(cuTest, NULL, createdMemoryManager);
}
