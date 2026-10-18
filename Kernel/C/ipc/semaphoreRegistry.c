#include <stddef.h>

#include "ipc/semaphoreRegistry.h"
#include "lib/queue.h"
#include "lib/stringUtils.h"
#include "sync/processElement.h"

#define NO_NAME ""

typedef struct {
	char name[SEMAPHORE_NAME_CAPACITY];
	SemaphoreADT semaphore;
	QueueADT holders;
} Entry;

struct SemaphoreRegistryCDT {
	MemoryManagerADT memoryManager;
	Blocker blocker;
	Entry entries[MAX_SEMAPHORES];
};

static bool isFree(const Entry *entry) {
	return entry->semaphore == NULL;
}

static bool isValidName(const char *name) {
	size_t length = stringLength(name);
	return length > 0 && length < SEMAPHORE_NAME_CAPACITY;
}

static bool isHeldBy(const Entry *entry, int64_t process) {
	return isInQueue(entry->holders, processAsQueueElement(process));
}

static Entry *findByName(SemaphoreRegistryADT registry, const char *name) {
	for (size_t i = 0; i < MAX_SEMAPHORES; i++) {
		Entry *entry = &registry->entries[i];
		if (!isFree(entry) && stringsAreEqual(entry->name, name))
			return entry;
	}
	return NULL;
}

static Entry *findHeldBy(SemaphoreRegistryADT registry, int64_t process, const char *name) {
	Entry *entry = findByName(registry, name);
	return entry != NULL && isHeldBy(entry, process) ? entry : NULL;
}

static Entry *findFreeEntry(SemaphoreRegistryADT registry) {
	for (size_t i = 0; i < MAX_SEMAPHORES; i++) {
		if (isFree(&registry->entries[i]))
			return &registry->entries[i];
	}
	return NULL;
}

static void releaseEntry(Entry *entry) {
	destroySemaphore(entry->semaphore);
	destroyQueue(entry->holders);
	entry->semaphore = NULL;
	entry->holders = NULL;
	copyString(entry->name, NO_NAME, SEMAPHORE_NAME_CAPACITY);
}

static Entry *createEntry(SemaphoreRegistryADT registry, const char *name, uint64_t initialValue) {
	Entry *entry = findFreeEntry(registry);
	if (entry == NULL)
		return NULL;

	entry->semaphore = createSemaphore(registry->memoryManager, registry->blocker, initialValue);
	entry->holders = createQueue(registry->memoryManager);
	if (entry->semaphore == NULL || entry->holders == NULL) {
		releaseEntry(entry);
		return NULL;
	}

	copyString(entry->name, name, SEMAPHORE_NAME_CAPACITY);
	return entry;
}

static void releaseIfUnused(Entry *entry) {
	if (isQueueEmpty(entry->holders))
		releaseEntry(entry);
}

static bool addHolder(Entry *entry, int64_t process) {
	return isHeldBy(entry, process) || enqueue(entry->holders, processAsQueueElement(process));
}

static void removeHolder(Entry *entry, int64_t process) {
	removeFromQueue(entry->holders, processAsQueueElement(process));
	releaseIfUnused(entry);
}

SemaphoreRegistryADT createSemaphoreRegistry(MemoryManagerADT memoryManager, Blocker blocker) {
	SemaphoreRegistryADT registry = allocMemory(memoryManager, sizeof(struct SemaphoreRegistryCDT));
	if (registry == NULL)
		return NULL;

	registry->memoryManager = memoryManager;
	registry->blocker = blocker;
	for (size_t i = 0; i < MAX_SEMAPHORES; i++) {
		registry->entries[i].semaphore = NULL;
		registry->entries[i].holders = NULL;
		copyString(registry->entries[i].name, NO_NAME, SEMAPHORE_NAME_CAPACITY);
	}
	return registry;
}

void destroySemaphoreRegistry(SemaphoreRegistryADT registry) {
	if (registry == NULL)
		return;

	for (size_t i = 0; i < MAX_SEMAPHORES; i++) {
		if (!isFree(&registry->entries[i]))
			releaseEntry(&registry->entries[i]);
	}
	freeMemory(registry->memoryManager, registry);
}

bool semaphoreRegistry_open(SemaphoreRegistryADT registry, int64_t process, const char *name, uint64_t initialValue) {
	if (!isValidName(name))
		return false;

	Entry *entry = findByName(registry, name);
	if (entry == NULL)
		entry = createEntry(registry, name, initialValue);
	if (entry == NULL)
		return false;

	if (addHolder(entry, process))
		return true;

	releaseIfUnused(entry);
	return false;
}

SemaphoreADT semaphoreRegistry_find(SemaphoreRegistryADT registry, int64_t process, const char *name) {
	Entry *entry = findHeldBy(registry, process, name);
	return entry == NULL ? NULL : entry->semaphore;
}

bool semaphoreRegistry_close(SemaphoreRegistryADT registry, int64_t process, const char *name) {
	Entry *entry = findHeldBy(registry, process, name);
	if (entry == NULL)
		return false;

	removeHolder(entry, process);
	return true;
}

void semaphoreRegistry_releaseAll(SemaphoreRegistryADT registry, int64_t process) {
	for (size_t i = 0; i < MAX_SEMAPHORES; i++) {
		Entry *entry = &registry->entries[i];
		if (isFree(entry) || !isHeldBy(entry, process))
			continue;

		semaphore_forget(entry->semaphore, process);
		removeHolder(entry, process);
	}
}
