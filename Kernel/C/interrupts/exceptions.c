#include "drivers/keyboardDriver.h"
#include "drivers/videoDriver.h"
#include "interrupts/exceptions.h"
#include <stdint.h>

extern uint64_t *exception_getRegs(void);

extern void _sti();

static const char *exceptionNames[] = {
    "Division by Zero",
    "Invalid Opcode"
};

static const char *regNames[EXCEPTION_REGS_COUNT] = {
    "RAX   ", "RBX   ", "RCX   ", "RDX   ",
    "RSI   ", "RDI   ", "RBP   ",
    "R8    ", "R9    ", "R10   ", "R11   ",
    "R12   ", "R13   ", "R14   ", "R15   ",
    "RSP   ", "RIP   ", "RFLAGS"
};

static void showException(uint64_t exceptionId) {
    vdChangeFontColor(0xFF4444);
    vdPrint("\n*** KERNEL EXCEPTION: ");
    if (exceptionId < 2)
        vdPrint(exceptionNames[exceptionId]);
    else
        vdPrint("Unknown");
    vdPrint(" ***\n\n");
    vdChangeFontColor(0xFFFFFF);

    uint64_t *regs = exception_getRegs();
    for (int i = 0; i < EXCEPTION_REGS_COUNT; i++) {
        vdPrint(regNames[i]);
        vdPrint(": 0x");
        vdPrintHex(regs[i]);
        vdPrint("\n");
    }

    vdChangeFontColor(0xAAAAAA);
    vdPrint("\nPress ENTER to return to shell...\n");
    vdChangeFontColor(0xFFFFFF);
}

static void waitForEnter(void) {
    char c=0;
    do {
        c = keyboard_getchar();
    } while (c != '\n');
    kb_cleanBuffer();
}

void exceptionDispatcher(uint64_t exceptionId) {
    _sti();
    showException(exceptionId);
    waitForEnter();
}

uint64_t *exception_getRegisters(void) {
    return exception_getRegs();
}
