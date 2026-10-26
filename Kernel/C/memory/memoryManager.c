#include "memory/memoryManager.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HEADER_UNITS 1
#define MIN_MANAGED_UNITS 2
#define SENTINEL_UNITS 0

typedef union {
	long asLong;
	long long asLongLong;
	long double asLongDouble;
	double asDouble;
	void *asPointer;
	void (*asFunctionPointer)(void);
} StrictestAlignment;

typedef union Header {
	struct {
		union Header *next;
		uint64_t units;
	} block;
	StrictestAlignment alignment;
} Header;

typedef struct MemoryManagerCDT {
	Header sentinel;
	Header *searchStart;
	uint64_t totalUnits;
	uint64_t freeUnits;
} MemoryManagerCDT;

static size_t unitsFor(size_t bytes) {
	return (bytes + sizeof(Header) - 1) / sizeof(Header);
}

static uintptr_t alignToHeader(uintptr_t address) {
	return unitsFor(address) * sizeof(Header);
}

static void *payloadOf(Header *block) {
	return (void *) (block + HEADER_UNITS);
}

static Header *headerOf(void *allocation) {
	return (Header *) allocation - HEADER_UNITS;
}

static bool isAdjacent(const Header *block, const Header *following) {
	return block + block->block.units == following;
}

static void initializeFreeList(MemoryManagerADT manager, Header *wholeBlock, size_t managedUnits) {
	wholeBlock->block.units = managedUnits;
	wholeBlock->block.next = &manager->sentinel;
	manager->sentinel.block.units = SENTINEL_UNITS;
	manager->sentinel.block.next = wholeBlock;
	manager->searchStart = &manager->sentinel;
	manager->totalUnits = managedUnits;
	manager->freeUnits = managedUnits;
}

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize) {
	if (memoryForMemoryManager == NULL || managedMemory == NULL)
		return NULL;

	MemoryManagerADT manager = (MemoryManagerADT) memoryForMemoryManager;
	uintptr_t managedStart = alignToHeader((uintptr_t) managedMemory);
	uintptr_t managedEnd = (uintptr_t) managedMemory + managedMemorySize;
	if (managedEnd <= managedStart)
		return NULL;

	size_t managedUnits = (managedEnd - managedStart) / sizeof(Header);
	if (managedUnits < MIN_MANAGED_UNITS)
		return NULL;

	initializeFreeList(manager, (Header *) managedStart, managedUnits);
	return manager;
}

static Header *takeUnits(Header *previous, Header *candidate, size_t requiredUnits) {
	if (candidate->block.units == requiredUnits) {
		previous->block.next = candidate->block.next;
		return candidate;
	}

	candidate->block.units -= requiredUnits;
	Header *tail = candidate + candidate->block.units;
	tail->block.units = requiredUnits;
	return tail;
}

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate) {
	MemoryManagerADT manager = memoryManager;
	if (manager == NULL || memoryToAllocate == 0 || memoryToAllocate > manager->totalUnits * sizeof(Header))
		return NULL;

	size_t requiredUnits = unitsFor(memoryToAllocate) + HEADER_UNITS;
	Header *previous = manager->searchStart;
	for (Header *candidate = previous->block.next;; previous = candidate, candidate = candidate->block.next) {
		if (candidate->block.units >= requiredUnits) {
			Header *allocated = takeUnits(previous, candidate, requiredUnits);
			manager->searchStart = previous;
			manager->freeUnits -= requiredUnits;
			return payloadOf(allocated);
		}
		if (candidate == manager->searchStart)
			return NULL;
	}
}

static bool liesRightAfter(const Header *freed, const Header *block) {
	return freed > block && freed < block->block.next;
}

static bool isTheHighestFreeBlock(const Header *block) {
	return block >= block->block.next;
}

static bool liesBeyondTheEnds(const Header *freed, const Header *highest) {
	return freed > highest || freed < highest->block.next;
}

static bool isInside(const Header *freed, const Header *block) {
	return freed >= block && freed < block + block->block.units;
}

static Header *findPreviousFree(MemoryManagerADT manager, const Header *freed) {
	Header *previousFree = manager->searchStart;
	while (!liesRightAfter(freed, previousFree)) {
		if (isTheHighestFreeBlock(previousFree) && liesBeyondTheEnds(freed, previousFree))
			return previousFree;
		if (freed == previousFree)
			return NULL;
		previousFree = previousFree->block.next;
	}
	return previousFree;
}

static void mergeWithNext(MemoryManagerADT manager, Header *freed, Header *previousFree) {
	Header *next = previousFree->block.next;
	if (isAdjacent(freed, next) && next != &manager->sentinel) {
		freed->block.units += next->block.units;
		freed->block.next = next->block.next;
	} else {
		freed->block.next = next;
	}
}

static void mergeWithPrevious(MemoryManagerADT manager, Header *previousFree, Header *freed) {
	if (isAdjacent(previousFree, freed) && previousFree != &manager->sentinel) {
		previousFree->block.units += freed->block.units;
		previousFree->block.next = freed->block.next;
	} else {
		previousFree->block.next = freed;
	}
}

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation) {
	MemoryManagerADT manager = memoryManager;
	if (manager == NULL || allocation == NULL)
		return;

	Header *freed = headerOf(allocation);
	Header *previousFree = findPreviousFree(manager, freed);
	if (previousFree == NULL || isInside(freed, previousFree))
		return;

	manager->freeUnits += freed->block.units;
	mergeWithNext(manager, freed, previousFree);
	mergeWithPrevious(manager, previousFree, freed);
	manager->searchStart = previousFree;
}

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager) {
	MemoryInfo info = {0, 0, 0};
	if (memoryManager == NULL)
		return info;

	info.total = memoryManager->totalUnits * sizeof(Header);
	info.free = memoryManager->freeUnits * sizeof(Header);
	info.used = info.total - info.free;
	return info;
}
