#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ipc/pipeRegistry.h"
#include "process/processDescriptors.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "support/BlockerFake.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/DescriptorTestSupport.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/ProcessTestSupport.h"
#include "support/PipeRegistryTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"
#include "support/UserMemoryTestSupport.h"
#include "syscalls/PipeSyscallsTest.h"
#include "syscalls/pipeSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define PROCESS_NAME "worker"
#define ANY_RSP 0x3000
#define NO_ARGUMENT 0
#define SUCCESS 0
#define FIRST_FREE_DESCRIPTOR 3
#define SECOND_FREE_DESCRIPTOR 4
#define PIPE_NAME "datos"
#define OTHER_PIPE_NAME "otro"
#define EMPTY_NAME ""
#define NAME_TOO_LONG "un_nombre_de_pipe_demasiado_largo_para_el_registro"
#define INVALID_MODE 7
#define WRITTEN_TEXT "hola"
#define WRITTEN_TEXT_CAPACITY 16
#define NAME_CAPACITY 8
#define FAILING_ATTEMPTS (MAX_PIPES + 1)
#define REGISTRY_ENTRIES_LEFT (MAX_PIPES - 1)

void testPipeSyscallGivesTheReadAndTheWriteDescriptors(CuTest *const cuTest);
void testPipeSyscallUsesTheFirstFreeDescriptors(CuTest *const cuTest);
void testPipeSyscallConnectsTheWriteEndWithTheReadEnd(CuTest *const cuTest);
void testPipeSyscallMarksBothDescriptorsSoChildrenDoNotInheritThem(CuTest *const cuTest);
void testPipeSyscallWithoutBufferReturnsError(CuTest *const cuTest);
void testPipeSyscallWithoutRoomForTheTwoDescriptorsReturnsError(CuTest *const cuTest);
void testPipeSyscallThatFailsLeavesTheDescriptorsAsTheyWere(CuTest *const cuTest);
void testPipeSyscallThatFailsLeavesTheRegistryUsable(CuTest *const cuTest);
void testPipeOpenSyscallOpensTheReadEnd(CuTest *const cuTest);
void testPipeOpenSyscallOpensTheWriteEnd(CuTest *const cuTest);
void testPipeOpenSyscallGivesTheFirstFreeDescriptor(CuTest *const cuTest);
void testPipeOpenSyscallOfTheSameNameGivesTheSamePipe(CuTest *const cuTest);
void testPipeOpenSyscallOfDifferentNamesGivesDifferentPipes(CuTest *const cuTest);
void testPipeOpenSyscallDescriptorIsInheritedByChildren(CuTest *const cuTest);
void testTwoUnrelatedProcessesShareThePipeByName(CuTest *const cuTest);
void testPipeOpenSyscallBlocksUntilTheOtherEndOpens(CuTest *const cuTest);
void testPipeOpenSyscallWithoutNameReturnsError(CuTest *const cuTest);
void testPipeOpenSyscallWithAnEmptyNameReturnsError(CuTest *const cuTest);
void testPipeOpenSyscallWithANameThatDoesNotFitReturnsError(CuTest *const cuTest);
void testPipeOpenSyscallWithAnInvalidModeReturnsError(CuTest *const cuTest);
void testPipeOpenSyscallWithoutFreeDescriptorsReturnsError(CuTest *const cuTest);
void testPipeOpenSyscallThatFailsLeavesTheRegistryUsable(CuTest *const cuTest);
void testCloseSyscallClosesTheDescriptor(CuTest *const cuTest);
void testCloseSyscallOfTheWriteEndGivesEndOfFileToTheReader(CuTest *const cuTest);
void testCloseSyscallOfTheReadEndMakesTheWritesFail(CuTest *const cuTest);
void testCloseSyscallOfTheLastEndReleasesTheNamedPipe(CuTest *const cuTest);
void testCloseSyscallOfAClosedDescriptorReturnsError(CuTest *const cuTest);
void testCloseSyscallOfADescriptorOutsideTheTableReturnsError(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test PipeSyscallsTests[] = {
	testPipeSyscallGivesTheReadAndTheWriteDescriptors,
	testPipeSyscallUsesTheFirstFreeDescriptors,
	testPipeSyscallConnectsTheWriteEndWithTheReadEnd,
	testPipeSyscallMarksBothDescriptorsSoChildrenDoNotInheritThem,
	testPipeSyscallWithoutBufferReturnsError,
	testPipeSyscallWithoutRoomForTheTwoDescriptorsReturnsError,
	testPipeSyscallThatFailsLeavesTheDescriptorsAsTheyWere,
	testPipeSyscallThatFailsLeavesTheRegistryUsable,
	testPipeOpenSyscallOpensTheReadEnd,
	testPipeOpenSyscallOpensTheWriteEnd,
	testPipeOpenSyscallGivesTheFirstFreeDescriptor,
	testPipeOpenSyscallOfTheSameNameGivesTheSamePipe,
	testPipeOpenSyscallOfDifferentNamesGivesDifferentPipes,
	testPipeOpenSyscallDescriptorIsInheritedByChildren,
	testTwoUnrelatedProcessesShareThePipeByName,
	testPipeOpenSyscallBlocksUntilTheOtherEndOpens,
	testPipeOpenSyscallWithoutNameReturnsError,
	testPipeOpenSyscallWithAnEmptyNameReturnsError,
	testPipeOpenSyscallWithANameThatDoesNotFitReturnsError,
	testPipeOpenSyscallWithAnInvalidModeReturnsError,
	testPipeOpenSyscallWithoutFreeDescriptorsReturnsError,
	testPipeOpenSyscallThatFailsLeavesTheRegistryUsable,
	testCloseSyscallClosesTheDescriptor,
	testCloseSyscallOfTheWriteEndGivesEndOfFileToTheReader,
	testCloseSyscallOfTheReadEndMakesTheWritesFail,
	testCloseSyscallOfTheLastEndReleasesTheNamedPipe,
	testCloseSyscallOfAClosedDescriptorReturnsError,
	testCloseSyscallOfADescriptorOutsideTheTableReturnsError};
static const size_t TestQuantity = sizeof(PipeSyscallsTests) / sizeof(PipeSyscallsTests[0]);

static PipeRegistryADT pipeRegistry;
static uint64_t result;
static int64_t descriptors[2];
static Pid pipeSharingReader;
static uint64_t pipeSharingReadDescriptor;

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystem(CuTest *const cuTest);
static inline void givenAFullDescriptorTable(void);
static inline void givenOnlyOneFreeDescriptor(void);
static inline void givenTheRunningProcessIs(Pid pid);
static inline void givenAWriterIsAlreadyAttachedTo(const char *name);
static inline void givenAReaderIsAlreadyAttachedTo(const char *name);

static void theReaderOpensThePipeForReading(void);

static inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first, uint64_t second);
static inline void whenAPipeIsCreated(void);
static inline void whenThePipeIsOpened(const char *name, uint64_t mode);

static inline Pid aChildOfTheShell(void);
static inline PipeADT pipeOf(Pid pid, uint64_t descriptor);
static inline void thenTheResultIsAnError(CuTest *const cuTest);

CuSuite *getPipeSyscallsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, PipeSyscallsTests[i]);

	return suite;
}

void testPipeSyscallGivesTheReadAndTheWriteDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAPipeIsCreated();

	CuAssertTrue(cuTest, result == SUCCESS);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, (uint64_t) descriptors[0]) == IO_PIPE_READ_END);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, (uint64_t) descriptors[1]) == IO_PIPE_WRITE_END);
}

void testPipeSyscallUsesTheFirstFreeDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAPipeIsCreated();

	CuAssertIntEquals(cuTest, FIRST_FREE_DESCRIPTOR, descriptors[0]);
	CuAssertIntEquals(cuTest, SECOND_FREE_DESCRIPTOR, descriptors[1]);
}

void testPipeSyscallConnectsTheWriteEndWithTheReadEnd(CuTest *const cuTest) {
	char received[WRITTEN_TEXT_CAPACITY];
	givenAStartedSystem(cuTest);
	whenAPipeIsCreated();

	pipe_write(pipeOf(SHELL_PID, (uint64_t) descriptors[1]), WRITTEN_TEXT, sizeof(WRITTEN_TEXT));
	int64_t bytesRead = pipe_read(pipeOf(SHELL_PID, (uint64_t) descriptors[0]), received, sizeof(received));

	CuAssertIntEquals(cuTest, sizeof(WRITTEN_TEXT), bytesRead);
	CuAssertTrue(cuTest, memcmp(received, WRITTEN_TEXT, sizeof(WRITTEN_TEXT)) == 0);
}

void testPipeSyscallMarksBothDescriptorsSoChildrenDoNotInheritThem(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAPipeIsCreated();

	Pid child = aChildOfTheShell();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, (uint64_t) descriptors[0]) == IO_CLOSED);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, (uint64_t) descriptors[1]) == IO_CLOSED);
}

void testPipeSyscallWithoutBufferReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_PIPE, 0, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testPipeSyscallWithoutRoomForTheTwoDescriptorsReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenOnlyOneFreeDescriptor();

	whenAPipeIsCreated();

	thenTheResultIsAnError(cuTest);
}

void testPipeSyscallThatFailsLeavesTheDescriptorsAsTheyWere(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenOnlyOneFreeDescriptor();

	whenAPipeIsCreated();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, MAX_FILE_DESCRIPTORS - 1) == IO_CLOSED);
	CuAssertPtrEquals(cuTest, NULL, pipeOf(SHELL_PID, MAX_FILE_DESCRIPTORS - 1));
}

void testPipeSyscallThatFailsLeavesTheRegistryUsable(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAFullDescriptorTable();
	for (int i = 0; i < FAILING_ATTEMPTS; i++)
		whenAPipeIsCreated();

	for (int i = 0; i < REGISTRY_ENTRIES_LEFT; i++)
		CuAssertPtrNotNull(cuTest, pipeRegistry_createAnonymous(pipeRegistry));
}

void testPipeOpenSyscallOpensTheReadEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAWriterIsAlreadyAttachedTo(PIPE_NAME);

	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, result) == IO_PIPE_READ_END);
}

void testPipeOpenSyscallOpensTheWriteEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAReaderIsAlreadyAttachedTo(PIPE_NAME);

	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_WRITE);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, result) == IO_PIPE_WRITE_END);
}

void testPipeOpenSyscallGivesTheFirstFreeDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAWriterIsAlreadyAttachedTo(PIPE_NAME);

	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);

	CuAssertTrue(cuTest, result == FIRST_FREE_DESCRIPTOR);
}

void testPipeOpenSyscallOfTheSameNameGivesTheSamePipe(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAWriterIsAlreadyAttachedTo(PIPE_NAME);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);
	uint64_t readDescriptor = result;
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_WRITE);

	CuAssertPtrEquals(cuTest, pipeOf(SHELL_PID, readDescriptor), pipeOf(SHELL_PID, result));
}

void testPipeOpenSyscallOfDifferentNamesGivesDifferentPipes(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAWriterIsAlreadyAttachedTo(PIPE_NAME);
	givenAWriterIsAlreadyAttachedTo(OTHER_PIPE_NAME);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);
	uint64_t first = result;
	whenThePipeIsOpened(OTHER_PIPE_NAME, PIPE_MODE_READ);

	CuAssertTrue(cuTest, pipeOf(SHELL_PID, first) != pipeOf(SHELL_PID, result));
}

void testPipeOpenSyscallDescriptorIsInheritedByChildren(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAWriterIsAlreadyAttachedTo(PIPE_NAME);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);
	uint64_t descriptor = result;

	Pid child = aChildOfTheShell();

	CuAssertPtrEquals(cuTest, pipeOf(SHELL_PID, descriptor), pipeOf(child, descriptor));
}

void testTwoUnrelatedProcessesShareThePipeByName(CuTest *const cuTest) {
	char received[WRITTEN_TEXT_CAPACITY];
	givenAStartedSystem(cuTest);
	givenAReaderIsAlreadyAttachedTo(PIPE_NAME);
	Pid writer = aChildOfTheShell();
	Pid reader = aChildOfTheShell();
	givenTheRunningProcessIs(writer);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_WRITE);
	uint64_t writeDescriptor = result;
	givenTheRunningProcessIs(reader);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);
	uint64_t readDescriptor = result;

	pipe_write(pipeOf(writer, writeDescriptor), WRITTEN_TEXT, sizeof(WRITTEN_TEXT));
	int64_t bytesRead = pipe_read(pipeOf(reader, readDescriptor), received, sizeof(received));

	CuAssertIntEquals(cuTest, sizeof(WRITTEN_TEXT), bytesRead);
	CuAssertTrue(cuTest, memcmp(received, WRITTEN_TEXT, sizeof(WRITTEN_TEXT)) == 0);
}

void testPipeOpenSyscallBlocksUntilTheOtherEndOpens(CuTest *const cuTest) {
	char received[WRITTEN_TEXT_CAPACITY];
	givenAStartedSystem(cuTest);
	Pid writer = aChildOfTheShell();
	pipeSharingReader = aChildOfTheShell();
	givenTheRunningProcessIs(writer);
	blockerFakeOnBlock(theReaderOpensThePipeForReading);

	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_WRITE);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
	pipe_write(pipeOf(writer, result), WRITTEN_TEXT, sizeof(WRITTEN_TEXT));
	int64_t bytesRead = pipe_read(pipeOf(pipeSharingReader, pipeSharingReadDescriptor), received, sizeof(received));
	CuAssertIntEquals(cuTest, sizeof(WRITTEN_TEXT), bytesRead);
}

void testPipeOpenSyscallWithoutNameReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_PIPE_OPEN, 0, PIPE_MODE_READ);

	thenTheResultIsAnError(cuTest);
}

void testPipeOpenSyscallWithAnEmptyNameReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenThePipeIsOpened(EMPTY_NAME, PIPE_MODE_READ);

	thenTheResultIsAnError(cuTest);
}

void testPipeOpenSyscallWithANameThatDoesNotFitReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenThePipeIsOpened(NAME_TOO_LONG, PIPE_MODE_READ);

	thenTheResultIsAnError(cuTest);
}

void testPipeOpenSyscallWithAnInvalidModeReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenThePipeIsOpened(PIPE_NAME, INVALID_MODE);

	thenTheResultIsAnError(cuTest);
}

void testPipeOpenSyscallWithoutFreeDescriptorsReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAFullDescriptorTable();

	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);

	thenTheResultIsAnError(cuTest);
}

void testPipeOpenSyscallThatFailsLeavesTheRegistryUsable(CuTest *const cuTest) {
	char name[NAME_CAPACITY];
	givenAStartedSystem(cuTest);
	givenAFullDescriptorTable();
	for (int i = 0; i < FAILING_ATTEMPTS; i++) {
		name[0] = (char) ('a' + i);
		name[1] = '\0';
		whenThePipeIsOpened(name, PIPE_MODE_READ);
	}

	CuAssertPtrNotNull(cuTest, pipeRegistry_lookup(pipeRegistry, PIPE_NAME));
}

void testCloseSyscallClosesTheDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAPipeIsCreated();

	whenTheSyscallIsDispatched(SYS_CLOSE, (uint64_t) descriptors[0], NO_ARGUMENT);

	CuAssertTrue(cuTest, result == SUCCESS);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, (uint64_t) descriptors[0]) == IO_CLOSED);
}

void testCloseSyscallOfTheWriteEndGivesEndOfFileToTheReader(CuTest *const cuTest) {
	char received[WRITTEN_TEXT_CAPACITY];
	givenAStartedSystem(cuTest);
	whenAPipeIsCreated();
	PipeADT pipe = pipeOf(SHELL_PID, (uint64_t) descriptors[0]);

	whenTheSyscallIsDispatched(SYS_CLOSE, (uint64_t) descriptors[1], NO_ARGUMENT);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, pipe_read(pipe, received, sizeof(received)));
}

void testCloseSyscallOfTheReadEndMakesTheWritesFail(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAPipeIsCreated();
	PipeADT pipe = pipeOf(SHELL_PID, (uint64_t) descriptors[1]);

	whenTheSyscallIsDispatched(SYS_CLOSE, (uint64_t) descriptors[0], NO_ARGUMENT);

	CuAssertIntEquals(cuTest, PIPE_ERROR, pipe_write(pipe, WRITTEN_TEXT, sizeof(WRITTEN_TEXT)));
}

void testCloseSyscallOfTheLastEndReleasesTheNamedPipe(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	PipeADT pipe = pipeRegistry_lookup(pipeRegistry, PIPE_NAME);
	pipe_addReader(pipe);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_WRITE);
	uint64_t descriptor = result;
	pipe_closeReader(pipe);

	whenTheSyscallIsDispatched(SYS_CLOSE, descriptor, NO_ARGUMENT);

	CuAssertTrue(cuTest, pipeWasReleased(pipeRegistry, pipe));
}

void testCloseSyscallOfAClosedDescriptorReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_CLOSE, FIRST_FREE_DESCRIPTOR, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

void testCloseSyscallOfADescriptorOutsideTheTableReturnsError(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenTheSyscallIsDispatched(SYS_CLOSE, MAX_FILE_DESCRIPTORS, NO_ARGUMENT);

	thenTheResultIsAnError(cuTest);
}

inline void givenAStartedSystem(CuTest *const cuTest) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	pipeRegistry = createPipeRegistryOverFreshMemory(cuTest);
	processManager_init(createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE), createUserMemoryOverFreshMemory(cuTest), pipeRegistry, createSemaphoreRegistryOverFreshMemory(cuTest), TEST_SHELL_STACK_BASE);
	scheduler_init(fakeIdle, SHELL_PID);
	registerPipeSyscalls(pipeRegistry);
}

inline void givenAFullDescriptorTable(void) {
	PipeADT pipe = pipeRegistry_createAnonymous(pipeRegistry);
	while (processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, false) >= 0)
		;
}

inline void givenOnlyOneFreeDescriptor(void) {
	PipeADT pipe = pipeRegistry_createAnonymous(pipeRegistry);
	for (int i = FIRST_FREE_DESCRIPTOR; i < MAX_FILE_DESCRIPTORS - 1; i++)
		processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, false);
}

inline void givenTheRunningProcessIs(Pid pid) {
	while (scheduler_getCurrentPid() != pid)
		scheduler_yield(ANY_RSP);
}

inline void givenAWriterIsAlreadyAttachedTo(const char *name) {
	pipe_addWriter(pipeRegistry_lookup(pipeRegistry, name));
}

inline void givenAReaderIsAlreadyAttachedTo(const char *name) {
	pipe_addReader(pipeRegistry_lookup(pipeRegistry, name));
}

static void theReaderOpensThePipeForReading(void) {
	givenTheRunningProcessIs(pipeSharingReader);
	whenThePipeIsOpened(PIPE_NAME, PIPE_MODE_READ);
	pipeSharingReadDescriptor = result;
}

inline void whenTheSyscallIsDispatched(Syscall number, uint64_t first, uint64_t second) {
	result = syscallDispatcher(number, first, second, 0);
}

inline void whenAPipeIsCreated(void) {
	whenTheSyscallIsDispatched(SYS_PIPE, (uint64_t) descriptors, NO_ARGUMENT);
}

inline void whenThePipeIsOpened(const char *name, uint64_t mode) {
	whenTheSyscallIsDispatched(SYS_PIPE_OPEN, (uint64_t) name, mode);
}

inline Pid aChildOfTheShell(void) {
	givenTheRunningProcessIs(SHELL_PID);
	return createTestProcess(PROCESS_NAME, fakeMain, 0, NULL, false, STDIN, STDOUT);
}

inline PipeADT pipeOf(Pid pid, uint64_t descriptor) {
	return processDescriptors_pipeOf(pid, descriptor);
}

inline void thenTheResultIsAnError(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}
