GLOBAL cpu_hlt
GLOBAL atomicExchange
GLOBAL saveInterruptStateAndDisable
GLOBAL disableInterrupts
GLOBAL restoreInterruptState
GLOBAL forceContextSwitch

%define RESCHEDULE_INTERRUPT 81h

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

disableInterrupts:
	cli
	ret

restoreInterruptState:
	push rdi
	popfq
	ret

forceContextSwitch:
	int RESCHEDULE_INTERRUPT
	ret
