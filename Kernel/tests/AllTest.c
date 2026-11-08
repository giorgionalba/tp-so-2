#include <stdio.h>

#include "drivers/KeyboardDriverTest.h"
#include "drivers/KeyboardInputTest.h"
#include "drivers/LineInputTest.h"
#include "drivers/ScancodeDecoderTest.h"
#include "drivers/TextCursorTest.h"
#include "interrupts/ExceptionsTest.h"
#include "ipc/PipeRegistryTest.h"
#include "ipc/PipeTest.h"
#include "lib/QueueTest.h"
#include "lib/StringUtilsTest.h"
#include "memory/BuddyMemoryManagerTest.h"
#include "memory/MemoryManagerTest.h"
#include "memory/UserMemoryTest.h"
#include "process/FileDescriptorTableTest.h"
#include "process/JobControlTest.h"
#include "process/ProcessArgumentsTest.h"
#include "process/ProcessContextTest.h"
#include "process/ProcessDescriptorsTest.h"
#include "process/ProcessManagerTest.h"
#include "process/ProcessTableTest.h"
#include "process/SchedulerTest.h"
#include "support/CuTest.h"
#include "sync/SemaphoreTest.h"
#include "sync/SpinlockTest.h"
#include "sync/WaitListTest.h"
#include "sync/WaitQueueTest.h"
#include "syscalls/IoSyscallsTest.h"
#include "syscalls/MemorySyscallsTest.h"
#include "syscalls/PipeSyscallsTest.h"
#include "syscalls/ProcessSyscallsTest.h"
#include "syscalls/SyscallDispatcherTest.h"
#include "syscalls/TimeSyscallsTest.h"
#include "userland/CommandLineTest.h"
#include "userland/FormatterTest.h"
#include "userland/PipeProgramsTest.h"
#include "userland/ProcessProgramsTest.h"
#include "userland/RedTest.h"
#include "userland/StdlibTest.h"
#include "userland/StringTest.h"
#include "userland/UtilityProgramsTest.h"

// Para sumar una suite nueva: incluir su header y agregar una linea en addAllSuites.
static void addAllSuites(CuSuite *suite) {
	CuSuiteAddSuite(suite, getMemoryManagerTestSuite());
	CuSuiteAddSuite(suite, getUserMemoryTestSuite());
	CuSuiteAddSuite(suite, getExceptionsTestSuite());
	CuSuiteAddSuite(suite, getScancodeDecoderTestSuite());
	CuSuiteAddSuite(suite, getKeyboardInputTestSuite());
	CuSuiteAddSuite(suite, getKeyboardDriverTestSuite());
	CuSuiteAddSuite(suite, getLineInputTestSuite());
	CuSuiteAddSuite(suite, getTextCursorTestSuite());
	CuSuiteAddSuite(suite, getSyscallDispatcherTestSuite());
	CuSuiteAddSuite(suite, getMemorySyscallsTestSuite());
	CuSuiteAddSuite(suite, getTimeSyscallsTestSuite());
	CuSuiteAddSuite(suite, getProcessTableTestSuite());
	CuSuiteAddSuite(suite, getFileDescriptorTableTestSuite());
	CuSuiteAddSuite(suite, getSchedulerTestSuite());
	CuSuiteAddSuite(suite, getProcessContextTestSuite());
	CuSuiteAddSuite(suite, getProcessArgumentsTestSuite());
	CuSuiteAddSuite(suite, getProcessManagerTestSuite());
	CuSuiteAddSuite(suite, getJobControlTestSuite());
	CuSuiteAddSuite(suite, getProcessDescriptorsTestSuite());
	CuSuiteAddSuite(suite, getProcessSyscallsTestSuite());
	CuSuiteAddSuite(suite, getIoSyscallsTestSuite());
	CuSuiteAddSuite(suite, getPipeSyscallsTestSuite());
	CuSuiteAddSuite(suite, getSpinlockTestSuite());
	CuSuiteAddSuite(suite, getWaitListTestSuite());
	CuSuiteAddSuite(suite, getWaitQueueTestSuite());
	CuSuiteAddSuite(suite, getSemaphoreTestSuite());
	CuSuiteAddSuite(suite, getPipeTestSuite());
	CuSuiteAddSuite(suite, getPipeRegistryTestSuite());
	CuSuiteAddSuite(suite, getQueueTestSuite());
	CuSuiteAddSuite(suite, getStringTestSuite());
	CuSuiteAddSuite(suite, getStdlibTestSuite());
	CuSuiteAddSuite(suite, getStringUtilsTestSuite());
	CuSuiteAddSuite(suite, getFormatterTestSuite());
	CuSuiteAddSuite(suite, getCommandLineTestSuite());
	CuSuiteAddSuite(suite, getRedTestSuite());
	CuSuiteAddSuite(suite, getUtilityProgramsTestSuite());
	CuSuiteAddSuite(suite, getProcessProgramsTestSuite());
	CuSuiteAddSuite(suite, getPipeProgramsTestSuite());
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
