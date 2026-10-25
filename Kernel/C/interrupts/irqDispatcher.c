#include <stdint.h>
#include "drivers/keyboardDriver.h"
#include "drivers/time.h"

#define TIMER_IRQ 0
#define KEYBOARD_IRQ 1

void irqDispatcher(uint64_t irq) {
	switch (irq) {
		case TIMER_IRQ:
			timer_handler();
			break;
		case KEYBOARD_IRQ:
			readKeyboard();
			break;
	}
}
