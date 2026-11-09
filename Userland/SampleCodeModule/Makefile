include ../Makefile.inc

MODULE=0000-sampleCodeModule.bin
OBJDIR=build/obj
SOURCES=$(filter-out _loader.c,$(wildcard *.c */*.c))
SOURCES_ASM=$(wildcard asm/*.asm)
OBJECTS_C=$(patsubst %.c,$(OBJDIR)/%.o,$(SOURCES))
OBJECTS_ASM=$(patsubst %.asm,$(OBJDIR)/%.o,$(SOURCES_ASM))
OBJECT_LOADER=$(OBJDIR)/_loader.o
ELF=../sampleCodeModule.elf
DEPFLAGS=-MMD -MP

all: $(MODULE)

# Regla para compilar archivos .asm a .o
$(OBJDIR)/asm/%.o: asm/%.asm
	mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

# Regla para compilar archivos .c a .o
$(OBJDIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(GCC) $(GCCFLAGS) $(DEPFLAGS) -I. -Ilibc -I../../Shared/include -c $< -o $@

$(MODULE): $(OBJECT_LOADER) $(OBJECTS_C) $(OBJECTS_ASM)
	$(GCC) $(GCCFLAGS) -no-pie -I. -Ilibc -I../../Shared/include -T sampleCodeModule.ld $(OBJECT_LOADER) $(OBJECTS_C) $(OBJECTS_ASM) -o ../$(MODULE)
	$(GCC) $(GCCFLAGS) -no-pie -I. -Ilibc -I../../Shared/include -T sampleCodeModule.ld -Wl,--oformat=elf64-x86-64 $(OBJECT_LOADER) $(OBJECTS_C) $(OBJECTS_ASM) -o $(ELF)

clean:
	rm -rf $(OBJDIR) *.o asm/*.o ../$(MODULE) $(ELF)

-include $(OBJECTS_C:.o=.d) $(OBJECT_LOADER:.o=.d)
