#include <stddef.h>
#include <stdint.h>

#include "support/CuTest.h"
#include "syscalls/syscallDispatcher.h"
#include "syscalls/SyscallDispatcherTest.h"

#define ANSWER 42
#define OTHER_ANSWER 7

void testRegisteredSyscallIsDispatched(CuTest *const cuTest);
void testHandlerReceivesTheArguments(CuTest *const cuTest);
void testUnregisteredSyscallReturnsError(CuTest *const cuTest);
void testNumberOutOfRangeReturnsError(CuTest *const cuTest);
void testRegisteringAnInvalidNumberFails(CuTest *const cuTest);
void testRegisteringNullRemovesTheHandler(CuTest *const cuTest);
void testRegisteringAgainReplacesTheHandler(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const size_t TestQuantity = 7;
static const Test SyscallDispatcherTests[] = {
	testRegisteredSyscallIsDispatched,
	testHandlerReceivesTheArguments,
	testUnregisteredSyscallReturnsError,
	testNumberOutOfRangeReturnsError,
	testRegisteringAnInvalidNumberFails,
	testRegisteringNullRemovesTheHandler,
	testRegisteringAgainReplacesTheHandler};

static uint64_t answerHandler(const SyscallArgs *args);
static uint64_t otherAnswerHandler(const SyscallArgs *args);
static uint64_t recordingHandler(const SyscallArgs *args);

static inline void givenNoSyscallsRegistered(void);
static inline void givenAHandlerRegistered(Syscall number, SyscallHandler handler);

static inline void whenSyscallIsDispatched(uint64_t number);
static inline void whenSyscallIsDispatchedWithArguments(uint64_t number);

static inline void thenTheResultIs(CuTest *const cuTest, uint64_t expected);
static inline void thenTheResultIsAnError(CuTest *const cuTest);
static inline void thenTheHandlerReceivedTheArguments(CuTest *const cuTest);

static uint64_t result;
static SyscallArgs receivedArgs;

CuSuite *getSyscallDispatcherTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, SyscallDispatcherTests[i]);

	return suite;
}

void testRegisteredSyscallIsDispatched(CuTest *const cuTest) {
	givenNoSyscallsRegistered();
	givenAHandlerRegistered(SYS_WRITE, answerHandler);

	whenSyscallIsDispatched(SYS_WRITE);

	thenTheResultIs(cuTest, ANSWER);
}

void testHandlerReceivesTheArguments(CuTest *const cuTest) {
	givenNoSyscallsRegistered();
	givenAHandlerRegistered(SYS_READ, recordingHandler);

	whenSyscallIsDispatchedWithArguments(SYS_READ);

	thenTheHandlerReceivedTheArguments(cuTest);
}

void testUnregisteredSyscallReturnsError(CuTest *const cuTest) {
	givenNoSyscallsRegistered();

	whenSyscallIsDispatched(SYS_CLEAR);

	thenTheResultIsAnError(cuTest);
}

void testNumberOutOfRangeReturnsError(CuTest *const cuTest) {
	givenNoSyscallsRegistered();

	whenSyscallIsDispatched(SYS_COUNT);
	thenTheResultIsAnError(cuTest);

	whenSyscallIsDispatched(UINT64_MAX);
	thenTheResultIsAnError(cuTest);
}

void testRegisteringAnInvalidNumberFails(CuTest *const cuTest) {
	givenNoSyscallsRegistered();

	int registered = registerSyscall(SYS_COUNT, answerHandler);

	CuAssertIntEquals(cuTest, -1, registered);
}

void testRegisteringNullRemovesTheHandler(CuTest *const cuTest) {
	givenNoSyscallsRegistered();
	givenAHandlerRegistered(SYS_TICKS, answerHandler);
	givenAHandlerRegistered(SYS_TICKS, NULL);

	whenSyscallIsDispatched(SYS_TICKS);

	thenTheResultIsAnError(cuTest);
}

void testRegisteringAgainReplacesTheHandler(CuTest *const cuTest) {
	givenNoSyscallsRegistered();
	givenAHandlerRegistered(SYS_TICKS, answerHandler);
	givenAHandlerRegistered(SYS_TICKS, otherAnswerHandler);

	whenSyscallIsDispatched(SYS_TICKS);

	thenTheResultIs(cuTest, OTHER_ANSWER);
}

uint64_t answerHandler(const SyscallArgs *args) {
	return ANSWER;
}

uint64_t otherAnswerHandler(const SyscallArgs *args) {
	return OTHER_ANSWER;
}

uint64_t recordingHandler(const SyscallArgs *args) {
	receivedArgs = *args;
	return 0;
}

inline void givenNoSyscallsRegistered(void) {
	for (int number = 0; number < SYS_COUNT; number++)
		registerSyscall((Syscall) number, NULL);
}

inline void givenAHandlerRegistered(Syscall number, SyscallHandler handler) {
	registerSyscall(number, handler);
}

inline void whenSyscallIsDispatched(uint64_t number) {
	result = syscallDispatcher(number, 0, 0, 0, 0, 0);
}

inline void whenSyscallIsDispatchedWithArguments(uint64_t number) {
	result = syscallDispatcher(number, 1, 2, 3, 4, 5);
}

inline void thenTheResultIs(CuTest *const cuTest, uint64_t expected) {
	CuAssertTrue(cuTest, result == expected);
}

inline void thenTheResultIsAnError(CuTest *const cuTest) {
	CuAssertTrue(cuTest, result == SYSCALL_ERROR);
}

inline void thenTheHandlerReceivedTheArguments(CuTest *const cuTest) {
	CuAssertTrue(cuTest, receivedArgs.first == 1);
	CuAssertTrue(cuTest, receivedArgs.second == 2);
	CuAssertTrue(cuTest, receivedArgs.third == 3);
	CuAssertTrue(cuTest, receivedArgs.fourth == 4);
	CuAssertTrue(cuTest, receivedArgs.fifth == 5);
}
