include Makefile.inc

KERNEL=kernel.bin
KERNEL_ELF=kernel.elf
OBJDIR=build/obj
MEMORY_MANAGER?=memoryManager
MEMORY_MANAGERS=C/memory/memoryManager.c C/memory/buddyMemoryManager.c
MEMORY_MANAGER_STAMP=$(OBJDIR)/memoryManager.selected
ifeq ($(wildcard C/memory/$(MEMORY_MANAGER).c),)
$(error No existe C/memory/$(MEMORY_MANAGER).c)
endif

SOURCES=$(filter-out $(MEMORY_MANAGERS),$(wildcard *.c) $(wildcard C/*/*.c)) C/memory/$(MEMORY_MANAGER).c
SOURCES_ASM=$(wildcard asm/*.asm)
OBJECTS=$(patsubst %.c,$(OBJDIR)/%.o,$(SOURCES))
OBJECTS_ASM=$(patsubst %.asm,$(OBJDIR)/%.o,$(SOURCES_ASM))
LOADERSRC=loader.asm

LOADEROBJECT=$(patsubst %.asm,$(OBJDIR)/%.o,$(LOADERSRC))
STATICLIBS=
DEPFLAGS=-MMD -MP

all: $(KERNEL)

buddy:
	$(MAKE) all MEMORY_MANAGER=buddyMemoryManager

$(MEMORY_MANAGER_STAMP): FORCE
	mkdir -p $(OBJDIR)
	@echo "$(MEMORY_MANAGER)" | cmp -s - $@ || echo "$(MEMORY_MANAGER)" > $@

FORCE:

$(KERNEL): $(LOADEROBJECT) $(OBJECTS) $(STATICLIBS) $(OBJECTS_ASM) $(MEMORY_MANAGER_STAMP)
	$(LD) $(LDFLAGS) -T kernel.ld -o $(KERNEL) $(LOADEROBJECT) $(OBJECTS) $(OBJECTS_ASM) $(STATICLIBS)
	$(LD) $(LDFLAGS) -T kernel.ld --oformat=elf64-x86-64 -o $(KERNEL_ELF) $(LOADEROBJECT) $(OBJECTS) $(OBJECTS_ASM) $(STATICLIBS)

$(OBJDIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(GCC) $(GCCFLAGS) $(DEPFLAGS) -I. -IC -I../Shared/include -c $< -o $@


$(OBJDIR)/%.o: %.asm
	mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

clean:
	rm -rf $(OBJDIR) asm/*.o C/*/*.o *.o *.bin *.elf

.PHONY: all buddy clean FORCE

-include $(OBJECTS:.o=.d)
