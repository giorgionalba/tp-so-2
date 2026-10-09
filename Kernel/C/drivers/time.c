#include "drivers/time.h"

static volatile unsigned long ticks = 0;

void timer_handler() {
	ticks++;
}

unsigned long ticks_elapsed() {
	return ticks;
}

unsigned long seconds_elapsed() {
	return ticks / PIT_DEFAULT_HZ;
}
