; ============================================================
; Globals
; ============================================================
GLOBAL _cli
GLOBAL _sti
GLOBAL picMasterMask
GLOBAL picSlaveMask
GLOBAL haltcpu
GLOBAL _hlt

GLOBAL _irq00Handler
GLOBAL _irq01Handler
GLOBAL _irq02Handler
GLOBAL _irq03Handler
GLOBAL _irq04Handler
GLOBAL _irq05Handler

GLOBAL _exception00Handler
GLOBAL _exception06Handler
GLOBAL exception_getRegs
GLOBAL kb_getRegs

GLOBAL _syscallHandler
GLOBAL syscall_isr
GLOBAL syscall_write

; ============================================================
; Externals
; ============================================================
EXTERN irqDispatcher
EXTERN exceptionDispatcher
EXTERN getStackBase
EXTERN syscallDispatcher

; ============================================================
; Macros
; ============================================================
SECTION .text

%macro pushState 0
	push rax
	push rbx
	push rcx
	push rdx
	push rbp
	push rdi
	push rsi
	push r8
	push r9
	push r10
	push r11
	push r12
	push r13
	push r14
	push r15
%endmacro

%macro popState 0
	pop r15
	pop r14
	pop r13
	pop r12
	pop r11
	pop r10
	pop r9
	pop r8
	pop rsi
	pop rdi
	pop rbp
	pop rdx
	pop rcx
	pop rbx
	pop rax
%endmacro

; Guarda registros generales al buffer de excepcion.
; Debe llamarse antes de pushState (registros aun tienen valores del codigo que fallo).
%macro saveGeneralRegs 0
	mov [exceptionRegs + 0*8],  rax
	mov [exceptionRegs + 1*8],  rbx
	mov [exceptionRegs + 2*8],  rcx
	mov [exceptionRegs + 3*8],  rdx
	mov [exceptionRegs + 4*8],  rsi
	mov [exceptionRegs + 5*8],  rdi
	mov [exceptionRegs + 6*8],  rbp
	mov [exceptionRegs + 7*8],  r8
	mov [exceptionRegs + 8*8],  r9
	mov [exceptionRegs + 9*8],  r10
	mov [exceptionRegs + 10*8], r11
	mov [exceptionRegs + 11*8], r12
	mov [exceptionRegs + 12*8], r13
	mov [exceptionRegs + 13*8], r14
	mov [exceptionRegs + 14*8], r15
%endmacro

; Lee RIP, RFLAGS y RSP aproximado desde el stack frame de la excepcion.
; Para excepciones sin cambio de privilegio: [rsp]=RIP, [rsp+8]=CS, [rsp+16]=RFLAGS.
%macro saveSpecialRegs 0
	mov rax, [rsp]
	mov [exceptionRegs + 16*8], rax   ; RIP
	mov rax, [rsp + 16]
	mov [exceptionRegs + 17*8], rax   ; RFLAGS
	lea rax, [rsp + 24]
	mov [exceptionRegs + 15*8], rax   ; RSP (antes de la excepcion)
%endmacro

%macro irqHandlerMaster 1
	pushState
	mov rdi, %1
	call irqDispatcher
	mov al, 20h
	out 20h, al
	popState
	iretq
%endmacro

; Guarda registros, llama al dispatcher C, luego reinicia la shell via iretq.
%macro exceptionHandler 1
	saveGeneralRegs
	saveSpecialRegs
	pushState
	mov rdi, %1
	call exceptionDispatcher
	popState
	call getStackBase
	mov [rsp+24], rax
	mov rax, 0x400000
	mov [rsp], rax
%endmacro

; ============================================================
; Utilidades
; ============================================================

exception_getRegs:
	mov rax, exceptionRegs
	ret

kb_getRegs:
	mov rax, kbRegs
	ret

_hlt:
	sti
	hlt
	ret

_cli:
	cli
	ret

_sti:
	sti
	ret

picMasterMask:
	push rbp
	mov rbp, rsp
	mov ax, di
	out 21h, al
	pop rbp
	retn

picSlaveMask:
	push rbp
	mov rbp, rsp
	mov ax, di
	out 0A1h, al
	pop rbp
	retn

haltcpu:
	cli
	hlt
	ret

; ============================================================
; IRQ handlers
; ============================================================

_irq00Handler:
	irqHandlerMaster 0

; Guarda estado userland antes de tocar cualquier registro
_irq01Handler:
	mov [kbRegs + 0*8],  rax
	mov [kbRegs + 1*8],  rbx
	mov [kbRegs + 2*8],  rcx
	mov [kbRegs + 3*8],  rdx
	mov [kbRegs + 4*8],  rsi
	mov [kbRegs + 5*8],  rdi
	mov [kbRegs + 6*8],  rbp
	mov [kbRegs + 7*8],  r8
	mov [kbRegs + 8*8],  r9
	mov [kbRegs + 9*8],  r10
	mov [kbRegs + 10*8], r11
	mov [kbRegs + 11*8], r12
	mov [kbRegs + 12*8], r13
	mov [kbRegs + 13*8], r14
	mov [kbRegs + 14*8], r15
	mov rax, [rsp]
	mov [kbRegs + 16*8], rax   ; RIP
	mov rax, [rsp + 16]
	mov [kbRegs + 17*8], rax   ; RFLAGS
	lea rax, [rsp + 24]
	mov [kbRegs + 15*8], rax   ; RSP (aproximado)
	mov rax, [kbRegs + 0*8]    ; restaurar rax original antes de despachar
	irqHandlerMaster 1

_irq02Handler:
	irqHandlerMaster 2

_irq03Handler:
	irqHandlerMaster 3

_irq04Handler:
	irqHandlerMaster 4

_irq05Handler:
	irqHandlerMaster 5

; ============================================================
; Exception handlers
; ============================================================

_exception00Handler:
	exceptionHandler 0
	iretq

_exception06Handler:
	exceptionHandler 1
	iretq

; ============================================================
; Syscall handlers
; ============================================================

_syscallHandler:
	push rbx
	push r12
	push r13
	push r14
	push r15
	xor eax, eax
	sub rsp, 8

	call syscallDispatcher
	add rsp, 8

	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	iretq

; Entry point para int 0x80 (ABI: rax=syscall#, rdi=fd, rsi=buf, rdx=len)
syscall_isr:
	push rbp
	mov rbp, rsp
	push rbx
	push r12
	push r13
	push r14
	push r15

	mov r8,  rax
	mov r9,  rdi
	mov r10, rsi
	mov r11, rdx

	mov rdi, r8
	mov rsi, r9
	mov rdx, r10
	mov rcx, r11
	call syscallDispatcher

	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	mov rsp, rbp
	pop rbp
	iretq

; Wrapper C: emite syscall 1 (write). IN: rdi=fd, rsi=buf, rdx=len
syscall_write:
	mov rax, 1
	int 0x80
	ret

; ============================================================
; BSS
; ============================================================
SECTION .bss
	exceptionRegs resq 18
	kbRegs        resq 18
