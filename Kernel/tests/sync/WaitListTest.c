#include <stddef.h>

#include "support/CuTest.h"
#include "sync/WaitListTest.h"
#include "sync/waitList.h"

#define NODE_QUANTITY 3

void testANewListIsEmpty(CuTest *const cuTest);
void testAnAppendedNodeIsHeldByTheList(CuTest *const cuTest);
void testNodesAreTakenInArrivalOrder(CuTest *const cuTest);
void testTakingFromAnEmptyListGivesNothing(CuTest *const cuTest);
void testATakenNodeIsNoLongerHeld(CuTest *const cuTest);
void testDetachingFromTheMiddleKeepsTheOrder(CuTest *const cuTest);
void testDetachingTheLastNodeAllowsAppendingAfterwards(CuTest *const cuTest);
void testDetachingTheOnlyNodeLeavesTheListEmpty(CuTest *const cuTest);
void testDetachingADetachedNodeChangesNothing(CuTest *const cuTest);
void testAppendingANodeHeldByAnotherListMovesIt(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test WaitListTests[] = {
	testANewListIsEmpty,
	testAnAppendedNodeIsHeldByTheList,
	testNodesAreTakenInArrivalOrder,
	testTakingFromAnEmptyListGivesNothing,
	testATakenNodeIsNoLongerHeld,
	testDetachingFromTheMiddleKeepsTheOrder,
	testDetachingTheLastNodeAllowsAppendingAfterwards,
	testDetachingTheOnlyNodeLeavesTheListEmpty,
	testDetachingADetachedNodeChangesNothing,
	testAppendingANodeHeldByAnotherListMovesIt};
static const size_t TestQuantity = sizeof(WaitListTests) / sizeof(WaitListTests[0]);

static WaitList list;
static WaitList otherList;
static WaitNode nodes[NODE_QUANTITY];

static inline void givenAnEmptyList(void);
static inline void givenAListWithAllTheNodes(void);

static inline void thenNodesAreTakenInOrder(CuTest *const cuTest, const size_t order[], size_t quantity);

CuSuite *getWaitListTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, WaitListTests[i]);

	return suite;
}

void testANewListIsEmpty(CuTest *const cuTest) {
	givenAnEmptyList();

	CuAssertTrue(cuTest, waitList_isEmpty(&list));
}

void testAnAppendedNodeIsHeldByTheList(CuTest *const cuTest) {
	givenAnEmptyList();

	waitList_append(&list, &nodes[0]);

	CuAssertTrue(cuTest, !waitList_isEmpty(&list));
	CuAssertTrue(cuTest, waitList_holds(&list, &nodes[0]));
}

void testNodesAreTakenInArrivalOrder(CuTest *const cuTest) {
	givenAListWithAllTheNodes();

	const size_t order[] = {0, 1, 2};
	thenNodesAreTakenInOrder(cuTest, order, NODE_QUANTITY);
}

void testTakingFromAnEmptyListGivesNothing(CuTest *const cuTest) {
	givenAnEmptyList();

	CuAssertPtrEquals(cuTest, NULL, waitList_takeFirst(&list));
}

void testATakenNodeIsNoLongerHeld(CuTest *const cuTest) {
	givenAListWithAllTheNodes();

	WaitNode *taken = waitList_takeFirst(&list);

	CuAssertTrue(cuTest, !waitList_holds(&list, taken));
}

void testDetachingFromTheMiddleKeepsTheOrder(CuTest *const cuTest) {
	givenAListWithAllTheNodes();

	waitList_detach(&nodes[1]);

	const size_t order[] = {0, 2};
	thenNodesAreTakenInOrder(cuTest, order, 2);
}

void testDetachingTheLastNodeAllowsAppendingAfterwards(CuTest *const cuTest) {
	givenAListWithAllTheNodes();

	waitList_detach(&nodes[2]);
	waitList_append(&list, &nodes[2]);

	const size_t order[] = {0, 1, 2};
	thenNodesAreTakenInOrder(cuTest, order, NODE_QUANTITY);
}

void testDetachingTheOnlyNodeLeavesTheListEmpty(CuTest *const cuTest) {
	givenAnEmptyList();
	waitList_append(&list, &nodes[0]);

	waitList_detach(&nodes[0]);

	CuAssertTrue(cuTest, waitList_isEmpty(&list));
}

void testDetachingADetachedNodeChangesNothing(CuTest *const cuTest) {
	givenAListWithAllTheNodes();
	waitList_detach(&nodes[1]);

	waitList_detach(&nodes[1]);

	const size_t order[] = {0, 2};
	thenNodesAreTakenInOrder(cuTest, order, 2);
}

void testAppendingANodeHeldByAnotherListMovesIt(CuTest *const cuTest) {
	givenAListWithAllTheNodes();

	waitList_append(&otherList, &nodes[0]);

	CuAssertTrue(cuTest, waitList_holds(&otherList, &nodes[0]));
	const size_t order[] = {1, 2};
	thenNodesAreTakenInOrder(cuTest, order, 2);
}

static inline void givenAnEmptyList(void) {
	waitList_init(&list);
	waitList_init(&otherList);
	for (size_t i = 0; i < NODE_QUANTITY; i++)
		nodes[i] = (WaitNode) {0};
}

static inline void givenAListWithAllTheNodes(void) {
	givenAnEmptyList();
	for (size_t i = 0; i < NODE_QUANTITY; i++)
		waitList_append(&list, &nodes[i]);
}

static inline void thenNodesAreTakenInOrder(CuTest *const cuTest, const size_t order[], size_t quantity) {
	for (size_t i = 0; i < quantity; i++)
		CuAssertPtrEquals(cuTest, &nodes[order[i]], waitList_takeFirst(&list));
	CuAssertTrue(cuTest, waitList_isEmpty(&list));
}
