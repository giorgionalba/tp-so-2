/* sampleCodeModule.c */

#include <stdint.h>

char * v = (char*)0xB8000 + 79 * 2;

static int var1 = 0;
static int var2 = 0;

extern uint64_t int80(uint64_t rax, ...);

// Declarar putChar de std_lib.c
extern uint64_t putChar(unsigned char character);

// Ejecutar shell desde Userland
extern void shell_run(void);

int main() {
	shell_run();

	//Test if BSS is properly set up
	if (var1 == 0 && var2 == 0)
		return 0xDEADC0DE;

	return 0xDEADBEEF;
}
