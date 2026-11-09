#include <stddef.h>
#include <stdint.h>

#include "memory/memoryManager.h"
#include "memory/userMemory.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/UserMemoryTestSupport.h"
#include "syscalls/memorySyscalls.h"
#include "syscalls/MemorySyscallsTest.h"
#include "syscalls/syscallDispatcher.h"

#define BLOCK_SIZE 100
#define SIZE_LARGER_THAN_THE_MEMORY (10 * MANAGED_MEMORY_SIZE)
#define NO_ARGUMENT 0
#define NULL_ALLOCATION 0
#define OFFSET_INSIDE_THE_BLOCK 32
#define RESERVED_BYTES (MANAGED_MEMORY_SIZE / 4)

void testMallocSyscallReturnsAnAllocation(CuTest *const cuTest);
void testMallocSyscallReturnsNullWhenMemoryIsExhausted(CuTest *const cuTest);
void testFreeSyscallReleasesTheAllocation(CuTest *const cuTest);
void testFreeSyscallIgnoresAnUnknownPointer(CuTest *const cuTest);
void testFreeSyscallIgnoresAPointerInsideABlock(CuTest *const cuTest);
void testMemInfoSyscallReportsTheMemoryState(CuTest *const cuTest);
void testMemInfoSyscallWithoutBufferReturnsError(CuTest *const cuTest);
void testMemInfoSyscallDoesNotCountTheReserveAsFree(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test MemorySyscallsTests[] = {
	testMallocSyscallReturnsAnAllocation,
	testMallocSyscallReturnsNullWhenMemoryIsExhausted,
	testFreeSyscallReleasesTheAllocation,
	testFreeSyscallIgnoresAnUnknownPointer,
	testFreeSyscallIgnoresAPointerInsideABlock,
	testMemInfoSyscallReportsTheMemoryState,
	testMemInfoSyscallWithoutBufferReturnsError,
	testMemInfoSyscallDoesNotCountTheReserveAsFree};
static const size_t TestQuantity = sizeof(MemorySyscallsTests) / sizeof(MemorySyscallsTests[0]);

static MemoryManagerADT memoryManager;
static uint64_t result;
static size_t usedBeforeAllocating;
static uint8_t unknownMemory[BLOCK_SIZE];

static inline void givenRegisteredMemorySyscalls(CuTest *const cuTest);
static inline void givenRegisteredMemorySyscallsReserving(CuTest *const cuTest, size_t reservedBytes);
static inline uint64_t givenAnAllocationOf(size_t size);

static inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first);

CuSuite *getMemorySyscallsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, MemorySyscallsTests[i]);

	return suite;
}

void testMallocSyscallReturnsAnAllocation(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);

	whenTheSyscallIsDispatched(SYS_MALLOC, BLOCK_SIZE);

	CuAssertTrue(cuTest, result != NULL_ALLOCATION);
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used >= BLOCK_SIZE);
}

void testMallocSyscallReturnsNullWhenMemoryIsExhausted(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);

	whenTheSyscallIsDispatched(SYS_MALLOC, SIZE_LARGER_THAN_THE_MEMORY);

	CuAssertTrue(cuTest, result == NULL_ALLOCATION);
}

void testFreeSyscallReleasesTheAllocation(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);
	uint64_t allocation = givenAnAllocationOf(BLOCK_SIZE);

	whenTheSyscallIsDispatched(SYS_FREE, allocation);

	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == usedBeforeAllocating);
}

void testFreeSyscallIgnoresAnUnknownPointer(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);
	givenAnAllocationOf(BLOCK_SIZE);
	size_t usedWithTheAllocation = getMemoryInfo(memoryManager).used;

	whenTheSyscallIsDispatched(SYS_FREE, (uint64_t) unknownMemory);

	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == usedWithTheAllocation);
}

void testFreeSyscallIgnoresAPointerInsideABlock(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);
	uint64_t allocation = givenAnAllocationOf(BLOCK_SIZE);
	size_t usedWithTheAllocation = getMemoryInfo(memoryManager).used;

	whenTheSyscallIsDispatched(SYS_FREE, allocation + OFFSET_INSIDE_THE_BLOCK);

	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == usedWithTheAllocation);
}

void testMemInfoSyscallReportsTheMemoryState(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);
	givenAnAllocationOf(BLOCK_SIZE);
	MemoryInfo info;

	whenTheSyscallIsDispatched(SYS_MEM_INFO, (uint64_t) &info);

	CuAssertTrue(cuTest, result == 0);
	CuAssertTrue(cuTest, info.used == getMemoryInfo(memoryManager).used);
	CuAssertTrue(cuTest, info.total == getMemoryInfo(memoryManager).total);
	CuAssertTrue(cuTest, info.used > 0);
}

void testMemInfoSyscallWithoutBufferReturnsError(CuTest *const cuTest) {
	givenRegisteredMemorySyscalls(cuTest);

	whenTheSyscallIsDispatched(SYS_MEM_INFO, NO_ARGUMENT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

void testMemInfoSyscallDoesNotCountTheReserveAsFree(CuTest *const cuTest) {
	givenRegisteredMemorySyscallsReserving(cuTest, RESERVED_BYTES);
	MemoryInfo info;

	whenTheSyscallIsDispatched(SYS_MEM_INFO, (uint64_t) &info);

	CuAssertTrue(cuTest, info.free == getMemoryInfo(memoryManager).free - RESERVED_BYTES);
}

inline void givenRegisteredMemorySyscalls(CuTest *const cuTest) {
	givenRegisteredMemorySyscallsReserving(cuTest, NO_RESERVED_MEMORY);
}

inline void givenRegisteredMemorySyscallsReserving(CuTest *const cuTest, size_t reservedBytes) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	registerMemorySyscalls(createUserMemory(memoryManager, reservedBytes));
	usedBeforeAllocating = getMemoryInfo(memoryManager).used;
}

inline uint64_t givenAnAllocationOf(size_t size) {
	return syscallDispatcher(SYS_MALLOC, size, 0, 0);
}

inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first) {
	result = syscallDispatcher(number, first, 0, 0);
}
