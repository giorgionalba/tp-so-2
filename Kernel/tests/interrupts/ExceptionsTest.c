#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "interrupts/ExceptionsTest.h"
#include "interrupts/exceptions.h"
#include "process/processManager.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "drivers/keyboardInput.h"
#include "support/KeyboardFake.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/ProcessTestSupport.h"
#include "support/PipeRegistryTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"
#include "support/UserMemoryTestSupport.h"
#include "support/VideoFake.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define ANY_RSP 0x3000
#define PROCESS_NAME "failing"
#define NO_ARGUMENTS 0
#define FOREGROUND true
#define BACKGROUND false
#define NO_TYPED_INPUT ""
#define TYPED_INPUT "z"
#define TYPED_BEFORE_ENTER "ab"
#define ENTER_THEN_TYPED "\nz"
#define NEXT_TYPED_CHARACTER 'z'
#define CHARACTER_FROM_AN_EMPTY_KEYBOARD '\n'
#define UNKNOWN_EXCEPTION 99
#define SUCCESS 0

void testFailingChildBecomesAZombieWithTheExceptionExitCode(CuTest *const cuTest);
void testParentWaitingForTheFailingChildGetsTheExceptionExitCode(CuTest *const cuTest);
void testFailingChildForcesAContextSwitch(CuTest *const cuTest);
void testFailingChildDoesNotConsumeTheKeyboard(CuTest *const cuTest);
void testInvalidOpcodeInAChildAlsoTerminatesIt(CuTest *const cuTest);
void testUnknownExceptionInAChildAlsoTerminatesIt(CuTest *const cuTest);
void testFailingForegroundChildGivesTheForegroundBackToTheShell(CuTest *const cuTest);
void testFailingBackgroundChildDoesNotTouchTheForeground(CuTest *const cuTest);
void testFailingChildDoesNotTerminateItsSiblings(CuTest *const cuTest);
void testFailingShellIsNotTerminated(CuTest *const cuTest);
void testFailingShellReadsUntilEnterAndDiscardsTheRest(CuTest *const cuTest);
void testFailingShellDoesNotForceAContextSwitch(CuTest *const cuTest);
void testFailingShellStopsWaitingWhenTheKeyboardCannotBeRead(CuTest *const cuTest);
void testFailingChildIsReportedWithInterruptsDisabled(CuTest *const cuTest);
void testFailingShellIsReportedWithInterruptsDisabled(CuTest *const cuTest);
void testFailingShellKeepsInterruptsDisabledAfterWaitingForEnter(CuTest *const cuTest);
void testTheExceptionTitleIsNotPrintedInTheDefaultColor(CuTest *const cuTest);
void testTheRegistersArePrintedInTheDefaultColor(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ExceptionsTests[] = {
	testFailingChildBecomesAZombieWithTheExceptionExitCode,
	testParentWaitingForTheFailingChildGetsTheExceptionExitCode,
	testFailingChildForcesAContextSwitch,
	testFailingChildDoesNotConsumeTheKeyboard,
	testInvalidOpcodeInAChildAlsoTerminatesIt,
	testUnknownExceptionInAChildAlsoTerminatesIt,
	testFailingForegroundChildGivesTheForegroundBackToTheShell,
	testFailingBackgroundChildDoesNotTouchTheForeground,
	testFailingChildDoesNotTerminateItsSiblings,
	testFailingShellIsNotTerminated,
	testFailingShellReadsUntilEnterAndDiscardsTheRest,
	testFailingShellDoesNotForceAContextSwitch,
	testFailingShellStopsWaitingWhenTheKeyboardCannotBeRead,
	testFailingChildIsReportedWithInterruptsDisabled,
	testFailingShellIsReportedWithInterruptsDisabled,
	testFailingShellKeepsInterruptsDisabledAfterWaitingForEnter,
	testTheExceptionTitleIsNotPrintedInTheDefaultColor,
	testTheRegistersArePrintedInTheDefaultColor};
static const size_t TestQuantity = sizeof(ExceptionsTests) / sizeof(ExceptionsTests[0]);

static Pid failingPid;
static Pid siblingPid;
static int waitResult;
static int64_t receivedExitCode;

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystem(CuTest *const cuTest);
static inline void givenAChildRunning(bool foreground);
static inline void givenASiblingCreated(void);
static inline void givenTheInterruptGateDisabledTheInterrupts(void);

static inline void whenTheRunningProcessDividesByZero(void);
static inline void whenTheRunningProcessRaises(uint64_t exceptionId);
static inline void whenTheShellWaitsForTheFailingChild(void);

static inline void thenTheFailingChildIsAZombieWithTheExceptionExitCode(CuTest *const cuTest);

CuSuite *getExceptionsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ExceptionsTests[i]);

	return suite;
}

void testFailingChildBecomesAZombieWithTheExceptionExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	thenTheFailingChildIsAZombieWithTheExceptionExitCode(cuTest);
}

void testParentWaitingForTheFailingChildGetsTheExceptionExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);
	whenTheRunningProcessDividesByZero();

	whenTheShellWaitsForTheFailingChild();

	CuAssertIntEquals(cuTest, SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == EXCEPTION_EXIT_CODE);
}

void testFailingChildForcesAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
}

void testFailingChildDoesNotConsumeTheKeyboard(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(FOREGROUND);
	keyboardFakeReset(TYPED_INPUT);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == NEXT_TYPED_CHARACTER);
}

void testInvalidOpcodeInAChildAlsoTerminatesIt(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessRaises(EXCEPTION_INVALID_OPCODE);

	thenTheFailingChildIsAZombieWithTheExceptionExitCode(cuTest);
}

void testUnknownExceptionInAChildAlsoTerminatesIt(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessRaises(UNKNOWN_EXCEPTION);

	thenTheFailingChildIsAZombieWithTheExceptionExitCode(cuTest);
}

void testFailingForegroundChildGivesTheForegroundBackToTheShell(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(FOREGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
	CuAssertTrue(cuTest, !processManager_isForeground(failingPid));
}

void testFailingBackgroundChildDoesNotTouchTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testFailingChildDoesNotTerminateItsSiblings(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenASiblingCreated();
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, processTable_find(siblingPid)->state == READY);
}

void testFailingShellIsNotTerminated(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
}

void testFailingShellReadsUntilEnterAndDiscardsTheRest(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	keyboardFakeReset(TYPED_BEFORE_ENTER ENTER_THEN_TYPED);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == CHARACTER_FROM_AN_EMPTY_KEYBOARD);
}

void testFailingShellDoesNotForceAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheRunningProcessDividesByZero();

	CuAssertIntEquals(cuTest, 0, contextSwitchFakeForcedSwitches());
}

void testFailingShellStopsWaitingWhenTheKeyboardCannotBeRead(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	keyboardFakeExhaustTheMemoryForWaitingReaders();

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
}

void testFailingChildIsReportedWithInterruptsDisabled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);
	givenTheInterruptGateDisabledTheInterrupts();

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, videoFakePrintCalls() > 0);
	CuAssertTrue(cuTest, !videoFakePrintedWithInterruptsEnabled());
}

void testFailingShellIsReportedWithInterruptsDisabled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheInterruptGateDisabledTheInterrupts();

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, videoFakePrintCalls() > 0);
	CuAssertTrue(cuTest, !videoFakePrintedWithInterruptsEnabled());
}

void testFailingShellKeepsInterruptsDisabledAfterWaitingForEnter(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheInterruptGateDisabledTheInterrupts();

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, !cpuFakeInterruptsEnabled());
}

void testTheExceptionTitleIsNotPrintedInTheDefaultColor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, videoFakeFirstPrintColor() != DEFAULT_FONT_COLOR);
}

void testTheRegistersArePrintedInTheDefaultColor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessDividesByZero();

	CuAssertTrue(cuTest, videoFakeLastPrintColor() == DEFAULT_FONT_COLOR);
}

inline void givenTheInterruptGateDisabledTheInterrupts(void) {
	cpuFakeReset(false);
	videoFakeReset();
}

inline void givenAStartedSystem(CuTest *const cuTest) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	keyboardFakeReset(NO_TYPED_INPUT);
	videoFakeReset();
	processManager_init(createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE), createUserMemoryOverFreshMemory(cuTest), createPipeRegistryOverFreshMemory(cuTest), createSemaphoreRegistryOverFreshMemory(cuTest), TEST_SHELL_STACK_BASE);
	scheduler_init(fakeIdle, SHELL_PID);
}

inline void givenASiblingCreated(void) {
	siblingPid = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);
}

inline void givenAChildRunning(bool foreground) {
	failingPid = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, foreground, STDIN, STDOUT);
	while (scheduler_getCurrentPid() != failingPid)
		scheduler_yield(ANY_RSP);
	contextSwitchFakeReset();
}

inline void whenTheRunningProcessDividesByZero(void) {
	whenTheRunningProcessRaises(EXCEPTION_ZERO_DIVISION);
}

inline void whenTheRunningProcessRaises(uint64_t exceptionId) {
	exceptionDispatcher(exceptionId);
}

inline void whenTheShellWaitsForTheFailingChild(void) {
	while (scheduler_getCurrentPid() != SHELL_PID)
		scheduler_yield(ANY_RSP);
	waitResult = processManager_wait(failingPid, &receivedExitCode);
}

inline void thenTheFailingChildIsAZombieWithTheExceptionExitCode(CuTest *const cuTest) {
	const ProcessControlBlock *process = processTable_find(failingPid);
	CuAssertTrue(cuTest, process->state == ZOMBIE);
	CuAssertTrue(cuTest, process->exitCode == EXCEPTION_EXIT_CODE);
}
