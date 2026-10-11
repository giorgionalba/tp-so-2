#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process/processManager.h"
#include "process/scheduler.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "drivers/keyboardInput.h"
#include "support/KeyboardFake.h"
#include "support/MemoryManagerTestSupport.h"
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
#define END_OF_FILE 0
#define UNTOUCHED_CHARACTER '-'
#define END_OF_TRANSMISSION_KEY "\x04"
#define LINE_CAPACITY 8
#define TWO_CHARACTERS 2
#define NO_TYPED_INPUT ""

void testShellInTheForegroundReadsWhatIsTyped(CuTest *const cuTest);
void testForegroundChildReadsWhatIsTyped(CuTest *const cuTest);
void testBackgroundChildReadsEndOfFile(CuTest *const cuTest);
void testBackgroundChildDoesNotConsumeTheKeyboard(CuTest *const cuTest);
void testShellReadsEndOfFileWhileAChildHoldsTheForeground(CuTest *const cuTest);
void testReadingFromStdoutReturnsError(CuTest *const cuTest);
void testEndOfTransmissionAloneReadsEndOfFile(CuTest *const cuTest);
void testEndOfTransmissionStopsTheReadAfterWhatWasTyped(CuTest *const cuTest);
void testEndOfTransmissionIsNotCopiedToTheBuffer(CuTest *const cuTest);
void testEndOfTransmissionIsConsumed(CuTest *const cuTest);
void testReadFailsWhenTheReaderCannotWaitForAKey(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test IoSyscallsTests[] = {
	testShellInTheForegroundReadsWhatIsTyped,
	testForegroundChildReadsWhatIsTyped,
	testBackgroundChildReadsEndOfFile,
	testBackgroundChildDoesNotConsumeTheKeyboard,
	testShellReadsEndOfFileWhileAChildHoldsTheForeground,
	testReadingFromStdoutReturnsError,
	testEndOfTransmissionAloneReadsEndOfFile,
	testEndOfTransmissionStopsTheReadAfterWhatWasTyped,
	testEndOfTransmissionIsNotCopiedToTheBuffer,
	testEndOfTransmissionIsConsumed,
	testReadFailsWhenTheReaderCannotWaitForAKey};
static const size_t TestQuantity = sizeof(IoSyscallsTests) / sizeof(IoSyscallsTests[0]);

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

void testShellReadsEndOfFileWhileAChildHoldsTheForeground(CuTest *const cuTest) {
	givenAStartedSystemWithTypedInput(cuTest);
	processManager_create(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, FOREGROUND);

	whenTheRunningProcessReads(STDIN);

	thenItReadEndOfFile(cuTest);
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

inline void givenAStartedSystemWithTypedInput(CuTest *const cuTest) {
	givenAStartedSystemWithInput(cuTest, TYPED_INPUT);
}

inline void givenAStartedSystemWithInput(CuTest *const cuTest, const char *typedInput) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	keyboardFakeReset(typedInput);
	processManager_init(createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE));
	scheduler_init(fakeIdle, SHELL_PID);
	registerIoSyscalls();
	readCharacter = UNTOUCHED_CHARACTER;
	for (int i = 0; i < LINE_CAPACITY; i++)
		readLine[i] = UNTOUCHED_CHARACTER;
}

inline Pid givenAChildRunning(bool foreground) {
	Pid pid = processManager_create(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, foreground);
	while (scheduler_getCurrentPid() != pid)
		scheduler_yield(ANY_RSP);
	return pid;
}

inline void whenTheRunningProcessReads(FileDescriptor fd) {
	result = syscallDispatcher(SYS_READ, fd, (uint64_t) &readCharacter, ONE_CHARACTER, 0, 0);
}

inline void whenTheRunningProcessReadsALine(void) {
	result = syscallDispatcher(SYS_READ, STDIN, (uint64_t) readLine, LINE_CAPACITY, 0, 0);
}

inline void thenItReadTheTypedCharacter(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == ONE_CHARACTER);
	CuAssertTrue(cuTest, readCharacter == TYPED_CHARACTER);
}

inline void thenItReadEndOfFile(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == END_OF_FILE);
	CuAssertTrue(cuTest, readCharacter == UNTOUCHED_CHARACTER);
}
