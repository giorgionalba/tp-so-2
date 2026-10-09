#ifndef _TIME_H_
#define _TIME_H_

#define PIT_DEFAULT_HZ 18

void timer_handler(void);
unsigned long ticks_elapsed(void);
unsigned long seconds_elapsed(void);

#endif
