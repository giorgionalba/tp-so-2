#include <stdint.h>
#include "arch/idt.h"
#include "arch/pic.h"
#include "arch/segments.h"
#include "interrupts/idtLoader.h"
#include "interrupts/interrupts.h"
#include "process/contextSwitch.h"

#define IDT_ADDRESS 0
#define OFFSET_LOW_MASK 0xFFFF
#define OFFSET_MIDDLE_SHIFT 16
#define OFFSET_MIDDLE_MASK 0xFFFF
#define OFFSET_HIGH_SHIFT 32
#define OFFSET_HIGH_MASK 0xFFFFFFFF

typedef struct {
	uint16_t offsetLow;
	uint16_t selector;
	uint8_t zero;
	uint8_t access;
	uint16_t offsetMiddle;
	uint32_t offsetHigh;
	uint32_t reserved;
} __attribute__((packed)) IdtEntry;

static IdtEntry *idt = (IdtEntry *)IDT_ADDRESS;

static void setupIdtEntry(int index, uint64_t offset) {
	idt[index].selector = KERNEL_CODE_SELECTOR;
	idt[index].offsetLow = offset & OFFSET_LOW_MASK;
	idt[index].offsetMiddle = (offset >> OFFSET_MIDDLE_SHIFT) & OFFSET_MIDDLE_MASK;
	idt[index].offsetHigh = (offset >> OFFSET_HIGH_SHIFT) & OFFSET_HIGH_MASK;
	idt[index].access = ACS_INT;
	idt[index].zero = 0;
	idt[index].reserved = 0;
}

void loadIdtAndEnableInterrupts(void) {
	setupIdtEntry(VECTOR_TIMER, (uint64_t)&_irq00Handler);
	setupIdtEntry(VECTOR_KEYBOARD, (uint64_t)&_irq01Handler);
	setupIdtEntry(VECTOR_DIVIDE_ERROR, (uint64_t)&_exception00Handler);
	setupIdtEntry(VECTOR_INVALID_OPCODE, (uint64_t)&_exception06Handler);
	setupIdtEntry(VECTOR_SYSCALL, (uint64_t)&_syscallHandler);
	setupIdtEntry(RESCHEDULE_INTERRUPT_VECTOR, (uint64_t)&_rescheduleHandler);

	picMasterMask(PIC_MASTER_TIMER_AND_KEYBOARD);
	picSlaveMask(PIC_SLAVE_ALL_MASKED);

	_sti();
}
