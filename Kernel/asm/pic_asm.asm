GLOBAL pic_read_master_mask
GLOBAL pic_write_master_mask
GLOBAL cpu_enable_interrupts

section .text

; Lee la mascara actual del PIC maestro desde el puerto 0x21.
; El valor devuelto va en AL, que forma parte de RAX.
pic_read_master_mask:
    push rbp
    mov rbp, rsp

    in al, 0x21
    movzx rax, al

    mov rsp, rbp
    pop rbp
    ret

; Recibe la nueva mascara en DIL y la escribe en el puerto 0x21.
pic_write_master_mask:
    push rbp
    mov rbp, rsp

    mov al, dil
    out 0x21, al

    mov rsp, rbp
    pop rbp
    ret

; Activa las interrupciones de la CPU.
cpu_enable_interrupts:
    sti
    ret