#include <stddef.h>
#include <stdint.h>

#include "drivers/time.h"
#include "support/CuTest.h"
#include "syscalls/syscallDispatcher.h"
#include "syscalls/timeSyscalls.h"
#include "syscalls/TimeSyscallsTest.h"

#define THREE_TICKS 3

void testTicksSyscallCountsTheTimerTicks(CuTest *const cuTest);
void testTicksSyscallDoesNotMoveWithoutTimerTicks(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test TimeSyscallsTests[] = {
	testTicksSyscallCountsTheTimerTicks,
	testTicksSyscallDoesNotMoveWithoutTimerTicks};
static const size_t TestQuantity = sizeof(TimeSyscallsTests) / sizeof(TimeSyscallsTests[0]);

static inline void givenRegisteredTimeSyscalls(void);

static inline uint64_t whenTheTicksAreRequested(void);

CuSuite *getTimeSyscallsTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, TimeSyscallsTests[i]);

	return suite;
}

void testTicksSyscallCountsTheTimerTicks(CuTest *const cuTest) {
	givenRegisteredTimeSyscalls();
	uint64_t before = whenTheTicksAreRequested();

	for (int i = 0; i < THREE_TICKS; i++)
		timer_handler();

	CuAssertTrue(cuTest, whenTheTicksAreRequested() == before + THREE_TICKS);
}

void testTicksSyscallDoesNotMoveWithoutTimerTicks(CuTest *const cuTest) {
	givenRegisteredTimeSyscalls();
	uint64_t before = whenTheTicksAreRequested();

	CuAssertTrue(cuTest, whenTheTicksAreRequested() == before);
}

inline void givenRegisteredTimeSyscalls(void) {
	registerTimeSyscalls();
}

inline uint64_t whenTheTicksAreRequested(void) {
	return syscallDispatcher(SYS_TICKS, 0, 0, 0, 0, 0);
}
