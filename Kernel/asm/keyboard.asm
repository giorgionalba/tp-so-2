GLOBAL keyboard_read
GLOBAL keyboard_write

%define KEYBOARD_DATA_PORT   0x60
%define KEYBOARD_STATUS_PORT 0x64
%define OUTPUT_BUFFER_FULL   1

section .text

; uint8_t keyboard_read(void);
keyboard_read:
    push rbp
    mov rbp, rsp

waitForOutputBufferFull:
    in al, KEYBOARD_STATUS_PORT
    test al, OUTPUT_BUFFER_FULL
    jz waitForOutputBufferFull

    in al, KEYBOARD_DATA_PORT
    movzx rax, al

    mov rsp, rbp
    pop rbp
    ret

; void keyboard_write(uint8_t dato);
keyboard_write:
    push rbp
    mov rbp, rsp

    mov rax, rdi
    out KEYBOARD_DATA_PORT, al

    mov rsp, rbp
    pop rbp
    ret
