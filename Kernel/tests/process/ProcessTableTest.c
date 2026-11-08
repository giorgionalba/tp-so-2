#include <stddef.h>
#include <stdint.h>

#include "process/processTable.h"
#include "process/ProcessTableTest.h"
#include "support/CuTest.h"

#define FIRST_PID 1
#define SECOND_PID 2
#define UNKNOWN_PID 42
#define LEFTOVER_RSP 0x1234
#define LEFTOVER_EXIT_CODE 9

void testReservedSlotIsNewWithItsPid(CuTest *const cuTest);
void testReservedSlotStartsClean(CuTest *const cuTest);
void testFindReturnsTheReservedProcess(CuTest *const cuTest);
void testFindingAnUnknownPidReturnsNothing(CuTest *const cuTest);
void testReleasedProcessIsNotFound(CuTest *const cuTest);
void testReleasedSlotCanBeReservedAgain(CuTest *const cuTest);
void testReservingMoreThanTheMaximumFails(CuTest *const cuTest);
void testInitFreesEverySlot(CuTest *const cuTest);
void testAtGivesNothingOutsideTheTable(CuTest *const cuTest);
void testFindAliveReturnsAReadyProcess(CuTest *const cuTest);
void testFindAliveReturnsABlockedProcess(CuTest *const cuTest);
void testFindAliveIgnoresANewProcess(CuTest *const cuTest);
void testFindAliveIgnoresAZombie(CuTest *const cuTest);
void testFindAliveOfAnUnknownPidReturnsNothing(CuTest *const cuTest);
void testWaitNodeOfGivesTheNodeOfTheProcess(CuTest *const cuTest);
void testWaitNodeOfAnUnknownPidIsNothing(CuTest *const cuTest);
void testAReservedProcessIsNotWaiting(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessTableTests[] = {
	testReservedSlotIsNewWithItsPid,
	testReservedSlotStartsClean,
	testFindReturnsTheReservedProcess,
	testFindingAnUnknownPidReturnsNothing,
	testReleasedProcessIsNotFound,
	testReleasedSlotCanBeReservedAgain,
	testReservingMoreThanTheMaximumFails,
	testInitFreesEverySlot,
	testAtGivesNothingOutsideTheTable,
	testFindAliveReturnsAReadyProcess,
	testFindAliveReturnsABlockedProcess,
	testFindAliveIgnoresANewProcess,
	testFindAliveIgnoresAZombie,
	testFindAliveOfAnUnknownPidReturnsNothing,
	testWaitNodeOfGivesTheNodeOfTheProcess,
	testWaitNodeOfAnUnknownPidIsNothing,
	testAReservedProcessIsNotWaiting};
static const size_t TestQuantity = sizeof(ProcessTableTests) / sizeof(ProcessTableTests[0]);

static ProcessControlBlock *reserved;

static inline void givenAnEmptyTable(void);
static inline void givenAFullTable(void);
static inline void givenAProcessIn(ProcessState state);

static inline void whenAPidIsReserved(Pid pid);

CuSuite *getProcessTableTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessTableTests[i]);

	return suite;
}

void testReservedSlotIsNewWithItsPid(CuTest *const cuTest) {
	givenAnEmptyTable();

	whenAPidIsReserved(FIRST_PID);

	CuAssertPtrNotNull(cuTest, reserved);
	CuAssertTrue(cuTest, reserved->pid == FIRST_PID);
	CuAssertTrue(cuTest, reserved->state == NEW);
}

void testReservedSlotStartsClean(CuTest *const cuTest) {
	givenAnEmptyTable();
	whenAPidIsReserved(FIRST_PID);
	reserved->rsp = LEFTOVER_RSP;
	reserved->exitCode = LEFTOVER_EXIT_CODE;
	processTable_release(reserved);

	whenAPidIsReserved(SECOND_PID);

	CuAssertTrue(cuTest, reserved->rsp == 0);
	CuAssertTrue(cuTest, reserved->exitCode == 0);
	CuAssertPtrEquals(cuTest, NULL, reserved->stack);
	CuAssertPtrEquals(cuTest, NULL, reserved->argv);
}

void testFindReturnsTheReservedProcess(CuTest *const cuTest) {
	givenAnEmptyTable();
	whenAPidIsReserved(FIRST_PID);

	CuAssertPtrEquals(cuTest, reserved, processTable_find(FIRST_PID));
}

void testFindingAnUnknownPidReturnsNothing(CuTest *const cuTest) {
	givenAnEmptyTable();
	whenAPidIsReserved(FIRST_PID);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(UNKNOWN_PID));
}

void testReleasedProcessIsNotFound(CuTest *const cuTest) {
	givenAnEmptyTable();
	whenAPidIsReserved(FIRST_PID);

	processTable_release(reserved);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(FIRST_PID));
}

void testReleasedSlotCanBeReservedAgain(CuTest *const cuTest) {
	givenAFullTable();
	ProcessControlBlock *released = processTable_at(0);
	processTable_release(released);

	whenAPidIsReserved(UNKNOWN_PID);

	CuAssertPtrEquals(cuTest, released, reserved);
}

void testReservingMoreThanTheMaximumFails(CuTest *const cuTest) {
	givenAFullTable();

	whenAPidIsReserved(UNKNOWN_PID);

	CuAssertPtrEquals(cuTest, NULL, reserved);
}

void testInitFreesEverySlot(CuTest *const cuTest) {
	givenAFullTable();

	processTable_init();

	for (size_t i = 0; i < MAX_PROCESSES; i++)
		CuAssertTrue(cuTest, processTable_at(i)->state == FREE);
}

void testAtGivesNothingOutsideTheTable(CuTest *const cuTest) {
	givenAnEmptyTable();

	CuAssertPtrEquals(cuTest, NULL, processTable_at(MAX_PROCESSES));
}

void testFindAliveReturnsAReadyProcess(CuTest *const cuTest) {
	givenAProcessIn(READY);

	CuAssertPtrEquals(cuTest, reserved, processTable_findAlive(FIRST_PID));
}

void testFindAliveReturnsABlockedProcess(CuTest *const cuTest) {
	givenAProcessIn(BLOCKED);

	CuAssertPtrEquals(cuTest, reserved, processTable_findAlive(FIRST_PID));
}

void testFindAliveIgnoresANewProcess(CuTest *const cuTest) {
	givenAProcessIn(NEW);

	CuAssertPtrEquals(cuTest, NULL, processTable_findAlive(FIRST_PID));
}

void testFindAliveIgnoresAZombie(CuTest *const cuTest) {
	givenAProcessIn(ZOMBIE);

	CuAssertPtrEquals(cuTest, NULL, processTable_findAlive(FIRST_PID));
}

void testFindAliveOfAnUnknownPidReturnsNothing(CuTest *const cuTest) {
	givenAProcessIn(READY);

	CuAssertPtrEquals(cuTest, NULL, processTable_findAlive(UNKNOWN_PID));
}

void testWaitNodeOfGivesTheNodeOfTheProcess(CuTest *const cuTest) {
	givenAProcessIn(READY);

	CuAssertPtrEquals(cuTest, &reserved->waitNode, processTable_waitNodeOf(FIRST_PID));
}

void testWaitNodeOfAnUnknownPidIsNothing(CuTest *const cuTest) {
	givenAProcessIn(READY);

	CuAssertPtrEquals(cuTest, NULL, processTable_waitNodeOf(UNKNOWN_PID));
}

void testAReservedProcessIsNotWaiting(CuTest *const cuTest) {
	givenAnEmptyTable();

	whenAPidIsReserved(FIRST_PID);

	CuAssertPtrEquals(cuTest, NULL, reserved->waitNode.list);
}

inline void givenAnEmptyTable(void) {
	processTable_init();
}

inline void givenAFullTable(void) {
	processTable_init();
	for (Pid pid = 0; pid < MAX_PROCESSES; pid++)
		processTable_reserve(pid);
}

inline void givenAProcessIn(ProcessState state) {
	givenAnEmptyTable();
	whenAPidIsReserved(FIRST_PID);
	reserved->state = state;
}

inline void whenAPidIsReserved(Pid pid) {
	reserved = processTable_reserve(pid);
}
