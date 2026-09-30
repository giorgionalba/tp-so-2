global int80

int80:
    ;push rbx;


    ;mov rax, rdi;
    ;mov rbx, rsi;
    ;xchg rdx, rcx;



    push rbp
    mov rbp, rsp


    int 80h;

    mov rsp, rbp
    pop rbp

    ret
