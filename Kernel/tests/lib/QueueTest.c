#include <stddef.h>

#include "lib/queue.h"
#include "lib/QueueTest.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define TINY_MEMORY_SIZE 64
#define MANY_ELEMENTS_QUANTITY 100

void testNewQueueIsEmpty(CuTest *const cuTest);
void testDequeueFromEmptyQueueReturnsNothing(CuTest *const cuTest);
void testEnqueueMakesQueueNotEmpty(CuTest *const cuTest);
void testDequeueReturnsElementsInFifoOrder(CuTest *const cuTest);
void testDequeueingEverythingLeavesQueueEmpty(CuTest *const cuTest);
void testQueueCanBeReusedAfterBeingEmptied(CuTest *const cuTest);
void testRemoveFromTheMiddleKeepsTheOrder(CuTest *const cuTest);
void testRemoveTheFirstElement(CuTest *const cuTest);
void testRemoveTheLastElementAllowsEnqueueingAfterwards(CuTest *const cuTest);
void testRemoveTheOnlyElementLeavesQueueEmpty(CuTest *const cuTest);
void testRemoveAnAbsentElementChangesNothing(CuTest *const cuTest);
void testRemoveFromEmptyQueueReturnsFalse(CuTest *const cuTest);
void testEnqueueFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testCreateQueueFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testDestroyQueueReturnsAllItsMemory(CuTest *const cuTest);
void testDestroyNullQueueChangesNothing(CuTest *const cuTest);
void testQueuesAreIndependent(CuTest *const cuTest);
void testManyElementsKeepFifoOrder(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const size_t TestQuantity = 18;
static const Test QueueTests[] = {
	testNewQueueIsEmpty,
	testDequeueFromEmptyQueueReturnsNothing,
	testEnqueueMakesQueueNotEmpty,
	testDequeueReturnsElementsInFifoOrder,
	testDequeueingEverythingLeavesQueueEmpty,
	testQueueCanBeReusedAfterBeingEmptied,
	testRemoveFromTheMiddleKeepsTheOrder,
	testRemoveTheFirstElement,
	testRemoveTheLastElementAllowsEnqueueingAfterwards,
	testRemoveTheOnlyElementLeavesQueueEmpty,
	testRemoveAnAbsentElementChangesNothing,
	testRemoveFromEmptyQueueReturnsFalse,
	testEnqueueFailsWhenMemoryIsExhausted,
	testCreateQueueFailsWhenMemoryIsExhausted,
	testDestroyQueueReturnsAllItsMemory,
	testDestroyNullQueueChangesNothing,
	testQueuesAreIndependent,
	testManyElementsKeepFifoOrder};

static int elements[MANY_ELEMENTS_QUANTITY];

static inline QueueADT givenAnEmptyQueue(CuTest *const cuTest);
static inline QueueADT givenAQueueWith(CuTest *const cuTest, size_t quantity);
static inline void givenExhaustedMemory(MemoryManagerADT memoryManager);

static inline void thenTheQueueIsEmpty(CuTest *const cuTest, QueueADT queue);
static inline void thenTheQueueIsNotEmpty(CuTest *const cuTest, QueueADT queue);
static inline void thenDequeuedElementsAre(CuTest *const cuTest, QueueADT queue, size_t first, size_t quantity);

CuSuite *getQueueTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, QueueTests[i]);

	return suite;
}

void testNewQueueIsEmpty(CuTest *const cuTest) {
	QueueADT queue = givenAnEmptyQueue(cuTest);

	thenTheQueueIsEmpty(cuTest, queue);
}

void testDequeueFromEmptyQueueReturnsNothing(CuTest *const cuTest) {
	QueueADT queue = givenAnEmptyQueue(cuTest);

	void *element = dequeue(queue);

	CuAssertPtrEquals(cuTest, NULL, element);
}

void testEnqueueMakesQueueNotEmpty(CuTest *const cuTest) {
	QueueADT queue = givenAnEmptyQueue(cuTest);

	bool enqueued = enqueue(queue, &elements[0]);

	CuAssertTrue(cuTest, enqueued);
	thenTheQueueIsNotEmpty(cuTest, queue);
}

void testDequeueReturnsElementsInFifoOrder(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 3);

	thenDequeuedElementsAre(cuTest, queue, 0, 3);
}

void testDequeueingEverythingLeavesQueueEmpty(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 2);

	dequeue(queue);
	dequeue(queue);

	thenTheQueueIsEmpty(cuTest, queue);
}

void testQueueCanBeReusedAfterBeingEmptied(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 2);
	dequeue(queue);
	dequeue(queue);

	enqueue(queue, &elements[5]);

	CuAssertPtrEquals(cuTest, &elements[5], dequeue(queue));
	thenTheQueueIsEmpty(cuTest, queue);
}

void testRemoveFromTheMiddleKeepsTheOrder(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 3);

	bool removed = removeFromQueue(queue, &elements[1]);

	CuAssertTrue(cuTest, removed);
	CuAssertPtrEquals(cuTest, &elements[0], dequeue(queue));
	CuAssertPtrEquals(cuTest, &elements[2], dequeue(queue));
	thenTheQueueIsEmpty(cuTest, queue);
}

void testRemoveTheFirstElement(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 3);

	bool removed = removeFromQueue(queue, &elements[0]);

	CuAssertTrue(cuTest, removed);
	thenDequeuedElementsAre(cuTest, queue, 1, 2);
}

void testRemoveTheLastElementAllowsEnqueueingAfterwards(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 3);

	bool removed = removeFromQueue(queue, &elements[2]);
	enqueue(queue, &elements[7]);

	CuAssertTrue(cuTest, removed);
	CuAssertPtrEquals(cuTest, &elements[0], dequeue(queue));
	CuAssertPtrEquals(cuTest, &elements[1], dequeue(queue));
	CuAssertPtrEquals(cuTest, &elements[7], dequeue(queue));
	thenTheQueueIsEmpty(cuTest, queue);
}

void testRemoveTheOnlyElementLeavesQueueEmpty(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 1);

	bool removed = removeFromQueue(queue, &elements[0]);

	CuAssertTrue(cuTest, removed);
	thenTheQueueIsEmpty(cuTest, queue);
}

void testRemoveAnAbsentElementChangesNothing(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, 2);

	bool removed = removeFromQueue(queue, &elements[9]);

	CuAssertTrue(cuTest, !removed);
	thenDequeuedElementsAre(cuTest, queue, 0, 2);
}

void testRemoveFromEmptyQueueReturnsFalse(CuTest *const cuTest) {
	QueueADT queue = givenAnEmptyQueue(cuTest);

	bool removed = removeFromQueue(queue, &elements[0]);

	CuAssertTrue(cuTest, !removed);
}

void testEnqueueFailsWhenMemoryIsExhausted(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, TINY_MEMORY_SIZE);
	QueueADT queue = createQueue(memoryManager);
	bool enqueued = true;

	for (size_t i = 0; i < MANY_ELEMENTS_QUANTITY && enqueued; i++)
		enqueued = enqueue(queue, &elements[i]);

	CuAssertTrue(cuTest, !enqueued);
}

void testCreateQueueFailsWhenMemoryIsExhausted(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	givenExhaustedMemory(memoryManager);

	QueueADT queue = createQueue(memoryManager);

	CuAssertPtrEquals(cuTest, NULL, queue);
}

void testDestroyQueueReturnsAllItsMemory(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	size_t freeBefore = getMemoryInfo(memoryManager).free;
	QueueADT queue = createQueue(memoryManager);
	enqueue(queue, &elements[0]);
	enqueue(queue, &elements[1]);

	destroyQueue(queue);

	CuAssertIntEquals(cuTest, freeBefore, getMemoryInfo(memoryManager).free);
}

void testDestroyNullQueueChangesNothing(CuTest *const cuTest) {
	destroyQueue(NULL);

	CuAssertTrue(cuTest, true);
}

void testQueuesAreIndependent(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	QueueADT first = createQueue(memoryManager);
	QueueADT second = createQueue(memoryManager);

	enqueue(first, &elements[0]);

	thenTheQueueIsNotEmpty(cuTest, first);
	thenTheQueueIsEmpty(cuTest, second);
}

void testManyElementsKeepFifoOrder(CuTest *const cuTest) {
	QueueADT queue = givenAQueueWith(cuTest, MANY_ELEMENTS_QUANTITY);

	thenDequeuedElementsAre(cuTest, queue, 0, MANY_ELEMENTS_QUANTITY);
}

static inline QueueADT givenAnEmptyQueue(CuTest *const cuTest) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	return createQueue(memoryManager);
}

static inline QueueADT givenAQueueWith(CuTest *const cuTest, size_t quantity) {
	MemoryManagerADT memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE * 2);
	QueueADT queue = createQueue(memoryManager);

	for (size_t i = 0; i < quantity; i++)
		enqueue(queue, &elements[i]);

	return queue;
}

static inline void givenExhaustedMemory(MemoryManagerADT memoryManager) {
	while (allocMemory(memoryManager, sizeof(void *)) != NULL)
		;
}

static inline void thenTheQueueIsEmpty(CuTest *const cuTest, QueueADT queue) {
	CuAssertTrue(cuTest, isQueueEmpty(queue));
}

static inline void thenTheQueueIsNotEmpty(CuTest *const cuTest, QueueADT queue) {
	CuAssertTrue(cuTest, !isQueueEmpty(queue));
}

static inline void thenDequeuedElementsAre(CuTest *const cuTest, QueueADT queue, size_t first, size_t quantity) {
	for (size_t i = 0; i < quantity; i++)
		CuAssertPtrEquals(cuTest, &elements[first + i], dequeue(queue));

	thenTheQueueIsEmpty(cuTest, queue);
}
