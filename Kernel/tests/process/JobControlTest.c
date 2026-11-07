#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process/jobControl.h"
#include "process/JobControlTest.h"
#include "process/processTable.h"
#include "support/CuTest.h"

#define FIRST_PID 1
#define SECOND_PID 2
#define THIRD_PID 3
#define FOREGROUND true
#define BACKGROUND false
#define NO_PROCESSES 0
#define ONE_PROCESS 1

void testTheShellStartsInTheForeground(CuTest *const cuTest);
void testAForegroundChildOfTheShellIsInTheForeground(CuTest *const cuTest);
void testTheShellStaysInTheForegroundWhileACommandRuns(CuTest *const cuTest);
void testABackgroundChildOfTheShellLeavesTheShellInTheForeground(CuTest *const cuTest);
void testAForegroundChildOfABackgroundProcessStaysInTheBackground(CuTest *const cuTest);
void testAForegroundChildOfAForegroundProcessIsInTheForeground(CuTest *const cuTest);
void testACommandKeepsTheForegroundWhileAnotherCommandEnds(CuTest *const cuTest);
void testDescendantsKeepTheForegroundWhileAnotherCommandIsAlive(CuTest *const cuTest);
void testDescendantsGoToTheBackgroundWhenTheLastCommandEnds(CuTest *const cuTest);
void testEndingADescendantKeepsTheForeground(CuTest *const cuTest);
void testEndingABackgroundProcessKeepsTheForeground(CuTest *const cuTest);
void testAZombieIsNotInTheForeground(CuTest *const cuTest);
void testCollectingTheForegroundGivesItsProcesses(CuTest *const cuTest);
void testCollectingTheForegroundLeavesOutTheShell(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test JobControlTests[] = {
	testTheShellStartsInTheForeground,
	testAForegroundChildOfTheShellIsInTheForeground,
	testTheShellStaysInTheForegroundWhileACommandRuns,
	testABackgroundChildOfTheShellLeavesTheShellInTheForeground,
	testAForegroundChildOfABackgroundProcessStaysInTheBackground,
	testAForegroundChildOfAForegroundProcessIsInTheForeground,
	testACommandKeepsTheForegroundWhileAnotherCommandEnds,
	testDescendantsKeepTheForegroundWhileAnotherCommandIsAlive,
	testDescendantsGoToTheBackgroundWhenTheLastCommandEnds,
	testEndingADescendantKeepsTheForeground,
	testEndingABackgroundProcessKeepsTheForeground,
	testAZombieIsNotInTheForeground,
	testCollectingTheForegroundGivesItsProcesses,
	testCollectingTheForegroundLeavesOutTheShell};
static const size_t TestQuantity = sizeof(JobControlTests) / sizeof(JobControlTests[0]);

static ProcessControlBlock *shell;
static Pid collected[MAX_PROCESSES];
static size_t collectedCount;

static inline void givenTheShellInTheForeground(void);
static inline ProcessControlBlock *givenAProcess(Pid pid, Pid parentPid, bool foreground);

static inline void whenItEnds(ProcessControlBlock *process);
static inline void whenTheForegroundIsCollected(void);

CuSuite *getJobControlTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, JobControlTests[i]);

	return suite;
}

void testTheShellStartsInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testAForegroundChildOfTheShellIsInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	ProcessControlBlock *child = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(child));
}

void testTheShellStaysInTheForegroundWhileACommandRuns(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testABackgroundChildOfTheShellLeavesTheShellInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	ProcessControlBlock *child = givenAProcess(FIRST_PID, SHELL_PID, BACKGROUND);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(child));
	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testAForegroundChildOfABackgroundProcessStaysInTheBackground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcess(FIRST_PID, SHELL_PID, BACKGROUND);

	ProcessControlBlock *grandchild = givenAProcess(SECOND_PID, FIRST_PID, FOREGROUND);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(grandchild));
}

void testAForegroundChildOfAForegroundProcessIsInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);

	ProcessControlBlock *grandchild = givenAProcess(SECOND_PID, FIRST_PID, FOREGROUND);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(grandchild));
}

void testACommandKeepsTheForegroundWhileAnotherCommandEnds(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *first = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *second = givenAProcess(SECOND_PID, SHELL_PID, FOREGROUND);

	whenItEnds(first);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(second));
}

void testDescendantsKeepTheForegroundWhileAnotherCommandIsAlive(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *first = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	givenAProcess(SECOND_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *grandchild = givenAProcess(THIRD_PID, FIRST_PID, FOREGROUND);

	whenItEnds(first);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(grandchild));
}

void testDescendantsGoToTheBackgroundWhenTheLastCommandEnds(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *grandchild = givenAProcess(SECOND_PID, FIRST_PID, FOREGROUND);

	whenItEnds(child);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(grandchild));
	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testEndingADescendantKeepsTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *grandchild = givenAProcess(SECOND_PID, FIRST_PID, FOREGROUND);

	whenItEnds(grandchild);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(child));
}

void testEndingABackgroundProcessKeepsTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *foregroundChild = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *backgroundChild = givenAProcess(SECOND_PID, SHELL_PID, BACKGROUND);

	whenItEnds(backgroundChild);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(foregroundChild));
}

void testAZombieIsNotInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);

	child->state = ZOMBIE;

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(child));
}

void testCollectingTheForegroundGivesItsProcesses(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcess(FIRST_PID, SHELL_PID, FOREGROUND);
	givenAProcess(SECOND_PID, SHELL_PID, BACKGROUND);

	whenTheForegroundIsCollected();

	CuAssertTrue(cuTest, collectedCount == ONE_PROCESS);
	CuAssertTrue(cuTest, collected[0] == FIRST_PID);
}

void testCollectingTheForegroundLeavesOutTheShell(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcess(THIRD_PID, SHELL_PID, BACKGROUND);

	whenTheForegroundIsCollected();

	CuAssertTrue(cuTest, collectedCount == NO_PROCESSES);
}

inline void givenTheShellInTheForeground(void) {
	processTable_init();
	shell = processTable_reserve(SHELL_PID);
	shell->parentPid = INVALID_PID;
	shell->state = RUNNING;
	jobControl_init(shell);
}

inline ProcessControlBlock *givenAProcess(Pid pid, Pid parentPid, bool foreground) {
	ProcessRequest request = {.foreground = foreground};
	ProcessControlBlock *process = processTable_reserve(pid);
	process->parentPid = parentPid;
	process->state = READY;
	jobControl_assign(process, &request);
	return process;
}

inline void whenItEnds(ProcessControlBlock *process) {
	jobControl_leave(process);
	process->state = ZOMBIE;
}

inline void whenTheForegroundIsCollected(void) {
	collectedCount = jobControl_collectTheForeground(collected);
}
