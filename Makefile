
MAKEFLAGS += -j$(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo $(NUMBER_OF_PROCESSORS))

all:  toolchain bootloader kernel userland image

toolchain:
	cd Toolchain; make all

bootloader:
	cd Bootloader; make all

kernel:
	cd Kernel; make all

userland:
	cd Userland; make all

image: toolchain kernel bootloader userland
	cd Image; make all

buddy:
	$(MAKE) all MEMORY_MANAGER=buddyMemoryManager

test:
	cd Kernel/tests; make test

clean:
	cd Toolchain; make clean
	cd Bootloader; make clean
	cd Image; make clean
	cd Kernel; make clean
	cd Userland; make clean
	cd Kernel/tests; make clean

.PHONY: toolchain bootloader image kernel userland all clean test buddy
