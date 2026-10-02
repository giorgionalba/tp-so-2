
# Usa todos los CPUs lógicos disponibles para compilar en paralelo (-j N), detectando el valor
# en Linux (nproc), macOS (sysctl hw.logicalcpu) o Windows (NUMBER_OF_PROCESSORS).
# Sin esto, make compila de a un archivo por vez; con esto compila N archivos simultáneamente.
MAKEFLAGS += -j$(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo $(NUMBER_OF_PROCESSORS))

all:  bootloader kernel userland image

bootloader:
	cd Bootloader; make all

kernel:
	cd Kernel; make all

userland:
	cd Userland; make all

image: kernel bootloader userland
	cd Image; make all

test:
	cd Kernel/tests; make test

clean:
	cd Bootloader; make clean
	cd Image; make clean
	cd Kernel; make clean
	cd Userland; make clean
	cd Kernel/tests; make clean

.PHONY: bootloader image collections kernel userland all clean test
