GLOBAL idleProcess

section .text

idleProcess:
	hlt
	jmp idleProcess
