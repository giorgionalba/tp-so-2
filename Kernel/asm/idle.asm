GLOBAL idleProcess

section .text

; Lo que corre cuando ningun proceso esta READY: duerme la CPU hasta la proxima interrupcion.
; Arranca con IF=1 (lo pone el RFLAGS de su stack inicial), asi que el timer lo despierta.
idleProcess:
	hlt
	jmp idleProcess
