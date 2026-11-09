#include "drivers/keyboardInput.h"
#include "drivers/videoDriver.h"
#include "interrupts/exceptions.h"
#include <stdbool.h>
#include <stdint.h>
#include "process/processManager.h"
#include "process/scheduler.h"
#include "syscallAbi.h"

extern uint64_t *exception_getRegs(void);

#define ERROR_COLOR   0xFF4444
#define HINT_COLOR    0xAAAAAA
#define ENTER_KEY     '\n'

static const char *exceptionNames[] = {
    [EXCEPTION_ZERO_DIVISION]  = "Division by Zero",
    [EXCEPTION_INVALID_OPCODE] = "Invalid Opcode"
};

#define KNOWN_EXCEPTIONS (sizeof(exceptionNames) / sizeof(exceptionNames[0]))

static const char *regNames[EXCEPTION_REGS_COUNT] = {
    "RAX   ", "RBX   ", "RCX   ", "RDX   ",
    "RSI   ", "RDI   ", "RBP   ",
    "R8    ", "R9    ", "R10   ", "R11   ",
    "R12   ", "R13   ", "R14   ", "R15   ",
    "RSP   ", "RIP   ", "RFLAGS"
};

static void showException(uint64_t exceptionId) {
    vdPrint("\n*** KERNEL EXCEPTION: ", ERROR_COLOR);
    if (exceptionId < KNOWN_EXCEPTIONS)
        vdPrint(exceptionNames[exceptionId], ERROR_COLOR);
    else
        vdPrint("Unknown", ERROR_COLOR);
    vdPrint(" ***\n\n", ERROR_COLOR);

    uint64_t *regs = exception_getRegs();
    for (int i = 0; i < EXCEPTION_REGS_COUNT; i++) {
        vdPrint(regNames[i], DEFAULT_FONT_COLOR);
        vdPrint(": 0x", DEFAULT_FONT_COLOR);
        vdPrintHex(regs[i], DEFAULT_FONT_COLOR);
        vdPrint("\n", DEFAULT_FONT_COLOR);
    }
}

static void waitForEnter(void) {
    vdPrint("\nPress ENTER to return to shell...\n", HINT_COLOR);
    char character = 0;
    while (keyboardInput_getchar(&character) && character != ENTER_KEY)
        ;
    keyboardInput_clear();
}

static bool shellFailed(void) {
    return scheduler_getCurrentPid() == SHELL_PID;
}

void exceptionDispatcher(uint64_t exceptionId) {
    showException(exceptionId);
    if (shellFailed()) {
        waitForEnter();
        return;
    }
    processManager_exitCurrent(EXCEPTION_EXIT_CODE);
}
