# Tests unitarios del kernel: se compilan con el gcc nativo (no el cross-compiler)
# para correrlos en la maquina/contenedor, sin qemu.
#
# Para sumar una suite: crear <Nombre>Test.c/.h y registrarla en AllTest.c.
# Los tests (*.c de las carpetas de este directorio) se detectan solos; solo hay que agregar a
# KERNEL_SOURCES los modulos del kernel que prueben (y que no dependan del hardware)
# y a USERLAND_SOURCES los modulos puros de userland.
#
# -fno-builtin hace que los tests llamen al memset de userland en vez de que el
# compilador lo resuelva solo; -iquote expone los headers de userland sin que
# tapen a los <string.h>, <stdio.h>, etc. del sistema.
#
# Los dos memory managers comparten la suite MemoryManagerTest: cada uno se compila
# en su propio ejecutable. La suite BuddyMemoryManagerTest solo corre con el buddy.
CC=gcc
CFLAGS=-g -std=c99 -pedantic -Wall -Wextra -Werror -Wno-unused-parameter -Wno-implicit-fallthrough -D_POSIX_C_SOURCE=200809L -fno-builtin -I. -I../C -I../../Shared/include -iquote $(USERLAND_ROOT)
LDLIBS=-lm

TARGET=KernelTests.out
BUDDY_TARGET=KernelBuddyTests.out
KERNEL_SOURCES=../C/drivers/keyboardDriver.c ../C/drivers/textCursor.c ../C/drivers/keyboardInput.c ../C/drivers/lineInput.c ../C/drivers/keyboardConsole.c ../C/drivers/scancodeDecoder.c ../C/interrupts/exceptions.c ../C/syscalls/syscallDispatcher.c ../C/syscalls/ioSyscalls.c ../C/syscalls/memorySyscalls.c ../C/syscalls/timeSyscalls.c ../C/syscalls/processSyscalls.c ../C/syscalls/pipeSyscalls.c ../C/drivers/time.c ../C/process/scheduler.c ../C/sync/spinlock.c ../C/sync/waitQueue.c ../C/ipc/pipe.c ../C/ipc/pipeRegistry.c ../C/ipc/semaphoreRegistry.c ../C/sync/semaphore.c ../C/lib/queue.c ../C/process/processContext.c ../C/lib/stringUtils.c ../C/process/processArguments.c ../C/process/processManager.c ../C/process/jobControl.c ../C/process/processDescriptors.c ../C/process/processTable.c ../C/process/fileDescriptorTable.c ../C/memory/userMemory.c
USERLAND_ROOT=../../Userland/SampleCodeModule
USERLAND_SOURCES=$(USERLAND_ROOT)/libc/string.c $(USERLAND_ROOT)/libc/stdlib.c $(USERLAND_ROOT)/libc/formatter.c $(USERLAND_ROOT)/shell/commandLine.c $(USERLAND_ROOT)/programs/cat.c $(USERLAND_ROOT)/programs/loop.c $(USERLAND_ROOT)/programs/processPrograms.c $(USERLAND_ROOT)/programs/utilityPrograms.c $(USERLAND_ROOT)/programs/pipePrograms.c
MEMORY_MANAGER_SOURCE=../C/memory/memoryManager.c
BUDDY_MEMORY_MANAGER_SOURCE=../C/memory/buddyMemoryManager.c
SOURCES=$(wildcard *.c) $(wildcard */*.c) $(KERNEL_SOURCES) $(USERLAND_SOURCES)
HEADERS=$(wildcard */*.h) $(wildcard ../C/*/*.h) $(USERLAND_ROOT)/libc/formatter.h

all: $(TARGET) $(BUDDY_TARGET)

$(TARGET): $(SOURCES) $(MEMORY_MANAGER_SOURCE) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) $(MEMORY_MANAGER_SOURCE) -o $@ $(LDLIBS)

$(BUDDY_TARGET): $(SOURCES) $(BUDDY_MEMORY_MANAGER_SOURCE) $(HEADERS)
	$(CC) $(CFLAGS) -DBUDDY_MEMORY_MANAGER $(SOURCES) $(BUDDY_MEMORY_MANAGER_SOURCE) -o $@ $(LDLIBS)

test: $(TARGET) $(BUDDY_TARGET)
	./$(TARGET)
	./$(BUDDY_TARGET)

clean:
	rm -f $(TARGET) $(BUDDY_TARGET)

.PHONY: all test clean
