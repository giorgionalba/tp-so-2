#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "process/processDescriptors.h"
#include "process/processManager.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/DescriptorTestSupport.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/ProcessTestSupport.h"
#include "support/PipeRegistryTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"
#include "support/UserMemoryTestSupport.h"
#include "syscalls/ProcessSyscallsTest.h"
#include "syscalls/processSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define FIRST_CREATED_PID 1
#define UNKNOWN_PID 42
#define ANY_RSP 0x3000
#define EXIT_CODE 7
#define SUCCESS 0
#define PROCESS_NAME "worker"
#define FIRST_ARGUMENT "endless_loop"
#define SECOND_ARGUMENT "42"
#define TWO_ARGUMENTS 2
#define PRIORITY_THAT_WRAPS_AROUND 256
#define NO_ARGUMENT 0
#define LISTING_CAPACITY 4
#define FOREGROUND true
#define BACKGROUND false
#define PIPE_FD 3
#define OUT_OF_RANGE_FD MAX_FILE_DESCRIPTORS

void testGetPidReturnsTheShellPidForTheShell(CuTest *const cuTest);
void testGetPidReturnsThePidOfTheRunningProcess(CuTest *const cuTest);
void testCreateProcessSyscallReturnsTheNewPid(CuTest *const cuTest);
void testCreateProcessSyscallKeepsTheNameAndArguments(CuTest *const cuTest);
void testCreateProcessSyscallWithoutMainReturnsError(CuTest *const cuTest);
void testCreateProcessSyscallInForegroundTakesTheForeground(CuTest *const cuTest);
void testCreateProcessSyscallInBackgroundLeavesTheShellInTheForeground(CuTest *const cuTest);
void testCreateProcessSyscallRedirectsTheStandardInput(CuTest *const cuTest);
void testCreateProcessSyscallRedirectsTheStandardOutput(CuTest *const cuTest);
void testCreateProcessSyscallWithoutRequestReturnsError(CuTest *const cuTest);
void testCreateProcessSyscallWithAnOutOfRangeDescriptorReturnsError(CuTest *const cuTest);
void testCreateProcessSyscallSharesTheJobOfAChild(CuTest *const cuTest);
void testExitSyscallTerminatesTheCaller(CuTest *const cuTest);
void testKillSyscallTerminatesTheTarget(CuTest *const cuTest);
void testKillSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest);
void testKillSyscallOfTheShellReturnsError(CuTest *const cuTest);
void testNiceSyscallChangesThePriority(CuTest *const cuTest);
void testNiceSyscallAboveTheHighestReturnsError(CuTest *const cuTest);
void testNiceSyscallDoesNotWrapAroundThePriority(CuTest *const cuTest);
void testNiceSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest);
void testBlockSyscallBlocksTheTarget(CuTest *const cuTest);
void testUnblockSyscallReadiesTheTarget(CuTest *const cuTest);
void testBlockSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest);
void testBlockSyscallOfTheShellReturnsError(CuTest *const cuTest);
void testUnblockSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest);
void testYieldSyscallForcesAContextSwitch(CuTest *const cuTest);
void testWaitSyscallGivesTheExitCodeOfAnExitedChild(CuTest *const cuTest);
void testWaitSyscallWithoutExitCodePointerStillSucceeds(CuTest *const cuTest);
void testWaitSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest);
void testWaitSyscallOfAProcessThatIsNotAChildReturnsError(CuTest *const cuTest);
void testProcessListSyscallReturnsTheListedQuantity(CuTest *const cuTest);
void testProcessListSyscallFillsTheBuffer(CuTest *const cuTest);
void testProcessListSyscallWithoutBufferReturnsError(CuTest *const cuTest);
void testProcessListSyscallDoesNotExceedTheCapacity(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessSyscallsTests[] = {
	testGetPidReturnsTheShellPidForTheShell,
	testGetPidReturnsThePidOfTheRunningProcess,
	testCreateProcessSyscallReturnsTheNewPid,
	testCreateProcessSyscallKeepsTheNameAndArguments,
	testCreateProcessSyscallWithoutMainReturnsError,
	testCreateProcessSyscallInForegroundTakesTheForeground,
	testCreateProcessSyscallInBackgroundLeavesTheShellInTheForeground,
	testCreateProcessSyscallRedirectsTheStandardInput,
	testCreateProcessSyscallRedirectsTheStandardOutput,
	testCreateProcessSyscallWithoutRequestReturnsError,
	testCreateProcessSyscallWithAnOutOfRangeDescriptorReturnsError,
	testCreateProcessSyscallSharesTheJobOfAChild,
	testExitSyscallTerminatesTheCaller,
	testKillSyscallTerminatesTheTarget,
	testKillSyscallOfAnUnknownPidReturnsError,
	testKillSyscallOfTheShellReturnsError,
	testNiceSyscallChangesThePriority,
	testNiceSyscallAboveTheHighestReturnsError,
	testNiceSyscallDoesNotWrapAroundThePriority,
	testNiceSyscallOfAnUnknownPidReturnsError,
	testBlockSyscallBlocksTheTarget,
	testUnblockSyscallReadiesTheTarget,
	testBlockSyscallOfAnUnknownPidReturnsError,
	testBlockSyscallOfTheShellReturnsError,
	testUnblockSyscallOfAnUnknownPidReturnsError,
	testYieldSyscallForcesAContextSwitch,
	testWaitSyscallGivesTheExitCodeOfAnExitedChild,
	testWaitSyscallWithoutExitCodePointerStillSucceeds,
	testWaitSyscallOfAnUnknownPidReturnsError,
	testWaitSyscallOfAProcessThatIsNotAChildReturnsError,
	testProcessListSyscallReturnsTheListedQuantity,
	testProcessListSyscallFillsTheBuffer,
	testProcessListSyscallWithoutBufferReturnsError,
	testProcessListSyscallDoesNotExceedTheCapacity};
static const size_t TestQuantity = sizeof(ProcessSyscallsTests) / sizeof(ProcessSyscallsTests[0]);

static char firstArgument[] = FIRST_ARGUMENT;
static char secondArgument[] = SECOND_ARGUMENT;
static char *arguments[] = {firstArgument, secondArgument, NULL};
static uint64_t result;
static int64_t exitCode;
static ProcessInfo listing[LISTING_CAPACITY];
static PipeRegistryADT pipeRegistry;

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystem(CuTest *const cuTest);
static inline Pid givenACreatedProcess(void);
static inline void givenTheRunningProcessIs(Pid pid);
static inline ProcessRequest givenARequest(bool foreground);
static inline PipeADT givenAPipeInTheShellAt(uint64_t fd, PipeEnd end);

static inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first, uint64_t second);
static inline void whenTheProcessIsRequested(const ProcessRequest *request);

static inline void thenTheResultIsAnError(CuTest *const cuTest);
static inline void thenTheResultIsSuccess(CuTest *const cuTest);

CuSuite *getProcessSyscallsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessSyscallsTests[i]);

	return suite;
}

void testGetPidReturnsTheShellPidForTheShell(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_GETPID, NO_ARGUMENT, NO_ARGUMENT);

	CuAssertTrue(cuTest, result == SHELL_PID);
}

void testGetPidReturnsThePidOfTheRunningProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	givenTheRunningProcessIs(pid);

	whenTheSyscallIsDispatched(SYS_GETPID, NO_ARGUMENT, NO_ARGUMENT);

	CuAssertTrue(cuTest, result == (uint64_t) pid);
}

void testCreateProcessSyscallReturnsTheNewPid(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(BACKGROUND);

	whenTheProcessIsRequested(&request);

	CuAssertTrue(cuTest, result == FIRST_CREATED_PID);
	CuAssertPtrNotNull(cuTest, processTable_find(FIRST_CREATED_PID));
}

void testCreateProcessSyscallKeepsTheNameAndArguments(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(BACKGROUND);

	whenTheProcessIsRequested(&request);

	ProcessControlBlock *process = processTable_find((Pid) result);
	CuAssertStrEquals(cuTest, PROCESS_NAME, process->name);
	CuAssertTrue(cuTest, process->argc == TWO_ARGUMENTS);
	CuAssertStrEquals(cuTest, FIRST_ARGUMENT, process->argv[0]);
	CuAssertStrEquals(cuTest, SECOND_ARGUMENT, process->argv[1]);
}

void testCreateProcessSyscallWithoutMainReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(BACKGROUND);
	request.main = NULL;

	whenTheProcessIsRequested(&request);

	thenTheResultIsAnError(cuTest);
}

void testCreateProcessSyscallInForegroundTakesTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(FOREGROUND);

	whenTheProcessIsRequested(&request);

	CuAssertTrue(cuTest, processManager_isForeground((Pid) result));
	CuAssertTrue(cuTest, !processManager_isForeground(SHELL_PID));
}

void testCreateProcessSyscallInBackgroundLeavesTheShellInTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(BACKGROUND);

	whenTheProcessIsRequested(&request);

	CuAssertTrue(cuTest, !processManager_isForeground((Pid) result));
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testCreateProcessSyscallRedirectsTheStandardInput(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	PipeADT pipe = givenAPipeInTheShellAt(PIPE_FD, PIPE_READ_END);
	ProcessRequest request = givenARequest(BACKGROUND);
	request.stdinFd = PIPE_FD;

	whenTheProcessIsRequested(&request);

	CuAssertIntEquals(cuTest, IO_PIPE_READ_END, processDescriptors_ioTargetOf((Pid) result, STDIN));
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf((Pid) result, STDIN));
	CuAssertIntEquals(cuTest, IO_SCREEN, processDescriptors_ioTargetOf((Pid) result, STDOUT));
}

void testCreateProcessSyscallRedirectsTheStandardOutput(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	PipeADT pipe = givenAPipeInTheShellAt(PIPE_FD, PIPE_WRITE_END);
	ProcessRequest request = givenARequest(BACKGROUND);
	request.stdoutFd = PIPE_FD;

	whenTheProcessIsRequested(&request);

	CuAssertIntEquals(cuTest, IO_PIPE_WRITE_END, processDescriptors_ioTargetOf((Pid) result, STDOUT));
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf((Pid) result, STDOUT));
	CuAssertIntEquals(cuTest, IO_KEYBOARD, processDescriptors_ioTargetOf((Pid) result, STDIN));
}

void testCreateProcessSyscallWithoutRequestReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheProcessIsRequested(NULL);

	thenTheResultIsAnError(cuTest);
	CuAssertPtrEquals(cuTest, NULL, processTable_find(FIRST_CREATED_PID));
}

void testCreateProcessSyscallWithAnOutOfRangeDescriptorReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = givenARequest(BACKGROUND);
	request.stdinFd = OUT_OF_RANGE_FD;

	whenTheProcessIsRequested(&request);

	thenTheResultIsAnError(cuTest);
	CuAssertPtrEquals(cuTest, NULL, processTable_find(FIRST_CREATED_PID));
}

void testCreateProcessSyscallSharesTheJobOfAChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest first = givenARequest(FOREGROUND);
	whenTheProcessIsRequested(&first);
	Pid firstPid = (Pid) result;
	ProcessRequest second = givenARequest(FOREGROUND);
	second.sharesJobWith = firstPid;

	whenTheProcessIsRequested(&second);

	CuAssertTrue(cuTest, processManager_isForeground(firstPid));
	CuAssertTrue(cuTest, processManager_isForeground((Pid) result));
	CuAssertTrue(cuTest, !processManager_isForeground(SHELL_PID));
}

void testExitSyscallTerminatesTheCaller(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	givenTheRunningProcessIs(pid);

	whenTheSyscallIsDispatched(SYS_EXIT, EXIT_CODE, NO_ARGUMENT);

	CuAssertTrue(cuTest, processTable_find(pid)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(pid)->exitCode == EXIT_CODE);
	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
}

void testKillSyscallTerminatesTheTarget(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_KILL, (uint64_t) pid, NO_ARGUMENT);

	thenTheResultIsSuccess(cuTest);
	CuAssertTrue(cuTest, processTable_find(pid)->state == ZOMBIE);
}

void testKillSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_KILL, UNKNOWN_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testKillSyscallOfTheShellReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_KILL, SHELL_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
}

void testNiceSyscallChangesThePriority(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_NICE, (uint64_t) pid, PRIORITY_HIGHEST);

	thenTheResultIsSuccess(cuTest);
	CuAssertIntEquals(cuTest, PRIORITY_HIGHEST, processTable_find(pid)->priority);
}

void testNiceSyscallAboveTheHighestReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_NICE, (uint64_t) pid, PRIORITY_HIGHEST + 1);

	thenTheResultIsAnError(cuTest);
	CuAssertIntEquals(cuTest, PRIORITY_DEFAULT, processTable_find(pid)->priority);
}

void testNiceSyscallDoesNotWrapAroundThePriority(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	whenTheSyscallIsDispatched(SYS_NICE, (uint64_t) pid, PRIORITY_HIGHEST);

	whenTheSyscallIsDispatched(SYS_NICE, (uint64_t) pid, PRIORITY_THAT_WRAPS_AROUND);

	thenTheResultIsAnError(cuTest);
	CuAssertIntEquals(cuTest, PRIORITY_HIGHEST, processTable_find(pid)->priority);
}

void testNiceSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_NICE, UNKNOWN_PID, PRIORITY_HIGHEST);

	thenTheResultIsAnError(cuTest);
}

void testBlockSyscallBlocksTheTarget(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_BLOCK, (uint64_t) pid, NO_ARGUMENT);

	thenTheResultIsSuccess(cuTest);
	CuAssertTrue(cuTest, processTable_find(pid)->state == BLOCKED);
}

void testUnblockSyscallReadiesTheTarget(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	whenTheSyscallIsDispatched(SYS_BLOCK, (uint64_t) pid, NO_ARGUMENT);

	whenTheSyscallIsDispatched(SYS_UNBLOCK, (uint64_t) pid, NO_ARGUMENT);

	thenTheResultIsSuccess(cuTest);
	CuAssertTrue(cuTest, processTable_find(pid)->state == READY);
}

void testBlockSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_BLOCK, UNKNOWN_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testBlockSyscallOfTheShellReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_BLOCK, SHELL_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
}

void testUnblockSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_UNBLOCK, UNKNOWN_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testYieldSyscallForcesAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_YIELD, NO_ARGUMENT, NO_ARGUMENT);

	thenTheResultIsSuccess(cuTest);
	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
}

void testWaitSyscallGivesTheExitCodeOfAnExitedChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	givenTheRunningProcessIs(pid);
	whenTheSyscallIsDispatched(SYS_EXIT, EXIT_CODE, NO_ARGUMENT);
	givenTheRunningProcessIs(SHELL_PID);

	whenTheSyscallIsDispatched(SYS_WAIT, (uint64_t) pid, (uint64_t) &exitCode);

	thenTheResultIsSuccess(cuTest);
	CuAssertTrue(cuTest, exitCode == EXIT_CODE);
}

void testWaitSyscallWithoutExitCodePointerStillSucceeds(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	whenTheSyscallIsDispatched(SYS_KILL, (uint64_t) pid, NO_ARGUMENT);

	whenTheSyscallIsDispatched(SYS_WAIT, (uint64_t) pid, NO_ARGUMENT);

	thenTheResultIsSuccess(cuTest);
}

void testWaitSyscallOfAnUnknownPidReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_WAIT, UNKNOWN_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testWaitSyscallOfAProcessThatIsNotAChildReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();
	givenTheRunningProcessIs(pid);

	whenTheSyscallIsDispatched(SYS_WAIT, SHELL_PID, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testProcessListSyscallReturnsTheListedQuantity(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_PROCESS_LIST, (uint64_t) listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, result == 2);
}

void testProcessListSyscallFillsTheBuffer(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid pid = givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_PROCESS_LIST, (uint64_t) listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, listing[0].pid == SHELL_PID);
	CuAssertTrue(cuTest, listing[1].pid == pid);
	CuAssertStrEquals(cuTest, PROCESS_NAME, listing[1].name);
}

void testProcessListSyscallWithoutBufferReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_PROCESS_LIST, NO_ARGUMENT, LISTING_CAPACITY);

	thenTheResultIsAnError(cuTest);
}

void testProcessListSyscallDoesNotExceedTheCapacity(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenACreatedProcess();

	whenTheSyscallIsDispatched(SYS_PROCESS_LIST, (uint64_t) listing, 1);

	CuAssertTrue(cuTest, result == 1);
}

inline void givenAStartedSystem(CuTest *const cuTest) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	pipeRegistry = createPipeRegistryOverFreshMemory(cuTest);
	processManager_init(createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE), createUserMemoryOverFreshMemory(cuTest), pipeRegistry, createSemaphoreRegistryOverFreshMemory(cuTest));
	scheduler_init(fakeIdle, SHELL_PID);
	registerProcessSyscalls();
}

inline Pid givenACreatedProcess(void) {
	return createProcessWithOwnJob(PROCESS_NAME, fakeMain, TWO_ARGUMENTS, arguments, BACKGROUND, STDIN, STDOUT);
}

inline void givenTheRunningProcessIs(Pid pid) {
	while (scheduler_getCurrentPid() != pid)
		scheduler_yield(ANY_RSP);
}

inline ProcessRequest givenARequest(bool foreground) {
	return (ProcessRequest){
		.name = PROCESS_NAME,
		.main = fakeMain,
		.argc = TWO_ARGUMENTS,
		.argv = arguments,
		.foreground = foreground,
		.stdinFd = STDIN,
		.stdoutFd = STDOUT,
		.sharesJobWith = OWN_JOB,
	};
}

inline PipeADT givenAPipeInTheShellAt(uint64_t fd, PipeEnd end) {
	PipeADT pipe = pipeRegistry_createAnonymous(pipeRegistry);
	attachPipeToDescriptor(pipeRegistry, SHELL_PID, fd, pipe, end);
	return pipe;
}

inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first, uint64_t second) {
	result = syscallDispatcher(number, first, second, 0);
}

inline void whenTheProcessIsRequested(const ProcessRequest *request) {
	whenTheSyscallIsDispatched(SYS_CREATE_PROCESS, (uint64_t) request, NO_ARGUMENT);
}

inline void thenTheResultIsAnError(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

inline void thenTheResultIsSuccess(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == SUCCESS);
}
