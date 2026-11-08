#ifndef WAIT_LIST_H
#define WAIT_LIST_H

#include <stdbool.h>
#include <stdint.h>

typedef struct WaitList WaitList;

typedef struct WaitNode {
	struct WaitNode *previous;
	struct WaitNode *next;
	WaitList *list;
	int64_t process;
} WaitNode;

struct WaitList {
	WaitNode *first;
	WaitNode *last;
};

void waitList_init(WaitList *list);

bool waitList_isEmpty(const WaitList *list);

bool waitList_holds(const WaitList *list, const WaitNode *node);

void waitList_append(WaitList *list, WaitNode *node);

WaitNode *waitList_takeFirst(WaitList *list);

void waitList_detach(WaitNode *node);

#endif
