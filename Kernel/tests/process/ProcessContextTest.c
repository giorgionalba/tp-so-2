#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "process/processContext.h"
#include "process/ProcessContextTest.h"
#include "support/CuTest.h"

#define STACK_SIZE 4096
#define STACK_ALIGNMENT 16
#define SAVED_REGISTERS 20
#define REGISTER_SIZE sizeof(uint64_t)
#define RETURN_ADDRESS_SIZE sizeof(uint64_t)
#define ALIGNMENT_AFTER_A_CALL 8
#define RFLAGS_INTERRUPT_FLAG 0x200
#define UNTOUCHED_BYTE 0xAB

#define ENTRY_POINT 0x400000
#define FIRST_ARGUMENT 0x11
#define SECOND_ARGUMENT 0x22
#define THIRD_ARGUMENT 0x33

void testContextHoldsTwentyRegisters(CuTest *const cuTest);
void testContextMatchesThePopStateAndIretqOrder(CuTest *const cuTest);
void testContextEndsAtTheTopOfTheStack(CuTest *const cuTest);
void testNothingBelowTheContextIsWritten(CuTest *const cuTest);
void testInitialRspLeavesRoomForAReturnAddress(CuTest *const cuTest);
void testInitialRspIsAlignedAsAfterACall(CuTest *const cuTest);
void testReturnAddressSlotIsZero(CuTest *const cuTest);
void testArgumentsGoInTheSystemVRegisters(CuTest *const cuTest);
void testExecutionStartsAtTheEntryPoint(CuTest *const cuTest);
void testProcessRunsInKernelSegments(CuTest *const cuTest);
void testProcessStartsWithInterruptsEnabled(CuTest *const cuTest);
void testOtherRegistersStartAtZero(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessContextTests[] = {
	testContextHoldsTwentyRegisters,
	testContextMatchesThePopStateAndIretqOrder,
	testContextEndsAtTheTopOfTheStack,
	testNothingBelowTheContextIsWritten,
	testInitialRspLeavesRoomForAReturnAddress,
	testInitialRspIsAlignedAsAfterACall,
	testReturnAddressSlotIsZero,
	testArgumentsGoInTheSystemVRegisters,
	testExecutionStartsAtTheEntryPoint,
	testProcessRunsInKernelSegments,
	testProcessStartsWithInterruptsEnabled,
	testOtherRegistersStartAtZero};
static const size_t TestQuantity = sizeof(ProcessContextTests) / sizeof(ProcessContextTests[0]);

static const size_t PopStateAndIretqOrder[SAVED_REGISTERS] = {
	offsetof(ProcessContext, r15),
	offsetof(ProcessContext, r14),
	offsetof(ProcessContext, r13),
	offsetof(ProcessContext, r12),
	offsetof(ProcessContext, r11),
	offsetof(ProcessContext, r10),
	offsetof(ProcessContext, r9),
	offsetof(ProcessContext, r8),
	offsetof(ProcessContext, rsi),
	offsetof(ProcessContext, rdi),
	offsetof(ProcessContext, rbp),
	offsetof(ProcessContext, rdx),
	offsetof(ProcessContext, rcx),
	offsetof(ProcessContext, rbx),
	offsetof(ProcessContext, rax),
	offsetof(ProcessContext, rip),
	offsetof(ProcessContext, cs),
	offsetof(ProcessContext, rflags),
	offsetof(ProcessContext, rsp),
	offsetof(ProcessContext, ss)};

static uint8_t stack[STACK_SIZE] __attribute__((aligned(STACK_ALIGNMENT)));
static ProcessContext *context;

static inline void givenAnUntouchedStack(void);

static inline void whenTheInitialContextIsBuilt(void);

static inline uint64_t stackTop(void);

CuSuite *getProcessContextTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessContextTests[i]);

	return suite;
}

void testContextHoldsTwentyRegisters(CuTest *const cuTest) {
	CuAssertTrue(cuTest, sizeof(ProcessContext) == SAVED_REGISTERS * REGISTER_SIZE);
}

void testContextMatchesThePopStateAndIretqOrder(CuTest *const cuTest) {
	for (size_t i = 0; i < SAVED_REGISTERS; i++)
		CuAssertTrue(cuTest, PopStateAndIretqOrder[i] == i * REGISTER_SIZE);
}

void testContextEndsAtTheTopOfTheStack(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, (uint64_t) context == stackTop() - sizeof(ProcessContext));
}

void testNothingBelowTheContextIsWritten(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	for (uint8_t *byte = stack; byte < (uint8_t *) context; byte++)
		CuAssertIntEquals(cuTest, UNTOUCHED_BYTE, *byte);
}

void testInitialRspLeavesRoomForAReturnAddress(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, context->rsp == stackTop() - RETURN_ADDRESS_SIZE);
}

void testInitialRspIsAlignedAsAfterACall(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, context->rsp % STACK_ALIGNMENT == ALIGNMENT_AFTER_A_CALL);
}

void testReturnAddressSlotIsZero(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, *(uint64_t *) context->rsp == 0);
}

void testArgumentsGoInTheSystemVRegisters(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, context->rdi == FIRST_ARGUMENT);
	CuAssertTrue(cuTest, context->rsi == SECOND_ARGUMENT);
	CuAssertTrue(cuTest, context->rdx == THIRD_ARGUMENT);
}

void testExecutionStartsAtTheEntryPoint(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, context->rip == ENTRY_POINT);
}

void testProcessRunsInKernelSegments(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, context->cs == KERNEL_CODE_SELECTOR);
	CuAssertTrue(cuTest, context->ss == KERNEL_STACK_SELECTOR);
}

void testProcessStartsWithInterruptsEnabled(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	CuAssertTrue(cuTest, (context->rflags & RFLAGS_INTERRUPT_FLAG) != 0);
}

void testOtherRegistersStartAtZero(CuTest *const cuTest) {
	givenAnUntouchedStack();

	whenTheInitialContextIsBuilt();

	uint64_t untouchedRegisters[] = {
		context->r15, context->r14, context->r13, context->r12,
		context->r11, context->r10, context->r9, context->r8,
		context->rbp, context->rcx, context->rbx, context->rax};
	for (size_t i = 0; i < sizeof(untouchedRegisters) / sizeof(untouchedRegisters[0]); i++)
		CuAssertTrue(cuTest, untouchedRegisters[i] == 0);
}

inline void givenAnUntouchedStack(void) {
	memset(stack, UNTOUCHED_BYTE, STACK_SIZE);
}

inline void whenTheInitialContextIsBuilt(void) {
	EntryCall call = {ENTRY_POINT, FIRST_ARGUMENT, SECOND_ARGUMENT, THIRD_ARGUMENT};
	context = (ProcessContext *) buildInitialContext(stack, STACK_SIZE, &call);
}

inline uint64_t stackTop(void) {
	return (uint64_t) stack + STACK_SIZE;
}
