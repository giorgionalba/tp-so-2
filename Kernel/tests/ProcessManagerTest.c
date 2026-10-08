#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ContextSwitchFake.h"
#include "CpuFake.h"
#include "CuTest.h"
#include "MemoryManagerTestSupport.h"
#include "ProcessManagerTest.h"
#include "processContext.h"
#include "processManager.h"
#include "processTable.h"
#include "scheduler.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define MEMORY_SMALLER_THAN_A_STACK 0x1000
#define SHELL_RSP 0x1000
#define SHELL_NAME "shell"
#define NAME_LONGER_THAN_THE_CAPACITY "a_process_name_that_is_much_longer_than_the_capacity"
#define FIRST_CREATED_PID 1
#define SECOND_CREATED_PID 2
#define THIRD_CREATED_PID 3
#define FILLER_PID_BASE 1000
#define STACK_ALIGNMENT 16
#define ALIGNMENT_AFTER_A_CALL 8
#define EXIT_CODE 7
#define PROCESS_NAME "worker"
#define FIRST_ARGUMENT "endless_loop"
#define SECOND_ARGUMENT "42"
#define NO_ARGUMENTS 0
#define ONE_ARGUMENT 1
#define TWO_ARGUMENTS 2

void testFirstCreatedProcessGetsPidOne(CuTest *const cuTest);
void testCreatedProcessesGetConsecutivePids(CuTest *const cuTest);
void testFailedCreationDoesNotConsumeAPid(CuTest *const cuTest);
void testCreatedProcessRunsOnTheNextTick(CuTest *const cuTest);
void testCreatedProcessReceivesItsMainAndArguments(CuTest *const cuTest);
void testCreatedProcessStartsThroughTheWrapper(CuTest *const cuTest);
void testCreatedProcessStackFollowsTheAbi(CuTest *const cuTest);
void testCreationWithoutNameFails(CuTest *const cuTest);
void testCreationWithoutMainFails(CuTest *const cuTest);
void testCreationWithMissingArgvFails(CuTest *const cuTest);
void testCreationWithoutMemoryFails(CuTest *const cuTest);
void testCreationWhenTheTableIsFullFails(CuTest *const cuTest);
void testFailedCreationLeavesTheSlotFree(CuTest *const cuTest);
void testShellIsRegisteredAsTheRunningProcess(CuTest *const cuTest);
void testCreatedProcessKeepsItsNameAndParent(CuTest *const cuTest);
void testLongNameIsTruncated(CuTest *const cuTest);
void testExitKeepsTheExitCode(CuTest *const cuTest);
void testCreationKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testExitedProcessIsNeverScheduledAgain(CuTest *const cuTest);
void testExitForcesAContextSwitchWithInterruptsDisabled(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessManagerTests[] = {
	testFirstCreatedProcessGetsPidOne,
	testCreatedProcessesGetConsecutivePids,
	testFailedCreationDoesNotConsumeAPid,
	testCreatedProcessRunsOnTheNextTick,
	testCreatedProcessReceivesItsMainAndArguments,
	testCreatedProcessStartsThroughTheWrapper,
	testCreatedProcessStackFollowsTheAbi,
	testCreationWithoutNameFails,
	testCreationWithoutMainFails,
	testCreationWithMissingArgvFails,
	testCreationWithoutMemoryFails,
	testCreationWhenTheTableIsFullFails,
	testFailedCreationLeavesTheSlotFree,
	testShellIsRegisteredAsTheRunningProcess,
	testCreatedProcessKeepsItsNameAndParent,
	testLongNameIsTruncated,
	testExitKeepsTheExitCode,
	testCreationKeepsTheInterruptStateAsItWas,
	testExitedProcessIsNeverScheduledAgain,
	testExitForcesAContextSwitchWithInterruptsDisabled};
static const size_t TestQuantity = sizeof(ProcessManagerTests) / sizeof(ProcessManagerTests[0]);

static MemoryManagerADT memoryManager;
static char firstArgument[] = FIRST_ARGUMENT;
static char secondArgument[] = SECOND_ARGUMENT;
static char *arguments[] = {firstArgument, secondArgument, NULL};
static Pid createdPid;
static ProcessContext *createdContext;

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystem(CuTest *const cuTest);
static inline void givenAStartedSystemWithMemory(CuTest *const cuTest, size_t memorySize);
static inline void givenAFullProcessTable(void);
static inline void givenTheCreatedProcessRunning(void);

static inline void whenAProcessIsCreated(void);
static inline void whenTheTimerInterrupts(void);
static inline void whenTheRunningProcessExits(void);

static inline void thenCreationFailedWithoutUsingMemory(CuTest *const cuTest);

CuSuite *getProcessManagerTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessManagerTests[i]);

	return suite;
}

void testFirstCreatedProcessGetsPidOne(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == FIRST_CREATED_PID);
}

void testCreatedProcessesGetConsecutivePids(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	Pid first = processManager_create(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL);
	Pid second = processManager_create(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL);
	Pid third = processManager_create(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL);

	CuAssertTrue(cuTest, first == FIRST_CREATED_PID);
	CuAssertTrue(cuTest, second == SECOND_CREATED_PID);
	CuAssertTrue(cuTest, third == THIRD_CREATED_PID);
}

void testFailedCreationDoesNotConsumeAPid(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	processManager_create(NULL, fakeMain, NO_ARGUMENTS, NULL);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == FIRST_CREATED_PID);
}

void testCreatedProcessRunsOnTheNextTick(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, scheduler_getCurrentPid() == createdPid);
}

void testCreatedProcessReceivesItsMainAndArguments(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	char **receivedArguments = (char **) createdContext->rdx;
	CuAssertTrue(cuTest, createdContext->rdi == (uint64_t) fakeMain);
	CuAssertTrue(cuTest, createdContext->rsi == TWO_ARGUMENTS);
	CuAssertTrue(cuTest, receivedArguments != arguments);
	CuAssertStrEquals(cuTest, FIRST_ARGUMENT, receivedArguments[0]);
	CuAssertStrEquals(cuTest, SECOND_ARGUMENT, receivedArguments[1]);
	CuAssertPtrEquals(cuTest, NULL, receivedArguments[TWO_ARGUMENTS]);
}

void testCreatedProcessStartsThroughTheWrapper(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext->rip != 0);
	CuAssertTrue(cuTest, createdContext->rip != (uint64_t) fakeMain);
}

void testCreatedProcessStackFollowsTheAbi(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext->rsp % STACK_ALIGNMENT == ALIGNMENT_AFTER_A_CALL);
}

void testCreationWithoutNameFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = processManager_create(NULL, fakeMain, TWO_ARGUMENTS, arguments);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithoutMainFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = processManager_create(PROCESS_NAME, NULL, TWO_ARGUMENTS, arguments);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithMissingArgvFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = processManager_create(PROCESS_NAME, fakeMain, ONE_ARGUMENT, NULL);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithoutMemoryFails(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	whenAProcessIsCreated();

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWhenTheTableIsFullFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAFullProcessTable();

	whenAProcessIsCreated();

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testFailedCreationLeavesTheSlotFree(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	whenAProcessIsCreated();

	CuAssertPtrEquals(cuTest, NULL, processTable_find(FIRST_CREATED_PID));
}

void testShellIsRegisteredAsTheRunningProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	ProcessControlBlock *shell = processTable_find(SHELL_PID);

	CuAssertPtrNotNull(cuTest, shell);
	CuAssertStrEquals(cuTest, SHELL_NAME, shell->name);
	CuAssertTrue(cuTest, shell->state == RUNNING);
	CuAssertTrue(cuTest, scheduler_getCurrentPid() == SHELL_PID);
}

void testCreatedProcessKeepsItsNameAndParent(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertStrEquals(cuTest, PROCESS_NAME, process->name);
	CuAssertTrue(cuTest, process->parentPid == SHELL_PID);
}

void testLongNameIsTruncated(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = processManager_create(NAME_LONGER_THAN_THE_CAPACITY, fakeMain, NO_ARGUMENTS, NULL);

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertTrue(cuTest, strlen(process->name) == PROCESS_NAME_CAPACITY - 1);
}

void testExitKeepsTheExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertTrue(cuTest, process->state == ZOMBIE);
	CuAssertTrue(cuTest, process->exitCode == EXIT_CODE);
}

void testCreationKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testExitedProcessIsNeverScheduledAgain(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	CuAssertTrue(cuTest, scheduler_yield((uint64_t) createdContext) == SHELL_RSP);
	CuAssertTrue(cuTest, scheduler_yield(SHELL_RSP) == SHELL_RSP);
	CuAssertTrue(cuTest, schedule(SHELL_RSP) == SHELL_RSP);
}

void testExitForcesAContextSwitchWithInterruptsDisabled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, !contextSwitchFakeInterruptsWereEnabled());
}

inline void givenAStartedSystem(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, PROCESS_MEMORY_SIZE);
}

inline void givenAStartedSystemWithMemory(CuTest *const cuTest, size_t memorySize) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, memorySize);
	processManager_init(memoryManager);
	scheduler_init(fakeIdle, SHELL_PID);
	createdPid = INVALID_PID;
	createdContext = NULL;
}

inline void givenAFullProcessTable(void) {
	for (Pid pid = FILLER_PID_BASE; processTable_reserve(pid) != NULL; pid++)
		;
}

inline void givenTheCreatedProcessRunning(void) {
	whenAProcessIsCreated();
	whenTheTimerInterrupts();
}

inline void whenAProcessIsCreated(void) {
	createdPid = processManager_create(PROCESS_NAME, fakeMain, TWO_ARGUMENTS, arguments);
}

inline void whenTheTimerInterrupts(void) {
	createdContext = (ProcessContext *) schedule(SHELL_RSP);
}

inline void whenTheRunningProcessExits(void) {
	processManager_exitCurrent(EXIT_CODE);
}

inline void thenCreationFailedWithoutUsingMemory(CuTest *const cuTest) {
	CuAssertTrue(cuTest, createdPid == INVALID_PID);
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}
