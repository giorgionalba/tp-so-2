GLOBAL cpuVendor
GLOBAL cpu_hlt
GLOBAL idt_load
GLOBAL getRTC
GLOBAL inforegs

section .text
	
cpuVendor:
	push rbp
	mov rbp, rsp

	push rbx

	mov rax, 0
	cpuid

	mov [rdi], ebx
	mov [rdi + 4], edx
	mov [rdi + 8], ecx

	mov byte [rdi+13], 0

	mov rax, rdi

	pop rbx

	mov rsp, rbp
	pop rbp
	ret

cpu_hlt:
	hlt
	ret

idt_load:
	lidt [rdi]
	ret

getRTC:
	push rbp
	mov rbp, rsp

	mov al, dil
	out 70h, al
	in al, 71h

	mov rsp, rbp
	pop rbp
	ret


; uint64_t *inforegs(void);
; Devuelve en RAX un puntero al arreglo regs.
;
; Orden:
; regs[0]  = RAX
; regs[1]  = RBX
; regs[2]  = RCX
; regs[3]  = RDX
; regs[4]  = RSI
; regs[5]  = RDI
; regs[6]  = RBP
; regs[7]  = R8
; regs[8]  = R9
; regs[9]  = R10
; regs[10] = R11
; regs[11] = R12
; regs[12] = R13
; regs[13] = R14
; regs[14] = R15
; regs[15] = RSP del caller
; regs[16] = RIP aproximado
; regs[17] = RFLAGS

inforegs:
	mov [regs + 0*8], rax
	mov [regs + 1*8], rbx
	mov [regs + 2*8], rcx
	mov [regs + 3*8], rdx
	mov [regs + 4*8], rsi
	mov [regs + 5*8], rdi
	mov [regs + 6*8], rbp

	mov [regs + 7*8], r8
	mov [regs + 8*8], r9
	mov [regs + 9*8], r10
	mov [regs + 10*8], r11
	mov [regs + 11*8], r12
	mov [regs + 12*8], r13
	mov [regs + 13*8], r14
	mov [regs + 14*8], r15

	; Al entrar por call, [rsp] tiene la dirección de retorno.
	; Por eso el RSP del caller es rsp + 8.
	lea rax, [rsp + 8]
	mov [regs + 15*8], rax

	; RIP aproximado: dirección a la que volvería esta función.
	mov rax, [rsp]
	mov [regs + 16*8], rax

	; RFLAGS real.
	pushfq
	pop rax
	mov [regs + 17*8], rax

	; Devolver puntero al arreglo.
	mov rax, regs
	ret


section .data

regs:
	times 18 dq 0
