#include "process/processContext.h"

#define RETURN_ADDRESS_SIZE sizeof(uint64_t)

uint64_t initialStackPointer(void *stack, size_t stackSize) {
	return (uint64_t) stack + stackSize - RETURN_ADDRESS_SIZE;
}

uint64_t buildInitialContext(void *stack, size_t stackSize, const EntryCall *call) {
	uint64_t top = (uint64_t) stack + stackSize;
	ProcessContext *context = (ProcessContext *) (top - sizeof(ProcessContext));

	*context = (ProcessContext) {
		.rdi = call->firstArgument,
		.rsi = call->secondArgument,
		.rdx = call->thirdArgument,
		.rip = call->entryPoint,
		.cs = KERNEL_CODE_SELECTOR,
		.rflags = RFLAGS_INTERRUPTS_ENABLED,
		.rsp = initialStackPointer(stack, stackSize),
		.ss = KERNEL_STACK_SELECTOR,
	};

	return (uint64_t) context;
}
