section .text

GLOBAL asm_outb
GLOBAL asm_inb

; void asm_outb(uint16_t port, uint8_t value)
asm_outb:
    mov rdx, rdi
    mov rax, rsi
    out dx, al
    ret

; uint8_t asm_inb(uint16_t port)
asm_inb:
    mov rdx, rdi
    in al, dx
    ret
