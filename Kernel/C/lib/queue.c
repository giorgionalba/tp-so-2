#include <stddef.h>

#include "lib/queue.h"

typedef struct Node {
	void *element;
	struct Node *next;
} Node;

struct QueueCDT {
	MemoryManagerADT memoryManager;
	Node *first;
	Node *last;
};

static Node *createNode(QueueADT queue, void *element) {
	Node *node = allocMemory(queue->memoryManager, sizeof(Node));
	if (node == NULL)
		return NULL;

	node->element = element;
	node->next = NULL;
	return node;
}

static void unlinkAfter(QueueADT queue, Node *previous, Node *node) {
	if (previous == NULL)
		queue->first = node->next;
	else
		previous->next = node->next;

	if (queue->last == node)
		queue->last = previous;

	freeMemory(queue->memoryManager, node);
}

static void append(QueueADT queue, Node *node) {
	node->next = NULL;
	if (queue->last == NULL)
		queue->first = node;
	else
		queue->last->next = node;

	queue->last = node;
}

QueueADT createQueue(MemoryManagerADT memoryManager) {
	QueueADT queue = allocMemory(memoryManager, sizeof(struct QueueCDT));
	if (queue == NULL)
		return NULL;

	queue->memoryManager = memoryManager;
	queue->first = NULL;
	queue->last = NULL;
	return queue;
}

void destroyQueue(QueueADT queue) {
	if (queue == NULL)
		return;

	while (!isQueueEmpty(queue))
		dequeue(queue);

	freeMemory(queue->memoryManager, queue);
}

bool enqueue(QueueADT queue, void *element) {
	Node *node = createNode(queue, element);
	if (node == NULL)
		return false;

	append(queue, node);
	return true;
}

void *dequeue(QueueADT queue) {
	if (isQueueEmpty(queue))
		return NULL;

	void *element = queue->first->element;
	unlinkAfter(queue, NULL, queue->first);
	return element;
}

bool moveFirstToQueue(QueueADT source, QueueADT destination, void **element) {
	if (isQueueEmpty(source))
		return false;

	Node *node = source->first;
	source->first = node->next;
	if (source->last == node)
		source->last = NULL;

	*element = node->element;
	append(destination, node);
	return true;
}

bool removeFromQueue(QueueADT queue, void *element) {
	Node *previous = NULL;

	for (Node *node = queue->first; node != NULL; node = node->next) {
		if (node->element == element) {
			unlinkAfter(queue, previous, node);
			return true;
		}
		previous = node;
	}

	return false;
}

bool isInQueue(QueueADT queue, void *element) {
	for (Node *node = queue->first; node != NULL; node = node->next) {
		if (node->element == element)
			return true;
	}
	return false;
}

bool isQueueEmpty(QueueADT queue) {
	return queue->first == NULL;
}
