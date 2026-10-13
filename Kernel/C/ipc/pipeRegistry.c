#include <stddef.h>

#include "ipc/pipeRegistry.h"
#include "lib/stringUtils.h"

#define NO_NAME ""

typedef struct {
	char name[PIPE_NAME_CAPACITY];
	PipeADT pipe;
} Entry;

struct PipeRegistryCDT {
	MemoryManagerADT memoryManager;
	Blocker blocker;
	Entry entries[MAX_PIPES];
};

static bool isFree(const Entry *entry) {
	return entry->pipe == NULL;
}

static bool isAnonymous(const Entry *entry) {
	return stringsAreEqual(entry->name, NO_NAME);
}

static bool isValidName(const char *name) {
	size_t length = stringLength(name);
	return length > 0 && length < PIPE_NAME_CAPACITY;
}

static Entry *findByName(PipeRegistryADT registry, const char *name) {
	for (size_t i = 0; i < MAX_PIPES; i++) {
		Entry *entry = &registry->entries[i];
		if (!isFree(entry) && !isAnonymous(entry) && stringsAreEqual(entry->name, name))
			return entry;
	}
	return NULL;
}

static Entry *findByPipe(PipeRegistryADT registry, PipeADT pipe) {
	for (size_t i = 0; i < MAX_PIPES; i++) {
		if (registry->entries[i].pipe == pipe)
			return &registry->entries[i];
	}
	return NULL;
}

static Entry *createEntry(PipeRegistryADT registry, const char *name) {
	Entry *entry = findByPipe(registry, NULL);
	if (entry == NULL)
		return NULL;

	entry->pipe = createPipe(registry->memoryManager, registry->blocker);
	if (entry->pipe == NULL)
		return NULL;

	copyString(entry->name, name, PIPE_NAME_CAPACITY);
	return entry;
}

static void releaseEntry(Entry *entry) {
	destroyPipe(entry->pipe);
	entry->pipe = NULL;
	copyString(entry->name, NO_NAME, PIPE_NAME_CAPACITY);
}

static void attachEnd(PipeADT pipe, PipeEnd end) {
	if (end == PIPE_READ_END)
		pipe_addReader(pipe);
	else
		pipe_addWriter(pipe);
}

static void detachEnd(PipeADT pipe, PipeEnd end) {
	if (end == PIPE_READ_END)
		pipe_closeReader(pipe);
	else
		pipe_closeWriter(pipe);
}

PipeRegistryADT createPipeRegistry(MemoryManagerADT memoryManager, Blocker blocker) {
	PipeRegistryADT registry = allocMemory(memoryManager, sizeof(struct PipeRegistryCDT));
	if (registry == NULL)
		return NULL;

	registry->memoryManager = memoryManager;
	registry->blocker = blocker;
	for (size_t i = 0; i < MAX_PIPES; i++) {
		registry->entries[i].pipe = NULL;
		copyString(registry->entries[i].name, NO_NAME, PIPE_NAME_CAPACITY);
	}
	return registry;
}

void destroyPipeRegistry(PipeRegistryADT registry) {
	if (registry == NULL)
		return;

	for (size_t i = 0; i < MAX_PIPES; i++) {
		if (!isFree(&registry->entries[i]))
			releaseEntry(&registry->entries[i]);
	}
	freeMemory(registry->memoryManager, registry);
}

PipeADT pipeRegistry_lookup(PipeRegistryADT registry, const char *name) {
	if (!isValidName(name))
		return NULL;

	Entry *entry = findByName(registry, name);
	if (entry == NULL)
		entry = createEntry(registry, name);
	return entry == NULL ? NULL : entry->pipe;
}

PipeADT pipeRegistry_createAnonymous(PipeRegistryADT registry) {
	Entry *entry = createEntry(registry, NO_NAME);
	return entry == NULL ? NULL : entry->pipe;
}

bool pipeRegistry_attach(PipeRegistryADT registry, PipeADT pipe, PipeEnd end) {
	if (pipe == NULL || findByPipe(registry, pipe) == NULL)
		return false;

	attachEnd(pipe, end);
	return true;
}

void pipeRegistry_close(PipeRegistryADT registry, PipeADT pipe, PipeEnd end) {
	Entry *entry = pipe == NULL ? NULL : findByPipe(registry, pipe);
	if (entry == NULL)
		return;

	detachEnd(pipe, end);
	if (pipe_isUnused(pipe))
		releaseEntry(entry);
}

void pipeRegistry_releaseIfUnused(PipeRegistryADT registry, PipeADT pipe) {
	Entry *entry = pipe == NULL ? NULL : findByPipe(registry, pipe);
	if (entry != NULL && pipe_isUnused(pipe))
		releaseEntry(entry);
}
