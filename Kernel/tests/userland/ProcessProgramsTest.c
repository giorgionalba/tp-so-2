#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "programs/processPrograms.h"
#include "support/CuTest.h"
#include "support/UserlandSyscallsFake.h"
#include "userland/ProcessProgramsTest.h"

#define PROGRAM_SUCCESS 0
#define PROGRAM_FAILURE (-1)
#define NO_ARGUMENTS 0
#define ONE_ARGUMENT 1
#define TWO_ARGUMENTS 2
#define TARGET_PID 7
#define NEW_PRIORITY 2
#define NO_PARENT (-1)
#define SHELL_STACK_POINTER 0x1000
#define SHELL_BASE_POINTER 0x2000
#define BLOCKED_BY_USER true
#define NOT_BLOCKED_BY_USER false

void testPsPrintsTheHeaderAndEveryProcess(CuTest *const cuTest);
void testPsPrintsEveryColumnOfAProcess(CuTest *const cuTest);
void testPsShowsAProcessBlockedByTheUserAsBlocked(CuTest *const cuTest);
void testPsShowsAWaitingProcessBlockedByTheUserAsBlocked(CuTest *const cuTest);
void testPsShowsAWaitingProcessAsWaiting(CuTest *const cuTest);
void testPsShowsAKilledProcessBlockedByTheUserAsZombie(CuTest *const cuTest);
void testKillWithoutArgumentsShowsTheUsage(CuTest *const cuTest);
void testKillWithAnInvalidPidFails(CuTest *const cuTest);
void testKillKillsTheGivenProcess(CuTest *const cuTest);
void testKillReportsWhenTheProcessCannotBeKilled(CuTest *const cuTest);
void testNiceWithoutThePriorityShowsTheUsage(CuTest *const cuTest);
void testNiceWithAnInvalidPriorityFails(CuTest *const cuTest);
void testNiceChangesThePriority(CuTest *const cuTest);
void testNiceReportsWhenThePriorityCannotChange(CuTest *const cuTest);
void testBlockWithoutArgumentsShowsTheUsage(CuTest *const cuTest);
void testBlockBlocksAReadyProcess(CuTest *const cuTest);
void testBlockUnblocksAProcessBlockedByTheUser(CuTest *const cuTest);
void testBlockBlocksAWaitingProcess(CuTest *const cuTest);
void testBlockReportsWhenTheProcessCannotChange(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessProgramsTests[] = {
	testPsPrintsTheHeaderAndEveryProcess,
	testPsPrintsEveryColumnOfAProcess,
	testPsShowsAProcessBlockedByTheUserAsBlocked,
	testPsShowsAWaitingProcessBlockedByTheUserAsBlocked,
	testPsShowsAWaitingProcessAsWaiting,
	testPsShowsAKilledProcessBlockedByTheUserAsZombie,
	testKillWithoutArgumentsShowsTheUsage,
	testKillWithAnInvalidPidFails,
	testKillKillsTheGivenProcess,
	testKillReportsWhenTheProcessCannotBeKilled,
	testNiceWithoutThePriorityShowsTheUsage,
	testNiceWithAnInvalidPriorityFails,
	testNiceChangesThePriority,
	testNiceReportsWhenThePriorityCannotChange,
	testBlockWithoutArgumentsShowsTheUsage,
	testBlockBlocksAReadyProcess,
	testBlockUnblocksAProcessBlockedByTheUser,
	testBlockBlocksAWaitingProcess,
	testBlockReportsWhenTheProcessCannotChange};
static const size_t TestQuantity = sizeof(ProcessProgramsTests) / sizeof(ProcessProgramsTests[0]);

static char targetPid[] = "7";
static char newPriority[] = "2";
static char notANumber[] = "abc";
static int64_t status;

static inline void givenTheProcesses(void);
static inline void givenTheTarget(ProcessState state, bool blockedByUser);

static inline void thenNoProcessWasTouched(CuTest *const cuTest);
static inline void thenTheLastCallWas(CuTest *const cuTest, ProcessCall call, int64_t pid);

CuSuite *getProcessProgramsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessProgramsTests[i]);

	return suite;
}

void testPsPrintsTheHeaderAndEveryProcess(CuTest *const cuTest) {
	givenTheProcesses();

	status = psProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "PID  PPID  PRIO  STATE    FG  SP"));
	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "sh\n"));
	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "loop\n"));
}

void testPsPrintsEveryColumnOfAProcess(CuTest *const cuTest) {
	givenTheProcesses();

	psProgram(NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(),
		"0    -     0     RUNNING  fg  0x0000000000001000  0x0000000000002000  sh\n"));
}

void testPsShowsAProcessBlockedByTheUserAsBlocked(CuTest *const cuTest) {
	givenTheTarget(READY, BLOCKED_BY_USER);

	psProgram(NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "7    0     0     BLOCKED  bg"));
}

void testPsShowsAWaitingProcessBlockedByTheUserAsBlocked(CuTest *const cuTest) {
	givenTheTarget(BLOCKED, BLOCKED_BY_USER);

	psProgram(NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "7    0     0     BLOCKED  bg"));
}

void testPsShowsAWaitingProcessAsWaiting(CuTest *const cuTest) {
	givenTheTarget(BLOCKED, NOT_BLOCKED_BY_USER);

	psProgram(NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "7    0     0     WAITING  bg"));
}

void testPsShowsAKilledProcessBlockedByTheUserAsZombie(CuTest *const cuTest) {
	givenTheTarget(ZOMBIE, BLOCKED_BY_USER);

	psProgram(NO_ARGUMENTS, NULL);

	CuAssertPtrNotNull(cuTest, strstr(userlandFakeStdout(), "7    0     0     ZOMBIE   bg"));
}

void testKillWithoutArgumentsShowsTheUsage(CuTest *const cuTest) {
	userlandFakeReset();

	status = killProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "kill: usage: kill <pid>\n", userlandFakeStderr());
	thenNoProcessWasTouched(cuTest);
}

void testKillWithAnInvalidPidFails(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {notANumber};

	status = killProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "kill: abc: invalid pid\n", userlandFakeStderr());
	thenNoProcessWasTouched(cuTest);
}

void testKillKillsTheGivenProcess(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {targetPid};

	status = killProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	thenTheLastCallWas(cuTest, KILL_CALL, TARGET_PID);
}

void testKillReportsWhenTheProcessCannotBeKilled(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeMakeProcessCallsFail();
	char *arguments[] = {targetPid};

	status = killProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "kill: could not kill that process\n", userlandFakeStderr());
}

void testNiceWithoutThePriorityShowsTheUsage(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {targetPid};

	status = niceProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "nice: usage: nice <pid> <priority>\n", userlandFakeStderr());
	thenNoProcessWasTouched(cuTest);
}

void testNiceWithAnInvalidPriorityFails(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {targetPid, notANumber};

	status = niceProgram(TWO_ARGUMENTS, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "nice: abc: invalid priority\n", userlandFakeStderr());
	thenNoProcessWasTouched(cuTest);
}

void testNiceChangesThePriority(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {targetPid, newPriority};

	status = niceProgram(TWO_ARGUMENTS, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	thenTheLastCallWas(cuTest, NICE_CALL, TARGET_PID);
	CuAssertTrue(cuTest, userlandFakeLastProcessCall().priority == NEW_PRIORITY);
}

void testNiceReportsWhenThePriorityCannotChange(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeMakeProcessCallsFail();
	char *arguments[] = {targetPid, newPriority};

	status = niceProgram(TWO_ARGUMENTS, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "nice: could not change the priority\n", userlandFakeStderr());
}

void testBlockWithoutArgumentsShowsTheUsage(CuTest *const cuTest) {
	userlandFakeReset();

	status = blockProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "block: usage: block <pid>\n", userlandFakeStderr());
	thenNoProcessWasTouched(cuTest);
}

void testBlockBlocksAReadyProcess(CuTest *const cuTest) {
	givenTheTarget(READY, NOT_BLOCKED_BY_USER);
	char *arguments[] = {targetPid};

	status = blockProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	thenTheLastCallWas(cuTest, BLOCK_CALL, TARGET_PID);
}

void testBlockUnblocksAProcessBlockedByTheUser(CuTest *const cuTest) {
	givenTheTarget(READY, BLOCKED_BY_USER);
	char *arguments[] = {targetPid};

	status = blockProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	thenTheLastCallWas(cuTest, UNBLOCK_CALL, TARGET_PID);
}

void testBlockBlocksAWaitingProcess(CuTest *const cuTest) {
	givenTheTarget(BLOCKED, NOT_BLOCKED_BY_USER);
	char *arguments[] = {targetPid};

	status = blockProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	thenTheLastCallWas(cuTest, BLOCK_CALL, TARGET_PID);
}

void testBlockReportsWhenTheProcessCannotChange(CuTest *const cuTest) {
	givenTheTarget(READY, NOT_BLOCKED_BY_USER);
	userlandFakeMakeProcessCallsFail();
	char *arguments[] = {targetPid};

	status = blockProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "block: could not change that process\n", userlandFakeStderr());
}

inline void givenTheProcesses(void) {
	ProcessInfo processes[] = {
		{.pid = 0, .parentPid = NO_PARENT, .name = "sh", .state = RUNNING, .priority = 0,
		 .stackPointer = SHELL_STACK_POINTER, .basePointer = SHELL_BASE_POINTER, .foreground = true},
		{.pid = TARGET_PID, .parentPid = 0, .name = "loop", .state = READY, .priority = NEW_PRIORITY, .foreground = false},
	};
	userlandFakeReset();
	userlandFakeListTheProcesses(processes, sizeof(processes) / sizeof(processes[0]));
}

inline void givenTheTarget(ProcessState state, bool blockedByUser) {
	ProcessInfo target = {.pid = TARGET_PID, .parentPid = 0, .name = "loop", .state = state, .blockedByUser = blockedByUser};
	userlandFakeReset();
	userlandFakeListTheProcesses(&target, 1);
}

inline void thenNoProcessWasTouched(CuTest *const cuTest) {
	CuAssertTrue(cuTest, userlandFakeLastProcessCall().call == NO_PROCESS_CALL);
}

inline void thenTheLastCallWas(CuTest *const cuTest, ProcessCall call, int64_t pid) {
	RecordedProcessCall recorded = userlandFakeLastProcessCall();
	CuAssertTrue(cuTest, recorded.call == call);
	CuAssertTrue(cuTest, recorded.pid == pid);
}
