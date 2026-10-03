include Makefile.inc

KERNEL=kernel.bin
KERNEL_ELF=kernel.elf
OBJDIR=build/obj
SOURCES=$(wildcard *.c) $(wildcard C/*.c) $(wildcard C/drivers/*.c)
SOURCES_ASM=$(wildcard asm/*.asm)
OBJECTS=$(patsubst %.c,$(OBJDIR)/%.o,$(SOURCES))
OBJECTS_ASM=$(patsubst %.asm,$(OBJDIR)/%.o,$(SOURCES_ASM))
LOADERSRC=loader.asm

LOADEROBJECT=$(patsubst %.asm,$(OBJDIR)/%.o,$(LOADERSRC))
STATICLIBS=

all: $(KERNEL)

$(KERNEL): $(LOADEROBJECT) $(OBJECTS) $(STATICLIBS) $(OBJECTS_ASM)
	$(LD) $(LDFLAGS) -T kernel.ld -o $(KERNEL) $(LOADEROBJECT) $(OBJECTS) $(OBJECTS_ASM) $(STATICLIBS)
	$(LD) $(LDFLAGS) -T kernel.ld --oformat=elf64-x86-64 -o $(KERNEL_ELF) $(LOADEROBJECT) $(OBJECTS) $(OBJECTS_ASM) $(STATICLIBS)

$(OBJDIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(GCC) $(GCCFLAGS) -I. -IC -IC/include -I../Shared/include -c $< -o $@


$(OBJDIR)/%.o: %.asm
	mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

clean:
	rm -rf $(OBJDIR) asm/*.o C/*.o C/drivers/*.o *.o *.bin *.elf

.PHONY: all clean
