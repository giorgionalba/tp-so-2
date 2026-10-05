#ifndef SYSCALL_ABI_H
#define SYSCALL_ABI_H

typedef enum {
	SYS_READ,
	SYS_WRITE,
	SYS_CLEAR,
	SYS_TICKS,
	SYS_SET_FONT_COLOR,
	SYS_MALLOC,
	SYS_FREE,
	SYS_MEM_INFO,
	SYS_COUNT
} Syscall;

typedef enum {
	STDIN,
	STDOUT,
	STDERR
} FileDescriptor;

#endif
