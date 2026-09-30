global int80
global test_div_by_zero
global test_invalid_op_code
global rdtsc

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

; int80(SYS_WRITE, STDOUT, buffer, count);

test_div_by_zero:
    xor edx, edx
    xor eax, eax
    xor ecx, ecx
    div ecx
    ret

test_invalid_op_code:
    ud2
    ret

rdtsc:
    rdtsc
    shl rdx, 32
    or  rax, rdx
    ret
