global keyboard_isr

section .text

; Stub de interrupcion de teclado (IRQ1 -> vector 0x21)
; irq01Handler:
;
; 1 - Guardar los registros (pushState)
; 2 - Llamar rutina en C (readKeyboard)
; 3 - Enviar EOI al PIC (fin de interrupcion)
; 4 - Restaurar registros (popState)
; 5 - iretq

extern readKeyboard

irq01Handler:
    pushState

    call readKeyboard

    ; Sin esto, el PIC puede dejar bloqueadas nuevas IRQ de teclado.
    mov al, 0x20
    out 0x20, al

    popState

    ; Epilogo y retorno de interrupcion:
    ; iretq restaura RIP, CS y RFLAGS guardados por hardware al entrar.
    iretq
