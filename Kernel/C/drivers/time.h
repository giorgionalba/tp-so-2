#ifndef _TIME_H_
#define _TIME_H_

#define PIT_DEFAULT_HZ 18

void timer_handler();
unsigned long ticks_elapsed();
unsigned long seconds_elapsed();

#endif
