#ifndef PIC_H
#define PIC_H

#include <stdint.h>

#define PIC_MASTER_ONLY_TIMER 0xFE
#define PIC_SLAVE_ALL_MASKED 0xFF

void pic_unmask_keyboard(void);
void enable_interrupts(void);

#endif
