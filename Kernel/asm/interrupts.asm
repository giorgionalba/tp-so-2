GLOBAL _sti
GLOBAL picMasterMask
GLOBAL picSlaveMask

GLOBAL _irq00Handler
GLOBAL _irq01Handler
GLOBAL _rescheduleHandler
GLOBAL startContext

GLOBAL _exception00Handler
GLOBAL _exception06Handler
GLOBAL exception_getRegs

GLOBAL _syscallHandler

EXTERN irqDispatcher
EXTERN exceptionDispatcher
EXTERN processManager_shellInitialStackPointer
EXTERN syscallDispatcher
EXTERN schedule
EXTERN scheduler_yield

%define PIC_MASTER_COMMAND_PORT 0x20
%define PIC_MASTER_DATA_PORT    0x21
%define PIC_SLAVE_DATA_PORT     0xA1
%define PIC_END_OF_INTERRUPT    0x20
%define IRQ_TIMER               0
%define IRQ_KEYBOARD            1

%define EXCEPTION_ZERO_DIVISION    0
%define EXCEPTION_INVALID_OPCODE   1
%define EXCEPTION_REGS_COUNT       18
%define REGISTER_SIZE              8
%define RSP_SLOT                   15
%define RIP_SLOT                   16
%define RFLAGS_SLOT                17
%define IRET_RIP_OFFSET            0
%define IRET_RFLAGS_OFFSET         16
%define IRET_RSP_OFFSET            24
%define SAMPLE_CODE_MODULE_ADDRESS 0x400000
%define STACK_ALIGNMENT_PADDING    8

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
	mov [exceptionRegs + 0*REGISTER_SIZE], rax
	mov [exceptionRegs + 1*REGISTER_SIZE], rbx
	mov [exceptionRegs + 2*REGISTER_SIZE], rcx
	mov [exceptionRegs + 3*REGISTER_SIZE], rdx
	mov [exceptionRegs + 4*REGISTER_SIZE], rsi
	mov [exceptionRegs + 5*REGISTER_SIZE], rdi
	mov [exceptionRegs + 6*REGISTER_SIZE], rbp
	mov [exceptionRegs + 7*REGISTER_SIZE], r8
	mov [exceptionRegs + 8*REGISTER_SIZE], r9
	mov [exceptionRegs + 9*REGISTER_SIZE], r10
	mov [exceptionRegs + 10*REGISTER_SIZE], r11
	mov [exceptionRegs + 11*REGISTER_SIZE], r12
	mov [exceptionRegs + 12*REGISTER_SIZE], r13
	mov [exceptionRegs + 13*REGISTER_SIZE], r14
	mov [exceptionRegs + 14*REGISTER_SIZE], r15
%endmacro

; Lee RIP, RFLAGS y RSP aproximado desde el stack frame de la excepcion.
; Para excepciones sin cambio de privilegio: [rsp]=RIP, [rsp+8]=CS, [rsp+16]=RFLAGS.
%macro saveSpecialRegs 0
	mov rax, [rsp + IRET_RIP_OFFSET]
	mov [exceptionRegs + RIP_SLOT*REGISTER_SIZE], rax
	mov rax, [rsp + IRET_RFLAGS_OFFSET]
	mov [exceptionRegs + RFLAGS_SLOT*REGISTER_SIZE], rax
	lea rax, [rsp + IRET_RSP_OFFSET]
	mov [exceptionRegs + RSP_SLOT*REGISTER_SIZE], rax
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
	call processManager_shellInitialStackPointer
	mov [rsp + IRET_RSP_OFFSET], rax
	mov rax, SAMPLE_CODE_MODULE_ADDRESS
	mov [rsp + IRET_RIP_OFFSET], rax
%endmacro

exception_getRegs:
	mov rax, exceptionRegs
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

startContext:
	cli
	mov rsp, rdi
	popState
	iretq

_exception00Handler:
	exceptionHandler EXCEPTION_ZERO_DIVISION
	iretq

_exception06Handler:
	exceptionHandler EXCEPTION_INVALID_OPCODE
	iretq

_syscallHandler:
	push rbx
	push r12
	push r13
	push r14
	push r15
	xor eax, eax
	sub rsp, STACK_ALIGNMENT_PADDING

	call syscallDispatcher
	add rsp, STACK_ALIGNMENT_PADDING

	pop r15
	pop r14
	pop r13
	pop r12
	pop rbx
	iretq

SECTION .bss
	exceptionRegs resq EXCEPTION_REGS_COUNT
