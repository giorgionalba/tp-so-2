#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "memory/memoryManager.h"
#include "memory/userMemory.h"
#include "memory/UserMemoryTest.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/UserMemoryTestSupport.h"

#define OWNER 1
#define ANOTHER_OWNER 2
#define OWNER_WITHOUT_MEMORY 3
#define BLOCK_SIZE 100
#define SIZE_LARGER_THAN_THE_MEMORY (10 * MANAGED_MEMORY_SIZE)
#define OFFSET_INSIDE_THE_BLOCK 32
#define FILL_VALUE 0xAB
#define BLOCKS_PER_OWNER 3
#define RESERVED_BYTES (MANAGED_MEMORY_SIZE / 4)
#define LARGE_BLOCK_SIZE (MANAGED_MEMORY_SIZE / 8)

void testAllocationReturnsUsableMemory(CuTest *const cuTest);
void testAllocationsAreAligned(CuTest *const cuTest);
void testZeroSizeUserAllocationReturnsNothing(CuTest *const cuTest);
void testAllocationLargerThanTheMemoryReturnsNothing(CuTest *const cuTest);
void testHugeAllocationDoesNotOverflow(CuTest *const cuTest);
void testFreeingAnOwnAllocationReleasesIt(CuTest *const cuTest);
void testFreeingAnAllocationOfAnotherOwnerIsRejected(CuTest *const cuTest);
void testFreeingAnUnknownPointerIsRejected(CuTest *const cuTest);
void testFreeingAPointerInsideABlockIsRejected(CuTest *const cuTest);
void testFreeingNullIsRejected(CuTest *const cuTest);
void testDoubleFreeIsRejected(CuTest *const cuTest);
void testReleasingAllFreesEveryBlockOfTheOwner(CuTest *const cuTest);
void testReleasingAllKeepsTheBlocksOfOtherOwners(CuTest *const cuTest);
void testReleasingAllOfAnOwnerWithoutMemoryChangesNothing(CuTest *const cuTest);
void testReleasedMemoryCanBeAllocatedAgain(CuTest *const cuTest);
void testAllocationThatKeepsTheReserveSucceeds(CuTest *const cuTest);
void testAllocationThatWouldEatTheReserveReturnsNothing(CuTest *const cuTest);
void testUserAllocationsNeverEatTheReserve(CuTest *const cuTest);
void testTheKernelCanAllocateWhenUsersReachedTheReserve(CuTest *const cuTest);
void testFreeingMakesRoomForUsersAfterReachingTheReserve(CuTest *const cuTest);
void testInfoWithoutAReserveMatchesTheMemoryManager(CuTest *const cuTest);
void testInfoDoesNotCountTheReserveAsFree(CuTest *const cuTest);
void testInfoDoesNotCountTheReserveInTheTotal(CuTest *const cuTest);
void testInfoKeepsTheUsedMemory(CuTest *const cuTest);
void testInfoReportsNoFreeMemoryWhenTheKernelTookTheReserve(CuTest *const cuTest);
void testAllocationLargerThanTheReportedFreeMemoryReturnsNothing(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test UserMemoryTests[] = {
	testAllocationReturnsUsableMemory,
	testAllocationsAreAligned,
	testZeroSizeUserAllocationReturnsNothing,
	testAllocationLargerThanTheMemoryReturnsNothing,
	testHugeAllocationDoesNotOverflow,
	testFreeingAnOwnAllocationReleasesIt,
	testFreeingAnAllocationOfAnotherOwnerIsRejected,
	testFreeingAnUnknownPointerIsRejected,
	testFreeingAPointerInsideABlockIsRejected,
	testFreeingNullIsRejected,
	testDoubleFreeIsRejected,
	testReleasingAllFreesEveryBlockOfTheOwner,
	testReleasingAllKeepsTheBlocksOfOtherOwners,
	testReleasingAllOfAnOwnerWithoutMemoryChangesNothing,
	testReleasedMemoryCanBeAllocatedAgain,
	testAllocationThatKeepsTheReserveSucceeds,
	testAllocationThatWouldEatTheReserveReturnsNothing,
	testUserAllocationsNeverEatTheReserve,
	testTheKernelCanAllocateWhenUsersReachedTheReserve,
	testFreeingMakesRoomForUsersAfterReachingTheReserve,
	testInfoWithoutAReserveMatchesTheMemoryManager,
	testInfoDoesNotCountTheReserveAsFree,
	testInfoDoesNotCountTheReserveInTheTotal,
	testInfoKeepsTheUsedMemory,
	testInfoReportsNoFreeMemoryWhenTheKernelTookTheReserve,
	testAllocationLargerThanTheReportedFreeMemoryReturnsNothing};
static const size_t TestQuantity = sizeof(UserMemoryTests) / sizeof(UserMemoryTests[0]);

static MemoryManagerADT memoryManager;
static UserMemoryADT userMemory;
static size_t usedBeforeAllocating;
static uint8_t unknownMemory[BLOCK_SIZE];

static inline void givenAUserMemory(CuTest *const cuTest);
static inline void givenAUserMemoryWithAReserve(CuTest *const cuTest);
static inline void givenUsersReachedTheReserve(void);
static inline void givenTheKernelTookAllTheMemory(void);
static inline void *givenAnAllocationOf(int64_t owner);
static inline void givenBlocksOf(int64_t owner, size_t quantity);

static inline void thenNoMemoryIsUsedByTheOwners(CuTest *const cuTest);
static inline void thenSomeMemoryIsStillUsed(CuTest *const cuTest);

CuSuite *getUserMemoryTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, UserMemoryTests[i]);

	return suite;
}

void testAllocationReturnsUsableMemory(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	uint8_t *allocation = userMemory_alloc(userMemory, OWNER, BLOCK_SIZE);

	CuAssertPtrNotNull(cuTest, allocation);
	memset(allocation, FILL_VALUE, BLOCK_SIZE);
	CuAssertTrue(cuTest, allocation[BLOCK_SIZE - 1] == FILL_VALUE);
}

void testAllocationsAreAligned(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, BLOCK_SIZE);

	CuAssertTrue(cuTest, (uintptr_t) allocation % MEMORY_ALIGNMENT == 0);
}

void testZeroSizeUserAllocationReturnsNothing(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, 0);

	CuAssertPtrEquals(cuTest, NULL, allocation);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testAllocationLargerThanTheMemoryReturnsNothing(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, SIZE_LARGER_THAN_THE_MEMORY);

	CuAssertPtrEquals(cuTest, NULL, allocation);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testHugeAllocationDoesNotOverflow(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, SIZE_MAX);

	CuAssertPtrEquals(cuTest, NULL, allocation);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testFreeingAnOwnAllocationReleasesIt(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	void *allocation = givenAnAllocationOf(OWNER);

	bool freed = userMemory_free(userMemory, OWNER, allocation);

	CuAssertTrue(cuTest, freed);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testFreeingAnAllocationOfAnotherOwnerIsRejected(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	void *allocation = givenAnAllocationOf(OWNER);

	bool freed = userMemory_free(userMemory, ANOTHER_OWNER, allocation);

	CuAssertTrue(cuTest, !freed);
	thenSomeMemoryIsStillUsed(cuTest);
}

void testFreeingAnUnknownPointerIsRejected(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	givenAnAllocationOf(OWNER);

	bool freed = userMemory_free(userMemory, OWNER, unknownMemory);

	CuAssertTrue(cuTest, !freed);
	thenSomeMemoryIsStillUsed(cuTest);
}

void testFreeingAPointerInsideABlockIsRejected(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	uint8_t *allocation = givenAnAllocationOf(OWNER);

	bool freed = userMemory_free(userMemory, OWNER, allocation + OFFSET_INSIDE_THE_BLOCK);

	CuAssertTrue(cuTest, !freed);
	thenSomeMemoryIsStillUsed(cuTest);
}

void testFreeingNullIsRejected(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	bool freed = userMemory_free(userMemory, OWNER, NULL);

	CuAssertTrue(cuTest, !freed);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testDoubleFreeIsRejected(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	void *allocation = givenAnAllocationOf(OWNER);
	userMemory_free(userMemory, OWNER, allocation);

	bool freed = userMemory_free(userMemory, OWNER, allocation);

	CuAssertTrue(cuTest, !freed);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testReleasingAllFreesEveryBlockOfTheOwner(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	givenBlocksOf(OWNER, BLOCKS_PER_OWNER);

	userMemory_releaseAll(userMemory, OWNER);

	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testReleasingAllKeepsTheBlocksOfOtherOwners(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	givenBlocksOf(OWNER, BLOCKS_PER_OWNER);
	void *survivor = givenAnAllocationOf(ANOTHER_OWNER);
	givenBlocksOf(OWNER, BLOCKS_PER_OWNER);

	userMemory_releaseAll(userMemory, OWNER);

	CuAssertTrue(cuTest, userMemory_free(userMemory, ANOTHER_OWNER, survivor));
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testReleasingAllOfAnOwnerWithoutMemoryChangesNothing(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	void *allocation = givenAnAllocationOf(OWNER);

	userMemory_releaseAll(userMemory, OWNER_WITHOUT_MEMORY);

	CuAssertTrue(cuTest, userMemory_free(userMemory, OWNER, allocation));
}

void testReleasedMemoryCanBeAllocatedAgain(CuTest *const cuTest) {
	givenAUserMemory(cuTest);
	givenBlocksOf(OWNER, BLOCKS_PER_OWNER);
	userMemory_releaseAll(userMemory, OWNER);

	void *allocation = userMemory_alloc(userMemory, ANOTHER_OWNER, BLOCK_SIZE);

	CuAssertPtrNotNull(cuTest, allocation);
}

void testAllocationThatKeepsTheReserveSucceeds(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, BLOCK_SIZE);

	CuAssertPtrNotNull(cuTest, allocation);
}

void testAllocationThatWouldEatTheReserveReturnsNothing(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);
	size_t sizeThatEatsTheReserve = getMemoryInfo(memoryManager).free - RESERVED_BYTES + 1;

	void *allocation = userMemory_alloc(userMemory, OWNER, sizeThatEatsTheReserve);

	CuAssertPtrEquals(cuTest, NULL, allocation);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

void testUserAllocationsNeverEatTheReserve(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);

	givenUsersReachedTheReserve();

	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).free >= RESERVED_BYTES);
}

void testTheKernelCanAllocateWhenUsersReachedTheReserve(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);
	givenUsersReachedTheReserve();

	void *allocation = allocMemory(memoryManager, BLOCK_SIZE);

	CuAssertPtrNotNull(cuTest, allocation);
}

void testFreeingMakesRoomForUsersAfterReachingTheReserve(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);
	void *firstAllocation = userMemory_alloc(userMemory, OWNER, LARGE_BLOCK_SIZE);
	givenUsersReachedTheReserve();
	userMemory_free(userMemory, OWNER, firstAllocation);

	void *allocation = userMemory_alloc(userMemory, OWNER, LARGE_BLOCK_SIZE);

	CuAssertPtrNotNull(cuTest, allocation);
}

void testInfoWithoutAReserveMatchesTheMemoryManager(CuTest *const cuTest) {
	givenAUserMemory(cuTest);

	MemoryInfo info = userMemory_getInfo(userMemory);

	CuAssertTrue(cuTest, info.total == getMemoryInfo(memoryManager).total);
	CuAssertTrue(cuTest, info.used == getMemoryInfo(memoryManager).used);
	CuAssertTrue(cuTest, info.free == getMemoryInfo(memoryManager).free);
}

void testInfoDoesNotCountTheReserveAsFree(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);

	MemoryInfo info = userMemory_getInfo(userMemory);

	CuAssertTrue(cuTest, info.free == getMemoryInfo(memoryManager).free - RESERVED_BYTES);
}

void testInfoDoesNotCountTheReserveInTheTotal(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);

	MemoryInfo info = userMemory_getInfo(userMemory);

	CuAssertTrue(cuTest, info.total == getMemoryInfo(memoryManager).total - RESERVED_BYTES);
}

void testInfoKeepsTheUsedMemory(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);
	givenAnAllocationOf(OWNER);

	MemoryInfo info = userMemory_getInfo(userMemory);

	CuAssertTrue(cuTest, info.used == getMemoryInfo(memoryManager).used);
}

void testInfoReportsNoFreeMemoryWhenTheKernelTookTheReserve(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);
	givenTheKernelTookAllTheMemory();

	MemoryInfo info = userMemory_getInfo(userMemory);

	CuAssertTrue(cuTest, info.free == 0);
	CuAssertTrue(cuTest, info.total == info.used);
}

void testAllocationLargerThanTheReportedFreeMemoryReturnsNothing(CuTest *const cuTest) {
	givenAUserMemoryWithAReserve(cuTest);

	void *allocation = userMemory_alloc(userMemory, OWNER, userMemory_getInfo(userMemory).free + 1);

	CuAssertPtrEquals(cuTest, NULL, allocation);
	thenNoMemoryIsUsedByTheOwners(cuTest);
}

inline void givenAUserMemory(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	userMemory = createUserMemory(memoryManager, NO_RESERVED_MEMORY);
	CuAssertPtrNotNull(cuTest, userMemory);
	usedBeforeAllocating = getMemoryInfo(memoryManager).used;
}

inline void givenAUserMemoryWithAReserve(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	userMemory = createUserMemory(memoryManager, RESERVED_BYTES);
	CuAssertPtrNotNull(cuTest, userMemory);
	usedBeforeAllocating = getMemoryInfo(memoryManager).used;
}

inline void givenUsersReachedTheReserve(void) {
	while (userMemory_alloc(userMemory, OWNER, LARGE_BLOCK_SIZE) != NULL)
		;
	while (userMemory_alloc(userMemory, OWNER, BLOCK_SIZE) != NULL)
		;
}

inline void givenTheKernelTookAllTheMemory(void) {
	while (allocMemory(memoryManager, LARGE_BLOCK_SIZE) != NULL)
		;
	while (allocMemory(memoryManager, BLOCK_SIZE) != NULL)
		;
}

inline void *givenAnAllocationOf(int64_t owner) {
	return userMemory_alloc(userMemory, owner, BLOCK_SIZE);
}

inline void givenBlocksOf(int64_t owner, size_t quantity) {
	for (size_t i = 0; i < quantity; i++)
		givenAnAllocationOf(owner);
}

inline void thenNoMemoryIsUsedByTheOwners(CuTest *const cuTest) {
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == usedBeforeAllocating);
}

inline void thenSomeMemoryIsStillUsed(CuTest *const cuTest) {
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used > usedBeforeAllocating);
}
