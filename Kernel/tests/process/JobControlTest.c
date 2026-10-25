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
#define UNKNOWN_PID 42
#define FOREGROUND true
#define BACKGROUND false
#define NO_PROCESSES 0
#define ONE_PROCESS 1

void testTheShellStartsInTheForeground(CuTest *const cuTest);
void testAForegroundChildOfTheShellTakesTheForeground(CuTest *const cuTest);
void testABackgroundChildOfTheShellLeavesTheShellInTheForeground(CuTest *const cuTest);
void testAForegroundChildOfABackgroundProcessStaysInTheBackground(CuTest *const cuTest);
void testAForegroundChildOfAForegroundProcessJoinsItsJob(CuTest *const cuTest);
void testAProcessSharingAJobJoinsIt(CuTest *const cuTest);
void testARequestForAnOwnJobIsAccepted(CuTest *const cuTest);
void testSharingTheJobOfAChildOfTheCreatorIsAccepted(CuTest *const cuTest);
void testSharingTheJobOfAnUnknownPidIsRejected(CuTest *const cuTest);
void testSharingTheJobOfAZombieIsRejected(CuTest *const cuTest);
void testSharingTheJobOfAProcessWithAnotherCreatorIsRejected(CuTest *const cuTest);
void testTheShellTakesTheForegroundBackWhenTheJobEnds(CuTest *const cuTest);
void testTheJobKeepsTheForegroundWhileAnotherMemberIsAlive(CuTest *const cuTest);
void testDescendantsGoToTheBackgroundWhenTheJobEnds(CuTest *const cuTest);
void testEndingABackgroundJobKeepsTheForeground(CuTest *const cuTest);
void testAZombieIsNotInTheForeground(CuTest *const cuTest);
void testCollectingTheForegroundGivesItsProcesses(CuTest *const cuTest);
void testCollectingTheForegroundLeavesOutTheShell(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test JobControlTests[] = {
	testTheShellStartsInTheForeground,
	testAForegroundChildOfTheShellTakesTheForeground,
	testABackgroundChildOfTheShellLeavesTheShellInTheForeground,
	testAForegroundChildOfABackgroundProcessStaysInTheBackground,
	testAForegroundChildOfAForegroundProcessJoinsItsJob,
	testAProcessSharingAJobJoinsIt,
	testARequestForAnOwnJobIsAccepted,
	testSharingTheJobOfAChildOfTheCreatorIsAccepted,
	testSharingTheJobOfAnUnknownPidIsRejected,
	testSharingTheJobOfAZombieIsRejected,
	testSharingTheJobOfAProcessWithAnotherCreatorIsRejected,
	testTheShellTakesTheForegroundBackWhenTheJobEnds,
	testTheJobKeepsTheForegroundWhileAnotherMemberIsAlive,
	testDescendantsGoToTheBackgroundWhenTheJobEnds,
	testEndingABackgroundJobKeepsTheForeground,
	testAZombieIsNotInTheForeground,
	testCollectingTheForegroundGivesItsProcesses,
	testCollectingTheForegroundLeavesOutTheShell};
static const size_t TestQuantity = sizeof(JobControlTests) / sizeof(JobControlTests[0]);

static ProcessControlBlock *shell;
static bool accepted;
static Pid collected[MAX_PROCESSES];
static size_t collectedCount;

static inline void givenTheShellInTheForeground(void);
static inline ProcessControlBlock *givenAProcessWithItsOwnJob(Pid pid, Pid parentPid, bool foreground);
static inline ProcessControlBlock *givenAProcessSharingTheJobOf(Pid pid, Pid parentPid, Pid partnerPid);

static inline void whenTheShellAsksForAnOwnJob(void);
static inline void whenTheShellAsksToShareTheJobOf(Pid partnerPid);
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

void testAForegroundChildOfTheShellTakesTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(child));
	CuAssertTrue(cuTest, !jobControl_isInTheForeground(shell));
}

void testABackgroundChildOfTheShellLeavesTheShellInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(child));
	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testAForegroundChildOfABackgroundProcessStaysInTheBackground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);

	ProcessControlBlock *grandchild = givenAProcessWithItsOwnJob(SECOND_PID, FIRST_PID, FOREGROUND);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(grandchild));
	CuAssertTrue(cuTest, grandchild->jobId == SECOND_PID);
}

void testAForegroundChildOfAForegroundProcessJoinsItsJob(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);

	ProcessControlBlock *grandchild = givenAProcessWithItsOwnJob(SECOND_PID, FIRST_PID, FOREGROUND);

	CuAssertTrue(cuTest, grandchild->jobId == child->jobId);
	CuAssertTrue(cuTest, jobControl_isInTheForeground(grandchild));
}

void testAProcessSharingAJobJoinsIt(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *partner = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);

	ProcessControlBlock *member = givenAProcessSharingTheJobOf(SECOND_PID, SHELL_PID, FIRST_PID);

	CuAssertTrue(cuTest, member->jobId == partner->jobId);
}

void testARequestForAnOwnJobIsAccepted(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	whenTheShellAsksForAnOwnJob();

	CuAssertTrue(cuTest, accepted);
}

void testSharingTheJobOfAChildOfTheCreatorIsAccepted(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);

	whenTheShellAsksToShareTheJobOf(FIRST_PID);

	CuAssertTrue(cuTest, accepted);
}

void testSharingTheJobOfAnUnknownPidIsRejected(CuTest *const cuTest) {
	givenTheShellInTheForeground();

	whenTheShellAsksToShareTheJobOf(UNKNOWN_PID);

	CuAssertTrue(cuTest, !accepted);
}

void testSharingTheJobOfAZombieIsRejected(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *partner = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);
	whenItEnds(partner);

	whenTheShellAsksToShareTheJobOf(FIRST_PID);

	CuAssertTrue(cuTest, !accepted);
}

void testSharingTheJobOfAProcessWithAnotherCreatorIsRejected(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, BACKGROUND);
	givenAProcessWithItsOwnJob(SECOND_PID, FIRST_PID, BACKGROUND);

	whenTheShellAsksToShareTheJobOf(SECOND_PID);

	CuAssertTrue(cuTest, !accepted);
}

void testTheShellTakesTheForegroundBackWhenTheJobEnds(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);

	whenItEnds(child);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(shell));
}

void testTheJobKeepsTheForegroundWhileAnotherMemberIsAlive(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *first = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *second = givenAProcessSharingTheJobOf(SECOND_PID, SHELL_PID, FIRST_PID);

	whenItEnds(first);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(second));
	CuAssertTrue(cuTest, !jobControl_isInTheForeground(shell));
}

void testDescendantsGoToTheBackgroundWhenTheJobEnds(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *grandchild = givenAProcessWithItsOwnJob(SECOND_PID, FIRST_PID, FOREGROUND);

	whenItEnds(child);

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(grandchild));
	CuAssertTrue(cuTest, grandchild->jobId == SECOND_PID);
}

void testEndingABackgroundJobKeepsTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *foregroundChild = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);
	ProcessControlBlock *backgroundChild = givenAProcessWithItsOwnJob(SECOND_PID, SHELL_PID, BACKGROUND);

	whenItEnds(backgroundChild);

	CuAssertTrue(cuTest, jobControl_isInTheForeground(foregroundChild));
}

void testAZombieIsNotInTheForeground(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	ProcessControlBlock *child = givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);

	child->state = ZOMBIE;

	CuAssertTrue(cuTest, !jobControl_isInTheForeground(child));
}

void testCollectingTheForegroundGivesItsProcesses(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcessWithItsOwnJob(FIRST_PID, SHELL_PID, FOREGROUND);
	givenAProcessWithItsOwnJob(SECOND_PID, SHELL_PID, BACKGROUND);

	whenTheForegroundIsCollected();

	CuAssertTrue(cuTest, collectedCount == ONE_PROCESS);
	CuAssertTrue(cuTest, collected[0] == FIRST_PID);
}

void testCollectingTheForegroundLeavesOutTheShell(CuTest *const cuTest) {
	givenTheShellInTheForeground();
	givenAProcessWithItsOwnJob(THIRD_PID, SHELL_PID, BACKGROUND);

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

static ProcessControlBlock *givenAProcessWith(Pid pid, Pid parentPid, const ProcessRequest *request) {
	ProcessControlBlock *process = processTable_reserve(pid);
	process->parentPid = parentPid;
	process->state = READY;
	jobControl_assign(process, request);
	return process;
}

inline ProcessControlBlock *givenAProcessWithItsOwnJob(Pid pid, Pid parentPid, bool foreground) {
	ProcessRequest request = {.foreground = foreground, .sharesJobWith = OWN_JOB};
	return givenAProcessWith(pid, parentPid, &request);
}

inline ProcessControlBlock *givenAProcessSharingTheJobOf(Pid pid, Pid parentPid, Pid partnerPid) {
	ProcessRequest request = {.foreground = BACKGROUND, .sharesJobWith = partnerPid};
	return givenAProcessWith(pid, parentPid, &request);
}

inline void whenTheShellAsksForAnOwnJob(void) {
	ProcessRequest request = {.sharesJobWith = OWN_JOB};
	accepted = jobControl_acceptsRequest(&request, SHELL_PID);
}

inline void whenTheShellAsksToShareTheJobOf(Pid partnerPid) {
	ProcessRequest request = {.sharesJobWith = partnerPid};
	accepted = jobControl_acceptsRequest(&request, SHELL_PID);
}

inline void whenItEnds(ProcessControlBlock *process) {
	jobControl_leave(process);
	process->state = ZOMBIE;
}

inline void whenTheForegroundIsCollected(void) {
	collectedCount = jobControl_collectTheForeground(collected);
}
