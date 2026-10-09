#ifndef _defs_
#define _defs_



#define ACS_PRESENT     0x80            /* segmento presente en memoria */
#define ACS_CSEG        0x18            /* segmento de codigo */
#define ACS_DSEG        0x10            /* segmento de datos */
#define ACS_READ        0x02            /* segmento de lectura */
#define ACS_WRITE       0x02            /* segmento de escritura */
#define ACS_IDT         ACS_DSEG
#define ACS_INT_386 	0x0E		/* Interrupt GATE 32 bits */
#define ACS_INT         ( ACS_PRESENT | ACS_INT_386 )

#define KERNEL_CODE_SELECTOR 0x08

#define VECTOR_DIVIDE_ERROR     0x00
#define VECTOR_INVALID_OPCODE   0x06
#define VECTOR_TIMER            0x20
#define VECTOR_KEYBOARD         0x21
#define VECTOR_SYSCALL          0x80

#define PIC_MASTER_ONLY_TIMER   0xFE
#define PIC_SLAVE_ALL_MASKED    0xFF


#define ACS_CODE        (ACS_PRESENT | ACS_CSEG | ACS_READ)
#define ACS_DATA        (ACS_PRESENT | ACS_DSEG | ACS_WRITE)
#define ACS_STACK       (ACS_PRESENT | ACS_DSEG | ACS_WRITE)


#endif