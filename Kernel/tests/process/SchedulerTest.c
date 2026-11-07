#include <stddef.h>
#include <stdint.h>

#include "arch/segments.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "process/SchedulerTest.h"
#include "support/CuTest.h"

// rsp ficticios: schedule solo los guarda y los devuelve, nunca los desreferencia.
#define SHELL_RSP 0x1000
#define FIRST_RSP 0x2000
#define SECOND_RSP 0x3000
#define SHELL_NEW_RSP 0x1100
#define FIRST_NEW_RSP 0x2100

#define UNKNOWN_PID 42

// Posiciones (en qwords desde el rsp) del stack inicial: 15 registros de pushState y despues lo que lee iretq.
#define FRAME_RIP 15
#define FRAME_CS 16
#define FRAME_RFLAGS 17
#define FRAME_RSP 18
#define FRAME_SS 19

void testOnlyTheShellKeepsRunning(CuTest *const cuTest);
void testScheduleSwitchesToTheNextReadyProcess(CuTest *const cuTest);
void testScheduleSavesTheRspOfTheInterruptedProcess(CuTest *const cuTest);
void testProcessesRunInRoundRobinOrder(CuTest *const cuTest);
void testReservedButNotAdmittedProcessIsNotScheduled(CuTest *const cuTest);
void testAdmittingAnUnknownPidFails(CuTest *const cuTest);
void testAdmittingTwiceFails(CuTest *const cuTest);
void testInitForgetsThePreviousProcesses(CuTest *const cuTest);
void testHighestPriorityProcessRunsForThreeTicks(CuTest *const cuTest);
void testProcessesWithDifferentPrioritiesKeepTheRoundRobinOrder(CuTest *const cuTest);
void testPriorityAboveTheHighestIsRejected(CuTest *const cuTest);
void testIdleRunsWhenEveryProcessIsBlocked(CuTest *const cuTest);
void testIdleStackLooksLikeAnInterruptedProcess(CuTest *const cuTest);
void testIdleKeepsRunningWhileNobodyIsReady(CuTest *const cuTest);
void testUnblockedProcessRunsAfterTheIdle(CuTest *const cuTest);
void testBlockedProcessIsSkipped(CuTest *const cuTest);
void testBlockingAnUnknownPidFails(CuTest *const cuTest);
void testProcessBlockedByUserIsSkipped(CuTest *const cuTest);
void testIdleRunsWhenEveryProcessIsBlockedByUser(CuTest *const cuTest);
void testWakingAProcessBlockedByUserDoesNotScheduleIt(CuTest *const cuTest);
void testTerminatedProcessIsNeverScheduledAgain(CuTest *const cuTest);
void testTerminatingTheRunningProcessSwitchesOnTheNextTick(CuTest *const cuTest);
void testTerminatingAnUnknownPidFails(CuTest *const cuTest);
void testTerminatedProcessCannotBeBlocked(CuTest *const cuTest);
void testUnblockingDoesNotReviveATerminatedProcess(CuTest *const cuTest);
void testABlockedProcessIsBlocked(CuTest *const cuTest);
void testAReadyProcessIsNotBlocked(CuTest *const cuTest);
void testAnUnblockedProcessIsNotBlocked(CuTest *const cuTest);
void testATerminatedProcessIsNotBlocked(CuTest *const cuTest);
void testAnUnknownPidIsNotBlocked(CuTest *const cuTest);
void testIdleRunsWhenEveryProcessIsTerminated(CuTest *const cuTest);
void testCurrentPidIsTheShellAtStart(CuTest *const cuTest);
void testCurrentPidFollowsTheScheduledProcess(CuTest *const cuTest);
void testCurrentPidIsInvalidWhileTheIdleRuns(CuTest *const cuTest);
void testYieldSwitchesEvenWithQuantumLeft(CuTest *const cuTest);
void testYieldKeepsTheOnlyReadyProcessRunning(CuTest *const cuTest);
void testYieldFromATerminatedProcessNeverComesBack(CuTest *const cuTest);
void testNewPriorityMakesTheProcessRunLonger(CuTest *const cuTest);
void testNewPriorityAboveTheHighestIsRejected(CuTest *const cuTest);
void testChangingThePriorityOfAnUnknownPidFails(CuTest *const cuTest);
void testChangingThePriorityOfATerminatedProcessFails(CuTest *const cuTest);
void testChangingThePriorityOfAnUnadmittedProcessFails(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test SchedulerTests[] = {
	testOnlyTheShellKeepsRunning,
	testScheduleSwitchesToTheNextReadyProcess,
	testScheduleSavesTheRspOfTheInterruptedProcess,
	testProcessesRunInRoundRobinOrder,
	testReservedButNotAdmittedProcessIsNotScheduled,
	testAdmittingAnUnknownPidFails,
	testAdmittingTwiceFails,
	testInitForgetsThePreviousProcesses,
	testHighestPriorityProcessRunsForThreeTicks,
	testProcessesWithDifferentPrioritiesKeepTheRoundRobinOrder,
	testPriorityAboveTheHighestIsRejected,
	testIdleRunsWhenEveryProcessIsBlocked,
	testIdleStackLooksLikeAnInterruptedProcess,
	testIdleKeepsRunningWhileNobodyIsReady,
	testUnblockedProcessRunsAfterTheIdle,
	testBlockedProcessIsSkipped,
	testBlockingAnUnknownPidFails,
	testProcessBlockedByUserIsSkipped,
	testIdleRunsWhenEveryProcessIsBlockedByUser,
	testWakingAProcessBlockedByUserDoesNotScheduleIt,
	testTerminatedProcessIsNeverScheduledAgain,
	testTerminatingTheRunningProcessSwitchesOnTheNextTick,
	testTerminatingAnUnknownPidFails,
	testTerminatedProcessCannotBeBlocked,
	testUnblockingDoesNotReviveATerminatedProcess,
	testABlockedProcessIsBlocked,
	testAReadyProcessIsNotBlocked,
	testAnUnblockedProcessIsNotBlocked,
	testATerminatedProcessIsNotBlocked,
	testAnUnknownPidIsNotBlocked,
	testIdleRunsWhenEveryProcessIsTerminated,
	testCurrentPidIsTheShellAtStart,
	testCurrentPidFollowsTheScheduledProcess,
	testCurrentPidIsInvalidWhileTheIdleRuns,
	testYieldSwitchesEvenWithQuantumLeft,
	testYieldKeepsTheOnlyReadyProcessRunning,
	testYieldFromATerminatedProcessNeverComesBack,
	testNewPriorityMakesTheProcessRunLonger,
	testNewPriorityAboveTheHighestIsRejected,
	testChangingThePriorityOfAnUnknownPidFails,
	testChangingThePriorityOfATerminatedProcessFails,
	testChangingThePriorityOfAnUnadmittedProcessFails};
static const size_t TestQuantity = sizeof(SchedulerTests) / sizeof(SchedulerTests[0]);

// Entry point de mentira para el idle: los tests nunca lo ejecutan, solo comparan su direccion.
static void fakeIdle(void) {
}

static inline void givenAStartedScheduler(void);
static inline void givenAReservedProcess(Pid pid, uint8_t priority, uint64_t rsp);
static inline void givenAReadyProcess(Pid pid, uint64_t rsp);
static inline void givenAReadyProcessWithPriority(Pid pid, uint8_t priority, uint64_t rsp);
static inline void givenABlockedProcess(Pid pid);
static inline void givenAProcessBlockedByUser(Pid pid);
static inline void givenATerminatedProcess(Pid pid);

static inline void whenTheTimerInterrupts(uint64_t rsp);
static inline void whenTheRunningProcessYields(uint64_t rsp);

static inline void thenTheNextRspIs(CuTest *const cuTest, uint64_t expected);
static inline void thenTheIdleIsRunning(CuTest *const cuTest);
static inline void thenTheCurrentPidIs(CuTest *const cuTest, Pid expected);

static uint64_t nextRsp;

CuSuite *getSchedulerTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, SchedulerTests[i]);

	return suite;
}

void testOnlyTheShellKeepsRunning(CuTest *const cuTest) {
	givenAStartedScheduler();

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testScheduleSwitchesToTheNextReadyProcess(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, FIRST_RSP);
}

void testScheduleSavesTheRspOfTheInterruptedProcess(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	whenTheTimerInterrupts(SHELL_RSP);
	whenTheTimerInterrupts(FIRST_NEW_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);

	whenTheTimerInterrupts(SHELL_NEW_RSP);
	thenTheNextRspIs(cuTest, FIRST_NEW_RSP);
}

void testProcessesRunInRoundRobinOrder(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenAReadyProcess(2, SECOND_RSP);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, SECOND_RSP);

	whenTheTimerInterrupts(SECOND_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testReservedButNotAdmittedProcessIsNotScheduled(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReservedProcess(1, PRIORITY_LOWEST, FIRST_RSP);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testAdmittingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedScheduler();

	CuAssertIntEquals(cuTest, -1, scheduler_admit(UNKNOWN_PID));
}

void testAdmittingTwiceFails(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	CuAssertIntEquals(cuTest, -1, scheduler_admit(1));
}

void testInitForgetsThePreviousProcesses(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenAStartedScheduler();

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testHighestPriorityProcessRunsForThreeTicks(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcessWithPriority(1, PRIORITY_HIGHEST, FIRST_RSP);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testProcessesWithDifferentPrioritiesKeepTheRoundRobinOrder(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcessWithPriority(1, PRIORITY_LOWEST + 1, FIRST_RSP);
	givenAReadyProcessWithPriority(2, PRIORITY_LOWEST, SECOND_RSP);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, SECOND_RSP);

	whenTheTimerInterrupts(SECOND_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testPriorityAboveTheHighestIsRejected(CuTest *const cuTest) {
	givenAStartedScheduler();

	givenAReservedProcess(1, PRIORITY_HIGHEST + 1, FIRST_RSP);

	int admitted = scheduler_admit(1);
	whenTheTimerInterrupts(SHELL_RSP);

	CuAssertIntEquals(cuTest, -1, admitted);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testIdleRunsWhenEveryProcessIsBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenABlockedProcess(0);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheIdleIsRunning(cuTest);
}

void testIdleStackLooksLikeAnInterruptedProcess(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenABlockedProcess(0);

	whenTheTimerInterrupts(SHELL_RSP);

	uint64_t *frame = (uint64_t *) nextRsp;
	for (int i = 0; i < FRAME_RIP; i++)
		CuAssertTrue(cuTest, frame[i] == 0);
	CuAssertTrue(cuTest, frame[FRAME_RIP] == (uint64_t) fakeIdle);
	CuAssertTrue(cuTest, frame[FRAME_CS] == KERNEL_CODE_SELECTOR);
	CuAssertTrue(cuTest, frame[FRAME_RFLAGS] == 0x202);
	CuAssertTrue(cuTest, frame[FRAME_RSP] % 16 == 8);
	CuAssertTrue(cuTest, frame[FRAME_SS] == 0);
}

void testIdleKeepsRunningWhileNobodyIsReady(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenABlockedProcess(0);

	whenTheTimerInterrupts(SHELL_RSP);
	whenTheTimerInterrupts(nextRsp);

	thenTheIdleIsRunning(cuTest);
}

void testUnblockedProcessRunsAfterTheIdle(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenABlockedProcess(0);
	givenABlockedProcess(1);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheIdleIsRunning(cuTest);

	scheduler_unblock(1);
	whenTheTimerInterrupts(nextRsp);
	thenTheNextRspIs(cuTest, FIRST_RSP);
}

void testBlockedProcessIsSkipped(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenAReadyProcess(2, SECOND_RSP);
	givenABlockedProcess(1);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SECOND_RSP);
}

void testBlockingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedScheduler();

	CuAssertIntEquals(cuTest, -1, scheduler_block(UNKNOWN_PID));
	CuAssertIntEquals(cuTest, -1, scheduler_unblock(UNKNOWN_PID));
}

void testProcessBlockedByUserIsSkipped(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenAReadyProcess(2, SECOND_RSP);
	givenAProcessBlockedByUser(1);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SECOND_RSP);
}

void testIdleRunsWhenEveryProcessIsBlockedByUser(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAProcessBlockedByUser(0);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheIdleIsRunning(cuTest);
}

void testWakingAProcessBlockedByUserDoesNotScheduleIt(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenABlockedProcess(0);
	givenABlockedProcess(1);
	givenAProcessBlockedByUser(1);

	scheduler_unblock(1);
	whenTheTimerInterrupts(SHELL_RSP);

	thenTheIdleIsRunning(cuTest);
}

void testTerminatedProcessIsNeverScheduledAgain(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenATerminatedProcess(1);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);

	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testTerminatingTheRunningProcessSwitchesOnTheNextTick(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcessWithPriority(1, PRIORITY_HIGHEST, FIRST_RSP);
	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	givenATerminatedProcess(1);
	whenTheTimerInterrupts(FIRST_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testTerminatingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedScheduler();

	CuAssertIntEquals(cuTest, -1, scheduler_terminate(UNKNOWN_PID));
}

void testTerminatedProcessCannotBeBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenATerminatedProcess(1);

	CuAssertIntEquals(cuTest, -1, scheduler_block(1));
}

void testUnblockingDoesNotReviveATerminatedProcess(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenATerminatedProcess(1);

	scheduler_unblock(1);
	whenTheTimerInterrupts(SHELL_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testABlockedProcessIsBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenABlockedProcess(1);

	CuAssertTrue(cuTest, scheduler_isBlocked(1));
}

void testAReadyProcessIsNotBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	CuAssertTrue(cuTest, !scheduler_isBlocked(1));
}

void testAnUnblockedProcessIsNotBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenABlockedProcess(1);

	scheduler_unblock(1);

	CuAssertTrue(cuTest, !scheduler_isBlocked(1));
}

void testATerminatedProcessIsNotBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenABlockedProcess(1);
	givenATerminatedProcess(1);

	CuAssertTrue(cuTest, !scheduler_isBlocked(1));
}

void testAnUnknownPidIsNotBlocked(CuTest *const cuTest) {
	givenAStartedScheduler();

	CuAssertTrue(cuTest, !scheduler_isBlocked(UNKNOWN_PID));
}

void testIdleRunsWhenEveryProcessIsTerminated(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenATerminatedProcess(0);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheIdleIsRunning(cuTest);
}

void testCurrentPidIsTheShellAtStart(CuTest *const cuTest) {
	givenAStartedScheduler();

	thenTheCurrentPidIs(cuTest, 0);
}

void testCurrentPidFollowsTheScheduledProcess(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheCurrentPidIs(cuTest, 1);
}

void testCurrentPidIsInvalidWhileTheIdleRuns(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenABlockedProcess(0);

	whenTheTimerInterrupts(SHELL_RSP);

	thenTheCurrentPidIs(cuTest, INVALID_PID);
}

void testYieldSwitchesEvenWithQuantumLeft(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcessWithPriority(1, PRIORITY_HIGHEST, FIRST_RSP);
	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);

	whenTheRunningProcessYields(FIRST_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testYieldKeepsTheOnlyReadyProcessRunning(CuTest *const cuTest) {
	givenAStartedScheduler();

	whenTheRunningProcessYields(SHELL_RSP);

	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testYieldFromATerminatedProcessNeverComesBack(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	whenTheTimerInterrupts(SHELL_RSP);
	givenATerminatedProcess(1);

	whenTheRunningProcessYields(FIRST_NEW_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);

	whenTheRunningProcessYields(SHELL_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testNewPriorityMakesTheProcessRunLonger(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	int changed = scheduler_setPriority(1, PRIORITY_HIGHEST);

	CuAssertIntEquals(cuTest, 0, changed);
	whenTheTimerInterrupts(SHELL_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);
	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);
	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, FIRST_RSP);
	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testNewPriorityAboveTheHighestIsRejected(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);

	CuAssertIntEquals(cuTest, -1, scheduler_setPriority(1, PRIORITY_HIGHEST + 1));

	whenTheTimerInterrupts(SHELL_RSP);
	whenTheTimerInterrupts(FIRST_RSP);
	thenTheNextRspIs(cuTest, SHELL_RSP);
}

void testChangingThePriorityOfAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedScheduler();

	CuAssertIntEquals(cuTest, -1, scheduler_setPriority(UNKNOWN_PID, PRIORITY_HIGHEST));
}

void testChangingThePriorityOfATerminatedProcessFails(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReadyProcess(1, FIRST_RSP);
	givenATerminatedProcess(1);

	CuAssertIntEquals(cuTest, -1, scheduler_setPriority(1, PRIORITY_HIGHEST));
}

void testChangingThePriorityOfAnUnadmittedProcessFails(CuTest *const cuTest) {
	givenAStartedScheduler();
	givenAReservedProcess(1, PRIORITY_LOWEST, FIRST_RSP);

	CuAssertIntEquals(cuTest, -1, scheduler_setPriority(1, PRIORITY_HIGHEST));
}

inline void givenAStartedScheduler(void) {
	processTable_init();
	processTable_reserve(SHELL_PID);
	scheduler_init(fakeIdle, SHELL_PID);
}

inline void givenAReservedProcess(Pid pid, uint8_t priority, uint64_t rsp) {
	ProcessControlBlock *process = processTable_reserve(pid);
	process->priority = priority;
	process->rsp = rsp;
}

inline void givenABlockedProcess(Pid pid) {
	scheduler_block(pid);
}

inline void givenAProcessBlockedByUser(Pid pid) {
	processTable_find(pid)->blockedByUser = true;
}

inline void givenATerminatedProcess(Pid pid) {
	scheduler_terminate(pid);
}

inline void givenAReadyProcess(Pid pid, uint64_t rsp) {
	givenAReadyProcessWithPriority(pid, PRIORITY_LOWEST, rsp);
}

inline void givenAReadyProcessWithPriority(Pid pid, uint8_t priority, uint64_t rsp) {
	givenAReservedProcess(pid, priority, rsp);
	scheduler_admit(pid);
}

inline void whenTheTimerInterrupts(uint64_t rsp) {
	nextRsp = schedule(rsp);
}

inline void whenTheRunningProcessYields(uint64_t rsp) {
	nextRsp = scheduler_yield(rsp);
}

inline void thenTheNextRspIs(CuTest *const cuTest, uint64_t expected) {
	CuAssertTrue(cuTest, nextRsp == expected);
}

inline void thenTheCurrentPidIs(CuTest *const cuTest, Pid expected) {
	CuAssertTrue(cuTest, scheduler_getCurrentPid() == expected);
}

inline void thenTheIdleIsRunning(CuTest *const cuTest) {
	uint64_t *frame = (uint64_t *) nextRsp;
	CuAssertTrue(cuTest, frame[FRAME_RIP] == (uint64_t) fakeIdle);
}
