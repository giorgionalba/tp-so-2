#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "process/processDescriptors.h"
#include "process/ProcessDescriptorsTest.h"
#include "process/processTable.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/DescriptorTestSupport.h"
#include "support/PipeRegistryTestSupport.h"

#define PROCESS_PID 1
#define CHILD_PID 2
#define UNKNOWN_PID 42
#define FIRST_FREE_DESCRIPTOR 3
#define SECOND_FREE_DESCRIPTOR 4
#define OUTSIDE_THE_TABLE MAX_FILE_DESCRIPTORS
#define NOT_CLOSE_ON_SPAWN false
#define CLOSE_ON_SPAWN true

void testDescriptorsOpeningAPipeGivesTheFirstFreeDescriptor(CuTest *const cuTest);
void testDescriptorsOpeningTwoPipesGivesConsecutiveDescriptors(CuTest *const cuTest);
void testDescriptorsOpeningAPipeLeavesItsEndInTheDescriptor(CuTest *const cuTest);
void testDescriptorsOpeningAPipeCanMarkItToCloseOnSpawn(CuTest *const cuTest);
void testDescriptorsOpeningAPipeWithAFullTableFails(CuTest *const cuTest);
void testDescriptorsOpeningAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest);
void testDescriptorsOpeningAPipeForAnUnknownProcessFails(CuTest *const cuTest);
void testDescriptorsOpeningAPipeForATerminatedProcessFails(CuTest *const cuTest);
void testDescriptorsClosingADescriptorClosesItsPipeEnd(CuTest *const cuTest);
void testDescriptorsClosingTheLastEndReleasesThePipe(CuTest *const cuTest);
void testDescriptorsClosingTheKeyboardDescriptorClosesIt(CuTest *const cuTest);
void testDescriptorsClosingAClosedDescriptorFails(CuTest *const cuTest);
void testDescriptorsClosingADescriptorOutsideTheTableFails(CuTest *const cuTest);
void testDescriptorsClosingADescriptorOfAnUnknownProcessFails(CuTest *const cuTest);
void testDescriptorsClosingADescriptorOfATerminatedProcessFails(CuTest *const cuTest);
void testDescriptorsIoTargetOfAnOpenedPipeIsItsEnd(CuTest *const cuTest);
void testDescriptorsIoTargetOfAnUnknownProcessIsClosed(CuTest *const cuTest);
void testDescriptorsPipeOfAnOpenedPipeIsThePipe(CuTest *const cuTest);
void testDescriptorsPipeOfAnUnknownProcessIsNull(CuTest *const cuTest);
void testDescriptorsOperationsKeepTheInterruptStateAsItWas(CuTest *const cuTest);
void testDescriptorsInheritingAPipeKeepsItAliveWhenTheParentClosesIt(CuTest *const cuTest);
void testDescriptorsInheritingTakesTheRequestedDescriptorAsStdout(CuTest *const cuTest);
void testDescriptorsInheritingADescriptorOutsideTheTableFails(CuTest *const cuTest);
void testDescriptorsInheritingAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest);
void testDescriptorsClosingAllReleasesTheOnlyPipeEnds(CuTest *const cuTest);
void testDescriptorsClosingAllClosesTheStandardDescriptors(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessDescriptorsTests[] = {
	testDescriptorsOpeningAPipeGivesTheFirstFreeDescriptor,
	testDescriptorsOpeningTwoPipesGivesConsecutiveDescriptors,
	testDescriptorsOpeningAPipeLeavesItsEndInTheDescriptor,
	testDescriptorsOpeningAPipeCanMarkItToCloseOnSpawn,
	testDescriptorsOpeningAPipeWithAFullTableFails,
	testDescriptorsOpeningAPipeTheRegistryDoesNotKnowFails,
	testDescriptorsOpeningAPipeForAnUnknownProcessFails,
	testDescriptorsOpeningAPipeForATerminatedProcessFails,
	testDescriptorsClosingADescriptorClosesItsPipeEnd,
	testDescriptorsClosingTheLastEndReleasesThePipe,
	testDescriptorsClosingTheKeyboardDescriptorClosesIt,
	testDescriptorsClosingAClosedDescriptorFails,
	testDescriptorsClosingADescriptorOutsideTheTableFails,
	testDescriptorsClosingADescriptorOfAnUnknownProcessFails,
	testDescriptorsClosingADescriptorOfATerminatedProcessFails,
	testDescriptorsIoTargetOfAnOpenedPipeIsItsEnd,
	testDescriptorsIoTargetOfAnUnknownProcessIsClosed,
	testDescriptorsPipeOfAnOpenedPipeIsThePipe,
	testDescriptorsPipeOfAnUnknownProcessIsNull,
	testDescriptorsOperationsKeepTheInterruptStateAsItWas,
	testDescriptorsInheritingAPipeKeepsItAliveWhenTheParentClosesIt,
	testDescriptorsInheritingTakesTheRequestedDescriptorAsStdout,
	testDescriptorsInheritingADescriptorOutsideTheTableFails,
	testDescriptorsInheritingAPipeTheRegistryDoesNotKnowFails,
	testDescriptorsClosingAllReleasesTheOnlyPipeEnds,
	testDescriptorsClosingAllClosesTheStandardDescriptors};
static const size_t TestQuantity = sizeof(ProcessDescriptorsTests) / sizeof(ProcessDescriptorsTests[0]);

static PipeRegistryADT pipeRegistry;
static ProcessControlBlock *process;
static ProcessControlBlock *child;
static PipeADT pipe;

static inline void givenAProcessWithTheStandardDescriptors(CuTest *const cuTest);
static inline void givenAnOpenedPipe(PipeEnd end);
static inline void givenAChildOfTheProcess(void);
static inline void givenTheTableIsFull(void);

static inline bool wasReleased(PipeADT releasedPipe);

CuSuite *getProcessDescriptorsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessDescriptorsTests[i]);

	return suite;
}

void testDescriptorsOpeningAPipeGivesTheFirstFreeDescriptor(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	pipe = pipeRegistry_createAnonymous(pipeRegistry);

	int64_t fd = processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == FIRST_FREE_DESCRIPTOR);
}

void testDescriptorsOpeningTwoPipesGivesConsecutiveDescriptors(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	int64_t fd = processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_WRITE_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == SECOND_FREE_DESCRIPTOR);
}

void testDescriptorsOpeningAPipeLeavesItsEndInTheDescriptor(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_WRITE_END);

	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&process->fileDescriptors, FIRST_FREE_DESCRIPTOR) == IO_PIPE_WRITE_END);
	CuAssertTrue(cuTest, fileDescriptorTable_pipeOf(&process->fileDescriptors, FIRST_FREE_DESCRIPTOR) == pipe);
}

void testDescriptorsOpeningAPipeCanMarkItToCloseOnSpawn(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	pipe = pipeRegistry_createAnonymous(pipeRegistry);

	processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_READ_END, CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, process->fileDescriptors.closeOnSpawn[FIRST_FREE_DESCRIPTOR]);
}

void testDescriptorsOpeningAPipeWithAFullTableFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenTheTableIsFull();
	pipe = pipeRegistry_createAnonymous(pipeRegistry);

	int64_t fd = processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == DESCRIPTORS_ERROR);
}

void testDescriptorsOpeningAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	PipeADT foreignPipe = pipeRegistry_createAnonymous(createPipeRegistryOverFreshMemory(cuTest));

	int64_t fd = processDescriptors_openPipe(PROCESS_PID, foreignPipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == DESCRIPTORS_ERROR);
}

void testDescriptorsOpeningAPipeForAnUnknownProcessFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	pipe = pipeRegistry_createAnonymous(pipeRegistry);

	int64_t fd = processDescriptors_openPipe(UNKNOWN_PID, pipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == DESCRIPTORS_ERROR);
}

void testDescriptorsOpeningAPipeForATerminatedProcessFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	pipe = pipeRegistry_createAnonymous(pipeRegistry);
	process->state = ZOMBIE;

	int64_t fd = processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);

	CuAssertTrue(cuTest, fd == DESCRIPTORS_ERROR);
}

void testDescriptorsClosingADescriptorClosesItsPipeEnd(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	int result = processDescriptors_close(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertIntEquals(cuTest, DESCRIPTORS_SUCCESS, result);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&process->fileDescriptors, FIRST_FREE_DESCRIPTOR) == IO_CLOSED);
}

void testDescriptorsClosingTheLastEndReleasesThePipe(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	processDescriptors_close(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testDescriptorsClosingTheKeyboardDescriptorClosesIt(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	int result = processDescriptors_close(PROCESS_PID, STDIN);

	CuAssertIntEquals(cuTest, DESCRIPTORS_SUCCESS, result);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&process->fileDescriptors, STDIN) == IO_CLOSED);
}

void testDescriptorsClosingAClosedDescriptorFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	int result = processDescriptors_close(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertIntEquals(cuTest, DESCRIPTORS_ERROR, result);
}

void testDescriptorsClosingADescriptorOutsideTheTableFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	int result = processDescriptors_close(PROCESS_PID, OUTSIDE_THE_TABLE);

	CuAssertIntEquals(cuTest, DESCRIPTORS_ERROR, result);
}

void testDescriptorsClosingADescriptorOfAnUnknownProcessFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	int result = processDescriptors_close(UNKNOWN_PID, STDIN);

	CuAssertIntEquals(cuTest, DESCRIPTORS_ERROR, result);
}

void testDescriptorsClosingADescriptorOfATerminatedProcessFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	process->state = ZOMBIE;

	int result = processDescriptors_close(PROCESS_PID, STDIN);

	CuAssertIntEquals(cuTest, DESCRIPTORS_ERROR, result);
}

void testDescriptorsIoTargetOfAnOpenedPipeIsItsEnd(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_WRITE_END);

	IoTarget target = processDescriptors_ioTargetOf(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertTrue(cuTest, target == IO_PIPE_WRITE_END);
}

void testDescriptorsIoTargetOfAnUnknownProcessIsClosed(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	IoTarget target = processDescriptors_ioTargetOf(UNKNOWN_PID, STDIN);

	CuAssertTrue(cuTest, target == IO_CLOSED);
}

void testDescriptorsPipeOfAnOpenedPipeIsThePipe(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(PROCESS_PID, FIRST_FREE_DESCRIPTOR));
}

void testDescriptorsPipeOfAnUnknownProcessIsNull(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(UNKNOWN_PID, STDIN));
}

void testDescriptorsOperationsKeepTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	pipe = pipeRegistry_createAnonymous(pipeRegistry);

	processDescriptors_openPipe(PROCESS_PID, pipe, PIPE_READ_END, NOT_CLOSE_ON_SPAWN);
	processDescriptors_ioTargetOf(PROCESS_PID, STDIN);
	processDescriptors_pipeOf(PROCESS_PID, FIRST_FREE_DESCRIPTOR);
	processDescriptors_close(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testDescriptorsInheritingAPipeKeepsItAliveWhenTheParentClosesIt(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	givenAChildOfTheProcess();
	processDescriptors_close(PROCESS_PID, FIRST_FREE_DESCRIPTOR);

	CuAssertTrue(cuTest, fileDescriptorTable_pipeOf(&child->fileDescriptors, FIRST_FREE_DESCRIPTOR) == pipe);
	CuAssertTrue(cuTest, !wasReleased(pipe));
}

void testDescriptorsInheritingTakesTheRequestedDescriptorAsStdout(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_WRITE_END);
	child = processTable_reserve(CHILD_PID);

	bool inherited = processDescriptors_inherit(child, process, STDIN, FIRST_FREE_DESCRIPTOR);

	CuAssertTrue(cuTest, inherited);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&child->fileDescriptors, STDOUT) == IO_PIPE_WRITE_END);
	CuAssertTrue(cuTest, fileDescriptorTable_pipeOf(&child->fileDescriptors, STDOUT) == pipe);
}

void testDescriptorsInheritingADescriptorOutsideTheTableFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	child = processTable_reserve(CHILD_PID);

	bool inherited = processDescriptors_inherit(child, process, STDIN, OUTSIDE_THE_TABLE);

	CuAssertTrue(cuTest, !inherited);
}

void testDescriptorsInheritingAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	PipeADT foreignPipe = pipeRegistry_createAnonymous(createPipeRegistryOverFreshMemory(cuTest));
	fileDescriptorTable_setPipe(&process->fileDescriptors, FIRST_FREE_DESCRIPTOR, foreignPipe, PIPE_READ_END);
	child = processTable_reserve(CHILD_PID);

	bool inherited = processDescriptors_inherit(child, process, STDIN, STDOUT);

	CuAssertTrue(cuTest, !inherited);
}

void testDescriptorsClosingAllReleasesTheOnlyPipeEnds(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);
	givenAnOpenedPipe(PIPE_READ_END);

	processDescriptors_closeAll(process);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testDescriptorsClosingAllClosesTheStandardDescriptors(CuTest *const cuTest) {
	givenAProcessWithTheStandardDescriptors(cuTest);

	processDescriptors_closeAll(process);

	for (uint64_t fd = 0; fd < MAX_FILE_DESCRIPTORS; fd++)
		CuAssertTrue(cuTest, fileDescriptorTable_targetOf(&process->fileDescriptors, fd) == IO_CLOSED);
}

inline void givenAProcessWithTheStandardDescriptors(CuTest *const cuTest) {
	cpuFakeReset(true);
	pipeRegistry = createPipeRegistryOverFreshMemory(cuTest);
	processDescriptors_init(pipeRegistry);
	processTable_init();
	process = processTable_reserve(PROCESS_PID);
	process->state = READY;
	fileDescriptorTable_init(&process->fileDescriptors);
}

inline void givenAnOpenedPipe(PipeEnd end) {
	pipe = pipeRegistry_createAnonymous(pipeRegistry);
	processDescriptors_openPipe(PROCESS_PID, pipe, end, NOT_CLOSE_ON_SPAWN);
}

inline void givenAChildOfTheProcess(void) {
	child = processTable_reserve(CHILD_PID);
	processDescriptors_inherit(child, process, STDIN, STDOUT);
}

inline void givenTheTableIsFull(void) {
	for (uint64_t fd = FIRST_FREE_DESCRIPTOR; fd < MAX_FILE_DESCRIPTORS; fd++)
		fileDescriptorTable_setPipe(&process->fileDescriptors, fd, NULL, PIPE_READ_END);
}

inline bool wasReleased(PipeADT releasedPipe) {
	return pipeWasReleased(pipeRegistry, releasedPipe);
}
