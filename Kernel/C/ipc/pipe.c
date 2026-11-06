#include <stdbool.h>
#include <stddef.h>

#include "arch/cpu.h"
#include "ipc/pipe.h"
#include "sync/waitQueue.h"

struct PipeCDT {
	MemoryManagerADT memoryManager;
	char data[PIPE_CAPACITY];
	uint64_t firstIndex;
	uint64_t size;
	uint64_t readers;
	uint64_t writers;
	WaitQueueADT waitingReaders;
	WaitQueueADT waitingWriters;
	WaitQueueADT waitingForAReader;
	WaitQueueADT waitingForAWriter;
};

static bool isEmpty(const PipeADT pipe) {
	return pipe->size == 0;
}

static bool isFull(const PipeADT pipe) {
	return pipe->size == PIPE_CAPACITY;
}

static uint64_t takeBytes(PipeADT pipe, char *buffer, uint64_t count) {
	uint64_t taken = 0;
	while (taken < count && !isEmpty(pipe)) {
		buffer[taken++] = pipe->data[pipe->firstIndex];
		pipe->firstIndex = (pipe->firstIndex + 1) % PIPE_CAPACITY;
		pipe->size--;
	}
	return taken;
}

static uint64_t storeBytes(PipeADT pipe, const char *buffer, uint64_t count) {
	uint64_t stored = 0;
	while (stored < count && !isFull(pipe)) {
		pipe->data[(pipe->firstIndex + pipe->size) % PIPE_CAPACITY] = buffer[stored++];
		pipe->size++;
	}
	return stored;
}

static bool waitForData(PipeADT pipe) {
	while (isEmpty(pipe) && pipe->writers > 0) {
		if (!waitQueue_blockCurrent(pipe->waitingReaders))
			return false;
	}
	return true;
}

static bool waitForRoom(PipeADT pipe) {
	while (isFull(pipe) && pipe->readers > 0) {
		if (!waitQueue_blockCurrent(pipe->waitingWriters))
			return false;
	}
	return pipe->readers > 0;
}

static bool waitForEndpoint(const uint64_t *endpointCount, WaitQueueADT waitingForEndpoint) {
	while (*endpointCount == 0) {
		if (!waitQueue_blockCurrent(waitingForEndpoint))
			return false;
	}
	return true;
}

static bool waitForAReader(PipeADT pipe) {
	return waitForEndpoint(&pipe->readers, pipe->waitingForAReader);
}

static bool waitForAWriter(PipeADT pipe) {
	return waitForEndpoint(&pipe->writers, pipe->waitingForAWriter);
}

static int64_t readWithInterruptsDisabled(PipeADT pipe, char *buffer, uint64_t count) {
	if (count == 0)
		return 0;

	if (!waitForData(pipe))
		return PIPE_ERROR;
	if (isEmpty(pipe))
		return PIPE_END_OF_FILE;

	uint64_t taken = takeBytes(pipe, buffer, count);
	waitQueue_wakeAll(pipe->waitingWriters);
	return taken;
}

static int64_t writeWithInterruptsDisabled(PipeADT pipe, const char *buffer, uint64_t count) {
	uint64_t written = 0;
	while (written < count) {
		if (!waitForRoom(pipe))
			return PIPE_ERROR;

		written += storeBytes(pipe, buffer + written, count - written);
		waitQueue_wakeAll(pipe->waitingReaders);
	}
	return written;
}

PipeADT createPipe(MemoryManagerADT memoryManager, Blocker blocker) {
	PipeADT pipe = allocMemory(memoryManager, sizeof(struct PipeCDT));
	if (pipe == NULL)
		return NULL;

	pipe->waitingReaders = createWaitQueue(memoryManager, blocker);
	pipe->waitingWriters = createWaitQueue(memoryManager, blocker);
	pipe->waitingForAReader = createWaitQueue(memoryManager, blocker);
	pipe->waitingForAWriter = createWaitQueue(memoryManager, blocker);
	if (pipe->waitingReaders == NULL || pipe->waitingWriters == NULL
		|| pipe->waitingForAReader == NULL || pipe->waitingForAWriter == NULL) {
		destroyWaitQueue(pipe->waitingReaders);
		destroyWaitQueue(pipe->waitingWriters);
		destroyWaitQueue(pipe->waitingForAReader);
		destroyWaitQueue(pipe->waitingForAWriter);
		freeMemory(memoryManager, pipe);
		return NULL;
	}

	pipe->memoryManager = memoryManager;
	pipe->firstIndex = 0;
	pipe->size = 0;
	pipe->readers = 0;
	pipe->writers = 0;
	return pipe;
}

void destroyPipe(PipeADT pipe) {
	if (pipe == NULL)
		return;

	destroyWaitQueue(pipe->waitingReaders);
	destroyWaitQueue(pipe->waitingWriters);
	destroyWaitQueue(pipe->waitingForAReader);
	destroyWaitQueue(pipe->waitingForAWriter);
	freeMemory(pipe->memoryManager, pipe);
}

void pipe_addReader(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	pipe->readers++;
	waitQueue_wakeAll(pipe->waitingForAReader);
	restoreInterruptState(previousState);
}

void pipe_addWriter(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	pipe->writers++;
	waitQueue_wakeAll(pipe->waitingForAWriter);
	restoreInterruptState(previousState);
}

bool pipe_waitForAReader(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool result = waitForAReader(pipe);
	restoreInterruptState(previousState);
	return result;
}

bool pipe_waitForAWriter(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	bool result = waitForAWriter(pipe);
	restoreInterruptState(previousState);
	return result;
}

void pipe_closeReader(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	if (pipe->readers > 0)
		pipe->readers--;
	waitQueue_wakeAll(pipe->waitingWriters);
	restoreInterruptState(previousState);
}

void pipe_closeWriter(PipeADT pipe) {
	InterruptState previousState = saveInterruptStateAndDisable();
	if (pipe->writers > 0)
		pipe->writers--;
	waitQueue_wakeAll(pipe->waitingReaders);
	restoreInterruptState(previousState);
}

bool pipe_isUnused(PipeADT pipe) {
	return pipe->readers == 0 && pipe->writers == 0;
}

int64_t pipe_read(PipeADT pipe, char *buffer, uint64_t count) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int64_t result = readWithInterruptsDisabled(pipe, buffer, count);
	restoreInterruptState(previousState);
	return result;
}

int64_t pipe_write(PipeADT pipe, const char *buffer, uint64_t count) {
	InterruptState previousState = saveInterruptStateAndDisable();
	int64_t result = writeWithInterruptsDisabled(pipe, buffer, count);
	restoreInterruptState(previousState);
	return result;
}
