#include "memory/memoryManager.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MIN_ORDER 6
#define MAX_ORDERS 64
#define MIN_BLOCK_SIZE ((size_t) 1 << MIN_ORDER)

typedef struct BlockHeader {
	struct BlockHeader *next;
	struct BlockHeader *previous;
	uint8_t order;
	bool isFree;
} BlockHeader;

#define ALIGN_UP(value) (((value) + MEMORY_ALIGNMENT - 1) / MEMORY_ALIGNMENT * MEMORY_ALIGNMENT)
#define HEADER_SIZE ALIGN_UP(sizeof(BlockHeader))

typedef struct MemoryManagerCDT {
	uint8_t *regionStart;
	size_t regionSize;
	size_t freeBytes;
	BlockHeader *freeLists[MAX_ORDERS];
} MemoryManagerCDT;

static size_t blockSize(unsigned order) {
	return (size_t) 1 << order;
}

static size_t offsetOf(MemoryManagerADT mm, BlockHeader *block) {
	return (uint8_t *) block - mm->regionStart;
}

static bool isInsideRegion(MemoryManagerADT mm, BlockHeader *block) {
	uint8_t *address = (uint8_t *) block;
	return address >= mm->regionStart && address < mm->regionStart + mm->regionSize;
}

static unsigned orderForBytes(size_t bytes) {
	unsigned order = MIN_ORDER;
	while (blockSize(order) < bytes)
		order++;
	return order;
}

static unsigned largestOrderFitting(size_t bytes) {
	unsigned order = MIN_ORDER;
	while (order + 1 < MAX_ORDERS && blockSize(order + 1) <= bytes)
		order++;
	return order;
}

static BlockHeader *smallestFreeBlockFrom(MemoryManagerADT mm, unsigned order) {
	for (; order < MAX_ORDERS; order++) {
		if (mm->freeLists[order] != NULL)
			return mm->freeLists[order];
	}
	return NULL;
}

static void pushFreeBlock(MemoryManagerADT mm, BlockHeader *block) {
	block->isFree = true;
	block->previous = NULL;
	block->next = mm->freeLists[block->order];
	if (block->next != NULL)
		block->next->previous = block;
	mm->freeLists[block->order] = block;
}

static void removeFreeBlock(MemoryManagerADT mm, BlockHeader *block) {
	if (block->previous != NULL)
		block->previous->next = block->next;
	else
		mm->freeLists[block->order] = block->next;
	if (block->next != NULL)
		block->next->previous = block->previous;
}

static void makeFreeBlock(MemoryManagerADT mm, uint8_t *address, unsigned order) {
	BlockHeader *block = (BlockHeader *) address;
	block->order = order;
	pushFreeBlock(mm, block);
}

static void carveRegion(MemoryManagerADT mm, size_t availableBytes) {
	size_t remaining = availableBytes;
	while (remaining >= MIN_BLOCK_SIZE) {
		unsigned order = largestOrderFitting(remaining);
		makeFreeBlock(mm, mm->regionStart + mm->regionSize, order);
		mm->regionSize += blockSize(order);
		mm->freeBytes += blockSize(order);
		remaining -= blockSize(order);
	}
}

static void splitDownTo(MemoryManagerADT mm, BlockHeader *block, unsigned order) {
	while (block->order > order) {
		block->order--;
		makeFreeBlock(mm, (uint8_t *) block + blockSize(block->order), block->order);
	}
}

static BlockHeader *freeBuddyOf(MemoryManagerADT mm, BlockHeader *block) {
	size_t size = blockSize(block->order);
	size_t buddyOffset = offsetOf(mm, block) ^ size;
	if (buddyOffset + size > mm->regionSize)
		return NULL;

	BlockHeader *buddy = (BlockHeader *) (mm->regionStart + buddyOffset);
	return buddy->isFree && buddy->order == block->order ? buddy : NULL;
}

static BlockHeader *mergeWithFreeBuddies(MemoryManagerADT mm, BlockHeader *block) {
	BlockHeader *buddy = freeBuddyOf(mm, block);
	while (buddy != NULL) {
		removeFreeBlock(mm, buddy);
		block = buddy < block ? buddy : block;
		block->order++;
		buddy = freeBuddyOf(mm, block);
	}
	return block;
}

MemoryManagerADT createMemoryManager(void *restrict memoryForMemoryManager, void *restrict managedMemory, size_t managedMemorySize) {
	if (memoryForMemoryManager == NULL || managedMemory == NULL)
		return NULL;

	uintptr_t alignedStart = ALIGN_UP((uintptr_t) managedMemory);
	size_t alignmentPadding = alignedStart - (uintptr_t) managedMemory;
	if (managedMemorySize < alignmentPadding + MIN_BLOCK_SIZE)
		return NULL;

	MemoryManagerADT mm = (MemoryManagerADT) memoryForMemoryManager;
	mm->regionStart = (uint8_t *) alignedStart;
	mm->regionSize = 0;
	mm->freeBytes = 0;
	for (unsigned order = 0; order < MAX_ORDERS; order++)
		mm->freeLists[order] = NULL;

	carveRegion(mm, managedMemorySize - alignmentPadding);
	return mm;
}

void *allocMemory(MemoryManagerADT restrict memoryManager, size_t memoryToAllocate) {
	MemoryManagerADT mm = memoryManager;
	if (mm == NULL || memoryToAllocate == 0 || memoryToAllocate > mm->regionSize)
		return NULL;

	unsigned wantedOrder = orderForBytes(memoryToAllocate + HEADER_SIZE);
	BlockHeader *block = smallestFreeBlockFrom(mm, wantedOrder);
	if (block == NULL)
		return NULL;

	removeFreeBlock(mm, block);
	block->isFree = false;
	splitDownTo(mm, block, wantedOrder);
	mm->freeBytes -= blockSize(wantedOrder);
	return (uint8_t *) block + HEADER_SIZE;
}

void freeMemory(MemoryManagerADT restrict memoryManager, void *allocation) {
	MemoryManagerADT mm = memoryManager;
	if (mm == NULL || allocation == NULL)
		return;

	BlockHeader *block = (BlockHeader *) ((uint8_t *) allocation - HEADER_SIZE);
	if (!isInsideRegion(mm, block) || block->isFree)
		return;

	block->isFree = true;
	mm->freeBytes += blockSize(block->order);
	pushFreeBlock(mm, mergeWithFreeBuddies(mm, block));
}

MemoryInfo getMemoryInfo(MemoryManagerADT memoryManager) {
	MemoryInfo info = {0, 0, 0};
	if (memoryManager == NULL)
		return info;

	info.total = memoryManager->regionSize;
	info.free = memoryManager->freeBytes;
	info.used = info.total - info.free;
	return info;
}
