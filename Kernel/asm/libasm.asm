GLOBAL cpu_hlt
GLOBAL atomicExchange
GLOBAL saveInterruptStateAndDisable
GLOBAL restoreInterruptState

section .text
	
cpu_hlt:
	hlt
	ret

atomicExchange:
	mov eax, esi
	xchg eax, [rdi]
	ret

saveInterruptStateAndDisable:
	pushfq
	pop rax
	cli
	ret

restoreInterruptState:
	push rdi
	popfq
	ret
