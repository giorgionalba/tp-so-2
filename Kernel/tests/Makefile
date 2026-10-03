# Tests unitarios del kernel: se compilan con el gcc nativo (no el cross-compiler)
# para correrlos en la maquina/contenedor, sin qemu.
#
# Para sumar una suite: crear <Nombre>Test.c/.h y registrarla en AllTest.c.
# Los tests (*.c de este directorio) se detectan solos; solo hay que agregar a
# KERNEL_SOURCES los modulos del kernel que prueben (y que no dependan del hardware).
CC=gcc
CFLAGS=-g -std=c99 -pedantic -Wall -Wextra -Werror -Wno-unused-parameter -Wno-implicit-fallthrough -D_POSIX_C_SOURCE=200809L -I. -I../C/include -I../../Shared/include
LDLIBS=-lm

TARGET=KernelTests.out
KERNEL_SOURCES=../C/memoryManager.c ../C/syscallDispatcher.c
SOURCES=$(wildcard *.c) $(KERNEL_SOURCES)
HEADERS=$(wildcard *.h) $(wildcard ../C/include/*.h)

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all test clean
