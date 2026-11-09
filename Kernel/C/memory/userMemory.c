#include "memory/userMemory.h"

typedef struct UserBlock {
	struct UserBlock *next;
	struct UserBlock *previous;
	int64_t owner;
} UserBlock;

#define BLOCK_HEADER_SIZE ((sizeof(UserBlock) + MEMORY_ALIGNMENT - 1) / MEMORY_ALIGNMENT * MEMORY_ALIGNMENT)

struct UserMemoryCDT {
	MemoryManagerADT memoryManager;
	UserBlock *first;
	size_t reservedBytes;
};

static void *payloadOf(UserBlock *block) {
	return (uint8_t *) block + BLOCK_HEADER_SIZE;
}

static bool fitsWithTheHeader(size_t size) {
	return size <= SIZE_MAX - BLOCK_HEADER_SIZE;
}

static bool isEatingTheReserve(const UserMemoryADT userMemory) {
	return getMemoryInfo(userMemory->memoryManager).free < userMemory->reservedBytes;
}

static void linkFirst(UserMemoryADT userMemory, UserBlock *block) {
	block->previous = NULL;
	block->next = userMemory->first;
	if (block->next != NULL)
		block->next->previous = block;
	userMemory->first = block;
}

static void unlinkBlock(UserMemoryADT userMemory, UserBlock *block) {
	if (block->previous != NULL)
		block->previous->next = block->next;
	else
		userMemory->first = block->next;
	if (block->next != NULL)
		block->next->previous = block->previous;
}

static void release(UserMemoryADT userMemory, UserBlock *block) {
	unlinkBlock(userMemory, block);
	freeMemory(userMemory->memoryManager, block);
}

static UserBlock *findOwnedBlock(UserMemoryADT userMemory, int64_t owner, const void *allocation) {
	for (UserBlock *block = userMemory->first; block != NULL; block = block->next) {
		if (payloadOf(block) == allocation)
			return block->owner == owner ? block : NULL;
	}
	return NULL;
}

UserMemoryADT createUserMemory(MemoryManagerADT memoryManager, size_t reservedBytes) {
	UserMemoryADT userMemory = allocMemory(memoryManager, sizeof(struct UserMemoryCDT));
	if (userMemory == NULL)
		return NULL;

	userMemory->memoryManager = memoryManager;
	userMemory->first = NULL;
	userMemory->reservedBytes = reservedBytes;
	return userMemory;
}

void *userMemory_alloc(UserMemoryADT userMemory, int64_t owner, size_t size) {
	if (size == 0 || !fitsWithTheHeader(size))
		return NULL;

	UserBlock *block = allocMemory(userMemory->memoryManager, BLOCK_HEADER_SIZE + size);
	if (block == NULL)
		return NULL;

	if (isEatingTheReserve(userMemory)) {
		freeMemory(userMemory->memoryManager, block);
		return NULL;
	}

	block->owner = owner;
	linkFirst(userMemory, block);
	return payloadOf(block);
}

bool userMemory_free(UserMemoryADT userMemory, int64_t owner, void *allocation) {
	UserBlock *block = allocation == NULL ? NULL : findOwnedBlock(userMemory, owner, allocation);
	if (block == NULL)
		return false;

	release(userMemory, block);
	return true;
}

void userMemory_releaseAll(UserMemoryADT userMemory, int64_t owner) {
	UserBlock *block = userMemory->first;
	while (block != NULL) {
		UserBlock *next = block->next;
		if (block->owner == owner)
			release(userMemory, block);
		block = next;
	}
}

MemoryInfo userMemory_getInfo(const UserMemoryADT userMemory) {
	MemoryInfo info = getMemoryInfo(userMemory->memoryManager);
	size_t reservedAndFree = info.free < userMemory->reservedBytes ? info.free : userMemory->reservedBytes;

	info.total -= reservedAndFree;
	info.free -= reservedAndFree;
	return info;
}
