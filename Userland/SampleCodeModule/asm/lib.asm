global int80

int80:
    push rbp
    mov rbp, rsp

    int 80h

    mov rsp, rbp
    pop rbp

    ret
