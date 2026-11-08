#include <stddef.h>

#include "sync/waitList.h"

static bool isDetached(const WaitNode *node) {
	return node->list == NULL;
}

static void unlink(WaitNode *node) {
	WaitList *list = node->list;

	if (node->previous == NULL)
		list->first = node->next;
	else
		node->previous->next = node->next;

	if (node->next == NULL)
		list->last = node->previous;
	else
		node->next->previous = node->previous;
}

void waitList_init(WaitList *list) {
	list->first = NULL;
	list->last = NULL;
}

bool waitList_isEmpty(const WaitList *list) {
	return list->first == NULL;
}

bool waitList_holds(const WaitList *list, const WaitNode *node) {
	return node->list == list;
}

void waitList_append(WaitList *list, WaitNode *node) {
	waitList_detach(node);

	node->list = list;
	node->next = NULL;
	node->previous = list->last;
	if (list->last == NULL)
		list->first = node;
	else
		list->last->next = node;

	list->last = node;
}

WaitNode *waitList_takeFirst(WaitList *list) {
	WaitNode *first = list->first;
	if (first != NULL)
		waitList_detach(first);
	return first;
}

void waitList_detach(WaitNode *node) {
	if (isDetached(node))
		return;

	unlink(node);
	node->list = NULL;
	node->previous = NULL;
	node->next = NULL;
}
