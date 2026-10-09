#include <stdint.h>
#include "arch/pic.h"

#define KEYBOARD_IRQ_LINE 1

extern uint8_t pic_read_master_mask(void);
extern void pic_write_master_mask(uint8_t mask);
extern void cpu_enable_interrupts(void);

void pic_unmask_keyboard(void) {
	uint8_t mask = pic_read_master_mask();

	mask &= ~(1 << KEYBOARD_IRQ_LINE);
	pic_write_master_mask(mask);
}

void enable_interrupts(void) {
	cpu_enable_interrupts();
}
