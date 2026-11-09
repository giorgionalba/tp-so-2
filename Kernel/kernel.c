#include <stdint.h>
#include "drivers/keyboardConsole.h"
#include "drivers/keyboardDriver.h"
#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"
#include "interrupts/idtLoader.h"
#include "lib/memUtils.h"
#include "memory/memoryManager.h"
#include "memory/userMemory.h"
#include "moduleLoader.h"
#include "process/contextSwitch.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscalls/syscallHandlers.h"

extern uint8_t bss;
extern uint8_t endOfKernelBinary;
extern uint8_t endOfKernel;

static const uint64_t PageSize = 0x1000;
static const uint64_t KernelStackPages = 8;

extern void cpu_hlt(void);
extern void idleProcess(void);

static void *const sampleCodeModuleAddress = (void *)0x400000;

static void *const kernelHeapStartAddress = (void *)0x600000;

static const uint16_t *const totalRamMiBAddress = (uint16_t *)0x5020;
static const uint64_t BytesPerMiB = 0x100000;
static const uint64_t KernelReservedMiB = 4;

static LineInputADT keyboardLine;

typedef void (*EntryPoint)(void);

static void clearBSS(void *bssAddress, uint64_t bssSize) {
	memset(bssAddress, 0, bssSize);
}

static void *getStackBase(void) {
	uint64_t stackEnd = (uint64_t)&endOfKernel + PageSize * KernelStackPages;
	return (void *)(stackEnd - sizeof(uint64_t));
}

void *initializeKernelBinary(void) {
	void *moduleAddresses[] = {
		sampleCodeModuleAddress
	};

	loadModules(&endOfKernelBinary, moduleAddresses);

	clearBSS(&bss, &endOfKernel - &bss);

	return getStackBase();
}

static void blockTheCurrentProcess(void) {
	scheduler_block(scheduler_getCurrentPid());
	forceContextSwitch();
}

static void wakeTheProcess(int64_t process) {
	scheduler_unblock(process);
}

static Blocker schedulerBlocker(void) {
	return (Blocker){
		.currentProcess = scheduler_getCurrentPid,
		.blockCurrentProcess = blockTheCurrentProcess,
		.wakeProcess = wakeTheProcess,
		.isBlocked = scheduler_isBlocked};
}

static void interruptTheForeground(void) {
	lineInput_discard(keyboardLine);
	processManager_killForeground();
}

static MemoryManagerADT createKernelMemoryManager(void) {
	uint64_t ramEnd = *totalRamMiBAddress * BytesPerMiB;
	uint8_t *managedMemory = (uint8_t *)kernelHeapStartAddress + MEMORY_MANAGER_STATE_SIZE;
	return createMemoryManager(kernelHeapStartAddress, managedMemory, ramEnd - (uint64_t)managedMemory);
}

static void initializeKernelServices(void) {
	MemoryManagerADT kernelMemoryManager = createKernelMemoryManager();
	UserMemoryADT userMemory = createUserMemory(kernelMemoryManager, KernelReservedMiB * BytesPerMiB);
	PipeRegistryADT pipeRegistry = createPipeRegistry(kernelMemoryManager, schedulerBlocker());
	SemaphoreRegistryADT semaphoreRegistry = createSemaphoreRegistry(kernelMemoryManager, schedulerBlocker());
	keyboardLine = createLineInput(kernelMemoryManager, keyboardConsole());
	initializeSyscalls(userMemory, keyboardLine, pipeRegistry, semaphoreRegistry);
	processManager_init(kernelMemoryManager, userMemory, pipeRegistry, semaphoreRegistry);
	scheduler_init(idleProcess, SHELL_PID);
	keyboardInput_init(createWaitQueue(kernelMemoryManager, schedulerBlocker()));
	keyboard_setInterruptHandler(interruptTheForeground);
}

static void haltForever(void) {
	while (1)
		cpu_hlt();
}

int main() {
	initializeKernelServices();

	uint64_t shellContext;
	if (!processManager_prepareShell((EntryPoint)sampleCodeModuleAddress, &shellContext))
		haltForever();

	loadIdtAndEnableInterrupts();

	vdClear();

	startContext(shellContext);
}
