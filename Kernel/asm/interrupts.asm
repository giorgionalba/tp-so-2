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
GLOBAL _rescheduleHandler

GLOBAL _exception00Handler
GLOBAL _exception06Handler
GLOBAL exception_getRegs

GLOBAL _syscallHandler

; ============================================================
; Externals
; ============================================================
EXTERN irqDispatcher
EXTERN exceptionDispatcher
EXTERN getStackBase
EXTERN syscallDispatcher
EXTERN schedule
EXTERN scheduler_yield

; ============================================================
; Constantes del PIC
; ============================================================
%define PIC_MASTER_COMMAND_PORT 0x20
%define PIC_MASTER_DATA_PORT    0x21
%define PIC_SLAVE_DATA_PORT     0xA1
%define PIC_END_OF_INTERRUPT    0x20
%define IRQ_TIMER               0
%define IRQ_KEYBOARD            1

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
	mov al, PIC_END_OF_INTERRUPT
	out PIC_MASTER_COMMAND_PORT, al
	mov rdi, %1
	call irqDispatcher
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
	out PIC_MASTER_DATA_PORT, al
	pop rbp
	retn

picSlaveMask:
	push rbp
	mov rbp, rsp
	mov ax, di
	out PIC_SLAVE_DATA_PORT, al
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
	pushState

	mov rdi, IRQ_TIMER
	call irqDispatcher

	mov rdi, rsp			; rsp del proceso interrumpido (apunta a su r15)
	call schedule
	mov rsp, rax			; desde aca estamos en el stack del proceso elegido

	mov al, PIC_END_OF_INTERRUPT
	out PIC_MASTER_COMMAND_PORT, al

	popState
	iretq

_irq01Handler:
	irqHandlerMaster IRQ_KEYBOARD

_rescheduleHandler:
	pushState
	mov rdi, rsp
	call scheduler_yield
	mov rsp, rax
	popState
	iretq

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

; ============================================================
; BSS
; ============================================================
SECTION .bss
	exceptionRegs resq 18
