#include "drivers/time.h"

static volatile unsigned long ticks = 0;

void timer_handler(void) {
	ticks++;
}

unsigned long ticks_elapsed(void) {
	return ticks;
}
