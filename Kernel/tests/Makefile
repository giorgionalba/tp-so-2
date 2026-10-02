# Tests unitarios del kernel: se compilan con el gcc nativo (no el cross-compiler)
# para correrlos en la maquina/contenedor, sin qemu.
CC=gcc
CFLAGS=-g -std=c99 -pedantic -Wall -Wextra -Werror -Wno-unused-parameter -Wno-implicit-fallthrough -D_POSIX_C_SOURCE=200809L -I. -I../C/include
LDLIBS=-lm

TARGET=MemoryManagerTest.out
SOURCES=$(wildcard *.c) ../C/memoryManager.c

all: $(TARGET)

$(TARGET): $(SOURCES) $(wildcard *.h) ../C/include/memoryManager.h
	$(CC) $(CFLAGS) $(SOURCES) -o $@ $(LDLIBS)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all test clean
