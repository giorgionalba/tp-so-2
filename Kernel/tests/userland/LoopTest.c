#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "programs/loop.h"
#include "programs/programStatus.h"
#include "support/CuTest.h"
#include "support/UserlandSyscallsFake.h"
#include "userland/LoopTest.h"

#define LOOP_PID 7
#define GREETING "Hola, soy el proceso 7\n"
#define TWO_GREETINGS GREETING GREETING

void testLoopEndsWithAFailureWhenItCannotWriteTheFirstGreeting(CuTest *const cuTest);
void testLoopKeepsGreetingWithItsPidUntilAWriteFails(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test LoopTests[] = {
	testLoopEndsWithAFailureWhenItCannotWriteTheFirstGreeting,
	testLoopKeepsGreetingWithItsPidUntilAWriteFails};
static const size_t TestQuantity = sizeof(LoopTests) / sizeof(LoopTests[0]);

static int64_t status;

static inline void givenALoopProcess(void);

static inline void givenTheOutputAcceptsNoWrites(void);

static inline void givenTheOutputFailsAfter(const char *accepted);

static inline void whenLoopRuns(void);

static inline void thenLoopFinishedWithAFailure(CuTest *const cuTest);

static inline void thenTheOutputIs(CuTest *const cuTest, const char *expected);

CuSuite *getLoopTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, LoopTests[i]);

	return suite;
}

void testLoopEndsWithAFailureWhenItCannotWriteTheFirstGreeting(CuTest *const cuTest) {
	givenALoopProcess();
	givenTheOutputAcceptsNoWrites();

	whenLoopRuns();

	thenLoopFinishedWithAFailure(cuTest);
	thenTheOutputIs(cuTest, "");
}

void testLoopKeepsGreetingWithItsPidUntilAWriteFails(CuTest *const cuTest) {
	givenALoopProcess();
	givenTheOutputFailsAfter(TWO_GREETINGS);

	whenLoopRuns();

	thenLoopFinishedWithAFailure(cuTest);
	thenTheOutputIs(cuTest, TWO_GREETINGS);
}

inline void givenALoopProcess(void) {
	userlandFakeReset();
	userlandFakeSetThePid(LOOP_PID);
}

inline void givenTheOutputAcceptsNoWrites(void) {
	userlandFakeMakeStdoutFail();
}

inline void givenTheOutputFailsAfter(const char *accepted) {
	userlandFakeMakeStdoutFailOnceItHoldsBytes(strlen(accepted));
}

inline void whenLoopRuns(void) {
	status = loop(0, NULL);
}

inline void thenLoopFinishedWithAFailure(CuTest *const cuTest) {
	CuAssertIntEquals(cuTest, PROGRAM_FAILURE, (int) status);
}

inline void thenTheOutputIs(CuTest *const cuTest, const char *expected) {
	CuAssertStrEquals(cuTest, expected, userlandFakeStdout());
}
