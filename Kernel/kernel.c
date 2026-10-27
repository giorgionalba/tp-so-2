#include <stdint.h>
#include "arch/pic.h"
#include "drivers/keyboardConsole.h"
#include "drivers/keyboardDriver.h"
#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"
#include "interrupts/idtLoader.h"
#include "lib/memUtils.h"
#include "memory/memoryManager.h"
#include "moduleLoader.h"
#include "process/contextSwitch.h"
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscalls/syscallHandlers.h"

extern uint8_t bss;
extern uint8_t endOfKernelBinary;
extern uint8_t endOfKernel;

static const uint64_t PageSize = 0x1000;

extern void cpu_hlt(void);
extern void idleProcess(void);

static void *const sampleCodeModuleAddress = (void *)0x400000;

// Heap del kernel: arranca despues de sampleCodeModule (0x400000) y del stack del kernel.
// La primera pagina guarda el estado del memory manager y el resto es la memoria administrada.
static void *const heapStartAddress = (void *)0x600000;

static const uint16_t *const totalRamMiBAddress = (uint16_t *)0x5020;
static const uint64_t BytesPerMiB = 0x100000;

static MemoryManagerADT kernelMemoryManager;
static LineInputADT keyboardLine;

typedef int (*EntryPoint)();

//Limpia la seccion BSS (variables no inicializadas) poniendolas a cero
void clearBSS(void * bssAddress, uint64_t bssSize)
{
	memset(bssAddress, 0, bssSize);
}

//Retorna la direccion base del stack
void * getStackBase()
{
	return (void*)(
		(uint64_t)&endOfKernel
		+ PageSize * 8				//The size of the stack itself, 32KiB
		- sizeof(uint64_t)			//Begin at the top of the stack
	);
}

//Incializa el kernel, cargando los modulos en memoria y limpiando la seccion BSS
void * initializeKernelBinary()
{
	void * moduleAddresses[] = {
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

int main()
{	
	uint64_t ramEnd = *totalRamMiBAddress * BytesPerMiB;
	uint8_t *managedMemory = (uint8_t *)heapStartAddress + MEMORY_MANAGER_STATE_SIZE;
	kernelMemoryManager = createMemoryManager(heapStartAddress, managedMemory, ramEnd - (uint64_t)managedMemory);

	PipeRegistryADT pipeRegistry = createPipeRegistry(kernelMemoryManager, schedulerBlocker());
	SemaphoreRegistryADT semaphoreRegistry = createSemaphoreRegistry(kernelMemoryManager, schedulerBlocker());
	keyboardLine = createLineInput(kernelMemoryManager, keyboardConsole());
	initializeSyscalls(kernelMemoryManager, keyboardLine, pipeRegistry, semaphoreRegistry);
	processManager_init(kernelMemoryManager, pipeRegistry, semaphoreRegistry);
	scheduler_init(idleProcess, SHELL_PID);	// antes de load_idt: ahi se hace sti y puede llegar el primer tick
	keyboardInput_init(schedulerBlocker(), createQueue(kernelMemoryManager));
	keyboard_setInterruptHandler(interruptTheForeground);
	load_idt();

	pic_unmask_keyboard();
	enable_interrupts();

	vdClear();

	((EntryPoint)sampleCodeModuleAddress)();
	
	while (1) {
		cpu_hlt();
	}

}
