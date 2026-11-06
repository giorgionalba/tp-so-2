#include <stddef.h>
#include <stdint.h>

#include "programs/pipePrograms.h"
#include "support/CuTest.h"
#include "support/UserlandSyscallsFake.h"
#include "syscallAbi.h"
#include "userland/PipeProgramsTest.h"

#define PROGRAM_SUCCESS 0
#define PROGRAM_FAILURE (-1)
#define NO_ARGUMENTS 0
#define ONE_ARGUMENT 1

void testPreadWithoutArgumentsShowsTheUsage(CuTest *const cuTest);
void testPreadFailsWhenThePipeCannotBeOpened(CuTest *const cuTest);
void testPreadOpensThePipeForReading(CuTest *const cuTest);
void testPreadPrintsWhatItReadsFromThePipe(CuTest *const cuTest);
void testPreadClosesTheDescriptorWhenDone(CuTest *const cuTest);
void testPwriteWithoutArgumentsShowsTheUsage(CuTest *const cuTest);
void testPwriteFailsWhenThePipeCannotBeOpened(CuTest *const cuTest);
void testPwriteOpensThePipeForWriting(CuTest *const cuTest);
void testPwriteWritesStdinToThePipe(CuTest *const cuTest);
void testPwriteClosesTheDescriptorWhenDone(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test PipeProgramsTests[] = {
	testPreadWithoutArgumentsShowsTheUsage,
	testPreadFailsWhenThePipeCannotBeOpened,
	testPreadOpensThePipeForReading,
	testPreadPrintsWhatItReadsFromThePipe,
	testPreadClosesTheDescriptorWhenDone,
	testPwriteWithoutArgumentsShowsTheUsage,
	testPwriteFailsWhenThePipeCannotBeOpened,
	testPwriteOpensThePipeForWriting,
	testPwriteWritesStdinToThePipe,
	testPwriteClosesTheDescriptorWhenDone};
static const size_t TestQuantity = sizeof(PipeProgramsTests) / sizeof(PipeProgramsTests[0]);

static char pipeName[] = "canal";
static int64_t status;

CuSuite *getPipeProgramsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, PipeProgramsTests[i]);

	return suite;
}

void testPreadWithoutArgumentsShowsTheUsage(CuTest *const cuTest) {
	userlandFakeReset();

	status = preadProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "pread: usage: pread <name>\n", userlandFakeStderr());
}

void testPreadFailsWhenThePipeCannotBeOpened(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeMakeOpenPipeFail();
	char *arguments[] = {pipeName};

	status = preadProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "pread: could not open the pipe\n", userlandFakeStderr());
}

void testPreadOpensThePipeForReading(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {pipeName};

	preadProgram(ONE_ARGUMENT, arguments);

	CuAssertStrEquals(cuTest, "canal", userlandFakeLastOpenedPipeName());
	CuAssertTrue(cuTest, userlandFakeLastOpenedPipeMode() == PIPE_MODE_READ);
}

void testPreadPrintsWhatItReadsFromThePipe(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeSetThePipeContent("hola mundo\n");
	char *arguments[] = {pipeName};

	status = preadProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertStrEquals(cuTest, "hola mundo\n", userlandFakeStdout());
}

void testPreadClosesTheDescriptorWhenDone(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {pipeName};

	preadProgram(ONE_ARGUMENT, arguments);

	CuAssertTrue(cuTest, userlandFakeDescriptorWasClosed());
}

void testPwriteWithoutArgumentsShowsTheUsage(CuTest *const cuTest) {
	userlandFakeReset();

	status = pwriteProgram(NO_ARGUMENTS, NULL);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "pwrite: usage: pwrite <name>\n", userlandFakeStderr());
}

void testPwriteFailsWhenThePipeCannotBeOpened(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeMakeOpenPipeFail();
	char *arguments[] = {pipeName};

	status = pwriteProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
	CuAssertStrEquals(cuTest, "pwrite: could not open the pipe\n", userlandFakeStderr());
}

void testPwriteOpensThePipeForWriting(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {pipeName};

	pwriteProgram(ONE_ARGUMENT, arguments);

	CuAssertStrEquals(cuTest, "canal", userlandFakeLastOpenedPipeName());
	CuAssertTrue(cuTest, userlandFakeLastOpenedPipeMode() == PIPE_MODE_WRITE);
}

void testPwriteWritesStdinToThePipe(CuTest *const cuTest) {
	userlandFakeReset();
	userlandFakeSetTheStdin("hola mundo\n");
	char *arguments[] = {pipeName};

	status = pwriteProgram(ONE_ARGUMENT, arguments);

	CuAssertIntEquals(cuTest, PROGRAM_SUCCESS, (int) status);
	CuAssertStrEquals(cuTest, "hola mundo\n", userlandFakeWrittenToThePipe());
}

void testPwriteClosesTheDescriptorWhenDone(CuTest *const cuTest) {
	userlandFakeReset();
	char *arguments[] = {pipeName};

	pwriteProgram(ONE_ARGUMENT, arguments);

	CuAssertTrue(cuTest, userlandFakeDescriptorWasClosed());
}
