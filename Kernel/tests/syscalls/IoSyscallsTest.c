#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "process/processManager.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/DescriptorTestSupport.h"
#include "drivers/keyboardConsole.h"
#include "drivers/keyboardInput.h"
#include "drivers/lineInput.h"
#include "support/KeyboardFake.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/ProcessTestSupport.h"
#include "support/BlockerFake.h"
#include "support/PipeRegistryTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"
#include "support/UserMemoryTestSupport.h"
#include "support/VideoFake.h"
#include "syscalls/IoSyscallsTest.h"
#include "syscalls/ioSyscalls.h"
#include "syscalls/syscallDispatcher.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define ANY_RSP 0x3000
#define PROCESS_NAME "reader"
#define NO_ARGUMENTS 0
#define FOREGROUND true
#define BACKGROUND false
#define TYPED_INPUT "a"
#define TYPED_CHARACTER 'a'
#define ONE_CHARACTER 1
#define PIPED_INPUT "p"
#define PIPED_CHARACTER 'p'
#define END_OF_FILE 0
#define UNTOUCHED_CHARACTER '-'
#define END_OF_TRANSMISSION_KEY "\x04"
#define LINE_CAPACITY 8
#define TWO_CHARACTERS 2
#define NO_TYPED_INPUT ""
#define WRITTEN_TEXT "abc"
#define WRITTEN_TEXT_LENGTH 3
#define NOT_A_DESCRIPTOR 99
#define NOTHING_WRITTEN 0
#define TYPED_LINE "ab\n"
#define TYPED_LINE_LENGTH 3
#define RED 0xFF0000

void testShellInTheForegroundReadsWhatIsTyped(CuTest *const cuTest);
void testForegroundChildReadsWhatIsTyped(CuTest *const cuTest);
void testBackgroundChildReadsEndOfFile(CuTest *const cuTest);
void testBackgroundChildDoesNotConsumeTheKeyboard(CuTest *const cuTest);
void testReadingFromStdoutReturnsError(CuTest *const cuTest);
void testEndOfTransmissionAloneReadsEndOfFile(CuTest *const cuTest);
void testEndOfTransmissionStopsTheReadAfterWhatWasTyped(CuTest *const cuTest);
void testEndOfTransmissionIsNotCopiedToTheBuffer(CuTest *const cuTest);
void testEndOfTransmissionIsConsumed(CuTest *const cuTest);
void testReadFailsWhenTheReaderCannotWaitForAKey(CuTest *const cuTest);
void testWritingToStdoutWritesToTheScreen(CuTest *const cuTest);
void testWritingToStderrWritesToTheScreen(CuTest *const cuTest);
void testWritingToStdinReturnsError(CuTest *const cuTest);
void testReadingFromAClosedDescriptorReturnsError(CuTest *const cuTest);
void testWritingToAClosedDescriptorReturnsError(CuTest *const cuTest);
void testReadingFromADescriptorOutsideTheTableReturnsError(CuTest *const cuTest);
void testWritingToADescriptorOutsideTheTableReturnsError(CuTest *const cuTest);
void testAnyDescriptorPointingToTheKeyboardIsRead(CuTest *const cuTest);
void testAnyDescriptorPointingToTheScreenIsWritten(CuTest *const cuTest);
void testWritingToADescriptorPointingToTheKeyboardWritesNothing(CuTest *const cuTest);
void testAChildWritesThroughItsOwnTable(CuTest *const cuTest);
void testReadingFromAPipeDescriptorReadsWhatWasWritten(CuTest *const cuTest);
void testReadingFromAPipeDescriptorDoesNotConsumeTheKeyboard(CuTest *const cuTest);
void testWritingToAPipeDescriptorStoresTheTextInThePipe(CuTest *const cuTest);
void testWritingToAPipeDescriptorWritesNothingToTheScreen(CuTest *const cuTest);
void testReadingFromAPipeWithoutWritersReadsEndOfFile(CuTest *const cuTest);
void testWritingToAPipeWithoutReadersReturnsError(CuTest *const cuTest);
void testReadingFromTheWriteEndOfAPipeReturnsError(CuTest *const cuTest);
void testWritingToTheReadEndOfAPipeReturnsError(CuTest *const cuTest);
void testABackgroundChildReadsFromAnInheritedPipe(CuTest *const cuTest);
void testAReaderWaitsWhileAnotherProcessKeepsTheWriteEndOpen(CuTest *const cuTest);
void testReadingFromTheKeyboardEchoesWhatIsTyped(CuTest *const cuTest);
void testReadingFromAPipeEchoesNothing(CuTest *const cuTest);
void testWritingToTheScreenUsesTheDefaultColor(CuTest *const cuTest);
void testWritingToTheScreenUsesTheColorOfTheWriter(CuTest *const cuTest);
void testTheColorOfAProcessDoesNotChangeTheColorOfAnother(CuTest *const cuTest);
void testTheEchoUsesTheDefaultColor(CuTest *const cuTest);
void testTheEchoUsesTheColorOfTheReader(CuTest *const cuTest);
void testTheEchoDoesNotUseTheColorOfAnotherProcess(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test IoSyscallsTests[] = {
	testShellInTheForegroundReadsWhatIsTyped,
	testForegroundChildReadsWhatIsTyped,
	testBackgroundChildReadsEndOfFile,
	testBackgroundChildDoesNotConsumeTheKeyboard,
	testReadingFromStdoutReturnsError,
	testEndOfTransmissionAloneReadsEndOfFile,
	testEndOfTransmissionStopsTheReadAfterWhatWasTyped,
	testEndOfTransmissionIsNotCopiedToTheBuffer,
	testEndOfTransmissionIsConsumed,
	testReadFailsWhenTheReaderCannotWaitForAKey,
	testWritingToStdoutWritesToTheScreen,
	testWritingToStderrWritesToTheScreen,
	testWritingToStdinReturnsError,
	testReadingFromAClosedDescriptorReturnsError,
	testWritingToAClosedDescriptorReturnsError,
	testReadingFromADescriptorOutsideTheTableReturnsError,
	testWritingToADescriptorOutsideTheTableReturnsError,
	testAnyDescriptorPointingToTheKeyboardIsRead,
	testAnyDescriptorPointingToTheScreenIsWritten,
	testWritingToADescriptorPointingToTheKeyboardWritesNothing,
	testAChildWritesThroughItsOwnTable,
	testReadingFromAPipeDescriptorReadsWhatWasWritten,
	testReadingFromAPipeDescriptorDoesNotConsumeTheKeyboard,
	testWritingToAPipeDescriptorStoresTheTextInThePipe,
	testWritingToAPipeDescriptorWritesNothingToTheScreen,
	testReadingFromAPipeWithoutWritersReadsEndOfFile,
	testWritingToAPipeWithoutReadersReturnsError,
	testReadingFromTheWriteEndOfAPipeReturnsError,
	testWritingToTheReadEndOfAPipeReturnsError,
	testABackgroundChildReadsFromAnInheritedPipe,
	testAReaderWaitsWhileAnotherProcessKeepsTheWriteEndOpen,
	testReadingFromTheKeyboardEchoesWhatIsTyped,
	testReadingFromAPipeEchoesNothing,
	testWritingToTheScreenUsesTheDefaultColor,
	testWritingToTheScreenUsesTheColorOfTheWriter,
	testTheColorOfAProcessDoesNotChangeTheColorOfAnother,
	testTheEchoUsesTheDefaultColor,
	testTheEchoUsesTheColorOfTheReader,
	testTheEchoDoesNotUseTheColorOfAnotherProcess};
static const size_t TestQuantity = sizeof(IoSyscallsTests) / sizeof(IoSyscallsTests[0]);

static PipeRegistryADT pipeRegistry;
static PipeADT pipe;
static uint64_t result;
static char readCharacter;
static char readLine[LINE_CAPACITY];

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystemWithTypedInput(CuTest *const cuTest);
static inline void givenAStartedSystemWithInput(CuTest *const cuTest, const char *typedInput);
static inline Pid givenAChildRunning(bool foreground);

static inline void whenTheRunningProcessReads(FileDescriptor fd);
static inline void whenTheRunningProcessReadsALine(void);
static inline void whenTheRunningProcessWrites(uint64_t fd);
static inline void whenTheRunningProcessSetsItsColor(uint32_t color);
static inline void givenTheRunningProcessHasDescriptor(uint64_t fd, IoTarget target);
static inline void givenTheRunningProcessHasAPipeOn(uint64_t fd, PipeEnd end);
static inline void givenTheRunningProcessHasBothEndsOfAPipe(void);
static inline void givenThePipeHoldsACharacter(void);
static void someoneWritesACharacterToThePipe(void);

static inline void thenItReadThePipedCharacter(CuTest *const cuTest);

static inline void thenItReadTheTypedCharacter(CuTest *const cuTest);
static inline void thenItReadEndOfFile(CuTest *const cuTest);

CuSuite *getIoSyscallsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, IoSyscallsTests[i]);

	return suite;
}

void testShellInTheForegroundReadsWhatIsTyped(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessReads(STDIN);

	thenItReadTheTypedCharacter(cuTest);
}

void testForegroundChildReadsWhatIsTyped(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenAChildRunning(FOREGROUND);

	whenTheRunningProcessReads(STDIN);

	thenItReadTheTypedCharacter(cuTest);
}

void testBackgroundChildReadsEndOfFile(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessReads(STDIN);

	thenItReadEndOfFile(cuTest);
}

void testBackgroundChildDoesNotConsumeTheKeyboard(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessReads(STDIN);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == TYPED_CHARACTER);
}

void testReadingFromStdoutReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessReads(STDOUT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

void testEndOfTransmissionAloneReadsEndOfFile(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, END_OF_TRANSMISSION_KEY);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, result == END_OF_FILE);
}

void testEndOfTransmissionStopsTheReadAfterWhatWasTyped(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, "ab" END_OF_TRANSMISSION_KEY);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, result == TWO_CHARACTERS);
	CuAssertTrue(cuTest, readLine[0] == 'a' && readLine[1] == 'b');
}

void testEndOfTransmissionIsNotCopiedToTheBuffer(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, END_OF_TRANSMISSION_KEY);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, readLine[0] == UNTOUCHED_CHARACTER);
}

void testEndOfTransmissionIsConsumed(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, END_OF_TRANSMISSION_KEY "a");
	whenTheRunningProcessReadsALine();

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, result > END_OF_FILE);
	CuAssertTrue(cuTest, readLine[0] == 'a');
}

void testReadFailsWhenTheReaderCannotWaitForAKey(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, NO_TYPED_INPUT);
	keyboardFakeExhaustTheMemoryForWaitingReaders();

	whenTheRunningProcessReads(STDIN);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

void testWritingToStdoutWritesToTheScreen(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == WRITTEN_TEXT_LENGTH);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == WRITTEN_TEXT_LENGTH);
}

void testWritingToStderrWritesToTheScreen(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessWrites(STDERR);

	CuAssertTrue(cuTest, result == WRITTEN_TEXT_LENGTH);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == WRITTEN_TEXT_LENGTH);
}

void testWritingToStdinReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessWrites(STDIN);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

void testReadingFromAClosedDescriptorReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasDescriptor(STDIN, IO_CLOSED);

	whenTheRunningProcessReads(STDIN);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == TYPED_CHARACTER);
}

void testWritingToAClosedDescriptorReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasDescriptor(STDOUT, IO_CLOSED);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

void testReadingFromADescriptorOutsideTheTableReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessReads(NOT_A_DESCRIPTOR);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

void testWritingToADescriptorOutsideTheTableReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessWrites(NOT_A_DESCRIPTOR);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

void testAnyDescriptorPointingToTheKeyboardIsRead(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasDescriptor(STDOUT, IO_KEYBOARD);

	whenTheRunningProcessReads(STDOUT);

	thenItReadTheTypedCharacter(cuTest);
}

void testAnyDescriptorPointingToTheScreenIsWritten(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasDescriptor(STDIN, IO_SCREEN);

	whenTheRunningProcessWrites(STDIN);

	CuAssertTrue(cuTest, result == WRITTEN_TEXT_LENGTH);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == WRITTEN_TEXT_LENGTH);
}

void testWritingToADescriptorPointingToTheKeyboardWritesNothing(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasDescriptor(STDOUT, IO_KEYBOARD);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

void testAChildWritesThroughItsOwnTable(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenAChildRunning(FOREGROUND);
	processTable_find(SHELL_PID)->fileDescriptors.targets[STDOUT] = IO_CLOSED;

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == WRITTEN_TEXT_LENGTH);
}

void testReadingFromAPipeDescriptorReadsWhatWasWritten(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();
	givenThePipeHoldsACharacter();

	whenTheRunningProcessReads(STDIN);

	thenItReadThePipedCharacter(cuTest);
}

void testReadingFromAPipeDescriptorDoesNotConsumeTheKeyboard(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();
	givenThePipeHoldsACharacter();

	whenTheRunningProcessReads(STDIN);

	CuAssertTrue(cuTest, keyboardFakeNextCharacter() == TYPED_CHARACTER);
}

void testWritingToAPipeDescriptorStoresTheTextInThePipe(CuTest *const cuTest) {
	char stored[WRITTEN_TEXT_LENGTH];
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == WRITTEN_TEXT_LENGTH);
	CuAssertTrue(cuTest, pipe_read(pipe, stored, WRITTEN_TEXT_LENGTH) == WRITTEN_TEXT_LENGTH);
	CuAssertTrue(cuTest, memcmp(stored, WRITTEN_TEXT, WRITTEN_TEXT_LENGTH) == 0);
}

void testWritingToAPipeDescriptorWritesNothingToTheScreen(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

void testReadingFromAPipeWithoutWritersReadsEndOfFile(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasAPipeOn(STDIN, PIPE_READ_END);

	whenTheRunningProcessReads(STDIN);

	thenItReadEndOfFile(cuTest);
}

void testWritingToAPipeWithoutReadersReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasAPipeOn(STDOUT, PIPE_WRITE_END);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

void testReadingFromTheWriteEndOfAPipeReturnsError(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();
	givenThePipeHoldsACharacter();

	whenTheRunningProcessReads(STDOUT);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, readCharacter == UNTOUCHED_CHARACTER);
}

void testWritingToTheReadEndOfAPipeReturnsError(CuTest *const cuTest) {
	char stored;
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasAPipeOn(STDIN, PIPE_READ_END);

	whenTheRunningProcessWrites(STDIN);

	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
	CuAssertTrue(cuTest, pipe_read(pipe, &stored, sizeof(stored)) == PIPE_END_OF_FILE);
}

void testABackgroundChildReadsFromAnInheritedPipe(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();
	givenThePipeHoldsACharacter();
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessReads(STDIN);

	thenItReadThePipedCharacter(cuTest);
}

void testAReaderWaitsWhileAnotherProcessKeepsTheWriteEndOpen(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasAPipeOn(STDOUT, PIPE_WRITE_END);
	Pid reader = givenAChildRunning(BACKGROUND);
	attachPipeToDescriptor(pipeRegistry, reader, STDIN, pipe, PIPE_READ_END);
	blockerFakeOnBlock(someoneWritesACharacterToThePipe);

	whenTheRunningProcessReads(STDIN);

	CuAssertIntEquals(cuTest, 1, blockerFakeBlockCalls());
	thenItReadThePipedCharacter(cuTest);
}

void testReadingFromTheKeyboardEchoesWhatIsTyped(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_LINE);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, result == TYPED_LINE_LENGTH);
	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == TYPED_LINE_LENGTH);
}

void testReadingFromAPipeEchoesNothing(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	givenTheRunningProcessHasBothEndsOfAPipe();
	givenThePipeHoldsACharacter();

	whenTheRunningProcessReads(STDIN);

	CuAssertTrue(cuTest, videoFakePutCharacterCalls() == NOTHING_WRITTEN);
}

inline void givenTheRunningProcessHasAPipeOn(uint64_t fd, PipeEnd end) {
	pipe = pipeRegistry_createAnonymous(pipeRegistry);
	attachPipeToDescriptor(pipeRegistry, scheduler_getCurrentPid(), fd, pipe, end);
}

inline void givenTheRunningProcessHasBothEndsOfAPipe(void) {
	givenTheRunningProcessHasAPipeOn(STDIN, PIPE_READ_END);
	attachPipeToDescriptor(pipeRegistry, scheduler_getCurrentPid(), STDOUT, pipe, PIPE_WRITE_END);
}

inline void givenThePipeHoldsACharacter(void) {
	someoneWritesACharacterToThePipe();
}

void someoneWritesACharacterToThePipe(void) {
	pipe_write(pipe, PIPED_INPUT, ONE_CHARACTER);
}

inline void thenItReadThePipedCharacter(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == ONE_CHARACTER);
	CuAssertTrue(cuTest, readCharacter == PIPED_CHARACTER);
}

void testWritingToTheScreenUsesTheDefaultColor(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == DEFAULT_FONT_COLOR);
}

void testWritingToTheScreenUsesTheColorOfTheWriter(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	whenTheRunningProcessSetsItsColor(RED);
	CuAssertTrue(cuTest, result == SYSCALL_SUCCESS);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == RED);
}

void testTheColorOfAProcessDoesNotChangeTheColorOfAnother(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	whenTheRunningProcessSetsItsColor(RED);
	givenAChildRunning(BACKGROUND);

	whenTheRunningProcessWrites(STDOUT);

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == DEFAULT_FONT_COLOR);
}

void testTheEchoUsesTheDefaultColor(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_LINE);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == DEFAULT_FONT_COLOR);
}

void testTheEchoUsesTheColorOfTheReader(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_LINE);
	whenTheRunningProcessSetsItsColor(RED);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == RED);
}

void testTheEchoDoesNotUseTheColorOfAnotherProcess(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_LINE);
	whenTheRunningProcessSetsItsColor(RED);
	givenAChildRunning(FOREGROUND);

	whenTheRunningProcessReadsALine();

	CuAssertTrue(cuTest, videoFakeLastCharacterColor() == DEFAULT_FONT_COLOR);
}

inline void givenAStartedSystemWithTypedInput(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_INPUT);
}

inline void givenAStartedSystemWithInput(CuTest *const cuTest, const char *typedInput) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	keyboardFakeReset(typedInput);
	videoFakeReset();
	blockerFakeReset(SHELL_PID);
	pipeRegistry = createPipeRegistryOverFreshMemory(cuTest);
	processManager_init(createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE), createUserMemoryOverFreshMemory(cuTest), pipeRegistry, createSemaphoreRegistryOverFreshMemory(cuTest), TEST_SHELL_STACK_BASE);
	scheduler_init(fakeIdle, SHELL_PID);
	registerIoSyscalls(createLineInput(createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE), keyboardConsole()));
	readCharacter = UNTOUCHED_CHARACTER;
	for (int i = 0; i < LINE_CAPACITY; i++)
		readLine[i] = UNTOUCHED_CHARACTER;
}

inline Pid givenAChildRunning(bool foreground) {
	Pid pid = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, foreground, STDIN, STDOUT);
	while (scheduler_getCurrentPid() != pid)
		scheduler_yield(ANY_RSP);
	return pid;
}

inline void whenTheRunningProcessReads(FileDescriptor fd) {
	result = syscallDispatcher(SYS_READ, fd, (uint64_t) &readCharacter, ONE_CHARACTER);
}

inline void givenTheRunningProcessHasDescriptor(uint64_t fd, IoTarget target) {
	processTable_find(scheduler_getCurrentPid())->fileDescriptors.targets[fd] = target;
}

inline void whenTheRunningProcessWrites(uint64_t fd) {
	result = syscallDispatcher(SYS_WRITE, fd, (uint64_t) WRITTEN_TEXT, WRITTEN_TEXT_LENGTH);
}

inline void whenTheRunningProcessSetsItsColor(uint32_t color) {
	result = syscallDispatcher(SYS_SET_FONT_COLOR, color, 0, 0);
}

inline void whenTheRunningProcessReadsALine(void) {
	result = syscallDispatcher(SYS_READ, STDIN, (uint64_t) readLine, LINE_CAPACITY);
}

inline void thenItReadTheTypedCharacter(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == ONE_CHARACTER);
	CuAssertTrue(cuTest, readCharacter == TYPED_CHARACTER);
}

inline void thenItReadEndOfFile(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == END_OF_FILE);
	CuAssertTrue(cuTest, readCharacter == UNTOUCHED_CHARACTER);
}
