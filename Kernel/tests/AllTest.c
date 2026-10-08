#include <stdio.h>

#include "BuddyMemoryManagerTest.h"
#include "CuTest.h"
#include "FormatterTest.h"
#include "MemoryManagerTest.h"
#include "ProcessArgumentsTest.h"
#include "ProcessContextTest.h"
#include "ProcessManagerTest.h"
#include "ProcessSyscallsTest.h"
#include "ProcessTableTest.h"
#include "QueueTest.h"
#include "SchedulerTest.h"
#include "SpinlockTest.h"
#include "StringTest.h"
#include "StringUtilsTest.h"
#include "SyscallDispatcherTest.h"

// Para sumar una suite nueva: incluir su header y agregar una linea en addAllSuites.
static void addAllSuites(CuSuite *suite) {
	CuSuiteAddSuite(suite, getMemoryManagerTestSuite());
	CuSuiteAddSuite(suite, getSyscallDispatcherTestSuite());
	CuSuiteAddSuite(suite, getProcessTableTestSuite());
	CuSuiteAddSuite(suite, getSchedulerTestSuite());
	CuSuiteAddSuite(suite, getProcessContextTestSuite());
	CuSuiteAddSuite(suite, getProcessArgumentsTestSuite());
	CuSuiteAddSuite(suite, getProcessManagerTestSuite());
	CuSuiteAddSuite(suite, getProcessSyscallsTestSuite());
	CuSuiteAddSuite(suite, getSpinlockTestSuite());
	CuSuiteAddSuite(suite, getQueueTestSuite());
	CuSuiteAddSuite(suite, getStringTestSuite());
	CuSuiteAddSuite(suite, getStringUtilsTestSuite());
	CuSuiteAddSuite(suite, getFormatterTestSuite());
#ifdef BUDDY_MEMORY_MANAGER
	CuSuiteAddSuite(suite, getBuddyMemoryManagerTestSuite());
#endif
}

static int runAllTests(void) {
	CuString *output = CuStringNew();
	CuSuite *suite = CuSuiteNew();

	addAllSuites(suite);

	CuSuiteRun(suite);

	CuSuiteSummary(suite, output);
	CuSuiteDetails(suite, output);

	printf("%s\n", output->buffer);

	return suite->failCount;
}

int main(void) {
	return runAllTests() == 0 ? 0 : 1;
}
