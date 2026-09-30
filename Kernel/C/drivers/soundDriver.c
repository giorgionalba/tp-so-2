#include "../include/soundDriver.h"

#define PIT_FREQ      1193182   
#define PIT_CMD       0x43      
#define PIT_CH2       0x42     
#define PIT_CH2_MODE  0xB6      
#define SPEAKER_PORT  0x61      
#define SPEAKER_MASK  0x03      

extern void asm_outb(uint16_t port, uint8_t value);
extern uint8_t asm_inb(uint16_t port);

void sound_play(uint32_t freq) {
    if (freq == 0) {
        sound_stop();
        return;
    }

    uint32_t divisor = PIT_FREQ / freq;

    asm_outb(PIT_CMD, PIT_CH2_MODE);
    asm_outb(PIT_CH2, (uint8_t)(divisor & 0xFF));
    asm_outb(PIT_CH2, (uint8_t)((divisor >> 8) & 0xFF));

    uint8_t ctrl = asm_inb(SPEAKER_PORT);
    asm_outb(SPEAKER_PORT, ctrl | SPEAKER_MASK);
}

void sound_stop(void) {
    uint8_t ctrl = asm_inb(SPEAKER_PORT);
    asm_outb(SPEAKER_PORT, ctrl & ~SPEAKER_MASK);
}
