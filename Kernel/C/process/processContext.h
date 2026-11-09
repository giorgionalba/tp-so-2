#ifndef PROCESS_CONTEXT_H
#define PROCESS_CONTEXT_H

#include <stddef.h>
#include <stdint.h>

#include "arch/segments.h"

#define KERNEL_STACK_SELECTOR 0x00
#define RFLAGS_INTERRUPTS_ENABLED 0x202

typedef struct {
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;
	uint64_t rsi;
	uint64_t rdi;
	uint64_t rbp;
	uint64_t rdx;
	uint64_t rcx;
	uint64_t rbx;
	uint64_t rax;
	uint64_t rip;
	uint64_t cs;
	uint64_t rflags;
	uint64_t rsp;
	uint64_t ss;
} ProcessContext;

typedef struct {
	uint64_t entryPoint;
	uint64_t firstArgument;
	uint64_t secondArgument;
	uint64_t thirdArgument;
} EntryCall;

uint64_t initialStackPointer(void *stack, size_t stackSize);

uint64_t buildInitialContext(void *stack, size_t stackSize, const EntryCall *call);

#endif
