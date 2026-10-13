#include <stddef.h>
#include <string.h>

#include "ipc/PipeRegistryTest.h"
#include "ipc/pipeRegistry.h"
#include "support/BlockerFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/MemoryManagerTestSupport.h"

#define PROCESS 4
#define PIPE_NAME "datos"
#define OTHER_PIPE_NAME "otro"
#define SOME_BYTES "hello"
#define SOME_BYTES_LENGTH (sizeof(SOME_BYTES) - 1)
#define LONGEST_VALID_NAME_LENGTH (PIPE_NAME_CAPACITY - 1)
#define NO_NAME ""

void testOpeningTheSameNameTwiceGivesTheSamePipe(CuTest *const cuTest);
void testOpeningDifferentNamesGivesDifferentPipes(CuTest *const cuTest);
void testWhatOneProcessWritesTheOtherReadsThroughTheSameName(CuTest *const cuTest);
void testOpeningAnEndAddsItToThePipe(CuTest *const cuTest);
void testAnEmptyNameCannotBeOpened(CuTest *const cuTest);
void testANameThatDoesNotFitCannotBeOpened(CuTest *const cuTest);
void testTheLongestValidNameCanBeOpened(CuTest *const cuTest);
void testOpeningFailsWhenTheRegistryIsFull(CuTest *const cuTest);
void testOpeningAnExistingNameWorksWhenTheRegistryIsFull(CuTest *const cuTest);
void testOpeningFailsWhenThereIsNoMemoryForThePipe(CuTest *const cuTest);
void testClosingTheLastEndFreesTheEntry(CuTest *const cuTest);
void testClosingOneOfTwoEndsKeepsThePipe(CuTest *const cuTest);
void testAPipeOpenedAfterBeingFreedStartsEmpty(CuTest *const cuTest);
void testClosingTheLastEndReturnsThePipeMemory(CuTest *const cuTest);
void testClosingAPipeThatIsNotRegisteredChangesNothing(CuTest *const cuTest);
void testClosingAnEndTwiceDoesNotBreakTheRegistry(CuTest *const cuTest);
void testClosingTheLastReaderMakesWritesFail(CuTest *const cuTest);
void testClosingTheLastWriterMakesReadsReturnEndOfFile(CuTest *const cuTest);
void testAnAnonymousPipeStartsWithoutEnds(CuTest *const cuTest);
void testAnonymousPipesAreDifferentFromEachOther(CuTest *const cuTest);
void testAnAnonymousPipeCannotBeOpenedByName(CuTest *const cuTest);
void testAnAnonymousPipeConnectsAWriterWithAReader(CuTest *const cuTest);
void testAnAnonymousPipeIsFreedWhenItsEndsAreClosed(CuTest *const cuTest);
void testCreatingAnAnonymousPipeFailsWhenTheRegistryIsFull(CuTest *const cuTest);
void testCreatingAnAnonymousPipeFailsWhenThereIsNoMemory(CuTest *const cuTest);
void testAttachingAnEndToARegisteredPipeSucceeds(CuTest *const cuTest);
void testAttachingAnEndToAnUnknownPipeFails(CuTest *const cuTest);
void testAttachingToANullPipeFails(CuTest *const cuTest);
void testCreateRegistryFailsWhenMemoryIsExhausted(CuTest *const cuTest);
void testDestroyRegistryReturnsAllItsMemory(CuTest *const cuTest);
void testDestroyNullRegistryChangesNothing(CuTest *const cuTest);
void testLookingUpANameDoesNotOpenAnyEnd(CuTest *const cuTest);
void testLookingUpANameTwiceGivesTheSamePipe(CuTest *const cuTest);
void testReleasingAPipeWithoutEndsFreesItsEntry(CuTest *const cuTest);
void testReleasingAPipeWithAnOpenEndKeepsIt(CuTest *const cuTest);
void testReleasingAPipeTheRegistryDoesNotKnowChangesNothing(CuTest *const cuTest);
void testReleasingNoPipeChangesNothing(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test PipeRegistryTests[] = {
	testOpeningTheSameNameTwiceGivesTheSamePipe,
	testOpeningDifferentNamesGivesDifferentPipes,
	testWhatOneProcessWritesTheOtherReadsThroughTheSameName,
	testOpeningAnEndAddsItToThePipe,
	testAnEmptyNameCannotBeOpened,
	testANameThatDoesNotFitCannotBeOpened,
	testTheLongestValidNameCanBeOpened,
	testOpeningFailsWhenTheRegistryIsFull,
	testOpeningAnExistingNameWorksWhenTheRegistryIsFull,
	testOpeningFailsWhenThereIsNoMemoryForThePipe,
	testClosingTheLastEndFreesTheEntry,
	testClosingOneOfTwoEndsKeepsThePipe,
	testAPipeOpenedAfterBeingFreedStartsEmpty,
	testClosingTheLastEndReturnsThePipeMemory,
	testClosingAPipeThatIsNotRegisteredChangesNothing,
	testClosingAnEndTwiceDoesNotBreakTheRegistry,
	testClosingTheLastReaderMakesWritesFail,
	testClosingTheLastWriterMakesReadsReturnEndOfFile,
	testAnAnonymousPipeStartsWithoutEnds,
	testAnonymousPipesAreDifferentFromEachOther,
	testAnAnonymousPipeCannotBeOpenedByName,
	testAnAnonymousPipeConnectsAWriterWithAReader,
	testAnAnonymousPipeIsFreedWhenItsEndsAreClosed,
	testCreatingAnAnonymousPipeFailsWhenTheRegistryIsFull,
	testCreatingAnAnonymousPipeFailsWhenThereIsNoMemory,
	testAttachingAnEndToARegisteredPipeSucceeds,
	testAttachingAnEndToAnUnknownPipeFails,
	testAttachingToANullPipeFails,
	testCreateRegistryFailsWhenMemoryIsExhausted,
	testDestroyRegistryReturnsAllItsMemory,
	testDestroyNullRegistryChangesNothing,
	testLookingUpANameDoesNotOpenAnyEnd,
	testLookingUpANameTwiceGivesTheSamePipe,
	testReleasingAPipeWithoutEndsFreesItsEntry,
	testReleasingAPipeWithAnOpenEndKeepsIt,
	testReleasingAPipeTheRegistryDoesNotKnowChangesNothing,
	testReleasingNoPipeChangesNothing};
static const size_t TestQuantity = sizeof(PipeRegistryTests) / sizeof(PipeRegistryTests[0]);

static MemoryManagerADT memoryManager;
static PipeRegistryADT registry;
static char readBuffer[SOME_BYTES_LENGTH];

static void givenARegistry(CuTest *const cuTest) {
	cpuFakeReset(true);
	blockerFakeReset(PROCESS);
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	registry = createPipeRegistry(memoryManager, blockerFake());
	CuAssertPtrNotNull(cuTest, registry);
}

static void givenThereIsNoMemory(void) {
	while (allocMemory(memoryManager, 1) != NULL)
		;
}

static PipeADT openEnd(const char *name, PipeEnd end) {
	PipeADT pipe = pipeRegistry_lookup(registry, name);
	pipeRegistry_attach(registry, pipe, end);
	return pipe;
}

static void givenTheRegistryIsFullOfNamedPipes(void) {
	char name[PIPE_NAME_CAPACITY];
	for (int i = 0; i < MAX_PIPES; i++) {
		name[0] = (char) ('a' + i);
		name[1] = '\0';
		openEnd(name, PIPE_WRITE_END);
	}
}

static void givenTheRegistryIsFullOfAnonymousPipes(void) {
	for (int i = 0; i < MAX_PIPES; i++)
		pipeRegistry_createAnonymous(registry);
}

static PipeADT openForWriting(const char *name) {
	return openEnd(name, PIPE_WRITE_END);
}

static PipeADT openForReading(const char *name) {
	return openEnd(name, PIPE_READ_END);
}

CuSuite *getPipeRegistryTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, PipeRegistryTests[i]);

	return suite;
}

void testOpeningTheSameNameTwiceGivesTheSamePipe(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT writing = openForWriting(PIPE_NAME);
	PipeADT reading = openForReading(PIPE_NAME);

	CuAssertPtrNotNull(cuTest, writing);
	CuAssertPtrEquals(cuTest, writing, reading);
}

void testOpeningDifferentNamesGivesDifferentPipes(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT first = openForWriting(PIPE_NAME);
	PipeADT second = openForWriting(OTHER_PIPE_NAME);

	CuAssertTrue(cuTest, first != second);
}

void testWhatOneProcessWritesTheOtherReadsThroughTheSameName(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT writing = openForWriting(PIPE_NAME);
	PipeADT reading = openForReading(PIPE_NAME);
	pipe_write(writing, SOME_BYTES, SOME_BYTES_LENGTH);

	int64_t bytesRead = pipe_read(reading, readBuffer, SOME_BYTES_LENGTH);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
	CuAssertTrue(cuTest, memcmp(readBuffer, SOME_BYTES, SOME_BYTES_LENGTH) == 0);
}

void testOpeningAnEndAddsItToThePipe(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT pipe = openForReading(PIPE_NAME);

	CuAssertTrue(cuTest, !pipe_isUnused(pipe));
}

void testAnEmptyNameCannotBeOpened(CuTest *const cuTest) {
	givenARegistry(cuTest);

	CuAssertPtrEquals(cuTest, NULL, openForWriting(NO_NAME));
}

void testANameThatDoesNotFitCannotBeOpened(CuTest *const cuTest) {
	givenARegistry(cuTest);
	char tooLong[PIPE_NAME_CAPACITY + 1];
	memset(tooLong, 'x', PIPE_NAME_CAPACITY);
	tooLong[PIPE_NAME_CAPACITY] = '\0';

	CuAssertPtrEquals(cuTest, NULL, openForWriting(tooLong));
}

void testTheLongestValidNameCanBeOpened(CuTest *const cuTest) {
	givenARegistry(cuTest);
	char longest[PIPE_NAME_CAPACITY];
	memset(longest, 'x', LONGEST_VALID_NAME_LENGTH);
	longest[LONGEST_VALID_NAME_LENGTH] = '\0';

	PipeADT first = openForWriting(longest);
	PipeADT second = openForReading(longest);

	CuAssertPtrNotNull(cuTest, first);
	CuAssertPtrEquals(cuTest, first, second);
}

void testOpeningFailsWhenTheRegistryIsFull(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenTheRegistryIsFullOfNamedPipes();

	CuAssertPtrEquals(cuTest, NULL, openForWriting(PIPE_NAME));
}

void testOpeningAnExistingNameWorksWhenTheRegistryIsFull(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenTheRegistryIsFullOfNamedPipes();

	CuAssertPtrNotNull(cuTest, openForReading("a"));
}

void testOpeningFailsWhenThereIsNoMemoryForThePipe(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenThereIsNoMemory();

	CuAssertPtrEquals(cuTest, NULL, openForWriting(PIPE_NAME));
}

void testClosingTheLastEndFreesTheEntry(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenTheRegistryIsFullOfNamedPipes();
	PipeADT pipe = openForReading("a");
	pipeRegistry_close(registry, pipe, PIPE_READ_END);
	pipeRegistry_close(registry, pipe, PIPE_WRITE_END);

	CuAssertPtrNotNull(cuTest, openForWriting(PIPE_NAME));
}

void testClosingOneOfTwoEndsKeepsThePipe(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT writing = openForWriting(PIPE_NAME);
	openForReading(PIPE_NAME);
	pipeRegistry_close(registry, writing, PIPE_WRITE_END);

	CuAssertPtrEquals(cuTest, writing, openForReading(PIPE_NAME));
}

void testAPipeOpenedAfterBeingFreedStartsEmpty(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT writing = openForWriting(PIPE_NAME);
	PipeADT reading = openForReading(PIPE_NAME);
	pipe_write(writing, SOME_BYTES, SOME_BYTES_LENGTH);
	pipeRegistry_close(registry, reading, PIPE_READ_END);
	pipeRegistry_close(registry, writing, PIPE_WRITE_END);

	PipeADT reopenedForReading = openForReading(PIPE_NAME);
	PipeADT reopenedForWriting = openForWriting(PIPE_NAME);
	pipeRegistry_close(registry, reopenedForWriting, PIPE_WRITE_END);
	int64_t bytesRead = pipe_read(reopenedForReading, readBuffer, SOME_BYTES_LENGTH);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesRead);
}

void testClosingTheLastEndReturnsThePipeMemory(CuTest *const cuTest) {
	givenARegistry(cuTest);
	size_t freeBefore = getMemoryInfo(memoryManager).free;
	PipeADT pipe = openForWriting(PIPE_NAME);

	pipeRegistry_close(registry, pipe, PIPE_WRITE_END);

	CuAssertIntEquals(cuTest, freeBefore, getMemoryInfo(memoryManager).free);
}

void testClosingAPipeThatIsNotRegisteredChangesNothing(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT foreign = createPipe(memoryManager, blockerFake());
	pipe_addWriter(foreign);

	pipeRegistry_close(registry, foreign, PIPE_WRITE_END);

	CuAssertTrue(cuTest, !pipe_isUnused(foreign));
}

void testClosingAnEndTwiceDoesNotBreakTheRegistry(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT pipe = openForWriting(PIPE_NAME);
	pipeRegistry_close(registry, pipe, PIPE_WRITE_END);
	pipeRegistry_close(registry, pipe, PIPE_WRITE_END);

	CuAssertPtrNotNull(cuTest, openForWriting(PIPE_NAME));
}

void testClosingTheLastReaderMakesWritesFail(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT writing = openForWriting(PIPE_NAME);
	PipeADT reading = openForReading(PIPE_NAME);
	pipeRegistry_close(registry, reading, PIPE_READ_END);

	int64_t written = pipe_write(writing, SOME_BYTES, SOME_BYTES_LENGTH);

	CuAssertIntEquals(cuTest, PIPE_ERROR, written);
}

void testClosingTheLastWriterMakesReadsReturnEndOfFile(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT writing = openForWriting(PIPE_NAME);
	PipeADT reading = openForReading(PIPE_NAME);
	pipeRegistry_close(registry, writing, PIPE_WRITE_END);

	int64_t bytesRead = pipe_read(reading, readBuffer, SOME_BYTES_LENGTH);

	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, bytesRead);
}

void testAnAnonymousPipeStartsWithoutEnds(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT pipe = pipeRegistry_createAnonymous(registry);

	CuAssertPtrNotNull(cuTest, pipe);
	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testAnonymousPipesAreDifferentFromEachOther(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT first = pipeRegistry_createAnonymous(registry);
	PipeADT second = pipeRegistry_createAnonymous(registry);

	CuAssertTrue(cuTest, first != second);
}

void testAnAnonymousPipeCannotBeOpenedByName(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT anonymous = pipeRegistry_createAnonymous(registry);

	PipeADT named = openForReading(PIPE_NAME);

	CuAssertTrue(cuTest, named != anonymous);
}

void testAnAnonymousPipeConnectsAWriterWithAReader(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT pipe = pipeRegistry_createAnonymous(registry);
	pipeRegistry_attach(registry, pipe, PIPE_WRITE_END);
	pipeRegistry_attach(registry, pipe, PIPE_READ_END);
	pipe_write(pipe, SOME_BYTES, SOME_BYTES_LENGTH);

	int64_t bytesRead = pipe_read(pipe, readBuffer, SOME_BYTES_LENGTH);

	CuAssertIntEquals(cuTest, SOME_BYTES_LENGTH, bytesRead);
	CuAssertTrue(cuTest, memcmp(readBuffer, SOME_BYTES, SOME_BYTES_LENGTH) == 0);
}

void testAnAnonymousPipeIsFreedWhenItsEndsAreClosed(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT first = pipeRegistry_createAnonymous(registry);
	for (int i = 1; i < MAX_PIPES; i++)
		pipeRegistry_createAnonymous(registry);
	pipeRegistry_attach(registry, first, PIPE_WRITE_END);
	pipeRegistry_close(registry, first, PIPE_WRITE_END);

	CuAssertPtrNotNull(cuTest, pipeRegistry_createAnonymous(registry));
}

void testCreatingAnAnonymousPipeFailsWhenTheRegistryIsFull(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenTheRegistryIsFullOfAnonymousPipes();

	CuAssertPtrEquals(cuTest, NULL, pipeRegistry_createAnonymous(registry));
}

void testCreatingAnAnonymousPipeFailsWhenThereIsNoMemory(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenThereIsNoMemory();

	CuAssertPtrEquals(cuTest, NULL, pipeRegistry_createAnonymous(registry));
}

void testAttachingAnEndToARegisteredPipeSucceeds(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT pipe = pipeRegistry_createAnonymous(registry);

	CuAssertTrue(cuTest, pipeRegistry_attach(registry, pipe, PIPE_READ_END));
	CuAssertTrue(cuTest, !pipe_isUnused(pipe));
}

void testAttachingAnEndToAnUnknownPipeFails(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT foreign = createPipe(memoryManager, blockerFake());

	CuAssertTrue(cuTest, !pipeRegistry_attach(registry, foreign, PIPE_READ_END));
	CuAssertTrue(cuTest, pipe_isUnused(foreign));
}

void testAttachingToANullPipeFails(CuTest *const cuTest) {
	givenARegistry(cuTest);

	CuAssertTrue(cuTest, !pipeRegistry_attach(registry, NULL, PIPE_READ_END));
}

void testCreateRegistryFailsWhenMemoryIsExhausted(CuTest *const cuTest) {
	givenARegistry(cuTest);
	givenThereIsNoMemory();

	CuAssertPtrEquals(cuTest, NULL, createPipeRegistry(memoryManager, blockerFake()));
}

void testDestroyRegistryReturnsAllItsMemory(CuTest *const cuTest) {
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, MANAGED_MEMORY_SIZE);
	blockerFakeReset(PROCESS);
	size_t freeBefore = getMemoryInfo(memoryManager).free;
	PipeRegistryADT created = createPipeRegistry(memoryManager, blockerFake());
	registry = created;
	openForWriting(PIPE_NAME);
	pipeRegistry_createAnonymous(created);

	destroyPipeRegistry(created);

	CuAssertIntEquals(cuTest, freeBefore, getMemoryInfo(memoryManager).free);
}

void testDestroyNullRegistryChangesNothing(CuTest *const cuTest) {
	destroyPipeRegistry(NULL);

	CuAssertTrue(cuTest, true);
}

void testLookingUpANameDoesNotOpenAnyEnd(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT pipe = pipeRegistry_lookup(registry, PIPE_NAME);

	CuAssertPtrNotNull(cuTest, pipe);
	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testLookingUpANameTwiceGivesTheSamePipe(CuTest *const cuTest) {
	givenARegistry(cuTest);

	PipeADT first = pipeRegistry_lookup(registry, PIPE_NAME);
	PipeADT second = pipeRegistry_lookup(registry, PIPE_NAME);

	CuAssertPtrEquals(cuTest, first, second);
}

void testReleasingAPipeWithoutEndsFreesItsEntry(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT pipe = pipeRegistry_lookup(registry, PIPE_NAME);

	pipeRegistry_releaseIfUnused(registry, pipe);

	CuAssertTrue(cuTest, !pipeRegistry_attach(registry, pipe, PIPE_READ_END));
}

void testReleasingAPipeWithAnOpenEndKeepsIt(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT pipe = openForWriting(PIPE_NAME);

	pipeRegistry_releaseIfUnused(registry, pipe);

	CuAssertTrue(cuTest, pipeRegistry_attach(registry, pipe, PIPE_READ_END));
}

void testReleasingAPipeTheRegistryDoesNotKnowChangesNothing(CuTest *const cuTest) {
	givenARegistry(cuTest);
	PipeADT foreign = createPipe(memoryManager, blockerFake());

	pipeRegistry_releaseIfUnused(registry, foreign);

	CuAssertTrue(cuTest, pipe_isUnused(foreign));
}

void testReleasingNoPipeChangesNothing(CuTest *const cuTest) {
	givenARegistry(cuTest);

	pipeRegistry_releaseIfUnused(registry, NULL);

	CuAssertPtrNotNull(cuTest, openForWriting(PIPE_NAME));
}
