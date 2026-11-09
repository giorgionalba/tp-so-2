#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "process/processContext.h"
#include "process/processDescriptors.h"
#include "process/processManager.h"
#include "process/ProcessManagerTest.h"
#include "process/processTable.h"
#include "process/scheduler.h"
#include "support/ContextSwitchFake.h"
#include "support/CpuFake.h"
#include "support/CuTest.h"
#include "support/DescriptorTestSupport.h"
#include "support/BlockerFake.h"
#include "support/MemoryManagerTestSupport.h"
#include "support/ProcessTestSupport.h"
#include "support/PipeRegistryTestSupport.h"
#include "support/SemaphoreRegistryTestSupport.h"
#include "support/UserMemoryTestSupport.h"

#define PROCESS_MEMORY_SIZE 0x40000
#define MEMORY_SMALLER_THAN_A_STACK 0x1000
#define SHELL_RSP 0x1000
#define SHELL_NAME "sh"
#define NAME_LONGER_THAN_THE_CAPACITY "a_process_name_that_is_much_longer_than_the_capacity"
#define FIRST_CREATED_PID 1
#define SECOND_CREATED_PID 2
#define THIRD_CREATED_PID 3
#define UNKNOWN_PID 42
#define ANY_RSP 0x3000
#define WAIT_SUCCESS 0
#define WAIT_ERROR -1
#define CONTROL_SUCCESS 0
#define CONTROL_ERROR -1
#define KILLED_EXIT_CODE -1
#define SWITCHES_TO_WAIT_ONCE 2
#define SWITCHES_TO_WAIT_TWICE 3
#define MORE_PROCESSES_THAN_SLOTS (2 * MAX_PROCESSES)
#define FILLER_PID_BASE 1000
#define STACK_ALIGNMENT 16
#define ALIGNMENT_AFTER_A_CALL 8
#define EXIT_CODE 7
#define PROCESS_NAME "worker"
#define FIRST_ARGUMENT "endless_loop"
#define SECOND_ARGUMENT "42"
#define NO_ARGUMENTS 0
#define ONE_ARGUMENT 1
#define TWO_ARGUMENTS 2
#define LISTING_CAPACITY 4
#define ONE_PROCESS 1
#define NO_PROCESSES 0
#define FIRST_FREE_DESCRIPTOR 3
#define SECOND_FREE_DESCRIPTOR 4
#define MARKED true
#define NOT_MARKED false
#define WRITTEN_TEXT "hola"
#define WRITTEN_TEXT_CAPACITY 16
#define FOREGROUND true
#define BACKGROUND false
#define USER_BLOCK_SIZE 100
#define RED 0xFF0000

void testFirstCreatedProcessGetsPidOne(CuTest *const cuTest);
void testCreatedProcessesGetConsecutivePids(CuTest *const cuTest);
void testFailedCreationDoesNotConsumeAPid(CuTest *const cuTest);
void testCreatedProcessRunsOnTheNextTick(CuTest *const cuTest);
void testCreatedProcessReceivesItsMainAndArguments(CuTest *const cuTest);
void testCreatedProcessStartsAtTheRequestedEntry(CuTest *const cuTest);
void testCreatedProcessStackFollowsTheAbi(CuTest *const cuTest);
void testCreationWithoutNameFails(CuTest *const cuTest);
void testCreationWithoutMainFails(CuTest *const cuTest);
void testCreationWithoutEntryFails(CuTest *const cuTest);
void testCreationWithMissingArgvFails(CuTest *const cuTest);
void testCreationWithoutMemoryFails(CuTest *const cuTest);
void testCreationWhenTheTableIsFullFails(CuTest *const cuTest);
void testFailedCreationLeavesTheSlotFree(CuTest *const cuTest);
void testShellIsRegisteredAsTheRunningProcess(CuTest *const cuTest);
void testCreatedProcessKeepsItsNameAndParent(CuTest *const cuTest);
void testLongNameIsTruncated(CuTest *const cuTest);
void testExitKeepsTheExitCode(CuTest *const cuTest);
void testCreationKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testExitReleasesTheMemoryOfTheProcess(CuTest *const cuTest);
void testExitedProcessIsNeverScheduledAgain(CuTest *const cuTest);
void testExitForcesAContextSwitchWithInterruptsDisabled(CuTest *const cuTest);
void testWaitOnAnExitedChildGivesItsExitCode(CuTest *const cuTest);
void testWaitReleasesTheChild(CuTest *const cuTest);
void testWaitWithoutExitCodeStillReleasesTheChild(CuTest *const cuTest);
void testWaitBlocksUntilTheChildExits(CuTest *const cuTest);
void testParentWokenTooEarlyWaitsAgain(CuTest *const cuTest);
void testWaitingForAnUnknownPidFails(CuTest *const cuTest);
void testWaitingForAProcessThatIsNotAChildFails(CuTest *const cuTest);
void testWaitedSlotsCanBeReused(CuTest *const cuTest);
void testChildrenOfAnExitingProcessBecomeOrphans(CuTest *const cuTest);
void testZombieChildrenOfAnExitingProcessAreReleased(CuTest *const cuTest);
void testExitingOrphanIsKeptUntilTheNextCreation(CuTest *const cuTest);
void testKillingAReadyChildMakesItAZombie(CuTest *const cuTest);
void testKilledChildIsNeverScheduledAgain(CuTest *const cuTest);
void testKillingAProcessReleasesItsMemory(CuTest *const cuTest);
void testKillingAProcessKeepsTheMemoryOfTheOthers(CuTest *const cuTest);
void testWaitOnAKilledChildGivesTheKilledExitCode(CuTest *const cuTest);
void testWaitReleasesAKilledChild(CuTest *const cuTest);
void testKillingAChildWakesTheParentThatWaitsForIt(CuTest *const cuTest);
void testKillingAProcessOrphansItsChildren(CuTest *const cuTest);
void testKillingAnOrphanReleasesItAtOnce(CuTest *const cuTest);
void testKillingTheRunningProcessForcesAContextSwitch(CuTest *const cuTest);
void testKillingTheShellFails(CuTest *const cuTest);
void testKillingAnUnknownPidFails(CuTest *const cuTest);
void testKillingAZombieFails(CuTest *const cuTest);
void testKillKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testBlockedChildIsNotScheduled(CuTest *const cuTest);
void testUnblockedChildRunsAgain(CuTest *const cuTest);
void testBlockingTheRunningProcessForcesAContextSwitch(CuTest *const cuTest);
void testBlockingTheShellFails(CuTest *const cuTest);
void testManagerBlockingAnUnknownPidFails(CuTest *const cuTest);
void testBlockingAZombieFails(CuTest *const cuTest);
void testUnblockingTheShellFails(CuTest *const cuTest);
void testUnblockingAnUnknownPidFails(CuTest *const cuTest);
void testUnblockingAZombieFails(CuTest *const cuTest);
void testBlockingAWaitingProcessKeepsItWaiting(CuTest *const cuTest);
void testUnblockingAWaitingProcessKeepsItWaiting(CuTest *const cuTest);
void testABlockedProcessDoesNotRunWhenItsResourceArrives(CuTest *const cuTest);
void testABlockedProcessWhoseResourceArrivedRunsOnceUnblocked(CuTest *const cuTest);
void testListMarksAProcessBlockedByTheUser(CuTest *const cuTest);
void testListReportsTheShellAndTheCreatedProcesses(CuTest *const cuTest);
void testListDescribesACreatedProcess(CuTest *const cuTest);
void testListReportsTheBaseOfTheShellStack(CuTest *const cuTest);
void testPreparingTheShellGivesItAStack(CuTest *const cuTest);
void testPreparingTheShellFailsWithoutMemoryForItsStack(CuTest *const cuTest);
void testTheShellStartsAtItsEntryPointWithInterruptsEnabled(CuTest *const cuTest);
void testTheShellStackIsAlignedAsAfterACall(CuTest *const cuTest);
void testTheShellRestartsAtTheStackPointerItStartedWith(CuTest *const cuTest);
void testListMarksOnlyTheShellAsForeground(CuTest *const cuTest);
void testListDoesNotExceedTheCapacity(CuTest *const cuTest);
void testListWithoutCapacityListsNothing(CuTest *const cuTest);
void testListLeavesOutReleasedProcesses(CuTest *const cuTest);
void testListKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testListMarksAForegroundChild(CuTest *const cuTest);
void testANewProcessUsesTheDefaultColor(CuTest *const cuTest);
void testSettingTheColorChangesOnlyThatProcess(CuTest *const cuTest);
void testAChildDoesNotInheritTheColorOfItsCreator(CuTest *const cuTest);
void testSettingTheColorOfAZombieFails(CuTest *const cuTest);
void testSettingTheColorOfAnUnknownProcessFails(CuTest *const cuTest);
void testTheColorOfAnUnknownProcessIsTheDefault(CuTest *const cuTest);
void testSettingTheColorKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testAskingTheColorKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testForegroundChildOfTheShellIsInTheForeground(CuTest *const cuTest);
void testTheShellStaysInTheForegroundWhileItsChildRuns(CuTest *const cuTest);
void testBackgroundChildLeavesTheShellInTheForeground(CuTest *const cuTest);
void testBackgroundProcessCannotCreateAForegroundChild(CuTest *const cuTest);
void testForegroundChildOfAForegroundProcessSharesTheForeground(CuTest *const cuTest);
void testFailedForegroundCreationLeavesTheShellInTheForeground(CuTest *const cuTest);
void testTheChildLeavesTheForegroundWhenItExits(CuTest *const cuTest);
void testTheChildLeavesTheForegroundWhenItIsKilled(CuTest *const cuTest);
void testDescendantsLeftByTheShellChildGoToTheBackground(CuTest *const cuTest);
void testDescendantsLeftByTheKilledShellChildGoToTheBackground(CuTest *const cuTest);
void testDescendantsSentToTheBackgroundSurviveKillingTheForeground(CuTest *const cuTest);
void testTheChildKeepsTheForegroundWhenADescendantExits(CuTest *const cuTest);
void testEndingABackgroundChildKeepsTheForegroundChild(CuTest *const cuTest);
void testUnknownPidIsNotInTheForeground(CuTest *const cuTest);
void testIsForegroundKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testTheShellStartsWithTheStandardDescriptors(CuTest *const cuTest);
void testACreatedProcessStartsWithTheStandardDescriptors(CuTest *const cuTest);
void testEachProcessHasItsOwnDescriptors(CuTest *const cuTest);
void testIoTargetOfAProcessIsTheOneInItsTable(CuTest *const cuTest);
void testIoTargetOfAClosedDescriptorIsClosed(CuTest *const cuTest);
void testIoTargetOfADescriptorOutsideTheTableIsClosed(CuTest *const cuTest);
void testIoTargetOfAnUnknownProcessIsClosed(CuTest *const cuTest);
void testAChildInheritsADescriptorPointingToAPipe(CuTest *const cuTest);
void testAChildInheritsAClosedDescriptor(CuTest *const cuTest);
void testAChildKeepsItsDescriptorsWhenTheParentChangesItsOwn(CuTest *const cuTest);
void testAnInheritedPipeEndSurvivesTheParent(CuTest *const cuTest);
void testAnInheritedPipeIsReleasedWhenTheLastInheritorExits(CuTest *const cuTest);
void testAFailedCreationDoesNotKeepAPipeEnd(CuTest *const cuTest);
void testPipeOfAProcessIsTheOneInItsTable(CuTest *const cuTest);
void testPipeOfADescriptorWithoutPipeIsNull(CuTest *const cuTest);
void testPipeOfAnUnknownProcessIsNull(CuTest *const cuTest);
void testExitingClosesThePipeEndsOfTheProcess(CuTest *const cuTest);
void testKillingAProcessClosesItsPipeEnds(CuTest *const cuTest);
void testATerminatedProcessKeepsNoPipe(CuTest *const cuTest);
void testTheReaderGetsEndOfFileAfterTheOnlyWriterExits(CuTest *const cuTest);
void testKillingTheOnlyWriterWakesTheBlockedReader(CuTest *const cuTest);
void testKillingTheForegroundKillsTheForegroundChild(CuTest *const cuTest);
void testKillingTheForegroundGivesItBackToTheShell(CuTest *const cuTest);
void testKillingTheForegroundLeavesBackgroundChildrenAlive(CuTest *const cuTest);
void testKillingTheForegroundWithOnlyTheShellFails(CuTest *const cuTest);
void testKillingTheForegroundNeverKillsTheShell(CuTest *const cuTest);
void testKillingTheRunningForegroundForcesAContextSwitch(CuTest *const cuTest);
void testParentWaitingForTheKilledForegroundGetsTheKilledExitCode(CuTest *const cuTest);
void testKillingTheForegroundKeepsTheInterruptStateAsItWas(CuTest *const cuTest);
void testKillingTheForegroundKillsEveryForegroundProcess(CuTest *const cuTest);
void testKillingTheForegroundFromTheRunningParentKillsItsForegroundChildToo(CuTest *const cuTest);
void testACommandKeepsTheForegroundWhileAnotherCommandIsAlive(CuTest *const cuTest);
void testKillingTheForegroundKillsEveryForegroundCommand(CuTest *const cuTest);
void testDescendantsGoToTheBackgroundWhenBothCommandsEnd(CuTest *const cuTest);
void testOpeningAPipeUsesTheFirstFreeDescriptor(CuTest *const cuTest);
void testOpeningTwoPipesUsesConsecutiveDescriptors(CuTest *const cuTest);
void testOpeningAPipeOpensItsEnd(CuTest *const cuTest);
void testOpeningAPipeForAnUnknownProcessFails(CuTest *const cuTest);
void testOpeningAPipeForATerminatedProcessFails(CuTest *const cuTest);
void testOpeningAPipeWhenTheTableIsFullFails(CuTest *const cuTest);
void testOpeningAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest);
void testOpeningNoPipeFails(CuTest *const cuTest);
void testAChildInheritsAnOpenedPipeThatIsNotMarked(CuTest *const cuTest);
void testAChildDoesNotInheritAnOpenedPipeMarkedToCloseOnSpawn(CuTest *const cuTest);
void testAMarkedPipeEndIsNotCountedForTheChild(CuTest *const cuTest);
void testClosingADescriptorClosesItsPipeEnd(CuTest *const cuTest);
void testClosingTheLastEndReleasesThePipe(CuTest *const cuTest);
void testClosingTheKeyboardDescriptorClosesIt(CuTest *const cuTest);
void testClosingAClosedDescriptorFails(CuTest *const cuTest);
void testClosingADescriptorOutsideTheTableFails(CuTest *const cuTest);
void testClosingADescriptorOfAnUnknownProcessFails(CuTest *const cuTest);
void testClosingADescriptorOfATerminatedProcessFails(CuTest *const cuTest);
void testClosingADescriptorLeavesTheOthersOfTheProcessOpen(CuTest *const cuTest);
void testAChildTakesItsStdoutFromTheRequestedDescriptor(CuTest *const cuTest);
void testAChildTakesItsStdinFromTheRequestedDescriptor(CuTest *const cuTest);
void testAChildReceivesTheRequestedDescriptorEvenIfItIsMarked(CuTest *const cuTest);
void testACreationWithADescriptorOutsideTheTableFails(CuTest *const cuTest);
void testAFailedCreationBecauseOfTheDescriptorsDoesNotConsumeAPid(CuTest *const cuTest);
void testACreationThatInheritsAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest);
void testAFailedAttachWhileInheritingGivesBackTheEndsAlreadyOpened(CuTest *const cuTest);
void testAPipelineCreatedFromTheShellReadsEverythingAndThenEndOfFile(CuTest *const cuTest);
void testAPipelineCreatedFromTheShellReleasesThePipeWhenBothEnd(CuTest *const cuTest);

typedef void (*Test)(CuTest *const cuTest);

static const Test ProcessManagerTests[] = {
	testFirstCreatedProcessGetsPidOne,
	testCreatedProcessesGetConsecutivePids,
	testFailedCreationDoesNotConsumeAPid,
	testCreatedProcessRunsOnTheNextTick,
	testCreatedProcessReceivesItsMainAndArguments,
	testCreatedProcessStartsAtTheRequestedEntry,
	testCreatedProcessStackFollowsTheAbi,
	testCreationWithoutNameFails,
	testCreationWithoutMainFails,
	testCreationWithoutEntryFails,
	testCreationWithMissingArgvFails,
	testCreationWithoutMemoryFails,
	testCreationWhenTheTableIsFullFails,
	testFailedCreationLeavesTheSlotFree,
	testShellIsRegisteredAsTheRunningProcess,
	testCreatedProcessKeepsItsNameAndParent,
	testLongNameIsTruncated,
	testExitKeepsTheExitCode,
	testExitReleasesTheMemoryOfTheProcess,
	testCreationKeepsTheInterruptStateAsItWas,
	testExitedProcessIsNeverScheduledAgain,
	testExitForcesAContextSwitchWithInterruptsDisabled,
	testWaitOnAnExitedChildGivesItsExitCode,
	testWaitReleasesTheChild,
	testWaitWithoutExitCodeStillReleasesTheChild,
	testWaitBlocksUntilTheChildExits,
	testParentWokenTooEarlyWaitsAgain,
	testWaitingForAnUnknownPidFails,
	testWaitingForAProcessThatIsNotAChildFails,
	testWaitedSlotsCanBeReused,
	testChildrenOfAnExitingProcessBecomeOrphans,
	testZombieChildrenOfAnExitingProcessAreReleased,
	testExitingOrphanIsKeptUntilTheNextCreation,
	testKillingAReadyChildMakesItAZombie,
	testKillingAProcessReleasesItsMemory,
	testKillingAProcessKeepsTheMemoryOfTheOthers,
	testKilledChildIsNeverScheduledAgain,
	testWaitOnAKilledChildGivesTheKilledExitCode,
	testWaitReleasesAKilledChild,
	testKillingAChildWakesTheParentThatWaitsForIt,
	testKillingAProcessOrphansItsChildren,
	testKillingAnOrphanReleasesItAtOnce,
	testKillingTheRunningProcessForcesAContextSwitch,
	testKillingTheShellFails,
	testKillingAnUnknownPidFails,
	testKillingAZombieFails,
	testKillKeepsTheInterruptStateAsItWas,
	testBlockedChildIsNotScheduled,
	testUnblockedChildRunsAgain,
	testBlockingTheRunningProcessForcesAContextSwitch,
	testBlockingTheShellFails,
	testManagerBlockingAnUnknownPidFails,
	testBlockingAZombieFails,
	testUnblockingTheShellFails,
	testUnblockingAnUnknownPidFails,
	testUnblockingAZombieFails,
	testBlockingAWaitingProcessKeepsItWaiting,
	testUnblockingAWaitingProcessKeepsItWaiting,
	testABlockedProcessDoesNotRunWhenItsResourceArrives,
	testABlockedProcessWhoseResourceArrivedRunsOnceUnblocked,
	testListMarksAProcessBlockedByTheUser,
	testListReportsTheShellAndTheCreatedProcesses,
	testListDescribesACreatedProcess,
	testListReportsTheBaseOfTheShellStack,
	testPreparingTheShellGivesItAStack,
	testPreparingTheShellFailsWithoutMemoryForItsStack,
	testTheShellStartsAtItsEntryPointWithInterruptsEnabled,
	testTheShellStackIsAlignedAsAfterACall,
	testTheShellRestartsAtTheStackPointerItStartedWith,
	testListMarksOnlyTheShellAsForeground,
	testListDoesNotExceedTheCapacity,
	testListWithoutCapacityListsNothing,
	testListLeavesOutReleasedProcesses,
	testListKeepsTheInterruptStateAsItWas,
	testListMarksAForegroundChild,
	testANewProcessUsesTheDefaultColor,
	testSettingTheColorChangesOnlyThatProcess,
	testAChildDoesNotInheritTheColorOfItsCreator,
	testSettingTheColorOfAZombieFails,
	testSettingTheColorOfAnUnknownProcessFails,
	testTheColorOfAnUnknownProcessIsTheDefault,
	testSettingTheColorKeepsTheInterruptStateAsItWas,
	testAskingTheColorKeepsTheInterruptStateAsItWas,
	testForegroundChildOfTheShellIsInTheForeground,
	testTheShellStaysInTheForegroundWhileItsChildRuns,
	testBackgroundChildLeavesTheShellInTheForeground,
	testBackgroundProcessCannotCreateAForegroundChild,
	testForegroundChildOfAForegroundProcessSharesTheForeground,
	testFailedForegroundCreationLeavesTheShellInTheForeground,
	testTheChildLeavesTheForegroundWhenItExits,
	testTheChildLeavesTheForegroundWhenItIsKilled,
	testDescendantsLeftByTheShellChildGoToTheBackground,
	testDescendantsLeftByTheKilledShellChildGoToTheBackground,
	testDescendantsSentToTheBackgroundSurviveKillingTheForeground,
	testTheChildKeepsTheForegroundWhenADescendantExits,
	testEndingABackgroundChildKeepsTheForegroundChild,
	testUnknownPidIsNotInTheForeground,
	testIsForegroundKeepsTheInterruptStateAsItWas,
	testTheShellStartsWithTheStandardDescriptors,
	testACreatedProcessStartsWithTheStandardDescriptors,
	testEachProcessHasItsOwnDescriptors,
	testIoTargetOfAProcessIsTheOneInItsTable,
	testIoTargetOfAClosedDescriptorIsClosed,
	testIoTargetOfADescriptorOutsideTheTableIsClosed,
	testIoTargetOfAnUnknownProcessIsClosed,
	testAChildInheritsADescriptorPointingToAPipe,
	testAChildInheritsAClosedDescriptor,
	testAChildKeepsItsDescriptorsWhenTheParentChangesItsOwn,
	testAnInheritedPipeEndSurvivesTheParent,
	testAnInheritedPipeIsReleasedWhenTheLastInheritorExits,
	testAFailedCreationDoesNotKeepAPipeEnd,
	testPipeOfAProcessIsTheOneInItsTable,
	testPipeOfADescriptorWithoutPipeIsNull,
	testPipeOfAnUnknownProcessIsNull,
	testExitingClosesThePipeEndsOfTheProcess,
	testKillingAProcessClosesItsPipeEnds,
	testATerminatedProcessKeepsNoPipe,
	testTheReaderGetsEndOfFileAfterTheOnlyWriterExits,
	testKillingTheOnlyWriterWakesTheBlockedReader,
	testKillingTheForegroundKillsTheForegroundChild,
	testKillingTheForegroundGivesItBackToTheShell,
	testKillingTheForegroundLeavesBackgroundChildrenAlive,
	testKillingTheForegroundWithOnlyTheShellFails,
	testKillingTheForegroundNeverKillsTheShell,
	testKillingTheRunningForegroundForcesAContextSwitch,
	testParentWaitingForTheKilledForegroundGetsTheKilledExitCode,
	testKillingTheForegroundKeepsTheInterruptStateAsItWas,
	testKillingTheForegroundKillsEveryForegroundProcess,
	testKillingTheForegroundFromTheRunningParentKillsItsForegroundChildToo,
	testACommandKeepsTheForegroundWhileAnotherCommandIsAlive,
	testKillingTheForegroundKillsEveryForegroundCommand,
	testDescendantsGoToTheBackgroundWhenBothCommandsEnd,
	testOpeningAPipeUsesTheFirstFreeDescriptor,
	testOpeningTwoPipesUsesConsecutiveDescriptors,
	testOpeningAPipeOpensItsEnd,
	testOpeningAPipeForAnUnknownProcessFails,
	testOpeningAPipeForATerminatedProcessFails,
	testOpeningAPipeWhenTheTableIsFullFails,
	testOpeningAPipeTheRegistryDoesNotKnowFails,
	testOpeningNoPipeFails,
	testAChildInheritsAnOpenedPipeThatIsNotMarked,
	testAChildDoesNotInheritAnOpenedPipeMarkedToCloseOnSpawn,
	testAMarkedPipeEndIsNotCountedForTheChild,
	testClosingADescriptorClosesItsPipeEnd,
	testClosingTheLastEndReleasesThePipe,
	testClosingTheKeyboardDescriptorClosesIt,
	testClosingAClosedDescriptorFails,
	testClosingADescriptorOutsideTheTableFails,
	testClosingADescriptorOfAnUnknownProcessFails,
	testClosingADescriptorOfATerminatedProcessFails,
	testClosingADescriptorLeavesTheOthersOfTheProcessOpen,
	testAChildTakesItsStdoutFromTheRequestedDescriptor,
	testAChildTakesItsStdinFromTheRequestedDescriptor,
	testAChildReceivesTheRequestedDescriptorEvenIfItIsMarked,
	testACreationWithADescriptorOutsideTheTableFails,
	testAFailedCreationBecauseOfTheDescriptorsDoesNotConsumeAPid,
	testACreationThatInheritsAPipeTheRegistryDoesNotKnowFails,
	testAFailedAttachWhileInheritingGivesBackTheEndsAlreadyOpened,
	testAPipelineCreatedFromTheShellReadsEverythingAndThenEndOfFile,
	testAPipelineCreatedFromTheShellReleasesThePipeWhenBothEnd};
static const size_t TestQuantity = sizeof(ProcessManagerTests) / sizeof(ProcessManagerTests[0]);

static MemoryManagerADT memoryManager;
static MemoryManagerADT userMemoryManager;
static UserMemoryADT userMemory;
static PipeRegistryADT pipeRegistry;
static PipeADT pipe;
static char firstArgument[] = FIRST_ARGUMENT;
static char secondArgument[] = SECOND_ARGUMENT;
static char *arguments[] = {firstArgument, secondArgument, NULL};
static Pid createdPid;
static ProcessContext *createdContext;
static int waitResult;
static int64_t receivedExitCode;
static ProcessInfo listing[LISTING_CAPACITY];

static void fakeIdle(void) {
}

static int64_t fakeMain(uint64_t argc, char *argv[]) {
	return 0;
}

static inline void givenAStartedSystem(CuTest *const cuTest);
static inline void givenAStartedSystemWithMemory(CuTest *const cuTest, size_t memorySize);
static inline void givenAFullProcessTable(void);
static inline void givenTheCreatedProcessRunning(void);
static inline void givenTheCreatedProcessWaitsForAResource(void);
static inline void givenAPipe(void);
static inline void givenAPipeAttachedTo(Pid pid, uint64_t fd, PipeEnd end);
static inline void *givenMemoryAllocatedBy(Pid pid);

static bool wasReleased(PipeADT releasedPipe);

static inline void whenAProcessIsCreated(void);
static inline void whenAForegroundProcessIsCreated(void);
static inline void whenTheTimerInterrupts(void);
static inline void whenTheRunningProcessExits(void);
static inline void whenTheResourceWakesTheCreatedProcess(void);

static inline void thenCreationFailedWithoutUsingMemory(CuTest *const cuTest);
static inline void thenItHasTheStandardDescriptors(CuTest *const cuTest, Pid pid);
static inline void thenTheUserMemoryInUseIs(CuTest *const cuTest, size_t used);

static void switchTo(Pid pid);
static void runAndExit(Pid pid);
static void firstChildRunsAndExits(void);
static void firstChildIsKilled(void);
static void someoneUnblocksTheShellTooEarly(void);
static Pid createFrom(Pid parentPid);
static Pid createWithDescriptors(Pid parentPid, uint64_t stdinFd, uint64_t stdoutFd);
static Pid createInForegroundFrom(Pid parentPid);
static void waitFor(Pid childPid);

CuSuite *getProcessManagerTestSuite(void) {
	CuSuite *const suite = CuSuiteNew();

	for (size_t i = 0; i < TestQuantity; i++)
		SUITE_ADD_TEST(suite, ProcessManagerTests[i]);

	return suite;
}

void testFirstCreatedProcessGetsPidOne(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == FIRST_CREATED_PID);
}

void testCreatedProcessesGetConsecutivePids(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	Pid first = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);
	Pid second = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);
	Pid third = createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);

	CuAssertTrue(cuTest, first == FIRST_CREATED_PID);
	CuAssertTrue(cuTest, second == SECOND_CREATED_PID);
	CuAssertTrue(cuTest, third == THIRD_CREATED_PID);
}

void testFailedCreationDoesNotConsumeAPid(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	createTestProcess(NULL, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == FIRST_CREATED_PID);
}

void testCreatedProcessRunsOnTheNextTick(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, scheduler_getCurrentPid() == createdPid);
}

void testCreatedProcessReceivesItsMainAndArguments(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	char **receivedArguments = (char **) createdContext->rdx;
	CuAssertTrue(cuTest, createdContext->rdi == (uint64_t) fakeMain);
	CuAssertTrue(cuTest, createdContext->rsi == TWO_ARGUMENTS);
	CuAssertTrue(cuTest, receivedArguments != arguments);
	CuAssertStrEquals(cuTest, FIRST_ARGUMENT, receivedArguments[0]);
	CuAssertStrEquals(cuTest, SECOND_ARGUMENT, receivedArguments[1]);
	CuAssertPtrEquals(cuTest, NULL, receivedArguments[TWO_ARGUMENTS]);
}

void testCreatedProcessStartsAtTheRequestedEntry(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext->rip == (uint64_t) fakeProcessEntry);
}

void testCreatedProcessStackFollowsTheAbi(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext->rsp % STACK_ALIGNMENT == ALIGNMENT_AFTER_A_CALL);
}

void testCreationWithoutNameFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = createTestProcess(NULL, fakeMain, TWO_ARGUMENTS, arguments, BACKGROUND, STDIN, STDOUT);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithoutMainFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = createTestProcess(PROCESS_NAME, NULL, TWO_ARGUMENTS, arguments, BACKGROUND, STDIN, STDOUT);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithoutEntryFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	ProcessRequest request = {
		.name = PROCESS_NAME,
		.main = fakeMain,
		.argc = TWO_ARGUMENTS,
		.argv = arguments,
		.foreground = BACKGROUND,
		.stdinFd = STDIN,
		.stdoutFd = STDOUT,
	};

	createdPid = processManager_create(&request);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithMissingArgvFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = createTestProcess(PROCESS_NAME, fakeMain, ONE_ARGUMENT, NULL, BACKGROUND, STDIN, STDOUT);

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWithoutMemoryFails(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	whenAProcessIsCreated();

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testCreationWhenTheTableIsFullFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAFullProcessTable();

	whenAProcessIsCreated();

	thenCreationFailedWithoutUsingMemory(cuTest);
}

void testFailedCreationLeavesTheSlotFree(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	whenAProcessIsCreated();

	CuAssertPtrEquals(cuTest, NULL, processTable_find(FIRST_CREATED_PID));
}

void testShellIsRegisteredAsTheRunningProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	ProcessControlBlock *shell = processTable_find(SHELL_PID);

	CuAssertPtrNotNull(cuTest, shell);
	CuAssertStrEquals(cuTest, SHELL_NAME, shell->name);
	CuAssertTrue(cuTest, shell->state == RUNNING);
	CuAssertTrue(cuTest, scheduler_getCurrentPid() == SHELL_PID);
}

void testCreatedProcessKeepsItsNameAndParent(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertStrEquals(cuTest, PROCESS_NAME, process->name);
	CuAssertTrue(cuTest, process->parentPid == SHELL_PID);
}

void testLongNameIsTruncated(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	createdPid = createTestProcess(NAME_LONGER_THAN_THE_CAPACITY, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertTrue(cuTest, strlen(process->name) == PROCESS_NAME_CAPACITY - 1);
}

void testExitKeepsTheExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertTrue(cuTest, process->state == ZOMBIE);
	CuAssertTrue(cuTest, process->exitCode == EXIT_CODE);
}

void testExitReleasesTheMemoryOfTheProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();
	size_t usedBeforeAllocating = getMemoryInfo(userMemoryManager).used;
	givenMemoryAllocatedBy(createdPid);
	givenMemoryAllocatedBy(createdPid);

	whenTheRunningProcessExits();

	thenTheUserMemoryInUseIs(cuTest, usedBeforeAllocating);
}

void testCreationKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testExitedProcessIsNeverScheduledAgain(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	CuAssertTrue(cuTest, scheduler_yield((uint64_t) createdContext) == SHELL_RSP);
	CuAssertTrue(cuTest, scheduler_yield(SHELL_RSP) == SHELL_RSP);
	CuAssertTrue(cuTest, schedule(SHELL_RSP) == SHELL_RSP);
}

void testExitForcesAContextSwitchWithInterruptsDisabled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	whenTheRunningProcessExits();

	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, !contextSwitchFakeInterruptsWereEnabled());
}

void testWaitOnAnExitedChildGivesItsExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	runAndExit(createdPid);

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == EXIT_CODE);
}

void testWaitReleasesTheChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	runAndExit(createdPid);

	waitFor(createdPid);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(createdPid));
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}

void testWaitWithoutExitCodeStillReleasesTheChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	runAndExit(createdPid);

	waitResult = processManager_wait(createdPid, NULL);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertPtrEquals(cuTest, NULL, processTable_find(createdPid));
}

void testWaitBlocksUntilTheChildExits(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	contextSwitchFakeRunOnNextSwitch(firstChildRunsAndExits);

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == EXIT_CODE);
	CuAssertIntEquals(cuTest, SWITCHES_TO_WAIT_ONCE, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, scheduler_getCurrentPid() == SHELL_PID);
}

void testParentWokenTooEarlyWaitsAgain(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	contextSwitchFakeRunOnNextSwitch(someoneUnblocksTheShellTooEarly);

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == EXIT_CODE);
	CuAssertIntEquals(cuTest, SWITCHES_TO_WAIT_TWICE, contextSwitchFakeForcedSwitches());
}

void testWaitingForAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	waitFor(UNKNOWN_PID);

	CuAssertIntEquals(cuTest, WAIT_ERROR, waitResult);
	CuAssertIntEquals(cuTest, 0, contextSwitchFakeForcedSwitches());
}

void testWaitingForAProcessThatIsNotAChildFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);
	switchTo(SHELL_PID);

	waitFor(grandchild);

	CuAssertIntEquals(cuTest, WAIT_ERROR, waitResult);
	CuAssertPtrNotNull(cuTest, processTable_find(grandchild));
}

void testWaitedSlotsCanBeReused(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	for (size_t i = 0; i < MORE_PROCESSES_THAN_SLOTS; i++) {
		whenAProcessIsCreated();
		CuAssertTrue(cuTest, createdPid != INVALID_PID);
		runAndExit(createdPid);
		waitFor(createdPid);
		CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	}
}

void testChildrenOfAnExitingProcessBecomeOrphans(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);

	runAndExit(child);

	CuAssertTrue(cuTest, processTable_find(grandchild)->parentPid == INVALID_PID);
}

void testZombieChildrenOfAnExitingProcessAreReleased(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);
	runAndExit(grandchild);
	CuAssertPtrNotNull(cuTest, processTable_find(grandchild));

	runAndExit(child);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(grandchild));
}

void testExitingOrphanIsKeptUntilTheNextCreation(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);
	runAndExit(child);

	runAndExit(grandchild);
	CuAssertPtrNotNull(cuTest, processTable_find(grandchild));

	whenAProcessIsCreated();
	CuAssertPtrEquals(cuTest, NULL, processTable_find(grandchild));
}

void testKillingAReadyChildMakesItAZombie(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	int result = processManager_kill(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	ProcessControlBlock *process = processTable_find(createdPid);
	CuAssertPtrNotNull(cuTest, process);
	CuAssertTrue(cuTest, process->state == ZOMBIE);
	CuAssertTrue(cuTest, process->exitCode == KILLED_EXIT_CODE);
}

void testKillingAProcessReleasesItsMemory(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	size_t usedBeforeAllocating = getMemoryInfo(userMemoryManager).used;
	givenMemoryAllocatedBy(createdPid);
	givenMemoryAllocatedBy(createdPid);

	processManager_kill(createdPid);

	thenTheUserMemoryInUseIs(cuTest, usedBeforeAllocating);
}

void testKillingAProcessKeepsTheMemoryOfTheOthers(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	Pid survivor = createdPid;
	void *survivorMemory = givenMemoryAllocatedBy(survivor);
	whenAProcessIsCreated();
	givenMemoryAllocatedBy(createdPid);

	processManager_kill(createdPid);

	CuAssertTrue(cuTest, userMemory_free(userMemory, survivor, survivorMemory));
}

void testKilledChildIsNeverScheduledAgain(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	processManager_kill(createdPid);

	CuAssertTrue(cuTest, schedule(SHELL_RSP) == SHELL_RSP);
	CuAssertTrue(cuTest, scheduler_yield(SHELL_RSP) == SHELL_RSP);
}

void testWaitOnAKilledChildGivesTheKilledExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == KILLED_EXIT_CODE);
}

void testWaitReleasesAKilledChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	waitFor(createdPid);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(createdPid));
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}

void testKillingAChildWakesTheParentThatWaitsForIt(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	contextSwitchFakeRunOnNextSwitch(firstChildIsKilled);

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == KILLED_EXIT_CODE);
	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
}

void testKillingAProcessOrphansItsChildren(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);
	switchTo(SHELL_PID);

	processManager_kill(child);

	CuAssertTrue(cuTest, processTable_find(grandchild)->parentPid == INVALID_PID);
}

void testKillingAnOrphanReleasesItAtOnce(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);
	Pid grandchild = createFrom(child);
	runAndExit(child);

	processManager_kill(grandchild);

	CuAssertPtrEquals(cuTest, NULL, processTable_find(grandchild));
}

void testKillingTheRunningProcessForcesAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	processManager_kill(createdPid);

	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, !contextSwitchFakeInterruptsWereEnabled());
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(createdPid)->exitCode == KILLED_EXIT_CODE);
}

void testKillingTheShellFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_kill(SHELL_PID));

	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
}

void testKillingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_kill(UNKNOWN_PID));
}

void testKillingAZombieFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_kill(createdPid));
}

void testKillKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	processManager_kill(createdPid);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testBlockedChildIsNotScheduled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	int result = processManager_block(createdPid);
	whenTheTimerInterrupts();

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, createdContext == (ProcessContext *) SHELL_RSP);
}

void testUnblockedChildRunsAgain(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_block(createdPid);

	int result = processManager_unblock(createdPid);
	whenTheTimerInterrupts();

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, createdContext != (ProcessContext *) SHELL_RSP);
}

void testBlockingTheRunningProcessForcesAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenTheCreatedProcessRunning();

	int result = processManager_block(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, !contextSwitchFakeInterruptsWereEnabled());
	CuAssertTrue(cuTest, processTable_find(createdPid)->blockedByUser);
}

void testBlockingTheShellFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_block(SHELL_PID));

	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
	CuAssertIntEquals(cuTest, 0, contextSwitchFakeForcedSwitches());
}

void testManagerBlockingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_block(UNKNOWN_PID));
}

void testBlockingAZombieFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_block(createdPid));
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
}

void testUnblockingTheShellFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_unblock(SHELL_PID));
}

void testUnblockingAnUnknownPidFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_unblock(UNKNOWN_PID));
}

void testUnblockingAZombieFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processManager_unblock(createdPid));
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
}

void testBlockingAWaitingProcessKeepsItWaiting(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenTheCreatedProcessWaitsForAResource();

	int result = processManager_block(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == BLOCKED);
	CuAssertTrue(cuTest, processTable_find(createdPid)->blockedByUser);
}

void testUnblockingAWaitingProcessKeepsItWaiting(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenTheCreatedProcessWaitsForAResource();
	processManager_block(createdPid);

	int result = processManager_unblock(createdPid);
	whenTheTimerInterrupts();

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == BLOCKED);
	CuAssertTrue(cuTest, createdContext == (ProcessContext *) SHELL_RSP);
}

void testABlockedProcessDoesNotRunWhenItsResourceArrives(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenTheCreatedProcessWaitsForAResource();
	processManager_block(createdPid);

	whenTheResourceWakesTheCreatedProcess();
	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext == (ProcessContext *) SHELL_RSP);
}

void testABlockedProcessWhoseResourceArrivedRunsOnceUnblocked(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenTheCreatedProcessWaitsForAResource();
	processManager_block(createdPid);
	whenTheResourceWakesTheCreatedProcess();

	processManager_unblock(createdPid);
	whenTheTimerInterrupts();

	CuAssertTrue(cuTest, createdContext != (ProcessContext *) SHELL_RSP);
}

void testListMarksAProcessBlockedByTheUser(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_block(createdPid);

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, !listing[0].blockedByUser);
	CuAssertTrue(cuTest, listing[1].blockedByUser);
}

void testListReportsTheShellAndTheCreatedProcesses(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	size_t listed = processManager_list(listing, LISTING_CAPACITY);

	CuAssertIntEquals(cuTest, 2, (int) listed);
	CuAssertTrue(cuTest, listing[0].pid == SHELL_PID);
	CuAssertTrue(cuTest, listing[1].pid == createdPid);
}

void testListDescribesACreatedProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	ProcessControlBlock *process = processTable_find(createdPid);

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertStrEquals(cuTest, PROCESS_NAME, listing[1].name);
	CuAssertTrue(cuTest, listing[1].parentPid == SHELL_PID);
	CuAssertTrue(cuTest, listing[1].state == READY);
	CuAssertIntEquals(cuTest, PRIORITY_DEFAULT, listing[1].priority);
	CuAssertTrue(cuTest, listing[1].stackPointer == process->rsp);
	CuAssertTrue(cuTest, listing[1].basePointer > (uint64_t) process->stack);
	CuAssertTrue(cuTest, listing[1].stackPointer < listing[1].basePointer);
}

void testListReportsTheBaseOfTheShellStack(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystem(cuTest);
	processManager_prepareShell(fakeIdle, &context);

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, listing[0].pid == SHELL_PID);
	CuAssertTrue(cuTest, listing[0].stackPointer == context);
	CuAssertTrue(cuTest, listing[0].basePointer > context);
}

void testPreparingTheShellGivesItAStack(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystem(cuTest);

	bool prepared = processManager_prepareShell(fakeIdle, &context);

	const ProcessControlBlock *shell = processTable_find(SHELL_PID);
	CuAssertTrue(cuTest, prepared);
	CuAssertTrue(cuTest, context > (uint64_t) shell->stack);
	CuAssertTrue(cuTest, context < shell->stackBase);
}

void testPreparingTheShellFailsWithoutMemoryForItsStack(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	CuAssertTrue(cuTest, !processManager_prepareShell(fakeIdle, &context));
}

void testTheShellStartsAtItsEntryPointWithInterruptsEnabled(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystem(cuTest);

	processManager_prepareShell(fakeIdle, &context);

	const ProcessContext *shellContext = (const ProcessContext *) context;
	CuAssertTrue(cuTest, shellContext->rip == (uint64_t) fakeIdle);
	CuAssertTrue(cuTest, shellContext->rflags == RFLAGS_INTERRUPTS_ENABLED);
}

void testTheShellStackIsAlignedAsAfterACall(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystem(cuTest);

	processManager_prepareShell(fakeIdle, &context);

	CuAssertTrue(cuTest, ((const ProcessContext *) context)->rsp % STACK_ALIGNMENT == ALIGNMENT_AFTER_A_CALL);
}

void testTheShellRestartsAtTheStackPointerItStartedWith(CuTest *const cuTest) {
	uint64_t context;
	givenAStartedSystem(cuTest);

	processManager_prepareShell(fakeIdle, &context);

	CuAssertTrue(cuTest, processManager_shellInitialStackPointer() == ((const ProcessContext *) context)->rsp);
}

void testListMarksOnlyTheShellAsForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, listing[0].foreground);
	CuAssertTrue(cuTest, !listing[1].foreground);
}

void testListDoesNotExceedTheCapacity(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	size_t listed = processManager_list(listing, ONE_PROCESS);

	CuAssertIntEquals(cuTest, ONE_PROCESS, (int) listed);
}

void testListWithoutCapacityListsNothing(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	size_t listed = processManager_list(listing, NO_PROCESSES);

	CuAssertIntEquals(cuTest, NO_PROCESSES, (int) listed);
}

void testListLeavesOutReleasedProcesses(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);
	waitFor(createdPid);

	size_t listed = processManager_list(listing, LISTING_CAPACITY);

	CuAssertIntEquals(cuTest, ONE_PROCESS, (int) listed);
	CuAssertTrue(cuTest, listing[0].pid == SHELL_PID);
}

void testListKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testListMarksAForegroundChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	processManager_list(listing, LISTING_CAPACITY);

	CuAssertTrue(cuTest, listing[1].foreground);
}

void testANewProcessUsesTheDefaultColor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processManager_fontColorOf(createdPid) == DEFAULT_FONT_COLOR);
}

void testSettingTheColorChangesOnlyThatProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	int result = processManager_setFontColor(createdPid, RED);

	CuAssertIntEquals(cuTest, 0, result);
	CuAssertTrue(cuTest, processManager_fontColorOf(createdPid) == RED);
	CuAssertTrue(cuTest, processManager_fontColorOf(SHELL_PID) == DEFAULT_FONT_COLOR);
}

void testAChildDoesNotInheritTheColorOfItsCreator(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	processManager_setFontColor(SHELL_PID, RED);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processManager_fontColorOf(createdPid) == DEFAULT_FONT_COLOR);
}

void testSettingTheColorOfAZombieFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processManager_kill(createdPid);

	int result = processManager_setFontColor(createdPid, RED);

	CuAssertTrue(cuTest, result != 0);
}

void testSettingTheColorOfAnUnknownProcessFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	int result = processManager_setFontColor(UNKNOWN_PID, RED);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, result);
}

void testTheColorOfAnUnknownProcessIsTheDefault(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	uint32_t color = processManager_fontColorOf(UNKNOWN_PID);

	CuAssertTrue(cuTest, color == DEFAULT_FONT_COLOR);
}

void testSettingTheColorKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processManager_setFontColor(SHELL_PID, RED);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testAskingTheColorKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processManager_fontColorOf(SHELL_PID);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testForegroundChildOfTheShellIsInTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAForegroundProcessIsCreated();

	CuAssertTrue(cuTest, processManager_isForeground(createdPid));
}

void testTheShellStaysInTheForegroundWhileItsChildRuns(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAForegroundProcessIsCreated();

	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testBackgroundChildLeavesTheShellInTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, !processManager_isForeground(createdPid));
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testBackgroundProcessCannotCreateAForegroundChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createFrom(SHELL_PID);

	Pid grandchild = createInForegroundFrom(child);

	CuAssertTrue(cuTest, !processManager_isForeground(grandchild));
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testForegroundChildOfAForegroundProcessSharesTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createInForegroundFrom(SHELL_PID);

	Pid grandchild = createInForegroundFrom(child);

	CuAssertTrue(cuTest, processManager_isForeground(child));
	CuAssertTrue(cuTest, processManager_isForeground(grandchild));
}

void testFailedForegroundCreationLeavesTheShellInTheForeground(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, MEMORY_SMALLER_THAN_A_STACK);

	whenAForegroundProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == INVALID_PID);
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testTheChildLeavesTheForegroundWhenItExits(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	runAndExit(createdPid);

	CuAssertTrue(cuTest, !processManager_isForeground(createdPid));
}

void testTheChildLeavesTheForegroundWhenItIsKilled(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	processManager_kill(createdPid);

	CuAssertTrue(cuTest, !processManager_isForeground(createdPid));
}

void testDescendantsLeftByTheShellChildGoToTheBackground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createInForegroundFrom(SHELL_PID);
	Pid grandchild = createInForegroundFrom(child);

	runAndExit(child);

	CuAssertTrue(cuTest, !processManager_isForeground(grandchild));
}

void testDescendantsLeftByTheKilledShellChildGoToTheBackground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createInForegroundFrom(SHELL_PID);
	Pid grandchild = createInForegroundFrom(child);
	switchTo(SHELL_PID);

	processManager_kill(child);

	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
	CuAssertTrue(cuTest, !processManager_isForeground(grandchild));
}

void testDescendantsSentToTheBackgroundSurviveKillingTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createInForegroundFrom(SHELL_PID);
	Pid grandchild = createInForegroundFrom(child);
	runAndExit(child);
	switchTo(SHELL_PID);

	int result = processManager_killForeground();

	CuAssertIntEquals(cuTest, CONTROL_ERROR, result);
	CuAssertTrue(cuTest, processTable_find(grandchild)->state != ZOMBIE);
}

void testTheChildKeepsTheForegroundWhenADescendantExits(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid child = createInForegroundFrom(SHELL_PID);
	Pid grandchild = createInForegroundFrom(child);

	runAndExit(grandchild);

	CuAssertTrue(cuTest, processManager_isForeground(child));
}

void testEndingABackgroundChildKeepsTheForegroundChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	Pid backgroundChild = createFrom(SHELL_PID);
	Pid foregroundChild = createInForegroundFrom(SHELL_PID);

	processManager_kill(backgroundChild);

	CuAssertTrue(cuTest, processManager_isForeground(foregroundChild));
}

void testUnknownPidIsNotInTheForeground(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertTrue(cuTest, !processManager_isForeground(UNKNOWN_PID));
}

void testIsForegroundKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processManager_isForeground(SHELL_PID);

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testTheShellStartsWithTheStandardDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	thenItHasTheStandardDescriptors(cuTest, SHELL_PID);
}

void testACreatedProcessStartsWithTheStandardDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	whenAProcessIsCreated();

	thenItHasTheStandardDescriptors(cuTest, createdPid);
}

void testEachProcessHasItsOwnDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	processTable_find(createdPid)->fileDescriptors.targets[STDIN] = IO_CLOSED;

	thenItHasTheStandardDescriptors(cuTest, SHELL_PID);
}

void testIoTargetOfAProcessIsTheOneInItsTable(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processTable_find(createdPid)->fileDescriptors.targets[STDOUT] = IO_KEYBOARD;

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, STDOUT) == IO_KEYBOARD);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, STDOUT) == IO_SCREEN);
}

void testIoTargetOfAClosedDescriptorIsClosed(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	processTable_find(createdPid)->fileDescriptors.targets[STDIN] = IO_CLOSED;

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, STDIN) == IO_CLOSED);
}

void testIoTargetOfADescriptorOutsideTheTableIsClosed(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, MAX_FILE_DESCRIPTORS) == IO_CLOSED);
}

void testIoTargetOfAnUnknownProcessIsClosed(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(UNKNOWN_PID, STDIN) == IO_CLOSED);
}

void testAChildInheritsADescriptorPointingToAPipe(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipeAttachedTo(SHELL_PID, STDOUT, PIPE_WRITE_END);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, STDOUT) == IO_PIPE_WRITE_END);
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(createdPid, STDOUT));
}

void testAChildInheritsAClosedDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	processTable_find(SHELL_PID)->fileDescriptors.targets[STDIN] = IO_CLOSED;

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, STDIN) == IO_CLOSED);
}

void testAChildKeepsItsDescriptorsWhenTheParentChangesItsOwn(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	givenAPipeAttachedTo(SHELL_PID, STDOUT, PIPE_WRITE_END);

	thenItHasTheStandardDescriptors(cuTest, createdPid);
	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(createdPid, STDOUT));
}

void testAnInheritedPipeEndSurvivesTheParent(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	Pid parent = createdPid;
	givenAPipeAttachedTo(parent, STDOUT, PIPE_WRITE_END);
	Pid child = createFrom(parent);

	runAndExit(parent);

	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(child, STDOUT));
	CuAssertTrue(cuTest, !wasReleased(pipe));
}

void testAnInheritedPipeIsReleasedWhenTheLastInheritorExits(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	Pid parent = createdPid;
	givenAPipeAttachedTo(parent, STDOUT, PIPE_WRITE_END);
	Pid child = createFrom(parent);
	runAndExit(parent);

	runAndExit(child);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testAFailedCreationDoesNotKeepAPipeEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	Pid parent = createdPid;
	givenAPipeAttachedTo(parent, STDOUT, PIPE_WRITE_END);
	givenAFullProcessTable();
	Pid child = createFrom(parent);

	runAndExit(parent);

	CuAssertTrue(cuTest, child == INVALID_PID);
	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testPipeOfAProcessIsTheOneInItsTable(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();

	givenAPipeAttachedTo(createdPid, STDOUT, PIPE_WRITE_END);

	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(createdPid, STDOUT));
	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(SHELL_PID, STDOUT));
}

void testPipeOfADescriptorWithoutPipeIsNull(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(SHELL_PID, STDIN));
	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(SHELL_PID, MAX_FILE_DESCRIPTORS));
}

void testPipeOfAnUnknownProcessIsNull(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(UNKNOWN_PID, STDIN));
}

void testExitingClosesThePipeEndsOfTheProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipeAttachedTo(createdPid, STDOUT, PIPE_WRITE_END);

	runAndExit(createdPid);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testKillingAProcessClosesItsPipeEnds(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipeAttachedTo(createdPid, STDIN, PIPE_READ_END);

	processManager_kill(createdPid);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testATerminatedProcessKeepsNoPipe(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipeAttachedTo(createdPid, STDOUT, PIPE_WRITE_END);

	processManager_kill(createdPid);

	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(createdPid, STDOUT));
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, STDOUT) == IO_CLOSED);
}

void testTheReaderGetsEndOfFileAfterTheOnlyWriterExits(CuTest *const cuTest) {
	char received;
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipeAttachedTo(SHELL_PID, STDIN, PIPE_READ_END);
	attachPipeToDescriptor(pipeRegistry, createdPid, STDOUT, pipe, PIPE_WRITE_END);

	runAndExit(createdPid);

	CuAssertTrue(cuTest, pipe_read(pipe, &received, sizeof(received)) == PIPE_END_OF_FILE);
	CuAssertIntEquals(cuTest, 0, blockerFakeBlockCalls());
}

void testKillingTheOnlyWriterWakesTheBlockedReader(CuTest *const cuTest) {
	char received;
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipeAttachedTo(SHELL_PID, STDIN, PIPE_READ_END);
	attachPipeToDescriptor(pipeRegistry, createdPid, STDOUT, pipe, PIPE_WRITE_END);
	blockerFakeOnBlock(firstChildIsKilled);

	int64_t readResult = pipe_read(pipe, &received, sizeof(received));

	CuAssertTrue(cuTest, readResult == PIPE_END_OF_FILE);
	CuAssertIntEquals(cuTest, 1, blockerFakeWakeCalls());
	CuAssertTrue(cuTest, blockerFakeWokenProcess(0) == SHELL_PID);
}

inline void givenAPipe(void) {
	pipe = pipeRegistry_createAnonymous(pipeRegistry);
}

inline void givenAPipeAttachedTo(Pid pid, uint64_t fd, PipeEnd end) {
	givenAPipe();
	attachPipeToDescriptor(pipeRegistry, pid, fd, pipe, end);
}

bool wasReleased(PipeADT releasedPipe) {
	return pipeWasReleased(pipeRegistry, releasedPipe);
}

inline void thenItHasTheStandardDescriptors(CuTest *const cuTest, Pid pid) {
	const FileDescriptorTable *descriptors = &processTable_find(pid)->fileDescriptors;
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(descriptors, STDIN) == IO_KEYBOARD);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(descriptors, STDOUT) == IO_SCREEN);
	CuAssertTrue(cuTest, fileDescriptorTable_targetOf(descriptors, STDERR) == IO_SCREEN);
}

inline void givenAStartedSystem(CuTest *const cuTest) {
	givenAStartedSystemWithMemory(cuTest, PROCESS_MEMORY_SIZE);
}

inline void givenAStartedSystemWithMemory(CuTest *const cuTest, size_t memorySize) {
	cpuFakeReset(true);
	contextSwitchFakeReset();
	blockerFakeReset(SHELL_PID);
	memoryManager = createMemoryManagerOverFreshMemory(cuTest, memorySize);
	pipeRegistry = createPipeRegistryOverFreshMemory(cuTest);
	userMemoryManager = createMemoryManagerOverFreshMemory(cuTest, PROCESS_MEMORY_SIZE);
	userMemory = createUserMemory(userMemoryManager, NO_RESERVED_MEMORY);
	processManager_init(memoryManager, userMemory, pipeRegistry, createSemaphoreRegistryOverFreshMemory(cuTest));
	scheduler_init(fakeIdle, SHELL_PID);
	createdPid = INVALID_PID;
	createdContext = NULL;
}

inline void givenAFullProcessTable(void) {
	for (Pid pid = FILLER_PID_BASE; processTable_reserve(pid) != NULL; pid++)
		;
}

void testKillingTheForegroundKillsTheForegroundChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	int result = processManager_killForeground();

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(createdPid)->exitCode == KILLED_EXIT_CODE);
}

void testKillingTheForegroundGivesItBackToTheShell(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	processManager_killForeground();

	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
	CuAssertTrue(cuTest, !processManager_isForeground(createdPid));
}

void testKillingTheForegroundLeavesBackgroundChildrenAlive(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	Pid background = createdPid;
	whenAForegroundProcessIsCreated();

	processManager_killForeground();

	CuAssertTrue(cuTest, processTable_find(background)->state == READY);
}

void testKillingTheForegroundWithOnlyTheShellFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	int result = processManager_killForeground();

	CuAssertIntEquals(cuTest, CONTROL_ERROR, result);
}

void testKillingTheForegroundNeverKillsTheShell(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processManager_killForeground();

	CuAssertTrue(cuTest, processTable_find(SHELL_PID)->state == RUNNING);
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testKillingTheRunningForegroundForcesAContextSwitch(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	whenTheTimerInterrupts();

	processManager_killForeground();

	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
}

void testParentWaitingForTheKilledForegroundGetsTheKilledExitCode(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	processManager_killForeground();

	waitFor(createdPid);

	CuAssertIntEquals(cuTest, WAIT_SUCCESS, waitResult);
	CuAssertTrue(cuTest, receivedExitCode == KILLED_EXIT_CODE);
}

void testKillingTheForegroundKeepsTheInterruptStateAsItWas(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();

	processManager_killForeground();

	CuAssertTrue(cuTest, cpuFakeInterruptsEnabled());
}

void testKillingTheForegroundKillsEveryForegroundProcess(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	Pid parent = createdPid;
	Pid child = createInForegroundFrom(parent);
	switchTo(SHELL_PID);

	processManager_killForeground();

	CuAssertTrue(cuTest, processTable_find(parent)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(child) == NULL);
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testKillingTheForegroundFromTheRunningParentKillsItsForegroundChildToo(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	Pid parent = createdPid;
	Pid child = createInForegroundFrom(parent);

	processManager_killForeground();

	CuAssertTrue(cuTest, processTable_find(parent)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(child) == NULL);
	CuAssertIntEquals(cuTest, 1, contextSwitchFakeForcedSwitches());
}

void testACommandKeepsTheForegroundWhileAnotherCommandIsAlive(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	Pid otherCommand = createInForegroundFrom(SHELL_PID);

	runAndExit(createdPid);

	CuAssertTrue(cuTest, processManager_isForeground(otherCommand));
}

void testKillingTheForegroundKillsEveryForegroundCommand(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	Pid otherCommand = createInForegroundFrom(SHELL_PID);

	processManager_killForeground();

	CuAssertTrue(cuTest, processTable_find(createdPid)->state == ZOMBIE);
	CuAssertTrue(cuTest, processTable_find(otherCommand)->state == ZOMBIE);
	CuAssertTrue(cuTest, processManager_isForeground(SHELL_PID));
}

void testDescendantsGoToTheBackgroundWhenBothCommandsEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAForegroundProcessIsCreated();
	Pid otherCommand = createInForegroundFrom(SHELL_PID);
	Pid descendant = createInForegroundFrom(createdPid);
	switchTo(SHELL_PID);
	runAndExit(createdPid);

	runAndExit(otherCommand);

	CuAssertTrue(cuTest, processTable_find(descendant)->state == READY);
	CuAssertTrue(cuTest, !processManager_isForeground(descendant));
}

inline void *givenMemoryAllocatedBy(Pid pid) {
	return userMemory_alloc(userMemory, pid, USER_BLOCK_SIZE);
}

inline void thenTheUserMemoryInUseIs(CuTest *const cuTest, size_t used) {
	CuAssertTrue(cuTest, getMemoryInfo(userMemoryManager).used == used);
}

inline void givenTheCreatedProcessRunning(void) {
	whenAProcessIsCreated();
	whenTheTimerInterrupts();
}

inline void givenTheCreatedProcessWaitsForAResource(void) {
	scheduler_block(createdPid);
}

inline void whenTheResourceWakesTheCreatedProcess(void) {
	scheduler_unblock(createdPid);
}

inline void whenAProcessIsCreated(void) {
	createdPid = createTestProcess(PROCESS_NAME, fakeMain, TWO_ARGUMENTS, arguments, BACKGROUND, STDIN, STDOUT);
}

inline void whenAForegroundProcessIsCreated(void) {
	createdPid = createTestProcess(PROCESS_NAME, fakeMain, TWO_ARGUMENTS, arguments, FOREGROUND, STDIN, STDOUT);
}

inline void whenTheTimerInterrupts(void) {
	createdContext = (ProcessContext *) schedule(SHELL_RSP);
}

inline void whenTheRunningProcessExits(void) {
	processManager_exitCurrent(EXIT_CODE);
}

void switchTo(Pid pid) {
	for (size_t i = 0; i <= MAX_PROCESSES && scheduler_getCurrentPid() != pid; i++)
		scheduler_yield(ANY_RSP);
}

void runAndExit(Pid pid) {
	switchTo(pid);
	processManager_exitCurrent(EXIT_CODE);
	switchTo(SHELL_PID);
}

void firstChildRunsAndExits(void) {
	runAndExit(FIRST_CREATED_PID);
}

void firstChildIsKilled(void) {
	processManager_kill(FIRST_CREATED_PID);
}

void someoneUnblocksTheShellTooEarly(void) {
	scheduler_unblock(SHELL_PID);
	contextSwitchFakeRunOnNextSwitch(firstChildRunsAndExits);
}

Pid createFrom(Pid parentPid) {
	switchTo(parentPid);
	return createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, STDIN, STDOUT);
}

Pid createInForegroundFrom(Pid parentPid) {
	switchTo(parentPid);
	return createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, FOREGROUND, STDIN, STDOUT);
}

void waitFor(Pid childPid) {
	waitResult = processManager_wait(childPid, &receivedExitCode);
}

inline void thenCreationFailedWithoutUsingMemory(CuTest *const cuTest) {
	CuAssertTrue(cuTest, createdPid == INVALID_PID);
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}

void testOpeningAPipeUsesTheFirstFreeDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();

	CuAssertIntEquals(cuTest, FIRST_FREE_DESCRIPTOR, processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED));
}

void testOpeningTwoPipesUsesConsecutiveDescriptors(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	CuAssertIntEquals(cuTest, SECOND_FREE_DESCRIPTOR, processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, NOT_MARKED));
}

void testOpeningAPipeOpensItsEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();

	int64_t descriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, NOT_MARKED);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, (uint64_t) descriptor) == IO_PIPE_WRITE_END);
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(SHELL_PID, (uint64_t) descriptor));
	CuAssertTrue(cuTest, !pipe_isUnused(pipe));
}

void testOpeningAPipeForAnUnknownProcessFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_openPipe(UNKNOWN_PID, pipe, PIPE_READ_END, NOT_MARKED));
	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testOpeningAPipeForATerminatedProcessFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	givenAPipe();
	runAndExit(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_openPipe(createdPid, pipe, PIPE_READ_END, NOT_MARKED));
	CuAssertTrue(cuTest, pipe_isUnused(pipe));
}

void testOpeningAPipeWhenTheTableIsFullFails(CuTest *const cuTest) {
	char received;
	givenAStartedSystem(cuTest);
	givenAPipe();
	for (int64_t fd = FIRST_FREE_DESCRIPTOR; fd < MAX_FILE_DESCRIPTORS; fd++)
		processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, NOT_MARKED));
	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, pipe_read(pipe, &received, sizeof(received)));
}

void testOpeningAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	PipeADT foreignPipe = pipeRegistry_createAnonymous(createPipeRegistryOverFreshMemory(cuTest));

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_openPipe(SHELL_PID, foreignPipe, PIPE_READ_END, NOT_MARKED));
	CuAssertTrue(cuTest, pipe_isUnused(foreignPipe));
}

void testOpeningNoPipeFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_openPipe(SHELL_PID, NULL, PIPE_READ_END, NOT_MARKED));
}

void testAChildInheritsAnOpenedPipeThatIsNotMarked(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, FIRST_FREE_DESCRIPTOR) == IO_PIPE_READ_END);
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(createdPid, FIRST_FREE_DESCRIPTOR));
}

void testAChildDoesNotInheritAnOpenedPipeMarkedToCloseOnSpawn(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, MARKED);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(createdPid, FIRST_FREE_DESCRIPTOR) == IO_CLOSED);
	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(createdPid, FIRST_FREE_DESCRIPTOR));
}

void testAMarkedPipeEndIsNotCountedForTheChild(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t descriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, MARKED);
	whenAProcessIsCreated();
	runAndExit(createdPid);

	processDescriptors_close(SHELL_PID, (uint64_t) descriptor);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testClosingADescriptorClosesItsPipeEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t descriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	int result = processDescriptors_close(SHELL_PID, (uint64_t) descriptor);

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, (uint64_t) descriptor) == IO_CLOSED);
	CuAssertPtrEquals(cuTest, NULL, processDescriptors_pipeOf(SHELL_PID, (uint64_t) descriptor));
}

void testClosingTheLastEndReleasesThePipe(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t descriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	processDescriptors_close(SHELL_PID, (uint64_t) descriptor);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

void testClosingTheKeyboardDescriptorClosesIt(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	int result = processDescriptors_close(SHELL_PID, STDIN);

	CuAssertIntEquals(cuTest, CONTROL_SUCCESS, result);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, STDIN) == IO_CLOSED);
}

void testClosingAClosedDescriptorFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_close(SHELL_PID, FIRST_FREE_DESCRIPTOR));
}

void testClosingADescriptorOutsideTheTableFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_close(SHELL_PID, MAX_FILE_DESCRIPTORS));
}

void testClosingADescriptorOfAnUnknownProcessFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_close(UNKNOWN_PID, STDIN));
}

void testClosingADescriptorOfATerminatedProcessFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	whenAProcessIsCreated();
	runAndExit(createdPid);

	CuAssertIntEquals(cuTest, CONTROL_ERROR, processDescriptors_close(createdPid, STDIN));
}

void testClosingADescriptorLeavesTheOthersOfTheProcessOpen(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	processDescriptors_close(SHELL_PID, STDIN);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, STDOUT) == IO_SCREEN);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(SHELL_PID, STDERR) == IO_SCREEN);
}

void testAChildTakesItsStdoutFromTheRequestedDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t writeDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, NOT_MARKED);

	Pid child = createWithDescriptors(SHELL_PID, STDIN, (uint64_t) writeDescriptor);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, STDOUT) == IO_PIPE_WRITE_END);
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(child, STDOUT));
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, STDIN) == IO_KEYBOARD);
}

void testAChildTakesItsStdinFromTheRequestedDescriptor(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t readDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, NOT_MARKED);

	Pid child = createWithDescriptors(SHELL_PID, (uint64_t) readDescriptor, STDOUT);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, STDIN) == IO_PIPE_READ_END);
	CuAssertPtrEquals(cuTest, pipe, processDescriptors_pipeOf(child, STDIN));
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, STDOUT) == IO_SCREEN);
}

void testAChildReceivesTheRequestedDescriptorEvenIfItIsMarked(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t writeDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, MARKED);

	Pid child = createWithDescriptors(SHELL_PID, STDIN, (uint64_t) writeDescriptor);

	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, STDOUT) == IO_PIPE_WRITE_END);
	CuAssertTrue(cuTest, processDescriptors_ioTargetOf(child, (uint64_t) writeDescriptor) == IO_CLOSED);
}

void testACreationWithADescriptorOutsideTheTableFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);

	CuAssertTrue(cuTest, createWithDescriptors(SHELL_PID, MAX_FILE_DESCRIPTORS, STDOUT) == INVALID_PID);
	CuAssertTrue(cuTest, createWithDescriptors(SHELL_PID, STDIN, MAX_FILE_DESCRIPTORS) == INVALID_PID);
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}

void testAFailedCreationBecauseOfTheDescriptorsDoesNotConsumeAPid(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	createWithDescriptors(SHELL_PID, MAX_FILE_DESCRIPTORS, STDOUT);

	CuAssertIntEquals(cuTest, FIRST_CREATED_PID, createFrom(SHELL_PID));
}

void testACreationThatInheritsAPipeTheRegistryDoesNotKnowFails(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	PipeADT foreignPipe = pipeRegistry_createAnonymous(createPipeRegistryOverFreshMemory(cuTest));
	fileDescriptorTable_setPipe(&processTable_find(SHELL_PID)->fileDescriptors, STDOUT, foreignPipe, PIPE_WRITE_END);

	whenAProcessIsCreated();

	CuAssertTrue(cuTest, createdPid == INVALID_PID);
	CuAssertTrue(cuTest, getMemoryInfo(memoryManager).used == 0);
}

void testAFailedAttachWhileInheritingGivesBackTheEndsAlreadyOpened(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	PipeADT knownPipe = pipe;
	attachPipeToDescriptor(pipeRegistry, SHELL_PID, STDIN, knownPipe, PIPE_READ_END);
	PipeADT foreignPipe = pipeRegistry_createAnonymous(createPipeRegistryOverFreshMemory(cuTest));
	fileDescriptorTable_setPipe(&processTable_find(SHELL_PID)->fileDescriptors, STDOUT, foreignPipe, PIPE_WRITE_END);
	whenAProcessIsCreated();

	processDescriptors_close(SHELL_PID, STDIN);

	CuAssertTrue(cuTest, createdPid == INVALID_PID);
	CuAssertTrue(cuTest, wasReleased(knownPipe));
}

void testAPipelineCreatedFromTheShellReadsEverythingAndThenEndOfFile(CuTest *const cuTest) {
	char received[WRITTEN_TEXT_CAPACITY];
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t readDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, MARKED);
	int64_t writeDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, MARKED);
	Pid writer = createWithDescriptors(SHELL_PID, STDIN, (uint64_t) writeDescriptor);
	createWithDescriptors(SHELL_PID, (uint64_t) readDescriptor, STDOUT);
	processDescriptors_close(SHELL_PID, (uint64_t) readDescriptor);
	processDescriptors_close(SHELL_PID, (uint64_t) writeDescriptor);
	pipe_write(pipe, WRITTEN_TEXT, sizeof(WRITTEN_TEXT));

	runAndExit(writer);

	CuAssertIntEquals(cuTest, sizeof(WRITTEN_TEXT), pipe_read(pipe, received, sizeof(received)));
	CuAssertIntEquals(cuTest, PIPE_END_OF_FILE, pipe_read(pipe, received, sizeof(received)));
}

void testAPipelineCreatedFromTheShellReleasesThePipeWhenBothEnd(CuTest *const cuTest) {
	givenAStartedSystem(cuTest);
	givenAPipe();
	int64_t readDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_READ_END, MARKED);
	int64_t writeDescriptor = processDescriptors_openPipe(SHELL_PID, pipe, PIPE_WRITE_END, MARKED);
	Pid writer = createWithDescriptors(SHELL_PID, STDIN, (uint64_t) writeDescriptor);
	Pid reader = createWithDescriptors(SHELL_PID, (uint64_t) readDescriptor, STDOUT);
	processDescriptors_close(SHELL_PID, (uint64_t) readDescriptor);
	processDescriptors_close(SHELL_PID, (uint64_t) writeDescriptor);

	runAndExit(writer);
	runAndExit(reader);

	CuAssertTrue(cuTest, wasReleased(pipe));
}

Pid createWithDescriptors(Pid parentPid, uint64_t stdinFd, uint64_t stdoutFd) {
	switchTo(parentPid);
	return createTestProcess(PROCESS_NAME, fakeMain, NO_ARGUMENTS, NULL, BACKGROUND, stdinFd, stdoutFd);
}
