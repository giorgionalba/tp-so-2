section .text

global asm_time_getData

; Recibe como unico argumento que data quiere acceder

asm_time_getData:
    push rbp
    mov rbp, rsp
    mov al, dil  
    out 70h, al        
    in al, 71h         
    leave
    ret
