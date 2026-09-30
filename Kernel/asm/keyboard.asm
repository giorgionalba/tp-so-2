GLOBAL keyboard_read
GLOBAL keyboard_write

section .text

; uint8_t keyboard_read(void);
keyboard_read:
    push rbp
    mov rbp, rsp

check_status:
    in al, 0x64        ; leer registro de status
    test al, 1         ; bit 0 = output buffer full?
    jz check_status

    in al, 0x60        ; leer dato
    movzx rax, al      ; zero-extend AL a RAX para retorno

    mov rsp, rbp
    pop rbp
    ret

; void keyboard_write(uint8_t dato);
keyboard_write:
    push rbp
    mov rbp, rsp

    mov rax, rdi        ; rdi tiene el argumento (dato)
    out 0x60, al
    
    mov rsp, rbp
    pop rbp
    ret
