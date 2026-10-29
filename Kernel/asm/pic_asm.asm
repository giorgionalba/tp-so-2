GLOBAL pic_read_master_mask
GLOBAL pic_write_master_mask
GLOBAL cpu_enable_interrupts

%define PIC_MASTER_DATA_PORT 0x21

section .text

; El valor devuelto va en AL, que forma parte de RAX.
pic_read_master_mask:
    push rbp
    mov rbp, rsp

    in al, PIC_MASTER_DATA_PORT
    movzx rax, al

    mov rsp, rbp
    pop rbp
    ret

; Recibe la nueva mascara en DIL.
pic_write_master_mask:
    push rbp
    mov rbp, rsp

    mov al, dil
    out PIC_MASTER_DATA_PORT, al

    mov rsp, rbp
    pop rbp
    ret

cpu_enable_interrupts:
    sti
    ret
